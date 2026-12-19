.PHONY: all build test run diagnostics runner-tests debug clean help

PROFILE ?= generic

all: build

build:
	bash ./build.sh "$(PROFILE)"

test: build runner-tests diagnostics
	@if [ "$(PROFILE)" = "i3-4005u" ]; then \
		bash ./tests/cpu-profile-reject.sh; \
	fi

runner-tests:
	bash ./tests/diagnostics-status.sh
	bash ./tests/gdt-validation.sh
	python3 ./tests/runner-regression.py

diagnostics: build
	bash ./run.sh "$(PROFILE)"

run: diagnostics

debug: build
	bash ./debug.sh "$(PROFILE)"

clean:
	rm -rf build
	cd rust_module && cargo +nightly clean

help:
	@printf '%s\n' \
		'build       Build the diagnostic kernel' \
		'diagnostics Boot in QEMU and run diagnostics' \
		'debug       Start QEMU paused for GDB on :1234' \
		'clean       Remove generated build artifacts'
