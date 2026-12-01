#!/bin/sh
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 clang-retro contributors
#
# Count how much of the reference API (tools/svr4-api.txt) a program can
# use with the sysroot. Refer to docs/completeness.md.
#
#   LLD=ld.lld ./tools/completeness.sh SYSROOT [-v]
#
# A name counts when ld.lld can link a static program that uses it with
# crt1.o, libc.a and the builtins: the name and all that it needs are in
# the libraries. -v also lists the names that do not link.
set -e
root=${1:?usage: completeness.sh SYSROOT [-v]}
verbose=$2
LLD=${LLD:-ld.lld}
lib=$root/usr/lib
dir=$(cd "$(dirname "$0")" && pwd)
out=$(mktemp)
trap 'rm -f "$out"' EXIT

# Write "area<TAB>name<TAB>1" or "...<TAB>0" for each reference name.
area=
while read -r line; do
  case $line in
    '#'* | '') continue ;;
    '['*']') area=${line#[}; area=${area%]}; continue ;;
  esac
  for name in $line; do
    if "$LLD" -m elf_i386 -static -e 0 --defsym main=0 -u "$name" \
        "$lib/crt1.o" "$lib/libc.a" "$lib/libm.a" \
        "$lib/libclang_rt.builtins.a" -o /dev/null >/dev/null 2>&1 &&
       "$LLD" -m elf_i386 -static -e 0 --defsym main=0 -u "$name" \
        "$lib/crt1.o" "$lib/libc.a" "$lib/libm.a" \
        "$lib/libclang_rt.builtins.a" --trace-symbol="$name" \
        -o /dev/null 2>/dev/null | grep -q 'definition of'; then
      ok=1
    else
      ok=0
    fi
    printf '%s\t%s\t%s\n' "$area" "$name" "$ok"
  done
done <"$dir/svr4-api.txt" >"$out"

awk -F '\t' -v verbose="$verbose" '
  !($1 in total) { order[++n] = $1 }
  { total[$1]++; if ($3) found[$1]++; else miss[$1] = miss[$1] " " $2 }
  END {
    printf "| %-26s | %5s | %5s | %4s |\n", "Area", "Found", "Total", "%"
    printf "|%s|%s|%s|%s|\n", "----------------------------", "------:", "------:", "-----:"
    for (i = 1; i <= n; i++) {
      a = order[i]
      printf "| %-26s | %5d | %5d | %3d%% |\n", a, found[a], total[a], 100 * found[a] / total[a]
      F += found[a]; T += total[a]
    }
    printf "| %-26s | %5d | %5d | %3d%% |\n", "**All**", F, T, 100 * F / T
    if (verbose)
      for (i = 1; i <= n; i++)
        if (order[i] in miss) printf "\nNot linked in %s:%s\n", order[i], miss[order[i]]
  }
' "$out"
