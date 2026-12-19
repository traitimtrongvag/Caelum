# Caelum

[![Build Status](https://github.com/traitimtrongvag/Caelum/actions/workflows/build.yml/badge.svg)](https://github.com/traitimtrongvag/Caelum/actions/workflows/build.yml) [![Test Status](https://github.com/traitimtrongvag/Caelum/actions/workflows/test.yml/badge.svg)](https://github.com/traitimtrongvag/Caelum/actions/workflows/test.yml)

Caelum is an experimental educational kernel project focused on low-level programming and kernel development. It is an early-stage learning project, not a complete or production-ready operating system.

## Current Experiments

- A 32-bit x86 kernel using Assembly, C, Rust, and C++
- Early boot, descriptor tables, interrupt handling, and PIC remapping
- Experimental memory-management components, including paging and allocators
- Basic keyboard, timer, VGA terminal, and serial support
- A small interactive shell and introductory task-management code
- Basic power-management experiments

## Architecture

The kernel combines several languages:

- Assembly: boot and low-level hardware routines
- C: kernel core
- C++: selected drivers and logging
- Rust: memory-management components

## Building

Prerequisites:
- NASM assembler
- GCC/G++ with 32-bit multilib support
- Rust toolchain (install i686-unknown-linux-gnu target)
- GNU ld linker
- QEMU for testing

Install Rust target:
```bash
rustup target add i686-unknown-linux-gnu
```

Build the kernel:
```bash
./build.sh
```

Run in QEMU:
```bash
./run.sh
```

Or use Make:
```bash
make
make run
```

## Project Structure

```
boot/           Multiboot bootloader (Assembly)
kernel/         Core kernel (C)
driver/         Device drivers (C++)
rust_module/    Memory manager (Rust)
docs/           Technical documentation
```

## Documentation

See the `docs/` directory for detailed technical information:

- Boot process and initialization
- Memory layout and allocation
- Build system and linking
- API reference
- ABI compatibility

## Learning Objectives

The project is intended to support learning about:

- x86 protected mode programming
- Cross-language linking and FFI
- Freestanding code without standard libraries
- Memory management fundamentals
- VGA text mode driver implementation

## License

See `LICENSE`. Caelum is provided as an educational and experimental project.

## Resources

- OSDev Wiki: https://wiki.osdev.org
- Intel x86 manuals
- System V i386 ABI specification