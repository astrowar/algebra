# Reduce de desigualdades — `reduce_inequality` (lib) e a face `reduce` do REPL

Desigualdades univariadas em função racional sobre ℝ, com descontinuidades
tratadas como fronteiras duras: zero do denominador **divide o eixo** — nunca
é ponto de solução e nunca funde trechos vizinhos. Motor movido do adaptador
do REPL (`ui/adapter/adapter_ineq.cpp`) para a API pública da lib, sem mudar
a matemática.

## API da lib

Header: `include/symmath/inequalities/inequality_solve.hpp` (impl em
`src/inequalities/inequality_solve.cpp`). Não é re-exportado por
`symmath/symmath.hpp` — incluir o header diretamente.

```cpp
namespace symmath {

struct InequalityReductionResult {
  std::vector<Expression> pieces;   // união disjuntiva: átomo ou conjunção por trecho
  bool empty_proven = false;        // relação falsa em toda a reta: vazio PROVADO
  FailureKind failure = FailureKind::None;  // None => sucesso (pieces/empty_proven valem)
  const char* reason = nullptr;             // literal de recusa quando failure != None
  SYMMATH_API bool resolved() const { return failure == FailureKind::None; }
};

SYMMATH_API InequalityReductionResult reduce_inequality(const Expression& relation,
                                                        const Expression& variable);
}  // namespace symmath
```

- `relation` é um átomo relacional binário (`<`, `<=`, `>`, `>=` nos nós
  canônicos `cond_less`/`cond_leq`/`cond_greater`/`cond_geq`).
- `pieces` é a **lista** da união disjuntiva — não um único nó `cond_or`.
  Cada peça é um átomo ou uma conjunção `cond_and` de dois átomos (trecho
  aberto/fechado entre fronteiras), na ordem crescente das fronteiras.
  A dobra em `or` (via `make_fn(FnKind::EvOr, pieces)`) é feita apenas na
  face do REPL, que precisa de um enunciado lógico único.
- `empty_proven == true` (com `failure == None`) é **prova** de conjunto
  vazio pela partição completa do eixo — distinto de "não decidiu", que é
  recusa nomeada. Sob recusa, `pieces` fica vazio e `empty_proven` é falso.
- `reason` carrega o literal canônico ASCII (preservado byte-a-byte do
  adaptador, para o corpus do REPL); `failure` é a categoria tipada
  (`FailureKind`): `InvalidArgument` para entrada fora do contrato,
  `ResourceLimit` para orçamento de isolamento, `NotSupported` para o resto.

## Método (inalterado na migração)

1. `f = together(lhs - rhs)` **sem** `simplify` — cancelar apagaria
   descontinuidades (`x/x` viraria `1`).
2. Fronteiras críticas **exatas** de numerador e denominador via `solve()`
   da casa + prova de rootness por substituição, com isolamento Sturm
   certificado (`isolate_real_roots`) para irracionais.
3. Amostragem **exata** por segmento aberto usando apenas racionais
   derivados dos certificados (raio `lo₀-1`, ponto médio
   `(hiᵢ+loᵢ₊₁)/2`, raio `hiₖ₋₁+1`) — `f(t)` dobra exato em ℚ.
4. Relações constantes são decididas por avaliação exata; numerador
   identicamente zero resolve pela regra de sinal (vazio provado se
   estrita, reta inteira se não-estrita).

## Exemplos (saídas medidas, pinadas na suíte)

| Entrada | `pieces` / resultado |
|---|---|
| `x^2>1` | `<(x,-1)`, `>(x,1)` |
| `x^2<1` | `and(>(x,-1),<(x,1))` |
| `x^2>=1` | `<=(x,-1)`, `>=(x,1)` |
| `x^2+1<0` | `empty_proven` |
| `1/x>1` | `and(>(x,0),<(x,1))` — **nunca** `x>=0` |
| `1/x>=1` | `and(>(x,0),<=(x,1))` |
| `(x+1)/(x-1)>0` | `<(x,-1)`, `>(x,1)` |
| `(x^2-1)/(x-1)>0` | `and(>(x,-1),<(x,1))`, `>(x,1)` — furo em `x=1` |
| `x/x>0` | `<(x,0)`, `>(x,0)` — furo em `0` preservado |
| `1/(x^2-2)>0` | `<(x,-sqrt(2))`, `>(x,sqrt(2))` (radicais exatos) |
| `0/x>0` | `empty_proven` (numerador zero) |
| `0/x>=0` | `and(>(x,-infinity),<(x,+infinity))` (reta inteira) |

## Recorte (menor que o Wolfram — decidido)

- **Racionais sim:** numerador e denominador polinomiais na variável.
  Polinômios são o caso denominador constante.
- **Abs / transcendentais fora:** `abs(x)>1`, `sin(x)>0` recusam com
  `non_polynomial_inequality`. Sem motor de intervalos para funções
  gerais; ausência nomeada, nunca palpite.
- **`==` fora por contrato:** `relation_is_equation_use_solve` — equações
  seguem a rota `solve`/`reduce_equations`. `!=` também recusa
  (`relation_neq_unsupported`): complemento ainda não coberto.
- **`solve()` continua recusando desigualdade pura por contrato**
  (`SolveRefusal::RelationNotAnEquation` / `relation_not_an_equation` em
  `include/symmath/solver/solve.hpp`). `Reduce` é a face: na lib,
  `reduce_inequality`; no REPL, o comando `reduce(expr, x)` /
  `reduce([exprs], [vars])` dobra as peças em `or` (CMD) e usa
  `reduce_equations` para equações. Na forma-expressão do REPL, vazio
  provado recusa com `reduce_empty_set`; no CMD, imprime
  `sem solucoes (conjunto vazio provado)`.

## Literais de recusa (`reason`)

| Literal | `FailureKind` | Sitio |
|---|---|---|
| `relation_not_an_atom` | `InvalidArgument` | entrada não é átomo relacional |
| `relation_is_equation_use_solve` | `InvalidArgument` | `==` (rota `solve`) |
| `relation_form_lost` | `InvalidArgument` | `together` devolveu nulo |
| `variable_not_in_relation` | `InvalidArgument` | variável pedida ausente da relação |
| `relation_neq_unsupported` | `NotSupported` | `!=` (complemento não coberto) |
| `non_polynomial_inequality` | `NotSupported` | fora da família racional polinomial (Abs, sin, …) |
| `constant_order_not_decidable` | `NotSupported` | relação constante indefinida (ex.: `1/0>0`) |
| `roots_solver_trap` | `NotSupported` | exceção do solver de raízes de fronteira |
| `inequality_roots_absent` | `NotSupported` | solver não devolveu raízes para fronteira |
| `critical_points_not_complete` | `NotSupported` | fronteiras não certificadas completas |
| `critical_root_not_verified` | `NotSupported` | raiz candidata não verificada por substituição |
| `critical_isolation_over_budget` | `ResourceLimit` | isolamento Sturm acima do orçamento |
| `critical_isolation_refused` | `NotSupported` | isolamento recusado pelo motor |
| `critical_isolation_incomplete` | `NotSupported` | isolamento incompleto |
| `critical_isol_count_mismatch` | `NotSupported` | contagem de intervalos ≠ raízes |
| `critical_value_not_digitizable` | `NotSupported` | valor crítico não digitalizável |
| `critical_isol_match_ambiguous` | `NotSupported` | casamento raiz↔intervalo ambíguo |
| `critical_isol_match_overflow` | `ResourceLimit` | estouro no casamento raiz↔intervalo |
| `sample_sign_not_decidable` | `NotSupported` | sinal da amostra não decidível em ℚ |
| `inequality_solve_refused` | `NotSupported` | fallback (nenhum caminho interno o usa sem nomear) |

## Borda conhecida

Denominador identicamente zero na forma **não expandida** — ex.:
`1/(x-x)>0` — recusa `non_polynomial_inequality`: o `degree()` do
denominador ainda não expandido não certifica o polinômio, e o caminho
`den_deg.is_zero -> empty_proven` do motor não é atingido a partir dessas
formas. O comportamento real está pinado na suíte (não é `empty_proven`).
Numerador zero, ao contrário, resolve: `0/x>0` → `empty_proven`.

## Pins

- `tests/inequalities_reduce_test.cpp` — suíte `inequalities_reduce`
  (família `algebra`), 28 verificações: polinômios, racionais com
  descontinuidades (incl. pin negativo `1/x>=1` ≠ `x>=0`), denominador
  irracional, numerador/denominador zero e recusas nomeadas. Igualdade
  estrutural sobre cada peça (nunca `equivalent()`).
  `ctest -R math_algebra_inequalities_reduce`.
- `tests/inequalities_test.cpp` — grupo `test_reduce_inequality_api`
  (10 verificações adicionais sobre a API).
