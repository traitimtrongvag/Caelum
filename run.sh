#!/bin/bash

if [ ! -f build/caelum.elf ]; then
    echo "Error: build/caelum.elf not found"
    echo "Run ./build.sh first"
    exit 1
fi

echo "Starting Caelum in QEMU..."
echo "Press Ctrl+A then X to exit QEMU"
echo ""

qemu-system-i386 -kernel build/caelum.elf -serial stdio
