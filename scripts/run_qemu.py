#!/usr/bin/env python3

import argparse
import math
import os
import selectors
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
CPU_MODELS = {
    "generic": "pentium",
    "i3-4005u": "Haswell",
}


def progress(message):
    print(f"[caelum-runner] {message}", file=sys.stderr, flush=True)


def positive_seconds(name, default):
    value = os.environ.get(name, str(default))
    try:
        seconds = float(value)
    except ValueError as error:
        raise ValueError(f"{name} must be a positive number") from error
    if not math.isfinite(seconds) or seconds <= 0:
        raise ValueError(f"{name} must be a finite positive number")
    return seconds


def process_serial_line(data):
    line = data.decode("ascii", errors="replace").rstrip("\r\n")
    fields = line.split("|")
    if len(fields) >= 3 and fields[0] == "CAELUM":
        if fields[1] == "RESULT":
            progress(f"kernel result: {fields[2]}")
            return fields[2]
        if len(fields) >= 4 and fields[1] == "INIT" and fields[2] == "START":
            progress(f"kernel initialization: {fields[3]}")
        elif len(fields) >= 4 and fields[1] == "CPU" and fields[2] == "FEATURES":
            progress(f"CPU compatibility: {line.split('|', 3)[3]}")
        elif len(fields) >= 4 and fields[1] == "INIT" and fields[2] in ("PASS", "FAIL"):
            code = f" (code {fields[4]})" if len(fields) > 4 else ""
            progress(f"initialization {fields[2]}: {fields[3]}{code}")
        elif len(fields) >= 4 and fields[1] == "GROUP" and fields[2] == "START":
            progress(f"test group starting: {fields[3]}")
        elif len(fields) >= 4 and fields[1] == "GROUP" and fields[2] in ("PASS", "FAIL"):
            detail = f" ({' '.join(fields[4:])})" if len(fields) > 4 else ""
            progress(f"test group {fields[2]}: {fields[3]}{detail}")
        elif len(fields) >= 4 and fields[1] == "TEST" and fields[2] in ("PASS", "FAIL", "SKIP"):
            detail = ""
            if fields[2] == "FAIL" and len(fields) > 4:
                detail = f" (failure code {fields[4]})"
            elif fields[2] == "SKIP" and len(fields) > 4:
                detail = f" (reason: {fields[4]})"
            progress(f"test {fields[2]}: {fields[3]}{detail}")
    return None


def process_group_exists(pgid):
    try:
        os.killpg(pgid, 0)
        return True
    except ProcessLookupError:
        return False
    except PermissionError:
        return True


def stop_process_group(process, grace_seconds):
    pgid = process.pid
    try:
        os.killpg(pgid, signal.SIGTERM)
    except ProcessLookupError:
        pass

    try:
        process.wait(timeout=grace_seconds)
    except subprocess.TimeoutExpired:
        pass

    if process.poll() is None or process_group_exists(pgid):
        try:
            os.killpg(pgid, signal.SIGKILL)
        except ProcessLookupError:
            pass
    if process.poll() is None:
        process.wait()


def diagnostic_status(return_code, serial_log, timed_out):
    records = {
        line.rstrip(b"\r")
        for line in bytes(serial_log).splitlines()
    }
    if timed_out or return_code in (124, 137):
        return 3, "HARNESS_ERROR"
    if return_code == 33 and b"CAELUM|RESULT|PASS" in records:
        return 0, "PASS"
    if return_code == 35 and b"CAELUM|RESULT|FAIL" in records:
        return 1, "TEST_FAIL"
    if return_code == 37 and b"CAELUM|RESULT|BOOT_FAIL" in records:
        return 2, "BOOT_FAIL"
    return 3, "HARNESS_ERROR"


def parse_args():
    parser = argparse.ArgumentParser(description="Run Caelum kernel diagnostics in QEMU")
    parser.add_argument("profile", nargs="?", choices=tuple(CPU_MODELS))
    parser.add_argument("--cpu-model", help=argparse.SUPPRESS)
    parser.add_argument("--project-root", type=Path, default=ROOT, help=argparse.SUPPRESS)
    parser.add_argument("--log-path", type=Path, help=argparse.SUPPRESS)
    return parser.parse_args()


def main():
    args = parse_args()
    root = args.project_root.resolve()
    build_dir = root / "build"
    kernel = build_dir / "caelum.elf"
    profile_file = build_dir / "profile"

    if not kernel.is_file():
        progress("kernel missing: build/caelum.elf (build a profile first)")
        return 3

    try:
        recorded_profile = profile_file.read_text(encoding="ascii").strip()
    except FileNotFoundError:
        recorded_profile = "generic"
    if recorded_profile not in CPU_MODELS:
        progress(f"invalid build profile: {recorded_profile}")
        return 3
    profile = args.profile or recorded_profile
    if profile != recorded_profile:
        progress(f"profile mismatch: built={recorded_profile}, requested={profile}")
        return 3

    cpu_model = args.cpu_model or CPU_MODELS[profile]
    qemu = os.environ.get("CAELUM_QEMU_BIN", "qemu-system-i386")
    qemu_path = shutil.which(qemu)
    if qemu_path is None:
        progress(f"missing QEMU executable: {qemu}")
        return 3
    try:
        timeout_seconds = positive_seconds("CAELUM_QEMU_TIMEOUT_SECONDS", 30)
        kill_grace = positive_seconds("CAELUM_QEMU_KILL_GRACE_SECONDS", 2)
        progress_interval = positive_seconds("CAELUM_PROGRESS_INTERVAL_SECONDS", 5)
    except ValueError as error:
        progress(str(error))
        return 3

    log_path = args.log_path or build_dir / "diagnostics.log"
    if not log_path.is_absolute():
        log_path = root / log_path
    stderr_log_path = log_path.with_name(f"{log_path.stem}.qemu.stderr{log_path.suffix}")
    log_path.parent.mkdir(parents=True, exist_ok=True)
    build_dir.mkdir(parents=True, exist_ok=True)
    command = [
        qemu_path,
        "-machine", "pc",
        "-cpu", cpu_model,
        "-m", "64M",
        "-kernel", str(kernel),
        "-display", "none",
        "-monitor", "none",
        "-serial", "stdio",
        "-no-reboot",
        "-device", "isa-debug-exit,iobase=0xf4,iosize=0x04",
    ]

    progress(f"CPU profile: {profile} (QEMU CPU model: {cpu_model})")
    progress("CPU compatibility checks: runtime feature validation is enabled")
    progress("QEMU startup: launching emulator")
    progress(f"waiting for kernel serial diagnostics (timeout: {timeout_seconds:g}s)")

    signal_received = [None]

    def request_shutdown(signum, _frame):
        if signal_received[0] is None:
            signal_received[0] = signum

    old_sigint = signal.signal(signal.SIGINT, request_shutdown)
    old_sigterm = signal.signal(signal.SIGTERM, request_shutdown)
    process = None
    selector = selectors.DefaultSelector()
    serial_buffer = bytearray()
    serial_log = bytearray()
    result_record = None
    result_time = None
    timed_out = False
    interrupt_status = None
    forced_hang = False
    start_time = time.monotonic()
    last_progress = start_time

    try:
        try:
            process = subprocess.Popen(
                command,
                cwd=root,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                bufsize=0,
                start_new_session=True,
            )
        except OSError as error:
            progress(f"QEMU startup failed: {error}")
            return 3

        progress(f"QEMU running (pid {process.pid})")
        with log_path.open("wb") as serial_log_file, stderr_log_path.open("wb") as stderr_log_file:
            for stream, kind in ((process.stdout, "serial"), (process.stderr, "stderr")):
                os.set_blocking(stream.fileno(), False)
                selector.register(stream, selectors.EVENT_READ, kind)

            while selector.get_map() or process.poll() is None:
                now = time.monotonic()
                elapsed = now - start_time

                if signal_received[0] is not None and interrupt_status is None:
                    interrupt_status = (
                        130 if signal_received[0] == signal.SIGINT else 143
                    )
                    label = "Ctrl+C" if interrupt_status == 130 else "termination signal"
                    progress(f"interrupted by {label}; stopping QEMU process group")
                    stop_process_group(process, kill_grace)

                if (
                    interrupt_status is None
                    and not timed_out
                    and process.poll() is None
                    and elapsed >= timeout_seconds
                ):
                    timed_out = True
                    progress(f"timed out after {timeout_seconds:g}s; stopping QEMU process group")
                    stop_process_group(process, kill_grace)

                if (
                    interrupt_status is None
                    and not timed_out
                    and result_time is not None
                    and process.poll() is None
                    and now - result_time >= 1.0
                ):
                    forced_hang = True
                    progress("QEMU did not exit after its final result; stopping it")
                    stop_process_group(process, kill_grace)

                wait_time = 0.2
                if not timed_out and interrupt_status is None:
                    wait_time = min(wait_time, max(0, timeout_seconds - elapsed))
                    if process.poll() is None and result_time is not None:
                        wait_time = min(wait_time, max(0, 1.0 - (now - result_time)))
                    wait_time = min(
                        wait_time,
                        max(0, progress_interval - (now - last_progress)),
                    )

                if selector.get_map():
                    events = selector.select(wait_time)
                else:
                    time.sleep(wait_time)
                    events = []
                if not events and process.poll() is None and interrupt_status is None:
                    if time.monotonic() - last_progress >= progress_interval:
                        progress(
                            f"QEMU still running after {time.monotonic() - start_time:.1f}s; "
                            "waiting for diagnostics"
                        )
                        last_progress = time.monotonic()

                for key, _ in events:
                    data = os.read(key.fileobj.fileno(), 4096)
                    if not data:
                        selector.unregister(key.fileobj)
                        key.fileobj.close()
                        continue

                    if key.data == "serial":
                        serial_log_file.write(data)
                        serial_log_file.flush()
                        serial_log.extend(data)
                        sys.stdout.buffer.write(data)
                        sys.stdout.buffer.flush()
                        serial_buffer.extend(data)
                        while b"\n" in serial_buffer:
                            line, _, remainder = serial_buffer.partition(b"\n")
                            serial_buffer = bytearray(remainder)
                            result = process_serial_line(line + b"\n")
                            if result is not None:
                                result_record = result
                                result_time = time.monotonic()
                    else:
                        stderr_log_file.write(data)
                        stderr_log_file.flush()
                        sys.stderr.buffer.write(data)
                        sys.stderr.buffer.flush()

            if serial_buffer:
                process_serial_line(bytes(serial_buffer))

        return_code = process.wait()
    except Exception as error:
        if process is not None and process.poll() is None:
            progress(f"runner error: {error}; stopping QEMU process group")
            stop_process_group(process, kill_grace)
        else:
            progress(f"runner error: {error}")
        return 3
    finally:
        selector.close()
        signal.signal(signal.SIGINT, old_sigint)
        signal.signal(signal.SIGTERM, old_sigterm)

    if interrupt_status is not None:
        progress(f"QEMU stopped; serial log preserved at {log_path}")
        return interrupt_status
    if forced_hang:
        progress(f"QEMU failed to exit after reporting {result_record}; log preserved")
        return 3

    status, label = diagnostic_status(return_code, serial_log, timed_out)
    progress(f"final result: {label} (QEMU status {return_code}, host status {status})")
    progress(f"serial log: {log_path}")
    progress(f"QEMU stderr log: {stderr_log_path}")
    return status


if __name__ == "__main__":
    raise SystemExit(main())
