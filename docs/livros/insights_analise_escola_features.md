# Insights dos livros N3 (Análise Real) + S17 (Funções e Gráficos) + S20 (Sequências e Séries) → backlog de features

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: **P-B `finite_sum` fechado 2026-12-27 (`14f44a3f`) e P-C `series_convergence` fechado 2026-12-27 (`a48c588a`)**; backlog §3: P-A e raio feitos.

**Fontes:** `docs/livros/{N3-real-analysis, S17-functions-and-graphs, S20-sequences-and-series}.epub`
(Math 3.0, © 2026 Duc-Tam Nguyen, CC BY-NC-SA 4.0 — mesma série do N2/A1–A4 já processados).
Extração via stdlib Python (`zipfile` + `html.parser`) sobre `EPUB/text/chNNN.xhtml`, capturando os
blocos `stmt example/theorem/proposition/pitfall` com o TeX real de `<annotation>`; saídas
intermediárias em `evidence/analise_read/` (ch_titles.txt, toc_all.txt, key_examples_tex.txt,
pins_candidates.txt, view_sel.txt, view_pins2.txt, view_pins3.txt, grep_*.txt). Capacidades medidas
por grep nas superfícies públicas reais (`include/symmath/{calculus,numeric,inequalities,engine,solver}`),
não presumidas. **Documento de pesquisa/design — nada implementado.** Molde:
`docs/livros/insights_n2_features.md` / `insights_algebra_features.md`. Convenções vigentes
respeitadas: Result nomeado, refusals append-only, `docs/politica_strings.md`, peso ROM
(`docs/size_ledger.md`), aproximações rotuladas `NumericOrigin`.

---

## 0. Fatos medidos da missão (anti-bloqueio, registrado)

- **Premissa da missão corrigida (medição própria):** o comando dado fala em "face REPL de gráfico
  ligada a `ui/render_2d.c` EXISTENTE (plotagem!)". **Medido: `ui/src/render_2d.c` NÃO plotagem** —
  é layout ASCII bidimensional de expressões (frações com traço, expoentes acima da base, alinhamento
  por linha-de-base); o cabeçalho do arquivo declara explicitamente que funções seguem fallback linear.
  A face-ploto de função é, portanto, **campo novo em ui/** (sem impacto ROM na lib) — avaliação completa
  na §5, que muda o veredicto de "reaproveitar" para "construir mínimo sobre `sm_grid`", ainda barato.
- Deslocamento arquivo→capítulo medido (difere da dica n−1/n−3 da missão): **N3 cap n = arquivo n−3**
  (front matter: About/How-to-use/Are-you-ready); **S17 e S20 cap n = arquivo n−4** (front matter de
  4 arquivos, incluindo "A note for teachers and parents"). Contagens: N3 = 21 arquivos, S17 = 21,
  S20 = 19. Nenhum capítulo intratável; todos mapeados pelos headings reais.
- Solutions existe nos três (N3 ch019, S17 ch019, S20 ch018) — fonte primária de pins; S17/S20 têm
  ainda milestone-checks com respostas anexas (ch017/ch018 e ch016/ch017).
- **Coordenação registrada:** recorrências lineares como objeto de primeira classe ficam sob o domínio
  do irmão `reader-fundamentos` (proposta `solve_linear_recurrence`, âncora D1 caps 6–7). O material de
  S20 cap 7 entra aqui apenas como corpus/pins cross-reference (acordo trocado via agent_send).

---

## 1. MAPA CAPÍTULO → TEMA (medido dos h1/h2/h3 reais)

### N3 — Real Analysis (caps 1–14)

| Cap. | Título | Temas principais |
|---|---|---|
| 1 | Distances: metric spaces from examples | normas, métricas discreta/p-adic/Hamming/edit; espaços de sucessões e funções; bolas, diâmetro |
| 2 | Open sets, closed sets and convergence | abertos/fechados; convergência de sucessões; pontos-limite; aderência/interior/fronteira; densidade; métricas equivalentes ("Testing a metric with a computer") |
| 3 | Completeness and the completion | sucessões de Cauchy; espaços completos; conjuntos fechados encaixados; completude; ℝ e ℚₚ |
| 4 | Compactness | coberturas; compacidade sequencial; R^m (Borel-Lebesgue); conjunto de Cantor |
| 5 | Continuous maps between metric spaces | continuidade em ponto; pré-imagem de abertos/fechados; homeomorfismo; Weierstrass de extrema/valor limitado; Heine-Cantor; Hölder/Lipschitz |
| 6 | Connectedness | conexidade; subconjuntos conexos da reta; componentes; conexidade por caminhos |
| 7 | Uniform convergence, normed spaces and C(K) | normas; **convergência uniforme vs pontual**; espaços de Banach; **limites/integrais/derivadas permutáveis sob uniforme**; mapas lineares limitados |
| 8 | Contraction mapping principle | Banach fixed point; **série de Neumann**; equações integrais; **Picard-Lindelöf**; dependência de dados; IFS |
| 9 | Baire category theorem | magros/gordurosos; teorema de Baire; funções não-diferenciáveis em nenhum ponto; boundedness |
| 10 | Equicontinuity and Arzelà-Ascoli | famílias equip-contínuas; Arzelà-Ascoli; existência de Peano; operadores compactos |
| 11 | Derivatives in normed spaces and the inverse function theorem | derivada como mapa linear; Gâteaux; cadeia; **IFT/implicita**; Newton em Banach; Link: ℝⁿ |
| 12 | Bounded variation and the Riemann-Stieltjes integral | variação total; decomposição de Jordan; saltos/Cantor; Riemann-Stieltjes; comprimento de arco |
| 13 | Measure zero, Lebesgue's criterion | conjuntos de medida zero; oscilação; **critério de Lebesgue integrabilidade**; q.t.p.; integral de Lebesgue (método Riesz) |
| 14 | Stone-Weierstrass | álilas/redecimentos de funções; Stone-Weierstrass; forma complexa/trigonométrica; melhor aproximação |

Front matter (About/How to use/Are you ready?) + Appendix A (Answers) + Solutions/Notation/Index.

### S17 — Functions and Graphs (caps 1–12) — nível escolar

| Cap. | Título | Temas principais |
|---|---|---|
| 1 | A function is a machine: domain and range | máquina f(x); solving f(x)=c; teste da linha vertical; **domínio natural**; intervalo; achar imagem resolvendo equações |
| 2 | Moving graphs: shifts, stretches and reflections | translações/stretches/reflexões; um teorema para todos os movimentos; ordem dos movimentos; forma b(x−h) |
| 3 | Symmetry: even and odd functions | definição par/ímpar; regras de soma/produto; **toda função = parte par + parte ímpar**; centros de simetria (toda cúbica tem um centro) |
| 4 | Absolute value and functions in pieces | \|x\| como distância; eq/ineq com valor absoluto; **funções por partes**; degraus/floor |
| 5 | Composite functions | composição; ordem; domínio da composta; desfazer uma função; **iteradas e pontos fixos** |
| 6 | Inverse functions | injetividade; f⁻¹; gráfico espelhado; restrição de domínio (ex.: x² em x≥0); regras |
| 7 | Dividing polynomials | divisão longa; teorema da divisão; **divisão sintética**; polinômio + fração própria; gcd |
| 8 | Remainder and factor theorems | resto f(a); fator (x−a); no máximo n raízes; polinômios iguais; interpolação por pontos dados |
| 9 | Which fractions can be roots? | raízes inteiras dividem a₀; **teorema da raíz racional p/q**; prova de irracionalidade (§9.4); cúbicas sem raíz racional |
| 10 | Graphs of polynomials | extremidades por grau; raízes × multiplicidade; sinais entre raízes; esboço; do gráfico à fórmula |
| 11 | Rational functions and asymptotes | reciprocidade; **assíntotas verticais×buracos (Thm 11.8/11.12)**; horizontais por graus (Thm 11.16); oblíquas via divisão (Thm 11.21); esboço completo |
| 12 | Sign charts: solving inequalities | sinal do produto; desigualdades polinomiais/racionais; valores absolutos; uso do chart |

### S20 — Sequences and Series (caps 1–11) — nível escolar

| Cap. | Título | Temas principais |
|---|---|---|
| 1 | Number patterns and their rules | listas; fórmula do n-ésimo termo; diferenças; várias regras cabem no mesmo começo |
| 2 | Arithmetic sequences | passo constante; aₙ=a+(n−1)d; lies-on-a-line; média dos vizinhos; juros simples |
| 3 | Gauss: 1+2+…+100 | truque dos pares; números triangulares; **soma aritmética (Thm 3.8)**; somas de ímpares/pares; volta ao nº de termos |
| 4 | Geometric sequences | fator constante; aₙ=ar^(n−1); o que a razão conta; papel intermediário |
| 5 | Sums of geometric sequences | **Thm 5.2 (soma finita)**; razão negativa; poupança/valores presentes; **anuidades Thm 5.12/5.17**, dívidas, ofertas comparadas |
| 6 | Sigma notation | sign Σ; deslocar índice; **regras de soma (lineares)**; somas conhecidas; **telescopagem (Thm 6.19)** |
| 7 | Recursion and Fibonacci | regras recursivas × explícitas; coelhos; proporção áurea *(API: território do irmão — §0)* |
| 8 | Proof by induction | padrões que falham; princípio das dominós; somas por indução; divisibilidade *(motor: território F1/F2)* |
| 9 | Sums of squares and cubes | fórmula por tabela; duas provas; **via telescopagem**; novos somas a partir de antigas |
| 10 | Can an infinite sum be finite? | Zeno; **somas parciais COMO definição**; crescimento sem limite; **teste do termo (Thm 10.15)**; agrupamento de Oresme; harmônica diverge (Thm 10.13); **teste da comparação (Thm 10.19)**; somas parciais limitadas (Thm 10.17) |
| 11 | Infinite geometric series | **Thm 11.2 (a/(1−r), \|r\|<1)**; decimais periódicos são frações (Thm 11.7); bolinhas/perpétuidades/bond (Thm 11.17) |

---

## 2. MATRIZ tema-do-livro × capacidade SymMath hoje (medida por grep nas superfícies públicas)

Base medida: `include/symmath/calculus/{series,limit,integrate,differentiate}.hpp`,
`include/symmath/numeric/{sum,value,roots,integrate}.hpp`, `include/symmath/inequalities/*.hpp`,
`include/symmath/engine/composition.hpp`, `include/symmath/algebra/{polynomial,rational,structural}.hpp`,
`include/symmath/core/{expression,assumptions,failure_matrix}.hpp`; comandos REPL reais em
`ui/src/session.c`; `ui/src/render_2d.c` lido integralmente.

### Núcleo séries/convergência (alvos S20 caps 10–11, apoio N3 cap 7)

| Tema do livro | Capacidade HOJE (evidência) | Veredito |
|---|---|---|
| Série geométrica infinita a/(1−r), \|r\|<1 (S20 Thm 11.2) | `series_sum(term, index, lower, hypotheses)` — fatia geométrica EXATA, DEC-32: \|r\|≥1 ⇒ `RefusedDivergent` com value nulo; hipótese declarada via `Assumptions` para r simbólico (series.hpp:80–118) | **EXISTE (núcleo)** |
| Divergentes nunca viram número | contrato DEC-32 documentado no header; Status `{ConvergedConditional, RefusedDivergent, RefusedOutOfFamily}` | **EXISTE** |
| Harmônica, 1/n², n!, alternantes (casos S20 cap 10) | hoje caem em `RefusedOutOfFamily` — recusa honesta mas SEM veredicto: o teste-do-termo/Oresme/comparação NÃO decidem | **AUSENTE** (a decisão existe no livro, não na engine) |
| Teste do termo (Thm 10.15: soma ⇒ termos→0) | nada; refutação barata antes de qualquer teste está ausente | **AUSENTE** |
| Testes-raiz / teste-da-razão / raio de convergência | grep `ratio_test|root_test|radius_of_convergence`: **zero**; o próprio series.hpp:93–95 **declara** o card "SER-RAD separado" como pendente ("RAIO DA FAMÍLIA... acessor público de raio segue no card SER-RAD separado") | **AUSENTE (gap DECLARADO pela casa)** |
| Séries de potências como objeto de primeira classe | `SeriesData` existe (termos+O(n), ponto de expansão inclusive ∞, `series_coefficient`, `compose_series`, `integrate_series`, `big_o`, `has_residual_term`); MAS não há raio/domínio de validade nem manipulação como objeto com critério de convergência | **PARCIAL** (objeto truncado existe; semântica de validade ausente) |
| Somas FINITAS fechadas em n: aritmética (Thm 3.8), geométrica (Thm 5.2), potências (cap 9), telescopagem (Thm 6.19) | só numérico: `n_sum`/`n_product` com `NumericStatus::NotConverged` (numeric/sum.hpp:34–43) — computa o número, não publica a fórmula em n | **AUSENTE** |
| Regras de soma/σ (lineares, deslocamento de índice — cap 6) | sem canal; `map_terms`/`nest` não somam | **AUSENTE** |
| Anuidades/perpétuidades/present-value (Thms 5.12/5.17/11.17) | consequences diretas das somas finitas/geométricas + log: nenhuma封装 nomeada; Expressão suporta (1+i)^n | **AUSENTE (consumidor das somas)** |
| Permutação limite↔integral↔série (N3 §7.4, Thm 7.8; N1 Thm 14.13 citado) | `integrate_series` é FTC **formal** [SER-CROSS-I]: publica antiderivada termo-a-termo sem hipótese de convergência/uniformidade no resultado | **PARCIAL (disciplina de hipótese ausente — ver insight I-2)** |

### Núcleo funções/gráficos (alvos S17)

| Tema | Capacidade HOJE (evidência) | Veredito |
|---|---|---|
| Limite em ±∞ (base das assíntotas horizontais) | `LimitPoint` aceita Extended; `positive_infinity()`/`negative_infinity()`; limit_detail cobre ∞ (src/calculus/limit_detail.cpp:302,1029+) | **EXISTE (peças)** |
| Assíntotas verticais/horizontais/oblíquas + buracos como objeto nomeado (S17 caps 11) | grep `asymptote`: **zero**; peças existem: `canon_poly_div` (gcd/divisão interna), `apart`+`together` no REPL, `limit` ±∞, `factor`/raízes do denominador via solver | **AUSENTE (costura pura)** |
| Domínio natural / buraco×assíntota (Thm 11.12: reduzir a termos mínimos decide) | sem canal; raízes do denominador + cancelamento são mecânicos sobre `gcd`+`factor` existentes | **AUSENTE (costura)** |
| Paridade even/odd (definição + detecção) | `Assumptions` JÁ tem predicados `Even/Odd` com `has_even/has_odd` (assumptions.hpp:23–66) — mas por DECLARAÇÃO; detecção PROVADA (substitute(−x)==f via `equivalent`) não tem canal | **PARCIAL (declaração existe; prova/detecção não)** |
| Decomposição parte-par+parte-ímpar (§3.4: f=(f(x)+f(−x))/2+(f(x)−f(−x))/2) | expressível manualmente com `substitute`; sem Result | **AUSENTE (costura S)** |
| Transformações de gráficos (shift/stretch/mirror, cap 2) | algebra de Expression cobre f(x)+k etc. como expressões; sem vocabulário de MOVIMENTOS — ok, Algebra basta; valor pedagógico vem da FACE (§5), não da lib | **PARCIAL (expressível; face ausente)** |
| Composição/cápsulas "máquinas em fila" (cap 5) | `compose_functions(outer, inner)`, `compose(e,{f1..})`, `nest/nest_list` (engine/composition.hpp:63–78) — composições como VALOR | **EXISTE** |
| Iteradas e pontos fixos (§5.5) | `fixed_point/fixed_point_report` estrutural (rewriting) + recusais nomeados (failure_matrix "fixed_point_functor_returns_absence") — é ponto-fixo de REESCRITA, não análise de iteração numérica | **PARCIAL (semântica diferente; registrar)** |
| Inversa de função (cap 6) | `inverse()` matricial existe; inversão de ESCALAR é solve(f(x)=y) — peças there, sem canal `inverse_function` com condição monótona/injetividade | **AUSENTE (costura M)** |
| Divisão sintética + teorema do resto (caps 7–8: f(a)=resto) | `canon_poly_div` interno (usado por rational/apart); RESTO f(a) é substituição direta; candidato-lista de raízes racionais vive privado em `find_rational_root` (expand_factor_detail.cpp:355) | **PARCIAL (mecânica existe; relatórios nomeados não)** |
| Teorema da raíz racional p/q COM lista de candidatos (cap 9) | `find_rational_root` provado dentro do pipeline de factor; face REPL `roots(polinomio)` existe; lista de candidatos didática (±divisores de a₀/aₙ) sem Result nomeado | **PARCIAL (motor sim, pedagogia não)** |
| Valor absoluto/ piso / sinal como funções | `FnKind::{Abs, Floor, Sign}` no catálogo (expression.hpp:67–68) | **EXISTE** |
| Funções por partes / Piecewise | nó ausente (grep zero); piecewise exigiria AST nova — registrado, não priorizado | **AUSENTE (custo L)** |
| Chart de sinais / desigualdades polinomiais-racionais (cap 12) | **módulo `inequalities` VIVO** (Relation/InequalitySystem/sign_of/verify_relation/transitive_chain em include/symmath/inequalities/) — Fase 3 (solve com desigualdades) está no backlog do irmão 'inequalities'; S17 cap 12 é CORPUS E ACCEPTANCE CRITERIA perfeitas para lá | **EM ANDAMENTO (irmão) — S17 alimenta, não duplica** |
| Interpolação por pontos (Thm 8.5, cap 8) | solver linear cobre Vandermonde manualmente; `least_squares` no backlog A1-P3 — ponte registrada | **AUSENTE (ponte A1)** |

### Núcleo análise-verificação (alvos N3 caps 2–5, 13)

| Tema | Capacidade HOJE | Verdict |
|---|---|---|
| Continuidade em ponto (= limite igual ao valor) | `limit()` existe com status/conditions; NÃO há asserção `continuous_at` nomeada nem classificação de descontinuidade | **AUSENTE (costura S sobre limit)** |
| Buraco×salto×indefinida como diagnóstico (N3 cap 5; S17 cap 11) | peças: limites laterais `DirectionKind::{FromAbove, FromBelow}`, buraco via gcd/P5-assíntotas | **AUSENTE (costura)** |
| ε-δ como witness (N3 cap 5; S17 Ex 11.15 dá M=600/ε−20 explícito) | `LimitResult` publica valor+conditions; nenhum WITNESS paramétrico em ε | **AUSENTE (shape de pin — insight I-1)** |
| Métrica/espaços abstratos, compacidade, Baire, Cantor, Stone-Weierstrass (N3 caps 1,4,6,9,14) | fora do escopo CAS-cálculo da AST atual (não há tipo espaço-métrico); registrado e pulado sem bloquear | **FORA (por design)** |
| Critério de Lebesgue / medida zero (N3 cap 13) | análogo direto já governa integrate (regime Jordan/contour, ConditionalUnchecked/Divergent em integrate.hpp:54–77); extensão formal seria costura de documentação | **PARCIAL (análogo existente)** |
| Contraction/Banach/Picard-Lindelöf como certificado de existência-unicidade p/ dsolve (N3 cap 8) | dsolvefamílias publicam soluções COM prova de resíduo; hipóteses de existência/unicidade global não modeladas | **REGISTRADO (horizonte longo, custo L)** |
| Newton emBanach/IFT genérico (N3 cap 11) | `n_roots_system`/Newton numérico existe (numeric/roots.hpp); versão simbólica-multivariada conversa com backlog N2-P7 | **PARCIAL (numérico existe)** |

---

> Seção removida na limpeza 2026-12-27 — pendência viva centralizada em `docs/PENDENCIAS.md` §L (L-FS/L-SER-CONV).
---

## 4. INSIGHTS METODOLÓGICOS — o que os três livros ensinam sobre COMO verificamos

### I-1. O limite É定义 de assíntota — e o livro dá o WITNESS ε↦M pronto — refs: S17 §11.3 (Ex 11.15, Thm 11.16), N3 cap 5 §5.1
O Ex 11.15 do S17 resolve "quando tanque chega perto de 30?" calculando 30−c(t)=600/(t+20)<ε ⇒
**M=600/ε−20** — a definição ε-M de assíntota horizontal executada como álgebraElementar. Lição de
design (espírito do I-1 do doc N2): quando a casa publicar limites/assíntotas, o Report podecarregar o
testemunho paramétrico (a desigualdade que vale para todo ε, ou no mínimo a condição que o certificou),
transformando "fecha" em "fecha POR QUEM". Sem witness novo: publicar a forma resolvida
(f−L, |f−L|<ε ⟺ ...) via machinery `inequalities` vigente quando decidir.

### I-2. Trocar limite↔integral exige HIPÓTESE uniforme visível no status — refs: N3 §7.2–7.4 (Thm 7.8, Ex 7.7 tents que migram), S20 cap 10 (soma = limite de somas parciais)
`integrate_series` é FTC formal [SER-CROSS-I]: integra termo-a-termo e publica sem estado de
convergência. O N3 mostra exatamente onde isso quebra: limitações pontuais NÃO permutam com integrais
(Ex 7.7: bumps que migram — d₁→0 mas sup permanece 1; Ex 5.6: avaliação é contínua em d∞ e em NENHUM
ponto em d₁), e o teorema que salva exige uniformidade (Thm 7.8; N1 Thm 14.13 citado no Ex 5.7).
Proposta de disciplina (custo S, precedentes claros): `integrate_series` ganha status espelhando
`IntegrationStatus` — `FormalOnly` (hoje, renomeado honestamente) vs `UniformityDeclared` (hipótese
via `Assumptions`, same pattern DEC-32 do `series_sum`). Nada de promoção silenciosa de formal a
convergente — é o "closed ≠ proved" da FTC-PARAM aplicado a séries.

### I-3. Certificados de divergência têm GRADUAÇÃO de economia: teste do termo primeiro, comparação depois — refs: S20 Thm 10.15/10.19/10.12/10.17
O cap 10 ordena os testes por CUSTO: termo≠0 refuta numa linha (Ex 10.16); comparação com benchmark
decide famílias inteiras (Thm 10.19); Oresme agrupa; só cotas de somas parciais PROVAM convergência
(Thm 10.17). Tradução: o Resultado de convergência deve carregar a ORIGEM tipada do veredicto
(append-only: `TermTestProved | ComparisonAgainst{p} | BoundWitness{cota} | Grouping`), e a cota/benchmark
vem junto como evidência — mesma disciplina do I-4 do doc de álgebra (certificado da fonte que provou),
aplicada a análise. Um `Undetermined` sem listar o que tentou repete o erro do caminho-único que o N2
combate no limite multivariado.

### Bônus I-4. A soma finita é uma ANTIDERIVADA discreta: telescopagem como prova pública — refs: S20 Thm 6.19, cap 9 (§9.3), Ex 6.21–6.22
A identidade telescópica única Σ[g(k+1)−g(k)] = g(n+1)−g(1) gera TODAS as fórmulas do cap 3 (Gauss),
do cap 6 (Ex 6.21 — Gauss "a fourth time") e do cap 9 (Σk² via k³−(k−1)³; §9.3 faz exatamente isso).
É o FTC em sentido discreto. Insight de implementação: `finite_sum` (P-B) com campo `certificate`
(carregando o par g) publica a PROVA estrutural, não só o resultado — coerente com "sem prova nada
publicado" quando a prova é uma identidade algébrica verificável por `expand` (custo trivial: verificar
certificate ≡ expand(g(k+1)−g(k)) − term == 0).

### Bônus I-5. Casos-reaiscitados como corpus de pins financeiros/históricos — refs: S20 cap 5 (Thm 5.12/5.17/5.14), cap 11 (Thm 11.17), Ex 5.3 (papiro Rhind)
O S20 traz aplicações monetárias HONESTAMENTE resolúveis: anuidade poupança (Ex 5.13: P≈210.77,
rotulado aprox.), dívida de cartão (Ex 5.23: n=41 pagamentos, último ~15.49), perpetuidade (Ex 11.18:
600/0.04=15000 exato), bond price (Ex 11.19: taxa↑ preço↓ — pin direcional) e o papiro de Rhind
(19607, Ex 5.3) como pin histórico. Estes são os "exemplos-reais" que viram acceptance criteria do
P-B/P-C na série escolar — valor demonstrável imediato.

---

## 5. AVALIAÇÃO DA FACE-PLOTO (S17 × ui/) — escopo mínimo proposalado

**Correção medida (registrada em §0):** `ui/src/render_2d.c` não é plotador — é compositor ASCII de
expressões (frações/expoentes/caixas), com contrato measure-before-draw (devolve −1 ANTES de desenhar
se estoura a caixa; chamadora cai em modo linear). Não há nenhum canal de amostragem de função no ui/
hoje (grep `sample|plot` em ui/: zero). Logo a face-ploto é greenfield em ui/, mas a infra favorece:

1. **`sm_grid` pronto:** grade de caracteres com put/cell/init + política de estouro honesta — exatamente
   o primitivo que um plot ASCII precisa (eixos + coluna por amostra);
2. **Avaliação numérica pronta na lib:** `substitute(expr,{x,v})` + `n_value(expr, digits)` publicam
   approximação com `BoundKind` — cada ponto do gráfico nasce rotulado `NumericOrigin` (nunca exato);
3. **Comando CMD() maduro** em session.c (padrão aridade/recusas já estabelecido — precedentes find_root/n_sum);
4. **Zero ROM na lib:** tudo vive em ui/ (C puro) — não toca size_ledger; perfil embed intocado.

**Escopo mínimo proposalado (~300–400 linhas C em ui/, command único):**
```
plot(x^2 - 3, -4 .. 4)          # janelax fixa; y auto-escala pelas amostras finitas
```
- Amostra W_colunas (default largura do terminal, teto local 240) pontos x_i uniformes em [xmin,xmax];
  para cada: substitute + n_value (16 dígitos default); valores não-finitos/erro ⇒ célula vazia com
  marcador nominal ('?' ou '.'), publicado no rodapé como AUSÊNCIA (nunca linha ligada sobre buraco);
- eixos: linha-zero de y e coluna-zero de x quando o eixo cruza a janela; rótulos numéricos mínimos;
- POLOS/assíntotas: marcação honesta por heurística VISUAL (salto de sinal + magnitude crescente ⇒
  coluna '|' tracejada) ROTULADA como estimativa — a CLASSIFICAÇÃO formal é trabalho da lib (P-A/P-F),
  não da face; a face só desenha;
- recusas nomeadas seguindo o padrão CMD(): expr não-univariada, janela inválida, expr sem avaliação;
- corpus REPL: um caso por família (parábola com eixo fora da janela, 1/x com polo, |x|, floor).

**Veredicto:** VIÁVEL e barato; maior alavancagem VISÍVEL da série escolar (S17 inteiro é sobre
*ver* gráficos — transforms cap 2, paridade cap 3, formas cap 10–11 ganham demo instantânea:
`plot(x^2)` vs `plot((x-2)^2)-1` ensina cap 2 sozinho). Riscos mapeados: (a) precisão double em
tangências/filhas — mitigar com nota "~aproximado" no rodapé; (b) symbols livres além de x ⇒ recusa
nomeada (mesma disciplina symbol_not_bound do numv); (c) altura do terminal — reusar política
measure-first do render_2d. Recomendação: sprint-1 junto com P-E (paridade), pois paridade+ploto se
demonstram mutuamente.

---

## 6. Resumo executivo

**TOP-5 features:**
1. **P-A** `analyze_rational`: assíntotas verticais/horizontais/oblíquas + buracos (costura S-M sobre
   gcd/divisão/limit; pins ricos do S17 cap 11; habilita P-F).
2. **P-B** `finite_sum`: somas fechadas em n com CERTIFICATE telescoping (Gauss/anuidades/papiro;
   composition com solve; financeiro real como corpus). **[FECHADO 2026-12-27 — `14f44a3f`]**
3. **P-C** `series_convergence`: RAIO + testes razão/raiz — fecha o card SER-RAD que a própria casa
   já declarou pendente em series.hpp. **[FECHADO 2026-12-27 — `a48c588a`]**
4. **FACE-PLOTO** `plot(f, a..b)` em ui/ sobre sm_grid+n_value — custo mais baixo, valor visível
   máximo para o nível escolar (§5).
5. **P-E+P-F** paridade provada/classificador de descontinuidade — dois costs S que usam
   substitute/limit/laterais existentes e pinam a ponte declaração(Assumptions Even/Odd)↔prova.

**Top-3 insights metodológicos:**
1. **I-2** troca limite↔integral exige hipótese uniforme VISÍVEL no status — `integrate_series`
   formal-only hoje merece o mesmo tratamento ConditionalUnchecked da FTC-PARAM (N3 Thm 7.8/Ex 7.7).
2. **I-3** veredictos de convergência/divergência com ORIGEM tipada e economia de teste
   (termo→comparação→cota), nunca `RefusedOutOfFamily` cego distinguindo mal divergente de convergente.
3. **I-1/I-4** publicar PROVA junto do valor: witness ε↦M em limites (S17 Ex 11.15) e par telescoping
   em somas (S20 Thm 6.19) — a identidade verificável por expand custa quase nada e materializa
   "sem prova nada publicado".

*(Coordenação: recorrências→irmão reader-fundamentos; Solve-com-desigualdades (S17 cap 12) já é Fase 3
do módulo inequalities — este doc fornece corpus/acceptance, não API paralela.)*

*Gerado em pesquisa; artefatos brutos em `evidence/analise_read/`. Próximo passo natural: transformar P-A e a
face-ploto em issues com os pins do S17/Solutions como acceptance criteria.*