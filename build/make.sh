#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
clang --target=x86_64-pc-windows-msvc -ffreestanding -fno-stack-protector -fno-builtin -Os -funwind-tables -Wall -Werror -c Windows/viewer.c -o "$tmp/viewer.obj"
cat Windows/imports.txt Windows/net_imports.txt > "$tmp/imports.txt"
python3 build/link.py "$tmp/viewer.obj" "$tmp/imports.txt" Windows/QuickNotes.exe
