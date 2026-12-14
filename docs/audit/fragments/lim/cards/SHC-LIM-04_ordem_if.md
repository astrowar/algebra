# SHC-LIM-04 — ORDEM-DE-IF em `finite_limit` (:782–846): exact_continuity → cancel → CPL-08 → CPL-09 → CPL-10 → split_rat/pole_route

**Hipótese (v-parcial):** algum caso onde uma regra EARLY publica valor DIFERENTE do que a rota
geral daria (conflito de precedência visível).

**Veredito: REFUTADA — nenhum conflito de valor encontrado em 58 casos + gêmeos.**

## Evidência
- Gêmeos D01/D01b ((x²−1)/(x−1)@1 em duas construções): ambos = 2 via camada exata/cancel;
  a rota geral daria o mesmo 2 (DNE-free) — concordância.
- D02 x·sin(x)/x@0: cancel() NÃO reduz fator simbólico → Unknown honesto (real 0); se o
  cancel reducesse, publicaria 0 (certo). Nenhuma rota publica valor errado.
- D03a/b/c: mesmo limite 2/2/1 por três formas — apenas a forma flat-with-divisao-simples dispara;
  as outras Ausentes (ver SHC-LIM-01). Ausência ≠ conflito: nenhuma forma publica valor diferente.
- D04 sin(2x)·eˣ/x@0 (real 2): disjunção de tipos mata CPL-08 E CPL-09 → Unknown honesto.
- Pré-precedência CPL-10 vs rota racional: C02/C09/D05 mostram o hand-off documentado funcionando
  (recusa no guard → rota racional responde ±∞ correto). Sem CPL-10 (build ablation), C01/C07/C10
  mantêm os MESMOS valores ⇒ wherever both routes fire, elas concordam.
- Disjunção estática CPL-08(Mul×Sin) vs CPL-09(Mul×Exp sobre Pow⁻¹) vs CPL-10(Add de dois Pow⁻¹)
  confirmada dinamicamente: nenhum caso muda de resposta entre builds com/sem cada gancho
  exceto nos próprios dispara-cases de cada regra (tabelas B3 dos cards 01–03).

## Severidade
**OK.** Nota S4 já registrada nos cards 01/02: a fragilidade real detectada não é ordem-de-if,
e sim dependência de FORMA-AST (Mul aninhado / Pow agrupado) que controla ALCANCE das regras.