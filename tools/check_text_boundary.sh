#!/usr/bin/env bash
# Fronteira da borda textual: só src/internal/text.cpp pode conhecer facility de formatação.
#
# Por quê: a política "sem iostream no caminho embarcado" e a regra de como número vira caractere
# precisam ter UM dono. Enquanto quatro arquivos podiam abrir um stringstream ou chamar snprintf, a
# política era respeitada por convenção — qualquer um podia violá-la sem sinal. Este cheque falha se
# aparecer ostringstream/printf/snprintf/iostream fora do módulo, obrigando a decisão a passar pelo
# lugar certo (e, num alvo embarcado, pelo embedded_size.sh).
set -euo pipefail

MODULE='src/internal/text.cpp'

# Comentários citam os proibidos sem usá-los: o casamento roda sobre a linha sem a cauda de comentário.
strip_comments() { perl -pe 's{//.*$}{}'; }

# Remove o prefixo "arquivo:linha:" para que o teste de conteúdo não case com o próprio caminho.
drop_location() { perl -pe 's{^[^:]+:[0-9]+:}{}'; }

violations=$(grep -rn 'ostringstream\|std::cout\|std::cerr\|snprintf\|sprintf(' src --include='*.cpp' || true)
violations=$(printf '%s\n' "$violations" | grep -v "^$MODULE:" || true)
violations=$(printf '%s\n' "$violations" | strip_comments | drop_location | grep '[A-Za-z0-9_]' || true)

if [ -n "$(printf '%s' "$violations" | tr -d '[:space:]')" ]; then
  echo "FRONTEIRA TEXTUAL VIOLADA - use text::Buffer / text::format_fixed ($MODULE e o unico ponto):" >&2
  printf '%s\n' "$violations" >&2
  exit 1
fi

streams=""
for file in $(grep -rl '<sstream>\|<iostream>' src include --include='*.hpp' --include='*.cpp' || true); do
  if strip_comments < "$file" | grep -q '<sstream>\|<iostream>'; then
    streams="$streams $file"
  fi
done
if [ -n "$streams" ]; then
  echo "STREAM INCLUDE FORA DA BORDA:$streams" >&2
  exit 1
fi

count=$(grep -c 'snprintf' "$MODULE" || true)
guard=$(grep -c 'SYMMATH_NO_LIBC_FLOAT' "$MODULE" || true)
echo "fronteira textual ok: $count referência(s) a snprintf, todas em $MODULE; $guard guarda(s) por SYMMATH_NO_LIBC_FLOAT"
