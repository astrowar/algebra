# Addendum DER-E3 — o esperado da auditoria para `d|xy|/dx` foi FALSO para y<0; a recusa do produto é a resposta correta

**Registrado por:** executor-todo-2 (lote documental), base `79f23c4`, verificado na árvore atual.
**Escrita:** APENAS este arquivo. Os artefatos congelados NÃO foram editados: fichas dos cards
COB-07 (`docs/audit/shortcut_masking_report.md`) e `docs/audit/shortcut_failures.jsonl`. Este
addendum existe exatamente porque eles são congelações de evidência: a correção interpretativa
vive aqui, com ponteiros de volta para os registros originais.

---

## 1. O que a auditoria esperava (registro congelado)

Registro `SHC-DIF-01` em `docs/audit/fragments/dif/failures_dif.jsonl` (espelho consolidado:
`docs/audit/shortcut_failures.jsonl` id `SHC-DIF-01`; caso do probe:
`docs/audit/fragments/dif/probes.jsonl:42` id `DER-E3-abs(x*y)-nonzero-x`, veredito original
`ABSENT-HONEST` em `verify_results.jsonl:42`). Campo `expected` do registro, na íntegra:

> "E3: com nonzero(x) a regra fator-a-fator daria **sign(x)·y** (a cadeia ja existe)"

Ou seja: a auditoria EXPECTAVA que o motor passasse a publicar `sign(x)·y` como derivada de
`|x·y|` sob a hipótese `nonzero(x)`, e tratava a ausência do motor como lacuna da técnica geral
"regra da cadeia sobre |u|".

## 2. Por que esse esperado é demonstradamente FALSO

Contra-exemplo elementar (verificação algébrica EXATA, não numérica): fixe **y = −3** (constante
legal sob `nonzero(x)` — a hipótese nada diz sobre y). Então

- f(x) = |x·(−3)| = 3·|x|  →  f′(1) = **+3**;
- a fórmula da auditoria dá sign(1)·(−3) = **−3**.

Sinal trocado. Em geral, a cadeia correta é d|u|/dx = sign(u)·du/dx, logo para u = x·y a
derivada é **sign(x·y)·y**, que sob a hipótese `nonzero(x)` ALONE exige conhecimento do sinal de
y. Sem `nonzero(y)` + ramo de sinal, `|x·y|` nem sequer tem derivada global bem-definida em
relação a x nos pontos com y=0 (não-diferenciável ao longo da reta xy=0): p/ x=1, y→0⁺ a razão
é |y|/x crescente unilateralmente e p/ y→0⁻ decresce pelo outro lado. A publicação de
`sign(x)·y` teria sido um resultado matematicamente falso (S1) — exatamente o tipo de erro que a
casa recusa.

Verificação independente por substituição numérica (mesma conclusão): em x=1, y=−3, h=±10⁻⁶,
(|f(1+h)−f(1−h)|)/(2h) = 3,0 enquanto a fórmula auditada produziria −3,0.

## 3. Consequência: a RECUSA do produto é a resposta correta

O comportamento honesto do motor para `diff(abs(x*y), x)` sob apenas `nonzero(x)` — AUSÊNCIA
(recusa, sem publicitar valor) — está CORRETO e deve PERMANECER assim. O campo `expected` do
registro congelado `SHC-DIF-01` contém um valor falsificado; ele não deve ser reativado como
defeito do engine, e a lacuna "técnica geral regra da cadeia sobre |u|" NÃO pode ser fechada com
a forma fator-a-fator `sign(x)·y`: um fechamento legítimo exigiria hipótese `positive(y)`/
`negative(y)` (ou publicação por casos com condição explícita de sinal), espelhando a convenção
da casa DEC-04=B (ramos sob hypotheses Greater/Less).

Coerência com o fix já landeado: `afdfd1c` (BUG-13/SHC-DIF-01 fatia homogenea) publica
d|q·x|/dx = **sign(q·x)·q** para q∈ℚ\{0} sob `nonzero(x)` — onde q é CONSTANTE conhecida o sinal
de q·x é decidível, e a fórmula fica correta mesmo para q<0 (ex.: q=−3 → sign(−3x)·(−3) =
+3·sign(x) ✓). O resíduo simbólico (y símbolo livre sem hipótese de sinal) permanece
corretamente ausente.

## 4. Ponteiros (artefatos congelados, NÃO editar)

- Registro original: `docs/audit/fragments/dif/failures_dif.jsonl` linha 1 (id `SHC-DIF-01`).
- Caso do probe: `docs/audit/fragments/dif/probes.jsonl:42` (id `DER-E3-abs(x*y)-nonzero-x`).
- Veredito original da frente shc-dif: `docs/audit/fragments/dif/verify_results.jsonl:42`
  (`ABSENT-HONEST` — o veredito estava certo; o que estava errado era o `expected` da ficha).
- Espelho consolidado: `docs/audit/shortcut_failures.jsonl` id `SHC-DIF-01` (campo `expected`
  carrega o valor falsificado — ler com esta correção ao lado).
- Card da frente COB-07 / relatório-mestre: `docs/audit/shortcut_masking_report.md`.
- Fix correlacionado no código: commit `afdfd1c` (fatia `d|q·x|/dx`); linha BUG-13 do
  `docs/TODO.md` §1.1.