#!/usr/bin/env python3

import os
import signal
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
RUNNER = ROOT / "scripts" / "run_qemu.py"
FAKE_QEMU = """#!/usr/bin/env python3
import os
import signal
import subprocess
import sys
import time

mode = os.environ["FAKE_QEMU_MODE"]
if mode == "pass":
    print("CAELUM|BOOT|START|0.1.0|x86-32", flush=True)
    time.sleep(0.5)
    print("CAELUM|RESULT|PASS", flush=True)
    raise SystemExit(33)
if mode == "unsupported":
    print("CAELUM|INIT|FAIL|cpu|1", flush=True)
    print("CAELUM|RESULT|BOOT_FAIL", flush=True)
    raise SystemExit(37)
if mode == "unsupported-hang":
    print("CAELUM|INIT|FAIL|cpu|1", flush=True)
    print("CAELUM|RESULT|BOOT_FAIL", flush=True)
    while True:
        time.sleep(1)
if mode == "test-failure":
    print("CAELUM|TEST|PASS|sample.ready|0", flush=True)
    print("CAELUM|TEST|FAIL|sample.check|7", flush=True)
    print("CAELUM|TEST|SKIP|sample.optional|feature_unavailable", flush=True)
    print("CAELUM|RESULT|FAIL", flush=True)
    raise SystemExit(35)

child = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(60)"])
with open(os.environ["FAKE_QEMU_PIDFILE"], "w", encoding="ascii") as pidfile:
    pidfile.write(str(child.pid))

def stop(_signum, _frame):
    child.terminate()
    child.wait(timeout=2)
    raise SystemExit(0)

signal.signal(signal.SIGTERM, stop)
print("CAELUM|BOOT|START|0.1.0|x86-32", flush=True)
while True:
    time.sleep(1)
"""


class RunnerRegressionTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="caelum-runner-")
        self.project = Path(self.temporary.name)
        build = self.project / "build"
        build.mkdir()
        (build / "caelum.elf").write_bytes(b"fixture")
        (build / "profile").write_text("i3-4005u\n", encoding="ascii")
        self.fake_qemu = self.project / "fake-qemu"
        self.fake_qemu.write_text(FAKE_QEMU, encoding="utf-8")
        self.fake_qemu.chmod(0o755)
        self.pidfile = self.project / "child.pid"

    def tearDown(self):
        self.temporary.cleanup()

    def start_runner(self, mode, timeout="5"):
        environment = os.environ.copy()
        environment.update({
            "CAELUM_QEMU_BIN": str(self.fake_qemu),
            "CAELUM_QEMU_TIMEOUT_SECONDS": timeout,
            "CAELUM_PROGRESS_INTERVAL_SECONDS": "0.2",
            "FAKE_QEMU_MODE": mode,
            "FAKE_QEMU_PIDFILE": str(self.pidfile),
        })
        runner = subprocess.Popen(
            [sys.executable, str(RUNNER), "i3-4005u", "--project-root", str(self.project)],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            env=environment,
        )
        self.addCleanup(self.cleanup_runner, runner)
        return runner

    @staticmethod
    def cleanup_runner(runner):
        if runner.poll() is None:
            runner.send_signal(signal.SIGTERM)
        try:
            runner.communicate(timeout=3)
        except subprocess.TimeoutExpired:
            runner.kill()
            runner.communicate(timeout=3)

    def wait_for_pidfile(self):
        deadline = time.monotonic() + 3
        while time.monotonic() < deadline:
            if self.pidfile.exists():
                value = self.pidfile.read_text(encoding="ascii")
                if value:
                    return int(value)
            time.sleep(0.02)
        self.fail("fake QEMU did not start its child process")

    def assert_process_stopped(self, pid):
        deadline = time.monotonic() + 3
        while time.monotonic() < deadline:
            try:
                os.kill(pid, 0)
            except ProcessLookupError:
                return
            time.sleep(0.02)
        self.fail(f"child process {pid} is still running")

    def test_streams_serial_before_qemu_exits(self):
        runner = self.start_runner("pass")
        try:
            first_line = runner.stdout.readline()
            self.assertIn("CAELUM|BOOT|START", first_line)
            self.assertIsNone(runner.poll(), "serial output was buffered until QEMU exited")
            stdout, stderr = runner.communicate(timeout=3)
        finally:
            if runner.poll() is None:
                runner.kill()
                runner.wait()
        self.assertEqual(runner.returncode, 0, stderr)
        self.assertIn("CAELUM|RESULT|PASS", stdout)
        self.assertIn("final result: PASS", stderr)
        self.assertIn("CAELUM|RESULT|PASS", (self.project / "build/diagnostics.log").read_text())

    def test_unsupported_cpu_exits_as_boot_failure(self):
        started = time.monotonic()
        runner = self.start_runner("unsupported")
        stdout, stderr = runner.communicate(timeout=3)
        self.assertEqual(runner.returncode, 2, stderr)
        self.assertLess(time.monotonic() - started, 2)
        self.assertIn("CAELUM|INIT|FAIL|cpu|1", stdout)
        self.assertNotIn("CAELUM|TEST|", stdout)
        self.assertIn("final result: BOOT_FAIL", stderr)

    def test_unsupported_cpu_result_stops_non_exiting_qemu(self):
        started = time.monotonic()
        runner = self.start_runner("unsupported-hang")
        stdout, stderr = runner.communicate(timeout=4)
        self.assertEqual(runner.returncode, 3, stderr)
        self.assertLess(time.monotonic() - started, 3)
        self.assertIn("CAELUM|RESULT|BOOT_FAIL", stdout)
        self.assertIn("QEMU did not exit after its final result", stderr)

    def test_test_records_include_status_names_and_reasons(self):
        runner = self.start_runner("test-failure")
        stdout, stderr = runner.communicate(timeout=3)
        self.assertEqual(runner.returncode, 1, stderr)
        self.assertIn("test PASS: sample.ready", stderr)
        self.assertIn("test FAIL: sample.check (failure code 7)", stderr)
        self.assertIn("test SKIP: sample.optional (reason: feature_unavailable)", stderr)
        self.assertIn("final result: TEST_FAIL", stderr)
        self.assertIn("CAELUM|RESULT|FAIL", stdout)

    def test_timeout_stops_and_reaps_qemu_process_group(self):
        runner = self.start_runner("hang", timeout="0.5")
        child_pid = self.wait_for_pidfile()
        stdout, stderr = runner.communicate(timeout=5)
        self.assertEqual(runner.returncode, 3, stderr)
        self.assertIn("timed out", stderr)
        self.assertIn("CAELUM|BOOT|START", stdout)
        self.assert_process_stopped(child_pid)
        self.assertIn("CAELUM|BOOT|START", (self.project / "build/diagnostics.log").read_text())

    def test_rejects_non_finite_timeout_values(self):
        for timeout in ("nan", "inf", "-inf"):
            with self.subTest(timeout=timeout):
                runner = self.start_runner("hang", timeout=timeout)
                stdout, stderr = runner.communicate(timeout=3)
                self.assertEqual(runner.returncode, 3, stderr)
                self.assertIn("must be a finite positive number", stderr)
                self.assertEqual(stdout, "")
                self.assertFalse(self.pidfile.exists())

    def test_sigint_stops_and_reaps_qemu_process_group(self):
        runner = self.start_runner("hang")
        child_pid = self.wait_for_pidfile()
        runner.send_signal(signal.SIGINT)
        stdout, stderr = runner.communicate(timeout=5)
        self.assertEqual(runner.returncode, 130, stderr)
        self.assertIn("interrupted by Ctrl+C", stderr)
        self.assertIn("CAELUM|BOOT|START", stdout)
        self.assert_process_stopped(child_pid)
        self.assertTrue((self.project / "build/diagnostics.log").is_file())


if __name__ == "__main__":
    unittest.main(verbosity=2)
