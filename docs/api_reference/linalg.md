# linalg/ — matrizes como valores imutáveis, sistemas lineares, espectro, LP exato

Fontes: `linalg/{matrix,solve,eigen,linear_programming}.hpp`.
Decisões contra os silêncios da Wolfram documentados no topo de matrix.hpp: retangularidade verificada
NA CONSTRUÇÃO; índice 1-BASE (coerente com core/index.hpp); dimensão incompatível é entrada inválida
→ reject(), nunca resultado silencioso; imutabilidade C1 (`with_entry/block/transpose` devolvem novos).

## matrix (`linalg/matrix.hpp`)

- `using Vector = std::vector<Expression>` (linha é sequência ordenada; coluna não é tipo separado —
  confundi-las é a ambiguidade que o módulo evita).
- Construtores estáticos: `from_rows(rows)` (linhas devem ter MESMO comprimento — matriz irregular é
  erro de chamada), `from_function(rows, cols, build)` (função pura chamada linha a linha em ordem
  determinística, sem efeito colateral por elemento como Table), `identity(n)`, `diagonal(entries)`.
- `rows()/cols()/empty()`; `rows_data()` expõe o storage.
- `at(r,c)` → Expression: coordenada fora do alcance é ENTRADA INVÁLIDA (reject) — ausência estruturada
  é coisa de RETORNO de extração, não de coordenada inexistente. `try_at(r,c)` → optional é a variante
  defensiva para dados de fora.
- `with_entry(r,c,v)`, `block(Index rows, Index cols)`, `transpose()` → valores novos (imutáveis).

### Ponte AST [BUG-07]

- `to_expression(matrix)`: nó AUTODESCRITIVO `Matrix(r, c, list(list(...)))` — Fn com identidade
  "Matrix" carrega as dimensões; a forma 0×0 legítima sobrevive à travessia sem colapsar em ausência
  (ausência ≠ neutro mágico). A tag impede List-aninhada de OUTRO módulo (ex.: soluções `{{1},{−1}}`
  de solver, estruturalmente idênticas a uma matriz) ser relida como matriz por forma.
- `try_matrix(e)` → optional: nullo quando a árvore não for esse nó com payload válido (ausência
  estruturada, nunca trap). Leitura LEGADA de List-sem-tag foi ELIMINADA (interpretação sob hipótese
  não declarada era escolha calada).
- `try_matrix_report(e)` → `MatrixReadReport{matrix?, failure, reason}`: literais nomeados
  `"list_without_matrix_origin_tag"` (List sem tag — ambígua), `"expression_not_a_list"`,
  `"matrix_tag_payload_malformed"` (nó Matrix com aridade/dimensões/payload inválido). Em sucesso
  failure==None e reason==nullptr.

### Operações

| Função | Semântica | Recusa |
|---|---|---|
| `matmul(A,B)` / `matvec(A,v)` / `dot(u,v)` / `trace(A)` | produto/matriz-vetor/produto interno/trato | dimensões incompatíveis → reject(); fold ROAD-002: racionais zero desaparecem definicionalmente, racionais puros combinam EXATOS via canon_rat; entradas simbólicas ficam como nós de composição SEM canonicalizar (equivalência exige expand+equivalent a jusante — MAT-NOTA) |
| `matrix_power(A, n)` | exponenciação binária; n<0 usa inverse() EXATO | não invertível ⇒ entrada inválida, nunca plausível |
| `matrix_add/sub` [DEC-48] | exigem rows E cols IDÊNTICAS; 0×0+0×0 definida; divergência → reject("exige dimensoes identicas (nao ha broadcast implicito)") — jamais broadcast/padding | política D-INDEX: nenhuma coordenada posicional nova na assinatura |
| `matrix_scale(scalar, A)` | escalar qualquer Expression (símbolo livre ok); racional 0 anula tudo para number(0); 1 preserva estruturalmente | zero NÃO-racional não é detectável (ausência honesta) |
| `matrix_negate(A)` | célula a célula | — |
| `commutator(A,B)` | `[A,B]=AB−BA`; ambos lados QUADRADOS de mesma ordem (divergência → reject); composto sobre matmul pinado; resultado NÃO simplificado nem expandido | probe real: `[S,S]` publica composições não-colapsadas (`x·x+1 − (x·x+1)`) — comportamento esperado pela política de composição |

Saídas reais: `A+B` → `Matrix(2,2,list(list(6,8),list(10,12)))`; `A·I = A` célula a célula (sem
`add(x*1,y*0)`); I³ colapsa para o racional 1; `trace([[x,2],[3,y]])` = `add(x,y)`;
`dot([x,y],[2,3])` = `add(mul(x,2),mul(y,3))`; bloco/índice base 1 (`m.at(1,1)=x`, `try_at(9,9)=nulo`).

## solve (`linalg/solve.hpp`) — particular + núcleo, teste de zero INJETÁVEL

Escolher pivô é indecidível em geral para símbolos ⇒ `ZeroKind {Zero, NonZero, Unknown}` tem terceiro
valor e o resultado carrega CONDIÇÕES (pivô≠0), no espírito de cancel_with_domain. Sem StopReason
(sem motor de regras não há "parou por falta de regras").

- `default_zero_test(e)`: literais decidem; símbolo recorre a equivalent() e devolve Unknown quando
  não prova. Injetável via `LinalgOptions{zero_test, limits}`.
- `Consistency {Consistent, Inconsistent, Unknown}` (+ name): DOIS eixos independentes em vez da tabela
  mista da Wolfram.
- `LinearSolution{particular (vazio se Inconsistent), null_space[] (base do núcleo: cols−rank vetores),
  rank, consistency, conditions, failure}`; **`unique()`** só alega com cálculo: failure==None ∧
  Consistent ∧ núcleo vazio — um default (NotSupported/Unknown) jamais afirma solução única.
- `lu_factor(A[, options])` → `LUFactors{lower, upper, permutation(1-based), conditions, failure}`;
  `lu_solve(factors, rhs)` resolve vários lados direitos com o valor que viaja.
- `row_reduce(A[, options])` → `RowReduceResult{rref, pivot_columns[], conditions, failure}`.
- `coefficient_arrays(eqs, unknowns)` → `LinearSystem{a, b, failure}`: ponte solver→linalg; NÃO-linearidade
  é motivo estruturado (saída real: `xy+1` → `<null>` + invalid-argument).
- `inverse(A[, options])` → `InverseResult{value, conditions, status, failure}` com `MatrixStatus
  {Invertible, ConditionallyInvertible, Singular, Unknown}` (+ name): matriz singular EXATA é PROVA
  (status Singular com motivo, nunca "devolve a entrada"); paramétrica entra como premissa pública
  det≠0 (MAT-03, status ConditionallyInvertible + conditions `!=(...)≠0`).
- `determinant(A[, options])` → `DetResult{value?, failure}`: Bareiss para entradas inteiras/racionais
  (sem frações intermediárias, exato — funciona em qualquer dimensão); [ROAD-007] entradas SYMBOLICAS
  polynomializáveis fecham por cofatores canônicos sobre CanonPoly ATÉ DIM 3 (teto declarado); sin(x)
  entra como átomo OPACO (sound: det é identidade polinomial nas entradas); fora do domínio mantém
  NotSupported honesto. Saídas reais: det numérica 2×2 = 5; simétrica 2×2 paramétrica = `add(pow(x,2),-1)`;
  det(I₄) = 1.

Saída real do sistema: `[[2,1],[1,3]]·x=[5,10]` → rank=2 unica=sim consist=consistent particular=`1 3`;
paramétrico `[[x,1],[1,x]]·[1,0]` → consistent com cond `!=(pow(x,2)−1, 0)`; LU: L=[[1,0],[1/2,1]],
U=[[2,1],[0,5/2]], resolve `1 3`; row_reduce de [[1,2],[2,4]] → 1 pivô, rref `list(list(1,2),list(0,0))`.

## eigen (`linalg/eigen.hpp`) — autovalores exatos COM base do autoespaço

Contra a Wolfram (Eigenvectors preenche com vetores NULOS quando faltam): nada de preenchimento —
cada par traz `algebraic_multiplicity` e a base geométrica REAL (`eigenspace_basis` pode ser vazia:
ausência geométrica, não zero plausível).

- `Eigenpair{value, algebraic_multiplicity, eigenspace_basis}`; `EigenResult{pairs[], failure}`.
- `eigensystem(A[, closed_form=RootObjects])`: raízes do polinômio característico via charpoly +
  Cardano (grau ≤ 2) ou RootOf tipado k=0..deg−1 (grau ≥ 3, reaproveitando o núcleo), desempate
  determinístico por structural_order. Ausência nomeada fora do alcance. Probe real: diag(2,3) →
  2 pares com base unitária cada. Tour: matriciz simétrica [[2,1],[1,2]] → valores 1 e 3 mult=1;
  rotação 90° → `0+1i 0-1i` EXATOS (±i em ClosedForm default).
- `characteristic_polynomial(A, var)`: det(x·I−A) como ÁRVORE — coeficientes racionais exatos quando
  a matriz é racional (Bareiss/canon_rat); entradas simbólicas permanecem composição (equivalência a
  jusante). Saída real: charpoly de [[2,1],[1,2]] = `mul(add(-1,lambda),add(-3,lambda))`.
- Faces REPL (`ui/docs/grammar.md`, §[REPL-COV]): `eigenvalues(A)` (um valor por par,
  multiplicidade via repetição), `eigenvectors(A)` (primeira base de cada par; base vazia ⇒
  recusa nomeada), `charpoly(A, x)`.

## linear_programming (`linalg/linear_programming.hpp`) — simplex RACIONAL EXATO

Exata por isso mora em linalg/ (dados racionais + simplex racional = resposta exata).

- `ConstraintSense {AtLeast, Equal, AtMost}` (+ name — enum em vez dos códigos 1/0/−1).
- `VariableBounds{variable_index(1-based), lower?(nulo=sem limite), upper?}`;
  `LinearProgram{cost, constraints(Matrix), rhs, senses[], bounds[], assume_nonnegative=true}` — o
  limite padrão x≥0 fica EXPLÍCITO no tipo, não implícito na função.
- `LpStatus {Optimal, Infeasible, Unbounded, Unknown}` (+ name): distingue em vez de devolver valor mudo.
- `linear_programming(program[, options])` → `LpResult{solution[], objective, status, failure}`.
  Convenção: minimiza `cost·x` (maximizar = negar o custo).

Saídas reais: max 3x+2y s.t. x+y≤4, x≤3, y≤2 (custo negativo) → `obj=-11 sol=3 1 optimal`;
prog 1-var sem restrições com `assume_nonnegative=false` e custo −1 → `unbounded`.
- Faces REPL: `lp_minimize(custo, A, b, sentidos)` / `lp_maximize(...)` (sentidos como
  símbolos `at_least`/`equal`/`at_most`; devolve `list(solução, objetivo)`).

## Notas do auditor

1. `inverse` de matriz singular reportada `status=Singular` com `failure=None` (saída real do tour) —
   a SINGULARIDADE É PROVA, não falha do canal; FailureKind continua reservado a incapacity/recusa.
   Contra-intuitivo até习惯uar; documentado no header mas fácil de ler errado.
2. `commutator`/aritmética DEC-48 entrega COMPOSIÇÃO estrutural sem canonicalização — `[A,A]` não sai
   zero, `matrix_add` não funde termos. É política explícita (MAT-NOTA), mas o usuário precisa saber
   rodar `expand+equivalent` a jusante para igualdade.
3. `determinant` tem DOIS domínios com tetos diferentes (Q-aritmética: qualquer dimensão via Bareiss;
   simbólica: cofatores até dim 3). O Result não declara qual caminho rodou — só o failure denuncia.
4. `Matrix::at` lança (reject) enquanto extrações de partes em algebra devolvem nulo — a distinção
   "coordenada inexistente vs resultado de extração" é real mas sutil; `try_at` existe precisamente
   para dados externos.