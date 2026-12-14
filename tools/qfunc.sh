#!/bin/bash
# uso: tools/qfunc.sh <arquivo> <linha> [grep-regex]  -- mostra funcao do fonte e asm filtrado
f=$1; n=$2; re=${3:-.}
sig=$(awk -v n=$n 'NR<=n && /^[A-Za-z].*::.*\(/{l=$0} END{print l}' $f)
fsig=$(awk -v n=$n 'NR<=n && /^[A-Za-z_][A-Za-z0-9_ \*&:<>]*[ \*&][A-Za-z_0-9]+\(.*\)[ ]*$/ && !/;/{l=NR":"$0} END{print l}' $f)
echo "FUNC: $sig"
cls=$(echo "$sig" | sed -E 's/.*[ \*&]([A-Za-z0-9_]+)::([A-Za-z0-9_~]+)\(.*/\1 \2/')
c=${cls% *}; m=${cls#* }
sym=$(grep -E "^[0-9a-f]+ <${m}__[0-9]*${c}[A-Za-z0-9_]*>:" /tmp/all.asm | head -1 | sed -E 's/.*<(.*)>:/\1/')
echo "SYM: $sym"
[ -z "$sym" ] && exit
a=$(grep -n "^[0-9a-f]* <$sym>:" /tmp/all.asm | cut -d: -f1)
sed -n "$a,$((a+3000))p" /tmp/all.asm | awk 'NR>1&&/^[0-9a-f]+ </{exit} {print}' | cut -f1,3 | grep -E "$re"
