# Gramática da camada de texto (fonte: ui/src/parser.c + ui/src/session.c)

## Expressões

```
cmp     := addeq [('=='|'<'|'>'|'<='|'>=') addeq]   UM único operador relacional por linha
addeq   := muleq (('+'|'-') muleq)*        binária, associativa à ESQUERDA
muleq   := unary (('*'|'/') unary | IMPLICIT)*   binária, à ESQUERDA; '/' gera DIV
unary   := '-' unary | power               '-x^2' = -(x^2)  ('+' unário ignorado)
power   := primary ('!' )* ['^' unary]     DIREITA; expoente aceita sinal (x^-2);
                                               postfix '!' liga MAIS forte que '^': 3!^2=(3!)^2, 2^3!=2^(3!);
                                               '!' ≡ gamma(·+1) (5! = gamma(6))
primary := NUM | SIMBOLO | FUNCAO '(' args ')' | '(' expr ')' | '[' itens ']'
```

### Desigualdades na entrada ([DESIG-FASE1] — spec do dono docs/spec_desigualdades.md, 50f56e7)
- Os quatro operadores infix `<` `>` `<=` `>=` existem no nível `cmp` e produzem os nós
  relacionais da lib (`cond_less/cond_greater/cond_leq/cond_geq`) — a AST da biblioteca é a
  ÚNICA verdade; o formatador emite `>(a,b)`, `>=(a,b)` etc. pelo MESMO switch que lê.
- Um único operador por expressão: encadeamento `a<b<c` continua recusado (trailing input).
- `!=` continua NÃO sendo gramática infix: `!` é o postfix de fatorial (acima); `!=` recusa
  por `'=' alone`. `assume a != 0` segue pelo comando `assume`, com léxico próprio de hipóteses.

### Números (texto cru; valor decidido pelo MOTOR, nunca pelo núcleo)
- inteiro `42`, decimal `1.5` (dígito antes do ponto obrigatório), expoente `1e3`,
  `1E-3`; fração literal `3/4` é a operação de divisão (racionaliza no motor).
- Inválidos com erro+coluna: `.5`, `1.`, `1e`, `1e+`.

### Nomes suportados (catálogo CONFIRMADO na biblioteca — nada inventado)
- Funções: `sin cos tan exp log gamma abs arcsin arccos arctan sinh cosh tanh erf erfi
  floor sign` (FnKind de `core/expression.hpp`).
- Constantes: `pi e I` (identidade SEM valor numérico na biblioteca — ver discovery). `i`, `j`, `k` são símbolos livres (índices na matemática); a unidade imaginária é `I` maiúscula (convenção Wolfram — a lib guarda a identidade interna `"i"`).
- Qualquer outro nome é símbolo válido (`x`, `foo`, `xy`...).

### Multiplicação implícita — regra EXPLÍCITA e testada
Entre termos consecutivos, token que **inicia fator** (NUM, NAME, `(`, `[`) insere
produto. Consequências testadas em `tests/test_parser.c`:
- `2x` → `2*x`; `2(x+1)` → `2*(x+1)`; `x y` → `x*y`; `(x+1)(x-1)` → `(x+1)*(x-1)`.
- Nome do catálogo seguido de `(` é **aplicação**, não produto: `sin(x)cos(x)` →
  `sin(x)*cos(x)`.
- Constante seguida de `(` é produto: `pi(x+1)` → `pi*(x+1)`.
- Outro nome seguido de `(` é **erro de nome desconhecido** (conservador; mensagem
  sugere `*` explícito): `sqrt(2)`, `foo(x)`, `arctan2(x,y)` recusados.

### Delimitadores
- `(` `[` sem fechador → erro `delimitador` dizendo QUAL fecha e ONDE abriu.
- Fechador trocado → erro apontando o aberto esperado e sua coluna.
- Chaves `{}` não são suportadas (erro `sintaxe` na coluna). Lista vazia `[]` e
  vírgula final `[1,]` proibidas.

### Precedência/associatividade confirmadas por goldens
`-x^2`≡-(x²); `x^2^3`=x^(2³); `(x^2)^3` preservado; `a/b/c` esquerda;
`a/(b*c)` com parênteses obrigatórios na renderização.

## Comandos (sessão)

Forma estilo função: `nome(arg1,arg2,...)`; argumentos separados por vírgulas no
NÍVEL ZERO (parênteses/colchetes internos respeitados); cada argumento é validado
pelo MESMO parser antes de chegar ao motor.

| comando | aridade | mapeia para |
|---|---|---|
| `eval(e)` | 1 | SYM_OP_EVAL |
| `diff(f,x[,n])` | 2–3 | differentiate |
| `intg(f,x)` / `intg(f,x,a,b)` | 2 ou 4 | integrate / integrate_definite (aridade 3 recusada com motivo — [SHC-221]) |
| `intg` RANGES-LISTA ([UIW/G2/E6]) | 2–5 | superfície E6 (`api_propostas_calculo.md` §2.E6): R1 `intg(f,[v,lo,hi],…)` (listas completas de 3, ≥1, convenção WL) ou R2 `intg(f,v,[lo,hi],…)` (pares); UMA faixa ≡ integrate_definite, MULTIFAIXAS → integrate_iterated (domínio Real; slot `@spec` NÃO existe no modo ranges); forma malformada/mista ⇒ `<intg_range_shape_invalid>` |
| `lim(f,x,a)` / `lim(f,x,a,d)` | 3–4 | limit; `[DESIG-REPL/b2-audit]` slot OPCIONAL `d` = direção lateral na convenção Wolfram (`limit.hpp`): `-1` pela esquerda (x→a⁻), `+1` pela direita (x→a⁺), `0` bilateral explícito; fora de {-1,0,1} ⇒ `<limit_direction_invalid>` |
| `taylor(f,x,x0,n)` | 4 | série de Taylor em torno de x0 (lib: `series()`; x0=0 = Maclaurin) |
| `sum(termo,idx,inf,sup)` / `product(fator,idx,inf,sup)` | 4 | [SUM-PROD] somatório/produtório SIMBÓLICO (`evaluate_sum`/`evaluate_product`): limites simbólicos fecham em `harmonic_number`/`zeta`/Faulhaber/geométrico; fora das famílias prováveis o nó `sum`/`product` é PRESERVADO (`<unevaluated>`), nunca expandido. `n_sum`/`n_product` com limite simbólico ou `infinity` delegam a esta porta |
| `legendre_p(n,x)` `chebyshev_t/u(n,x)` `hermite_h(n,x)` `laguerre_l(n,x)` | 2 | [SUM-PROD-EXP] fábricas de polinômios ortogonais (`legendre_p`/`chebyshev_t`/`chebyshev_u`/`hermite_h`/`laguerre_l` de `calculus/sum_product.hpp`): grau inteiro ≥0, devolvem a forma fechada; recusa nomeada fora do domínio |
| `factorial(n)` `binomial_coefficient(n,k)` `primeQ(n)` `is_prime(n)` `euler_phi(n)` | 1–2 | [SUM-PROD-EXP] toolkit combinatório/inteiro exato (`factorial`, `binomial_coefficient`, `primeQ` → `1`/`0`, `euler_phi`): inteiros ≥0; recusa nomeada por `FailureKind`/`FailureDetail` |
| `finite_difference(f,x[,step[,ordem]])` `hyperexpand(e)` `gosper(termo,idx)` `guess(termo,idx)` | 2–4 / 1 / 2 | [SUM-PROD-EXP] diferença finita, expansão hipergeométrica e telescopia de Gosper (`guess` recusa nomeada `guess_outside_slice` nesta fatia) |
| `sum_term(e)` `sum_index(e)` `sum_lower(e)` `sum_upper(e)` | 1 | [SUM-PROD-EXP] acessores de nó `sum` não avaliado (recusa se `e` não for nó `sum`); `product_*` são TU-locais e não expostos |
| `assumptions(rel, ...)` `ask(pred[, H])` `assuming(H, expr)` | 1+ / 1–2 / 2 | [ASSUMPTIONS-REPL] hipóteses guardáveis como lista de relações, consulta por grafo de diferenças (transitiva, `true`/`false`/`unknown`) e avaliação sob contexto — ver “Hipóteses guardáveis” abaixo |
| `simplify(e) expand(e) factor(e) together(e) cancel(e) texp(e) treduce(e) numv(e)` | 1 | fronteira algébrica |
| `full_simplify(e) expand_all(e) trig_factor(e) function_expand(e) power_expand(e) complex_expand(e) refine(e) piecewise_expand(e)` | 1 | [EXPAND-SIMPLIFY] família expand/simplify (docs/expand_simplify_replica.md): faces da lib que o REPL não alcançava; `piecewise(cond, valor, ...)` constrói o nó `Piecewise` (condições infix, `otherwise` opcional no fim) |
| `assume`-slot em `simplify`/`full_simplify`/`expand`/`expand_all`/`factor`/`refine`/`power_expand`/`complex_expand` | — | hipóteses da sessão (`assume x>0`, `assume x!=0`) viajam como slot extra de argv, como `intg`; forma-expressão aninhada usa `Assumptions{}` — exceto sob `assuming(H, expr)`, que injeta o contexto de `H` em `simplify`/`full_simplify`/`refine`/`solve` (ver “Hipóteses guardáveis”) |
| `numv(e[,N])` | 1–2 | `[DESIG-REPL/b1-audit]` slot OPCIONAL `N` = dígitos SOLICITADOS (inteiro ≥1); a lib rotula solicitada-vs-efetiva (clamp honesto na precisão da máquina); inválido ⇒ `<numv_digits_invalid>` |
| `n_integrate(f,var,lo,hi)` / `n_integrate(f,[v,lo,hi],…)` | 4 ou 2–9 | quadratura numérica ([UIW/G3]): forma plana LEGADA intacta; RANGES-LISTA R1 (listas completas de 3) ativa o Fubini adaptativo-aninhado da lib — saídas rotulam `[aproximado] <converged>` + witness `origem:machine-approximation` nas condições (molde n_ode/laudos numv); bordas puramente numéricas são DOBRADAS na borda (`0-1`→`-1`; precedente UI-R1/FOLD — dependentes/π intactos); ordem inválida/variável duplicada caem em `<invalid-argument>` GENÉRICO (pedido-de-lib: causa tipada no canal numérico — evidence/uiW_progress.md); forma malformada ⇒ `<n_integrate_range_shape_invalid>` |
| `apart(e[,x])` | 1–2 | apart |
| `eq(l,r)` | 2 | equivalent |
| `solve(eq,x)` / `solve([eq1,..],[x,y])` | 2 | solve (Complete default; argumentos extras ⇒ `<solve_arity>` — [SHC-222]/E1); relações puras `< <= > >=` caem na FACE DE DESIGUALDADES (abaixo); sistema sem NENHUMA equação `==` ⇒ `<solve_requires_relation>` (E1) |
| `reduce(expr, x)` / `reduce([exprs], [vars])` | 2 | Reduce: enunciado lógico único — desigualdade pura (única) resolve via `reduce_inequality` da lib (`include/symmath/inequalities/inequality_solve.hpp`) e dobra as peças em `or` (peça única sai como ela mesma); vazio provado ⇒ CMD imprime `sem solucoes (conjunto vazio provado)` e forma-expressão recusa `<reduce_empty_set>`; equação(s) ⇒ `reduce_equations` da lib; aridade ≠ 2 ⇒ `<reduce_arity>`; recusas de desigualdade publicam o literal da lib (`non_polynomial_inequality`, `relation_is_equation_use_solve`, … — ver docs/reduce_discontinuities.md) |
| `list(a,b,..)` | 1–16 | nó List da biblioteca (ordem literal preservada) |
| `map(f,[e1,..])` | 2 | Map sobre ELEMENTOS de lista (`f` do catálogo confirmado; fora ⇒ `map_head_not_in_catalog`) |
| `apply(g,[a1,..])` | 2 | troca de cabeça: catálogo valida aridade por espécie; identificador-as vira custom_function (alvo não-List ⇒ `apply_fn_target_not_a_list`) — docs/list_map_apply.md |

Atalhos: linha = expressão ⇒ `eval`; `lhs == rhs` no nível zero ⇒ `eq(lhs,rhs)`.

### Formatação de racionais (`rat`) — apresentação apenas

Comando de sessão (sem `:` no prompt de texto; mesmo padrão de `format`):

| comando | efeito sobre fração solta |
|---|---|
| `rat auto` (padrão) | decimal exato de ≤6 casas só se terminar (denominador 2ᵃ×5ᵇ) **e** for estritamente mais curto que `p/q` (empate fica fração); nunca arredonda |
| `rat frac` | sempre `p/q` |
| `rat dec` | decimal exato de ≤6 casas mesmo mais longo que `p/q`; não-terminante fica `p/q` |
| `rat sci` | como `auto`, mas quando o expoente decimal é ≤ −3 ou ≥ 6, usa notação científica (`1/1000000` → `1e-6`); não-terminante fica `p/q` |

A política só afeta frações **soltas** no pretty. Frações dentro de expressões simbólicas (`1/2*x`, `x^(1/2)`) e relações (`x==22/7`) sempre ficam `p/q`, em qualquer modo. Resultados `[aproximado]` usam decimal de 2 casas independentemente do modo. A representação nunca altera o valor interno.

### Causas nomeadas do solve() ([AUDIT-REPL/E1] — bateria exaustiva, evidence/repl_exhaustivo)

Duas recusas que saiam CRUA (`recusado: entrada invalida para esta operacao` SEM `<token>`) agora
carregam causa, com o MESMO status de antes (InvalidArgument) — o único byte visível novo é o token:

- `<solve_arity>` — argc ≠ 2 na forma CMD. ZERO literal novo: o mesmo token já era publicado pela
  rota forma-expressão (`eval(solve(..))`) para o fato idêntico, e a sessão transporta até 4 argv
  ([SHC-222]), então a recusa é do adaptador. Paridade CMD ≡ expressão fechada nesta classe.
- `<solve_requires_relation>` — APPEND-ONLY. Nenhum membro do sistema é equação (`relation_from_
  expression` com `Relation::Equal`): falta a RELAÇÃO que o operador consome, não há problema mal-
  posto. Distinto do literal da lib `relation_not_an_equation` (entrada RELACIONAL sem igualdade,
  ex. desigualdade pura) e do palpite genérico `<solve_unsupported>` ("motor não suporta"). Vale nas
  DUAS rotas, portanto `eval(solve(x,y))` publica o mesmo token do CMD.

```text
solve(x,y)       -> recusado ... <solve_requires_relation>   ; símbolo solto: nenhuma relação
solve(1,x)       -> recusado ... <solve_requires_relation>   ; idem, número solto
solve(x==y,x,y)  -> recusado ... <solve_arity>               ; contrato é aridade 2
solve(x==y,x)    -> [exato] <complete> x=y                   ; CONTROLE: multisímbolo não era o bloqueio
```

Pins: corpus 377 (causa nova nas duas rotas), 378 (aridade CMD), 379 (controles que continuam
funcionando). JUSTIFICATIVA matemática completa em ui/tests/repl_corpus/INDEX.md.

### Face de desigualdades em solve() ([DESIG-REPL/INEQ-FACE] — gap nº6 do audit)

`solve(rel, x)` com relação **pura** `< <= > >=` (sem equação `==` no sistema) resolve por
**amostragem de sinal exata entre pontos críticos enumerados** — zero máquinas novas na lib:
raízes racionais completas via `solve(f==0,x)` (status Complete exigido), amostra racional média
por intervalo, decisão 100% em ℚ (`compare_values`/ordem canônica).

```text
solve(x^2-4>0,x)    -> [exato] <complete> list((x < -2),(x > 2))
solve(x^2-4<=0,x)   -> [exato] <complete> list(and((-2 <= x),(x <= 2)))
solve(x^3-x<0,x)    -> [exato] <complete> list((x < -1),and((x > 0),(x < 1)))
solve((x-1)^2<=0,x) -> [exato] <complete> list((x==1))       ; ponto isolado
solve(5>3,x)        -> [exato] <complete> list(and(>(x,-infinity),<(x,+infinity)))  ; todos os reais
solve(5<3,x)        -> [exato] <complete> sem solucoes (conjunto vazio provado)
```

- Saída: List de átomos/conjunções da AST da casa — reparseáveis pela gramática `cmp`, EXCETO os
  nós Extended ±infinity da linha inteira (borda registrada: o pretty-renderer não relê
  `-infinity`, cai em verbatim honesto — a canônica é sempre correta).
- Laudo de método viaja no canal conditions (`metodo:amostragem_exata_entre_criticos;...`).
- Sistemas MISTOS `[equação, desigualdade]` seguem o motor histórico (filtro por verificação —
  corpus 107/127); sistemas com 2+ relações puras recusam com nome.
- Paridade CMD ≡ forma-expressão: `eval(solve(x^2-4>0,x))` publica a MESMA lista.
- Recusas nomeadas append-only desta face: `non_polynomial_inequality` (família fechada 1 =
  polinômio univariado), `critical_points_not_rational` (raiz real irrational como ±√2 —
  ordenação em ℝ fora de ℚ ainda não existe nesta casa), `critical_points_not_complete`,
  `variable_not_in_relation`, `solve_needs_single_variable`, `inequality_system_unsupported`,
  `relation_neq_unsupported`, `sample_sign_not_decidable` (defesa), `constant_order_not_decidable`.
- Borda conhecida: `at(expr, união-de-desigualdades)` recusa com `at_rule_not_equation` — `at`
  consome regras `xi==valor` (contrato SOLVAL), não relations.

Sessão: `help version format linear|2d|pretty|canonical assume[clear] width N height N clear quit exit`.

## TUDO É EXPRESSÃO (diretriz do dono — lei da casa)

> "O REPL deve reconhecer TUDO como expressão e sempre avaliar uma expressão."

Regra operacional (verificada mecanicamente pelo guard `test_universal_expr`, que percorre a tabela
`SYM_OP_*`/comandos do session.c × catálogo do parser.c × tabela exportada de ops-de-expressão do
adaptador e FALHA listando órfãos):

1. **Toda operação pública é chamável DENTRO de qualquer expressão** — aninhamento livre, sem rota
   especial no avaliador: `solve(intg(u^2,u,0,x)==9,x)`, `diff(intg(sin(u),u,0,x),x)`,
   `at(x^2+1, sol)`, `1+simplify(...)`. O tradutor (`convert_fn`) despacha o nome da operação para
   `eval_expression_op`, que chama a MESMA face C++ da lib que o CMD usa e devolve um `Expression`
   real — por isso funciona em qualquer subárvore (argumentos, somas, expoentes, listas).
2. **Comandos são AÇÚCAR de aridade fixa sobre a forma-expressão.** O contrato argv textual dos CMDs
   permanece funcional (expects intactos); a equivalência comando ≡ expressão está pinada por
   comparação texto-a-texto no teste para os 5 principais ops (diff/intg/simplify/expand/lim). Em uma
   linha cujo PRIMEIRO token é `nome(`, a rotaCMD vence (por isso linhas de expressão pura começam
   com numeral/símbolo/parêntese — ex. `0+numv(2^(1/2))`).
3. **Recusa dentro de expressão carrega causa tipada** no canal qualifier (`intg_no_closed_form`,
   `solve_no_solutions`, `transcendent_not_digitized`, …) — nunca mensagem-falsa de 'nome desconhecido'
   sobre uma gramática que aceitou tudo (DIR-8: ausência ≠ palpite).
4. **solve() como valor**: `solve(eq,x)` dentro de expressão devolve lista canônica de regras
   reparseáveis `xi==valor`; `at(expr,sol)` aplica `expr` em cada regra — um valor por solução
   (≅ Wolfram `f /@ (x /. Solve[eq,x])`). Binding de sessão guarda a RHS avaliada:
   `sol = solve(x^2-2==0,x)` depois `at(x^2+1, sol)`.
5. **[BORDAS-COMANDO] justificadas** (registro vivo em evidence/repl_universal_progress.md §3/§8):
   `dsolve` (argv[0] é nome-de-classe cru + flags estruturadas — sem forma-expressão; o CORPO da EDO
   já é expressão aninhável), `map`/`apply` (cabeçalhos são nomes-de-função, não valores; listas já
   têm literal `[..]`). Sintaxe nativa cobre `eval`/`eq` (`==`)/`list` (`[..]`). Novos comandos sem
   classificação quebram o guard — a regra não envelhece.

### Núcleo matricial — `[UI-FACEMAT/gap7]` (det/dot/matmul/inverse/transpose)

Faces Expressão-própria (sem CMD histórico — mesma classificação de `cross`/`norm`) sobre os dois
l iterais já existentes na gramática: **vetor = lista plana** `[a,b,..]`; **matriz = nested-list
retangular** `[[..],[..]]` (as listas-aninhadas já parseiam; a interpretação como matriz é
DECLARADA por estas cinco faces — a leitura genérica sem tag permanece ambígua por projeto, BUG-07).

```
det([[1,2],[3,4]])        → -2                                  Bareiss exato em Q; cofatores canônicos até dim 3 fora de Q
det([[a,b],[c,d]])        → -b * c + a * d                      composição estrutural SEM fold (política da casa)
dot([1,2],[3,4])          → 11                                  [UI-R1/FOLD BUG-DAS-02] aritmética PURAMENTE
                                                                numérica dobra na borda (RED antigo: `1 * 3 + 2 * 4`;
                                                                simbólicos seguem composition sem reorder)
dot([[1,2],[2,2]],[1,4])  → list(9,10)                          [UI-R1/dot-MxV] paridade WL Dot[{{..}},{vec}]
                                                                (espelho vᵀA também; ambas-aninhadas ⇒ matmul)
matmul(A,B)               → lista-aninhada; cols(A)==rows(B) exigido
inverse([[1,2],[3,4]])    → list(list(-2,1),list(3/2,-1/2)); A·A⁻¹=I fecha exato
transpose([[1,2],[3,4]])  → list(list(1,3),list(2,4))
```

Recusas nomeadas append-only no canal qualifier (dimensões validadas NA borda antes das faces da
lib — `require_square`/`from_rows` da lib trapam em entrada irregular, medido no SPIKE):
`matrix_required` · `matrix_row_not_a_list` (lista rasante) · `matrix_rows_not_uniform` ·
`det_requires_square` · `inverse_requires_square` · `matmul_dim_mismatch` · `dot_dim_mismatch` ·
`dot_element_not_scalar` · `matrix_singular_proved` (singularidade EXATA é prova, jamais publica a
entrada) · `inverse_conditions_unverified` (pivô simbólico não-decidido; precedente
`project_onto_pivot_unverified`). Ausências da lib propagam pelo literal canônico da própria lib.
Append-only adicional da onda UI-R1 (classe BUG-DAS-02 — operadores binários sobre operandos lista
jamais publicam nó inerte; `[1,2]*3` vetor×escalar permanece na forma histórica):
`mul_list_operands_use_dot_or_matmul` · `add_list_operands_no_elementwise` ·
`neg_list_operand_unsupported` · `div_list_operands_no_elementwise` · `pow_list_base_unsupported`.
Pins mecânicos: `test_universal_expr` família `pin_linalg_matrix_core_family`; corpus 241–256
(`ui/tests/repl_corpus`, com GT Wolfram medido).

### Alias `[SQRT-ALIAS]` — `sqrt(a) ≡ a^(1/2)` (gap b9)

Alias DEFINICIONAL no padrão `[LN-ALIAS]`/`[HYP-ALIAS]`: dobra em Pow na borda do tradutor,
nenhum nó/enum novo. Aridade monocular estrita; equivalência pinada: `sqrt(2)` é byte-idêntico a
`2^(1/2)` e `simplify(sqrt(2)-2^(1/2))` → `0`. Aninhável em tudo (`diff`, `intg`, `numv` —
`numv(sqrt(2))` → `~1.414214`). Corpus 254.

### `taylor(f,x,x0,n)` — série de Taylor em torno de x0 (`[TAYLOR-RENAME]`)



Único nome da face: a lib chama de `series()`; x0=0 é o caso Maclaurin. A semântica de `n` é a

DA CASA — truncamento em `O((x−x0)^n)` (limite exclusivo, não a convenção WL inclusive-da-ordem):

`taylor(exp(x),x,0,3)` → `1 + x + 1/2*x^2` (pin corpus 371). Aninhável em tudo

(`simplify(1+taylor(cos(x),x,0,3))` → `2 - 1/2*x^2`; geométrica `taylor(1/(1-x),x,0,4)`

→ `1 + x + x^2 + x^3`). Recusas nomeadas: `taylor_arity` · `taylor_order_not_positive_int` ·

`taylor_absent`.

### Faces de complexos `[AUDIT-a11/FACES-CX]` — `conj(z)` e `abs_c(z)` (gap a11)

Faces Expressão-própria das portas pontuais já públicas da lib (`algebra/complex.hpp:
complex_conjugate/complex_abs`; nó Complex circula desde D28/D29 — só falta a face). Convenção
audit §5 linha a11; ≅ `Conjugate[]`/`Abs[]` da WL sobre complexos. Exatos em Q(i), sem aproximação:

```
conj(3+4*i)     → 3-4i         inverte a parte imaginária (CM01–CM05 distribuem sobre /
                              soma/produto/potência inteira de operandos redutíveis)
conj(2)         → 2            reais são ponto fixo do conjugado
conj(conj(3+4*i)) → 3+4i       involução (pin de composição)
abs_c(3+4*i)    → 5            |z| = sqrt(re²+im²); quadrado perfeito → RACIONAL EXATO (ternário 3-4-5)
abs_c(1+i)      → 2^(1/2)      fora de quadrado perfeito → forma simbólica √2 exata (≅ Sqrt[2] da WL)
```

Fora do alcance reconhecido (ex. `conj(2+x)` sem conhecimento de domínio) a lib devolve AUSÊNCIA e
a borda publica recusa nomeada `<conjugate_out_of_scope>` / `<complex_abs_out_of_scope>` — nunca z
mudo fingindo conjugação (ausência sobre palpite). Aridade estrita: `conj_arity`/`abs_c_arity`.
Catálogo 67→69 funcs (bump PROPOSITAIS). Corpus 374–376. Sem CMD histórico — Expressão-própria
como grad/det; aninhamento sob aritmética estrutural segue a política da casa (simplificação de
somatórios Q(i) é papel de complex_expand, ainda sem face — registrado, não improvisado aqui).

### Faces `[REPL-COV]` — autovalores, LP, polinômios, numéricas e séries

Faces Expressão-própria sobre faces públicas da lib que não tinham comando (medidas
inalcançáveis pelo REPL; cobertura só-REP de `eigen.cpp` estava a 16%). Sintaxe e
recusas nomeadas; detalhes e exemplos em `tools/repl_coverage_test.py` (490 casos):

```
eigenvalues([[1,2],[2,1]])        → list(-1,3)              um por par; multiplicidade via repetição
                                    (ordem de structural_order da lib)
eigenvectors([[2,0],[0,3]])       → list(list(1,0),list(0,1))  primeira base de cada par; base vazia
                                    (ausência geométrica honesta) ⇒ <eigenspace_basis_unproven>
charpoly([[2,0],[0,3]], x)        → (x - 5) * x + 6         det(x·I − A); recusa <charpoly_requires_square>
                                    se não-quadrada, <charpoly_variable_not_symbol> se a variável não é símbolo
lp_minimize([3,2], [[1,2],[2,1]], [6,8], [at_most, at_most])
                                  → list(list(0,0),0)        list(solução, valor do objetivo); sentidos são
                                    símbolos at_least/equal/at_most; maximize nega o custo; status não-ótimo
                                    ⇒ recusa <infeasible>/<unbounded>/<not-supported> (literal da lib)
gcd(x^2-1, x^2-3*x+2)             → x - 1                   polynomial_gcd; inteiros via igcd (gcd(12,18) → 6)
numerator(x/(x+1)) / denominator   → x / x + 1              ausência ⇒ <fraction_part_absent>
degree(x^3+2*x, x)                → 3                       tríestado: <degree_not_polynomial> / <degree_zero_polynomial>
coefficient(x^3+2*x, x[, n])      → 2                       ausência ⇒ <coefficient_absent>
collect(x^2+3*x+2*x^2, x)         → 3*x^2 + 3*x
part(x+2, 1) / part([10,20,30], 2) → x / 20                 Index::position base 1; <part_index_out_of_range>
                                    fora de alcance; <part_index_not_integer> fora de ℤ
groebner([x+y-3, x-y-1], [x, y])  → list(list((x==2),(y==1)))  equações nuas viram == 0; base [1] ⇒ list() (vazio provado)
find_maximum(-x^2+3, x)           → 3                       espelho de optimize (valor, rótulo honesto)
roots_system([x^2-1, y^2-1], [x, y]) → list(list(-1,-1),...)  produto cartesiano; 1 polinômio ⇒ lista de raízes
ndsolve(y, y, x, 0, 1, 1)         → list(list(0,1), list(1/10, ...), ...)  RHS y'=f(x,y) em y/x puros;
                                    list de pares [x_i, y_i] (sistemas: [x_i, y_i, z_i])
ode_series([1, 0, 1], [A, B])     → A + B*x - 1/2*A*x^2 + ...  Σ c_k·y^(k) = 0 em série; 3º arg opcional [ponto, termos]
logistic(1, 10)                   → y = 10/(1+C1·e^{-x})    família canônica verificada por substituição
transform(0+x, algebraic)         → x                       conjuntos: algebraic|polynomial|rational|trigonometric|
                                    complex|special_function; desconhecido ⇒ <transform_ruleset_unknown>
```

Nomes de função especiais agora no catálogo: `zeta`, `polygamma`, `binomial`
(dobra exata para inteiros 0≤k≤n≤2000), `harmonic_number`, `zeta_deriv`, e os
aliases definicionais `sec`/`csc` (padrão `[HYP-ALIAS]`, fábricas da lib).
`numv(si(x))`/`numv(ei(x))` digitizam (Si corrigido: a recorrência antiga era a do
sin; Ei por série + fração continuada de Lentz p/ x<−12).

### Cálculo multivariado — `[UI-R1/MULTIVAR]` onda R1 (grad/jac/hess/divergence/curl/scalar_curl/classify_critical_point)

Faces Expressão-própria das 8 portas do SPRINT-1 lib (`include/symmath/calculus/vector_ops.hpp`),
sintaxe conforme moldes N1.4/N2.4/N10.4 de `docs/design/api_propostas_calculo.md`: variáveis como
lista literal `[x,y,..]`; campos vetoriais como lista `[F1,F2,..]`; matrizes como listas-aninhadas
(convenção UI-FACEMAT). Sem CMD histórico — mesma classificação de cross/norm/matriz.

```
grad(x^2*y + sin(x*y), [x, y])   → list(2*x*y + cos(x*y)*y, x^2 + cos(x*y)*x)   GT w2b_grad
jac([x^2*y, x*y^2], [x, y])      → list(list(2*x*y,x^2),list(y^2,x*2*y))        GT D[{..},{{x,y}}]
jac(x^2*y,[x,y])                 → linha única por CONVENÇÃO declarada no header da lib
divergence([y*z,x*z+2*y,x*y],[x,y,z]) → 2                                       ESCALAR desembrulhado (GT Div)
curl([-w*y,w*x,0],[x,y,z])       → list(0,0,w - (-1*w))                         ≅ GT {0,0,2*w} (composição sem fold: política estrutural)
hess(x^3*y+y^2,[x,y])            → list(<H aninhada>,verified_symmetric)        certeza viaja COMO DADO
hess(x*y*(x^2-y^2)/(x^2+y^2),[x,y]) → Ex 6.7: reported_unverified COM as mistas legítimas apresentadas;
                                     nesta borda a forma crua excede SYM_UI_MAX_TEXT (256): publica
                                     <text_capacity_exceeded> (characterization pin 311; pedido-de-lib registrado)
scalar_curl(x^2,y^3,x,y)         → 0                                             ∂ₓq−∂ᵧp pré-Green (GT medido)
classify_critical_point(x*y,[0,0],[x,y])         → list(saddle,0)               átomo canônico + f(p)
classify_critical_point(x^4+y^4,[0,0],[x,y])     → list(degenerate,0)           trio Thm 7.9 pinado
classify_critical_point(y^2+x,[0,0],[x,y])       → list(not_a_critical_point,0)
classify_critical_point(1/(x*y),[0,0],[x,y])     → unverified                   polo não-reducível: ausência honesta
```

Componentes dobrados quando PURAMENTE numéricos (gate `fold_if_pure_numeric`, classe BUG-DAS-02
fechada nesta onda); composições simbólicas seguem na forma estrutural (política det/dot).

Recusas nomeadas append-only no canal qualifier:
- aridade por face: `grad_arity` · `jac_arity` · `hess_arity` · `divergence_arity` · `curl_arity` ·
  `scalar_curl_arity` · `classify_critical_point_arity`;
- forma de entrada validada NA borda antes das faces da lib (classify REJITA/trapa em dims erradas —
  política idêntica ao require_square de det, medida com sonda em evidence/uir1_wt/trap_probe.cpp):
  `vars_not_a_list` · `vars_not_symbols` · `classify_point_not_a_vector` · `classify_point_dim_mismatch`;
- SEMÂNTICA propaga o literal canônico da PRÓPRIA lib verbatim: `vector_field_not_a_list` ·
  `vector_ops_empty_vars` · `vector_field_length_mismatch` · `curl_needs_3_vars` · motivo próprio do
  componente bloqueado (fallback failure_kind_name — precedente angle_cos);
- `scalar_curl_absent`: qualquer derivada fora das regras contamina o TODO (ausência ≠ palpite,
  paridade de comunicação de `<differentiate_absent>`).
Characterization pins (fila OAD-103 registrada como pedido-de-lib): componente fora das regras de
derivação ainda cai em `<not-supported>` genérico (medido: grad(abs(x),[x]), hess([x,y],[x,y])).
Pins mecânicos: test_universal_expr família `pin_multivar_faces_family`; corpus 306–326 + 330–334.

## Hipóteses declaradas (`assume`) — peça 1 da missao de hipóteses

```
assume a > 0        ; declara 'a positivo' (rhs == 0 vira positive(), forma mais forte)
assume b != 0       ; declara 'b nao nulo'
assume t < 1        ; relacao generica
assume              ; lista o que esta declarado (ausencia e nomeada: "nenhuma declarada")
assume clear        ; limpa tudo

'=' NÃO é vocabulário de hipótese: fixar valor é binding (`a = 1`), e a recusa aponta isso em vez de
repetir a lista. Medido: `a=9` + `intg(1/(x*x+a),x)` publica `1/3 * arctan(1/3 * x) + C`; enquanto
hipóteses declaram RELAÇÕES (>, <, !=) que portas as consultam.
```

Gramática desta fatia: `nome OP numero|nome`, com OP ∈ {`>`, `<`, `!=`}. Nada de aritmética no lado
direito e nenhuma inferência: só o que foi escrito existe — mesma disciplina das hipóteses da
biblioteca. Sintaxe inválida vira `erro[sintaxe] coluna N`; capacidade estourada vira
`erro[tamanho]` (limite `SYM_UI_MAX_ASSUMPTIONS`, padrão 8), nunca substituição silenciosa.

Transporte: as hipóteses viajam como **slot extra de argv** nas portas que já aceitam `Assumptions`
(`integrate`/`integrate_definite`), então `intg(f,x)` + hipóteses vira argc 3 e `intg(f,x,lo,hi)` +
hipóteses vira argc 5. O adaptador converte em `positive/greater/less/nonzero` e recusa spec mal
formada pelo canal nomeado de entrada inválida.

**Estado honesto do efeito:** nenhuma regra de integração RESOLVE ainda com estas hipóteses —
`verified_primitive(expr,var)` recebe apenas expressão e variável. O que mudou na peça 2b é a
RECUSA: ela passou a nomear o que falta, distinguindo as duas situações em vez de dizer tudo como
"não suportado".

### Causas nomeadas de recusa (`<qualifier>` na mensagem)

| ocorrencia | qualifier | leitura |
|---|---|---|
| bordas simbólicas que não dobram em racional | `symbolic_bounds_not_rational` | falta redução das bordas |
| primitiva ausente, caso desconhecido | *(sem qualifier)* | ausência de nome não vira texto inventado |
| denominador quadrático com parâmetro, sinal nunca DETERMINADO (nenhuma declaração, ou predicado que só o menciona — ex. `assume b != 0`) | `quadratic_sign_undetermined` | declare o sinal (`assume a > 0` / `assume a < 0`) |
| denominador quadrático com parâmetro e sinal **negativo declarado** (`assume a < 0`, literalmente) | `negative_parameter_branch` | família log/artanh; sob domínio Real a linha existe (peça 2b) — este nome sai quando falta regra para ESTE formato |
| hipótese declarada e mesmo assim sem regra | `quadratic_rule_absent` | ausência de REGRA proponente (não de verificação) |
| substituição formal publicada | `formal_substitution` | não é recusa: expressão condicional |
| argumento-de-ordem de `diff` não é inteiro positivo (`diff(x,x,x)`, `diff(f,x,y)`) | `diff_order_not_positive_int` | paridade CMD≡expressão ([UIW/G1]): as duas portas publicam o MESMO literal; characterization cru anterior pinado em 330 foi re-pinado legitimamente. Pedido-de-lib registrado: canal tipado na lib para esta causa (hoje vive só na borda) |
| faixas de dependência INVERTIDA em ranges-lista (`intg(x*y,[y,0,x],[x,0,1])`) | `iter_range_inverted` | literal VERBATIM da lib (IntegrationRefusal); recusa nomeada nas duas portas — o valor condicional mudo (1/4·x²) deixou de ser publicado (E6 §5.2 pin RED-first atendido) |
| variável de faixa DUPLICADA (`intg(f,[x,0,1],[x,0,2])`) | `duplicate_range_variable` | literal VERBATIM da lib (append-only SPRINT-2/L1) |
| forma de range malformada no modo ranges-lista | `intg_range_shape_invalid` | lista ≠3 elementos (R1)/≠2 (R2), mistura R1+R2, slot '@' no modo ranges — validação de FORMA na borda; matemática continua sendo da lib |

Dois incidentes medidos dentro desta classe, ambos corrigidos: devolver `mentioned` no lugar de
"detectado" fazia a recusa SEM hipótese cair sem nome — justamente o caso que mais precisa dele; e o
literal `quadratic_param_sqrt_unsupported` tem 32 bytes exatos num canal de 32 com NUL, chegando
TRUNCADO na tela ("...supporte>"). Há pin de comprimento para a classe não voltar a se cortar.

```
> intg(1/(x*x+a),x)          -> recusado ... <quadratic_sign_undetermined>
> assume a > 0
> intg(1/(x*x+a),x)          -> recusado ... <symbolic_sqrt_unverified>
```

### Peça 2a entregue: radices simbólicas RESOLVEM (com hipótese positiva)

A incapacidade alegada no parágrafo acima estava ERRADA e foi corrigida por medição. O provador de
radicais do módulo calculus prova identidades em Q(átomos)[S]/(S^q−b) — ele já verificava
d/dx[(1/√a)·arctan(x/√a)] ≡ 1/(x²+a), inclusive na forma generalizada N/(A·u²+p) com k=3, m=2, N=5.
O que faltava era a **linha proponente**, não o verificador. Entrou `row_atan_radical`:

```
∫ N/(A·u² + p) dx = N · atan(√A·u/√p) / (√A·m·√p)   sob domain Real + positive(p)
  A = k² racional quadrado perfeito; u afim com inclinação m ≠ 0; p livre de x
```

Medidas após a mudança (domínio Real declarado pelo adaptador nas duas faces):

```
assume a > 0 ; intg(1/(x*x+a),x)     → [exato] arctan(a^(-1/2) * x) * a^(-1/2) + C
assume a > 0 ; intg(1/(x*x+a),x,1,2) → [estado-desconhecido] <formal_substitution> F(b)-F(a)
intg(1/(x*x+a),x)                    → recusado <quadratic_sign_undetermined>
assume a < 0 ; intg(1/(x*x+a),x)     → recusado <negative_parameter_branch>
assume b != 0; intg(1/(x*x+b^2),x)   → [exato] arctan(b^(-1) * x) * b^(-1) + C  (DEC-29 alcançável)
intg(1/(x*x+4),x)                    → [exato] 1/2 * arctan(1/2 * x) + C         (inalterado)
```

Duas correções de honestidade vieram junto: (1) o literal `symbolic_sqrt_unverified` deixou de ser
verdade e virou `quadratic_rule_absent`, reservado ao caso real — hipótese declarada e ainda assim sem
regra proponente (ex.: lead não-quadrado-perfeito); (2) a face definida buscava a primitiva **sem** as
hipóteses nem as opções do chamador, então `intg(f,x,lo,hi)` recusava onde `intg(f,x)` já resolvia — as
duas faces agora usam o mesmo `IntegRun`. Lote de 14 integrais medido antes/depois: byte-idêntico.

### DEF-REAL: premissa declarada decide o rótulo

Antes: `assume a > 0` + `intg(1/(x*x+a),x,1,2)` publicava `<formal_substitution>` com
`dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)`. Isso era
**demais para baixo**: com `positive(a)` declarado e denominador da forma A·u²+p (A racional positivo,
p positivo por hipótese) não existe zero real — a soma de termos não-negativos com ao menos um
estritamente positivo é estritamente positiva. Logo a primitiva confirmada pelo oráculo vale em toda a
reta e a FTC fecha inteira.

```
assume a > 0 ; intg(1/(x*x+a),x,1,2)
  → [exato] arctan(2 * a^(-1/2)) * a^(-1/2) - arctan(a^(-1/2)) * a^(-1/2)
    condicoes: positive(a)          ← a premissa VIAJA com o resultado

assume b != 0; intg(1/(x*x+b^2),x,1,2)   ← só nonzero(b): o denominador PODE se anular
  → [estado-desconhecido] <formal_substitution> ... dominio_real_nao_provedo   (continuou honesto)
```

Controle numérico independente: `intg(1/(x*x+9),x,1,2)` publica `1/3 * arctan(2/3) - 1/3 * arctan(1/3)`
= 0.08875068…, exatamente a substituição a = 9 na forma simbólica acima (comparado fora do motor).

### Peça 2b entregue: a família logarítmica para u² − q

Com o sinal DECLARADO, o denominador quadrático resolve nas duas famílias — atan quando o termo livre é
positivo, log quando é negativo. Medido antes de escrever a linha: o provador de radicais prova
d/dx[(1/(2√q))·(log(u−√q) − log(u+√q))] ≡ 1/(u²−q), bruto e pós-expand, então a proposta passa pelo
mesmo oráculo das demais linhas.

```
assume q > 0 ; intg(1/(x*x-q),x)   → [exato] 1/2 * q^(-1/2) * (log(x - q^1/2) - log(x + q^1/2)) + C
assume a < 0 ; intg(1/(x*x+a),x)   → [exato] ... log(x - (-1*a)^1/2) - log(x + (-1*a)^1/2) ... + C
assume q > 0 ; intg(5/(x*x-q),x)   → [exato] 5/2 * q^(-1/2) * (...) + C      (numerador constante escala)
intg(1/(x*x-q),x)                  → recusado <quadratic_sign_undetermined>   (sem declaração: não chuta)
```

Duas formas de entrada, porque as duas são naturais: `u² − q` com `positive(q)` e `u² + a` com `a < 0`.
Coeficiente não-mônico fica FORA desta fatia (ausência nomeada permanece).

Honestidade de rótulo mantida: em [0,1] com q=4 os argumentos dos logs são negativos, logo
`intg(1/(x*x-4),x,0,1)` continua recusando `<closed_form_not_certified>` — a engine não usa valor absoluto
dentro do log e não inventa continuação complexa. Controle externo independente: a primitiva numérica
`(1/4)(ln|x−2| − ln|x+2|)` dá F(1)−F(0) = −0.27465307… , coerente com a forma publicada na indefinida. — pertence à família
log/artanh, e publicar atan ali seria afirmação falsa.

### Diagnóstico dentro dos argumentos de chamada

Os argumentos de `solve(...)`, `intg(...)` etc. são expressões e passam pela MESMA gramática da linha
antes de gastar uma chamada de motor. Medido antes: `solve(1/ln(2*x+1)==0,x)` respondia
"recusado: entrada invalida para esta operacao", achatando o que o parser já sabia. Agora:

```
solve(1/ln(2*x+1)==0,x)  → erro[nome-desconhecido] coluna 9: unknown function name; ...
solve(sinng(x)==0,x)     → erro[nome-desconhecido] coluna 7: ... (sin)      ← sugestão por distância
```
`ln` não é vocabulário: o catálogo fechado tem `log`. Ausência de candidato próximo não vira palpite.

### Rótulo de conjunto-vazio-provado

`solve` com conjunto vazio PROVADO publica `[exato] <complete> sem solucoes (conjunto vazio provado)` +
condições. Antes saía `[estado-desconhecido]` ao lado de "conjunto vazio provado": a apresentação
afirmava ignorância onde o motor entregou prova. O flag de certeza significa "o motor garantiu forma
exata fechada", e a prova de vaziedade é isso sobre o conjunto — o texto continua dizendo o que foi
provado, nunca um mudo "zero soluções".

### EDO por EQUAÇÃO: `dsolve(D(y,x,2)+y==0, y)`

Arbitragem do dono: **`D(f(x),x)` é a primeira derivada formal** e `D(f,x,n)` a enésima. A conversão
produz o nó de derivação da biblioteca — nunca um valor calculado — porque numa EDO a derivada da
dependente é FORMAL até a classe ser resolvida; avaliá-la a zeraria e destruiria a estrutura que o
classificador consome. Quem quer valor computado continua tendo `diff()`.

**Segunda arbitragem (relato na tela: `y'' + 0.4*y == 0`)**: o apóstrofo NÃO entra na gramática —
`D(y,x,2)` é a forma canônica da casa para derivadas em EDO. Apóstrofo exigiria escolher uma variável
independente implícita (chute de dispatch, recusado pelo contrato) e criaria uma segunda sintaxe para o
mesmo objeto. O parser responde erro de sintaxe honesto na coluna do `'`; não há açúcar `y'`/`y''`.

```
dsolve(D(y,x,2)==sin(x), y)   → [exato] <direct>      -sin(x) + C1 + C2 * x^1
dsolve(D(y,x)-y==x, y)        → [exato] <constcoef>   exp(-1 * -1 * x) * (C1 - exp(-1*x)*x - exp(-1*x))
dsolve(D(y,x,2)+y==0, y)      → [exato] <constcoef>   C1*cos(x) + C2*sin(x) ...
dsolve(D(y,x)^2+y==0, y)      → recusado <nonlinear_dependent_term>
dsolve(sin(y)==0, y)          → recusado <no_derivative_terms>
```
A classe DETECTADA viaja no qualifier: quem lê sabe qual forma o motor assumiu. Classes ligadas por
sintaxe são três (`direct`, `constcoef`, `linear`); fora delas a recusa diz o que foi visto. As formas
por nome de classe continuam funcionando exatamente como antes.

Cinco defeitos medidos nesta fatia (todos com pin):
- **sinal do lado direito**: `eq = (parte com a dependente) + (parcela livre) = 0` implica
  dependente = −parcela_livre; passar a parcela sem inverter publicava a família da equação trocada
  (`D(y,x,2)==sin(x)` saía com cos/sin do lado errado em vez de −sin(x)+C1·x+C2).
- **ordem das classes**: `y''=sin(x)` tratado como coeficientes constantes publicava ruído `exp(0*x)` e
  um `+x` espúrio; integração direta vem primeiro e dá a resposta limpa.
- **normalização prematura**: `expand()` sobre o nó de derivação reescrevia a estrutura emandava a forma
  nonlinear ao núcleo como outra coisa; a normalização aritmética fica termo a termo, nas mãos do
  classificador. Notas de recusa foram encurtadas para caberem inteiras nos 32 bytes do canal.
- **produtos aninhados**: `dsolve(D(y,x,2)==4*y,y)` guardava `mul(-1,mul(4,y))` e o laço via UM fator, caindo
  em `nonlinear_dependent_term` sem razão; achatar produtos é identidade algébrica, não decisão nova.
- **use-after-free na varredura** (a mesma classe corrigida em `b39742f`, reproduzida por mimicria): a
  worklist empilhava `&arg` de `node.args()`, que devolve vector POR VALOR — veredicto oscilava entre
  execuções. Carregamos Expressões por valor nos dois sítios (classificador e detector transcendental).
- **coeficientes decimais e raízes irracionais**: `0.25` é EXATO aqui (`eval(0.25)` = 1/4), logo
  `y''+0.25y=0` fecha em `cos(x/2)`,`sin(x/2)`; já `0.4` e `0.1` exigem √(2/5) e √(1/10),irracionais — o
  núcleo declara ResourceLimit e a borda passa a nomear o motivo: `<irrational_characteristic_root>`. O
  veredicto continua recusa; só o nome aparece. A poda de parcelas nulas (`*0`) tem recuo seguro: se falhar
  em qualquer forma, a família original é publicada intacta — apresentação nunca derruba resultado provado.

### Fixação POST-HOC de constantes: `fix(family, x0, y0[, y'(x0)])`

`dsolve(eq, y)` sem condições publica a família geral e deixa `_` com a forma
pretty dela (antes, `_` ficava sem valor). `fix` fixa as constantes da família
já calculada (`symmath::fix_constants`) avaliando-a e suas derivadas nas
condições — sem re-resolver a EDO:

```
dsolve(D(y,x,2)+y==0, y)  → [exato] <constcoef> cos(x) * C1 + sin(x) * C2
fix(_, 0, 1, 0)           → [exato] <determined> cos(x)
fix(_, 0, 1)              → recusado <fix_underdetermined>
fix(C1*x+C2, x, 0, 2, 3)  → [exato] <determined> 3 * x + 2
```

A variável é inferida da família (símbolo livre único fora das constantes
`C<k>`/`C#k`) ou explícita (`fix(family, x, x0, y0, ...)`). Vereditos:
`determined` (núcleo vazio), `fix_underdetermined` (família preservada),
`fix_inconsistent` (provado na RREF exata); dependência não-linear (`C1^2`)
recusa `fix_nonlinear_constant` e `0^0` recusa `fix_zero_pow_zero` (DEC-13).

### Raiz característica irracional em EDO de segunda ordem

Arbitragem do dono: **raiz irracional não é condição de falha** — a base deve ser construída simbolicamente
e a prova continua sendo a de sempre (resíduo identicamente zero). Entrou então a construção direta de
segunda ordem (`ay''+by'+cy=0`, Δ=b²−4ac em aritmética racional exata):

```
dsolve(D(y,x,2)-2*y==0,y)     → [exato] exp(-1 * 2^1/2 * x) * C1 + exp(2^1/2 * x) * C2   ✔ resolvido
dsolve(D(y,x,2)+4*y==0,y)     → [exato] sin(2*x)*C2 + cos(2*x)*C1                        ✔ inalterado
dsolve(D(y,x,2)+2*y==0,y)     → parcial ... <trig_residual_unproved>                     ✔ causa verdadeirа
```
O caso Δ>0 fecha porque as exponenciais com `pow(Δ,1/2)` canonicizam no resíduo.

**Atualização (EDO-2A/DEN)**: o par conjugado (Δ<0) também FECHA. O bloqueio registrado abaixo era
sintoma de um defeito de construção, não falta de provador: `inv_2a = 1/(2a)` era montado como
`(den·2)/num` em vez de `den/(num·2)` — para a=1 devolvia 2 onde deveria ser 1/2, então β (e α=−b/2a)
saía escalado por 4 e o resíduo do par conjugado nunca provava. Como a casa só publica sob prova,
a tentativa direta falhava silenciosamente e a recusa caía no caminho genérico; os pins de veredicto
não viam nada porque o resultado final continuava correto nos casos de raiz racional. Correções:
`inv_2a` exato, β/shift num radical só (`√(−Δ/(2a²))`, apresentação limpa sem `pow(8,1/2)·1/2`),
desistência para o genérico quando `|Δ|/(2a²)` tem raiz racional (casos limpos mantêm a forma antiga),
expoente sem parcela nula `add(0,…)` quando b=0, e a poda da borda reconstruindo cada tipo pelo seu
próprio construtor (antes apagava cabeçalhos de função — `<fn-sem-cabecalho>` medido em y''−2y=0).
Pins trocados de RECUSA para FECHAMENTO (`test_regressions_c45`, suite `ode_families`):

```
dsolve(D(y,x,2)+0.4*y==0,y)   → [exato] sin(2/5^1/2 * x)*C2 + cos(2/5^1/2 * x)*C1   ✔ fechado
dsolve(D(y,x,2)+0.1*y==0,y)   → [exato] … pow(1/10,1/2) …                          ✔ fechado
```

Lição registrada: pin de VEREDICTO sozinho não vê defeito de caminho interno quando uma rota de
recuo mascara o resultado — o novo pin compara a FAMÍLIA canônica com prova de resíduo.

**Varredura inteira vs fracionária nas demais famílias** (pedido do dono após EDO-2A/DEN): a mesma EDO
escrita com coeficiente INTEIRO, DECIMAL ou FRACAO produz familias IDENTICAS (pin DSOLVE/RAT-INT em
`test_regressions_c45`): `+4*y` ≡ `+4.0*y` ≡ `+8/2*y`; `-2` ≡ `-2.0` (raiz real irracional); envelope
b≠0 com `1` ≡ `2/2`; `separable 2*x` ≡ `4/2*x`; `linear 2` ≡ `4/2`; `exact 4x,4/2y` = `4x dx+2y dy` →
2x²+y². Decimal é EXATO na casa (0.4 = 2/5), logo não existe semântica paralela entre as formas — e a
aritmética das faces estruturadas (integrante, primitivas, potencial) confirmou-se simétrica. Permanecem
recusas FUNCIONAIS honestas, não assimetrias racionais: `bernoulli` (capacidade ausente) e `constcoef`
de ordem ≥3 com raízes irracionais (construção direta é segunda ordem; recusa nomeada).

Duas correções estruturais vieram junto: `spec.qx` zero normalizado para AUSÊNCIA (a biblioteca escolhe
homogênea/não-homogênea por `is_null()`, não por valor — antes `y''+2y=0` ia para variação de parâmetros),
e o diagnóstico distingue hoje `trig_residual_unproved` de `real_root_residual_unproved`.

### Recusas e valores de `solve`

Duas medições vieram da mesma tela do dono:

```
solve(ln(2*x+1)==0,x)   → recusado <transcendental_unsolved>   (antes: "nao suportada" sem causa)
solve(exp(x)==1,x)      → x=log(1)                             (antes: forma aninhada ilegível; em uma
                     versão intermediária, "x=" MUDO — bug de buffer dimensionado pela forma
                     normalizada e preenchido com a bruta)
solve(x^2-1==0,x)       → [exato] <complete> x=-1 / x=1        (inalterado)
```
A causa da recusa é diagnosticada sobre a FORMA do input (presença de Log/Exp/arco-trig/etc.), nunca sobre
resultado inventado: equação algébrica continua caindo nas regras completas. O literal tem 23 bytes porque
32 exatos já chegou TRUNCADO neste canal (lição registrada duas vezes).

**Inequações continuam fora da gramática**: `solve((2*x+1) > 0, x)` responde erro de sintaxe, não recusa
nomeada — `>` e `<` não são operadores desta linha (registrado em "NÃO suportado"). Resolver inequação é
capacidade própria (análise de sinal por intervalos), ainda não ligada.

### `ln` é alias de `log`

Segundo relato na tela: a notação matemática corrente para logaritmo natural é `ln` e o catálogo fechado
só conhecia `log`. Aceito como ALIAS — mesma fábrica, mesma prova, nenhuma semântica paralela:

```
eval(ln(x))     → [exato] log(x)
diff(ln(x),x)   → [exato] x^(-1)
eq(ln(2),log(2))→ [exato] <decidido> verdadeiro
```
O catálogo passou de 16 para 18 nomes (D e ln); o pin de contagem do banner foi atualizado de propósito.

### EDO simbólica: `dsolve(classe, dados...)`

A casa **não adivinha classe**: o primeiro argumento nomeia a forma e os demais são os dados
estruturados dela — mesma disciplina de `ode_families.hpp` ("ausência declarada > chute de dispatch").
Cada face usa uma API já provada na biblioteca; o rótulo forte só sai com prova de resíduo zero.

```
dsolve(direct, sin(x), 2)        → y'' = sin(x)                       [exato] <generic> ...
dsolve(linear, 1, x)             → y' + y = x                        [exato] exp(-1 * x) * (C1 + ...)
dsolve(separable, x, y)          → y' = x·y                          relacao implicita + singulares
dsolve(constcoef, [1,0,1], 0)    → y'' + y = 0                       C1*cos(x) + C2*sin(x)
dsolve(exact, 2*x, 2*y)          → 2x dx + 2y dy = 0                 potencial publicado
dsolve(homog, 1+v)               → y' = F(y/x)                       relação em (x,y)
dsolve(bernoulli, 1, x, 2)       → y' + y = x·y²
dsolve(laplace, ...)             → recusado <no_laplace_transform>   capacidade ausente, nomeada
dsolve(banana, 1)                → recusa que LISTA as classes aceitas
```

Três detalhes medidos e tratados nesta fatia:

- **Constantes geradas:** a biblioteca nomeia `C#1`; a gramática da linha não tem `#`, então a
  apresentação caía em verbatim canônico. A borda renomeia para `C1` — alias de identificador GERADO
  pelo motor, nunca símbolo do usuário, e a árvore/prova ficam intactas.
- **Ordem declarada:** `OdeSpec::order` é usado pelo núcleo, não o tamanho da lista; sem `order = n−1`
  a face `constcoef` respondia invalid-argument para `[1,0,1]`.
- **UAF encontrado e corrigido:** `coeffs_list.args()` devolve vector POR VALOR; iterar dois
  temporários distintos causava segmentação fault (medido: exit 139). Copiado uma vez, usado uma vez —
  mesma armadilha já corrigida em `b39742f`.

Resultados implícitos (`==(...)`) saem em forma canônica porque a gramática da linha não tem relações;
isso é limitação registrada, não erro silencioso. Condições e soluções singulares perdidas por divisão
viajam no canal de condições.

## Hipóteses guardáveis: `assumptions()` / `ask()` / `assuming()` `[ASSUMPTIONS-REPL]`

Além das hipóteses da sessão (`assume`, acima), relações podem ser guardadas como
**valor** — uma lista de relações — e consultadas ou aplicadas sem ativá-las:

```text
> H = assumptions(a>b, b>0)[exato] list((a > b),(b > 0))

> ask(a>b, assumptions(a>b))[exato] true
> ask(x>z, assumptions(x>y, y>z))[exato] true
> ask(x>0, assumptions(x>y, y>z, z>=0))[exato] true
> ask(z>0, assumptions(x>y, y>z, z>=0))[exato] unknown
> ask(a-b > 0, assumptions(a>b))[exato] true
> ask(a == c, assumptions(0<b, b<a, a<=c))[exato] unknown

> assuming(assumptions(a>b), refine(sqrt((a-b)^2)))[exato] a - b
> assuming(assumptions(a>0), refine(sqrt(a^2)))[exato] a
> assuming(assumptions(a>b), solve((a-b)*x==1,x))[exato] list((x==(-b + a)^(-1)))
```

Semântica (medida, não proposta): `assumptions(...)` valida que cada argumento é uma
relação e que o conjunto é consistente — inconsistência recusa (`assumptions_requires_relations_and_consistent`)
antes de devolver a lista. `ask(pred, H)` consulta um grafo de diferenças sobre átomos
(símbolos/constantes), com composição transitiva de máscaras `<`/`=`/`>`: o que não for
provável nem refutável sai `unknown` (nunca palpite). `assuming(H, expr)` injeta `H` como
contexto apenas para `simplify`/`full_simplify`/`refine`/`solve` (o contexto é restaurado
depois; outros internos recusam `<assuming_inner_unsupported>`). Relações viram predicados
de sinal sobre a diferença (`greater(a,b)` → `positive(a-b)`), que é o que `refine` usa —
`simplify` sob `assuming` para em `abs(a-b)` por contrato (é `refine` quem dobra sob
hipóteses). Como no `solve` de §8, a forma-lista resultante **não carrega as hipóteses**:
`assuming` é avaliação sob contexto, não proveniência persistida.

Limitações atuais: cadeias `0 < b < a` não são aceitas (escrever `0<b, b<a`); predicados
como `integer(n)`/`real(x)` ainda não são fatos aceitos por `assumptions` (só relações
`cond_*`); `assume(H)` ativando um grupo nomeado e `assumptions()` sem argumentos
consultando o contexto ativo estão fora desta fatia (o verbo `assume` da sessão segue
como está). Acessores `product_*` de `sum_product` são TU-locais e não expostos.

## Padrões: `matchq` / `match` / `cases` / `replace` `[PATTERNS-REPL]`

Réplica do tutorial Wolfram *Patterns* (`docs/patterns_wolfram_replica.md`): o argv de
padrão viaja como **texto cru** (parser dedicado do adaptador sobre `engine/patterns.hpp` —
blanks, `..`, `|`, cabeças arbitrárias `f(x_)` não existem na gramática C99 de expressões).
Comandos-único, sem forma-expressão aninhável (precedente: `dsolve`). Sujeito e template
são lidos por um parser de expressões do adaptador (cabeças arbitrárias viram `custom_function`);
`_`, `x_` no padrão são blanks — a expansão de bindings/`_` da sessão é pulada nestes comandos.

```
matchq(f(a,b), f(x_, y_))          → [exato] <decidido> verdadeiro
matchq(f(a,b), f(x_, x_))          → [exato] <decidido> falso
match(f(a,b,c), f(x__, y_))        → [exato] list((x==list(a,b)),(y==c))  binding de sequência = List
cases([1,0,2,0,3], Except(0))      → [exato] list(1,2,3)
cases([3,4,x,x^2,x^3], x^_)        → [exato] list(x^2,x^3)
replace([f(a,a), f(a,b)], f(x_, x_), p(x_)) → [exato] list(p(a),f(a,b))
```

Gramática do padrão: `x_`/`_` blank; `x__`/`x___` sequência 1+/0+; `x_Rational`, `_Integer`,
`__List` tipados; `f(p, ...)` headed; `p | q`; `x : p` (named); `Except[p]`, `Except[p, q]`;
`p..`, `p...`, `Repeated[p, min, max]` (`Repeated[p, n]` = exato n, divergência documentada);
`Longest[p]`/`Shortest[p]`; `[p, ...]` lista; literais estruturais (`a`, `x^2`, `a+b`).
Template de `replace`: `nome_` é placeholder de binding. Sem match, `match` recusa
`<pattern_no_match>` e `replace` devolve o sujeito intacto. Sem Flat/Orderless.

## Adoções da SPEC — `docs/design/repl_evolution_spec.md` §5 (onda uiW/ui-wave-fecho)

Bloco de decisões para auditoria futura: cada adição cita a recomendação do autor da spec que a
originou. Estado base: 30f0142; medições em `evidence/uiW_progress.md` e probes `evidence/uiW_probe*`.

- **[SPEC-A3/§5-alt-3] `:format standard` = alias EXPLÍCITO um-para-um de `linear`.** Motivo do
  autor: mapear `standard`→`pretty` criaria dois nomes pro mesmo formato e uma colisão muitos-para-um
  silenciosa. Implementado como MESMA branch de `linear` em session.c (zero semântica nova);
  `pretty` permanece o bonito default; a mensagem de erro de `:format` lista os cinco nomes
  (à época; o lote seguinte acrescentou `debug` — hoje são seis, pin no corpus 370).
- **[SPEC-A3/A3-b-i] `:format debug` = alias APPEND-ONLY um-para-um de `canonical`.** O delta da spec
  pedia o nome `debug` mapeado pro dump fn-style (recurso de depuração que já funciona; espelho
  conceitual do FullForm da WL). Implementado na MESMA branch de `canonical` em session.c (zero
  semântica nova; mesma política §5-alt-3 contra muitos-para-um silencioso). Corpus 369 pina
  debug≡canonical com expressao que DISTINGUE os modos (`mul(add(1,x),x)` vs `(1 + x) * x`) e a
  reversibilidade de volta pra `pretty`; corpus 370 pina a mensagem de recusa com os seis nomes.
- **[SPEC-A4/§5-alt-1] alias LONGO `numeric(e[,N])` mantendo `numv` canônico.** O autor discorda de
  aceitar `N[...]`: colide com o espaço de nombres simples, enfraquece o catálogo FECHADO e copia o
  problema de namespace da WL. Implementação: `numeric` entra no catálogo/parser, na tabela de comandos
  e nas tabelas de ops-de-expressão com a MESMA porta de `numv` (padrão [LN-ALIAS] append-only,
  precedentes coth/sech/csch). `N(...)` e `N[...]` viram RECUSA NOMEADA orientativa
  (`use_numv_for_numeric`, guidance "use numv(pi,50)") nas duas rotas de entrada (linha avulsa e
  argumentos de comando); binding declarado de `N` tem precedência (a sessão manda no próprio
  vocabulário). Bônus characterizado: `N[pi]` antes parseava como produto implícito `N * list(pi)`.
- **[SPEC-A4/§5-alt-2] procedência VISÍVEL do setting de precisão — `:precision N | off`.** O autor
  discorda do ":precision mudo" (setting que silently altera numv subsequente): a configuração agora
  (i) imprime confirmação na tela e (ii) cada laudo numv subsequente carrega a fonte —
  `precisao:solicitada=N;fonte:session;efetiva=M` quando os dígitos vêm do setting e
  `...;fonte:explicita;...` quando vem do slot explícito (que sempre vence). Sem setting e sem slot,
  o laudo histórico permanece byte-a-byte (precisão de trabalho da máquina — neutrality registrada).
  Transporte: op NOVO append-only `SYM_OP_SET_PRECISION` (molde do `SYM_OP_DECLARE_FN`; a sessão
  notifica, o motor guarda — nenhum campo novo em `sm_engine`). Re-pins legítimos: goldens 233/234
  (dígitos explícitos passaram a rotular `fonte:explicita`).
- **[UIW/G1–G3] faces E6/n_integrate/diff** documentadas nas seções próprias (tabela de comandos e
  tabela de causas nomeadas acima) — mesma disciplina de rastreabilidade.

## NÃO suportado (registrado, não adivinhado)
- `a := expr` (atribuição) e definição de funções abstratas — erro de sintaxe claro;
  destravar exigiria expor `engine/definitions.hpp` na interface do motor.
- `< > != and or not` em expressões; listas como valor de retorno; matrizes/linalg.
- `sqrt` como função (não existe FnKind na biblioteca; use `x^(1/2)`).

## Erros
Toda mensagem: `erro[CATORIA] coluna N: msg`. Categorias: `sintaxe`,
`delimitador`, `nome-desconhecido`, `aridade`, `profundidade`, `tamanho`. Coluna 1-based.

## Renderização linear (regras por posição)
- ADD: filho direito NEG vira sinal `-` com operando entre parênteses se composto
  (`a-(b+c)`, `a-(-b)`); cadeia esquerda achata (igualdade por associatividade).
- MUL/DIV: filhos à direita exigem precedência estritamente maior (`a/(b*c)`,
  `(a+b)/c`, `a*b/c` reanalisável idêntico).
- POW: base só sem parênteses se atômica (`(a/b)^2`, `(-x)^2` preservados); expoente
  negativo composto ganha parênteses (`x^(-2)`).
- Ida-e-volta: `render_linear(parse(s))` reanalisado produz a MESMA string (testado)
  e a mesma árvore para o corpus curado sem parênteses redundantes; para chains
  puramente associativas (`a+(b+c)`), a forma canônica normaliza a associação —
  documentado em tests/test_render.c.
## Forma legível da saída (`format pretty`) — render_pretty.c

O motor publica a árvore em sintaxe de chamada; `format pretty` reescreve essa mesma árvore em
infix com parênteses mínimos pela precedência. `format canonical` volta ao formato de referência.
O padrão vem de `SYM_UI_PRETTY_DEFAULT` (0 = canônico), então nenhum pin existente muda de bytes.

| canônica | legível |
|---|---|
| `mul(2,x)` | `2*x` → na prática `2 * x` |
| `div(1,add(x,1))` | `1/(x + 1)` |
| `pow(div(a,b),2)` | `(a/b)^2` |
| `neg(add(x,1))` | `-(x + 1)` |
| `add(pow(x,2),mul(-1,pow(a,2)))` | `x^2 - a^2` (produto por −1 vira subtração) |
| `nonzero(add(pow(x,2),mul(-1,pow(a,2))))` | `nonzero(x^2 - a^2)` |

Regras e garantias:
- Precedência no mesmo eixo do renderizador linear (ADD < MUL/DIV < NEG < POW < átomo); soma dentro
  de soma e produto dentro de produto não ganham parênteses (associatividade).
- Escopo: apenas os campos que são expressões (`text`, `conditions`). Rótulos de estado
  (`[exato]`, `<closed>`, `condicoes:`) e o veredicto do motor **não** passam por aqui.
- Falha honesta: qualquer construção não reconhecida devolve o texto original **verbatim**; nunca se
  inventa uma leitura. Limite estrutural estourado segue a mesma regra.
- Reentrante: sem malloc nem estado global (arena na pilha), como o resto do núcleo.

Testes: `tests/test_render_pretty.c` (goldens à mão, contrato de buffer e fallback verbatim) e
`tests/test_regressions_c45.cpp` (ponta-a-ponta contra libsymmath: integral real → `log(x^2 - a^2)`
e condição `nonzero(x^2 - a^2)`).

## Extensoes da missao CLI-complete (ver docs/cli_extensions.md)

Adicoes na camada de SESSAO/REPL (o parser e a gramatica de expressoes acima
permanecem EXATAMENTE como documentado):

- Atribuicao de sessao `nome = expr` ('=' simples no nivel de linha; `==`
  segue sendo equivalencia). Nome colide com catalogo/comandos => recusa
  nomeada. O binding guarda a fonte; referencias expandem recursivamente.
  Excecao designador: em chamadas cuja posicao de variavel denota a variavel
  (`solve(eq,x)`, `diff(f,x)`, `intg(f,x)`, `lim(f,x,a)`, `taylor(f,x,x0,n)`,
  `D(f,x[,n])`, `substitute(f,x,v)`, `grad(f,[x,y])`, ...), o designador vai
  verbatim e seus nomes sombreiam o binding nos demais argumentos — com `x=0`,
  `diff(x^2,x)` e `solve(x*x==0,x)` sao simbolicos (`2 * x`, `x=0`), nao
  `(0)^2`. Declaracoes de funcao `nome = function(v)` nao sao sombreadas.
- `_` = ultimo resultado avaliavel (expressao simples ou eval() com sucesso).
- Continuacao multilinha no REPL: delimitadores abertos => prompt '... ';
  run_line direto continua ESTRITO (linha unica).
- Formas `:cmd` equivalem assem sem dois-pontos; comandos novos: vars, hist,
  banner. Sugestoes de nomes proximos do catalogo em erros
  nome-desconhecido (sufixo de apresentacao; mensagens do parser intactas).
- Modo `smu_adapter -c "codigo"` com multiplas instrucoes (';' / quebras).
