# Auditoria de switches — varredura por módulo

Escopo canônico: `src/` + `include/` (exclui `tests/`, `build*/`, `esp32/`, `ui/`).
Método: (1) cobertura de enumeradores por enum (compilador `-Wswitch-enum` +
inventário por script); (2) revisão de agrupamento/roteamento (case caindo no
handler errado, `default` escondendo caso que deveria ter código); (3) cadeias
`if/else if` sobre enum que deveriam ser `switch`; (4) subdivisão de funções
de CCN alta. Build limpa ao final de cada módulo.

## Inventário (estado inicial)

- 203 switches em `src/` + `include/`; 119 enums parseados.
- Cobertura: **0 switches incompletos** (todo switch cobre todos os
  enumeradores do enum — confirmado por build limpa com 0 `-Wswitch-enum`).
- 107 switches sem `default:` (exaustivos; verificar rede de segurança no fim
  da função).
- 10 switches de char/int (op `'+'/'-'`, `desc.size()`, etc.) — fora do
  escopo de enum.

## Módulos

| Módulo | Switches | Cobertura | Roteamento | Subdivisão | Estado |
|---|---|---|---|---|---|
| core | 26 | OK | OK (spot-check: tabelas de nome/categoria) | — | feito |
| algebra | 34 | OK | OK (arith_fold: cadeia→switch) | — | feito |
| calculus | 42 | OK | OK (integ_detail, integ_trigpow, integrate: cadeias→switch) | OK (integrate_node 67→25, evaluate_product 71→15, integrate_definite prefixo) | parcial (gates DEC-FUT-01) |
| engine | 12 | OK | OK (status: Operation exaustivo) | — | feito |
| inequalities | 13 | OK | OK (inequality_solve, transformations: cadeias→switch) | pendente (inequality_solve_impl) | parcial |
| internal | 10 | OK | OK (spot-check: conditional_rules exaustivo) | — | feito |
| linalg | 13 | OK | OK (spot-check: switches exaustivos sem default) | — | feito |
| numeric | 28 | OK | OK (fn_double/digitize_fn, numv_* — feito) | OK (numv_evaluate_fn_1arg/_2arg) | feito |
| solver | 25 | OK | OK (spot-check: ode_families exaustivos) | pendente (decide_ode_class) | parcial |

## Achados e correções

### numeric (feito)
- Dois roteadores `fn_double` duplicados (switch vs. tabela) → roteador
  único `digitize_fn`; `fn_double(optional)` virou adaptador. `si_series`
  duplicado removido. Casos quebrados corrigidos: ArcSin/ArcCos fora do
  domínio (NaN → ausência), Zeta sem reflexão, `IndefiniteIntegral` agrupado
  errado com `ZetaDeriv`.
- `numv_evaluate_fn_1arg`/`_2arg` subdivididos em helpers de cota
  (`numv_fn_exp_complex`, `numv_fn_digitized_error`,
  `numv_fn_accumulation_floor`, `numv_fn_2arg_*_bound`,
  `numv_fn_2arg_zeta_deriv_error`); dispatch por `kind`/`status` em switch.
- `relation_from_expression`: `return false` de segurança (o switch era
  exaustivo, mas a função podia cair no fim sem retorno).

### core
- Spot-check: `relation_kind_of`, `fn_kind_name`, `node_category` são tabelas
  exaustivas corretas (fallthrough de não-Ev → nullopt; sem default com rede
  `return` de segurança). Nenhum agrupamento errado.

### algebra
- `arith_fold.cpp:799`: cadeia `if Add / else if Mul / else Pow` → switch
  exaustivo (o `else` assumia Pow e indexava `rebuilt[1]` sem guarda; agora
  outros tipos mantêm `root`).
- Spot-check: `structural::fold_fn_exact`, `trigonometric` são dispatch
  exaustivos com fallthrough para nullopt — corretos.

### calculus
- `integ_detail.cpp:848`: cadeia sobre `NodeType` → switch (Add/Mul/Pow/
  Symbol com guarda `expr_equal`, demais → nullopt).
- `integ_trigpow.cpp:298`: cadeia Add/Mul/Pow/`else Fn` → switch exaustivo
  (o `else` assumia Fn; agora outros tipos mantêm `node`).
- `integrate.cpp:3040`: `if/else if` sobre `TransPoleVerdict` → switch
  (Pole com guarda `principal_value_opt_in`; Uncertain → recusa nomeada).
- Subdivisão feita: `integrate_node` 67→25 (prefixo comum + filas
  Mul/Pow/Fn; prefixo de 5 tentativas estava duplicado entre Mul e Pow);
  `evaluate_product` 71→15 (estágios por família: infinite_upper,
  geometric, telescoping, linear_gamma, direct).
- Subdivisão parcial de `integrate_definite`: teoremas nomeados e
  simetria extraídos (75→73). O restante é o pipeline de gates com
  contrato de ordem DEC-FUT-01 — subdivisão por gate exige testes de
  ordem; fica pendente por decisão.

### engine
- `operation_is_stub`: 95 operações listadas explicitamente (5 stubs +
  90 resolvidas, agrupadas pelas seções do enum).

### inequalities
- `inequality_solve.cpp:609`: cadeia sobre `OrderResult` → switch de 4 casos.
- `transformations.cpp:146/324`: cadeias sobre `Sign` → switches exaustivos
  (só Positive/Negative/Zero têm regra; demais sinais → recusa nomeada).
- Pendente de subdivisão: `inequality_solve_impl` (CCN 108) — cadeia de
  estágios sequenciais, exige extração por estágio com estado explícito.

### internal
- Spot-check: `conditional_rules` exaustivo (40 FnKind); sem agrupamento
  errado.

### linalg
- Spot-check: switches exaustivos sem `default` (status de consistência,
  invertibilidade) — corretos.

### solver
- Spot-check: `ode_families` exaustivos. Pendente de subdivisão:
  `decide_ode_class` (CCN 71).

## Verificação final

- Build limpa: `rm -rf build` + configure + build.
- `ctest` 45/45; mutações (expr 73/73, linalg/edo 3/3, dsolve 10/10).
