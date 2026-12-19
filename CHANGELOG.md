# Changelog

Notable changes to Caelum are recorded here. Entries describe changes that
landed in the repository; “planned” work does not belong in this file.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
There is no released version entry yet.

## [Unreleased]

### Added

- [#32](https://github.com/traitimtrongvag/Caelum/pull/32) introduced the
  diagnostic boot flow and behavioral checks for the heap, paging, physical
  page allocator, in-memory VFS, CPU probes, and C/C++ ABI boundary.
- [#32](https://github.com/traitimtrongvag/Caelum/pull/32) added the
  `generic` i586 and `i3-4005u` CPU profiles, CPUID checks, and early FPU/SSE
  initialization.
- [#32](https://github.com/traitimtrongvag/Caelum/pull/32) added structured
  serial results, a QEMU runner with streamed output and cleanup, and runner
  regressions.

### Changed

- [#32](https://github.com/traitimtrongvag/Caelum/pull/32) made Make and
  CMake invoke the shared build and diagnostic workflow.
- [#32](https://github.com/traitimtrongvag/Caelum/pull/32) documented the
  fixed memory layout, test scope, and unsupported subsystems.
- Reworked the documentation around the implemented boot path, diagnostic
  contract, interfaces, and known limits; added a writing guide for future
  contributors.

### Fixed

- [#32](https://github.com/traitimtrongvag/Caelum/pull/32) corrected the
  Multiboot argument order and checks the boot magic before subsystem setup.
- [#32](https://github.com/traitimtrongvag/Caelum/pull/32) validates GDT
  descriptors while allowing the processor-set accessed bit, and rejects
  non-finite runner timeout values.
