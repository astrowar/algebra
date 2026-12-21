# Expand/Simplify — réplica do subconjunto medido no oráculo

Fonte: Mathematica 12.3 (local, `wolframscript`); equivalentes funcionais no
SymPy/Symbolics.jl citados apenas como referência de nomenclatura (equivalências
funcionais, não idênticas). Réplica na lib pública (`algebra/expand.hpp`,
`algebra/simplify.hpp`, `algebra/trigonometric.hpp`, `algebra/complex.hpp`) e
no REPL (comandos `full_simplify`, `expand_all`, `trig_factor`,
`function_expand`, `power_expand`, `complex_expand`, `refine`,
`piecewise_expand` + construtor `piecewise(...)`). Pins: suíte
`math_algebra_piecewise_expand` e corpus REPL 421–423.

## Medido no oráculo (12.3)

| Exemplo | Saída medida | Réplica |
|---|---|---|
| `ExpandAll[(x+1)^2*y]` | `y + 2*x*y + x^2*y` | `expand_all((x+1)^2*y)` |
| `FullSimplify[Sin[x]^2+Cos[x]^2]` | `1` | `full_simplify(sin(x)^2+cos(x)^2)` → `1` |
| `TrigFactor[Sin[x]^2-Cos[x]^2]` | `-2*Sin[Pi/4-x]*Sin[Pi/4+x]` | `trig_factor` fatora sobre átomos trig (forma distinta, equivalente) |
| `FunctionExpand[Sin[x+y]]` | `Sin[x+y]` (WL 12.3 não expande aqui) | `function_expand` expande via fórmulas de adição (mais forte que o WL 12.3 neste caso) |
| `PowerExpand[(x*y)^2]` | `x^2*y^2` | `power_expand` sob guarda (expoente inteiro) |
| `ComplexExpand[(1+2*I)*(3+4*I)]` | `-5 + 10*I` | `complex_expand` (fechamento em Q(i)) |
| `Assuming[x>0, Refine[Sqrt[x^2]]]` | `x` | `refine` sob `assume x>0` na sessão |
| `PiecewiseExpand[2*Piecewise[{{x,x>0},{-x,x<=0}}]]` | `Piecewise[{{-2*x, x <= 0}}, 2*x]` | `piecewise_expand` distribui; condições/ordem preservadas |
| `PiecewiseExpand[Piecewise[{{x^2,x>0},{0,True}}]^2]` | `Piecewise[{{x^4, x > 0}}, 0]` | `piecewise_expand` com `Pow` inteiro ≥ 0 |
| `PiecewiseExpand[P1*P2]` | `Piecewise[{{-2*x, x <= 0}}, x]` | produto cartesiano de casos com `cond_and` |

## Recorte (menor que o Wolfram — decidido)

- **`Refine`/`PowerExpand` exigem hipóteses declaradas** (análogo de
  `refine`/`powdenest` guardado do SymPy): sem `assume`, a forma fica fiel.
  `full_simplify((x^2-1)/(x-1))` sem `x != 1` **não** cancela — o WL cancela
  porque assume o domínio; aqui o cancelamento guardado é contrato.
- **`complex_expand` só fecha literais em Q(i)**; `TargetFunctions` do WL não
  existe. **`function_expand` cobre só superfície trigonométrica** (especiais
  como `gamma` ficam fiéis).
- **`trig_factor` é fatoração polinomial sobre átomos trig**, não `trigsimp`:
  `sin²+cos²` é irredutível para ele e sai intacto.
- **`piecewise_expand` preserva condições e ordem dos casos** (não move o
  último caso para `otherwise` como o WL) e só distribui `Add`/`Mul`/`Pow`
  inteiro ≥ 0. `equivalent()` não desce em `Piecewise` — os pins são
  estruturais.
- **Fora do recorte:** `ArraySimplify`/`ArrayExpand` (sem motor de matrizes
  simbólicas), `Element` (os predicados já existem como `Assumptions`:
  `integer`/`real`/`positive`/`nonzero`), `Assuming` como escopo (o `assume`
  da sessão é persistente, não lexical).

- **Reduce de desigualdades** não é desta família: vive em
  `reduce_inequality` (`include/symmath/inequalities/inequality_solve.hpp`)
  e no comando REPL `reduce` — ver `docs/reduce_discontinuities.md`.

## Testes de mutação (medido 2026-12)

`tools/mutation_expand_simplify.py` (mesmo molde de `tools/mutation_patterns.py`):
mutantes semânticos isolados em `src/algebra/expand.cpp` (E01–E13: `piecewise_expand`)
e `src/algebra/simplify.cpp` (R01–R05: `literal_rational` e guardas de radical),
reconstruindo e rodando a suíte que cada mutante deveria matar. Medido:
**18/18 mortos, 0 inválidos**. O único sobrevivente inicial (E03, expoente
fracionário) expôs que o pin usava a forma de divisão do REPL em vez do nó
`Rational` que a guarda enxerga — pin corrigido e mutante morto na re-execução.
A fiação REPL (dispatch/session) fica coberta por comportamento no corpus
421–423, não por mutante nesta campanha.

## Correção de fundamento (radical sob hipóteses)

`power_radical_rule`/`product_square_rule` (`src/algebra/simplify.cpp`)
exigiam expoente em nó `Rational`, mas o REPL constrói `1/2` como
`mul(1, 2^(-1))` (divisão vira potência) — `refine(sqrt(x^2))` sob `x>0`
nunca disparava no REPL. Novo avaliador `literal_rational` cobre literais,
potências de literais com expoente inteiro e produtos de literais; as regras
também ganharam o teste explícito `expr.type() == Pow`.
