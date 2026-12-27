# Domínio linalg — Guia de Testes

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: ACCEPT retangular (BUG-12) segue decisão humana (L-LIN-RECT).

Guia legível da suíte `linalg` do SymMath: o que cada grupo de testes existe para proteger,
qual entrada exercita e qual resultado é esperado — tudo extraído dos comentários e asserts reais
de `tests/linalg_test.cpp`, com as referências de decisão (`BUG-nn`, `DEC-xx`, cards `MAT-nn`,
`SLD-nn`, `SHC-nnn`, `gr-Fn`) citadas no próprio código.

## O que este domínio protege

O módulo `src/linalg/` implementa **matrizes exatas por valor** (`Matrix`/`Vector` sobre
`Rational`/`Integer`), sistemas lineares e solvers exatos, autovalores até grau alto via
charpoly + Cardano/Ferrari + deflação racional, e programação linear por simplex racional.
A política do arquivo é explícita na abertura: **"TUDO exato — nenhuma tolerância float nesta
fase"**. Os grupos deste guia protegem, portanto:

1. **Aritmetica sem Overflow nem arredondamento**: Bareiss com inteiros arbitrários (> 2^63),
   frações reduzidas sem float (`1/210 EXATO`).
2. **Decisões honestas por status** (M3 das convenções): inconsistência provada (`0 = nonzero`
   emergente da eliminação), singularidade tipada (`status Singular`, nunca devolver a entrada),
   recusas nomeadas para entradas mal-postas (BUG-12 retangular, SHC-097 colisão de binder).
3. **Publicação condicional**: sob parâmetros simbólicos só se publica com `conditions`
   (det ≠ 0) — jamais unicidade incondicional quando há condição (gr-F8, SLD-05, MAT-03/04).
4. **Certificados de LP**: ótimo/infeasible/unbounded sempre com prova ou ausência estruturada
   (`NotSupported`), nunca "valor plausível" (MAT-01/MAT-02).
5. **Ponte Matrix↔Expression sem coerção mágica** (BUG-07: tag de origem no próprio nó).

As tolerâncias usadas nos canais de auditoria decimal vêm todas do harness canônico
(`tol_decimal` = 1e-10, M2); nada de literal solto. Os esperados são calculados à mão, por
SymPy/cálculo independente ou por um segundo algoritmo (M1).

## Tabela das suítes

| Suíte (`SYM_MATH_REGISTER`) | Família | Arquivo | Binário / alvo ctest |
|---|---|---|---|
| `linalg` | `linalg` | `tests/linalg_test.cpp` | `symmath_math_linalg` → `ctest -R math_linalg` |

Registro real no fim do arquivo (R2):

```cpp
SYM_MATH_REGISTER("linalg", "linalg", symmath_suite_linalg)
// CMakeLists.txt: add_test(NAME math_linalg COMMAND symmath_math_linalg linalg)
// falha também se stdout contiver "HA FALHAS;ERRO NAO ESPERADO"
```

O runner escolhe as suítes pelo filtro `argv` (`runner_math_tests.cpp` passa `"linalg"`).
Casos longos são registrados por helpers `register_*_scenarios()` apenas para manter os corpos
≤ 30 linhas (convenção de `tests/CONVENTIONS.md` §1; o gate que a media saiu com a árvore `tools/`).

---

## Fundamentos de matriz (construção, acesso, operações)

### `matriz_por_valor`
**Por quê:** valida o contrato de índice base-1 e imutabilidade funcional — antes da qualquer
álgebra, garante que a representação é legível e não-mutável.

| Entrada | Esperado | Por quê |
|---|---|---|
| `matrix.at(1,1)` em `[[1,2],[3,4]]` | `1` | acesso base 1 bate com as linhas dadas |
| `matrix.at(3,1)` | **lança** (`EXPECT_REJECT`) | coordenada fora do alcance (índice base 1) |
| `try_at(0,0)` | `nullopt` | variante try responde nullopt em vez de lançar |
| `with_entry(1,1,9)` | nova matriz; original intacta | `with_entry` devolve NOVA matriz (imutabilidade) |

### `matriz_operacoes`
**Por quê:** pinam identidade, transpose, matvec e produto interno por valores calculados à mão.

| Entrada | Esperado | Por quê |
|---|---|---|
| `Matrix::identity(3)` células | `I₂₂=1`, `I₁₂=0` | identidade construída célula a célula |
| `transpose([[1,2],[3,4]])[1,2]` | `3` | transpose troca linha por coluna |
| `matvec([[1,2],[3,4]],(1,1))` | `(3,7)` EXATO via `expand` | produto matricial medido à mão |
| `dot((1,1),(1,1))` | `2` | produto interno trivial |
| linhas de comprimentos diferentes | **lança** (`EXPECT_REJECT`) | matriz exige forma retangular consistente |

### `ponte_ast`
**Por quê:** [BUG-07] a matriz vira nó autodescritivo `Matrix(r,c,dados)` — a tag de origem no
próprio nó evita releitura ambígua (ver `gr_f9_ponte_matrix_expression_fixado` abaixo).

- `to_expression(matriz)` → nó `custom_function` com nome `Matrix`; `try_matrix` reversível.
- `try_matrix(X())` → sem valor: expressão comum NÃO é matriz ("sem coerção mágica").

---

## Determinante (Bareiss, frações, simbólico)

### `determinante_pequeno`
GOLDEN heredado do `algebra_old`:

| Entrada | Esperado | Por quê |
|---|---|---|
| `det[[1,2],[3,4]]` | `-2`, `failure == None` | GOLDEN exato |
| `det` da 3×3 `{1..6;7,8,10}` | `-3` | expansão de Laplace confere à mão |
| `det[[1,2],[2,4]]` | `0` PROVADO | linhas dependentes ⇒ det zero |

### `determinante_fracoes_e_bareiss`
**Por quê:** prova que o motor não tem ponto de overflow int64 nem degradação float.

| Entrada | Esperado | Por quê |
|---|---|---|
| `det[[1/2,1/3],[1/5,1/7]]` | `1/210` EXATO | 1/14 − 1/15 à mão; frações permanecem exatas |
| Bareiss com `12345678901234567890 × 7` | `7·huge` exato | coeficiente > 2^63: `Integer` arbitrário |
| det de matriz 2×1 | **lança** (`EXPECT_REJECT`) | determinante exige matriz quadrada |

### Determinante simbólico — ROAD-007 (`determinante_simbolico_*`)
**Por quê:** entradas polynomializáveis viram `CanonPoly` e o det fecha pela mesma verdade aritmética
dos cofatores. Esperado por OUTRO meio duplo: (i) fórmula `ad−bc` escrita à mão; (ii) substituição
exata de racionais conferida contra o Bareiss racional (**dois algoritmos independentes**).

| Grupo | Cobertura |
|---|---|
| `determinante_simbolico_road007` | `det[[a,b],[c,d]] = ad−bc`; `det[[x,1],[0,x]] = x²`; `det[[x,x],[x,x]] = 0` PROVADO |
| `determinante_simbolico_conferencia_bareiss` | det simbólico avaliado em 3 pontos racionais EXATOS == Bareiss da matriz concreta |
| `determinante_simbolico_recusas` | `sqrt(x)` não polynomializável → `NotSupported`; dim 4 acima do teto `kMat03MaxDim=3` → ausência honesta; não-quadrada → reject nomeado |

---

## Sistemas lineares (Gauss/RREF exato, decisão de posto)

### `sistema_unico_3x3`
GOLDEN `algebra_old` S1: `x+y+z=6, x−y=1, y−z=1`. Esperado: `Consistency::Consistent`,
posto 3, solução única **(3,2,1)** EXATA. Protege o caminho Gauss n×n com decisão de posto
(`rank == cols ⇒ unique`).

### `sistemas_fracoes_e_infinito`
| Caso | Esperado | Por quê |
|---|---|---|
| sistema fracionário `[[1/2,1/3],[1/5,1/7]]·x=(1,1)` | `(-40, 63)` EXATO | frações mantidas reduzidas |
| `[[1,1],[2,2]]·x=(3,6)` | Consistent, posto 1, família infinita | linhas dependentes consistentes |
| núcleo publicado | `A·n = 0` EXATO | base do nucleo tem `cols − rank` vetores verificados |
| solução particular | primeira equação vale 3 | satisfabilidade medida, não presumida |

### `sistema_inconsistente`
`[[1,1],[1,1]]·x=(1,2)` → `Consistency::Inconsistent`: **prova** de `0 = nonzero` emergente da
eliminação; `particular` vazia; `consistency_name` → `"inconsistent"` (status diagnosticável).

### `linear_solve_retangular_rejeitado` — BUG-12 (LIN-RECT-UB)
**Por quê:** o comentário no código registra que sistemas m×n com m≠n NÃO podem alcançar o Gauss
racional-exato — `rhs[row]` indexaria fora de bounds (leitura OOB = UB). Correção conservadora:
rejeição estruturada no portão de `linear_solve` (mesmo padrão de `require_square`); a variante
ACCEPT permanece decisão humana em `docs/TODO.md §BUG-12`.

| Entrada | Esperado |
|---|---|
| 2×3 racional + rhs tamanho 2 (o caminho OOB) | **REJEITA** (`EXPECT_REJECT`) |
| 3×2 racional + rhs tamanho 2 | **REJEITA** (mesmo porteiro) |
| controle positivo: quadrado 2×2 | segue Consistent+unique (comportamento inalterado) |

### `row_reduce_e_lu`
- RREF de invertível: 2 pivôs, pivo unitário exato.
- Linha dependente `[2,4;-1,-2]`: zera **sem palpite** → `[1,2;0,0]`.
- LU com pivotamento parcial conclui; `lu_solve` coincide com `linear_solve`; `(x,y)=(8/5,9/5)` EXATO.

### `zero_test_e_arrays`
- `default_zero_test(0)=Zero`, `(7)=NonZero`, `(x)=Unknown` — símbolo é **desconhecido**, não suposição.
- `coefficient_arrays` extrai `x+y−1=0` → array 1×2 com coeficientes (1,1), rhs 1.
- Não-linearidade (`sin(x)=0`) → motivo estruturado (`is_failure`), não silencioso.

---

## Autovalores e polinômio característico

### `polinomio_caracteristico`
GOLDEN: charpoly `[[1,2],[3,4]]` = `x²−5x−2` EXATO (Bareiss + Lagrange); 1×1 → `x−7`;
entrada `sqrt(2)` → resultado **NULO** (`is_null()`, ausência honesta — JAMAIS o polinômio zero).

### Recusas nomeadas — SHC-097 (`shc097_recusas_nomeadas`, `shc097_vizinhos_verdes_e_invariante`)
**Por quê (comentário real):** colisão de binder em `characteristic_polynomial(A; var)` — quando um
token Symbol da matriz carrega o MESMO nome da variável, `det(varI−A)` colapsa `var−var → 0` e a
função publicava literalmente 0 (afirmação-falsa-silenciosa **S1**, medido pré-fix). DEC-04/DEC-10
vetam interpretação silenciosa ⇒ RECUSA-NOMEADA em toda colisão:

| Caso | Esperado |
|---|---|
| charpoly `[[x,1],[0,y]]` com variável `x` | recusa nomeada, JAMAIS publicar 0 |
| colisão simétrica (variável `y` vs símbolo `y`) | recusa nomeada |
| colisão parcial 3×3 (off-diagonal) | recusa nomeada |
| binder aninhado em átomo opaco `sin(x)` | recusa nomeada (traversal tipo gate Q, DEC-51) |
| negativos já pinados (não-quadrada; variável não-Symbol) | seguem rejeitando — guarda nova não engole recusas antigas |
| vizinho SEM colisão `{a,b}; t` | charpoly `t²−(a+b)t+ab` EXATO (golden vivo; controle corrompido DIVERGE) |
| invariante DEC-51 | raízes(charpoly) == autovalores: substituir cada autovalor ZERA exato |

### Autovalores numéricos — `autovalores_irracionais`, `autovalores_racionais_e_gap`
- GOLDEN `[[1,2],[3,4]]`: λ = `(5±√33)/2` EXATOS (trace 5, det −2); multiplicidade algébrica 1
  cada; base geométrica `(2, λ−1)` por construção algébrica.
- `diag(2,5)`: racionais exatos em ordem crescente; autovetor `(1,0)`.
- Bloco Jordan `[[1,1],[0,1]]`: multiplicidade algébrica 2 com espaço próprio REAL dimensão 1.
- **SLD-01 (pin atualizado):** antes `identity(3)` pinava AUSÊNCIA ("grau ≥ 3 gap NotSupported");
  agora charpoly+deflação fecha com prova: λ=1 mult 3, base completa do espaço próprio (dim 3).

### Parede de potências puras — SHC-210 (`shc210_pure_power_walls`, grupos explícitos)
**Por quê (comentário real):** a deflação por "tried-set" empacava em cúbicos residuais cujas raízes
restantes eram cópias de valor já sondado; o retry de completude de multiplicidade
(`src/linalg/eigen.cpp deflate_rationals`) fecha a parede com reuso read-only do probe do solver.
Esperados re-medidos pré-pin contra a lib prístina e verificados independentemente pelo sympy
(doctor WALL-arith: roots `{2:4}`, `{3:5}`). Invariantes preservados: soma das multiplicitades ==
grau; provas de núcleo por raiz.

| Caso | Esperado |
|---|---|
| `identity(4)` | charpoly `(t−1)⁴` publica λ=1 mult 4, espaço próprio R⁴ completo |
| `identity(5)` | `(t−1)⁵` → mult 5, base 5 |
| `diag(2,2,2,2)` | λ=2 mult 4 (sympy `{2:4}`) |
| Bloco Jordan J₄(2) | mult algébrica 4, espaço geométrico REAL dimensão 1 (sem fabricar base zero-padded) |
| controles `diag(1,1,2)/(2,2,2)/(1,1,1,2)/(2,2,2,3)` + nilpotente t³ | espectros publicados inchangados pelo fix (byte-identical pré/pós) |

### Grau ≥ 3 — SLD-01 (`sld01_*`, registro em `register_sld01_scenarios`)
Companion matricial de polinômio mônico gerador (`monic_companion`): `det(tI−C)` reproduz o polinômio.

| Grupo | Caso | Esperado |
|---|---|---|
| `sld01_cubico_split_racional` | companion de `(t−1)(t−2)(t−3)` | 3 autovalores {1,2,3} ordenados; det=6 = produto das raízes; Σraízes = trace = 6 |
| `sld01_jordan_defeituoso` | bloco Jordan 3×3 | λ=1 mult 3, espaço dim 1 (defeituosa — sem preenchimento) |
| `sld01_bloco_simetrico_mix` | `[[3,1],[1,3]] ⊕ diag(5)` | espectro {2,4,5}, UMA base por autoespaço (medido: (−1,1,0)/(1,1,0)/(0,0,1) — racionais EXATOS, sem normalização/unitário) |
| `sld01_radical_residuo_quadratico` | charpoly `(t²−2)(t−1)` | λ=1 com base provada; radicais com base VAZIA (ausência geométrica honesta); árvores idênticas às do caminho 2×2 vigente (cross-check) |
| `sld01_bicuadratica_e_multiplicidade` | `(t²−2)(t²−3)` e `(t²−2)²` | 4 raízes simples / duplicadas certificadas por divisão exata pelo polinômio mínimo (teste por derivadas NÃO seria sound com átomos opacos) |
| `sld01_ferrari_quartico_real` | `t⁴−9t²−6t−1` (resolvente 9=3²) | 4 raízes reais radicales por Ferrari; Σraízes = trace = 0 (<1e-10) |
| `sld01_ausencias_honestas` | `t³−t−1` irredutível; `t⁵−t−1`; entradas compostas; aproximado NS-05 | todas `NotSupported` — Abel-Ruffini/gap SLD-03, STURM gap formal, ilha numérica fora do caminho exato |

Verificação independente em todos: canal (i) residual `A·v−λ·v ≡ 0` por `expand` EXATO quando
polinomial; canal (ii) avaliação decimal sob atribuição racional < `tol_decimal`.

---

## Autovalores paramétricos — MAT-05 (`register_mat05_scenarios`)

Dupla verificação por autovetor publicado (helper `check_eigen_claim`): **(i)** residual EXATO por
`expand` quando polinomial; **(ii)** `|A·v−λ·v| < tol_decimal` em atribuição racional. O avaliador
float é PRIVADO do teste (gap declarado: o core não tem avaliador público).

| Grupo | Entrada | Esperado |
|---|---|---|
| `autovalores_parametricos_diag` | `diag(a,b)` | λ=a,b com bases (1,0)/(0,1) (antes: ausência); `diag(a,a)` raiz dupla com plano próprio dim 2 |
| `autovalores_parametricos_triangulares` | `[[a,3],[0,b]]` | charpoly fatorada `(t−a)(t−b)`; autovetor `(3, b−a)` clássico |
| `autovalores_parametric_tri_inferior` | `[[a,0],[c,b]]` | espelho: `(a−b, c)`; bloco `[[a,4],[0,a]]` mult 2, espaço dim 1 |
| `autovalores_parametricos_gerais` | `[[a,b],[c,d]]` | Bhaskara PROVADO; CROSS-GOLDEN: (1,2,3,4) reproduz `(5±√33)/2` pinned |
| `autovalores_parametric_slot_unico` | `[[1,t],[3,4]]` | disc `9+12t`; t=1 dá `(5±√21)/2` |
| `autovalores_parametricos_gaps` | grau 3 paramétrico; composta `x+y`; aproximado | ausência honesta `NotSupported` (Cardano/STURM fora do escopo MAT-05) |

---

## Inversão paramétrica e ConditionallyInvertible — MAT-03 (DEC-05 fase 2)

Canal (i): a `condition` carrega o PREDICADO det≠0 correto — conteúdo verificado
(`EvNotEqual(det,0)` com det igual ao esperado por `expand`), não só o status. Canal (ii):
atribuições racionais com det≠0 fecham `A·A⁻¹ = I` EXATO em Racional (tolerância zero).

| Grupo | Cobertura |
|---|---|
| `mat03_condicional_triangular` | `[[a,1],[0,b]]` → ConditionallyInvertible com Nonzero(a·b); instâncias a=2,b=3 e a=1,b=−7 exatas |
| `mat03_geral_2x2` | Nonzero(ad−bc); (1,2,3,4) reproduz o round-trip do pin racional [[1,2],[3,4]]; (2,−1,3,5) det=13 |
| `mat03_tres_por_tres` | Nonzero(6a+b) via cofatores sinal/confere; duas instâncias exatas |
| `mat03_singular_parametrico_regressao` | det≡0 como polinômio ⇒ PROVA de Singular (nunca Invertible); regressão: `[[1,2],[3,4]]` segue Invertible puro, sem conditions |
| `mat03_gaps_honestos` | entrada composta Add; aproximado NS-05; n=4 paramétrico acima de `kMat03MaxDim=3` — tudo NotSupported, nada fabricado |

---

## Sistemas lineares paramétricos — SLD-05 (+ fronteira MAT-04)

Provas por DOIS canais: (i) `A·x−b ≡ 0` como função racional via oracle canônico compartilhado
(`canon_rat_functions_equal`, include justificado por A3: pins da camada canônica); (ii) cross-check
— atribuir racionais deve reproduzir o que a ELIMINAÇÃO RACIONAL vigente calcula (< `tol_decimal`).
**O caminho paramétrico nunca decide contra o racional.**

| Grupo | Cobertura principal |
|---|---|
| `sld05_audit_trigger` | caso promovido da auditoria `[[a,1],[0,b]]·x=(1,2)`: era ausência NotSupported; fecha Consistent posto 2 com Nonzero(a·b); a=2,b=4 ⇒ (1/4, 1/2) |
| `sld05_geral_2x2` | Cramer geral `[[m,n],[p,q]]·x=(e,f)` condicional; recupera o pin racional (8/5, 9/5) por instanciação |
| `sld05_tres_por_tres` | 3×3 assimétrico, mesmo det Nonzero(6a+b) pinado por MAT-03; a=1,b=2 ⇒ (23/8, 25/8, −5/8) |
| `sld05_row_reduce_parametrico` | row_reduce `[[a,1],[0,b]]` com condição `And(Nonzero(a),Nonzero(b))` (todo pivô simbólico carrega hipótese); corpo fracionário `[[a,1],[1,b]]` com 2 pivôs condicionados; composta Add segue gap |
| `sld05_ausencias_adversariais` | **[MAT-04]** composta (x+y) AGORA resolve em Q(x,y,b); n=4 diagonal resolve (eliminação O(n³) com budget 65536 esgota em ausência — o teto kMat03MaxDim protegia só o custo combinatorio de Cramer/MAT-03); família singular `[[a,a],[a,a]]·x=(1,2)` fecha INCONSISTENTE PROVADA (linha2−linha1 = 0=−1, sem divisão, independente de valores — conservadorismo documentado: sob Nonzero(a) por construção, mas vale unconditionalmente); sobre-determinado paramétrico → ausência; LU triangular Doolittle condicional (L₁₀=0/a, U não-reduzida — NÃO é bug de canonicalização: o oracle prova L·U ≡ A); regressão SLD-05: caminho racional puro mantém unicidade pura sem condições |

### FAMÍLIA publicada e LU cheia — MAT-04 (`mat04_*`)

| Grupo | Cobertura |
|---|---|
| `mat04_familia_publicada` | GOLDEN M1: `[[a,a],[a,a]]·x=(2a,2a)` sob a≠0 vira FAMÍLIA provada (rank 1 + base do núcleo); a=2 reproduz particular (2,0) e núcleo (−1,1) à mão |
| `mat04_lu_cheia_condicional` | GOLDEN M2: LU cheia `[[a,1],[1,b]]` (L₁₀=1/a≠0!) condicional com 2 fatos Nonzero dos pivôs; L·U ≡ A reconstruído À MÃO via oracle EXATO |
| `mat04_adversariais_ausentes` | M3: `[[0,p],[p,0]]` exige troca de linhas ⇒ ordem entre símbolos indecidível; heurística disfarçada de prova é proibida ⇒ NotSupported; M4: rhs aproximado NS-05 permanece ausente |

---

## Programação linear — LP simplex racional (MAT-01/MAT-02)

Política geral: resposta sonora em Ótimo/Infeasible/Unbounded **com certificado**; ausência
estruturada (`Unknown` + `FailureKind::NotSupported`) quando a decisão exigiria informação que não
existe (sinal de parâmetro, pivô indecidível). Malformado (D8/D17) LANÇA via `EXPECT_REJECT`.

### Trio clássico — `lp_optimal_infeasible_unbounded`
| Problema (calculado à mão) | Esperado |
|---|---|
| min x+y s.a. x+y≥2, x≤5 | Optimal objetivo **2**; vértice viável, nn, saturando x+y=2 (aritmetica canônica `Rational`) |
| x≥2 e x≤1 | **Infeasible** provado pela fase 1 |
| min −x s.a. x≥1 | **Unbounded** detectado pela coluna melhorante; status name → `"unbounded"` |

### Variáveis limitadas — MAT-01 (substituição padrão de bounded variable)
Cada golden traz o CÁLCULO À MÃO no comentário:

| Grupo | Caso | Resultado esperado |
|---|---|---|
| `lp_mat01_lower_bound_negativo` | GOLDEN A1: min x+y s.a. x+2y≥3, x≥−5 | ótimo (−5,4) EXATO, custo −1; viabilidade e saturação medidas em `Rational` |
| `lp_mat01_ub_ativa_dupla_restricao` | A2 adversarial: min x+y s.a. x+y≥4 ∧ x≤3 | (3,1) custo 4 — DUPLA restrição ativa num vértice |
| `lp_mat01_degenerado_e_fixada_inviavel` | B2 degenerado: max x+y s.a. x+y≤4, x≤2, y≤2; B1: x==5 vs x≤3 | (2,2) custo −4 (TRÊS ativas em 2D; empate resolvido por **Bland**, terminância garantida); B1 Infeasible pela fase 1 (variável fixada lb==ub) |
| `lp_mat01_variaes_livres_split` | C1: `assume_nonnegative=false`, min −x s.a. x≤5 | split p−q: x=5, custo −5 |
| `lp_mat01_ray_do_split_e_mix` | C2: min x livre sem restrição → Unbounded pelo ray do split; C3: shift [−5,2]+livre → (2,2), custo −4 | ambos certificados |
| `lp_mat01_ausencias_honestas` | bound simbólico; matriz com símbolo (MAT-02 fora) | `Unknown` + `NotSupported` — nunca valor plausível |
| `lp_mat01_limites_malformados` | índice fora do alcance; lb>ub; visão mesclada contraditória (x≥2 num entry, x≤1 noutro) | todos REJEITAM (`EXPECT_REJECT`, política D8/D17) |
| `lp_mat01_limites_sem_restricoes` | D6 determinismo: entries duplicados — ÚLTIMO VENCE (documentado) | x≥2 sobrevivente → ótimo 2 |

### LP paramétrico com custo simbólico — MAT-02 (rowspace/farkas)
O custo monomial precisa ter vetor direcional no rowspace das IGUALDADES forcadas (constância
provada); desigualdade não entra no rowspace.

| Grupo | Caso | Esperado |
|---|---|---|
| `lp_mat02_parametric_equalidade` | P1: min a·x+a·y s.a. x+y==3 | objetivo EXATO **3a** (constância: 'a' tem direção (1,1)=linha da igualdade, λ=1); avaliação independente a:=2 ⇒ 6 |
| `lp_mat02_linhas_forcadas_e_mista` | P2: bounds fixas x==4,y==5 | único ponto viável, objetivo 4a+5b; P3: (a+1)x + a·y força 7a+2 (dupla contagem λ·b == δ interna) |
| `lp_mat02_ausencias_indecidiveis` | A1: min a·x sem fixação (sinal de 'a' decide o ótimo); A2: só desigualdades; A3: símbolo em restrição (pivô indecidível, fronteira R1); A4: 1/d não polynomializável | todos `NotSupported` — ausência honesta, nunca palpite |
| `lp_mat02_inviabilidade_com_certificado` | P4: x+y≥2 ∧ x+y≤1 com custo simbólico | Infeasible provado pela fase 1 sozinho (não depende do custo) |
| `lp_mat02_chave_ambigua_rejeitada` | A5 repro de revisor: min x·y s.a. x==3 (y livre ⇒ 3y não limitado inferior); A5b: monômio a² | `NotSupported` estruturado — chave ambígua (parâmetro-vs-variável) nunca publica Optimal; publicar seria FALSO |

---

## Solver simbólico dentro do binário linalg (registro `register_solver_gr_scenarios`)

O arquivo também exercita a validação das raízes do solver simbólico: substituição estrutural
privada + `expand()` canônico (`root_satisfies` — a raiz PROVA é `p(r) == 0` exatamente, "sem
float, sem tolerancia"; o header explica que o core ainda não tinha substitute real, gap da missão).

| Grupo | Cobertura |
|---|---|
| `solver_linear_e_quadraticas` | 2x+6=0 → uma solução; x−5=0 → 5; x²−1=0 → {−1,1} determinístico ascendente; cada solução SATISFAZ a equação (substitute+expand) |
| `solver_goldens_algebra_old` | tabela de goldens portados: 3x−9→{3}; −4x+12→{3}; x²−5x+6→{2,3}; x²+2x+1→{−1} dupla; x³−6x²+11x−6→{1,2,3}; x³+x²−4x−4→{−2,−1,2} |
| `solver_raizes_simbolicas_e_complexas` | x²−2 → sqrt(2) como forma canônica (ALG-03; antes pinava (1/2)·sqrt(8)); x²+1 → par complexo ±i com slot im REAL (gr-X01); domínio Real → `proven_empty` (análise FECHADA) |
| `solver_graus_superiores_e_gaps` | x⁵−1 → enumeração formal root_of(p,0..4) COMPLETA (RootObjects, frente-C); x³−x−1 sem raízes racionais → 3 RootOf coerentes; interseção x²−1=0 ∧ x−1=0 → {1} |
| `solver_sistemas_lineares_mult` | sistema 3×3 (3,2,1) numa ligação múltipla; 0=2 emergente → `proven_empty` legítimo; **paramétrico a·x+b=0 fecha Completa com raiz −b/a + Nonzero(a)** (PIN ATUALIZADO: era NotSupported; DEC-09=A, SOLV-002); equação sem `cond_equal` → InvalidArgument |
| `projecoes_solve_values_instance_reduce` | `solve_values` projeta {−1,1}; `find_instance` devolve TESTEMUNHA que satisfaz; `reduce_equations` devolve disjunção completa (FnKind::EvOr) |
| `gr_f8_unicidade_so_com_calculo` | entrada SIMBÓLICA quadrada fecha CONDICIONALMENTE (det=X·Y−2≠0 desde SLD-05, antes: ausência); sob condição publicada `unique()==false` — unicidade incondicional PROIBIDA; inconsistente fecha o problema mas sem solução única; identity(3) alega unicidade COM cálculo |
| `gr_f8_solucao_zera_equacao_via_substitute` | pipeline Solve→Replacement→substitute PÚBLICO nas duas pontas: testemunha zera a equação original via expand EXATO |
| `gr_f9_ponte_matrix_expression_fixado` | contratos pós-BUG-07: `{{1},{−1}}` nu NÃO é relido como matriz 2×1; `try_matrix_report` recusa com motivo NOMEADO (`list_without_matrix_origin_tag`, `matrix_tag_payload_malformed`, `expression_not_a_list`); 0×0 legítimo sobrevive à ponte (dimensões preservadas); `with_entry` não muta o original |

---

## Fold canônico de matmul — ROAD-002/SYM-005

Esperado construído INDEPENDENTEMENTE por definição (A·I = A; produtos diagonais célula a célula;
colunas nulas ⇒ 0); 100% racional EXATO. Nota MAT-NOTA: o matmul não se auto-verifica — o oráculo
é aritmética separada + controles discriminantes.

| Grupo | Casos R1–R8 |
|---|---|
| `matmul_fold_simbolicos_road002` | R1/R2: A·I preserva entradas simbólicas colapsadas (sem `add(x*1,y*0)`); R3: I·A também; R4: (x+y)·1 permanece a entrada |
| `matmul_fold_zero_diagonal_road002` | R5: coluna nula ⇒ tudo 0 EXATO; R6: diagonal×diagonal = produto escalar por célula; R7: fora da diagonal colapsa; R8: racional·I mantém racionais exatos (sem AST solta) |

---

## Aritmética matricial pública e comutador — DEC-48 censo #1 (`register_dec48_arith_scenarios`)

**Por quê (comentário real):** aritmética aditiva/escalar pública + comutador com esperados
INDEPENDENTES [exact], calculados à mão (relatório `evidence/exec-linalg-arith/REPORT.md`); nunca
derivados da saída do código. Controles discriminantes por caso: uma publicação errada fica vermelha.

| Grupo | Cobertura |
|---|---|
| `dec48_soma_sub_exatos` | A+B e A−B EXATOS (esperado a mão); controle: soma ≠ lhs; comutatividade; operandos intactos (imutabilidade) |
| `dec48_fold_e_escalar` | fold definicional ROAD-002 (x+0→x; 0+0 permanece number(0)); avaliação em x=3,y=4; 3·A EXATO; escalar ZERO anula matriz simbólica; escalar UM preserva estrutura |
| `dec48_negacao_e_escalar_simbolico` | −A EXATO; −−A = A (controle: negação única sem inversão ficaria vermelha); k·diag(x,y) avaliado = diag(9,12) |
| `dec48_commutator_par_medido` | par AB≠BA MEDIDO ((AB)₁₂=1 vs (BA)₁₂=4); [A,B]=[[-3,-3],[0,3]] a mão; tr([A,B])=0 (segundo oráculo); [B,A]=−[A,B] |
| `dec48_commutator_simbolico` | [A,B] com A=diag(x,y), B=[[0,1],[1,0]]: controle discriminante (1,2)≠0; dois pontos independentes (x=5,y=2) e (x=1,y=4) anti-ponto-fixo |
| `dec48_recusas_nomeadas` | formas incompatíveis RECUSAM (2×3+3×2; comutador exige lado quadrado; ordens quadradas diferentes; escalar ausente nunca publica nulo calado) |
| `dec48_bordas` | 1×1 (5+7=12; comutador 1×1 = [[0]]); 1×N escala; 0×0⊕0×0 = 0×0 (forma definida, não ausência colapsada); 0×0 vs 2×2 RECUSA |

---

## Resumo operacional

- Execução: `ctest --test-dir build -R math_linalg` (ou o binário direto
  `symmath_math_linalg linalg`); resumo impresso via `report("linalg valida")`.
- Nenhuma tolerância solta no corpo: tudo por igualdade estrutural exata (Racional/Integer) ou
  `tol_decimal` do harness nos canais de auditoria decimal.
- Recusa/ausência sempre AFIRMADA (M3): `EXPECT_REJECT` para malformado; `failure`/status
  explícito para gap; condição publicada antes de qualquer afirmação de unicidade/inversibilidade.
- Oráculos externos usados como "outro meio" (M1): SymPy/sympy roots nos cards SHC, aritmética à
  mão documentada nos comentários de cada golden, segundo algoritmo (Bareiss × cofator, Cramer ×
  eliminação, oracle `canon_rat_functions_equal` para funções racionais).