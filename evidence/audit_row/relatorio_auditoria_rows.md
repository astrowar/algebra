# Relatório — AUDITOR DE FUSÃO das regras row_* do integrador (dez/2026)

Missão: mapear cobertura real das 35 regras `row_*` (grep `row_` src/calculus/*.cpp), classificar
ATALHO-PURO vs ESPECIALIZAÇÃO-JUSTIFICADA por probe empírico, medir custo de ROM por regra e
ordenar plano de remoção gradual sob a nova restrição do dono: **bytes de flash são gargalo REAL
(alvo ESP32)**. ZERO edição em src/include nesta missão — tudo medido em cópia-símbolo própria.

Estado medido: branch v2 (HEAD inicial 6b52ad5 + commits dos irmãos durante a corrida);
corpus da campanha-int (295 DSLs extraídas de tests/integration_campaign_test.cpp + 8 extras
de casos não tabelados como exp(-x^2)/formas circulares diretas).

---

## 1. Inventário — as "35 regras" desmontadas

O grep conta 35 ocorrências de nomes `row_*` distintos. Decomposição real do código:

- **32 funções row_* ATIVAS** definidas em `src/calculus/integrate.cpp`;
- **3 APOSENTADAS** (`row_csc_squared`, `row_cot_squared`, `row_coth_log`) — só existem em
  comentários da arbitragem ARQUITETURA-INT §3 (commit 381389f); custo de ROM JÁ ZERO hoje;
- **+1 linha estrutural irmã**: `ibp_alone_row` (não prefixada row_, mas é uma linha do
  dispatcher — contada na tabela abaixo).

Camada de MECANISMOS GERAIS (não removíveis — são o próprio "geral"): `row_constant`, `row_sum`,
`row_scaled`, `row_power`, `row_expand_fallback` (expansão+retry), além de
`closure_antiderivative` (órbita fechada sob D, G&R 2.66x — TU integ_closure.cpp) e
`tower_self_rule`/`collapse_tower`. Estas NÃO foram stubadas (stubá-las derruba o motor inteiro).

## 2. Método (reproduzível — scripts versionados neste diretório)

1. **Árvore-símbolo**: `evidence/audit_row/tree` — CMakeLists/include/examples/tests symlinkados para
   o repo; `src/calculus/integrate.cpp` é CÓPIA REAL (única arquivo que recebe patch de probe).
   Build próprio: `evidence/build-audit-lib` (Release+exceções, idêntico ao build raiz) — NUNCA usei
   `build/` compartilhado nem editei src/include (janelas combinadas com agent-2/agent-3 por
   agent_send).
2. **Stub por regra**: `stub_rows.py` injeta `return std::nullopt;` no topo do CORPO de cada
   row_N alvo (só definições; chamadas/forward-decls intocadas). `rerun.sh` roda o lote com
   garantia de rebuild (touch+sleep+verificação de recompilação no log — lição aprendida: um
   lote anterior foi contaminado por stale-mtime e por overwrite acidental do pristine; os
   números daqui são do lote LIMPO regenerado do src do repo).
3. **Sonda**: `probe.cpp` varre `corpus_full.txt` (295 DSLs) chamando `integrate()` sem e com
   hipóteses paramétricas (a>0) — saídas `out_<variante>.txt`; `compare.py` calcula perdas/ganhos/
   mudança-de-forma contra `out_base.txt` (baseline limpo: 245 fecham sem hipótese, includes
   extras). Critério de ATALHO-PURO: stub ⇒ **0 casos perdidos** no corpus.
4. **Atribuição positiva**: build `evidence/build-audit-trace` (-DSYMMATH_TRACE=ON) + `probe_trace.cpp`
   → estágios `integrate/*` por caso (`out_trace_base.txt`). Nota: rotas sem TRACE_STEP
   (closure_antiderivative, L8/L9, LIATE) aparecem por eliminação + stubs cumulativos.
5. **Fusão cumulativa**: `rerun.sh.combo` stuba FAMÍLIAS inteiras simultaneamente (medição honesta
   de remoção real, não regra-a-regra isolada).
6. **ROM**: perfil embed da casa (§10.1 do ledger: MinSizeRel+EMBEDDED_FLAGS+PROFILE) em
   `evidence/build-audit-embed`; bytes por símbolo via `nm -S --size-sort` sobre
   `CMakeFiles/symmath.dir/src/calculus/integrate.cpp.obj` (`symbols_named.txt`, 175 símbolos,
   **73.328 B de código no TU**). Cross-check por map-file de link host O3
   (`evidence/build-audit/link_probe.map`): integrate.cpp.obj é o MAIOR consumidor .text do link
   (149.312 B; próximo: integ_detail.cpp.obj 112.416 B). Atribuição helper→dono feita por leitura
   de chamadores (grep); helpers compartilhados ficam num pool separado (não recuperáveis pela
   remoção de UMA regra).

## 3. Classificação POR REGRA (bytes = .text direto do símbolo row, perfil embed)

Legenda: PÉRDAS = casos do corpus que deixam de fechar com a regra desligada (stub), mapeados
para ids da tabela campanha; VAL = casos que continuam fechando mas com primitiva de FORMA
diferente (matematicamente equivalente — afeta goldens byte-a-byte, não matemática).

### 3.1 ATALHOS PUROS (8) — geral cobre com mais esforço; MEDIDO zero perda

| Regra | Bytes dir. | Pérdas | Observação medida |
|---|---:|---|---|
| row_atan_numeric | 1152 | 0 | pernas irmãs da família absorvem; dispatch geral+closure confirmam |
| row_atan_symbolic | 1152 | 0 | idem |
| row_atan_radical | 1152 | 0 | idem |
| row_log_difference | 1760 | 0 | fatia log de quadráticas cai em parciais/closure |
| row_atan_general | 1744 | 0 | rat017/019/020, inv026 etc. seguem fechando via closure_antiderivative (FORMA muda em 5 casos) |
| row_sqrt_circle | 992 | 0 | HOJE INATIVADA na prática: nenhum caso do corpus a dispara (√(p−x²) direta continua recusa legítima inv009/010; escalares caem em row_scaled) |
| row_fn_param_linear | 880 | 0 | jacobiana paramétrica do caso Fn cobre sin(a·x)/cos(a·x+b)/exp(a·x) a jusante |
| row_log_ratio | 352 | 0 | participava em 33 casos do trace; todos fecham depois por outras rotas; 5 formas mudam (ver §5) |

**Prova cumulativa** (remoção real, não teórica): variante `atanfuse` (5 membros atan juntos) ⇒
0 perdas; variante `trifuse` (circle+fnparlin+logratio juntos) ⇒ 0 perdas. Subtotal direto das 8:
**9.184 B**; com helpers exclusivos da família atan (quadratic_term_shape 944, scaled_quadratic_
denominator 400, read_symbolic_square_den 768, squared_mul_term 224, read_symbolic_radical_den
688, read_log_difference_den 1120, exact_isqrt 96, rational_square_root 192*) ⇒ **≈13,4 KB**.
(*) racional_square_root é compartilhado com row_sqrt_quadratic — recuperação parcial.

### 3.2 ESPECIALIZAÇÕES JUSTIFICADAS (18) — sem alternativa geral OU ganho medido

| Regra | Bytes dir. | Pérdas (ids campanha) | Justificativa com números |
|---|---:|---|---|
| row_rational | 784 (+pool parciais) | 21 | parciais grau≥2/cover-up: 21 casos (rat014-016/022-030/034/037/044/045…, x·arctan). Sem ela: recusa. CORE. |
| row_composite | 768+1120 kern/proposal | 26 | u-substituição composta G&R 2.1xx: 26 casos (x·√(…), arcsin, log(x)^n/x…). CORE. |
| row_parts | 896 | 9 (+21 formas) | IBP clássico: log009/010, inv021/022/023, mix019, rad002/005. CORE. |
| row_power_reduction | 1136 | 10 | reduções trig sen/cos^n: trig020/022/024/025/046/047/048, hyp espelho. Mecanismo pesado vive em integ_trigpow.cpp (TU separado — remoção da LINHA economiza pouco). |
| row_sqrt_quadratic | 2288+1840 helper | 7 | inv004/005/006/013/017, rad010/014 — formas asinh/asin; sem ela recusa. |
| row_pow_base_a | 848 | 7 | exp007-010/017/020 + par003 (a^(mx+b) G&R 2.31x). Não há fold geral a^x→e^(x ln a) medido. |
| row_sech_squared | 768 | 4 | trig017/018, hyp005/006 (família recíproco² até cosh). Candidata futura a generalizar via derivative-pair [hipótese]. |
| row_identity_candidate | 272 | 6 | produto-soma: trig031/037/040, hyp006/018/019. Barata (272 B) e carregadora. |
| row_sqrt_reciprocal_linear | 2496 | 2 | rad003/rad018 (fatias mônicas G|R 2.263/2.27x). Maior custo individual JUSTIFICADO — candidato a fusão na mecânica de integ_radical.cpp [hipótese, net provável <1 KB]. |
| row_exp comb (exponent_combine) | 1360 | 3 | log012, inv023, trig032. |
| row_derivative_pair | 768 | 3 | log005 (fallback atual é feio), hyp021, mix019. |
| row_atan_declared_square | 1136 | 2 (se família inteira sair) | par001/par009: ÚNICA rota que decide a²+x² sob a>0 DECLARADO — LIMITAÇÃO comprovada: aritmética geral não determina sinal de 'a' (canal QuadraticSignUndetermined). Manter. |
| row_param_quadratic | 960 | 1 (par002) | 1/(x²−a²) artanh paramétrico. Marginal; manter ou generalizar depois. |
| row_reciprocal_split | 560 | 1 (log011) | log(log x). Marginal; fundir com log_ratio se este morrer (pool split_reciprocal 832 B compartilhado). |
| row_pow_parametric | (parte do par) | — | par único medido: junto com affine, −1 caso (par007). Pins BUG-INT-61/63 ativos ⇒ manter até fase RED própria. |
| row_pow_param_affine | 816 | — | idem acima ((ax+b)^n, par005/par007). |
| row_affine_power_reduce | 1344 | 1 (rat027) + 7 formas | margem apertada; manter com revisão futura. |
| row_erf_gauss | 704 | 1 (nel001 exp(−x²)) | SEM alternativa geral possível (não-elementar; função especial do catálogo). Manter sempre. |

### 3.3 Estruturais/dispatch (2)

`row_atan` (dispatcher da família, 240 B — morre junto com a fusão §5) e `ibp_alone_row` (768 B,
linha log^n/IBP-alone — mecanismo, manter).

### 3.4 Mecanismos-base (5) — fora de classificação

row_constant, row_sum, row_scaled, row_power, row_expand_fallback: são o "geral" arbitrado pelo
dono; removê-los remove o motor.

**Agregado: 8 atalhos puros / 18 justificadas / 5 mecanismos-base (+2 estruturais).**

## 4. Custo de ROM — resumo por TU (perfil embed, .text símbolos)

| TU | Código (símbolos) | Papel |
|---|---:|---|
| integrate.cpp.obj | **73.328 B** | dispatcher + todas as row_* + FTC-definida (integrate_definite 4.640 B não-row) |
| integ_detail.cpp.obj | — | machinery de apoio (parciais, trail) |
| (map link host O3) | integrate.cpp.obj = maior .text do exe (149.312 B de 1.184.960 B linkados) | precedência mem-bench reproduzida |

Direto-em-row (29 símbolos row_*+ibp_alone medidos; row_constant/row_sum inlined no dispatch):
**28.912 B** (~39% do TU embed; ~20% contando
tudo que o TU faz incluindo FTC e glue). Helpers exclusivos mapeados na §3.1/§3.2. Pool
compartilhado (não recuperável por remoção individual): split_reciprocal 832,
generic_reciprocal_denominator 496, monomial_ratio_scale 448, proportional_scale_expr 576,
elementary_primitive 320, composite_kernel/proposal 1.120.

**Impacto esperado em KB/ROM dos itens do §5 é HIPÓTESE marcada [MEDIR-DEPOIS]** — lição da
arbitragem anterior (ROM-04 REJECT): bytes de código-fonte ≠ bytes de binário após re-link com
dead-strip/LTO-inexistente; medição final exige antes/depois por sonda, como no §10.2 do ledger.

## 5. PLANO DE REMOÇÃO GRADUAL (ordenado por perdas=0 × ROM recuperada máxima)

Tudo aqui é FASE FUTURA com RED próprio (pins de characterization primeiro). Nada foi removido.

1. **[zero perda] Fusão família atan 5-em-1** — remover row_atan_numeric, row_atan_symbolic,
   row_atan_radical, row_log_difference, row_atan_general (+helpers exclusivos listados na
   §3.1); MANTER row_atan_declared_square (limitação de sinal simbólico) e o dispatcher enxuto.
   Medido: 0 perdas no corpus (variante `atanfuse`); impacto esperado ≈ **11–13 KB [MEDIR-DEPOIS]**.
   Consequência aceita: 5 primitives mudam de FORMA (equivalentes; exige re-pin de goldens
   na fase RED).
2. **[zero perda] Trinceta de atalhos mortos** — remover row_sqrt_circle (hoje não dispara em
   nenhum caso do corpus), row_fn_param_linear, row_log_ratio. Medido: 0 perdas (`trifuse`);
   esperado ≈ **2,2 KB direto [MEDIR-DEPOIS]**. Os 5 mudanças-de-forma vêm todos do log_ratio
   (primitivas iguais até constante — ex.: ½·log(2x+1) vira ½·log(x+½)+const absorbida em C).
3. **[perda condicional, só com portão] Consolidar recíprocas** — row_reciprocal_split (−log011
   sem ela) + pool split_reciprocal: fundir NUM ponto só se o item 1 já liberou o dispatcher;
   ganho líquido esperado <1 KB [MEDIR-DEPOIS]; prioridade baixa.
4. **[manter com números] Família base-a/p-paramétrica** (pow_base_a 848, pow_parametric/affine
   ~1.660, param_quadratic 960): sustentam exp007-020, par003-007 — 9 casos com pins BUG-INT
   ativos; remoção só com generalização que cubra os 9 (nenhuma existe medida hoje).
5. **[manter com números] Núcleos compostos/partciais/IBP/reduções/erf** (rational, composite,
   parts, power_reduction+trigpow, sqrt_quadratic, sqrt_reciprocal_linear, sech, ident, expcomb,
   pair, erf_gauss): 84+ casos combinados; qualquer remoção aqui é regressão de cobertura —
   fica na tabela como "manter", revisável somente se o orçamento ESP32 apertar com meta de
   funcionalidade reduzida (decisão do dono).

**Top-5 ROM recuperável** (ordenado, tudo hipético até medição pós-remoção):
1. Fusão atan 5-em-1 + helpers: **≈11–13 KB [MEDIR-DEPOIS]** — perdas medidas 0.
2. Trinceta circle/fnparlin/logratio: **≈2,2 KB [MEDIR-DEPOIS]** — perdas medidas 0.
3. Absorver sqrt_reciprocal_linear na mecânica de radicais (net incerto): **≤2,5 KB bruto /
   net provavelmente <1 KB [MEDIR-DEPOIS]** — mantém rad003/018.
4. Dispatcher+declsq compactados após item 1: **≈0,4 KB [MEDIR-DEPOIS]** — cosmético.
5. Pool recíprocas consolidado (item 3): **<1 KB [MEDIR-DEPOIS]** — depende do item 1.

Total ceiling do plano zero-perda: **~13–15 KB de código-fonte-impactado** no TU integrador
[HIPÓTESE; binário real só na fase RED com medição antes/depois].

## 6. Riscos e notas honestas

- Corpus de probe = 295 DSLs (extraídas do teste versionado + extras), NÃO os 304 originais da
  tabela (alguns pins são recusas que nada mudam aqui; nel*/TODO fora de escopo elementar).
- "Forma diferente" nos val_dif não é erro matemático (verificado conceitualmente: diferenças são
  constantes aditivas / decomposições parciais equivalentes), mas QUEBRA goldens byte-a-byte —
  a fase de remoção precisa de re-pin explícito, nunca silencioso.
- Stub ≠ remoção física: remover código pode mudar dead-code elimination de vizinhos; por isso
  todo número de KB está marcado [MEDIR-DEPOIS].
- Anti-bloqueio: nenhuma regra travou a auditoria; as 3 aposentadas já custam zero.

## 7. Reprodução

```bash
bash evidence/audit_row/rerun.sh        # lote limpo regra-a-regra (usa evidence/build-audit-lib)
bash evidence/audit_row/rerun.sh.combo  # fusões cumulativas
python evidence/audit_row/compare.py    # diff contra out_base.txt
python evidence/audit_row/rom_attrib.py # bytes por símbolo (perfil embed)
# trace: evidence/build-audit-trace (-DSYMMATH_TRACE=ON) + probe_trace.cpp
```

Artefatos: corpus.tsv/dsl_unique.txt/corpus_full.txt, out_*.txt (27 variantes), symbols_named.txt,
link_probe.map, logs de build — todos neste diretório (evidence/, não versionados exceto scripts/
sondas/relatório conforme disciplina da casa).