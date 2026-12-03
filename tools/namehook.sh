#!/bin/bash
# src/namehook.s -> src/namehook.h (code bytes for the names lookup cave at RVA 0xE803400)
set -euo pipefail
cd "$(dirname "$0")/.."
export PATH=/opt/homebrew/opt/llvm/bin:/opt/homebrew/opt/lld/bin:$PATH
mkdir -p build
clang --target=x86_64-unknown-elf -c src/namehook.s -o build/namehook.o
ld.lld -T tools/namehook.ld build/namehook.o -o build/namehook.elf
llvm-objcopy -O binary -j .text build/namehook.elf build/namehook.bin
python3 -c "b=open('build/namehook.bin','rb').read();open('src/namehook.h','w').write('/* Generated from namehook.s by tools/namehook.sh */\nstatic const unsigned char NAME_CODE[]={'+','.join(hex(x) for x in b)+'};\n')"
llvm-objdump -d build/namehook.elf | tail -n +7
