# Hipóteses matemáticas por regra de simplificação (T-08)

> Documento consolidado pedido em `docs/nodes_passo2.md` §20
> (“As hipóteses matemáticas das simplificações estão documentadas” — parcial:
> sem documentação consolidada por regra). Derivado **do código**, não de
> memória: cada linha abaixo cita a função que faz a checagem
> (`has_positive`/`has_nonzero`/`has_integer`/`has_real`/faixas
> `Greater`/`Less`/`Even`/`Odd`/`Periodic`) e o `file:line` em HEAD `98c082c7`.
> Se a linha divergir do código, o código vence — atualize este documento.
>
> Escopo: `src/algebra/*` (simplify, trigonometric, expand, rational) e os
> delegados internos que ele chama (`src/internal/conditional_rules.cpp`,
> `exp_rules.cpp`, `trig_identities.cpp`, `simplify_candidate.cpp`,
> `poly_canon.cpp`, `power_rules.cpp`, `src/algebra/arith_fold.cpp`).
> Motores fora da simplificação (`solve`, `integrate`, `limit`, …) usam
> `Assumptions` com as suas próprias guardas e **não** estão catalogados aqui.
> Pin que trava a tabela contra regressão:
> `tests/algebra_trig_structural_test.cpp` — cenário
> `hipoteses_doc_t08` (com e sem a hipótese, na mesma regra).

## 0. Regra-mestra: sem prova, identidade

Nenhuma regra gated abaixo “tenta e vê”. A checagem é por **igualdade
estrutural** do sujeito declarado (`Assumptions::has_*` em
`src/core/assumptions.cpp:45-186`): `positive(x)` só vale para o `x` exato
declarado, não para `x+1`, `2*x` ou `y`. Sem a hipótese (e sem uma prova
literal/estrutural, §1), a regra devolve `std::nullopt` e o chamador
preserva a entrada. Em `simplify`/`full_simplify` a escolha final ainda é
por custo (`choose_best`, `src/algebra/simplify.cpp:716`), então mesmo
uma candidata gerada só vence se for estritamente mais barata — gerar
candidato não é publicar.

Dois canais **não** são hipóteses declaradas e não devem ser confundidos
com elas:

- **Hipóteses geradas (guardas de domínio).** `simplify_with_domain` /
  `full_simplify_with_domain` / `refine_with_domain` /
  `cancel_with_domain` **geram** `Nonzero(d)` para cada denominador `d`
  e viajam com a saída em `GuardedExpression.conditions`
  (`src/algebra/simplify.cpp:939-1025`, `src/algebra/rational.cpp:527-536`).
  A face pura `simplify(e)` não publica essa guarda: o cancelamento
  explícito via `cancel()` continua exigindo a declaração (S05/D01),
  mas a candidata `rational_form_candidate` cancela monômios/constantes
  comuns **sem** checar `guards_covered` — medido: `simplify(x/x) == 1`
  também sem hipóteses (§3, assimetria §10.5).
- **Inércia de avaliação.** `Inactive` nunca desce e `Hold` só desce nas
  posições avaliadas, em `power_tree`/`powdenest_tree`
  (`src/algebra/trigonometric.cpp:1143-1190`, `:1268-1316`) e em
  `simplify_recursive` (`src/algebra/simplify.cpp:833`). Isso não é
  hipótese matemática: é escopo de avaliação.

## 1. O que cada predicado prova (e o que não prova)

| Predicado | Fábrica / consulta | Prova além da declaração? |
|---|---|---|
| `Positive(x)` | `positive(x)`; `Assumptions::has_positive` (`src/core/assumptions.cpp:63-71`) | Sim, só duas: literal racional `> 0`, e `Greater(x, c)` com `c` racional `>= 0` (COR-07). `Greater(x, c)` com `c < 0` **não** prova. |
| `Nonzero(x)` | `nonzero(x)`; `has_nonzero` (`:86-92`) | **Não.** Só declaração. Literal racional não inferido aqui — quem decide literal faz isso no próprio ramo (ex.: `inequalities::sign_from_hypotheses`). |
| `Integer(n)` | `integer(n)`; `has_integer` (`:54-58`) | Não. Literal inteiro é provado no chamador (`integer_proof`, §4). |
| `Real(x)` | `real(x)`; `has_real` (`:45-52`) | Sim: literal racional é real por aritmética. |
| Faixa | `greater`/`less` (`:25-43` em `conditional_rules.cpp`) | Só a faixa declarada, por igualdade estrutural de `lhs`/`rhs`. Sem inferência de intervalos. |
| `Even`/`Odd`, `Periodic`, `Injective`, `Increasing`/`Decreasing`, `FunctionOf` | `has_even`/`has_odd` (`:120-145`), `has_injective`/`has_increasing`/`has_decreasing`/`has_function_of` (`:132-160`) | Não. Só o declarado, casado por token de função ou igualdade estrutural. |
| `Complex`/`Imaginary` | `has_complex` (`:163-170`), `has_imaginary` (`:172-182`) | Reticulado sound: `Integer`/`Positive`/`Real` ⇒ `Complex`; `Complex` **não** ⇒ `Real`. |

Consequência que aparece em vários pins: `nonzero(x)` **não** habilita
regra de `positive(x)` (ex.: `(√x·√x)` não funde sob só `nonzero(x)`), e
`positive(x)` **habilita** o gate de denominador porque `guards_covered`
aceita os dois (§2).

## 2. Portão mestre do `simplify`: `guards_covered` e `build_candidates`

`guards_covered` (`src/algebra/simplify.cpp:208-214`): todo denominador
estrutural coletado por `collect_denominators` precisa de
`has_nonzero(d) || has_positive(d)`. É usado em dois lugares:

- `build_candidates` (`src/algebra/simplify.cpp:631-672`): o cancelamento
  **explícito** (`cancel(expr)`) só entra como candidata se o portão
  passar; senão o ramo é pulado nomeadamente (`trace_skipped_cancel`).
  A candidata canônica **sob as hipóteses de entrada**
  (`rational_form_candidate(expr, assumptions)`) só é gerada se
  `!assumptions.empty()`; e `powdenest(expr, assumptions)` é sempre
  candidata, com as guardas dentro de `powdenest`. Atenção: a versão
  do preset `rational_canonical_transform` chama a mesma função com
  `Assumptions{}` e cancela monômios/constantes comuns sem portão
  (§3) — o portão acima governa só a candidata `cancel()`, não toda a
  normalização racional.
- `refine` (`src/algebra/simplify.cpp:1070-1095`): as regras de
  `hypothesis_rule` (§6) mais, só com o portão, `cancel(expr)`.

**Transformações do preset são cegas a hipóteses.** `collect_canonical_transform`
(`:44`), `rational_canonical_transform` (`:170-174`, passa `Assumptions{}`)
e `identity_transform` (`:188-200`, via `trig_id_candidate`, que chama
`conditional_rule(base, Assumptions{})` e `exp_power_rule(base, Assumptions{})`
em `src/internal/simplify_candidate.cpp:86-100`) recebem `RewriteFunctor`
sem contexto. Logo, regras que exigem declaração só entram pelo caminho
de `build_candidates` acima ou por `refine` — nunca pelo preset. É a
causa registrada do gap DEC-09=A: `simplify(pow(x, 0), nonzero(x))` ≠ 1
hoje (pin em `tests/algebra_simplify_rational_test.cpp:498-505`); o
portão `x^0` que **existe** é o do `poly_canon` (§8).

## 3. Cancelamento racional (`cancel` / `together`)

| Regra | Hipótese | Enforça em |
|---|---|---|
| `cancel(e)` como candidata explícita em `simplify`/`refine` | `Nonzero(d)` **ou** `Positive(d)` para **todo** denominador `d` | `guards_covered`, `src/algebra/simplify.cpp:208-214` (chamada em `:660`, `:1080`) |
| `rational_form_candidate` (normalização racional do preset e da candidata com hipóteses) | **Nenhuma checagem de `guards_covered`**: cancela monômio/conteúdo constante comum entre num e den sempre que a forma racionaliza | `src/algebra/simplify.cpp:125-170` (`mono_common_factor`/`rational_gcd`, `:134-144`); medido `simplify(x/x) == 1` sem hipóteses |
| `cancel(e)` direto / `cancel_with_domain` | Nenhuma declaração exigida — a condição `Nonzero(d)` é **gerada** e publicada em `GuardedExpression.conditions` | `src/algebra/rational.cpp:518-536` (`cancel_tagged` em `:461`, `rf_reduce` em `src/algebra/simplify_detail.cpp:513`) |
| `together(e)` | Nenhuma: junção em denominador comum é identidade formal; a validade continua dependendo dos denominadores serem não nulos, que fica a cargo de quem usa | `src/algebra/rational.cpp:488-490` (só entra no preset **Extended** de `full_simplify`, `src/algebra/simplify.cpp:614-618` — contrato C-F21, `include/symmath/algebra/simplify.hpp:24-37`) |

Pins: `refine(x/x, nonzero(x)) == 1` e `refine(x/x, {}) == x/x`
(`tests/algebra_simplify_rational_test.cpp:447-461`; a afirmação
análoga para `simplify` naquela suíte órfã está desatualizada —
ver assimetria §10.5). Pin atual na suíte registrada:
`hipoteses_doc_t08` em `tests/algebra_trig_structural_test.cpp`.

## 4. `power_expand` / `powdenest` (`power_tree`)

`power_expand(e, assumptions)` é `power_tree` (`src/algebra/trigonometric.cpp:1336-1338`);
`power_expand(e, bool)` é só alias: `false` ⇒ identidade, `true` ⇒
`power_tree(e, Assumptions{})` — **não** é “permitir condicional”
(`:1346-1350`). `powdenest` (`:1358-1360`) é `powdenest_tree`: o mesmo
`power_tree` mais a fusão de raízes (§5).

| Regra | Hipótese | Enforça em |
|---|---|---|
| `(a·b)^e` ⇒ `a^e·b^e` | **Ou** `Positive` de **todos** os fatores, **ou** expoente demonstradamente inteiro | `product_power_rule`, `src/algebra/trigonometric.cpp:1101-1121`; `integer_proof` em `:1088-1095` (declaração `Integer(e)` **ou** literal inteiro — é o que faz `(-1·y)^2` distribuir sem declaração) |
| `(b^m)^n` ⇒ `b^(m·n)` | `Positive(b)` **e** `m`, `n` racionais literais | `nested_power_rule`, `:1124-1141`. Política conservadora: sem `positive(b)`, `(x^2)^3` fica intacto aqui (mesmo que outros caminhos de `simplify` dobrem torres de expoente inteiro — §8) |
| `(e^t)^r` ⇒ `e^(r·t)` | Expoente literal inteiro **ou** `Real(t)` | `exp_power_rule`, `src/internal/exp_rules.cpp:113-131` (via `trig_id_node_rule`, `src/internal/trig_identities.cpp:134-160`) |
| `e^u · e^v` ⇒ `e^(u+v)` | Nenhuma (identidade em ℂ principal) | `exp_product_rule`, `src/internal/exp_rules.cpp:85-110` |

Pins: `tests/algebra_trig_structural_test.cpp:50-87` (goldens com/sem),
`:133-174` (`powdenest`).

## 5. Fusão de raízes (`fuse_root_factors`)

`sqrt(a)·sqrt(b) ⇒ sqrt(a·b)` só em `Mul` com **≥ 2** fatores que sejam
`Pow(_, 1/2)` cuja base seja **provadamente positiva** — literal
racional `> 0` (via `has_positive`, §1) ou `Positive` declarado.
Radicandos literais dobram para um único literal (`√2·√3 ⇒ √6`);
fatores não-raiz são preservados. Sem positividade, a entrada fica
intacta — `nonzero` não basta.

Enforça em: `radicand_of_root` (`src/algebra/trigonometric.cpp:1198-1211`)
e `fuse_root_factors` (`:1217-1266`), chamados de `powdenest_tree`
(`:1312-1314`) e, por consequência, como candidata em `simplify`
(`build_candidates`, `:656-658`). É também a rota que faz
`simplify(√2·√3) == √6` sem hipóteses (positividade literal).

## 6. `refine`: regras de radical, `abs`, paridade e periodicidade

`refine` (`src/algebra/simplify.cpp:1070-1095`) aplica
`hypothesis_rule` (`:409-418`), recursivamente em
`rewrite_with_hypotheses` (`:427-450`):

| Regra | Hipótese | Enforça em |
|---|---|---|
| `(x^m)^(1/m)` ⇒ `x` | `Positive(x)` e expoentes literais recíprocos (`unit_product`) | `power_radical_rule`, `:270-288` |
| `(x·x)^(1/2)` ⇒ `x` | `Positive(x)` (fatores iguais, expoente `1/2`) | `product_square_rule`, `:290-308` |
| `abs(x)` ⇒ `x` | `Positive(x)` | `absolute_rule`, `:321-327` |
| `f(-v)` ⇒ `f(v)` / `-f(v)` | `Even(f)` / `Odd(f)` declarados; **contradição** `Even ∧ Odd` ⇒ inerte (e `simplify_report` recusa com `parity_conflict_even_odd`) | `parity_rule`, `:359-370`; `parity_contradiction`, `:1101-1110` |
| `f(x+T)` ⇒ `f(x)` | `Periodic(f, T)` declarado, com `T` igual por igualdade estrutural | `periodic_fold_rule`, `:389-407` |

E delega ao motor de identidades: `trig_id_node_rule`
(`src/internal/trig_identities.cpp:134-160`) — onde vivem as regras de
§7. Sem a hipótese, `refine` tende à identidade (só o cancelamento do
portão §2 pode mudar a forma).

Pins: `refine(sqrt(x^2), positive(x)) == x` e
`refine(sqrt(x^2), {}) == sqrt(x^2)`
(`tests/algebra_simplify_rational_test.cpp:580-583`).

## 7. Logaritmos, exponenciais e composições inversas (`conditional_rule`)

Dono único: `src/internal/conditional_rules.cpp:148-248`, via
`trig_id_node_rule` (`src/internal/trig_identities.cpp:134-160`) e,
em `expand_log`, diretamente (`src/algebra/expand.cpp:1168-1188`).

| Regra | Hipótese | Enforça em |
|---|---|---|
| `log(a·b)` ⇒ `log a + log b`; `log(a^r)` ⇒ `r·log a` | `Positive` de **cada** fator/base (literal `> 0` também vale); um fator sem prova ⇒ **nada** decompõe | `log_factor` `:52-74`, `log_decomposition` `:76-101` |
| `log(exp(x))` ⇒ `x` | `Real(x)` | `conditional_rule`, `:150-158` |
| `exp(log(x))` ⇒ `x` | `Positive(x)` | `conditional_rule`, `:159-166` |
| `sin(arcsin x)` ⇒ `x`; `cos(arccos x)` ⇒ `x` | `-1 < x < 1` (`Greater`/`Less` declarados) | `bound_between`, `:42-43`; `conditional_rule` `:167-176` |
| `arcsin(sin x)` ⇒ `x`; `arctan(tan x)` ⇒ `x` | `-π/2 < x < π/2`; `arccos(cos x)` ⇒ `x`: `0 < x < π` | `inverse_composition_rule`, `:123-146` (tabela de faixas) |
| `sin(atan x)` ⇒ `x/√(1+x²)` | **Nenhuma** — identidade global (exceção registrada) | `conditional_rule`, `:177-184` |

Nota de caminho: no preset de `simplify` essas regras só disparam sob
`Assumptions{}` (literais) — `conditional_rule(base, Assumptions{})` em
`src/internal/simplify_candidate.cpp:100`. O caminho com declaração é
`refine`/`hypothesis_rule` e `expand_log`. `trig_expand`/`trig_reduce`/
`trig_to_exp`/`exp_to_trig`/`function_expand`
(`src/algebra/trigonometric.cpp:856`, `:1057`, `:1068`, `:1075`,
`:1324`) são **incondicionais** por construção (fórmulas de adição,
redução pitagórica, Euler) — nenhuma checagem de `Assumptions` neles.

## 8. Camada canônica (`poly_canon`): onde a hipótese entra antes do `simplify`

`canon_polynomial`/`canon_rational_form` (`src/internal/poly_canon.cpp:645+`,
`:1599-1617`) recebem `Assumptions` e a usam em três pontos — é a
única camada que vê a hipótese **antes** de `build_candidates`:

| Regra | Hipótese | Enforça em |
|---|---|---|
| `(b^m)^q` ⇒ `b^(m·q)` (expoente combinado inteiro `>= 0`) | `Positive(b)` | `fold_power_of_power`, `src/internal/poly_canon.cpp:492-515` |
| `x^0` ⇒ `1` (base com símbolo livre) | `Nonzero(base)` | `poly_pow`, `:597-640` (DEC-09=A) |
| `a^r · a^s` ⇒ `a^(r+s)` em forma racional | `Positive(a)` **e** pelo menos um expoente fracionário (grupos de expoente inteiro já fundem incondicionalmente) | `fold_same_base_powers`, `:1386-1417` |
| Torre `(u^r)^n` com `n` inteiro | Nenhuma — inteiro não cruza corte de ramo | `rat_of_pow`, `:1419-1470` (a exceção incondicional que coexiste com a tabela de `nested_power_rule`) |

Por outro lado, `fold_rational_powers` (`src/algebra/arith_fold.cpp:611-640`)
e `fold_pow` (`:641-683`, torre com expoente inteiro) e
`power_candidate` (`src/internal/power_rules.cpp:39-140`: `1^r`, `i^n`
cíclico, `0^a` com `a` finito real positivo) **não consultam
`Assumptions`** — só literais exatos e provas estruturais de sinal.

## 9. `expand` / `expand_log` / `expand_power_base`

`expand` (`src/algebra/expand.cpp:558-590`) normaliza por `canon_polynomial`
com as hipóteses passadas (§8). As faces especiais:

| Regra | Hipótese | Enforça em |
|---|---|---|
| `log(a·b)`, `log(a^r)` | `Positive` por fator/base | `expand_log` → `log_decomposition`, `src/algebra/expand.cpp:1168-1188` (mesma disciplina de §7) |
| `(a·b)^z` ⇒ `a^z·b^z` (expoente simbólico) | **Forma, não declaração**: cada fator é `Symbol` ou literal racional `> 0` | `expand_power_base`, `src/algebra/expand.cpp:98-115` |
| `c^(a+b)` ⇒ `c^a·c^b` | `c` literal racional `> 0` (forma) | `expand_power_base`, `:116-130` |
| Binômio `(a+b)^n` (inteiro `0 <= n <= 64`) e meia-inteiro `(u)^(n+1/2)`, `n >= 1` | Nenhuma declaração — expoente literal | `expand_binomial_pow` `:32-60`, `expand_half_integer_power` `:83-96` |
| `combine_powers`: `x^0 ⇒ 1` | **Não é `Nonzero`**: só `0^0` fica intacto (base literal zero); base simbólica dobra (fix DAS-01, `:392-465`) | `combine_powers`, `:392-465` — contraste deliberado com `poly_pow` (§8); não generalizar |

## 10. Assimetrias conhecidas (não “corrigir” de passagem)

1. **Duas políticas de `x^0`.** `poly_canon` exige `Nonzero` (§8);
   `expand`/`combine_powers` dobra base simbólica sem ele (§9) e
   `simplify` hoje nem com `Nonzero` dobra (gap DEC-09=A, §2). Cada
   camada tem pin próprio; unificar é decisão de contrato, não de
   documentação.
2. **`nonzero` não é `positive`.** Fusão de raízes (§5) e `nested_power_rule`
   (§4) exigem `positive`; cancelamento (§3) aceita os dois. `BUG-21`
   (`tests/algebra_simplify_rational_test.cpp:1195-1205`) trava isso.
3. **`power_expand(e, true)` não é hipótese.** É `Assumptions{}` (§4);
   quem precisa de `Positive` passa a coleção.
4. **Preset cego** (§2): `simplify` com hipótese declarada só a usa via
   `rational_form_candidate(..., assumptions)` e `powdenest` — regra
   nova que leia `Assumptions` precisa entrar nesses dois pontos (ou em
   `refine`), não em um `RewriteFunctor` do preset.
5. **Cancelamento de monômio comum é incondicional em `simplify`.**
   `simplify(x/x) == 1` sem hipóteses (e `simplify((x+x·y)/x) == 1+y`,
   `tests/sympy_parity_test.cpp:116`), porque `rational_form_candidate`
   (§3) não passa por `guards_covered`; `refine` e a candidata
   `cancel()` continuam gated. A suíte órfã
   `tests/algebra_simplify_rational_test.cpp:452` ainda afirma o
   contrário para `simplify` — stale, não registrada em `CMakeLists.txt`.
   Unificar (gating ou publicação de guarda) é decisão de contrato do
   lead, fora do escopo deste documento.

## 11. Residual fora deste documento

- `src/algebra/expand_factor_detail.cpp`, `factor.cpp`, `complex.cpp`,
  `structural.cpp`, `parity.cpp` e `rational_reduce.cpp` aceitam
  `Assumptions` por assinatura, mas **não fazem checagem de predicado**
  própria — propagam para `canon_polynomial`/`canon_rational_form`
  (verificado por grep em `has_*`); se ganharem guarda, entram aqui.
- `src/calculus/*`, `src/solver/*`, `src/inequalities/*` têm guardas
  próprias de `Assumptions` (ex.: `integrate` §rows, `solve` sob
  `positive`/`real`) — catálogo separado, fora de `src/algebra/*`.
