#!/usr/bin/env bash
# Host tests. Needs g++, mkfs.fat and sfdisk.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
sed -n '/^\/\/ --- FAT boot sector/,/^\/\/ --- end FAT boot sector/p' source/Controls/PartitionHandle.cpp > "$tmp/fat-body.inc"
grep -q IsFatBootSector "$tmp/fat-body.inc"
g++ -Wall -fsanitize=address,undefined -I "$tmp" tests/fat-boot-sector.cpp -o "$tmp/t"
truncate -s 600M "$tmp/plain32"; mkfs.fat -F 32 "$tmp/plain32" >/dev/null
truncate -s 64M "$tmp/plain16"; mkfs.fat -F 16 "$tmp/plain16" >/dev/null
truncate -s 600M "$tmp/mbr"; echo '2048,,c,*' | sfdisk -q "$tmp/mbr"
mkfs.fat -F 32 --offset 2048 "$tmp/mbr" >/dev/null
truncate -s 600M "$tmp/gpt"; echo '2048' | sfdisk -q -X gpt "$tmp/gpt"
"$tmp/t" "$tmp/plain32" 1 "$tmp/plain16" 1 "$tmp/mbr" 0 "$tmp/gpt" 0
