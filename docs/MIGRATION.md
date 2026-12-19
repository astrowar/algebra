# MIGRATION — unificação de nomes da API SymMath (Classes A + B do design_review)

Data: 2026-12-16 · Missão: aplicar as propostas pendentes de consistência registradas em
`docs/design_review.md` (Classe A e aditivas Classe B), com autorização explícita do dono para
ajustar API pública E privada. Build dedicado: `build-refactor` (`cmake -S . -B build-refactor`);
ctest 13/13 verde após CADA refação (logs `build-refactor/ctest_r*.log`). Nenhum commit foi feito
(o dono decide). DEC-35 respeitada: **nenhum valor de enum foi renumerado ou removido** — apenas
símbolos de função/tipo/membro foram renomeados no lugar.

## Política de varredura

Renomeio in-place em `include/`, `src/` (incl. `internal/`), `tests/`, `examples/`, `ui/` e docs
vivos (`README.md`, `docs/tests/*.md`, `ui/docs/*.md`). Exceções deliberadas (documentadas, não são
dívida):

- `docs/archive/**`, `docs/mathScript/**` (referência da linguagem Wolfram), probes/medeções
  históricas em `docs/reference/**` (inclusive os corpora `*.jsonl`, que são evidência pinada sob o
  nome antigo) e `docs/consulta_wolfram_decisoes.md` permanecem VERBATIM — reescrever histórico
  auditado falsearia a trilha de evidência. Os nomes velhos ali citados estão mapeados na tabela abaixo.
- Strings de diagnóstico do catálogo `Operation`/`operation_name()` seguem o vocabulário já publicado
  quando marcadas como LEGADAS no próprio código (metadados do api_tour); os strings tocados por esta
  missão (nroots→n_roots etc.) foram alinhados ao novo nome para não reintroduzir divergência.

## Tabela nome-velho → nome-novo

| # | Nome velho | Nome novo | Proposta | Racional |
|---|------------|-----------|----------|----------|
| A1 | `fixed_point_with_status` | `fixed_point_report` | A1 | Canal rico canônico único = sufixo `*_report` |
| A1 | `nest_while_with_status` | `nest_while_report` | A1 | idem |
| A1 | `compose_with_status` | `compose_report` | A1 | idem |
| A1 | `nest_list_with_status` | `nest_list_report` | A1 | idem |
| A1 | `apply_term_with_status` | `apply_term_report` | A1 | idem |
| A1 | `fold_left_with_status` | `fold_left_report` | A1 | idem |
| A1 | `solve_values_with_status` | `solve_values_report` | A1 | idem |
| A1 | `find_instance_with_status` | `find_instance_report` | A1 | idem |
| A1/A7 | `numeric::to_approximation(BoundedValue)` | **REMOVIDO** (canônico: `approximation_of`) | A7 | Alias duplo eliminado; DEC-07 mantêm `approximation_of` como nome registrado. Zero chamadores externos existiam. |
| A2 | `nroots` | `n_roots` | A2 | Prefixo `n_` canonizado p/ toda face aproximada opt-in |
| A2 | `nroots_system` | `n_roots_system` | A2 | idem |
| A2 | `nsum` | `n_sum` | A2 | idem |
| A2 | `nproduct` | `n_product` | A2 | idem |
| A2 | `nintegrate` | `n_integrate` | A2 | idem |
| A2 | `nintegrate_black_box` | `n_integrate_black_box` | A2 | idem |
| A2 | `nintegrate_contour` | `n_integrate_contour` | A2 | idem |
| A2 | `ode_solve_numeric` | `n_ode_solve` | A2 | idem (sufixo `_numeric` ⇒ prefixo `n_`) |
| A2 | `evaluate_numeric` | `n_evaluate` | A2 | idem (incl. tag de contexto `"n_evaluate"` nos nós reconstruídos — string de tracing, sem pin de golden) |
| A3 | campo `IntegrateOptions::assumptions` | **REMOVIDO**; parâmetro posicional `assumptions` imediatamente antes de `options` em `integrate`/`integrate_definite`/`integrate_iterated` | A3 | Um só estilo de passagem: assumptions SEMPRE posicionais antes de options (paridade com `solve`/`limit`). Transportador interno `IntegRun{opts, assumptions}` em `src/calculus/integrate.cpp`. |
| A5 | `factor_terms_list` | `factor_content_and_primitive` | A5 | Retorna `{content, primitive_part}`, NÃO uma lista — nome não-ambíguo. Membro de enum `Operation::FactorTermsList` → `Operation::FactorContentAndPrimitive` (mesmo VALOR/posição, DEC-35). |
| A6 | `replace_part(expr, long long index, repl)` | **REMOVIDO** (face única: `replace_part(expr, Index, repl)`) | A6 | Face crua legada base-ambígua eliminada; zero chamadores na árvore na data da missão (verificado por grep exaustivo case-sensitive). Paridade documentada: usar `position(n)`/`from_end(n)`. |
| A8 | README/enumerador `collect_subexpressions` | `select_subexpressions` (símbulo real); membro `Operation::CollectSubexpressions` → `Operation::SelectSubexpressions` (mesmo VALOR/posição) + string de catálogo `"select_subexpressions"` | A8 | README voltou a citar o símbolo público real; enum deixou de citar nome inexistente. DEC-35: valor numérico do membro intocado (append-only preservado). |
| A2* | `operation_name(Operation::NRoots/NIntegrate/EvaluateNumeric/FactorContentAndPrimitive…)` | strings alignadas: `"n_roots"`, `"n_integrate"`, `"n_evaluate"`, `"factor_content_and_primitive"`, `"select_subexpressions"` | A2/A5/A8 | Catálogo de diagnostico deixa de citar símbolos que não existem mais. Contagem/order do catálogo inalterados (`declared_operations().size()==95`). |

### O que NÃO foi renomeado (deliberado)

- `n_value` — já segue o prefixo `n_`; âncora de testes/docs mantida.
- Familia `try_*` (`try_at`, `try_matrix`, `try_map_thread`, `try_select_subexpressions`,
  `try_derivative_orders`, `try_mixed_partial`, `try_rational`, `try_symbol_identity`,
  `try_fn_kind`) — é familia DISTINCTA de validação-sem-trap (optional/bool), não canal de
  fronteira; a proposta A1 do relatório só mandava padronizar Futuro em `*_report` e marcar legacy.
  Nota: `try_matrix_report` já carrega o sufixo canônico e seu irmão `try_matrix` (optional) é a
  face defensiva correspondente — par intencional, documentado no header.
- Tipos `CompositionOutcome`, `SeriesSumOutcome`, `RewriteOutcome` — diretriz A4: `Outcome` fica
  reservado às rotas iterativas legadas; todo resultado NOVO termina em `Result`. Convenção escrita
  no bloco normativo de `core/failure.hpp`.
- Enums: nenhum valor renumerado/removido (DEC-35). Renomeio de símbolos de membros feito apenas
  onde o símbolo citava um nome de API que não existe (`FactorTermsList`, `CollectSubexpressions`).
- `bracketed_root`/`find_root_bracketed`/`definite_integral` (solver/numeric.hpp) — não são faces
  aproximadas opt-in no sentido de A2 (são os contratos de cota/busca), ficam fora do rename.

## Follow-ups registrados (Classe B — não aplicados nesta missão)

O relatório (§F) marca ambos como adiados por decisão do dono; a missão pediu implementação apenas
se recomendados AGORA — não são:

1. **B2** — `std::optional<double> try_numeric_payload()` completando o par de acessores
   defensivos de `Expression::numeric_payload()`. Requer teste novo (contrato do não-Numeric);
   manter como próxima adição segura.
2. **B4** — extensão do padrão DES12-F (`expand_report`, `polynomial_gcd_report`, irmã trig…) para
   as famílias sem canal report. Aditivo puro; nenhuma migração destrutiva associada.

Outros follow-ups colaterais observados durante a missão (não bloqueantes):

3. Doc-consolidado "quando nulo / quando optional / quando struct" (B1) permanece descentralizado
   nos headers — matriz única normativa pode virar doc de referência futura.
4. Aliases temporários: NENHUM foi criado (migração limpa; binários externos pertencem ao dono —
   se algum consumidor externo ainda chama os nomes velhos, a tabela acima é o contrato de migração).

## Verificação

- Baseline pré-missão: build rc=0, ctest 13/13 (`build-refactor/ctest_base.log`).
- Pós-cada-refação: rebuild + `ctest --timeout 90` verde (logs `ctest_r1.log` … `ctest_rfix.log`).
- Grep final case-sensitive por todos os nomes velhos em `include/src/tests/examples/ui` + docs
  vivos: zero hits (exceto as menções históricas listadas na política acima).
---

# FOLLOW-UPS CLASSE B APLICADOS (missão 2026-12-17 — `build-reviewb`)

Os dois follow-ups registrados acima (+ o colateral 3) foram EXECUTADOS nesta missão, com autorização
do dono. Build dedicado `build-reviewb` (baseline 13/13 antes de qualquer edição; rebuild +
`ctest --timeout 90` verde após CADA entrega: logs `ctest_b1.log`, `ctest_b2.log`, `ctest_b4.log`).
Nenhum commit foi feito. DEC-35 respeitada: nenhum enum existente foi renumerado/removido — a matriz
nova declara seu próprio enum append-only. **Nenhum alias redundante criado.**

| # | Entrega | Onde | O que mudou |
|---|---------|------|------------|
| B1 | **Matriz normativa centralizada** | NOVO `include/symmath/core/failure_matrix.hpp` (+ `src/core/failure_matrix.cpp`, só diagnostico) | Tabula `inline constexpr` de {família, FailureKind, motivo literal, faces que publicam} montada por varredura exaustiva dos canais de recusa em `src/**`. Regras 1–6 no bloco de topo: token ASCII snake_case, família = pasta pública, family×kind com sentido fixo, famílias TIPADAS (solver/calculus) registradas como linhas `reason == nullptr` ("não inventar literal aqui"), somente-leitura/custo zero, fidelidade ao código. Utilitários: `failure_family_name`, `failure_matrix_lookup`, `failure_matrix_as_text()` e o iterador header-only `for_each_failure_matrix_entry`. Item 5 do bloco normativo de `core/failure.hpp` aponta para lá. |
| B2 | `try_numeric_payload()` | `core/expression.hpp` + `src/core/expression.cpp` | Quarto acessório defensivo da série. **Decisão semântica**: presente iff `type() == NodeType::Numeric`; nullopt para Expression nula, Extended e Rational (sem conversão); quando presente, o valor é o MESMO bit de `numeric_payload()` (fonte única). Face legada intocado. |
| B4 | Irmãs `*_report` | `algebra/expand.hpp`, `algebra/polynomial.hpp`, `algebra/trigonometric.hpp` | `expand_report`/`expand_all_report` (+2 sobrecargas), `polynomial_gcd_report`, `trig_factor_report`. Corpo reaproveita infra interna existente (`gcd_internal`, `trig_factor_labeled`, `expand`/`expand_all`): as faces puras continuam com comportamento idêntico byte-a-byte (medido contra a lib baseline). Motivos novos normatizados na matriz ([B4] rows). |

## Motivos normatizados x pendentes ("normatizar")

- **Normatizados agora**: 24 motivos algebra (factor/collect/rational/simplify) + 6 novos de gcd +
  `outside_trig_family` + 20 engine + 3 linalg + 13 numeric/ode_advanced = ver tabela; mais 8 linhas
  de NORMA sem literal para solver/calculus (canal tipado).
- **Ficou FORA da norma (registrado, não corrigido)**:
  1. `reject(...)`/`reject_overflow(...)` levam CONTEXTO EM PROSA LIVRE (ex.: "matmul: colunas do lado
     esquerdo precisam igualar linhas do lado direito"). É o canal de entrada inválida (trap), não o
     canal `reason`; canonizar esses textos em tokens exigiria tocar ~centenas de sítios e mudaria
     strings observáveis — decisão do dono, não desta missão.
  2. `composition.cpp:229` publica um motivo EM FRASE ("beta reduction reached the internal round
     ceiling (kBetaRounds)") em vez de token snake_case — candidato natural à próxima passesagem de
     normatização (troca de literal muda saída observável, logo exige OK).
  3. `fixed_point_structural_cycle` é publicado com `FailureKind::None` + `converged=false`: linha
     registrada COMO O CÓDIGO FAZ hoje (a categorial could ser `ResourceLimit`/dedicated kind), sem
     mudança silenciosa de contrato.

## Deltas de tamanho medidos (`libsymmath.a`, soma de `.text` por objeto)

| Entrega | Delta `.text` | Onde |
|---|---|---|
| baseline | 1 217 344 B | — |
| B1 | **+1 120 B** | `failure_matrix.cpp.obj` (só utilitário de diagnóstico; a TABELA é `constexpr` no header e não emite nada enquanto ninguém a referencia — provado: `nm embedded_min.exe | grep failure_matrix` = 0 hits) |
| B2 | **+128 B** | `expression.cpp.obj` (`try_numeric_payload`, accessor único) |
| B4 | **+1 216 B** | `expand.cpp.obj` +448, `polynomial.cpp.obj` +592, `trigonometric.cpp.obj` +176 |
| total | **+2 464 B** | arquivo bruto 37 867 096 → 37 930 238 B (debug info incluída) |

## Verificação

- Baseline pré-missão: `build-reviewb` build rc=0 + ctest 13/13 (`ctest_base.log`).
- Pins characterizing RED-first: `red_b1.log` (header ausente ⇒ compila falha), `red_b1b.log`
  (literal removido da matriz ⇒ pin de paridade FALHA), `red_b2.log` (`try_numeric_payload` inexistente),
  `red_b4.log` (link falha nas quatro novas faces). Todos verdes depois.
- Paridade das faces existentes medida contra a lib baseline (`parity_base.txt` ≡ `parity_new.txt`):
  `polynomial_gcd`, `trig_factor`, `expand`, `expand_all` byte-idênticos nos casos exercitados.
- Estado final: `ctest_final.log` — **13/13 Passed**, suite contract_core com 12 suítes (2 novas).

## [DEC-FUT-03] select_subexpressions por PADRÃO ESTRUTURAL (missão `build-patternsel`)

Card concreto do apêndice de `docs/consulta_wolfram_decisoes.md` DEC-FUT-03: a lacuna restante vs WL
(seleção por padrão estrutural em vez de lambda-predicado em C++) foi fechada como ADIÇÃO PURA.
Baseline 13/13 antes de qualquer edição; RED-first pinado (`evidence/bsel_red.log`: compila falha com as
faces ausentes); rebuild + `ctest --timeout 90` verde após cada etapa. Nenhum commit feito.

| Entrega | Onde | O que mudou |
|---|---|---|
| Face seletora por Pattern | `include/symmath/engine/composition.hpp` + `src/engine/composition.cpp` | `select_subexpressions(expr, const Pattern&)` e `try_select_subexpressions(expr, pattern, matches, report)`. Semântica idêntica à irmã de predicado (pre-order canônico — nó corrente ANTES dos filhos, ordem dos args; cópia imutável; raiz INCLUÍDA quando casa). O filtro é o matcher REAL de `patterns.hpp` via `match()` — nenhum matcher paralelo foi escrito (núcleo compartilhado `collect_pattern_matches`, ~15 LOC + blocos normativos). |

**Motivos normatizados: ZERO literais novos.** Decisão registrada (o card pedia escolher entre motivo
novo `select_null_pattern` ou reuso):
- entrada NULA → reusa o literal canônico `select_null_expression` (InvalidArgument), canal
  FrontierReport idêntico ao da irmã;
- "padrão nulo" NÃO EXISTE como estado: `Pattern` é tipo-valor sem representações inválidas
  (o default construído é `_`, que casa todo nó; `Alternative` vazio casa nada — ambos contratos
  legítimos pinados). Criar um literal que nunca seria emitido violaria a regra 6 (fidelidade) e a
  DEC-35 (sem aliases redundantes) — ausência documentada no bloco normativo do header, não linha
  aspiracional na matriz. A linha existente de `failure_matrix.hpp` ganhou apenas comentário.

**Pegadinha WL pinada (comportamento MEDIDO, não expectativa textual):** `Sin[x]^2` tem cabeça Power.
Em SymMath, `sin(x)^2 == pow(sin(x), 2)` (nó `Pow`, raiz `fn_kind() == None`): um padrão de função
NEGA a raiz (paridade com `Cases[Sin[z]^2, Sin[_]]` não pegar a raiz), mas o traversal pré-ordem
ALCANÇA o nó filho `sin(x)` — resultado `{sin(x)}`. Pins em `tests/core_failure_channels_test.cpp`
(três cenários: recusa/classe-L, pré-ordem+paridade engine↔seletor, pegadinha power-head) + paridade
runtime↔norma em `core_failure_matrix_test.cpp`.

---

# FACE PV OPT-IN — DEC-FUT-01 etapa 3 (missão 2026-12-18, `build-pv`)

Nenhuma face SÍMBOLO nova nasceu: o canal largo do valor principal de Cauchy foi aterrado sobre o
campo EXISTENTE `IntegrateOptions::principal_value` (default `false`, paridade com a opção WL
`PrincipalValue -> True`). Mudança de SEMÂNTICA documentada aqui porque consumidores antigos viam o
campo como "intenção registrada sem efeito observável":

| antes | depois |
|---|---|
| `principal_value = false` (default): fatia recíproca-linear `c/(ax+b)` publica `PrincipalValueOnly` pela política C; demais polos provados ⇒ Divergent | IDÊNTICO byte-a-byte (pins shc248_* + CLM-ID04 verdes sem tocar) |
| `principal_value = true`: mesmo comportamento (campo era decorativo) | gate de polos PROVADOS internos roteia para `calc_integ::pv_definite_route`: todos os polos racionais internos simples ⇒ `PrincipalValueOnly` + valor EXATO (parciais Q); ordem ≥ 2 interno ou polo na borda ⇒ `Divergent` provado mesmo-PV; caudas irredutíveis/polos irracionais ⇒ recusa tipada `NotSupported` ('pv_exact_form_unsupported' nos docs; matriz normativa: zero literais, regra 4 do bloco) |

Registro completo da prova, pins e gaps follow-up (DEC-FUT-01b): `docs/bugfix_shc248.md` §8.
DEC-35: nenhum valor de enum renumerado/removido (`PvVerdict` novo, append-only).
