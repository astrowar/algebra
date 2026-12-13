# Domínios cruzados da SymMath — auditoria das MISTURAS matemáticas entre módulos

> Missão 'equipes-domínios-cruzados'. Complementa docs/module_interaction_findings.md (que cobriu
> INTERFACES entre módulos); aqui o foco são COMPOSIÇÕES MATEMÁTICAS: um domínio consome outro
> DENTRO da estrutura (derivada de vetores/matrizes, matrizes construídas de integrais, complexos
> consumindo solve, integrais aninhados em integrais, séries de composições transcendentes etc.).
> Probe executável versionado: `tools/probe_cross_domain.cpp` (~45 casos; compila com
> `g++ -std=c++17 -I include -I src tools/probe_cross_domain.cpp build-xdo/libsymmath.a`).
> Suíte dedicada: `tests/modules/cross_domain_test.cpp` (binário `module_cross_domain`,
> registrado em SYMMATH_MODULE_TESTS do CMakeLists). Cada caso abaixo cita seu CASE do probe
> (IDs XD1…XD9) e, quando corrigido, o golden gr-X## correspondente.
>
> Legenda: **BUG** = viola contrato declarado (correção aplicada + golden); **GAP** = ausência
> honesta mantida e declarada (razão técnica); **DESIGN** = comportamento é o contrato documentado.
> Coordenação: `tracing-transversal` instrumentava os módulos tocados — edições em
> src/calculus/series.cpp foram liberadas trecho-a-trecho por agent_send (fix gr-X05 só na linha
> do residuum); src/solver/* já estava livre após o commit da unidade SOLVE dele (52bce42).

## Sumário executivo

| # | Par de domínios | Achado | Classificação | Golden |
| --- | --- | --- | --- | --- |
| 1 | DIFFERENTIVE×LINALG | derivada componente-a-componente funciona via loop público; Leibniz matricial completo provado; `differentiate(List)` = ausência honesta | DESIGN + GAP(XDO-01) | xd1-* |
| 2 | INTEGRAL×LINALG | integrais alimentam matriz; derivada atravessa; Bareiss fracionário exato pós-integral; roundtrip AST ok | DESIGN | xd2-* |
| 3 | SOLVE×COMPLEX | **BUG CRÍTICO**: slot `im` de complex_number guardava `constant("i")` ('0+ii', \|i\|=√(i²) falso); ponte SolutionSet→substitute inexistente | BUG ×2 corrigidos | gr-X01/X02/X03 |
| 4 | INTEGRAL×INTEGRAL | `integrate_iterated` não aninhava faixas (NotSupported sempre) — agora fecha ∫₀¹[∫₀ˣ t dt]dx = 1/6 EXATO; ordem literal preservada; assimetria de status formal | BUG (limitação estrutural) corrigido | gr-X04 |
| 5 | SERIES×TRANSCENDENTAIS | composição/truncamento reais e corretos; **BUG**: compose_series sem resíduo interno usava base errada no O(...) (termo grau ≥ ordem retido sob O de ordem menor) | BUG corrigido | gr-X05 |
| 6 | LIMIT×ESTRUTURAS | `limit(List)` = ausência estruturada; sem canal público de limite vetor-like | GAP (XDO-02) | xd6-* |
| 7 | NUMÉRICO×SIMBÓLICO | n_value/nroots/bisseção sobre Complex e símbolos livres: ausências honestas com motivo; Simpson×FTC e mínimo×primitiva validam cruzado | DESIGN (cross-ref NUM-04/CPL-04) | xd7-* |
| 8 | OPTIMIZE/LP×INTEGRAIS | otimização consume resultado de integrate normalmente; LP exige racional → NotSupported estruturado; AST não tem nó Integral ("integral dentro" = resultado, não forma inerte) | DESIGN (cross-ref MAT-02) | xd8-* |
| 9 | MATRIZES×PARAMÉTRICOS | eigen/charpoly simbólicos = ausência estruturada; caminho racional-exato end-to-end (integral→Gauss/testemunha) fecha | DESIGN + GAP já listado (SLD-01/MAT-04) | xd9-* |

## Caso 1 — DIFFERENTIVE × LINALG

| Caso (probe) | Comportamento observado | Classificação | Ação |
| --- | --- | --- | --- |
| XD1a/b/c/e | derivada componente-a-componente de Vector/Matrix com funções/sombras/potências sai EXATA (x²→2x, sen→cos, exp→exp); helper público novo NÃO necessário — o canal é o loop do consumidor sobre `at(r,c)`+`differentiate` (mesma decisão de superfície de `matrix_power`: composição vale, sem API wrapper) | DESIGN | teste fixa em `xd1-diferenciada-componente-a-componente`; nenhuma superfície nova (regra 1 do mission_rules respeitada) |
| XD1f | regra do produto completa `(Mv)·w` nas TRÊS parcelas ((M'v)w+(Mv')w+(Mv)w') fecha `expr_equal(expand(l),expand(r))`; com apenas duas parcelas NÃO fecha — correto (dv≠0, dw≠0) | DESIGN | golden `xd1-leibniz-matricial` (prova simbólica, zero tolerância) |
| XD1d | `differentiate(list(...))` devolve AUSÊNCIA estruturada (List fora das formas diferenciáveis) — contrato escalar INTACTO; o canal público agora existe como porta ADITIVA `derive_vector` (N4=A, decisão do usuário) com FailureKind propagado por componente | GAP → FECHADO por N4=A | registered como XDO-01, concluído pela ordem 3 da execução DEC/N; teste `xd1-diferenciada-componente-a-componente` mantém o pin da ausência escalar + asserts positivos novos sobre a porta |

## Caso 2 — INTEGRAL × LINALG

| Caso (probe) | Comportamento observado | Classificação | Ação |
| --- | --- | --- | --- |
| XD2a | `integrate()` por elemento produz formas exatas (t³/3, sen t, −cos t, 3t) que alimentam `Matrix::from_rows` sem atrito | DESIGN | golden `xd2-matriz-construida-de-integrais` |
| XD2b/c | `dot(matvec(M(t),v),w)` compõe AST de integrais dentro de produtos internos; derivada do produto ≡ produto dos integrandos (oráculo `equivalent`) quando v,w constantes; dependência de t exige Leibniz completo (caso 1) | DESIGN | idem + teste de identidade cruzada |
| XD2e/f | definidas racionais (1/3, 6) viram entradas de matriz; `determinant` (Bareiss fracionário) devolve −6 EXATO — cadeia integral→linalg sem float nenhum | DESIGN | golden com comparação racional exata |
| XD2d | roundtrip `to_expression`→`try_matrix` preserva entradas vindas de integrate | DESIGN | golden (posição 2-based conferida; nota F9 continua registrada nos findings) |

## Caso 3 — SOLVE × COMPLEX (gr-X01/X02/X03)

| Caso (probe) | Comportamento observado | Classificação | Ação |
| --- | --- | --- | --- |
| XD3a (antes) | raízes de x²+1 saíam como `complex_number(0, constant("i"))` — impressas `0+ii`; `complex_abs` devolvia `sqrt(i²)` (FALSO: \|i\|=1); `complex_conjugate` invertia dentro do par de modo incoerente; `complex_expand` não fechava a testemunha | **BUG (crítico)** | CORRIGIDO em `src/solver/solve_detail.cpp` (`quadratic_roots` → `conjugate_pair`: slot im guarda o COEFICIENTE REAL canônico, contrato "ambas REAIS" de complex.hpp) — **gr-X01**. Goldens: repr `0±1`, ±2i Cardano, coeficiente real (1/2)√8 para disc<0 não-quadrado |
| XD3a-cardano | `append_imaginary_pair` em `src/solver/cardano_detail.cpp` tinha a MESMA convenção duplicada | **BUG** | CORRIGIDO junto (**gr-X01b**): quartil x⁴+3x²−4 → ±2i em coeficiente real + ±1 reais completos; filtro SolveDomain::Real intacto (usa `is_complex_number`, tipo-de-nó, imune à mudança) |
| XD3b | `SolutionSet::solutions` é `vector<vector<Replacement>>`, mas o `substitute` público só aceitava `initializer_list` — header de solve.hpp promete "ligações aplicáveis direto em substitute()" e isso era FALSE por sobrecarga | **BUG (interface)** | CORRIGIDO aditivamente: `substitute(e, vector<Replacement>)` em structural.{hpp,cpp} (**gr-X03**; substituição profunda já existente via `replace_deep`). Apêndices D/E de docs/API.md regenerados (`gen_api_surface.sh --write`) |
| XD3b pós-fix | substituir cada raiz em x²+1 via a ponte NOVA + `complex_expand` zera EXATO em ℚ(i) (`try_rational()==0`, zero tolerância) | DESIGN (pós-fix) | golden **gr-X02** (`xd3-testemunha-zera-equacao`) |
| XD3c/d | \|i\|=1 exato; z·z̄=\|z\|²=1 exato via `complex_expand`; \|z̄\|=\|z\| | DESIGN (pós-fix) | golden `xd3-identidades-modulo-conjugado` |
| observação | `complex.cpp` CANONICIZA ±i puros como átomo `constant("i")` (saída de complex_expand), enquanto o solver agora emite nó `Complex(0,k)` — DUAS representações coexistem para o mesmo número; formatador lê ambas. Unificação exige equivalência em ℚ(i) | GAP | registrado como XDO-05 (casa com CPL-05/DEC-02) |

## Caso 4 — INTEGRAL × INTEGRAL (gr-X04)

| Caso (probe) | Comportamento observado | Classificação | Ação |
| --- | --- |--- | --- |
| XD4a/b | pipeline MANUAL já funcionava: ∫t dt=t²/2 → substitute → FTC(0,1) = 1/6 exato Closed | DESIGN | golden mantém as duas rotas convergindo ao mesmo valor |
| XD4c (antes) | `integrate_iterated` com N faixas devolvia NotSupported SEMPRE ("precisam de avaliação simbólica aninhada") — mesmo quando todas as etapas eram elementares e verificáveis | **BUG (limitação estrutural)** | CORRIGIDO em `src/calculus/integrate.cpp`: dobra interna (mais interna→externa) com estágio FTC formal `staged_bound_difference` (primitiva SEMPRE confirmada pelo oráculo `verified_primitive`; bordas simbólicas produzem forma formal com status `ConditionalUnchecked` — convergência assumida tipada, nunca alegada), etapa externa fecha por FTC racional; ConstantPolicy::None forçado nos estágios internos (constante intermediária poluiria o integrando externo) — **gr-X04**: ∫₀¹[∫₀ˣ t dt]dx = **1/6 EXATO** Closed; ∫₀¹[∫ₓ¹ y dy]dx = 1/3 exato; três níveis = x³/6 ConditionalUnchecked; faixas trocadas = x²/2 ≠ 1/6 (ordem literal do header demonstrada por VALOR); integrando não-elementar propaga NotSupported; ranges vazias = InvalidArgument |
| XD4d | `integrate_definite` pública mantém contrato estrito (bordas RACIONAIS) — não foi relaxada; só o caminho iterado ganhou estágios | DESIGN | documented no código; motor pleno de bordas segue GAP XDO-03 |

## Caso 5 — SERIES × TRANSCENDENTAIS (gr-X05)

| Caso (probe) | Comportamento observado | Classificação | Ação |
| --- | --- | --- | --- |
| XD5a/b/c/d/e/h | `taylor(sin(x²),7)` = x²−x⁶/6+O(x⁷) ✓; `taylor(x·log(1+x),5)` = x²−x³/2+x⁴/3+O(x⁵) ✓; `truncate_to_order` acrescenta O tipado ✓; O(...) atravessa componentes de vetor ✓ (tudo via derivação formal pública + fold compartilhado) | DESIGN | goldens `xd5-series-de-composicoes`, `xd5-truncate-residual-em-vetor`, `xd5-derivada-consistente-com-serie` (d/dx Normal(sen-truncada) ≡ série de cos) |
| XD5g (antes) | `compose_series(série-sen, x²)` com interna SEM residual: corpo legítimo (x²−x⁶/6) mas residual declarado `O(x)^5` — termo de grau 6 RETIDO sob ordem 5, violando o contrato do series.hpp ("O[x]^n retém expoentes ESTRITAMENTE menores") | **BUG** | CORRIGIDO em `src/calculus/series.cpp` (liberado trecho-a-trecho pelo tracing-transversal): ramo !inner usa `known_body(inner_series)` como base → O((x²)⁵) consistente — **gr-X05**. Regressão do contrato antigo (internas COM resíduos: min-order sobre termo interno) preservada por golden |
| observação | reindexação/plena álgebra de séries compostas (ComposeSeries Wolfram completo) segue fora — propagação aproximada documentada | GAP | registrado como XDO-04 (baixa prioridade) |

## Caso 6 — LIMIT × ESTRUTURAS

| Caso (probe) | Comportamento observado | Classificação | Ação |
| --- | --- | --- | --- |
| XD6a | `limit(List, point)` devolve valor nulo + status Unknown + FailureKind None — ausência HONESTA mantida no contrato escalar; o canal componente-a-componente agora existe como porta ADITIVA `limit_vector` (N4=A), análoga ao `limit_nested` escalar | GAP → FECHADO por N4=A | registrado como XDO-02, concluído pela ordem 3; teste `xd6-limite-sobre-list-ausencia` mantém o pin + controle escalar (x²→3 dá 9 exato) e adiciona o list resolvido pela porta nova |

## Caso 7 — NUMÉRICO × SIMBÓLICO

| Caso (probe) | Comportamento observado | Classificação | Ação |
| --- | --- | --- | --- |
| XD7a/b/d | `n_value(3+4i)` / `n_value(i)` / `n_value(x³/3 com símbolo)` → `!trustworthy` (BoundKind::Unknown) — comportamento atual É o esperado: ilha aproximada não cobre ℂ (D29/CPL-04) nem amostra símbolo livre | DESIGN | golden `xd7-numerico-sobre-complexos-e-integrais` fixa o contrato (ausência ≠ zero mágico) |
| XD7c | `nroots(x²+1)`: roots vazio, `complete=false` — grade real cega para pares complexos e completude NUNCA alegada | DESIGN | cross-ref NUM-04 (já no TODO); golden confirma a honestidade |
| XD7e | bisseção com expressão contendo complex_number → NotSupported estruturado (amostrável exige sinal real) | DESIGN | golden |
| XD7f | validação cruzada POSITIVA: primitiva saída de `integrate` vale como integrando numérico — Simpson ≈ 1/12 dentro da própria cota reportada E dentro de 1e-7 da janela racional (tolerância explícita da spec) | DESIGN | golden `xd7-validacao-cruzada-simpson-ftc` |
| XD8a | `n_minimize` sobre resultado de integrate (x²/2−2x) converge x*=2 em 1e-6, cota jamais Rigorous | DESIGN | golden `xd7-otimizacao-consome-integrate` |

## Caso 8 — OPTIMIZE/LP × INTEGRAIS

| Caso (probe) | Comportamento observado | Classificação | Ação |
| --- | --- | --- | --- |
| XD8b | objetivo CONSTRUÍDO de integrate porém com símbolo livre → `linear_programming` devolve status!=Optimal + NotSupported ESTRUTURADO (program_is_rational barra — contrato MAT-02) | DESIGN | golden `xd8-lp-rejeita-objetivo-simbolico` fixa o contrato |
| XD8c | controle LP puramente racional → Optimal, objetivo 2 exato | DESIGN | idem |
| nota estrutural | a AST NÃO tem nó "Integral inerte": "objetivo com integral dentro" só existe como RESULTADO de integrate (expressão avaliada). Não há forma de integral não-resolvido para o simplex/Otimizar consumir — o contrato NotSupported acima é o ponto certo | DESIGN | registrado como nota em XDO (sem item novo: MAT-02 já cobre a lacuna quando houver entrada não-racional plena) |

## Caso 9 — MATRIZES × PARAMÉTRICOS

| Caso (probe) | Comportamento observado | Classificação | Ação |
| --- | --- | --- | --- |
| XD9a/b | `eigensystem([[a,1],[0,b]])` → pairs vazios + NotSupported; `charpoly` com símbolos → null — ausências estruturadas, nunca coeficiente fabricado | DESIGN/GAP já listados | cross-ref SLD-01/MAT-04 (TODO); golden `xd9-parametrico-ausencia-e-racional-exato` |
| XD9c/d | charpoly diag(7,3) = x²−10x+21 exato; autovalores {3,7} com multiplicidade | DESIGN | golden |
| XD9e | sistema linear com ENTRADA = definida ∫₀²x³ (=4): Gauss exato → particular (1,1) com `unique()` provado; testemunha A·x=b conferida por construção | DESIGN | golden `xd9-sistema-linear-alimentado-por-integral` — cadeia integral→Gauss ponta a ponta |

## Correções aplicadas (resumo para o mantenedor)

| Arquivo | Mudança | Golden |
| --- | --- | --- |
| `src/solver/solve_detail.cpp` | `quadratic_roots`: par conjugado via novo helper `conjugate_pair` — slot im = coeficiente REAL canônico (antes `constant("i")` duplo-i) | gr-X01 |
| `src/solver/cardano_detail.cpp` | `append_imaginary_pair`: mesma convenção corrigida | gr-X01b |
| `include/symmath/algebra/structural.hpp` + `src/algebra/structural.cpp` | sobrecarga ADITIVA `substitute(e, vector<Replacement>)` (ponte SolutionSet→substitute anunciada no header de solve.hpp) | gr-X03 |
| `src/calculus/integrate.cpp` | `integrate_iterated` aninha faixas (estágios FTC-formais sob oráculo; ordem documentada; status ConditionalUnchecked quando borda externa simbólica; InvalidArgument em ranges vazias) | gr-X04 |
| `src/calculus/series.cpp` | `compose_series`: residual na escala composta quando a interna não é série (contrato "expoentes estritamente < ordem") | gr-X05 |
| `tests/modules/cross_domain_test.cpp` | NOVO binário (51 verificações) registrado em SYMMATH_MODULE_TESTS | — |
| `tools/probe_cross_domain.cpp` | probe versionado da auditoria | — |
| `CMakeLists.txt` | +1 nome na lista SYMMATH_MODULE_TESTS | — |
| `docs/API.md` | Apêndice E regenerado (`gen_api_surface.sh --write`) pela sobrecarga nova | — |

Nota de manifesto: nenhum arquivo novo em src/ ou include/ além dos existentes — todos pertencem
aos módulos dona já registrados em tools/modules.manifest (solver-symbolic, calculus-integral-series,
algebra-trig-structural). Binários de teste não participam do orçamento por módulo (module_budget mede
apenas objetos da lib), logo NÃO se cria domínio 'cross-domain' no manifesto — decisão registrada
para não inflar o manifesto (opção preferida pelo enunciado da missão).

## Portões

- `ctest` build-xdo (Debug + exceções): 100% incluindo module_cross_domain;
- modo default (NO_EXCEPTIONS) limpo: ver relatório final da missão;
- `python tools/function_length.py --check`: verde (violação transitória de quadratic_roots resolvida por extração de `conjugate_pair`);
- `bash tools/module_budget.sh --check build-embed`: bytes por módulo afetado relatados no relatório final.

## Gaps formais novos → docs/TODO.md seção XDO

XDO-01 (canal derivada vetor/List), XDO-02 (canal limite vetor/List), XDO-03 (motor pleno de
bordas simbólicas em integrais — hoje ConditionalUnchecked formal), XDO-04 (álgebra completa de
séries compostas), XDO-05 (unificação das representações de i: nó Complex vs átomo constant("i")).