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