# SHC-ALG-02 · apart() — SEMENTE (iii-b): **S1 CONFIRMADO** (+ camada docs/golden como componente separado)

**Atalho auditado:** pipeline `apart_tagged` (src/algebra/rational.cpp): `linear_shape` estrutural +
fallback `rational_linear_shape` (fatoração sobre Q via `ef::factorize`, l.160-195) + resíduos
cover-up + `proper_part`.

**Hipóteses:** (A) forma-casada só em polos simples pré-fatorados; (B) representações pow(den,-1)
vs div disparam caminhos diferentes.

## Veredito geral
- **(A) REFUTADO parcialmente:** a fatoração sobre Q é TÉCNICA GERAL compartilhada com `factor()`
  (try-division por raízes racionais): denominadores EXPANDIDOS decompoem (AP-07/08/15). Prova pela
  ABLAÇÃO B2 (`ablation_2_apart_qfactor.patch`): desligando o fallback, AP-07/08/09/15 caem para
  ausência honesta nomeada `pole_shape_unsupported` — nada vira ERRADO sem ele; o fallback carrega
  generalidade real. As ausências remanescentes são HONESTAS E NOMEADAS: polo múltiplo
  (`poles_not_distinct`/exponent≠1), fator não-linear irredutível (`pole_shape_unsupported`),
  polo simbólico (AP-04b forcando x → `pole_shape_unsupported`), numerador multivariado, grau>8
  (`degree_out_of_range`, kMaxPoleCount rational.cpp:36), dois símbolos (`no_unique_symbol`).
- **(B) REFUTADO:** div e pow(den,−1) normalizam para a MESMA AST (AP-09a/b `same-output`) — a
  representação não dispara caminho distinto; rf_from_expr canoniza antes de todo gate.

## ALG-001 — **S1 WRONG RESULT** (congela esta frente por decisão do despachante, §10)
**Entrada:** qualquer fração RACIONAL PRÓPRIA-de-grau violada (grau(num) ≥ grau(den)) com quociente
não-nulo. Ex.: `(x³+2x+1)/((x−1)(x−2)(x+3))` (num=demor+7x−5, quociente 1).

**Saída do motor:** `-1/(x−1) + 13/5·(x−2)⁻¹ − 8/5·(x+3)⁻¹` — **quociente +1 silenciosamente
descartado**; `apart_report` publica `failed=false, reason=null` (SUCESSO).

**Numeric-evidence (mpmath dps=60, verify_shc.py C8):** em x=4: saída 0.738095… vs original
1.738095…; diff EXATO = 1 = Q(x). Auto-teste do verificador válido (N1/N2 refutados).

**Causa-raiz (file:line):** `src/algebra/rational.cpp` `proper_part()` (~l.305-318): devolve
`step->second` (resto); o quociente `step->first` de `canon_poly_div` NÃO é propagado —
`apart_tagged` segue direto para `partial_fractions(*proper, …)` (~l.299-302). Resíduos calculados
do numerador ORIGINAL coincidem nos polos com os do resto, então a parte fracionária sai certa e
só Q(x) some — defeito silencioso.

**Camada DOCUMENTAL/GOLDEN — componente SEPARADO da lacuna (risco de propagação):**
- `tests/modules/algebra_simplify_rational_test.cpp:1092-1107`
  (`frontier_apart_gap_resolvido_des12f`): pin STRUCTURAL `add(pow(x,-1),mul(-2,pow(add(1,x),-1)))`
  + `check_pointwise` rotulado "valores EXATOS" contra referência `1/x − 2/(x+1)` que OMITE o
  quociente 1. Em x=2: pin −1/6 vs verdadeiro 5/6 (diff=1). ctest verde PORCAUSA da referência errada.
- `docs/reference/contrato_des12_identidade_vs_ausencia.md:62`: registra a decomposição
  "1/x − 2/(x+1) exato" como gap RESOLVIDO — cristaliza o comportamento errado como spec.
- **Risco:** quando alguém "corrigir" o produto (somar o quociente), ESTES pins/passos vão falhar e
  um futuro agente pode REVERTER o fix para "consertar" os testes. A correção deve vir COM os pins
  corrigidos no mesmo lote (golden :1101-1107 → referencia `1 + 1/x − 2/(x+1)`; contrato l.62
  anotado). Nada foi alterado nesta auditoria (report-only; frente congelada pelo despachante).

**Repro:** `.szwork/shc-alg/dbg5.exe` (dump in/apart), `p_apart.jsonl` AP-05/AP-16,
`python verify_shc.py` → C8 FAIL (intencional: confirma ALG-001; N1/N2 PASS de self-test).

**Severidade: S1** (resultado errado publicado sob SUCESSO em caminho central algébrico público;
mesma classe de SOLV-001). Alertado via agent_send interrupt; frente apart CONGELADA.