# Insights dos livros F1–F4 + D1 (fundamentos/discretos) → backlog de features + avaliação de pertinência CAS-vs-fundamentos

**Fontes:** `docs/livros/{F1-proofs, F2-logic, F3-set-theory, F4-formal-mathematics,
D1-discrete-mathematics}.epub` (Math 3.0, © 2026 Duc-Tam Nguyen, CC BY-NC-SA 4.0 — mesma série
do N2/A1–A4 já processados). Extração via stdlib Python (`zipfile` + `html.parser`) sobre
`EPUB/text/chNNN.xhtml`, com MathML preservado como texto `$...$`; saídas intermediárias em
`evidence/found_read/` (epub_map.txt, titles.txt, text/*.txt — os 5 livros inteiros em texto puro,
probe_present.cpp, probe_absent.cpp, probe_results.txt). Capacidades medidas por grep nos headers
públicos **e por probe de compilação real** contra `include/symmath.hpp` + link em
`build/libsymmath.a`: `probe_present.cpp` compilou, linkou e rodou OK; `probe_absent.cpp` falhou
com erro de compilação nos 13 símbolos testados (evidência em `evidence/found_read/probe_results.txt`).
**Documento de pesquisa/design — nada implementado.** Molde: `docs/livros/insights_n2_features.md`
e `insights_algebra_features.md`. Convenções vigentes respeitadas: Result nomeado, refusals
append-only, `docs/politica_strings.md` (zero strings internas), aproximações rotuladas
`NumericOrigin`, peso ROM arbitrado (`docs/size_ledger.md`).

---

## 0. Fatos medidos da missão (anti-bloqueio, registrado)

- **Nenhum capítulo intratável**; os 5 EPUBs foram mapeados inteiros pelos `<h1>/<h2>` reais
  (`evidence/found_read/titles.txt`) e o texto completo extraído para `evidence/found_read/text/`.
- Contagem de arquivos: **F1 = 16**, **F2 = 18**, **F3 = 18**, **F4 = 20**, **D1 = 20**.
- Deslocamento arquivo→capítulo **diferente por livro** (medido, padrão da série confirmado):
  - **F1**: cap n = arquivo n−1 (ch002→cap 1 … ch013→cap 12; ch014 Solutions, ch015 Notation, ch016 Index) — igual ao A1;
  - **F2/F3/F4**: cap n = arquivo n+3 (front matter de 3: About this book / How to use this book / Are you ready?; capítulos em ch004..ch014; depois apêndices/Solutions/Notation/Index) — igual ao A2–A4;
  - **D1**: cap n = arquivo n+1 (ch001 só "About this book"; capítulos em ch002..ch017; ch018 Solutions, ch019 Notation, ch020 Index).
- **Solutions existe nos 5 livros** (F1 ch014, F2 ch016, F3 ch016, F4 ch019, D1 ch018) + cada
  capítulo traz seção Exercises/Answers inline — fonte de pins exatos, padrão idêntico ao lote anterior.
- Cada livro tem **boxes "In Lean"** com teoremas checados em Lean e nomes canônicos
  (ex.: `Math3.F1.pc_rsa_correct` — RSA decrypts correctly; `Math3.D1.rec_hanoi_moves` — Hanoi
  2ⁿ−1 provado). F4 é o próprio manual desse pipeline (cap 11: `book.json`, `EDITION`,
  `checkaxioms`/`checkimports`). Isso é o vocabulário literal dos **certificados tipados já
  propostos** (insight I-4 do lote álgebra).
- Console cp1252 não imprime Unicode matemático: todas as saídas com ℕ/ℚ/√/ω foram escritas em
  UTF-8 em arquivos (`PYTHONIOENCODING=utf-8`), nunca no console — conforme orientado.
- Fato incidental registrado (não bloqueante): o pré-requisito do cap 9 da F1 cita "congruence
  modulo n (Example 6.13)" num contexto que parece ser numeração interna de outra versão; o
  conteúdo de congruências está de fato no cap 9 (§9.4). Também medido: o módulo
  `inequalities/inequality.hpp` **não** está agregado no header único `symmath.hpp` (o probe
  precisou de include explícito) — fato neutro, registrado por quem medir.

---

## 1. MAPA CAPÍTULO → TEMA (completo, medido dos títulos reais)

### F1 — Proofs (caps 1–12)

| Cap. | Título | Temas principais |
|---|---|---|
| 1 | Statements and connectives | valores-verdade; ¬∧∨; ⇔; equivalência lógica; tautologias; primeira olhada em Lean |
| 2 | Quantifiers | predicados e seus DOMÍNIOS; ∀/∃; negar quantificadores; ordem de quantificadores aninhados; existência-e-unicidade; quantificadores em Lean |
| 3 | Proofs | prova direta; par/ímpar; contrapositiva; contradição; casos/exaustão; CONTREXEMPLOS; provas em Lean |
| 4 | Sets | subconjuntos e IGUALDADE de conjuntos; união/interseção/diferença; leis da álgebra de conjuntos; famílias indexadas; conjuntos-partes e produtos; paradoxo de Russell |
| 5 | Functions | regra vs gráfico; imagem/preimagem; composição; injetiva/sobjetiva/bijetora; função inversa; sucessões e famílias |
| 6 | Relations, equivalence and order | relações como pares; reflexiva/simétrica/transitiva; classes de equivalência; partições; QUOTIENTES e funções bem-definidas; ordens parciais/totais; supremo |
| 7 | Induction and recursion | ℕ e indução; indução forte; boa-ordenação; definições RECURSIVAS; TEOREMA BINOMIAL (Def 7.31 regra de Pascal, fib., Fibonacci Def 7.26) |
| 8 | The integers and division | divisibilidade; algoritmo da divisão (Thm 8.12); MDC; identidade de BÉZOUT (Thm 8.22); representação em base b |
| 9 | Primes and congruences | primo/lema de Euclides; infinitude dos primos; TEOREMA FUNDAMENTAL DA ARITMÉTICA; CONGRUÊNCIAS; inversos mod n; Fermat/Euler; φ multiplicativo; CRT; SQUARE-AND-MULTIPLY (Alg 9.26); **RSA com números pequenos** (§9.7) |
| 10 | Cardinality | mesmo tamanho; finito; contável; argumento diagonal; teorema de Cantor; Schröder-Bernstein; hipótese do continuo e AXIOMA DA ESCOLHA |
| 11 | From ℕ to ℚ | construção dos racionais (fecho do domínio exato da casa) |
| 12 | Reading and writing proofs, with Lean | síntese das técnicas; leitura/escrita de provas |

### F2 — Logic (caps 1–11)

| Cap. | Título | Temas principais |
|---|---|---|
| 1 | Propositional formulas and truth tables | fórmulas; 2^{2ⁿ} funções-verdade; tabelas como teste exaustivo; equivalência lógica |
| 2 | Normal forms, Boolean algebras and SAT | DNF/CNF; blow-up exponencial (Prop 2.6); conectivos funcionalmente completos; álgebras booleanas e Stone (ultrafiltros); **problema SAT**; fórmulas Horn (algoritmo de marcação linear, Alg 2.27); **DPLL** (Fig 2.1: 3 nós visitados vs 16 linhas da tabela); dureza das fórmulas-pombo |
| 3 | Natural deduction for propositional logic | regras de inferência; dedução natural |
| 4 | Soundness and completeness for propositional logic | ⊨ vs ⊢; correção e completude |
| 5 | First-order languages and structures | linguagem FO; estruturas; satisfação |
| 6 | Natural deduction for first-order logic | ∀/∃ nas regras; corretude |
| 7 | Gödel's completeness theorem by Henkin's method | toda teoria consistente tem modelo |
| 8 | Compactness and the Löwenheim-Skolem theorems | compactidade; modelos contáveis de qualquer teoria infinita |
| 9 | Definable sets, theories and interpretations | definiabilidade; interpretações |
| 10 | Peano arithmetic and its nonstandard models | PA; modelos não-padrão |
| 11 | A statement of the incompleteness theorems | primeiro/segundo teoremas da incompletude; estrada para o volume F5 |

### F3 — Set theory (caps 1–11)

| Cap. | Título | Temas principais |
|---|---|---|
| 1 | The paradoxes and the axioms of ZFC | Russell/frase-spúrio; axiomas ZFC (Def 1.26 inclui AC) |
| 2 | Relations, functions and ℕ inside ZFC | tudo construído dentro de ZF |
| 3 | Well-orders and ordinals | ordem bem-fundada; ordinais |
| 4 | Transfinite induction and recursion | princípio da indução transfinita |
| 5 | Ordinal arithmetic and the Cantor normal form | soma/produto ordinais; forma normal |
| 6 | Cardinals and products/unions | aritmética cardinal; teorema de Hartogs |
| 7 | The axiom of choice, Zorn's lemma and the well-ordering theorem | as quatro afirmações são EQUIVALENTES sobre ZF (Fig 7.1); usos de Zorn: extensão de ordem total, conjunto independente maximal, BASE de todo espaço vetorial |
| 8 | Cofinality, regular cardinals and König's theorem | cofinalidade; limite de König |
| 9 | Filters, ultrafilters, clubs and Fodor's lemma | filtros; ultrafiltros NÃO-principais de 𝒫(ℕ) existem SEM descrição (existência-sem-algoritmo) |
| 10 | The cumulative hierarchy and the reflection principle | hierarquia cumulativa V_α; reflexão |
| 11 | Sets in Lean: types, Set, Cardinal, Ordinal and ZFSet | o toolbox de formalização |

### F4 — Formal mathematics (caps 1–11)

| Cap. | Título | Temas principais |
|---|---|---|
| 1 | Lean 4, the editor and the infoview | fluxo de trabalho interativo |
| 2 | Terms, types and propositions | Π/Sigma; Prop; Curry-Howard na prática |
| 3 | Tactic proofs and term proofs | have/calc; prova como termo |
| 4 | Structures, classes and instances | type classes; hierarquias algébricas |
| 5 | The layout and naming conventions of Mathlib | onde mora cada definição; nomes |
| 6 | Finding lemmas | busca como competência |
| 7 | Automation | simp/omega/decide; automatizáveis vs não |
| 8 | Sets, functions and quotients in Lean | Quotient; bem-definido |
| 9 | **Formalizing a chapter of A1 end to end** | cap 6 de A1 (mapas lineares) virado um arquivo Lean: Def 9.1 (formal statement: o checador verifica PROVAS, nunca os enunciados — humanos leem definições/enunciados); rank-nullity provado DUAS vezes |
| 10 | Large projects and blueprints | dependências entre declarações |
| 11 | **How math3-lean is built** | ties label↔declaração; `book.json` coletado por `bookexport`; `EDITION` pinna o commit do toolchain+Mathlib; `checkaxioms`/`checkimports` rodam por mudança |

### D1 — Discrete mathematics (caps 1–16)

| Cap. | Título | Temas principais |
|---|---|---|
| 1 | Counting principles | produto/soma; árvores; fatias/stars-and-bars (Thm 2.15 adiante) |
| 2 | Permutations and combinations | arranjos; combinações; MULTINOMIAL (Thm 2.23); MISSISSIPPI (Ex 2.21); times nomeados/não-nomeados (Ex 2.22); caminhos por ponto |
| 3 | Binomial coefficients | Pascal; somas de linhas; identidade de Vandermonde (Thm 3.7); caminhos em rede (§3.5) |
| 4 | The pigeonhole principle | versão funcional; usos clássicos |
| 5 | Inclusion and exclusion | 2, 3, k conjuntos; derangementos (§5.3); sobrijeções (§5.4); estimativa de anomérios |
| 6 | **Recurrences** | Hanoi Tₙ=2Tₙ₋₁+1⇒2ⁿ−1 (Prop 6.1, box Lean); linhas no plano Lₙ=1+n(n+1)/2; coelhos/Fibonacci; radicais LINEARES com raízes distintas (Thm 6.8), múltiplas (§6.3), complexas; solução PARTICULAR para forcing Q(n)sⁿ (Prop 6.17); Binet/golden ratio (§6.5) |
| 7 | **Generating functions** | séries FORMAIS (Def 7.1: convergência NÃO entra); GF ordinária; produto=convolução (Prop 7.3); F(x)=ΣFₙxⁿ como fração; (1+x)ⁿ guarda a linha n de Pascal; palavras sem dois 1s consecutivos |
| 8 | Set partitions, integer partitions, Stirling | números de Stirling 1ª/2ª espécie; Bell; partições inteiras |
| 9 | Graphs | grafo/caminhos/grau; handshake lemma; isomorfismo |
| 10 | Walks, paths and connectivity | componentes; matriz de adjacência conta walks |
| 11 | Trees | características; Arboridade; caminhadas em árvores |
| 12 | Matchings | matching máximo; casamentos bipartidos |
| 13 | Colorings and planar graphs | coloração cromática; teorema dos 5 cores; planaridade/fórmula de Euler |
| 14 | A little Ramsey theory | R(3,k); números de Ramsey |
| 15 | Discrete probability | espaços amostrais; distribuição hipergeométrica/binomial; esperança; números harmônicos |
| 16 | Asymptotics and algorithms | O/Ω/Θ; ordenação de crescimentos; merge-sort n log n vs insertion n² (10⁶ itens: <0,5 s vs ~7 min no servidor do livro); master theorem; busca binária com loop-invariant |

---

## 2. MATRIZ tema-do-livro × capacidade SymMath hoje (medida por grep + probe de compilação)

Base medida: `include/symmath/core/{integer,rational_value,equivalence,assumptions,failure,failure_matrix,complexity,machine_precision,interval}.hpp`,
`algebra/{polynomial,rational,simplify}.hpp`, `calculus/series.hpp`, `solver/solve.hpp`,
`numeric/{sum,roots,value}.hpp`, `linalg/eigen.hpp`, `inequalities/inequality.hpp`.
Probe presente (compilou+linkou+rodou): `Integer::from_decimal/divmod/operator%`, `gcd(Integer,Integer)`
(integer.hpp:142), `equivalent`, `Assumptions/PredicateKind` (assumptions.hpp:21–43),
`polynomial_gcd(_report)`, `gamma` (expression.hpp:67), `n_sum` com `convergence_verified`/warnings,
`solve/SolutionSet`, `integration_refusal_name(IntegrationRefusal::NoVerifiedPrimitive)`.
Probe ausente (**todos com erro de compilação medido**): `binomial_coefficient`, `factorial`,
`primeQ`, `mod_pow`, `chinese_remainder`, `euler_phi`, `solve_linear_recurrence`, `tautology`,
`sat_check`, `inclusion_exclusion`, `fibonacci`, `stirling_second`, `proof_certificate`.
Grep zero-ocorrências confirmam também: `probability|distribution`, `graph|vertex|edge`,
`partition_counting`, `induction` como canal de engine.

### Infraestrutura de prova/verificação (F1+F4 — o coração deste cluster)

| Tema | Capacidade HOJE (evidência) | Veredito |
|---|---|---|
| Aritmética inteira arbitrária, divisão, MDC (F1 cap 8) | `Integer` com limbs+SSO, `divmod` (integer.hpp:134), `operator%`, `gcd(a,b)` amigo (:142), `bit_length/fits_long_long`; probe OK | **EXISTE** |
| Divisibilidade/congruência como canal nomeado (F1 cap 9) | só `%` bruto; sem `mod_pow`, `primeQ`, `euler_phi`, inverso-modular, CRT (probe ✗) | **AUSENTE** |
| gcd/resultante/discriminante/square-free em Q[v] (análogo cap 8 polinomial) | `polynomial_gcd(_report)` com 5 literais canônicos de recusa (polynomial.hpp:99–144) | **EXISTE (vértice)** |
| Indução simbólica / recursão estruturada (F1 cap 7) | nenhum canal (grep zero); recursion de usuário via custom_function é expressível mas sem prova nem verificação | **AUSENTE** |
| Decidibilidade de igualdade sob prova (transversal) | `equivalent(a,b,h)`: provável-true SÓ sob prova (canonização a zero ou identidade catalogada); nunca falso-positivo; recusas nomeadas (equivalence.hpp:18–46); decidable em Q, recusa em payload opaco | **EXISTE (núcleo do cluster)** |
| Hipóteses/predicados/domínios (F1 cap 2) | `PredicateKind{Real,Integer,Positive,Nonzero,Greater,Less,Equal,...}` + `Assumptions` imutável com witness de domínio (assumptions.hpp:21–94); `domain_restrictions` preserva witnesses (rational.hpp:95) | **EXISTE (fragmento)** |
| Conectivos lógicos em nível de expressão | `LogicalOperator{And,Or}` + `Relation` existem MAS só para sistemas de desigualdades (inequality.hpp:81–93) e fora do agregado `symmath.hpp` (medido no probe); nenhuma AST de fórmula proposicional | **PARCIAL (fragmento)** |
| Tautologias/SAT/validade (F2 caps 1–2) | nada (probe ✗); a infraestrutura de decisão sob prova existe (`equivalent`), falta a camada de fórmula | **AUSENTE** |
| Metamate­matica FO/completude/compactidade/Gödel (F2 caps 5–11) | fora por design — ver §5 | **FORA (design)** |
| Certificados de prova tipados (F4 caps 2,9,11) | peças presentes SEM campo unificado: `IntegrationRefusal` append-only + literais canônicos (integrate.hpp:96–127); resíduo de verificação EDO (`residual_verified`); rótulo `NumericOrigin` (machine_precision.hpp:117); `ConditionalUnchecked`; matriz normativa `failure_matrix.hpp`; `Identifier::Origin{User,Generated}` (identifier.hpp:27) — mas nenhum `ProofOrigin` único em Results (probe `proof_certificate` ✗) | **PARCIAL (peças, falta o tipo guarda-chuva — P4)** |
| Cardinalidade/contabilidade/ZFC/ordinais/ultrafiltros (F1 cap 10, F3 todo) | fora por design — ver §5 | **FORA (design)** |
| Quocientes e bem-definido (F1 cap 6, F3 cap 2, F4 cap 8) | refletido na disciplina de witnesses: cancelamento racional NUNCA perde o witness original (rational.hpp:44–53; simplify.hpp:110–111); tipo `Quotient` não existe (não precisa, ver §5) | **PARCIAL (disciplina presente, tipo ausente por necessidade)** |

### Discretos (D1)

| Tema | Capacidade HOJE | Veredito |
|---|---|---|
| Contagem exata: fatorial/binomial/multinomial (D1 caps 1–3; F1 cap 7) | nada nomeado (probe ✗); nó `Gamma` existe (expression.hpp:67,531) mas é continuação analítica — NÃO substitui inteiros exatos de Pascal; `expand` pode abrir (1+x)^n pequeno mas sem canal combinatório | **AUSENTE** |
| Pombexo/inclusão-exclusão/derangementos (D1 caps 4–5) | exige família finita nomeada de conjuntos — sem representação de conjuntos finitos na casa | **AUSENTE (fronteira)** |
| **Recorrências lineares** (D1 cap 6) | peças TODAS existem: `characteristic_polynomial` (eigen.hpp), raízes exatas/RootOf/Cardano (solver), `linear_solve` para condições iniciais, rota Complex (coordenar complex-as-value), padrão de verificação por SUBSTITUIÇÃO/resíduo (ode_exact) — falta só a costura nomeada (probe ✗) | **AUSENTE (costura pura)** |
| Funções geradoras/séries formais (D1 cap 7) | `SeriesData`/`taylor`/`compose_series`/`big_o`/`has_residual_term` existem para séries ANALÍTICAS (series.hpp:34–78); semântica formal (convergência irrelevante, coeficientes como sequência) é outra coisa; território compartilhado com agente irmão S20 | **PARCIAL (sobreposição registrada)** |
| Stirling/partições/Bell (D1 cap 8) | nada (probe ✗) | **AUSENTE** |
| Grafos/árvores/matching/coloração/Ramsey (D1 caps 9–14) | nada; sem tipo grafo | **AUSENTE (fronteira — §5)** |
| Probabilidade discreta (D1 cap 15) | grep zero (`probab|distribution`) | **AUSENTE** |
| Assíntotas O/Ω e crescimento (D1 cap 16) | nó `BigO` tipado na AST + `has_residual_term` (para truncamento de séries, não classes de crescimento); `ComplexityFunction`/custo de expressão como VALOR (complexity.hpp:15–25); comparação de classes de crescimento ausente | **PARCIAL (infra distinta)** |

---

## 3. BACKLOG DE FEATURES PRIORIZADO

Critério: **(dependência estrutural × valor CAS × custo S/M/L)**. Peças de base já medidas
(aritmética `Integer` arbitrária, `gcd`, `divmod`, charpoly+raízes, `linear_solve`, `equivalent`
sob prova, padrão de resíduo/substituição) tornam várias features "costuras". Toda proposta segue:
Result nomeado com causa tipada append-only + literal canônico único (precedente
`integration_refusal_name`), aproximações rotuladas `NumericOrigin`, zero strings internas
(`docs/politica_strings.md`), sintaxe da casa preservada. CROSS-REFERENCE vivo: P3 conversa com a
fatia CRT certificada sugerida no lote álgebra (A4 cap 7, item "Fatia minúscula" da §5 daquele doc)
e com I-4 (certificados compostos mod-p) — mesmo espírito, aquí aplicado a inteiros.

### P1 — `solve_linear_recurrence`: recorrências lineares com coeficientes constantes — **custo M, valor altíssimo, costura de peças existentes; MESMA álgebra do dsolve de coeficientes constantes**

- **Definição-fonte (D1 cap 6, Thm 6.8 + §6.3–6.4):** sequência com aₙ = c₁aₙ₋₁+…+c_k aₙ₋ₖ (+ forcing Q(n)sⁿ):
  fatorar o polinômio característico, raízes rⱼ com multiplicidade mⱼ ⇒ solução homogênea
  Σ qⱼ(n)rⱼⁿ (deg qⱼ < mⱼ); particular por tentativa conforme Prop 6.17 (multiplicar por nᵐ quando s é
  raiz); constantes fixadas pelas condições iniciais via sistema linear; VERIFICAÇÃO substituindo na regra.
- **API proposta** (novo `solver/recurrence.hpp`):
  ```cpp
  struct RecurrenceSolutionResult {
    Expression closed_form;               // a(n) = ... em n símbolo livre (make_fn/sintaxe da casa)
    bool rule_verified;                   // fechamento substituído na REGRA: exatos nos primeiros termos
                                          //   + derivação estrutural da forma geral (origem P4)
    std::vector<long long> terms_checked; // até onde a substituição fechou — visível
    SolutionSet initial_conditions;       // propaga honestidade do solver (família se indeterminado)
    FailureKind failure; /* + causa append-only */
  };
  SYMMATH_API RecurrenceSolutionResult
  solve_linear_recurrence(const Expression& rule,     // ex.: a(n) == a(n-1) + 6*a(n-2) + f(n)
                          const std::vector<Expression>& initial_values);
  ```
  Raízes complexas caem na rota Complex (registrar coordenação com a frente complex-as-value —
  Ex 6.10 publica ω=(1+i√3)/2 e período 6). Forcing fora da família Q(n)sⁿ ⇒ recusa nomeada
  `ForcingFormUnsupported` (append-only), jamais silêncio. Pitfall do livro vira TESTE de comportamento:
  as constantes iniciais se aplicam à solução COMPLETA uₙ+hₙ, não à parte homogênea (Ex 6.18 Pitfall).
- **Pins reais (Examples + gabarito ch018):** Ex 6.9 aₙ=aₙ₋₁+6aₙ₋₂, a₀=1, a₁=8 ⇒ aₙ=2·3ⁿ−(−2)ⁿ
  (checagem do próprio livro: a₂=14 em ambas as vias); Ex 6.12 raiz dupla aₙ=6aₙ₋₁−9aₙ₋₂ ⇒ (2−n)·3ⁿ;
  Ex 6.13 raiz 1 tripla ⇒ números triangulares (n+2 choose 2); Prop 6.1 Hanoi 2ⁿ−1 (box Lean
  `rec_hanoi_moves` — ponte externa de verificação); Prop 6.2 linhas 1+n(n+1)/2; Ex 6.18/6.19
  (particular c=−1 e α=β=1/2 — exatamente as duas formas de Prop 6.17); Ex 6.20 aₙ=3aₙ₋₁+2ⁿ, a₀=0
  ⇒ 2·3ⁿ−2^(n+1); Ex 6.10 (período 6, raízes no círculo unitário — pin de fase/complexidade de raiz).
- **Sinergia declarada:** dsolve de EDO lineares a coeficientes constantes (família existente) usa a MESMA
  estrutura característica — o canal de recorrência reaproveita a classificação/rota e devolve o mundo
  discreto de graça; mestre-teorema do cap 16 (divide-and-conquer) fica a um passo (registrado).

### P2 — Núcleo combinatório exato: `binomial_coefficient`, `factorial`, multinomial — **custo S, valor alto, ZERO dependências novas (Integer já existe)**

- **Definição-fonte (F1 §7.6 Def 7.31 + D1 caps 2–3):** (n k) definido por RECURSÃO de Pascal
  ((n+1 choose k+1) = (n choose k)+(n choose k+1)) com bordas provadas (Lemma 7.32: k>n ⇒ 0);
  multinomial (Thm 2.23); identidade de Vandermonde (Thm 3.7) como lei de teste cruzado.
- **API proposta:** `SYMMATH_API Integer binomial_coefficient(long long n, long long k);` (n<0 ou k<0 ⇒
  recusa InvalidArgument nomeada — ausência ≠ palpite; memoização opcional por orçamento);
  `SYMMATH_API Integer factorial(long long n);` (n<0 ⇒ recusa; overflow impossível — Integer é arbitrário);
  multinomial como overload accepting `std::vector<long long>`. Nota honesta: o nó `Gamma` existe mas
  Γ(n+1)/Γ(k+1)Γ(n−k+1) é continuação analítica — combinatorial-exato vive em `Integer`, nunca via Gamma.
  Argumento symbolico n (tipo `(x choose 2)`) é segunda onda registrada, não agora.
- **Pins:** D1 Ex 2.21 MISSISSIPPI = 11!/(1!4!4!2!) = **34650** (double-counting pelo produto:
  11·C(10,4)·C(6,4)·C(2,2) = 11·210·15 — DUAS vias, mesmo valor: padrão do pin de concordância do
  lote álgebra Ex 11.17); Ex 2.22 times 5/4/3 ⇒ **27720**, e times de 4 não-nomeados ⇒ **5775**
  (pin negativo de divisão: dividir por 3! aqui é CORRETO porque as equipes são disjuntas e não-vazias);
  F1 triângulo de Pascal linhas 0–7 + Lemma 7.32 nas bordas; somas de linha = 2ⁿ (Exercise da D1);
  Vandermonde em números concretos (D1 §3.1).
- **Nota de perfil embed:** tudo cabe em `Integer` com limbs SSO já medidos; sem máquina nova além do
  laço multiplicativo — delta de ROM desprezível comparado às máquinas de trig/integ (size_ledger §14).

### P3 — Toolkit de aritmética modular com CERTIFICADOS: `mod_pow`, `primeQ`, `modular_inverse`, `euler_phi`, `chinese_remainder` — **custo S-M, valor-alto (caso-real citado: RSA), materializa os certificados tipados (P4)**

- **Definição-fonte (F1 cap 9):** inverso modular existe ⇔ gcd(a,n)=1 (Prop 9.21, via Bézout);
  Fermat/ Euler a^{φ(n)}≡1; φ multiplicativo (Prop 9.30); square-and-multiply (Alg 9.26 — os dígitos
  binários do expoente escolhem os quadrados); CRT com módulos coprimos (Thm 9.27) e unicidade só mod
  lcm quando NÃO coprimos (Pitfall §9.6); RSA (Prop 9.32 + Ex 9.31).
- **API proposta** (novo módulo `core/number_theory.hpp` ou face em `algebra/`):
  ```cpp
  SYMMATH_API Integer mod_pow(const Integer& base, const Integer& exp, const Integer& modulus); // Alg 9.26
  struct PrimalityReport {
    bool is_prime;
    enum class Witness : unsigned char { None, FactorFound, TrialDivisionBound, LucasCertificate } witness; // APPEND-ONLY — certificado TIPADO, spirit I-4/lote álgebra
    Integer certifier;        // fator encontrado OU limitante testado — legível pelo usuário
  };
  SYMMATH_API PrimalityReport primeQ(const Integer& n);
  SYMMATH_API Integer euler_phi(const Integer& n);          // via fatoração completa; sem fatoração ⇒ recusa nomeada (nunca heurística silenciosa)
  struct ModularInverseResult { Integer inverse; /* + conditions: gcd==1 DECIDIDO em aritmética exata */ };
  SYMMATH_API ModularInverseResult modular_inverse(const Integer& a, const Integer& n); // Euclides estendido sobre gcd existente
  struct CrtparametricResult { ... };                        // coprimos ⇒ classe única mod ∏; NÃO coprimos ⇒ solvabilidade DECIDIDA + unicidade mod lcm (ou AUSÊNCIA nomeada)
  SYMMATH_API CrtparametricResult chinese_remainder(...);
  ```
  Tudo decide em aritmética `Integer` EXATA — o portão de prova do cluster inteiro (equivalência.hpp:
  "prova exige exatidão"). Sem probabilisticidade: `primeQ` publica PRIMO apenas com witness
  (trial division até a raiz é PROVA; Lucas é certificado verificável); caso ambíguo não existe neste
  desenho barato — logo todo output é certificado ou recusa.
- **Pins (cadeia dourada do livro, byte-a-byte):** Ex 9.17 último dígito de 7¹⁰⁰ = 1; Ex 9.18
  3¹⁰⁰ ≡ 4 (mod 7) com os quadrados intermediários publicados pelo próprio livro (3²≡2, 3⁴≡4, 3⁸≡2,
  3¹⁶≡4, 3³²≡2, 3⁶⁴≡4); Ex 9.19 teste do 9: 2026 ≡ 1 (mod 9) e 2026 = 9·225+1; φ(15)=8=φ(3)φ(5),
  φ(100)=40; **Ex 9.31 RSA completo**: p=61, q=53, n=3233, φ=3120, e=17 ⇒ d=2753 (17·2753=46801=15·3120+1
  — checagem dupla de canal do próprio livro), m=65 ⇒ c=65¹⁷ mod 3233 = 2790 ⇒ 2790²⁷⁵³ mod 3233 = 65.
  **Pins negativos obrigatórios (Pitfalls medidos):** x≡1 (mod 4) ∧ x≡2 (mod 6) INSOLÚVEL (paridade);
  cancelar 2 em 2·3≡2·0 (mod 6) é INVÁLIDO (só cancela fator coprimo); reduzir expoente mod n em vez
  de mod φ(n) é ERRADO (2¹⁰≡2 mas 2³≡1 (mod 7)); φ(4)=2 ≠ φ(2)² = 1.

### P4 — Campo `ProofOrigin` (certificado tipado) atravessando os Results — **custo S em disciplina, valor MÁXIMO de confiança; é a infraestrutura F1/F4 pedida pela missão e generaliza I-4 do lote álgebra**

- **Definição-fonte (F4 caps 2, 9, 11 + boxes "In Lean" dos 5 livros):** o pipeline math3-lean dá a cada
  teorema um `label` amarrado à declaração Lean + `checkaxioms` rejeitando axiomas extras — ou seja,
  TODO resultado publicado carrega sua ORIGEM de validação. Def 9.1 do F4 acrescenta a lição humana:
  o checador valida PROVAS, nunca enunciados — daí a origem precisa dizer QUAL prova validou o quê.
- **Proposta (disciplina de metadados, não máquina nova):** enum append-only único
  ```cpp
  enum class ProofOrigin : unsigned char {
    Unverified,                  // publicado sob condição pendente (= ConditionalUnchecked hoje)
    ExactComputation,            // aritmética exata decidida (Integer/Rational/Bareiss)
    VerificationBySubstitution,  // resíduo: forma substituída na equação/regra (precedente ode_exact/integrate)
    RewritingProved,             // cadeia de reescritas sonoras (motor de rules; equivalente())
    ExhaustiveEnumeration,       // busca finita completa (futuro tautologia, trial division de primeQ)
    StructuralInduction,         // base+paso verificados até limite declarado (futuro: recorrências)
    UserAssumed                 // hipótese DECLARADA pelo chamador (Conditions; nunca prova)
  };
  ```
  Migração INCREMENTAL: campos novos appended em Results existentes começando pelos canais quentes
  (IntegrationResult, EigenResult, RecurrenceSolutionResult de P1); literais ASCII-canônicos num único
  ponto (matriz normativa `failure_matrix.hpp` já é o molde); pesos: enum u8 + getter `*_origin_name()`
  na borda — bytes mínimos (precedente ROM-PAS-6 dos membros especiais). Este é o item mais BARATO e mais
  alinhado à identidade da casa: "sem prova nada publicado" deixa de ser só política e vira TIPO.
- **Pins de comportamento:** integração FTC-paramétrica hoje publica com `FormalSubstitutionUnverified`
  ⇒ deve reportar `UserAssumed`/`Unverified`; EDO com resíduo fecha `VerificationBySubstitution`;
  `equivalent` true fecha `RewritingProved` ou `ExactComputation` consoante o caminho; primeQ com
  trial division fecha `ExhaustiveEnumeration`. Cada par (valor, origem) vira golden.

### P5 — Fragmento proposicional: avaliador de tabelas-verdade + decidiu de validade com orçamento — **custo M, valor pedagógico médio; porta de entrada LOW-COST para F2**

- **Definição-fonte (F2 cap 1 + Prop 1.28):** fórmula é tautologia ⇔ sua negação é insatisfatível;
  tabela-verdade de n variáveis tem 2ⁿ linhas — decidível por ENUMERAÇÃO COMPLETA (é literalmente o
  `ExhaustiveEnumeration` de P4 applied). Representação mínima VIÁVEL sem tocar o core: reuse o
  fragmento já modelado (`Relation`/`LogicalOperator`/`Predicates` em Assumptions — assumptions.hpp:21)
  como gramática de fórmulas BOOLEANS sobre predicados da sessão, sem criar nós novos no core (decisão
  de representação registrada; alternativa "nó Formula na AST" é cara e NÃO proposta agora).
- **API proposta:** `struct ValidityResult { bool tautology; bool falsifiable; long long assignments_checked;
  long long variables_used; FailureKind failure; }; SYMMATH_API ValidityResult validate_formula(
  const Expression& phi, const std::vector<Identifier>& vars);` — acima de um teto de variáveis
  (default pequeno, configurável como MachinePrecision): recusa `AssignmentBudgetExceeded` (o livro ensina
  que 2ⁿ explode e que DPLL poda — segunda onda: propagación unitária de Horn/Alg 2.27 é linear-tempo e
  barata; registrada, não priorizada).
- **Pins:** De Morgan dupla (F1 Prop 1.14) ⇒ tautologia=true; p∨¬p; p∧¬p insatisfatível; Paradoxo-condicional
  p→(q→p); exemplos do cap 1 Answers; Pitfall da Prop 2.6 como pin conceitual: conversão em CNF PODE
  explodir — o orçamento tem de ser visível, ecoando `max_nodes` de EquivalenceQuery.

### P6 — Segunda onda registrada (não priorizada agora)

- **Funções geradoras como objeto de sequência formal** (D1 cap 7): conversa diretamente com o território
  do agente irmão (S20 séries) — decidido AGUARDAR a coordenação antes de propor API; a infra
  `SeriesData`/convolução parcial já existe e a semântica formal (convergência fora) é decisão de escopo.
- **Master theorem / assíntota de recorrências divide-and-conquer** (D1 cap 16 §5): depende de P1;
  classes O/Ω/Θ de crescimento — registrar junto com irmão.
- **Stirling/partições/derangementos** (D1 caps 5, 8): dependem de uma representação de configurações
  finitas; fatia educativa possível só com demanda (padrão da §5 do lote álgebra).
- **Grafos/árvores/matching/coloração/Ramsey/probabilidade** (D1 caps 9–15): fronteira nova — ver §5;
  registradas e puladas sem bloquear.

---

## 4. INSIGHTS METODOLÓGICOS — o que os livros ensinam sobre COMO verificamos

### I-1. Todo teorema publicável carrega seu certificado: o padrão math3-lean é o espelho exato da disciplina da casa — refs: F4 cap 11 (book.json/EDITION/checkaxioms/checkimports), F4 cap 9 (Def 9.1: statement-first, o checador valida provas mas JAMAIS enunciados), boxes "In Lean" de F1/D1/F3
O pipeline externo amarra cada declaração Lean a um LABEL do livro e roda verificações por mudança —
a casa já faz isso internamente (literais de recusa canônicos num ponto único, goldens byte-a-byte,
resíduo por família EDO, rótulo NumericOrigin). O que os livros ADICIONAM à disciplina: (a) nome
unificado da origem (P4), (b) a advertência Def 9.1 de que verificar a prova não valida o enunciado —
logo testes/goldens do usuário continuam sendo a última fronteira humana, e os pins deste doc saem de
Examples+Solutions exatamente como nos lotes anteriores; (c) `checkaxioms` tem análogo direto: o
campo de hipóteses de um Result deve declarar QUAIS premissas ele usou (hoje Assumptions existe mas
não é anexado sistematicamente aos resultados publicados). Custo S, valor-alto — é a feature-barata
mais alinhada à identidade do projeto.

### I-2. Hipótese-visível e negábilidade: "Γ⊨φ ⇔ Γ∪{¬φ} insatisfatível" é a specification perfeita do ConditionalUnchecked — refs: F2 Prop 1.28, F2 cap 4 (som&completude), F1 cap 2 §2.3–2.4 (negar quantificadores; ORDEM de quantificadores muda o significado)
A lógica formal distingue com precisão o que a casa já pratica por convenção: provar-BAIXO-de-hipóteses
(⊨ relativo a Γ) ≠ prover-absolutamente. Tradução operacional para o design existente: um Result com
`conditions` não vazias deve poder responder, simetricamente, "que hipótese MINIMA falla?" — a mesma
técnica da negação de quantificadores do cap 2 (¬∀x P(x) = ∃x ¬P(x)): recusas como
`QuadraticSignUndetermined` já apontam a hipótese faltante; P4 generaliza isso a campo de origem, e o
par (valor, condições, testemunho-de-negação-testável) vira shape de pin. Corolário medido no texto:
falta-de-prova ≠ prova-de-falsidade (equivalence.hpp já codifica: "ausência ≠ palpite") — e a Prop 2.6
(manejar CNF custa exponencial) lembra que NORMALIZAR tem preço visível: orçamentos sempre nomeados.

### I-3. Bem-definido antes de calcular: quocientes e witnesses de domínio como requisito DEFINITÓRIO — refs: F1 §6.5 (funções em quociente: escolha representativa independente do representante), F1 §4.7 (Russell: conjuntos não-universais), F3 cap 1 (paradoxos forçam axiomas), rational.hpp:37–53 (witness de cancelamento PRESERVADO)
O livro trata "well-defined" como condição de existência de função — e a casa JÁ implementou o
espírito: `domain_restrictions` + witnesses guardados no cancelamento racional ("cancelar nunca perde
o witness original"), recusas de ordenação para complexos (`OrderResult::NotComparable` — honestidade
por tipo), Numeric que recusa em `equivalent` por payload opaco. Insight consolidador: cada operação
que publica f(x/y) ou uma forma canônica deve carregar o REPRESENTANTE e seu DOMÍNIO válido — hoje os
witnesses vivem dispersos por módulo; P4 (origin) + conditions (Assumptions) dão o envelope único.
Pin conceitual pronto do F1 §6.5: uma "função" publicada cujo valor muda com representante diferente é
BUG de classe, não detalhe — vale teste dedicado quando surgir qualquer canal de quociente/classe
(equiv: RecognitionRational recognize_rational é o análogo interno: reconhece UM representante).

### Bônus I-4. Existência-sem-algoritmo é legítima e deve ter recuo nomeado — refs: F3 cap 2/cap 9 (ultrafiltro NÃO-principal de 𝒫(ℕ): existe via Zorn, sem descrição alguma), F1 cap 10 §10.8 (hipótese do continuo INDEPENDENTE — nem provável nem refutável)
A matemática fundamental ensina o estado mais honesto além de true/false/"não sei": objetos cujo representante existe PROVADAMENTE sem nenhum algoritmo achá-los (Zorn dá maximal independence set em qualquer grafo
— cap 7 — sem procedimento de construção). Para a engine isso valida a triade já praticada
(exato / condicional / recusa nomeada) e sugere rotular explicitamente a terceira classe em P4:
resultados existenciais-sem-método precisam de status próprio quando surgirem (hoje `ClosedFormNotCertified`
cobre um caso análogo em integração). Não há feature imediata — há PERMISSÃO DOCUMENTADA: recusa
nomeada ≠ fracasso; é a resposta certa quando a matemática mesma não oferece construção.

### Bônus I-5. Cadeias exatas ponta-a-ponta são o formato de golden perfeito — refs: F1 Ex 9.19/9.31 (cada etapa de RSA re-checada: 17·2753=46801=15·3120+1; 65¹⁷ mod 3233=2790; volta exata a 65), D1 Ex 2.21 (anagramas por DOIS métodos Independentes dando 34650)
O padrão do lote álgebra (pin de concordância Ex 11.17: √det(AᵀA) = ‖cross‖) aparece aqui em escala
maior: a cadeia RSA é um pipeline de 6 etapas EXATAS onde cada intermediate é verificável
independentemente — modelo para os testes de P3: não só o valor final, mas CADA elo como golden.
Igualmente: sempre que o livro oferece duas vias (multinomial forma-fatorial vs forma-produto;
Hanoi por indução vs por particular-prop 6.18), o par (via-A, via-B, mesmo valor) entra como pin de
concordância multi-canal (eco do I-1 do lote álgebra sobre invertibilidade multi-critério).

---

## 5. PERTINÊNCIA: CAS de cálculo vs fundamentos puros — argumentos para a decisão do dono

**A pergunta honesta desta missão:** F2 (lógica meta), F3 (ZFC), F4 (Lean/Mathlib) e a metade
combinatória-grafos de D1 pertencem ao escopo de um CAS de CÁLCULO, ou são biblioteca separada/
material de estudo? Mesma postura do lote álgebra (§5: posição registrada, decisão do dono).

### Argumentos A FAVOR da inclusão (fatia definida)

1. **Continuidade aritmética direta:** P1/P2/P3 (recorrências, combinação, modular/RSA) constroem
   INTEIRAMENTE sobre peças existentes e medidas (`Integer` arbitrário com SSO, `gcd`, charpoly,
   raízes, `linear_solve`, padrão de resíduo). Nada ali exige arquitetura nova; o delta de ROM é
   desprezível comparado às máquinas de trig/integ onde size_ledger §14 mostra mora o peso.
2. **Infraestrutura de prova É a metodologia da casa:** F1/F4 são o VOCABULÁRIO formal do que a
   engine já pratica (oráculo de derivação/resíduos, refusals append-only, Assumptions, ConditionalUnchecked,
   NumericOrigin). P4 (ProofOrigin) é disciplina de metadados sobre tipos que já existem — não é
   "implementar Lean", é dar nome público à certificação que a casa opera há campanhas.
3. **Demanda didática evidente:** a série usa esses livros como pré-requisito UNS dos volumes de cálculo
   (F1 é prerequisito declarado de D1 e N-series); alunos do math 3.0 usando SymMath como caderno
   computacional pedirão exatamente P1–P3 (o livro mesmo publica os gabaritos — acceptance criteria prontos).
4. **Perfil embarcado favorável:** contagem exata e aritmética modular são o domínio MAIS amigável ao
   ESP32 do lote inteiro — ints puros, laços curtos, sem libm, sem heap além das próprias limbs;
   D1 cap 16 chega a citar números de tempo reais de um servidor (merge-sort 10⁶ itens) — o público-alvo
   destes capítulos é alguém com microcontrolador por perto.

### Argumentos CONTRA (ficar fora / biblioteca separada)

1. **Metamate­matica não tem consumidor no pipeline:** derivada/integral/limite/ODE/solve nunca pedem
   completude de Henkin, Löwenheim-Skolem, ordinais ou ultrafiltros. F2 caps 3–11 e F3 inteiro são
   teoria dos modelos/conjuntos — o valor lá é FORMATIVO (ensinar honestidade epistêmica: incompletude
   de Gödel é a justificativa suprema de "ausência ≠ palpite"), não operacional.
2. **Sem tipo para o domínio:** grafos, conjuntos finitos e fórmulas FO exigiriam sorts tipados novos
   (vértice ≠ Escalar; cláusula ≠ Expressão de cálculo). Essa foi exatamente a objeção estrutural do
   lote álgebra contra A3/A4 e vale verbatim: seria projeto próprio, não header novo. Fatias
   educativas possíveis (tabelas de Cayley etc.) ficaram condicionadas a demanda no lote anterior.
3. **Concorrentes dedicados com décadas de algoritmos:** GAP/Sage para grupos, MiniZinc/cpf para
   combinatória, SAT-solvers industrializados para DPLL — o valor/custo de reimplementar o núcleo
   difícil aqui é muito pior do que consumir ecossistemas; diferente de P1–P3, que ninguém cobre
   "dentro de um CAS de cálculo".
4. **Peso/arbitragem flash:** cada domínio novo traz enums+names+tabelas próprias competindo por
   manutenção (golden, refusals, ctest) — precedente INT-SZ-5/ROM: decisão de escopo é do dono.
5. **F4 é currículo, não código:** o valor do livro para o SymMath é metodológico (I-1) e já foi
   colhido; seguir o pipeline Lean/Mathlib paralelamente significaria manter um segundo artefato de
   prova — decisão institucional, não de feature.

**Posição registrada (sem decidir pelo dono):** recomendo (a) **P1–P3 + P4 como escopo imediato** —
são discretos/fundamentos que caem naturalmente no core existente (recorrências no solver, combinatorial e
modular em Integer, certificados como campo de Result); (b) **P5 como fatia opcional barata** (uso dos
predicados existentes); (c) **F2-meta, F3, F4-como-pipeline e a metade grafos/probabilidade de D1 como
FRONTEIRA declarada** — só com demanda explícita, possivelmente como biblioteca separada consumindo o
core; nada do backlog §3 depende dessa decisão. Os livros seguem servindo permanentemente como fonte
de PINS e de vocabulário de verificação, o que já é valor realizado.

---

## 6. Resumo executivo

**TOP-5 features:**
1. **P1** `solve_linear_recurrence` (D1 cap 6) — costura charpoly+raízes+linear_solve+resíduo; mesma
   álgebra do dsolve a coeficientes constantes; pins prontos do Examples (incl. raiz complexa/período 6).
2. **P2** núcleo combinatório exato `binomial_coefficient/factorial` sobre `Integer` (D1 caps 2–3, F1 §7.6) —
   custo S, pins de dupla via (MISSISSIPPI=34650 por dois caminhos).
3. **P3** toolkit modular com certificados: `mod_pow`/`primeQ`(witness tipado)/`modular_inverse`/`euler_phi`/CRT
   (F1 cap 9) — cadeia dourada RSA Ex 9.31 como golden ponta-a-ponta + pitfalls como pins negativos.
4. **P4** campo `ProofOrigin` append-only nos Results — a infraestrutura de certificados tipados pedida
   pela missão, generalizando I-4 do lote álgebra; custo S de disciplina, valor máximo de confiança.
5. **P5** fragmento proposicional: validade por enumeração exaustiva com orçamento nomeado (F2 cap 1,
   Prop 1.28) — porta de entrada low-cost de F2 usando PredicateKind/LogicalOperator existentes.

**TOP-3 insights metodológicos:**
1. **I-1** o padrão math3-lean (todo teorema com label+certificado+checagem por mudança) é o espelho
   externo da disciplina da casa e motiva P4: nomear a ORIGEM da prova em cada Result publicado.
2. **I-2** Γ⊨φ ⇔ Γ∪{¬φ} insatisfatível (F2 Prop 1.28) é a spec perfeita do status condicional: resultados
   com condições devem poder responder quais hipóteses fallam — recusas acionáveis já praticadas, aqui formalizadas.
3. **I-3** bem-definido antes de calcular (F1 §6.5): operadores que publicam forma canônica carregam
   representante+witness de domínio — a casa já o faz (rational.hpp); P4+conditions dão o envelope único.

*(§5: F2-meta/F3/F4-pipeline e a metade grafos/probabilidade de D1 avaliados como fronteira declarada —
argumentos a favor/contra registrados; decisão de escopo é do dono; nenhum item do backlog depende dela.)*

*Gerado em pesquisa; artefatos brutos em `evidence/found_read/` (texto integral dos 5 livros + probes + resultados).
Coordenação FECHADA com o agente irmão `reader-analise` (commit b795bf2 no lado dele): DONO da API de
recorrências lineares sou eu (P1); os pins Fibonacci/Hanoi do S20 cap 7 dele entram como corpus de
consumidores reais em cross-reference (`docs/livros/insights_analise_escola_features.md`); indução simbólica
fica apenas como registro de ausência aqui (+ `ProofOrigin::StructuralInduction` futuro); séries de
potência/convergência/face-ploto são território dele; funções geradoras (D1 cap 7, minha P6) e assíntotas
(D1 cap 16) só avançam após reconciliação com o doc dele. Próximo passo natural: transformar P1/P2 em
issues com os pins de Examples+Solutions como acceptance criteria (ambos compartilham peças existentes).*