# Insights dos livros A1–A4 (Álgebra Linear e além) → backlog de features do módulo linalg + avaliação de fronteira álgebra-abstrata

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: backlog §3: P1 feito; P2–P6 seguem abertos (L-QFORM/L-LS/L-GS/L-DIAG) — fonte histórica, estado em §L.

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

> Seção removida na limpeza 2026-12-27 — pendência viva centralizada em `docs/PENDENCIAS.md` §L (L-QFORM/L-LS/L-GS/L-DIAG).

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