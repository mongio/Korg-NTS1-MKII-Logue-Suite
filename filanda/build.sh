#!/usr/bin/env bash
# Requires Zig 0.13.0 (pip install ziglang==0.13.0)
# First argument is path to logue-sdk/platform/nts-1_mkii or the bundled subset.
set -euo pipefail
sdk="${1:-sdk}"
mkdir -p build
# Skip unused optional waveform / float-math helpers in this freestanding build.
opts=(-target thumb-freestanding-eabihf -mcpu=cortex_m7+vfp4d16sp -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -fPIC -ffreestanding -fno-stack-protector -O2 -g0 -DNDEBUG -D__osc_api_h -D__float_math_h -I"$sdk/common")
python -m ziglang cc "${opts[@]}" -std=c11 -c header.c -o build/header.o
python -m ziglang c++ "${opts[@]}" -std=c++11 -fno-rtti -fno-exceptions -fvisibility-inlines-hidden -c unit.cc -o build/unit.o
sed '/^    \*(.fini_array/i\    *(.ARM.exidx* .ARM.extab* .eh_frame*)' "$sdk/ld/rules.ld" > build/rules.ld
python -m ziglang ld.lld -m armelf -shared --entry=0 --no-undefined --hash-style=sysv -Bsymbolic -z max-page-size=4 -s -Lbuild -T "$sdk/ld/unit.ld" build/header.o build/unit.o -o Filanda.nts1mkiiunit
