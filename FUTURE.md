# FUTURE — não-equivalências SymPy → SymMath

Casos lidos nos testes do SymPy (master `1526a2d`) que **não são equivalentes**
no motor SymMath: ou o comportamento diverge por decisão de contrato, ou a
capacidade ainda não existe. Não viram pin verde em `tests/sympy_parity_test.cpp`
— quando implementados, o caso sai daqui e vira análogo.

Inventário completo e progresso: `docs/sympy_parity_tracker.md`.

## 1. Limites two-sided em polo ímpar — `oo`/`zoo` vs `DoesNotExist`

- SymPy (`sympy/series/tests/test_limits.py::test_basic1`):
  `limit(1/x, x, 0, dir="+-") is zoo`; `limit(1/(x-1), x, 1)` sem direção
  devolve `oo`.
- SymMath: `lim(1/x, x, 0)` → `DoesNotExist` (sem valor).
- Natureza: `CONTRACT_DEFECT` parcial / capacidade. O motor tem
  `complex_infinity()` e distingue laterais (`FromAbove`/`FromBelow`); falta
  a classificação two-sided de polo ímpar como infinito complexo.
  **Futuro:** `limit(1/x, x, 0)` two-sided → `complex_infinity()`.

## 2. `simplify` não junta frações sozinho — `together` é explícito

- SymPy (`test_simplify_expr`): `simplify(1/x + 1/y) == (x + y)/(x*y)`.
- SymMath: `simplify(1/x+1/y)` permanece `x^(-1) + y^(-1)`; só `together`
  produz a forma única.
- Natureza: `BUG` de cobertura de candidato (ou decisão de forma). Investigar
  por que `rational_canonical_transform` não propõe a forma conjunta e, se for
  decisão, documentá-la como contrato (simplify ≠ together).

## 3. Cancelamento `(x²−1)/(x−1)` sem hipótese

- SymPy: `simplify((x**2-1)/(x-1)) == x + 1`.
- SymMath: permanece `(x²−1)·(x−1)^(−1)`; `cancel` exige cobertura de
  denominadores (guarda S05).
- Natureza: `CAPABILITY_GAP` de contrato — cancelamento sob hipótese
  `nonzero(x−1)` gerada como condição (precedente: política `Always` de
  limites). **Futuro:** `simplify` com condições geradas para cancelamento
  racional seguro.

## 4. Ramo logarítmico de quadrática com discriminante positivo

- SymPy: `integrate(1/(x**2+3*x+1), x)` fecha em forma logarítmica com `√5`.
- SymMath: `no_verified_primitive` — `piece_antiderivative` só cobre o ramo
  `arctan` (discriminante `4AC−B² > 0`); o ramo log (G&R 2.103-4) é gap
  declarado em `src/calculus/integ_detail.cpp`.
- Natureza: `CAPABILITY_GAP`. **Futuro:** ramo log de quadrática com
  discriminante negativo em `disc4` (raízes reais distintas), provado pelo
  oráculo de derivação.

## 5. Limites de funções especiais (`gamma`, `AccumBounds`)

- SymPy: `limit(gamma(1/x + 3), x, oo) == 2`; `limit(tan(x), x, oo)` →
  `AccumBounds(-oo, oo)` (intervalo de acumulação).
- SymMath: limites de `gamma` não implementados; limites oscilatórios
  devolvem apenas `Bounded`, sem intervalo.
- Natureza: `CAPABILITY_GAP`. **Futuro:** cauda de `gamma` (assintótica de
  Stirling) e `AccumBounds` como valor de `LimitResult`.

## 6. Construtores de números decimais — política exata-only

- SymPy (`test_numbers.py`): `Rational('3/4')`, `Rational('.76').limit_denominator(4)`,
  `Float` com precisão arbitrária.
- SymMath: `Rational` é exata (Integer arbitrário); não há tipo `Float`
  nem parsing decimal com teto de denominador.
- Natureza: `ARCHITECTURAL_DECISION` (exatidão por construção). Não é gap:
  o análogo seria `Rational` de string `"3/4"` — avaliar se entra como
  fábrica de conveniência.

## 7. Objetos não-avaliados vs resultado tipado

- SymPy: `Integral(0, x) != 0` — o objeto `Integral` unevaluated existe
  como valor de primeira classe.
- SymMath: `integrate` devolve `IntegrationResult` tipado
  (`Closed`/`Unresolved`/`Divergent`...), nunca um nó de integral pendente.
- Natureza: `ARCHITECTURAL_DECISION`. Não portar; o canal de recusa
  nomeada substitui o objeto unevaluated.

## 8. `solve_linear` e grade de assumptions de símbolos

- SymPy: `solve_linear` devolve pares `(var, valor)` para formas lineares
  em várias incógnitas; `Symbol(x, complex=True, real=False)` infere
  `is_imaginary is None`, etc.
- SymMath: `solve` cobre lineares, mas sem a API de pares; `Assumptions`
  é lista de predicados sem o reticulado de inferência real/complexo/
  imaginário do SymPy.
- Natureza: `CAPABILITY_GAP` de conveniência + grade de assumptions.
  **Futuro:** inferência `real ⇒ complex` etc. em `Assumptions`.

## 9. Integrais multivariadas e `Poly`

- SymPy: `integrate(Poly(x + x**2*y + y**3, x, y), x)` devolve `Poly`
  com `gens` preservadas; integrais iteradas com limites simbólicos.
- SymMath: `integrate_iterated` existe, mas sem representação `Poly`
  como valor de retorno.
- Natureza: `CAPABILITY_GAP` parcial. **Futuro:** avaliar se o análogo
  precisa de tipo `Poly` ou se `Expression` basta.

## 10. Diferenças de contrato (não são gaps)

- `solve(sin(x)==0)`: SymPy devolve `[0, pi]` (representantes); SymMath
  devolve a família completa `{2πk, π+2πk}` com `integer(k)` — **mais**
  completo. Manter o contrato SymMath.
- `limit((1+x)**oo, x, 0)`: SymPy devolve o objeto `Limit` não avaliado;
  SymMath devolve `Unknown` honesto. Manter.
