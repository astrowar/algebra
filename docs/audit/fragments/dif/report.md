# Relatório executivo — AUDITORIA-ATALHOS / FRENTE DERIVADAS (worker shc-dif) · RETOMADA PÓS-TRAVA

**Auditado:** worktree `C:/dev/algebra-shc-dif` detached @ **467de06** (`git status --short` = só
`?? .szwork/` ⇒ produto intacto; **nenhum** patch de ablação nesta frente — não foi necessária).
Base da auditoria e de todo file:line deste relatório: `467de06`.

## 1. Estado final da frente

| Item | Valor |
|---|---|
| Fichas | **10** — `cards/SHC-DIF-01..10_*.md` |
| Fragmento de falhas | **10 registros** `failures_dif.jsonl` (schema espelhando `docs/audit/failures.jsonl`, campo extra `front`) |
| Casos processados | **69/69** do `.szwork/shc-dif/probes.jsonl` (8 famílias A/B/C/D/E/F/G/H) |
| Vereditos | **OK 47 · OK(exact-evidence) 1 · OK(numeric-evidence) 2 · ABSENT-HONEST 14 · SKIP 4 · BLOQUEADO 1 · FAIL 0** |
| Tempo total da corrida | **50,3 s** (antes: RC=124 sem产出) |
| Teto por caso | 20 s duro (subprocesso por caso); **0 casos estouraram** |
| Saída incremental | `.szwork/shc-dif/verify_out.txt` (+ `verify_results.jsonl` machine-readable) |
| Self-test do verificador | **2/2** claims erradas detectadas (não é mudo) |

**Sem S1 e sem S2 nesta frente.** Nenhum valor publicado estava errado.

## 2. Por que a frente estava travada — causa-raiz confirmada e corrigida

Diagnóstico pré-existente confirmado empiricamente nesta retomada, **com uma correção**:

| Causa suspeitada | Confirmação | Correção aplicada |
|---|---|---|
| (a) re-wrap de `sys.stdout` no nível do módulo → `ValueError: I/O operation on closed file` quando um depurador importa o verificável | **Confirmada como risco, mas já substituída** na última gravação por `sys.stdout.reconfigure(...)`; o erro observável remanescente vinha de outro ponto | Removido o re-write de encoding dentro do verificável; encoding vem de fora via `PYTHONIOENCODING=utf-8`. Nada de `io.TextIOWrapper` sobre `sys.stdout.buffer`. |
| (b) corrida inteira excede timeout (RC=124) verificando casos pesados em sequência sem limite por caso | **Confirmada, com escopo reduzido**: varredora caso-a-caso isolado mostrou **exatamente UM** caso preso — `DER-F3-order4-exp(3x)` (>30 s); os outros 68 rodam <0,05 s cada | Novo driver `.szwork/shc-dif/run_verify.py`: **um subprocesso por caso**, timeout duro 20 s, veredito impresso+flushado **antes** de cada caso pesado, log incrementais em `verify_out.txt`. Um caso preso agora degrada para `BLOQUEADO(timeout ...)` em vez de matar a corrida. |
| (c) erro tipográfico `line_buffered=` em vez de `line_buffering=` | **NÃO encontrada** no arquivo gravado na retomada (grep não localiza tal forma) | Sem ação; registrada para não dar crédito onde não há evidência. |

### Achado adicional (o mais importante): 5 dos "FAIL" eram ARTEFATO DO VERIFICADOR
A referência numérica antiga era diferença central **iterada** (`ndiff`, h=1e-6 aplicado n vezes).
Para ordem ≥ 2 isso sofre cancelamento catastrófico — o ruído supera o sinal:

| Caso | Motor (produto) | Referência antiga (FD iterada) | Referência nova (exata) |
|---|---|---|---|
| DER-F2-order3-poly | `29.4` (correto p/ f=x⁵·…, ordem 3) | `1.17e7` ✗ | confere ✓ |
| DER-F8-order2-quotient | `1.185…` | `−1.531` ✗ | confere ✓ |
| DER-F1-order2-sin(2x+1) | `−3.998…` | `1.269` ✗ | confere ✓ |
| DER-H4-(a+x)(b+x), DER-H5-(x+a)/(x−a) | conferem | divergem ✗ | confere ✓ |
| DER-F3-order4-exp(3x) | `81e^{3x}` | trava >30 s | confere ✓ |

Logo esses `FAIL` **não** sustentam nenhuma ficha S1/S2. A referência primária passou a ser a
derivada nth **exata** (SymPy 1.14 traduzindo a mesma gramática do probe), tolerância explícita
1e-14 relativa; a evidencia numérica (diferença central + FTC) virou secundária e é **rotulada**
`numeric-evidence`; divergência apenas-numérica **degrada para `BLOQUEADO`** em vez de acusar o produto.

## 3. Placar por família

| Família | Casos | Resultado |
|---|---|---|
| A-custom-fn (fn abstrata) | 13 | 8 OK · 3 ABSENT-HONEST · 1 BLOQUEADO (A12) · 1 OK-estrutural |
| B-variable-power | 11 | 11 OK (2 rotulados numeric-evidence) |
| C-composition-depth | 8 | 8 OK |
| D-large-sums | 2 | 2 OK |
| E-misc-absence | 8 | 3 OK · 4 ABSENT-HONEST · 1 SKIP (E7 somente-registro) |
| F-orders | 9 | 9 OK (incl. parciais mistas + Clairaut exato) |
| G-catalog-gates | 10 | 1 OK · 5 ABSENT-HONEST · 3 SKIP (nó `Sign` fora do catálogo do verificador; 1 record) |
| H-product-quotient | 8 | 8 OK |

## 4. Contribuição para §3 do relatório-mestre (técnicas gerais ausentes)

1. **Regra da cadeia sobre `|u|` com hipótese `nonzero(u)`** (hoje `same_var` literal exige
   `u ≡ var`, `diff_detail.cpp:179/:18`): destrava `|2x|`, `|x·y|`, `|x²+1|` … Impacto MÉDIO ·
   redução BAIXA (a cadeia já existe) · risco BAIXO-MÉDIO (precisa prova/hipótese sobre `u`).
2. **Catálogo de FnKind completo (erf/gamma/floor/sign)** — `diff_detail.cpp:254 default:nullopt`.
   Impacto MÉDIO · redução BAIXA-MÉDIA (regra por função, código novo) · risco BAIXO
   (funções elementares, derais fechadas conhecidas).
3. **Ordem aplicada a um assento operador** (`D[f(x),(2)]`) — único caso-base ausente numa técnica
   que já funciona para ordens 2–4 e parciais mistas (`differentiate.cpp:29-32`). Impacto BAIXO-MÉDIO ·
   redução BAIXA · risco BAIXO.
4. **Canal de motivo no API escalar de diferenciação** (assimetria contra `reject()`/`blocked_at`).
   Impacto BAIXO-MÉDIO (diagnóstico/usabilidade) · redução BAIXA · risco BAIXO.

## 5. Itens BLOQUEADOS desta frente (lista explícita — nada silencioso)

| Caso / item | Motivo concreto | Onde registrado |
|---|---|---|
| **DER-A12-user-rule-h** | Nó opaco `cfn:h` (regra de usuário): o verificador independente não tem referencia que não dependa do produto auditado; reimplementar a regra violaria a independência. Tentadas: referencia exata (Skip), evidencia numerica (idem), golden externo (sem contexto). | `cards/SHC-DIF-10_user_rule_BLOQUEADO.md`, `failures_dif.jsonl` id `SHC-DIF-10`, `verify_out.txt` |
| **DER-G6 / DER-G9 / DER-E7** (**SKIP**, não bloqueio de verificação do produto) | Verificador não avalia o nó nativo `Sign` (G6/G9); E7 é somente-registro por design do próprio probe. Registrados como limite do verificador. | `verify_results.jsonl` |
| Corrida original `verify_out.txt`/`vdbg_out.txt` (0 bytes) | **Superado**: substituída por `run_verify.py` com saída incremental; artefatos antigos preservados. | este documento §2 |

## 6. Artefatos

`cards/SHC-DIF-01..10_*.md` · `failures_dif.jsonl` · `report.md` (este arquivo) · probes
`diff_probe.cpp/.exe`, `probes.jsonl` (69), `dbg_a12.cpp/.exe` · verificadores
`verify_diff.py` (corrigido; original preservado em `verify_diff.orig.py`), `run_case.py`,
`run_verify.py`, `vdbg.py` · saídas `verify_out.txt`, `verify_results.jsonl`, `run_stdout.txt`,
`case_scan.txt` · builds/logs `build/`, `configure.log`, `build.log`, `ctest.log`.

## 7. Reprodutibilidade

```bash
cd C:/dev/algebra-shc-dif
export PYTHONIOENCODING=utf-8
python .szwork/shc-dif/verify_diff.py --selftest     # 2/2 claims erradas detectadas
python .szwork/shc-dif/run_verify.py                 # 69 casos, 20s/caso, ~50s, 0 timeout
```

REPORT-ONLY respeitado: nenhuma escrita em `include/`, `src/`, `tests/`, `CMakeLists.txt`;
sem commit/push/worktree remove; toda escrita restrita a `.szwork/shc-dif/`.