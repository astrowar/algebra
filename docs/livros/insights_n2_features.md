# Insights do livro N2 (Multivariable Calculus) → backlog de features do módulo cálculo

**Fonte:** `docs/livros/N2-multivariable-calculus.epub` (Math 3.0, Vol. N2, v0.1.26, © 2026
Duc-Tam Nguyen, CC BY-NC-SA 4.0). Extração via stdlib Python (`zipfile` + `html.parser`) sobre
`EPUB/text/chNNN.xhtml`; saídas intermediárias em `evidence/n2_read/` (structure.md, ch_titles.txt,
samples.txt, key_examples.txt, green_stokes_examples.txt). **Documento de pesquisa/design — nada
implementado.** Todas as capacidades abaixo foram medidas por grep nos headers públicos e pelas
próprias assinaturas, não presumidas.

---

## 0. Correção factual da missão (anti-bloqueio, registrado)

A missão fala em "23 capítulos". **Medido: o EPUB tem 20 arquivos `EPUB/text/chNNN.xhtml`**, sendo
**16 capítulos de conteúdo numerados (1–16)** + front matter (`ch001` About this book) + apêndices
(`ch018` Solutions, `ch019` Notation, `ch020` Index). Nenhum capítulo ficou intratável; a extração
cobriu todos. O mapa abaixo usa a numeração do livro (caps. 1–16), não o índice de arquivos.

---

## 1. MAPA CAPÍTULO → TEMA (completo, medido dos `<h1>/<h2>/<h3>` reais)

| Arquivo | Cap. | Título | Seções principais |
|---|---|---|---|
| ch001 | — | About this book | pré-requisitos: volumes N1 (Cálculo) e A1 (Álgebra Linear) |
| ch002 | 1 | The space ℝⁿ | pontos/vetores; norma euclidiana, Cauchy-Schwarz, distância; outras normas (∞, 1); norma operador; retas, planos e hiperplanos |
| ch003 | 2 | Open sets, limits and continuity | abertos/fechados; sucessões em ℝⁿ; conjuntos compactos; limites e continuidade ("limites ao longo de retas não bastam"); valores extremos, continuidade uniforme; conexidade por caminhos |
| ch004 | 3 | Curves | curvas parametrizadas; comprimento de arco;resserialização; curvatura (curvatura assinada, círculo osculador); Frenet e torção; comprimento da circunferência |
| ch005 | 4 | Partial derivatives and the total derivative | parciais e direcionais; por que parciais não bastam; derivada total; **matriz jacobiana**; parciais contínuas ⇒ diferenciabilidade; **gradiente**, subida mais íngreme, plano tangente |
| ch006 | 5 | The chain rule | regra da cadeia para derivadas totais; forma matricial; caso clássico; derivação implícita; desigualdade do valor médio; funções homogêneas/Euler; **coordenadas polares, cilíndricas e esféricas** |
| ch007 | 6 | Higher derivatives and Taylor's formula | **hessiana**; teorema de Schwarz; classes Cᵏ/C^∞; Taylor ordem 2 e superior; laplaciano e harmônicas |
| ch008 | 7 | Extrema | pontos críticos (Fermat); formas quadráticas; **teste da segunda derivada** (2 e 3 variáveis); ponto de sela/degenerado; extrema global em compactos; mínimos quadrados; convexas e gradient descent |
| ch009 | 8 | Inverse and implicit function theorems | invertibilidade local; princípio da contração;IFT; funções implícitas; conjuntos-nível e espaços tangentes; Newton em ℝⁿ |
| ch010 | 9 | Lagrange multipliers | extremos em curva/superfície-nível; Teorema de Lagrange (Thm 9.3 uma restrição, Thm 9.9 várias); aplicações (caixa em elipsoide, desigualdade das médias, autovalores como extremos); restrições de desigualdade (KKT) |
| ch011 | 10 | Multiple integrals | integral em caixa (partições, somas inferior/superior); função contínua ⇒ integrável; conteúdo zero / regiões Jordan; **Fubini numa caixa (Thm 10.24)**; regiões entre gráficos, ordem de integração, integrais triplas; área/volume/massa/momentos; cálculo eficaz (+ Monte Carlo); impróprias e Lebesgue |
| ch012 | 11 | Change of variables | mudança linear v(A(D)) = \|det A\|·v(D) (Thm 10.16→11.2); **teorema da mudança de variáveis com \|det J_Φ\| (Thm 11.8)**; polares (integral gaussiana de novo); cilíndricas/esféricas; volume da bola n-dimensional; gaussianas n-dim |
| ch013 | 12 | Line integrals and vector fields | campos vetoriais e linhas de fluxo; integrais de linha (ds e ·d**r**); reparametrização/orientação; **teorema do gradiente**; campos conservativos (potencial, independência de caminho, conjunto estrela); campo ângulo e número de volta |
| ch014 | 13 | Green's theorem | curl escalar; Green em retângulo/regiões elementares/anéis; área por integral de linha (shoelace, planímetro); circulação e fluxo |
| ch015 | 14 | Surfaces and surface integrals | superfícies parametrizadas (grafos, esfera, cilindro, cone, toro, revolução); normal **r_u × r_v** e plano tangente; área de superfície (lanterna de Schwarz); integrais de superfície; orientação e fluxo (banda de Möbius); independência de parametrização |
| ch016 | 15 | The theorems of Stokes and Gauss | **curl e divergência** como densidades; Stokes em patch/superfícies; Gauss em caixa/sólidos elementares ("checking the theorem numerically"); hipóteses; leis de conservação; grad/curl/div recíprocos |
| ch017 | 16 | Differential forms | formas e produto wedge; derivada exterior; pullback; Stokes geral em cubos; lema de Poincaré |
| ch018 | — | Solutions | gabaritos completos — **fonte de pins exatos** (valor esperado de cada exemplo/exercício) |
| ch019 | — | Notation | tabelas de símbolos |
| ch020 | — | Index | índice remissivo |

---

## 2. MATRIZ tema-do-livro × capacidade SymMath hoje (medida por grep/assinatura)

Base medida: `include/symmath/calculus/{differentiate,integrate,limit,series}.hpp`,
`include/symmath/linalg/{matrix,eigen,solve,linear_programming}.hpp`,
`include/symmath/numeric/{optimize,integrate,sum,roots,ode*}.hpp`.

| Tema do livro | Capacidade HOJE (evidência) | Veredito |
|---|---|---|
| Derivada parcial simples e mista (cap 4–6) | `differentiate(expr, {DiffVar{...}, ...})` com ordens múltiplas; `mixed_partial_of`/`try_mixed_partial` (differentiate.hpp:149–159) | **EXISTE** |
| Canal vetor-like de diferenciação (cap 4) | `derive_vector()` + `DerivativeVectorResult` com `blocked_at`/`FailureKind` (differentiate.hpp:90–102) — componente-a-componente sobre nó List | **PARCIAL** (não há operador com nome `gradient`) |
| Gradiente ∇f como objeto nomeado (cap 4 §4.6) | só expressível manualmente como `list(D[f,x], D[f,y])`; sem Result nomeado nem refusal | **AUSENTE** |
| Jacobiana como `Matrix` (cap 4 §4.4) | linalg tem `Matrix::from_function`, `matmul`, `dot`, `transpose`, `determinant()` (solve.hpp:112), pol. característico (eigen.hpp) — mas nenhum construtor jacobiano | **PARCIAL** (peças existem,缺 a costura) |
| Hessiana / Laplaciano (cap 6) | parciais mistas existem; sem montador de matriz nem teste de definição | **AUSENTE** |
| Regra da cadeia multivariada / coords. polares-cilíndricas-esféricas na derivação (cap 5 §5.6) | `differentiate` cobre composição univariada formal; transformações de coordenadas não têm canal próprio | **PARCIAL/AUSENTE** |
| Limite multivariado simultâneo (cap 2 §2.4) | `limit_multivariate(vector<LimitPoint>)` + `limit_nested` + `limit_vector` com propagação honesta (limit.hpp:87–125); comment já diz "existencia nao se deduz dos limites iterados" | **EXISTE (núcleo)** |
| Limites por caminho (retas/parábolas como família) | Direction/DirectionKind existe (TwoSided/FromAbove/FromBelow/Complex/**Angle**) — Angle cobre caminho radial no plano; famílias de caminhos genéricos não | **PARCIAL** |
| Séries/Taylor univariada, Fourier, n_sum/n_product (cap 6 vs N1) | `taylor`, `series`, `compose_series`, `integrate_series`, `series_sum` (series.hpp) | **EXISTE (univariado)** |
| Taylor multivariadoordem k (cap 6 §6.4–6.5) | nada multivariado em series.hpp | **AUSENTE** |
| Integração definida paramétrica / FTC (cap 10–11 apoio) | `integrate_definite` com recusas append-only (`SymbolicBounds`, `FormalSubstitutionUnverified`...) e status `ConditionalUnchecked` (integrate.hpp) | **EXISTE (1 dim)** |
| **Integrais iteradas / múltiplas simbólicas** (cap 10 §10.4–10.5) | `integrate_iterated(expr, vector<IteratedRange>, ...)` — caixas e regiões "entre gráficos" já são *expressáveis* como ranges aninhados; ordem de integração é literal | **PARCIAL** (mecanismo sim; região/swap/Fubini sem verificação de hipótese) |
| Múltiplas NUMÉRICAS (cap 10 §10.7, Monte Carlo) | `n_integrate(integrand, vector<IteratedRange>)` + `n_integrate_black_box(sampler, ranges)` + `n_integrate_contour` (numeric/integrate.hpp:35–46) | **EXISTE (numérico, n-dim!)** |
| Mudança de variáveis com jacobiano (cap 11) | substituição algébrica vive no solver (`solve.hpp`); NA integração não há canal Φ + \|det J\| | **AUSENTE** |
| Integral gaussiana (apoiada cap 11 §11.3/11.6) | resultado N1 Theorem 12.22 citado pelo livro; engine deve já ter √π/errof | **EXISTE (verificar pin)** |
| Otimização numérica multivariável (cap 7–8) | `find_minimum/find_maximum/n_minimize/n_maximize` com `OptimizationScope::{Local, GlobalAttempt}` (optimize.hpp) | **EXISTE (numérico)** |
| Teste da 2ª derivada simbólico (cap 7 §7.3) | `determinant()` + menores/eigen-values existem em linalg; sem classificador de forma quadrática | **AUSENTE (costura)** |
| Newton sistêmico / IFT numérico (cap 8) | `n_roots_system`, `find_root(vector<equations>, ...)` (numeric/roots.hpp:71–75) | **EXISTE (numérico)** |
| Lagrange / KKT simbólico (cap 9) | nada; LP símbólico existe em linalg mas é outra coisa | **AUSENTE** |
| Curvas parametrizadas / comprimento de arco / curvatura / Frenet (cap 3) | sem tipo `Curve`; comprimento = integral de ‖γ′‖ que seria *montável* sobre peças existentes | **AUSENTE** |
| Campos vetoriais: div/curl (cap 12, 15) | sem operadores; `derive_vector` dá as parciais componentes de graça | **AUSENTE** |
| Integrais de linha (cap 12) | sem canal; reduziriam a `integrate_iterated` 1-D após substituir γ(t) | **AUSENTE** |
| Green (cap 13), Stokes/Gauss (cap 15) | dependem de todo o acima; sem qualquer peça | **AUSENTE** |
| Superfícies: r_u×r_v, área, fluxo (cap 14) | **produto vetorial não existe em linalg** (grep `cross`: zero ocorrências) — bloqueador estrutural | **AUSENTE** |
| Formas diferenciais (cap 16) | nada; horizonte longo | **AUSENTE** |
| Política de strings | `docs/politica_strings.md`: nomes canônicos ASCII em tabela única (`*_name()` diagnost), interno transporta IDs — toda feature abaixo segue isso | vigente |

---

## 3. BACKLOG DE FEATURES PRIORIZADO

Critério: **(dependência estrutural × valor CAS × custo S/M/L)**. Custo considera que as peças
de base (parciais mistas, iterate 1-D, linalg det/eigen, solve simbólico, canal `derive_vector`)
já existem — features de "costura" custam pouco. Refusals sempre append-only no fim dos enums;
aproximações sempre rotuladas `NumericOrigin` (machine_precision.hpp:117); zero strings internas
(política `docs/politica_strings.md`); sintaxe da casa `D(f,x,n)` / `make_fn` preservada.

### P1 — Operadores nomeados de diferenciação multivariada: `gradient`, `jacobian`, `hessian` — **custo S, valor altíssimo, ZERO dependências novas**

- **Definição-fonte (cap 4 §4.4–4.6, cap 6 §6.1):** ∇f = (∂₁f,…,∂ₙf); J_f = matriz m×n com J_ij = ∂ⱼfᵢ; H_f = [∂ᵢ∂ⱼf] simétrica (Thm Schwarz 6.x garante igualdade das mistas sob C²).
- **API proposta** (novo `calculus/vector_ops.hpp`; reaproveita `differentiate` initializer-list e devolve tipos linalg já existentes):
  ```cpp
  struct GradientResult { linalg::Vector grad; FailureKind failure; /* + refused() */ };
  SYMMATH_API GradientResult gradient(const Expression& f, const std::vector<Expression>& vars);
  SYMMATH_API Matrix jacobian(const Expression& f_or_list, const std::vector<Expression>& vars); // Matrix::from_rows sobre derive_vector()
  struct HessianResult { linalg::Matrix hessian; bool mixed_symmetry_verified; /* Schwarz: false ⇒ ConditionalUnchecked como em integrate */ };
  SYMMATH_API HessianResult hessian(const Expression& f, const std::vector<Expression>& vars);
  ```
  Recusa tipada (append-only, estilo `IntegrationRefusal`): `VariableNotInDomain` (canal já declara NotSupported p/ formas fora das regras — replicar em vez de inventar literal).
- **Pins do livro (reais, citados):** Ex 4.2 `f=x²y+sin(xy)` ⇒ f_x=2xy+y·cos(xy), f_y=x²+x·cos(xy) avaliado em (1,π); Ex 6.3 `f=xyz+x²` ⇒ H=[[2z,y,x],[y,0,z],[x,z,0]]-style conforme o texto (gabarito exato em ch018); Ex 6.1 `f=x³y+y²` ⇒ f_xx=6xy, f_xy=f_yx=3x², f_yy=2; Ex 6.7 `f=xy(x²−y²)/(x²+y²)` ⇒ f_xy(0,0)=−1 ≠ f_yx(0,0)=1 (**pin negativo de simetria**: hessian_reportado_sem_certeza_de_C2).

### P2 — Produto vetorial 3-D (`cross`) em linalg + operadores `divergence`/`curl` — **custo S-M, destrava caps 13–16 inteiros**

- **Definição-fonte (cap 15 §15.1):** curl **F** = (∂ₓF₃−∂ᵧF₂, ∂ᵧF₁−∂₃F₁, ∂₃F₂−∂₂F₃); div **F** = Σ∂ᵢFᵢ; curl escalar no plano ∂ₓQ−∂ᵧP (cap 13).
- **API proposta:** `SYMMATH_API Vector cross(const Vector&, const Vector&)` em `linalg/matrix.hpp` (nó único da casa p/ nomes); `divergence(curl)` em `calculus/vector_ops.hpp` consumindo o canal `derive_vector` existente — campo **F** entra como `list(F1,F2,F3)` (a AST já tem List; contrato N4/OPCAO_A do derive_vector vale verbatim). Recusa: componente bloqueante propaga seu motivo próprio, como `LimitVectorResult`.
- **Pins:** Ex 15.3 rotação rígida **F**=(−ωy, ωx, 0) ⇒ curl=(0,0,2ω), div=0; Ex 15.4 **F**=**x** ⇒ div=3, curl=0; campo inverse-square **x**/‖**x**‖³ divergence-free com salto de fluxo 4π na origem (Ex 14.26/15.4 — pin de *ausência honesta* no polo); Ex 12.29 **F**=(yz, xz+2y, xy) fechado em ℝ³.

### P3 — Curvas parametrizadas + integrais de linha (submódulo novo `calculus/curves.hpp`) — **custo M, valor alto, depende só da integração 1-D que existe**

- **Definição-fonte (cap 3 §3.1–3.2, cap 12 §12.2):** γ:[a,b]→ℝⁿ; comprimento L=∫ₐᵇ‖γ′(t)‖dt; ∫_γ f ds = ∫ f(γ(t))‖γ′‖dt; ∫_γ **F**·d**r** = ∫ **F**(γ(t))·γ′(t)dt.
- **API proposta:**
  ```cpp
  struct ParametricCurve { std::vector<Expression> components; Expression parameter, t_low, t_high; };
  SYMMATH_API IntegrationResult arc_length(const ParametricCurve&);          // integrate sobre norm(derive_vector(γ))
  SYMMATH_API IntegrationResult line_integral_scalar(const ParametricCurve&, const Expression& f);
  SYMMATH_API IntegrationResult line_integral_vector(const ParametricCurve&, const Expression& field); // dot dentro, integrate fora
  ```
  Tudo herda `IntegrationStatus`/recusas do canal 1-D existente — nenhuma taxonomia nova além de `ArcLengthNormUnsupported` (‖γ′‖ com raiz de soma de quadrados fora das regras) **append-only**. Orientação reversa ⇒ sinal trocado em ∫**F**·d**r** mas NÃO em ∫f ds (Teor 12.17 → pin de comportamento).
- **Pins:** Ex 12.10 γ=(2cos t, 2 sin t), t∈[0,π/2], f=1+xy/4 ⇒ ∫_γ f ds (gabarito ch018); Ex 12.14 ∮_{círculo}(−y dx + x dy) = 2π; Ex 12.15 dois caminhos (0,0)→(1,1): segmento dá 5/6, parábola dá outro valor (pin de dependência-de-caminho); Ex 12.18 reparametrização δ(u)=(cos u², sin u²) ⇒ mesmo valor (invariância); Ex 12.21 potencial f=x²y+y³ ⇒ trabalho depende só das pontas.

### P4 — Mudança de variáveis nas integrais iteradas com fator \|det J\| certificado — **custo M, casa com a substituição afim recém-melhorada, é a REGRA FALTANTE da integração (ver insight I-3)**

- **Definição-fonte (cap 11, Thm 11.2 e 11.8):** ∫_{Φ(D)} f = ∫_D (f∘Φ)\|det J_Φ\|; caso linear v(A(D))=\|det A\|·v(D).
- **API proposta:** extensão de `integrate_iterated` por opções (sem quebrar assinatura — enum append-only):
  ```cpp
  struct ChangeOfVariables {
    linalg::MapOrExpressions phi;       // x = Φ(u,v,...): lista de Expressions em vars_orig
    Expression abs_det_jacobian;        // fator declarado pelo chamador OU calculado via jacobian()+determinant()
    CovChangeMode mode;                 // DeclaredUser | ComputedUncertified | ComputedVerified (append-only)
  };
  ```
  Publicar `(f∘Φ)·|det J|` como integrando da iteração; quando o \|det J\| não for certificável, espelhar EXATAMENTE o padrão `FormalSubstitutionUnverified` do FTC-PARAM: valor publicado + status `ConditionalUnchecked` + causa tipada `JacobianFactorUnverified` (nada de recusa muda nem placeholder silencioso).
- **Casos-polar/cilíndrica/esférica** (§11.3–11.4): table estática de difeomorfismos canônicos (polar: x=r cosθ, y=r sinθ, \|J\|=r) registrada como `RewriteTable` do usuário/engine — coerente com `differentiate(..., RewriteTable)` já existente.
- **Pins:** Ex 11.3 área da elipse via A=diag(a,b) ⇒ πab; Ex 11.11 região entre xy=1, xy=2 e y=x, y=2x com u=xy, v=y/x ⇒ quadrado [1,2]² (gabarito ch018); §11.3 integral gaussiana ∬e^{−(x²+y²)} dA = π via polares (fecha com √π·√π do N1 Thm 12.22); Ex 13.11 ∬_{anelo} (3x²+3y²) dA em polares = 45π/2; §11.5 Volume da bola n-dim (recursão — testar n=3: 4π/3).

### P5 — Lagrange simbólico: candidatos estacionários com multiplicador — **custo M, depende de P1 + solve simbólico existente**

- **Definição-fonte (cap 9, Thm 9.3/9.9):** ∇f=λ∇g com g=c (uma restrição); ∇f=Σλᵢ∇gᵢ (múltiplas). Método: sistema polinomial/racional ⇒ delegar a `solver/solve.hpp`.
- **API proposta:** `struct LagrangeResult { std::vector<LagrangeCandidate> candidates; /* point, lambda value, classification opcional via P5b */ }`; falha de resolvabilidade propaga a recusa DO SOLVER (append-only, sem taxonomia paralela). Candidates não-classificados saem como `ClassificationPending`.
- **Pins:** Ex cap 9 abertura: máx de xy na circunferência x²+y²=2 ⇒ valor 1 em (±1,±1) com λ explícito; caixa máxima dentro do elipsoide x²/a²+y²/b²+z²/c²=1 ⇒ V=8abc/(3√3) (caso a=2, b=3/2, c=1: 8/√3≈4.619 — aproximação Rotulada `NumericOrigin`); ponto mais próximo da parábola y=x² de (0,2); eigenvalues-autovalores-simbólicos como extremo da forma quadrática na esfera (§9.4).

### P6 — Teste da segunda derivada simbólico (classificação de ponto crítico) — **custo S pós-P1, valor-alto pedagógico, fecha o loop optimize↔cálculo**

- **Definição-fonte (cap 7 §7.2–7.4, Thm 7.9):** H positiva-definida ⇒ mínimo estrito; negativa ⇒ máximo; indefinida ⇒ sela; D=0/determinante nulo ⇒ degenerado ("lines are not enough": x⁴+y⁴, −x⁴−y⁴, x⁴−y⁴ têm H=0 e comportamentos diferentes).
- **API proposta:** `CriticalPointClassification classify_critical_point(f, point, vars)` usando `hessian()` (P1) + menores líderes/determinantes de linalg; enum `{StrictMin, StrictMax, Saddle, Degenerate, NotACriticalPoint, Unverified}` + valor f(point); conexão opcional: confirma/refuta saída de `n_minimize` (scope Local) — aqui o `optimize` numérico ganha *explicação*.
- **Pins:** Ex 7.3 f=x³−3x+y³−3y ⇒ 4 pontos críticos (1,±1...) com valores −4, 4, 0, 0; Ex 7.7 as três formas quadráticas (D=3/4 positivo-definida; D=−5/4 sela; etc.); Ex 7.8 matriz 3×3 negativa-definida (menores −,+,−); Thm 7.9 parte 4 (trio x⁴±y⁴ degenerado); Ex 7.4 caixa sem tampa com volume 32.

### P7 — Taylor multivariado de ordem k + Laplaciano — **custo M, depende de P1**

- **Definição-fonte (cap 6 §6.4–6.6):** f(a+h) = Σ_{|α|≤k} D^αf(a)h^α/α! + resto O(‖h‖^{k+1}); Δf = Σ∂ᵢᵢf; harmônicas (Δf=0).
- **API:** `SeriesData taylor_multivariate(const Expression& f, const PointExpansion& pt, long long order)` — reaproveitando `SeriesData`/`big_o`/`has_residual_term` de series.hpp para o resto O(‖x−a‖^k); `laplacian(f, vars)` = somatório direto sobre P1.
- **Pins:** fórmula ordem-2 do §6.4 aplicada aos exemplos do cap 6; laplaciano de harmônicos usuais; §6.6 "no maximum inside" (pin conceitual: classificação de H semi-definuto).

### P8 — Harness de verificação Green/Stokes/Gauss (numerico-as-crosscheck, depois simbólico) — **custo L, depende de P2+P3; fazimento POR ÚLTIMO**

- **Definição-fonte (cap 13, 15; e a seção "Checking the theorem numerically" do cap 15).**
- **API:** `TheoremCheckOutcome verify_green(field, region_ranges)` comparando ∬ curl_escalar com ∮ via ambos os canais, publicando两侧的 + tolerância rotulada; idem Stokes/Gauss quando integrais de superfície existirem (cap 14 exige `cross` de P2 + patch paramétrico).
- **Pins:** Ex 13.4 R=[0,2]×[0,1], **F**=(y²,3xy) ⇒ ambos os lados = 1; Ex 13.9 triângulo ⇒ 7/6; Ex 13.5 campo rotação ⇒ 2·área(R); Ex 15.14 cubo unitário, **F**=**x** ⇒ fluxo 3 = ∭3; cubo [0,2]³ ⇒ 24; Ex 15.12 elipse-plano/cilindro com sen⁴/cos⁴ substitushipelo teorema.

### Fora do backlog imediato (registrado, não priorizado)
Cap 1 (normas/métrica — domínio A1/analysis), cap 16 formas diferenciais, integral de Lebesgue (§10.8), torção/Frenet além de comprimento, banda de Möbius/topologia. Cada um marcado e pulado sem bloquear o resto.

---

## 4. O que o livro ENSINA que a engine já deveria fazer melhor (insights metodológicos)

### I-1. Limites multivariados: a forma ε-δ/família-de-caminhos como shape de pins — refs: cap 2 §2.4 ("Limits along lines are not enough"), cap 4 Ex 4.5–4.6, cap 12 §12.5
O livro insiste que **cada caminho dado não prova nada**: Ex 4.5 (f=xy/(x²+y²)) tem f_x(0,0)=f_y(0,0)=0 mas limite não existe (f(t,t)=1/2); Ex 4.6 (g=x²y/(x⁴+y²)) tem TODAS as derivadas direcionais em 0 e ainda assim não é contínua. Consequência para o design: `limit_multivariate` deve modelar explicitamente **a família testada** (linhas, parabóolas y=kx²,路径 radiais via DirectionKind::Angle) e responder `Undetermined` com a lista do que tentou — nunca colapsar "todos os caminhos que testei deram L" em "o limite é L". Os dois contraexemplos acima são **pins negativos obrigatórios** (esperado: Undetermined/DoesNotExist, jamais um valor). Hoje `limit_nested` já documenta que a ordem importa; o livro mostra que a profundidade vai além: a própria noção de "ao longo de" precisa de tipo.

### I-2. Fubini e hipóteses de domínio: iteradas só valem sob condição mensurável — refs: cap 10 §10.3–10.5 (Def 10.11 conteúdo zero, Def 10.14/10.15 regiões Jordan, Thm 10.24)
A cadeia lógica do livro é: integrais iteradas em CAIXA são sempre válidas (Fubini, Thm 10.24); fora da caixa, vale se afronteira tem conteúdo zero e a função é continuosa quase tudo — e §10.5 trata explicitamente a **troca de ordem** de integração como fato não-trivial ("The order of integration"). Nossa `integrate_iterated` aceita hoje `vector<IteratedRange>` arbitrário SEM distinguir esses regimes. Insight: adotar o padrão já consagrado da FTC-PARAM — publicar o valor com status distinto (`BoxRegionProved` vs `JordanBoundaryAssumed` vs `ConditionalUnchecked`) e refusals append-only apontando a hipótese em falta. Exemplo vivo do livro onde trocar a ordem salva o cálculo: Ex 13.8 (região entre y=x² e y=x; ∬x dA = ∫₀¹∫_{x²}^{x} = 1/12 — inverter exigiria raízes de fronteiras).

### I-3. O jacobiano é a regra faltante da integração: mudar de variável = substituição × \|det J\| — refs: cap 11 Thm 11.2, Thm 11.8, §11.3 (gaussiana via polares)
O livro trata mudança de variável como Lei única: caso linear \|det A\| (Thm 11.2), geral \|det J_Φ\| (Thm 11.8) — e a demonstração é exatamente "o cubo pequeno vira conjunto de volume \|det J\|·volume", a mesma mentalidade da substituição afim que a casa acabou de melhorar no solver. Nossa integração simbólica 1-D tem substituições clássicas mas **nenhum canal para Φ com fator jacobiano** — a feature P4 acima. O insight metodológico mais forte daqui: o \|det J\| deve seguir a disciplina de certificação da casa — calculado-via-jacobian+linalg quando possível (`ComputedVerified`), declarado-pelo-usuário sem verificação ⇒ publicação formal com pendência nomeada (`ConditionalUnchecked` + `JacobianFactorUnverified`), nunca silêncio. Pin canônico: Ex 11.11 (região entre hipérboles → quadrado [1,2]²) e a gaussiana ∬e^{−(x²−y²...)} via polares que reconecta com o resultado N1.

### Bônus I-4. Topologia decide conservatividade: "closed ≠ exact" — refs: cap 12 §12.5–12.6, cap 13.4 (campo ângulo), cap 16.7 (lema de Poincaré)
O campo ângulo é fechado em ℝ²∖{0} mas sua integral ao redor da origem vale 2π≠0 ⇒ não conservativo; o critério exige **estrela-forma** do domínio. Para a engine: quando futuramente houver `is_conervative_test`, a recusa/inconclusão precisa carregar a hipótese topológica como causa tipada (`TopologyNotStarShaped`), pois a verificação de parciais cruzadas IGUAIS é insuficiente — é a mesma lição do I-2 (hipótese-visível-na-recusa) aplicada à derivação.

### Bônus I-5. Teoremas checados numericamente como golden pins — refs: cap 15 §15.4 "Checking the theorem numerically", cap 18 Solutions inteirinho
O próprio livro verifica Green/Gauss por amostragem numérica e publica gabaritos exatos (ch018). Isso valida o padrão da casa: cada teorema implementado ganha pares de pins **(lado-esquerdo-exato, lado-direito-exato, conferência-numérica-rotulada `NumericOrigin`)** tirados de Examples+Solutions — Ex 13.4 (ambos = 1), Ex 15.14 (fluxo 3, 24), Ex 13.11 (45π/2).

---

## 5. Resumo executivo

TOP-5: **P1** gradient/jacobian/hessian → **P2** cross+div/curl → **P3** curvas+integrais de linha → **P4** mudança de variáveis com \|det J\| nas iteradas → **P5** Lagrange simbólico. (P6 teste-da-2ª-derivada é o upgrade mais barato pós-P1 e mereceria entrar junto no sprint 1.)

Top-3 insights metodológicos: **I-3** (jacobiano é a regra de integração que falta, com certificação visível), **I-2** (Fubini/domínio ⇒ hipóteses no status de iteradas), **I-1** (família-de-caminhos ⇒ limites multivariados honestos com pins negativos do cap 4).

*Gerado em pesquisa; artefatos brutos em `evidence/n2_read/`. Próximo passo natural: transformar P1/P2 em issues com os pins do ch018 como acceptance criteria.*