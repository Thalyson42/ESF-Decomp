#!/bin/bash
# uso: tools/asmops.sh <prefixo_simbolo> [regex_extra]  -- lista operacoes chave do asm de uma funcao (/tmp/all.asm)
a=$(grep -n "^[0-9a-f]* <$1[A-Za-z0-9_]*>:" /tmp/all.asm | grep -v plt | head -1 | cut -d: -f1)
[ -z "$a" ] && { echo "simbolo nao encontrado"; exit 1; }
sed -n "$a,$((a+1500))p" /tmp/all.asm | awk 'NR>1&&/^[0-9a-f]+ </{exit} {print}' | cut -f1,3 | grep -E "\],0x|push +0x[0-9a-f]{1,3}$|call |\+0x(198|144|1e0|108|10c|2d0|2d4|104)\]|\[ebx\+0x1e34\]|ret${2:+|$2}"
