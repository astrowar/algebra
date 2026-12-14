# SHC-LIM-01 — CPL-08 `squeeze_sin_linear` (src/calculus/limit_detail.cpp:508, gancho finite_limit:810)

**Hipótese (orquestrador, tratada como hipótese):** regra POR-FORMA enquanto a técnica geral
(série+termo-líder, já no repo em series.cpp `taylor()`/`truncate_to_order()`, explicitamente
NÃO consumida por limites — comentário limit_detail.cpp:~407 "Para monomio linear NÃO se
maquina serie") deixaria limites estruturalmente próximos em Ausência honesta.

**Veredito: VALIDADO-PARCIAL.** Todo valor publicado pelo gancho está CORRETO (verificação
independente mpmath dps=60, 0 DEFECTS), mas a vizinhança estrutural é ampla e cai em
Ausência honesta — incluindo formas que o próprio comentário da regra NÃO declara fora da classe.

## Evidência (probe .szwork/shc-lim/probe_shc_lim.cpp família A; saídas out_base.jsonl)
Gatilhos hoje (todos verificados OK):
- A01 sin(2x)/x@0=2; A03 sin(−x)/x@0=−1; A12 sin(x/2)/x@0=2⁻¹*; A19 sin(x/3)/x@0=3⁻¹*; A13 sin(a·x)/x@0=a (paramétrico).

Vizinhança AUSENTE (Unknown honesto; esperado numérico entre parênteses):
- **A02 sin(5x)/(3x)@0** (esperado 5/3) — denominador AGRUPADO pow(3x,−1): `absorb_factor`
  não desce na base de um Pow(·,−1) ⇒ regra cega a QUALQUER coeficiente racional≠1 no
  denominador escrito como divisão. Não é a fronteira do sinal negativo declarada (:~411).
- A17 sin(3x)/(7x) (3/7); A18 sin(7x)/(2x) (7/2); D03c sin(2x)/(2x)@0 (1) — mesma causa.
- **D03b 2·sin(x)/x@0** (esperado 2) — Mul aninhado: átomo Sin não é filho DIRETO do Mul topo
  (`find_single_sin` varre só args() de primeiro nível). Irmão direto de A01 com resultado oposto.
- A07 sin(2x)/sin(3x) (2/3); A08 sin(x)/sin(2x) (1/2) — dois átomos Sen (exclusão documentada).
- A09 tan(x)/x (1); A10 log(1+x)/x (1); A11 sin(x²)/x (0 — classe declarada fora);
  A15 cos(x)/x two-sided (DNE); A15a cos/x@0+ (+∞); A21 (1−cos x)/x² (1/2).
- A14 sin(2x)/x@2 — structural_zero exige eval exato; ausência honesta ✓ (sem palpite sen(2)/2).

Fronteira DECLARADA confirmada continua ausente (não regrediu, nunca publicou):
- A04 sin(x)/(−3x)@0 (−1/3) e A05 sin(2x)/(−x) (−2) → Unknown ✓ como documentado :~411.

**Contraste interno:** CPL-09 aceita denominador agrupado E negativo (B05 (eˣ−1)/(−2x)=−1/2
publicado!), CPL-08 não — assimetria de alcance entre irmãs (abaixo).

**Ablação (B2/B3):** desligando só o gancho CPL-08, exatamente 6 casos mudam
exists→unknown (A01, A03, A12, A19, A13, D03a); nenhum outro caso do conjunto de 55 muda
⇒ gancho isoladamente responsável pelos seus dispara-cases; rota racional geral NÃO substitui
nenhum deles (confirmado no build sem-CPL08). Patch: ablation_guards.patch (bloco CPL-08).

## Severidade
- **S3** (lacuna): vizinhança ampla em ausência honesta — comportamento seguro, completude baixa.
- **S4** (fragilidade): alcance depende da FORMA canônica do AST (Mul aninhado; Pow(·,−1)
  com base agrupada) —表达 matematicamente iguais caem dentro/fora conforme construção; e o
  comentário de fronteira declara apenas sinal-negativo, sub-declarando os pontos cegos reais.

## Proposal-if-any (não implementada)
Generalizar `absorb_factor` para recursively colapsar a base de Pow(base,−k) e achatar o Mul
topo antes de `find_single_sin` (diff mínimo ~linhas, cobre A02/A17/A18/D03b/D03c de uma vez).
Médio prazo: técnica série+lider consome o resto (A07–A11, A21).