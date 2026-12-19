# Insights dos livros A1–A4 (Álgebra Linear e além) → backlog de features do módulo linalg + avaliação de fronteira álgebra-abstrata

**Fontes:** `docs/livros/{A1-linear-algebra, A2-advanced-linear-algebra, A3-groups, A4-rings}.epub`
(Math 3.0, v0.1.26, © 2026 Duc-Tam Nguyen, CC BY-NC-SA 4.0 — mesma série do N2 já processado).
Extração via stdlib Python (`zipfile` + `html.parser`) sobre `EPUB/text/chNNN.xhtml`; saídas
intermediárias em `evidence/algebra_read/` (ch_titles.txt, chapters_toc.txt, file_labels.txt,
key_examples.txt, a2_jordan_examples.txt, samples.txt). Capacidades medidas por grep nos headers
públicos **e por probe de compilação real** (`evidence/algebra_read/probe_present.cpp` compila;
`probe_absent.cpp` falha com `'cross' was not declared`). **Documento de pesquisa/design — nada
implementado.** Molde: `docs/livros/insights_n2_features.md`. Convenções vigentes respeitadas:
Result nomeado, refusals append-only, `docs/politica_strings.md` (zero strings internas),
`docs/portabilidade_stdcpp.md` + peso ROM (`docs/size_ledger.md` §14–§17: cada KiB é arbitrado).

---

## 0. Fatos medidos da missão (anti-bloqueio, registrado)

- **Nenhum capítulo intratável**; os 4 EPUBs foram mapeados inteira pelos `<h1>/<h2>/<h3>` reais e TOC.
- Contagem de arquivos: **A1 = 18**, **A2 = 21**, **A3 = 19**, **A4 = 18** (`EPUB/text/chNNN.xhtml`).
- Deslocamento arquivo→capítulo **diferente por livro** (medido em `evidence/algebra_read/file_labels.txt`):
  A1: cap n = arquivo n−1 (ch002→cap 1 … ch015→cap 14; ch016 Solutions, ch017 Notation, ch018 Index);
  A2/A3/A4: cap n = arquivo n−3 (front matter de 3 arquivos; Solutions/Notation/Index no fim).
- Cada livro de A2–A4 traz **boxes "In Lean"** com teoremas checados em Lean + apêndice Solutions
  completo — fonte de pins exatos (valor esperado de cada exemplo/exercício), padrão idêntico ao N2.
- Confirmação da premissa da missão: **não há módulo de álgebra abstrata**. O único hit de
  `grep -niE 'group|permutation|ring|ideal|homomorphis|coset'` em `include/symmath/**/*.hpp` é
  `std::vector<long long> permutation` do LU factor (solve.hpp:56) — índice de pivot, sem relação.

---

## 1. MAPA CAPÍTULO → TEMA (completo, medido do TOC/títulos reais)

### A1 — Linear Algebra (caps 1–14)

| Cap. | Título | Temas principais |
|---|---|---|
| 1 | Vectors | soma/múltiplo, combinação linear e span; produto interno, norma, ângulo, Cauchy-Schwarz, desigualdade triangular; retas e planos (eq. normal, distância ponto-plano); **produto vetorial** e produto triplo |
| 2 | Systems of linear equations | picture de linhas × colunas; eliminação (Gauss), matriz aumentada, rref; variáveis livres; problema do grão das *Nine Chapters* (eliminação sem frações) |
| 3 | Matrices | produto matricial (linhas×colunas), identidade, inversa, transposta; Álgebra de matrizes |
| 4 | Vector spaces and subspaces | axiomas de espaço vetorial; subespaços, soma direta (abstração do ℝⁿ) |
| 5 | Independence, basis and dimension | independência linear, bases, dimensão, coordenadas |
| 6 | Linear maps | mapas lineares ↔ matrizes; kernel/imagem; posto-núcleo; interpolação; [D]ℬ da derivada em 𝒫ₙ |
| 7 | Determinants | permutações e sinal; eliminação ⇒ det; cofatores; adjugata/inversa; regra de Cramer |
| 8 | Eigenvalues and eigenvectors | polinômio característico; autoespaços; multiplicidade algébrica × geométrica; diagonalização; rotação complexa |
| 9 | Markov chains, graphs and differential equations | cadeia de Markov, vetor estacionário; aplicações a EDO/sistemas |
| 10 | Inner products and orthogonality | produto interno geral (incl. ⟨f,g⟩=∫fg); Gram-Schmidt; base ortonormal; projeção em reta/plano; complemento ortogonal |
| 11 | Least squares | equações normais AᵀAx=Aᵀb; solução não-única (posto-deficiente); ajuste de reta/regressão; área via √det(AᵀA) |
| 12 | Symmetric matrices and the spectral theorem | forma quadrática e classificação (elipse/hipérbole); testes de definição (Sylvester etc.); Cholesky; A=QDQᵀ |
| 13 | The singular value decomposition | σ(A)=√λ(AᵀA); SVD UΣVᵀ; postos fundamentais; pseudoinversa; número de condição e Hilbert |
| 14 | Data and principal components | covariância, PCA via autovalores/SVD de Xc; scores; melhor reta de mínimos quadrados via λ₂ |

### A2 — Advanced Linear Algebra (caps 1–14)

| Cap. | Título | Temas principais |
|---|---|---|
| 1 | Vector spaces over a field | campo genérico; somas diretas; subespaços gerados |
| 2 | Quotients | espaço quociente V/U; mapa quociente |
| 3 | Duality | funcionais, espaço dual V*, base dual, transposto adjunto T′, anulador |
| 4 | Direct sums and invariant subspaces | decomposições V=U⊕W; subespaços invariantes; blocos triangulares por escolha de base |
| 5 | Polynomials of operators | p(T); aniquiladores; Cayley-Hamilton; operadores comutantes |
| 6 | The Jordan form | cadeia de kernels ker(A−λI)^k; blocos de Jordan; forma canônica completa |
| 7 | Modules over F[x] and the rational canonical form | estrutura de F[x]-módulos; forma racional |
| 8 | Complex inner product spaces | ℂⁿ com produto hermitiano; norma; conjugação; Riesz |
| 9 | Normal operators and the spectral theorem | hermitiana/unitária/normal; A=UDU*; raiz quadrada de matriz; decomposição polar |
| 10 | Bilinear and quadratic forms | formas bilineares/simétricas; congruência e eliminação simétrica; assinatura; forma symplética |
| 11 | Tensor products | produto tensorial; produto de Kronecker |
| 12 | Multilinear and exterior algebra | multilinearidade, produtos wedge, determinantes axiomáticos |
| 13 | Matrix analysis | normas matriciais, condicional, perturbação |
| 14 | Numerical linear algebra and the road ahead | LAPACK-like: QR numérica, SVD numérica, estáabilidade |

### A3 — Groups (caps 1–12)

| Cap. | Título |
|---|---|
| 1 | Symmetries and the axioms of a group |
| 2 | Subgroups, cosets and Lagrange's theorem |
| 3 | Homomorphisms, normal subgroups and quotients |
| 4 | Group actions, orbits and the class equation |
| 5 | The Sylow theorems |
| 6 | Symmetric and alternating groups, and the simplicity of Aₙ |
| 7 | Direct and semidirect products |
| 8 | Finitely generated abelian groups |
| 9 | Composition series and the Jordan-Hölder theorem |
| 10 | Solvable and nilpotent groups |
| 11 | Free groups and presentations |
| 12 | The groups of order at most 15 |

### A4 — Rings (caps 1–11)

| Cap. | Título |
|---|---|
| 1 | Rings, ideals and homomorphisms |
| 2 | Quotient rings and the isomorphism theorems |
| 3 | Integral domains and fields of fractions |
| 4 | Euclidean domains, principal ideal domains and unique factorization domains |
| 5 | Polynomial rings and Gauss's lemma |
| 6 | Irreducibility tests for polynomials |
| 7 | The Chinese remainder theorem for rings |
| 8 | Modules and their homomorphisms |
| 9 | Modules over a principal ideal PID e a Smith normal form |
| 10 | The canonical forms of A2 recovered |
| 11 | Noetherian rings and Hilbert's basis theorem |

Solutions (gabaritos completos) existe em todos os 4 livros — pin source primário.

---

## 2. MATRIZ tema-do-livro × capacidade SymMath hoje (medida por grep + probe de compilação)

Base medida: `include/symmath/linalg/{matrix,solve,eigen,linear_programming}.hpp`,
`include/symmath/algebra/{polynomial,rational,factor,structural}.hpp`,
`include/symmath/solver/*`, `include/symmath/numeric/*`. Probe `probe_present.cpp`:
`dot` ✓, `determinant` ✓, `eigensystem` ✓, `linear_solve` ✓, `commutator` ✓ compilam contra
`symmath.hpp`; `cross` ✗ (erro de compilação confirmado). Grep zero-ocorrências confirmam:
`gram_schmidt`, `orthonormal`, `QR`, `least_squares`, `markov`, `singular_value`, `jordan`,
`minimal_pol`, `kronecker|tensor`, `exterior|wedge`, `smith`, `angle_between`, `norm(` — todos
**ausentes** como canal nomeado.

### A1 (alvo: ampliar `linalg`)

| Tema | Capacidade HOJE (evidência) | Veredito |
|---|---|---|
| Aritmética de vetores/matriz (caps 1, 3) | `Vector=std::vector<Expression>`, `matmul/matvec/dot/trace/matrix_add/matrix_sub/matrix_scale/matrix_negate/commutator` (matrix.hpp:105–154); probe OK | **EXISTE** |
| Sistemas lineares, eliminação, rref, LU (cap 2) | `row_reduce`, `lu_factor/lu_solve`, `LinearSolution{particular,null_space,rank,conditions}` com `ZeroTest` injetável e Consistency tri-estado (solve.hpp) | **EXISTE** |
| Determinante/exata (cap 7) | Bareiss para QQ + cofatores ≤3 para polynomializáveis (solve.hpp `DetResult`, teto MAT-03 declarado) | **EXISTE** |
| Inversa (cap 3/7) | `InverseResult` com `MatrixStatus::{Invertible,ConditionallyInvertible,Singular,Unknown}` + `conditions` | **EXISTE** |
| Autovalores/autoespaços (cap 8) | `Eigenpair{value, algebraic_multiplicity, eigenspace_basis}` + `characteristic_polynomial` (eigen.hpp) | **EXISTE (núcleo)** |
| Norma‖v‖, ângulo, **produto vetorial**, distância (caps 1) | só `dot`; cross/norm/angle inexistentes (probe + grep) | **AUSENTE** |
| Span/independência/complemento ortogonal (caps 5, 10) | núcleo/base de null space existe via `linear_solve`; sem canal nomeado de dependência nem ortogonalidade | **PARCIAL** |
| Produto interno de FUNÇÕES ⟨f,g⟩=∫fg (cap 10 Ex 10.5/10.9) | integração 1-D existe (`integrate.hpp`); Costura integral×linalg expressível manualmente, sem canal | **PARCIAL** |
| Gram-Schmidt / base ortonormal / QR (cap 10) | nada (grep zero) | **AUSENTE** |
| Projeção ortogonal (cap 10) | só manualmente como ((v·u)/(u·u))·u; sem Result | **AUSENTE** |
| Mínimos quadrados / equações normais (cap 11) | peças mat+solve existem; nenhum montador AᵀA, nem tratamento honesto do caso posto-deficiente | **AUSENTE (costura)** |
| Classificação de forma quadrática/definição (cap 12) | `block()`+`determinant()` permitem menores líderes manual; sem critério nomeado; eigenexiste mas raízes ≥3 viram RootOf | **AUSENTE (costura)** |
| Teorema espectral simétricas A=QDQᵀ (cap 12) | eigensystem dá pares; sem verificação de orthogonalidade/Q nem decomposição publicada | **PARCIAL** |
| Cholesky (cap 12 Ex 12.18) | nada | **AUSENTE** |
| SVD / pseudoinversa / condicional (cap 13) | nada; domínio numérico-denso (cf. §5 deste doc para o peso ROM) | **AUSENTE** |
| PCA / análise de dados (cap 14) | nada; fora do escopo CAS-cálculo (registrado) | **AUSENTE (escopo)** |
| Cadeias de Markov / vetor estacionário (cap 9) | nada nomeado; redutível a `linear_solve((Pᵀ−I)x=0)` + normalização — costura pura | **AUSENTE (costura)** |

### A2 (alvo: segunda onda em `linalg`)

| Tema | Capacidade HOJE | Verdict |
|---|---|---|
| Corpo genérico (cap 1) | engine trabalha em Q/R/C + símbolos com `conditions`; sem parâmetro de corpo tipado | **FORA (por design)** |
| Operadores/polinômios de operador (cap 5) | `matrix_power(A,n)` existe (matrix.hpp); Cayley-Hamilton checável como costura (substituir charpoly em A + expand/equivalent) | **PARCIAL** |
| Jordan (cap 6) | nada; MAS `Eigenpair` já separa multiplicidade algébrica × base geométrica — o dado estrutural está presente, falta o laço ker(N^k) | **AUSENTE (peças presentes)** |
| Dualidade/adjunto (caps 3, 8–9) | `transpose()` existe; conjugação-complexa de entrada em `Expression` existe (complex roots), mas sem `hermitian_adjoint` nomeado | **PARCIAL** |
| Formas bilineares/quadráticas, congruência, assinatura (cap 10) | `matmul/commutator`; sem eliminação simétrica nem assinatura | **AUSENTE** |
| Tensores/Kronecker, exterior/wedge (caps 11–12) | grep zero | **AUSENTE** |
| Normas matriciais/numérica densa (caps 13–14) | eixo numérico tem optimize/integrate mas não LAPACK; domínio denso — cf. §5 | **AUSENTE (escopo/ROM)** |

### A3/A4 (fronteira possível — ver §5 para a avaliação de pertinência)

| Tema | Capacidade HOJE | Veredito |
|---|---|---|
| Grupos: tabelas, ordem, subgrupos, cosetos (A3 caps 1–4) | nada (grep group/coset: zero relevante) | **AUSENTE** |
| Permutações (A3 cap 6) | único `permutation` da casa é índice de pivot LU — sem relação algébrica | **AUSENTE** |
| Sylow/classificação (A3 caps 5, 12) | nada; algoritmos combinatórios caros | **AUSENTE** |
| Anéis/ideais/quocientes (A4 caps 1–3) | nada; o vizinho mais próximo é `algebra/rational.hpp` (corpo de frações de expr.) | **AUSENTE** |
| Polinômios como anel: gcd, resultante, discriminante, partes livre de quadrados (apoio A4 caps 4–6) | `polynomial_gcd(_report)`, `polynomial_resultant`, `polynomial_discriminant`, `square_free_decomposition` (algebra/polynomial.hpp:99–144) | **EXISTE (vértice)** |
| Irreducibilidade sobre Q/Z (A4 caps 5–6) | solver acha raízes (Cardano/RootOf); sem teste de Eisenstein/rational-root-report nomeado nem certificado composto mod-p | **PARCIAL** |
| CRT/reconstrução inteira certificada (A4 cap 7) | Bareiss já evita frações em det; sem canal CRT para inteiros grandes | **AUSENTE** |
| Smith normal form / módulos sobre PID (A4 caps 8–10) | nada (fecha o loop com Jordan/racional de A2 — estrutura compartilhada) | **AUSENTE** |

---

## 3. BACKLOG DE FEATURES PRIORIZADO (linalg — alvo A1, depois A2)

Critério: **(dependência × valor CAS × custo S/M/L)**, com o desconto de que as peças de base
(matmul/transpose/block/determinant/linear_solve/eigensystem/charpoly, aritmética Rational exata
canon_rat_*) já existem — costuras custam pouco. Todas as propostas seguem: Result nomeado com
`FailureKind` + `reason` ASCII-canônico (precedente `MatrixReadReport`), refusals append-only,
aproximações rotuladas `NumericOrigin` (machine_precision.hpp), nomes diagnósticos via `*_name()`
na borda única (política de strings), contêiner da casa (`flat_ordered_map`) e nenhuma porta nova
aceitando índice posicional cru (D-INDEX, DEC-48 censo #1). Peso embed: features de costura sobre
matmul/solve NÃO adicionam máquinas novas; nada aqui toca trig/integ rules (onde mora o peso,
size_ledger §14).

### P1 — Geometria de vetores em linalg: `norm_sq`/`norm`/`cross`/`angle_cos`/`project_onto` — custo S, valor altíssimo, ZERO dependências novas

- **Definição-fonte (A1 §1.4–1.6):** ‖v‖=√(v·v); u×v em ℝ³ com ‖u×v‖=área do paralelogramo;
  u·v=‖u‖‖v‖cosθ (Thm 1.18 Cauchy-Schwarz garante |cosθ|≤1); proj_u(v)=(v·u)/(u·u)·u; plano normal
  n·x=c e distância |n·q−c|/‖n‖ (§1.5).
- **API proposta** (novo `linalg/geometry.hpp`, nó único da casa para nomes):
  ```cpp
  SYMMATH_API Expression norm_sq(const Vector&);              // Σ vᵢ², EXATO sempre (QQ+/simbólico)
  struct NormResult { Expression value; FailureKind failure; const char* reason; };
  SYMMATH_API NormResult norm(const Vector&);                 // sqrt; radical não-simplificável é publicado ASÍ
  struct CrossResult { Vector value; FailureKind failure; const char* reason; };
  SYMMATH_API CrossResult cross(const Vector&, const Vector&);// só 3 entradas; divergência → recusa nomeada
  struct AngleCosResult { Expression cos_theta; FailureKind failure; ... };
  SYMMATH_API AngleCosResult angle_cos(const Vector&, const Vector&); // publica cosθ EXATO; θ=acos só se o motor certifica
  SYMMATH_API Vector project_onto(const Vector& v, const Vector& axis); // divide por u·u: ZeroTest decide o pivô
  ```
  **Sinergia declarada:** o backlog N2 (P2: div/curl/Green-Stokes) TAMBÉM precisa de `cross` — esta é
  a feature de maior alavancagem cruzada da série. Recusa de `project_onto` com u·u não-provadamente
  ≠0 propaga `conditions` do padrão `LinearSolution` (nunca palpite).
- **Pins reais (ch018 gabarito):** Ex 1.29 u=(2,0,0), v=(1,3/2,0) ⇒ u×v=(0,0,3), área 3;
  Ex 1.20 u=(2,1), v=(1,3) ⇒ cosθ=1/√2, θ=π/4; Ex 1.25 plano por (3,0,0),(0,2,0),(0,0,1) ⇒
  2x+3y+6z=6, n=(2,3,6); Ex 1.27 distância de q=(1,1,1) a esse plano ⇒ 5/7, pé (39/49, 34/49, 19/49);
  Ex 7.2 área do triângulo (1,1),(4,2),(2,5) ⇒ 11/2 (via cross assinado); Ex 11.17 (**pin de
  concordância de canais**) área do paralelogramo de (1,1,0),(0,1,1) via √det(AᵀA)=√3 **e** via
  ‖(1,1,0)×(0,1,1)‖=‖(1,−1,1)‖=√3 — dois caminhos independentes, mesmo valor.

### P2 — Classificador de forma quadrática: critério de Sylvester + assinatura — custo S-M, valor alto, destrava caps 12 (A1) e 10 (A2) **e** o P6 do backlog N2 (teste da 2ª derivada)

- **Definição-fonte (A1 cap 12; A2 cap 10 Ex 10.13):** A simétrica é positiva-definida ⇔ menores
  líderes positivos (Sylvester) ⇔ todos autovalores >0; assinatura (p,q) da forma quadrática decide
  elipse/hipérbole/sela.
- **API proposta:**
  ```cpp
  enum class Definiteness { PositiveDefinite, NegativeDefinite, PositiveSemidefinite,
                            NegativeSemidefinite, Indefinite, Undecided };  // append-only daqui em diante
  struct QuadraticFormReport { Definiteness kind; long long signature_pos = 0, signature_neg = 0;
                               std::vector<long long> leading_minors_ok;   // diagnóstico por menor
                               Expression conditions;                      // sob quais fatos sobre parâmetros
                               FailureKind failure; const char* reason; };
  SYMMATH_API QuadraticFormReport classify_quadratic_form(const Matrix& symmetric_a);
  ```
  Menores líderes via `block(Index,Index)` + `determinant()` (Bareiss — exatos em QQ); cada menor com
  `ZeroTest::Unknown` ⇒ `Undecided` carregando `conditions` (padrão `ConditionallyInvertible`, nunca
  falso-positivo). Caminho alternativo documentado: autovalores via `eigensystem` quando o polinômio
  fatora — mas o teste de Sylvester é o caminho barato e exato; manter ambos = insight I-1 abaixo.
- **Pins:** Ex 12.14 K=[[2,−1,0],[−1,2,−1],[0,−1,2]] passa os cinco testes, energia
  xᵀKx=x₁²+(x₂−x₁)²+(x₃−x₂)²+x₃² (pin positivo com identidade exibida); Ex 12.9 matriz da elipse
  5x²+4xy+2y² ⇒ [[5,2],[2,2]], λ∈{6,1}, positiva-definida; Ex 12.10 hipérbole x²+4xy+y²=1 ⇒
  det=−3<0, λ∈{3,−1}; A2 Ex 10.13 double-well H=diag(12x²−4,2): em (±1,0) assinatura (2,0)⇒mínimo,
  na origem diag(−4,2)⇒sela (pin simbólico-paramétrico: x é símbolo ⇒ condições explícitas).
  Conexão N2-P6: `classify_critical_point` do backlog N2 consome exatamente este Report.

### P3 — Mínimos quadrados por equações normais + projeção ortogonal nomeada — custo S-M, valor alto, costura pura mat+solve

- **Definição-fonte (A1 cap 11):** ajustar Ax≈b minimize ‖Ax−b‖²; equações normais AᵀAx=Aᵀb;
  solução sempre consistente (mesmo se A deficiente); UNICIDADE ⟺ colunas independentes; residual
  ⟂ coluna-space; área do parallelogramo-span = √det(AᵀA) (Teor que liga caps 11↔1↔13).
- **API proposta:**
  ```cpp
  struct LeastSquaresResult {
    Vector coefficients;        // uma solução (particular), vazia se Inconsistent-análogo
    LinearSolution normal;      // AᵀAx=Aᵀb COMPLETO: rank, null_space (família quando não-única!), conditions
    bool unique() const;        // delega ao critério F8 já existente em LinearSolution::unique()
    FailureKind failure; const char* reason;
  };
  SYMMATH_API LeastSquaresResult least_squares(const Matrix& design, const Vector& y);
  ```
 ZERO taxonomia nova: o caso deficiente NÃO é erro nem preenchimento — é a família
  particular+null_space que `linear_solve` já modela honestamente (decisão documentada do solve.hpp
  contra o Eigenvectors da Wolfram se aplica verbatim). Regressão-y=cx+d cai no canal (A1 Ex 11.15:
  (t·t)d = t·y — sistema 1×1).
- **Pins:** Ex 11.10 colunas (1,1,0),(0,1,1), b=(1,0,0) ⇒ x̂=(2/3,−1/3); Ex 11.14 (**pin negativo de
  unicidade**) colunas iguais, b=(1,3) ⇒ família (2,0)+s(−1,1) — resultado deve reportar
  unique()==false com a base do núcleo; Ex 11.11 quatro pontos ⇒ AᵀA=[[4,6],[6,14]], Aᵀb=[9,18];
  Ex 11.3 média como least squares puro; Ex 10.23 projeção de b=(1,3) na reta de a=(2,1) ⇒ Pb=(2,1),
  erro (−1,2)⟂a; Ex 12.5/14.9 (score/PCA leve: λ₂=4 = soma dos quadrados das distâncias à reta).

### P4 — `gram_schmidt` + verificação de ortonormalidade — custo M, habilita spectral/SVD-chaves-simbólicas e o produto interno de funções (cap 10)

- **Definição-fonte (A1 cap 10):** GS produz Q com colunas ortonormais e span preservado; verificação
  independente: QᵀQ=I (simbólica, exata em QQ+√racionais).
- **API proposta:**
  ```cpp
  struct GramSchmidtResult { Matrix q;            // colunas ortonormalizadas
                             Matrix original;     // preservado para Q=RB reconstruir
                             bool orthonormal_verified;  // QᵀQ==I via matmul+determinant/at — PROVADO ou false
                             FailureKind failure; const char* reason; };
  SYMMATH_API GramSchmidtResult gram_schmidt(const std::vector<Vector>& vecs);
  ```
  Dependência de zero-divisibilidade interna: divisão por ⟨w,w⟩≠0 exige decisão — lista de dependentes
  detectados ⇒ recusa nomeada `LinearlyDependentInput` (pin: repetição de vetor ⇒ não é base).
  Radicals de QQ ficam na árvore como nós sqrt (sem aproximação) — coerente com RootObjects policy.
- **Pins:** Ex 10.12 q₁=(3/5,4/5), q₂=(−4/5,3/5) base ortonormal de ℝ²; Ex 10.16 Qᵀv com colunas
  (1,1,1)/√3,(1,−1,0)/√2,(1,1,−2)/√6 e v=(1,2,3) ⇒ (2√3, −√2/2, −√6/2); Ex 12.5 decomposição
  espectral de A=[[2,1,1],[1,2,1],[1,1,2]]: λ=4 com q₁=(1,1,1)/√3 e λ=1 com q₂=(1,−1,0)/√2 dentro
  do plano x₁+x₂+x₃=0; Ex 10.9 (**pin ponte com cálculo**) ⟨x²−c,1⟩=∫₋₁¹(x²−c)dx=0 ⇒ c=1/3 —
  produto interno de funções via `integrate` + `dot`-like sobre nós; bom golden de costura.

### P5 — Diagonalização/similaridade: relatório de diagonalizabilidade + mudança de base + check de Cayley-Hamilton — custo S pós-eigen, fecha o arco caps 8/12 (A1) e 5 (A2)

- **Definição-fonte (A1 cap 8; A2 cap 5):** A diagonalizável ⇔ Σ dim E_λ = n (bases dos autoespaços
  coladas são base); A=PDP⁻¹ constrói-se concatenando bases; Cayley-Hamilton: p_A(A)=0 identicamente.
- **API proposta:**
  ```cpp
  struct DiagonalizationReport { bool diagonalizable;         // PROVA: soma das dims == n, verificada
                                 Matrix p, d;                  // vazios se não-diagonalizável (ausência honesta)
                                 Expression conditions;        // pivôs decididos pelo ZeroTest
                                 FailureKind failure; const char* reason; };
  SYMMATH_API DiagonalizationReport diagonalize(const Matrix& a);
  // Change-of-basis similarity (caps 6/12): P⁻¹AP por composition inverse()+matmul() — costura direta.
  // Cayley-Hamilton: substituir characteristic_polynomial em A via matrix_power e pedir
  // equivalência/expansion a jusante; resultado sai com status ConditionalUnchecked enquanto isso.
  ```
- **Pins:** Ex 8.30 C=[[3,0,0],[1,2,0],[0,0,2]] ⇒ C=PDP⁻¹ com P=[[1,0,0],[1,1,0],[0,0,1]],
  D=diag(3,2,2); Ex 8.21/8.29 (**pins negativos de defectividade**) shear S=[[1,1],[0,1]]: λ=1 duplo,
  dim E₁=1 <2 ⇒ diagonalizable=false; rotação [[0,−1],[1,0]] sem autovalor real (raízes ±i via RootOf);
  Ex 8.22 union-de-autoespaços NÃO é subespaço (pin conceitual: B(0,2,1)=(3,5,4)∉auto);
  A2 Ex 4.34 [[3,1],[−1,1]] χ=(x−2)², cadeia J: Av₂=v₁+2v₂ com v₁=(1,−1) (semente do futuro
  Jordan-report, item O1 abaixo).

### P6 — Vetor estacionário de cadeia de Markov — custo S, valor pedagógico médio (cap 9, costura de solve)

- **Definição-fonte:** π com πP=π, Σπᵢ=1 ⇒ resolver sistema linear augmentado (Pᵀ−I) com a linha de
  normalização; existência garantida por Perron-Frobenius (teorema do cap; hipótese visível na recusa).
- **API:** `struct MarkovResult { Vector stationary; bool stochasticity_verified; /* linhas somam 1 e
  entradas ≥0 — PROBADO ou false */ FailureKind failure; ... }; SYMMATH_API MarkovResult
  stationary_distribution(const Matrix& transition);` — usa matvec/linear_solve existentes;
  multiplicidade do autovalor 1 decide unicidade (caso não-ergódico ⇒ família via null_space).
- **Pin:** exemplos do cap 9 (gabarito ch016 da A1) — extrair valores no sprint de implementação.

### Segunda onda A2 (registrada, não priorizada agora)

- **O1 — `minimal_polynomial` + cadeia de kernels ker(A−λI)^k → `jordan_structure_report`** (custo L;
  depende de matrix_power+null_space; Oportuno quando houver demanda: bloco de Jordan é a forma canônica
  completa — A2 cap 6 Ex 6.4 tem cadeia 4×4 pronta como pin; Ex 4.34 2×2 como smoke test).
- **O2 — `hermitian_adjoint`/unitary-check** (A2 caps 8–9; custo M; requer conjugação complexa estável
  em Expression — risco de formato nombrado antes de codar; pins: Ex 9.9 T*·T=T·T*=5I; Ex 8.20
  [[2,1−i],[1+i,3]] λ∈{1,4} reais).
- **O3 — eliminação simétrica/congruência → assinatura de forma bilinear** (A2 cap 10 Ex 10.7 sobre ℚ;
  complementa P2 no caso não-semidefinido; Ex 10.18 base simpléctica 4×4 como pin longo).
- **Registrados e pulados sem bloquear (peso/escopo):** SVD/pseudoinversa/condicional (cap 13 A1,
  caps 13–14 A2 — densidade numérica, ROM: cf. §5), Kronecker/exterior (caps 11–12 A2 — sem consumidor),
  espaços sobre corpo genérico (cap 1 A2 — fora do design Q/R/C+conditions).

---

## 4. INSIGHTS METODOLÓGICOS — o que os livros ensinam sobre COMO verificamos

### I-1. Invertibilidade tem vários critérios independentes: publicar CONCORDÂNCIA entre canais, não só um valor — refs: A1 cap 7 (§7.3–7.5), cap 2, e o próprio solve.hpp
A série ensina invertibilidade pelas vias det≠0, rank=n, solução-única-para-todo-lado-direito, e
eliminação sem pivot-zero — e a casa **já tem os quatro canais** (`determinant`, `row_reduce.rank`,
`linear_solve.consistency`, `inverse.status`) alimentados por máquinas distintas (Bareiss vs LU vs cofatores).
Mudança de verificação proposta: quando uma feature deriva de inversibilidade (P3/P5), o Result pode
carregar quais critérios concordaram (enum append-only `InvertibilityWitness::{DeterminantPath, RankPath,
UniquenessPath}`); divergência entre canais ⇒ `Undecided` com as condições de cada pivô — o mesmo
espírito do `ConditionalUnchecked` da FTC-PARAM. Nota histórica já pinada: Singular-exato é PROVA
(solve.hpp), logo witness negativo também vale.

### I-2. A lacuna multiplicidade-algébrica-vs-geométrica é o invariant que decide diagonalizabilidade — refs: A1 cap 8 (Ex 8.21 shear, Ex 8.29 rotação), A2 cap 6 (cadeias ker N^k)
O livro inteiro do cap 6 de A2 existe porque dim E_λ pode ser < multiplicidade de λ. O struct
`Eigenpair` da casa **já carrega os dois números separados** — a decisãohouse estava correta antes do
livro a confirmar. Insight operacional: `diagonalize` (P5) não precisa de matemática nova, só de uma
POLÍTICA sobre dados existentes (Σdims==n?), e os pins negativos vêm prontos (shear/rotação). Mais
geral: quando a engine publica um objeto, publicar o par de invariantes que o caracteriza (alg/geom,
posto/núcleo, trace/det) permite ao usuário conferir estruturalmente sem re-executar nada.

### I-3. Invariantes como fingerprint barato de equivalência estrutural — refs: A1 cap 6 (mapas↔matrizes), A3 cap 3 (homomorfismos: det GLₙ→ℝˣ, sgn Sₙ→{±1} como modelos), solve/engine `equivalent()`
Homomorfismo prova igualdade estrutural preservando operações; a lição traduzida para o escopo atual:
classe de similaridade de A tem fingerprints baratos e **decisivos-na-direção-certificada** —
charpoly, trace, det, spectrum com multiplicidades (computáveis com peças existentes). Proposta:
quando P5/futuroJordan publicarem formas canônicas, incluir o trio (charpoly, trace, det) computado EM
AMBAS as formas como evidência anexa; igualdade dos invariantes ⇒ forte-evidence; desigual ⇒ refutado.
Atenção honestly registrada: igualdade de invariantes NÃO é prova de semelhança (direção reversa
falha) — o texto deve carregar essa limitação como faz o `ConditionalUnchecked` em outros lugares.

### I-4. Testes de irredutibilidade compõem CERTIFICADOS PARCIAIS de múltiplas fontes — refs: A4 cap 6 (Ex 6.2 rational root em x³−3x−1; Ex 6.10 x⁵−x−1 com mod 2 e mod 23 JUNTOS; Ex 6.16 fracasso sistemático de shifts-Eisenstein)
O Ex 6.10 é a joia metodológica: UM primo não prova nada; graus-de-fatores de DOIS primos cujos
conjuntos de graus são disjuntos provam irredutibilidade. Nossa solver publica raízes/RootOf mas o
resultado não registra QUAL fato o certificou. Proposal alinhada ao append-only do SolveStatus:
Resultado de fatoração/irredutibilidade ganha origem tipada append-only
(`RootTestProved | EisensteinAt(p) | ModPrimesJoint({2,23}) | DegreeCounting | NumericOnly`) — nunca
" RootOf implies irreducible" silencioso. Ponte com o solver atual: `solve_domain_name`/statuses já
existem; isto é disciplina de metadados, não máquina nova (custo S, valor-alto em confiabilidade).

### I-5. Eliminação sem frações até o fim: a disciplina Nine Chapters ↔ Bareiss que a casa já tem — refs: A1 cap 2 (Ex 2.11, método do tabuleiro de contagem das *Nine Chapters*), precedente determinant/Bareiss em solve.hpp
O livro historical-mathematical mostra que eliminar multiplicando pela linha-pivô (duas operações de
linha numa) evita frações intermediárias — exatamente a razão de ser do Bareiss já adotado no
determinante. Insight: sistemas racionais GRANDES passam por `row_reduce`/`lu_factor` hoje; candidatos
de robustez/memória (preocupação central size_ledger §15–§17) incluem portar a disciplina
fraction-free para a eliminação — MEDIR antes (precedente: toda intervenção de peso é medida, §3).
Registrado como hipótese de performance/memória, não feature de API.

### Bônus I-6. O padrão "todo teorema vem com prova mecânica + gabarito" é o mesmo da casa
Os boxes "In Lean" (verificados pelo math3-lean) + apêndice Solutions validam externamente o ritual
internamente já exigido: cada valor publicado com seu golden byte-a-byte e pin de characterização
(cf. re-pins da campanha row_* medidos no size_ledger §14). Pins deste doc devem sair de Examples +
Solutions, com dupla via quando o livro a oferece (Ex 11.17 é o modelo: duas fórmulas, um valor).

---

## 5. A3/A4 — EVALUAÇÃO DE PERTINÊNCIA (CAS-cálculo vs álgebra-abstrata): argumentos para a decisão do dono

**A pergunta honesta:** grupos e anéis pertencem ao escopo de um CAS de CÁLCULO (motores de
derivada/integral/solução/ODE que a casa construiu) ou são fronteira nova?

### Argumentos A FAVOR (inclusão, mesmo que mínima)

1. **Continuidade da série e pontes já construídas:** matrizes de permutação ligam A3 ao linalg
   (M_σM_τ=M_{στ}, sgn como homomorfismo — Ex 3.2 da A3); o vértice polinomial de A4 (gcd/resultante/
   discriminante/square-free) **já existe** em `algebra/polynomial.hpp`; A4 cap 10 promete recuperar
   as formas canônicas de A2 via módulos — ou seja, parte do valor teórico de A3/A4 já alcançável
   passaria por extensões linalg/Jordan já no backlog secundário (O1/O3).
2. **Portabilidade favorável:** grupos FINITOS são a região mais amigável ao perfil embarcado —
   tabelas de Cayley são `vector<Vector>` de ints, ordem de elemento é iterar potência na aritmética
   existente, Z/nZ cabe em contêiner da casa. Nada de heap dinâmico, nada de libm: o ROM delta seria
  pequeno comparado às máquinas de integ/trig (onde size_ledger §14 mostra mora o peso real).
3. **Demanda didáctica evidente:** a própria série Usa Lean-boxes e exercícios classificados por
   estrela; um módulo `symmath_algebra` mínimo (grupos cíclicos/de permutação, tabelas, ordem,
   subgrupos gerados) serve alunos do volume A3 sem tocar o núcleo de cálculo.
4. **Fatia minúscula de valor-real dentro do escopo atual:** CRT para inteiros grandes certificados
   (A4 cap 7 Ex 7.20: multiplicação 1234×5678 via 4 primos) reaproveita a filosofia Bareiss/"exact-or-
   refuse" e serviria a arbitragem de precisão da casa; e o interpolation-Lagrange-via-CRT (Ex 7.16)
   conversa com o solver simbólico existente.

### Argumentos CONTRA (ficar como extensão futura/biblioteca separate)

1. **Nenhum consumidor no pipeline:** derivative/integrate/limit/ode/solve não pedem grupo em nenhum
   ponto; cada feature nova competiria por manutenção (golden, refusals, ctest) sem destravar nada
   do núcleo — diferente de `cross` (P1), que o backlog N2 também reclama.
2. **O núcleo difícil da teoria é combinatório, não algébrico:** enumeraração de cosetos é
   intratável-em-geral, Sylow/busca de subgrupos é exponencial, classificação de grupos de ordem ≤15
   é tabela humana — o valor/custo desses capítulos é muito pior aqui do que em sistemas dedicados
   (GAP/Sage/Magma têm décadas de algoritmos otimizados).
3. **Peso ROM/arbitragem flash:** size_ledger §14–§17 mostram que até +1.024B pós-link exige
   registro e decisão; um domínio novo traz enums+names+tables+máquinas próprias — decisão de escopo
   que é explicitamente do dono (precedente INT-SZ-5 "BLOCKED pending owner decision").
4. **Mismatch de tipos:** Expression é orientada a cálculo (árvores com regras); teoria de grupos/
   anéis rigorosa exige sorts tipados (elemento ∈ grupo ≠ escalar), apresentação de grupos, certificados
   de isomorfismo — arquitetura que a casa não modela e que seria projeto próprio, não header novo.

**Posição registrada (sem decidir pelo dono):** recomendo tratar A3/A4 como **fronteira nova**: se
houver demanda, uma fatia ultra-mínima de baixo ROM ("slice educativo": Z/nZ, Sₙ para n≤8, tabelas de
Cayley, ordem, subgrupo gerado, + CRT-certificado como utility) como biblioteca/módulo separado
consumindo o core; teoria pesada (Sylow, séries de composição, Smith normal form) fica fora do alcance
declrado. A decisão final de escopo/ROM é do dono. Nenhum item do backlog §3 depende desta decisão —
P1–P6 de A1/A2 são inteiramente internos ao linalg.

---

## 6. Resumo executivo

**TOP-5 linalg (A1/A2):**
1. **P1** geometria de vetores: `cross`/`norm`/`angle_cos`/`project_onto` (custo S; destrava também o
   P2/N2 div-curl-Green-Stokes — maior sinergia cruzada da série).
2. **P2** classificador de forma quadrática (Sylvester + assinatura; alimenta o teste-da-2ª-derivada do N2).
3. **P3** mínimos quadrados com equações normais + família-posto-deficiente honesta (costura pura).
4. **P4** `gram_schmidt` com verificação QᵀQ=I provada (habilita spectral; ponte ∫fg via integrate).
5. **P5** `diagonalize` + mudança de base + Cayley-Hamilton (política sobre dados que EigenResult já carrega;
   pins negativos prontos: shear e rotação).

**TOP-3 insights metodológicos:**
1. **I-1** invertibilidade multi-critério: publicar WITNESS de qual canal certificou (já temos 4 canais
   independentes; convergir para concordância/Undecided é disciplina de confiança barata).
2. **I-2** o par (multiplicidade-algébrica, base-geométrica) já no `Eigenpair` é o invariant que decide
   diagonalizabilidade — a casa acerta ao SEPARAR os dois números; pins negativos do cap 8 formalizam.
3. **I-4** resultados de irredutibilidade/fatoração devem carregar CERTIFICADO TIPADO da fonte que os
   provou (rational-root/Eisenstein/mod-p-joint/numérico) —append-only,inspirado no Ex 6.10 da A4.

*(Seção 5: A3/A4 avaliados como fronteira possível — slice educativo de baixo ROM vs biblioteca
separada; decisão do dono pendente, nada do backlog depende dela.)*

*Gerado em pesquisa; artefatos brutos em `evidence/algebra_read/`. Próximo passo natural: transformar P1/P2
em issues com os pins acima como acceptance criteria (ambos compartilham `dot`/`determinant` existentes).*