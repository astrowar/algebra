# Pretty round-trip (BUG-1) — progresso da correção

Branch v2. Missão: tmp/repl_bug_report.md BUG-1 — pretty não round-trips para potências/raízes
de base racional. Status: CORRIGIDO, suites verdes (raiz 17/17; ui adapter 68/68).

## Regra implementada (ui/src/render_pretty.c)

A gramática de ENTRADA (ui/src/parser.c) lê '/' como operador binário LEFT-ASSOC e o token NUM
nunca contém '/'. A face canônica publica racionais como token único ('2/5', src/internal/text.cpp
Buffer::rational). Logo um token '2/5' solto é reparseado com outra árvore:
medido antes do fix — `2/5^1/2` → ((2/5)^1)/2 = 1/5; `simplify(2/5^1/2)` → 2*10^(-1).

Regra de precedência (guardas leaf_num_has_slash / leaf_num_begins_with, atravessando PK_GROUP):
- BASE de ^: parênteses se o folha-span numérico contém '/' OU começa com '-'
  (`pow(-3,x)`: '-3^x' se lê -(3^x); `pow(2/5,1/2)` → `(2/5)^(1/2)`).
- EXPOENTE de ^: parênteses se contém '/' ou começa com '-' (extende o [POW-SIGN] existente).
- DENOMINADOR de /: parênteses se contém '/' ('a/(2/5)' ≠ 'a/2/5'); sinal negativo dispensa
  ('a/-2' liga o '-' ao unary corretamente).

Posições NÃO mudadas (verificadas uma a uma contra a gramática de entrada):
- Fator de produto fracionário ('1/2 * x'): '/' e '*' mesma precedência, left-assoc ⇒
  (1/2)*x ✓ — goldens existentes intactos.
- Fração dentro de argumento de função/aritmética ('arctan(1/2)', 'y - 1/2 * x'): valor preservado.
- Termo negativo de soma ('-1/2'): unary binda no lugar certo.

## Provas (RED → GREEN)

- RED manual pré-fix: `dsolve(D(y,x,2)+0.4*y==0,y)` publicava `cos(2/5^1/2 * x)`;
  `simplify(2/5^1/2)` → `2 * 10^(-1)`; `eq((2/5^1/2)^2,2/5)` → falso (binário antigo, HEAD limpo).
- RED pin (a): ui/tests/test_roundtrip_pretty.cpp — teste de PROPRIEDADE: catálogo de 13 casos
  (formas reais do corpus 37 + bases/expoentes racionais + regressões verdes) passa por
  format → sm_render_pretty → sm_parse+conversão local e exige equivalent(original, reparse).
  Pré-fix: 6 falhas nas formas genuinamente quebradas; pós-fix: 13/13.
- RED pin (b): corpus 37_dsolve_freq_irracional atualizado pós-fix
  (`cos((2/5)^(1/2) * x) * C1 + sin((2/5)^(1/2) * x) * C2`), justificativa escrita no INDEX.md.
- Round-trip medido no próprio REPL pós-fix: `numv(cos((2/5)^(1/2)))` → ~0.806578 = cos(√0.4) ✓.
- Goldens novos em ui/tests/test_render_pretty.c (test_roundtrip_parentheses, 10 pares).
- Suíte raiz ctest: 17/17. ui/build-adapter ctest: 68/68 (era 67; +test_roundtrip_pretty).
- tools/check_internal_strings.sh: OK (nenhum std::string novo; fix é C99 puro em ui/).

## Saídas antes/depois (casos afetados)

| canon | antes | depois |
|---|---|---|
| pow(2/5,1/2) | 2/5^1/2 | (2/5)^(1/2) |
| cos(mul(pow(2/5,1/2),x)) | cos(2/5^1/2 * x) | cos((2/5)^(1/2) * x) |
| pow(2,1/2) | 2^1/2 | 2^(1/2) |
| pow(1/2,x) | 1/2^x | (1/2)^x |
| pow(-1/3,x) | -1/3^x | (-1/3)^x |
| pow(-3,x) | -3^x | (-3)^x |
| div(a,2/5) | a/2/5 | a/(2/5) |

Nenhum outro golden do corpus mudou (verificados: 04–47 usam expoentes inteiros/negativos já
parentizados ou frações fora de ^.

## [ADIADO] — registrado, fora do escopo deste fix (regra do dono contra bloqueio)

1. **Transporte de fração colada**: o adaptador converte 'a/b' via operator/, que o núcleo
   representa como mul(a,pow(b,-1)) — MESMO objeto matemático de Rational(a,b), mas a
   canonização atual não dobra nem prova equivalente entre as formas
   (medido: equivalent(mul(1,pow(2,-1)), rational(1,2)) → false;
   eq((2^(1/2))^2, 2/5...) segue <decidido> falso mesmo pós-fix, enquanto eq((1/2)^2,1/4) →
   verdadeiro). É território de poly_canon/equivalence — DONO central; não tocado. Consequência
   prática nil para BUG-1: o texto colado AVALIA certo (numv medido acima); só o decisor eq
   continua sem prova para potência de expoente fracionário. Motivo do adiamento: exigir
   coordenação poly_canon para um defeito cuja face (renderer) está corrigida e provada.
2. **Comparação estrutural estrita no teste de propriedade**: usado equivalent() (zero na
   diferença canonicizada), não operator== — pelo item 1, árvores matematicamente idênticas
   podem ter representações diferentes após reparse de tokens fracionários. O critério da
   missão ("equivalência/simplificação-zero-diferença") é atendido por equivalent().