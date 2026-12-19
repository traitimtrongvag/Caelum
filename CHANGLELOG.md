# Changelog

All notable changes to the [Caelum](https://github.com/traitimtrongvag/Caelum) project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

Reliability and regression-testing improvements for the 32-bit x86 diagnostic kernel.

### Added

- #32: Added deterministic boot diagnostics and regression tests for core kernel subsystems.
- #32: Added generic i586 and Intel Core i3-4005U-compatible CPU profiles.
- #32: Added CPU feature detection and validation for the required FPU and SSE capabilities.

### Fixed

- #32: Corrected Multiboot argument handling and validated the boot magic value.
- #32: Hardened GDT descriptor validation while allowing the CPU-managed accessed bit.
- #32: Rejected NaN and infinite QEMU timeout values.
- #32: Fixed QEMU diagnostics execution and process cleanup, including timeout and interruption handling.

### Changed

- #32: Unified QEMU diagnostics execution through a shared Python runner with streamed serial output, structured status reporting, and persistent logs.
- #32: Standardized diagnostic records and exit codes for automated regression testing.
