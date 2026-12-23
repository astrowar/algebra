# Audit de bugs de fold/canonização — rodada 2026-12 (simplify / eval / cancel / dsolve)

Escopo: bugs reportados ao longo da rodada (séries `simplify(exp(...))`, `simplify(cos(pi))`,
`(pi/e)*(e/pi)`, `eval(1*k)`, `dsolve` com `exp(0*x)`) e varredura por padrões semelhantes
no código. Cada item: sintoma, causa-raiz, correção e pin de regressão. Suítes no fechamento:
raiz 30/31 (só `alloc_stress`, churn da recursão de `simplify` — adiado para a rodada de
tamanho, por decisão do dono) e UI 364/364.

## 1. `mono_quotient` perdia entradas do dividendo [CORRIGIDO]

- **Sintoma:** `simplify(C1*x^(-2)*x)` → `1 * x^(-1)` (o `C1` somia); gates de resíduo
  de EDO (comb_c1_euler, riccati, logística simbólica) quebravam.
- **Causa:** `src/internal/poly_canon.cpp` iterava o divisor com cursor e só copiava
  entradas do dividendo **após** o último átomo do divisor; entradas anteriores ao
  primeiro átomo do divisor eram descartadas silenciosamente.
- **Correção:** correspondência por átomo, preservando a ordem e descartando só expoentes
  zerados. Latente desde a criação; exposto pela divisão por conteúdo monominal (§6).
- **Pin:** `algebra_rational_reduce` (matriz de folds); gates `comb_c1_*`/`oas/*` verdes.

## 2. `rf_reduce` só cancelava UM átomo univariado [CORRIGIDO]

- **Sintoma:** `cancel((pi/e)*(e/pi))` → `e * pi * (e * pi)^(-1)` em vez de `1`.
- **Causa:** `src/algebra/simplify_detail.cpp` retornava `fn` intacto quando
  `shared_atoms(num, den).size() != 1` — dois átomos compartilhados (pi, e) nunca reduziam.
- **Correção:** cancelamento de **fator monominal comum** (conteúdo monominal de num e den)
  antes do passo univariado, via helpers novos em `poly_canon`:
  `poly_monomial_content`, `mono_common_factor`, `poly_div_by_monomial`.
  `(x²y+x)/x → x·y+1`, `(π²x)/(πx) → π`.
- **Pin:** `algebra_rational_reduce` + corpus `415_cancel_pi_e`.

## 3. `simplify` não reduzia a forma racional [CORRIGIDO]

- **Sintoma:** `simplify((pi/e)*(e/pi))` → `e * pi * (e * pi)^(-1)`.
- **Causa:** `rational_form_candidate` renderizava `num * den^(-1)` sem cancelar o fator
  monominal comum (e `cancel` só era candidata sob `guards_covered`).
- **Correção:** mesmo cancelamento monominal aplicado à `CanonRatForm` antes do render.

## 4. Folds exigiam argumento literal [CORRIGIDO]

- **Sintoma:** `simplify(exp(0*x))`, `simplify(sin(0*x))`, `simplify(sin(x-x))` intactos.
- **Causa:** `special_value_rule` usava `is_number(arg, 0)` — só literal `0`. `expand`
  deliberadamente não desce em nós `Fn`.
- **Correção:** matching canônico via `canon_polynomial` com orçamento local
  (`canonically_is`): `0*x`, `-0*x`, `x-x`, `sin(0)` dobram; formas fora do domínio
  polinomial (aproximados, expoentes fracionários) devolvem `nullopt` — sem fold.
  Detalhe: o polinômio zero tem **0 termos**, não 1 (primeira versão exigia `size()==1`
  e não disparava).
- **Pin:** matriz 9 funções × 8 formas de zero em `algebra_rational_reduce`.

## 5. `candidate_impl` descartava reconstrução de filhos [CORRIGIDO]

- **Sintoma:** `simplify(exp(-sin(0)*x))` intacto; `simplify(1/1*cos(pi*1/1))` → `cos(pi)`.
- **Causa:** `src/internal/trig_identities.cpp` reconstrutia filhos mas devolvia
  `nullopt` quando o nó não era `Fn`/`Add` (ou `Add` sem colapso) — o fold aninhado era
  descartado. `simplify` é passe único de candidatas, sem segunda passada.
- **Correção:** propagar a forma reconstruída quando algum filho mudou, com re-expansão
  para compor folds (`1^(-1)*(-1) → -1`). `simplify` ficou recursivo bottom-up
  (`simplify_recursive`: filhos primeiro, re-busca com custo estritamente decrescente
  ou avaliação fechada em constantes; profundidade ≤ 32, ≤ 4 passes).
- **Custo medido:** churn `ode_lin2` 410 KB → 1,02 MB — tetos de `alloc_stress`
  intencionalmente **não** recalibrados nesta rodada (otimização de tamanho separada).

## 6. `choose_best` rejeitava avaliações mais caras [CORRIGIDO]

- **Sintoma:** `simplify(arcsin(1))`, `arccos(0)`, `arctan(1)` intactos — a candidata
  `mul(1/2, pi)` era gerada, mas `arcsin(1)` (2 nós) vinha primeiro na ordenação e
  `apply_choice` retornava a entrada sem olhar o resto da lista.
- **Correção:** exceção de avaliação em `apply_choice`: a primeira candidata **fechada
  em constantes** (sem `Symbol`/`Fn` na subárvore) vence mesmo com custo maior.
  `simplify` continua escolha por custo; canonizar continua papel de `expand`.
- **Pin:** inversas trigonométricas em `algebra_rational_reduce` + corpus `409–412`.

## 7. `pi_special_value_rule` fora do caminho do `simplify` [CORRIGIDO]

- **Sintoma:** `simplify(cos(pi))`, `simplify(sin(pi/2))` intactos.
- **Causa:** (a) `candidate_impl` nunca chamava `pi_special_value_rule` (só
  `trig_id_node_rule`, usado por `equivalent`); (b) `pi_coefficient` não lia a forma
  `pi * 2^(-1)` que o parser produz para `pi/2`.
- **Correção:** chamada no `candidate_impl` + leitura de potências racionais de base
  racional por expoente inteiro pequeno (`rational_integer_power`, |e| ≤ 32).
- **Limite honesto:** `sin(pi/4)` permanece simbólico — valor irracional fora da
  tabela racional TRG-03 (fail-closed por decisão prévia).

## 8. Inversas trigonométricas sem regra no `simplify` [CORRIGIDO]

- **Sintoma:** `arcsin(±1)`, `arccos(±1)`, `arccos(0)`, `arctan(±1)` intactos.
- **Causa:** as tabelas dona-única (`kMagRows`/`kRawRows` em `notable_angles`) só eram
  consumidas pela derivação (`calc_detail::inverse_trig_value`).
- **Correção:** `inverse_value_rule` em `trig_identities` (mesma política de ramo:
  flip de sinal nas ímpares, linhas cruas para `arccos`), chamada em
  `candidate_impl` e `trig_id_node_rule`; linha `arctan(1) = π/4` adicionada à tabela.
- **Não feito:** funções hiperbólicas inversas (`arcsinh` etc.) **não existem** como
  `FnKind` — exigiriam novos kinds append-only + catálogo/derivação/formato; fora
  deste escopo. Hiperbólicas regulares dobram em 0 (`sinh(0*x) → 0`, etc.).

## 9. Infinito não era literal da borda [CORRIGIDO]

- **Sintoma:** `simplify(exp(infinity))` intacto.
- **Causa:** `infinity` não estava no catálogo da borda — virava símbolo comum.
- **Correção:** `convert_symbol` mapeia `infinity` → `positive_infinity()` (nó
  `Extended`); nova `extended_value_rule`: `exp(+∞)=+∞`, `exp(-∞)=0`, `log(+∞)=+∞`
  (normalizando `Mul(-1, +∞)`). `sin(∞)` e `log(-∞)` são indefinidos e ficam
  simbólicos — nunca fabricar valor.

## 10. `eval` não colapsava identidades [CORRIGIDO]

- **Sintoma:** `eval(1*k) → 1*k`, `eval(0*k) → 0*k`, `eval(1+0*x) → 1 + 0*x`.
- **Causa:** `fold_numeric_subtrees` só dobrava subárvores **puramente numéricas**;
  além disso o guard `|| in_add` bloqueava TODO `Mul` de 2 argumentos dentro de `Add`.
- **Correção:** etapa de colapso de identidade/zero após dobrar os filhos
  (`1*k → k`, `0*k → 0`, `1+0*x → 1`, `x+0 → x`), com guardas DEC-13/D04
  (`0·x⁻¹` e `0·∞` não colapsam) e guard refinado para bloquear só a forma de sinal
  `-u` dentro de `Add` (`x - (2 + 3)` preservado).
- **Segfault encontrado no caminho:** `term.args().begin()`/`end()` em temporários
  distintos (UAF — padrão `FIX-UAF` já registrado na casa); corrigido com bind único.
- **Pin:** corpus `413`/`414` + re-anchor `88`/`90` (só *spelling*).

## 11. `dsolve` publicava `exp(0*x)` [CORRIGIDO]

- **Sintoma:** `dsolve(D(y,x)+D(y,x,2)==0,y)` → `exp(-x) * C1 + exp(0 * x) * C2`.
- **Causa:** o fold `exp(0·t) → 1` em `deq_drop_zero_terms` só rodava quando algum
  descendente mudou; `exp(0*x)` não muda nenhum descendente.
- **Correção:** fold avaliado antes do early-return `!changed`.
- **Pin:** corpus `406_dsolve_exp_zero_fold`.

## 12. `dsolve` com argumentos trocados [COMPORTAMENTO CORRETO — documentado]

- `dsolve(D(y,x)==0, x, y)` recusava `no_derivative_terms` porque a assinatura é
  `dsolve(eq, dependente, variável)` (convenção Wolfram). Com `(y, x)` resolve
  normalmente. Não é bug; a recusa é honesta (não há derivada de `x` em relação a `y`).

## Varredura por padrões semelhantes (feita nesta rodada)

| Padrão | Onde | Veredito |
|---|---|---|
| `if (!changed) return e/expression` | `structural.cpp`, `calc_detail.cpp`, `series.cpp`, `ode_exact.cpp`, `adapter_dsolve.cpp` (Mul/Pow) | **Seguro** — regra local roda antes do gate; só reconstrói se filho mudou. |
| `args()` temporário usado duas vezes | `src/numeric/ode.cpp:113`, `src/solver/ode_exact.cpp:236` | **Seguro** — `.front()` único acesso por chamada; os casos `.size()` duplos em `adapter_expr_ops.cpp` usam objetos distintos. |
| Matching só literal (`integer_literal`/`is_zero`) | `src/engine/rules.cpp` (`special_zero_rule`, etc.) | **Mesmo padrão de §4, não corrigido**: `rewrite()` com `special_function_rules` não dobra `exp(0*x)`. Camada engine não pode depender de `poly_canon` (inversão de camadas); `simplify` já cobre o caso. Limitação conhecida. |
| `size() != 1` com fallback | `rational.cpp:104` (`restriction_for`), `expand_factor_detail.cpp:511` (`recurse_factor`) | **Seguro** — fallback honesto (restrição genérica / peça irredutível). |
| Cursor com bounds | `src/engine/patterns.cpp` | **Seguro** — guarda `cursor >= args.size()` antes de `match_node`. |
| `return` descarta progresso parcial | `rf_reduce` (antes), `groebner` `max_pairs` (antes) | **Corrigidos** nesta rodada (devolviam a entrada original descartando redução monominal / status). |
| `sorted.front()` como único candidato | `simplify` `apply_choice` (antes) | **Corrigido** em §6 (escaneia a lista). |

## Limitações conhecidas restantes (não-corrigidas, deliberadas)

- `alloc_stress`: tetos de churn de `ode_lin2` abaixo do medido com a recursão de
  `simplify` (410 KB → 1,02 MB). Recalibrar só após otimização de tamanho.
- `abs(0*x)` não dobra: `Abs` fora da superfície de identidades (`kIdentitySurface`).
- `log(1*x)` permanece `log(1 * x)` (correto, só sem fold por 1 dentro de `Fn`).
- Funções hiperbólicas inversas (`arcsinh`/`arccosh`/`arctanh`) não existem como
  `FnKind` (ver §8).
- `rewrite()`/`special_function_rules` com matching literal (ver tabela acima).

## Rodada de funções complexas / potências / casos estranhos (mutation_probe)

- **Expansão dentro de Fn** no gerador (sin(x) -> sin(x+0), exp(x) -> exp((x+a)-a)).
- **exp(x)*exp(-x) -> 1** e **exp(2x)*exp(-x) -> exp(x)**: `exp_product_rule` /
  `exp_power_rule` só viviam em `trig_id_node_rule` (equivalence); ligadas ao
  `candidate_impl` do `simplify`. `(exp(x))^2` empata em custo com `exp(2x)` —
  desempate preserva a origem (cosmético).
- **`1^r -> 1`** e **`i^n` cíclico** (`i*i -> -1`, `i^4 -> 1`): `i` era átomo opaco
  fora de `complex.cpp`; regra no `candidate_impl`. `i^3` empata em custo com `-i`
  (3 nós) — cosmético. `exp(1) -> e` via `special_value_rule`.
- **Casos estranhos** (`STRANGE_CASES` no probe): 0^0, 0^(-1), 1/0, 0/0, polos,
  fora de domínio, `0*infinity`, `infinity-infinity` — todos permanecem simbólicos
  sem crash (recusa honesta). `x^0`, `(x^2)^(1/2)`, `x^(1/2)*x^2`, `log(exp(x))`
  dependem de hipóteses não declaradas (DEC-09/BUG-21) — INCONCLUSIVE aceitável.
- **Folds que fecharam gates de EDO** (pins virados de recusa para prova):
  Bernoulli n=2 e Riccati geral (TODO-COMB-03) agora publicam com
  `residual_verified`; `eval(i*i) -> -1` via `full_simplify` em subárvores fechadas.

## Rodada de otimização de alocação (simplify recursivo)

Medido em `alloc_stress` (workload `ode_lin2_familia`): pré-recursão 409 357 B /
10 597 alocs; pós-recursão (4 passes) 1 169 914 B / 36 755 alocs. Otimizações
aplicadas, todas sem tocar a correção:
- Folhas (Rational/Constant/Symbol/Extended) retornam direto, sem busca de candidatas.
- `reserve` no vetor de filhos antes de repopular a cópia do Node.
- Cache estático de handles para `number(-10..10)` e `symbol(x,y,z,a,b)`
  (AST imutável => compartilhar o nó é seguro; só o refcount sobe).
- `rational(n,1)` delega a `number(n)`.

Resultado: 986 154 B / 33 199 alocs (~16% de melhora). Tetos de `alloc_stress`
(470 000 / 414 000 B, 11 000 alocs) seguem vermelhos por decisão: poda de
recursão (só filhos com Fn) e teto de 2 passes quebram gates de resíduo
(comb_c1_cc_reais, quantico_airy_parametric — medido). Ir abaixo dos tetos
exige evitar buscas de candidatas por nó sem perder os folds compostos —
design aberto, não recalibrar tetos às cegas.

## Complex não é Add com i (2026-12)

`solve_one` devolve raízes complexas como nó `Complex(real, imag)` (tipo 16),
não como `Add` com `Constant(i)`. `simplify` tratava `Complex` como átomo:
`Mul(-1, Add(Complex(1/2, √3/2), -1))` (forma crua do fallback Groebner em
solve([x*y==1, x+y==1])) não distribuía. Corrigido no `candidate_impl`:
escalar Racional × Complex dobra componente a componente (com pré-dobra de
partes Racionais/Mul para manter custo estritamente decrescente), e Add com
Complex + Racionais funde componente a componente. `rational_form_candidate`
agora renderiza numerador 1 como `den^(-1)` direto (sem fator 1). Pin
C-ok-02b atualizado (premissa de ausência de fold obsoleta). Um colapso
global de fatores Racionais em Mul foi tentado e revertido — quebrava o
pattern-matching de resíduos de Riccati.

## numv: Complex e potência fracionária (2026-12)

`numv((99 - 30239^(1/2) * i) * 1/200)` recusava `<non_integer_exponent>`: o
avaliador estrutural (`numv_eval`) era real-only (double) e só aceitava expoente
inteiro. Estendido: (1) potência fracionária real para base estritamente positiva
com o intervalo de erro em (0,∞), cota via derivada monotônica; (2) nós Complex e
folha `i`, combinados em módulo com cotas de produto/quociente complexos;
(3) `NumvEvaluated` carrega `is_complex`/`complex_re`/`complex_im`. Pins
[TODO-COMB-01] de caracterização viraram correções. O expoente do parser
(`mul(1,pow(2,-1))`) é lido via `full_simplify`. `peel_nonzero_subject` também
despela `Add(0, x)` (condição `nonzero(0 + √2)` voltada a `nonzero(2)`).

## numv(intg(...)) mascara recusa interna como entrada invalida [ABERTO]

- **Sintoma (reportado pelo dono):** `numv(intg(tanh(-z/2)/z, z, 1, 1000))`
  responde `recusado: entrada invalida para esta operacao` (genérico, sem
  `<token>`), embora `intg(tanh(-z/2)/z, z, 1, 1000)` sozinho responda
  corretamente `recusado: operacao nao suportada pelo motor <no_verified_primitive>`.
- **Hipótese de causa:** `eval_expression_op` (`ui/adapter/adapter_expr_ops.cpp`)
  converte os filhos via `collect_call_args` e, na falha, devolve `false` "crú"
  (`return false; /* falha de conversao dos filhos: propaga */`) — sem
  `conv_refuse(...)`. Se a conversão do filho `intg(...)` recusar via
  `conv_refuse("no_verified_primitive")` (que seta `g_conv_qualifier`), a
  propagação deveria preservar o qualificador... mas o sintoma medido é o
  genérico, então a falha provavelmente ocorre num ponto onde o qualificador
  não foi setado (ex.: `convert_fn` caindo no `if (kind == FnKind::None)
  return false;` ou num `return false` de `collect_call_args` sem qualifier
  prévio). A confirmar por depuração.
- **Esperado:** `numv(intg(...))` deve propagar a causa tipada interna
  (`<no_verified_primitive>`), como `intg(...)` avulso; nunca cair no canal
  genérico de entrada invalida quando a conversão já recusou com causa.
- **Pin:** corpus REPL pendente (442) — `numv(intg(tanh(-z/2)/z,z,1,1000))`
  deve responder com `<no_verified_primitive>`; `numv(intg(1/z,z,1,1000))`
  continua `[aproximado] ~6.907755` (controle verde).
