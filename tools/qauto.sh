#!/bin/bash
# uso: tools/qauto.sh <arquivo> <linha>...  -- para cada linha, mostra funcao e asm com os offsets citados
f=$1; shift
for n in "$@"; do
  line=$(sed -n "${n}p" $f)
  offs=$(echo "$line" | grep -oE "0x[0-9a-fA-F]{2,4}" | sort -u | sed -E 's/0x0*/0x/' | paste -sd'|')
  echo "=== $f:$n  $(echo "$line" | cut -c1-140)"
  [ -n "$offs" ] && tools/qfunc.sh $f $n "\+(${offs})\]|,(${offs})$" | head -${LIM:-8} || tools/qfunc.sh $f $n "XXXXXX" | head -2
done
