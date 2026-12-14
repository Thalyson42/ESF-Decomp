#!/bin/bash
# uso: tools/qfree.sh <arquivo> <linha> [regex]  -- como qfunc, mas para funcao livre (nome__F...)
f=$1; n=$2; re=${3:-.}
l=$(awk -v n=$n 'NR<=n && /^[A-Za-z_].*[ \*&][A-Za-z_0-9]+\(.*\)[ ]*(\{.*)?$/ && !/;[ ]*(\/\/.*)?$/ && !/^(if|for|while|switch|return|else)/{x=NR":"$0} END{print x}' $f)
echo "FUNC: $l"
name=$(echo "$l" | sed -E 's/^[0-9]+://; s/\(.*//; s/.*[ \*&]//')
sym=$(grep -E "^[0-9a-f]+ <${name}__F[A-Za-z0-9_]*>:" /tmp/all.asm | head -1 | sed -E 's/.*<(.*)>:/\1/')
echo "SYM: $sym"
[ -z "$sym" ] && exit
a=$(grep -n "^[0-9a-f]* <$sym>:" /tmp/all.asm | cut -d: -f1)
sed -n "$a,$((a+3000))p" /tmp/all.asm | awk 'NR>1&&/^[0-9a-f]+ </{exit} {print}' | cut -f1,3 | grep -E "$re"
