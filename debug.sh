#!/bin/bash

if [ ! -f build/caelum.elf ]; then
    echo "Error: build/caelum.elf not found"
    exit 1
fi

echo "Starting Caelum in debug mode..."

qemu-system-i386 \
    -kernel build/caelum.elf \
    -serial stdio \
    -d int,cpu_reset \
    -no-reboot \
    -no-shutdown
