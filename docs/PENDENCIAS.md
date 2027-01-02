# Registro unificado de pendências — apenas itens abertos

**Atualizado 28/dez/2026 (HEAD `c1fc36ba`, versão 0.5.0).** Este arquivo contém
**somente** o que segue aberto. Itens fechados foram removidos — o histórico
completo está no `git log` e nos relatórios de auditoria referenciados em cada
linha. `[~]` = parcial (o residual é o que falta).

**Total: 25 parciais · 0 abertos · 0 fechados neste arquivo.**

> Atualização (2027-01-02, HEAD `8c5b91dc`): estado das suítes
> re-medindo — biblioteca **62/62** e UI/REPL **563/563** em CTest.
> Os itens abaixo não foram re-auditados um a um nesta data; o
> cabeçalho de 28/dez segue sendo a última revisão item a item.

| Estado | ID | Pendência — residual (o que falta) | Fonte |
|---|---|---|---|
| [~] | C-G01 | Otimização com restrições — gradientes não-exatos, fronteiras não-diádicas | B1 |
| [~] | C-G02 | Integrais sem primitiva elementar — Risch geral (funções algébricas de grau ≥ 5, logaritmos em torres, construção de primitiva) | B2 |
| [~] | C-F17 | Recorrências com raízes em `Q(√d)` — dois residuais quadráticos | §23 |
| [~] | C-F20 | `BesselJ`/`BesselY` e `residue` — CSE (sem nó `Let`/`Block`), séries não-terminantes em ambas as formas, `ₚF_q` não-terminante | §28 |
| [~] | Q-04 | Verificação automatizada de `algorithm_support_matrix.md` — famílias reservadas sem construtor (`numeric.special_function`, `linear_algebra.tensor`, `quantum.*`) e alegações semânticas Preserved/Genérico/NotApplicable | NODEIDENTITY §H |
| [~] | Q-05 | Funções sem `///` — 481 funções internas (`src/`) ainda sem doc | `docs/function_census/undocumented.md` |
| [~] | Q-08 | Perfil de suporte auto-gerado por `NodeIdentity` — 6 identidades sem representante (só famílias reservadas: `numeric.special_function`, `linear_algebra.tensor`, `quantum.*`) e alegações semânticas Preserved/Genérico/NotApplicable | passo2 §20 |
| [~] | L-MATCHER | Matcher de expressões — AC-group/ACU, unificador bilateral, orçamento de busca | `docs/matcher_redesign.md` |
| [~] | L-DEC-STACK | 5 stubs — só `LimitMultivariate` segue stub | `README.md:278,284` |
| [~] | L-LIMITS | Limites com coeficientes simbólicos — D19 delta de Dirac | `docs/design_falha_limites_mono_variavel.md:4` |
| [~] | L-G2G3 | Desigualdades decidíveis e `Indeterminate` — publicação de `1/0`, `0/0`, `0^0` segue DEC-13 (decisão de publicação pendente) | `docs/audit_repl_eval_fold.md:189` |
| [~] | L-DEC-FUT-05 | OAD-105/106/107 + PV transcendental — argumentos de grau ≥ 26, ordens > 255, indefinitos (não-PV) | `docs/audit_ode_cycle.md:468` |
| [~] | L-API-SIG | Unificar faces numéricas em `NumericalResult` — ponte `OdeSolution` e migração de retornos (espera D-06) | `docs/api_map.md:45` |
| [~] | L-LIB-AUDIT | Ataque P0–P3 do `lib_content_audit` — P1–P3 (decisão A foi só P0); D11 residual | `docs/lib_content_audit.md` §8 |
| [~] | L-FLAT | `match_flat` opt-in — aridade > 3 e fusão de coeficientes de `Mul` no passo de simplify | `docs/patterns_wolfram_replica.md:54` |
| [~] | L-STRINGS | `CanonAtoms` / `intec_closure` — P2/P3; `intec_closure` não aprovado | `docs/politica_strings.md:74` |
| [~] | L-INT-SZ-5 | INT-SZ-5 (gating por compile-definition) e R3 — espera meta de tamanho definida | `docs/size_ledger.md:195,289` |
| [~] | L-COMPLEX | Complexo — integrandos não-racionais | `docs/analise_complex_como_valor.md:92–104` |
| [~] | L-ROWS | Remoção gradual de `row_*` — 5 `row_*` medidos load-bearing (0 removidos); re-medição de ROM pendente de build embed | `evidence/audit_row/relatorio_auditoria_rows.md` §5 |
| [~] | L-COV | Mudança de variáveis, Green/Stokes/Gauss, Lagrange — domínios Gauss/Stokes gerais | `docs/design/api_propostas_calculo.md:876,1008` |
| [~] | L-INEQ | Desigualdades — slices só de casos reais (critério de parada e pin de Motzkin já fixados) | `docs/desigualdades.md:107,280` |
| [~] | L-SHC | Specs `k*Landado=false` — SHC-158 segue `false` | `docs/tests/algebra.md:527,707,1010` |
| [~] | L-ODE-NUM | EDO numérico — BDF multistep genérico, `ImplicitRungeKutta`, extrapolação (recusam `NotSupported`) | `docs/tests/ode_avancado_numerico.md:63–106` |
| [~] | L-CORE-DEC | Recalibrar teto de stack-budget; escaping — bisseção dinâmica de HWM em xtensa | `docs/tests/core.md:572,730` |
| [~] | L-QUANTICO | Bessel / parabólicas cilíndricas `D_ν` — `B` simbólico livre na forma escalada | `docs/quantico_1d.md:96` |
