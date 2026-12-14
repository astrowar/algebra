# Achados de interação entre módulos (SymMath)

> **STATUS (higiene documental):** F1–F13 foram triados e corrigidos/ratificados pela campanha
> correcao-interacoes (resumo das entregas no README, parágrafo "implementação completa"). Os
> resquícios deliberados migraram para a fila canônica `docs/TODO.md`:
> F2b separação symbol↔function → **COR-01b** (aguarda decisão humana de superfície pública);
> canal head() cego p/ funções de usuário → **COR-01c** (pendente-coordenação core);
> F6 variáveis no DiffVar → **COR-06**; F7 resíduo de compose_series → **XDO-04**;
> F9 tag de origem List/0×0 → adiada pelo usuário para **DES-01/LONG-03** (nota transversal
> DEC-05); F10 ilha numérica → **DEC-07=B** em execução (**NUM-05**); F12 trap-embarcado → contrato
> ratificado POR DESIGN. A suíte proposta (§integration_* por par de módulos) é BACKLOG NÃO
> executado — os pins relevantes já existem dispersos nos binários de teste dos módulos donos.

Data da investigação: sessão atual. Método: programas probe mínimos compilados e executados
contra `build-f3/libsymmath.a` com `g++ -std=c++17 -I include -I src -DSYMMATH_NO_EXCEPTIONS`.
Nenhum arquivo em `src/` ou `include/` foi alterado; probes descartáveis ficam em `/tmp/probe/`
(p1_equal, p2_head_index, p3_algebra_pipeline, p4_solve_linalg, p5_deriv_limit, p6_series,
p7_matrix, p7b_traps, p8_numeric_id, p9_engine).

Categorias procuradas: (a) perda de informação entre módulos; (b) stubs vizinhos com contratos
opostos; (c) traps vs FailureKind que se anulam; (d) violação de pureza/imutabilidade sob
composição; (e) ambiguidade de índices/tipos.

Legenda de gravidade: **CRÍTICO** = produz resultado matematicamente falso sem sinalizar;
**ALTO** = quebra pipelines inteiros ou torna ausência indistinguível de sucesso;
**MÉDIO** = engana consumidores desatentos, mas há campo estruturado para desambiguar.

---

## Sumário executivo

| # | Par de módulos | Achado | Gravidade | Categoria |
|---|---------------|--------|-----------|-----------|
| F1 | core/expression ↔ engine (todas as comparações) | `operator==` conflaciona +∞/Indeterminate, Numeric distintos e funções custom distintas | CRÍTICO | a |
| F2 | core/head ↔ engine/definitions | `head(nulo)` parece head de Rational; função custom nunca tem head Symbolic → RewriteTable inalcançável via `head()` | ALTO | a/e |
| F3 | algebra/structural ↔ core/index / linalg/matrix | `length()>0` mas `part()/first()/last()` nulos; `numerator/denominator` identidade; políticas opostas de fora-de-alcance (null vs reject) para o mesmo `Index` | ALTO | b/e |
| F4 | algebra/rational ↔ algebra/structural | `cancel_with_domain` devolve condições que nenhum consumidor a jusante sabe receber | ALTO | a |
| F5 | expand ∘ factor ∘ simplify | pipeline idempotente por vacuidade; `factor_list()=={}` vs `factor()!=null` | MÉDIO | b |
| F6 | differentiate ↔ limit/definitions | sobrecarga com regras devolve **nulo** onde irmãs devolvem identidade; `Derivative` perde variáveis; ordem simbólica descartada em silêncio | ALTO | a/b |
| F7 | series ↔ core/expression (BigO) | `series()` registra order sem residual na árvore; `truncate_to_order` não acrescenta O(...); ordens negativas aceitas | ALTO | a/c |
| F8 | solve/linalg ↔ structural | `linear_solve().unique()==true` com `NotSupported`; projeções vazias sem canal de falha; `substitute` não aplica Replacement | CRÍTICO | b/c |
| F9 | linalg/matrix ↔ solver/solve, patterns | `try_matrix` relê List-aninhada de outro módulo (soluções!) como matriz; 0×0 vira nulo na ponte; `replace_part` com índice cru | ALTO | e |
| F10 | numeric/value ↔ solver/numeric | sem conversor BoundedValue→Approximation; `Approximation{}` lê como zero; `bounded_roots` sem FailureKind | MÉDIO | a/c |
| F11 | identifier_generator ↔ expression/definitions | `symbol(id)` aceita `x#0`, `custom_function(mesmo id)` aborta; igualdade de Identifier inclui Origin → regras não pegam pós-renomeação | MÉDIO | c |
| F12 | core/trap ↔ cabeçalhos que prometem exceção | build NO_EXCEPTIONS: todo "lança" documentado vira abort (exit 0xC0000409), sem mensagem nem FailureKind | MÉDIO | c |
| F13 | engine/composition | `compose/nest/map_terms/fixed_point` ignoram os passos sem reportar falha (diferente de transform/rewrite, honestos) | MÉDIO | b |

Detalhes abaixo, cada um com caso mínimo reproduzível e saída observada.

---

## F1 — `expr_equal`/`operator==` conflaciona valores semanticamente distintos
**Pares:** core/expression ↔ engine/rules (cycle_detection), engine/patterns (chaves de cache),
linalg/matrix (comparação de entradas). **Probe:** `/tmp/probe/p1_equal.cpp`.

Saída observada:

```
posinf == indeterminate : 1
neginf == posinf        : 1
approx(0.5) == approx(0.25): 1
f[x] == g[x]            : 1        (custom_function("f",{x}) vs ("g",{x}))
fn_kind de f[x] eh None?: 1
try_fn_kind presente?   : 1        (Some(None) — "é Fn" mas Kind None)
structural_order f vs g : -1       (AQUI sim distingue)
```

Esperado: árvores com `extended`, `numeric_payload` ou `fn_identity` diferentes devem ser
distintas para igualdade estrutural (ou pelo menos `operator==` deveria exigir um carimbo de
"igualdade rasa" nos consumidores). Observado: `Node::extended`, `numeric_payload` e
`fn_identity` são ignorados no `switch` de `expr_equal` (`src/core/expression.cpp:559`).
O comentário em `equivalence.hpp` documenta que `structural_order` inclui esses campos e que
`operator==` os ignora — mas nada impede que motores futuros (detecção de ciclos, dedupe de
padrões, fixpoint) usem `==` e.classifiquem `+∞` como `Indeterminate` e `f(x)` como `g(x)`.

Gravidade: **CRÍTICO** (resultado silenciosamente falso quando implementado).
Nota secundária: `try_fn_kind()` devolve `Some(FnKind::None)` para funções custom — código que
trata "FnKind::None" como catálogo desconhecido confundirá `myfun[x]` com nó malformado.

---

## F2 — `head()` não serve de chave para `RewriteTable`; cabeça de expressão nula parece Rational
**Pares:** core/head ↔ engine/definitions ↔ core/expression(custom_function). Probe: `p2_head_index.cpp`.

```
head(null).kind        : structural type=rational
head(7) == head(null)? : 1                <- AUSÊNCIA vira cabeça "Rational"
head(f(x)).kind        : functional       (f = custom_function("myfun",{x}))
head(f(x)) symbolic?   : 0
rules_for(head(f(x)))  : 0                <- regra registrada sob "myfun" NÃO é encontrada
rules_for(myfun)       : 1
rewrite(f(x),table) failed=1 expr==entrada? 1
```

Dois problemas:
1. `head(Expression())` devolve `Head::structural(NodeType::Rational)`
   (`src/core/head.cpp:59`) — indistinguível da cabeça de `number(7)`. Um despachante que faz
   `head(e)` sem checar `e.is_null()` trata ausência como literal.
2. Definições do usuário prendem-se a `Identifier` (`RewriteTable::with_rule(subject,…)`), mas
   `head()` de uma função custom devolve `Functional(expression)` e nunca expõe
   `fn_identity` como `Symbolic`. O TODO no próprio `head.cpp` admite: "cabecalhos Symbolic devem
   emergir da RewriteTable". Enquanto isso, o lookup planejado (`rules_for(head(e).symbolic_name())`)
   devolve vazio para toda função definida pelo usuário — a tabela fica inalcançável exatamente
   para quem ela existe.

Gravidade: **ALTO**.

---

## F3 — `part()/length()`, `numerator/denominator`, e políticas opostas de fora-de-alcance
**Pares:** algebra/structural ↔ core/index ↔ linalg/matrix. Probes: `p2_head_index.cpp`, `p7b_traps.cpp`.

```
length(list a,b,c)     : 3
part(list,pos(1)) null?: 1      <- índice VALIDÍSSIMO devolve nulo
first(list) null?      : 1
last(list) null?       : 1
part_path(list,{pos1}) null?: 1
denominator(1/2) == 1/2 inteiro? : 1     <- identidade disfarçada de extração
numerator(x+1) == x+1?           : 1
```

(a) **Stub vizinho inconsistente:** `length()` diz 3 para uma lista de 3 elementos enquanto
`part()/first()/last()` devolvem nulo até para índices dentro do alcance. Qualquer pipeline
`for i in 1..length(e): part(e, position(i))` constrói-se sobre a promessa de `length()` e
falha sempre. É divergência stub-vs-contrato: `index.hpp` garante apenas "fora dos limites →
Expression()", o que implica que dentro dos limites algo sai.

(b) **Políticas documentais opostas para o mesmo `Index`:** `index.hpp` define que índice válido
por construção mas fora do alvo é *ausência estruturada*, e que validação pertence a quem extrai.
`Matrix::block/at` REJEITAM coordenada fora do alcance (trap → abort no build NO_EXCEPTIONS,
ver F12). O mesmo valor `Index{Position, 9}` produce `Expression()` em `part()` (lista pequena)
e morte do processo em `m.block(position(9), all())`. Dois módulos, dois contratos, um tipo.

(c) `numerator()/denominator()` devolvem a entrada inteira: `denominator((x²−1)/(x−1))` é a
expressão completa. Consumidores (future `cancel`, `apart`, `together`) que assumirem "o segundo
filho" recebem lixo tipado.

Gravidade: **ALTO**.

---

## F4 — `cancel_with_domain` produz condições que ninguém a jusante consome
**Pares:** algebra/rational ↔ algebra/structural (substitute) ↔ evaluate_numeric. Probe: `p3_algebra_pipeline.cpp`.

```
guarded.conditions.empty(): 1        <- cancel_with_domain SEMPRE sem restrições
domain_restrictions.size(): 0
substitute@x=1 identity? : 1
evaluate_numeric identity?: 1
denominator((x^2-1)/(x-1)) == tudo? : 1
```

O contrato do módulo declara explicitamente o exemplo dourado: `cancel((x²−1)/(x−1)) == x+1`
**sob a condição x ≠ 1**, e o tipo `GuardedExpression` existe "para que o consumidor não possa
descartar um sem o outro". Mas: (i) o stub não registra nenhuma restrição; (ii) mais grave,
**nenhuma API a jusante aceita `GuardedExpression`** — `substitute`, `evaluate_numeric`,
`simplify`, `expand` tomam `Expression` puro. O pipeline completo
`cancel_with_domain → substitute → evaluate_numeric` descarta as condições por construção da
superfície: não existe ponto onde plausivelmente reincidir. Ausência de interface consumidora
é um achado de projeto, não só de stub.

Gravidade: **ALTO** (ao implementar cancel de verdade, o bug já está arquitetado).

---

## F5 — expand∘factor∘simplify: idempotência vazia e stubs que se contradizem
**Pares:** algebra/expand ↔ algebra/factor ↔ algebra/simplify. Probe: `p3_algebra_pipeline.cpp`.

```
expand identity?    : 1
factor identity?    : 1
simplify identity?  : 1
pipeline stable?    : 1        (simplify(expand(factor(expand(p)))) == p)
factor_list(vazio?) : 1        <- "nenhum fator" enquanto factor() != null
```

O pipeline fecha em ponto fixo trivialmente, logo testes de composição deste trio passam por
vacuidade hoje e continuarão passando mesmo se um dos três quebrar depois (todo identity ⇒
qualquer combinação é identity). Pior, dentro do mesmo módulo `factor()` devolve a entrada
(não-nula) enquanto `factor_list()` devolve `{}` — leitura ingênua: "sem fatores". Gate futuro:
`expand(factor(e)) == e` deve valer, mas `factor(expand(e))` geralmente NÃO pode; nada hoje
impede que um devolve fato e o outro silêncio.

Gravidade: **MÉDIO** (gate de stub, mas risco de teste-mudo).

---

## F6 — differentiate: nulo vs identidade entre sobrecargas; Derivative perde variáveis
**Pares:** calculus/differentiate ↔ calculus/limit ↔ engine/definitions. Probe: `p5_deriv_limit.cpp`.

```
differentiate(f,x)         == f ? 1   (identidade — stub "convenção")
differentiate(f,x,3)       == f ? 1
differentiate(f,x,table)   null? 1    <- MESMO módulo, política oposta
limit(null,...): value null=1 status=unknown failure=not-supported
derivative_orders(f,{2,1}) : [2,1,] total_order=3
is_derivative(sym_op)=1 orders extraidas=0 total_order=0  (ordem 'n' ignorada em silencio)
```

Três achados:
1. **(b)** A sobrecarga com `RewriteTable` devolve `Expression()` nulo enquanto todas as irmãs
   devolvem a entrada por convenção de stub. Vizinho (`limit`) recebe nulo sem reclamar. Quando
   implementadas de verdade, as políticas terão de ser unificadas ou documentadas por escrito.
2. **(a)** `DiffVar{variable, order}` existe como entrada de parciais mistas, mas o operador
   canônico `derivative_term(function, vector<long long>)` guarda **só ordens, sem variáveis**:
   `∂³f/∂x²∂y` colapsa em `Derivative[f, {2,1}]` sem saber em relação a quê. Perda de informação
   estrutural entre as duas representações previstas no mesmo módulo.
3. **(a)** Ordens não-racionais (`rebuild(Derivative,{f,list({symbol("n")})})`) são *silenciosamente*
   descartadas por `derivative_orders()` — `total_order` devolve 0 para um nó que claramente
   declara ordem `n`. Sem motivo estruturado (FailureKind) para o descarte.

Gravidade: **ALTO** (itens 2–3), MÉDIO (item 1).

---

## F7 — Series: order metadata sem residual na árvore; truncamento invisível; ordens negativas aceitas
**Pares:** calculus/series ↔ core/expression (FnKind::BigO). Probe: `p6_series.cpp`.

```
series: expression null=1 order=5 at_inf=0
normal_series null=1
has_residual(series tree)=0   (doc: 'resultado carrega O[x]^n visivel na arvore')
truncate identity?=1 has_residual=0
big_o(x,-3) construido: type=fn fn=O has_residual=1     <- O(x)^(-3) sem trap
taylor(order=-2) aceito: order=-2
compose_series devolve exterior intacto=1
at_infinity=1 expansion_point==number(0)? 0
```

O cabeçalho de `series.hpp` promete que truncamento é "visível na própria árvore" e que
`truncate_to_order` "acrescenta o residual tipado". Observado: `SeriesData` volta com
`expression == null` e `order` só como metadado; `truncate_to_order` devolve a entrada intacta;
`has_residual_term` é false em tudo que `series()` produz. Além disso há **assimetria de traps**:
`differentiate(expr,var,-1)` e `derivative_of(f,{-1})` rejeitam ordem negativa, mas `series(t, x, -2)`
e `big_o(x, -3)` aceitam sem validação — a mesma classe de erro (ordem negativa de derivação)
é trap num módulo e dado legítimo noutro. Uma fábrica a montante (`series`) produz o que uma
jusante (`big_o`/implementação futura de `truncate`) precisa recusar — categoria (c).

Gravidade: **ALTO**.

---

## F8 — solve/linear_solve: `unique()==true` sob NotSupported; projeções silenciosas
**Pares:** solver/solve ↔ linalg/solve ↔ algebra/structural(substitute). Probes: `p4_solve_linalg.cpp`, `p9_engine.cpp`.

```
solve: failure=not-supported status=unknown size=0 empty=1 proven_empty=0
solve_values vazio (silencioso?) : 1
find_instance nullopt silencioso?: 1
linear_solve: failure=not-supported consistency=unknown unique=1 particular.empty=1 rank=0
coefficient_arrays: failure=not-supported a.empty=1 b.empty=1
substitute(x^2-1,{x->1}) devolve entrada intacta? 1
```

1. **`LinearSolution::unique()` responde `true` quando nada foi calculado.** O doc do struct diz
   "`particular` vazio se Inconsistent"; aqui `consistency` é `Unknown` e `failure` é
   `NotSupported`, mas `unique()` (baseado em `null_space.empty()`) afirma unicidade. Consumidor
   que consulta só o acessor conclude "solução única: vetor vazio". O guard bom já existe em
   `SolutionSet::proven_empty()` — `LinearSolution` não tem equivalente.
2. **Projeções sem canal de falha:** `solve_values` ({}) e `find_instance` (nullopt) distinguem
   "não suporta" de "não há soluções" apenas por convenção; o núcleo `SolutionSet` tem
   `proven_empty()` justamente para isso, mas as projeções descartam essa informação.
3. **Pipeline Solve→Replacement→substitute morto nas duas pontas:** `substitute` é identidade
   (aplicar `{x→1}` em `x²−1` não avalia), e não há ponte de volta de `SolutionSet`/
   `ReductionResult` (cond_and/cond_or) para `Matrix/Vector` de `coefficient_arrays` — a
   integração solver↔linalg é mão-dupla apenas na ida.

Gravidade: **CRÍTICO** (item 1 produz resposta matematicamente falsa sem sinalização).

---

## F9 — Matrix↔Expression: List aninhada é ambígua entre módulos; formas 0×0 somem na ponte
**Pares:** linalg/matrix ↔ solver/solve (saídas multiplas) ↔ engine/patterns(replace_part). Probe: `p7_matrix.cpp`.

```
roundtrip ok=1
try_matrix(sol-like {{1},{-1}}) eh matriz?=1  vira 2x1!
try_matrix(vetor plano)=matriz? 0             (ok: exige pares)
to_expression(matrix vazia) null=1
block(span(2,1)): rows=0 cols=0 to_expression null=1
original intacto=1 novo(1,1)==99? 1           (imutabilidade OK)
replace_part(e, 0, x)==e? 1 (indice long long cru, base ambigua)
```

1. **Ambiguidade cross-módulo:** não há tag de origem no nó `List`. A saída natural de um solver
   (lista de vetores de solução, `{{1},{-1}}`) é relida por `try_matrix` como matriz 2×1. Nenhum
   campo diferencia "matriz" de "coleção de soluções". Ambiguidade de tipo (e), não de índice.
2. **Perda na ponte:** `to_expression` de matriz 0×0 (incluindo o resultado legítimo de
   `block(span(2,1))`, que o contrato do Index chama de "seleção vazia, não erro") vira
   `Expression()` nulo — forma legítima indistinguível de ausência, violando o princípio
   "ausência ≠ neutro mágico" também aqui.
3. **`replace_part(expr, long long index, …)`** usa inteiro cru, sem `Index` tipado: base do
   índice (0 ou 1?) não está em lugar nenhum, em contraposição à política D-index de todo o resto.
Positivos confirmados: roundtrip 2×2 funciona; `with_entry` não muta o original; coordinates
1-based consistentes entre `at` e `from_function`.

Gravidade: **ALTO** (itens 1–2), MÉDIO (item 3).

---

## F10 — Ilha numérica: BoundedValue e Approximation não se conectam; default lê como zero
**Pares:** numeric/value(Approximation) ↔ solver/numeric(BoundedValue) ↔ core/rational_value. Probe: `p8_numeric_id.cpp`.

```
BoundedValue padrao: midpoint null=1 lower null=1 upper null=1 converged=0
bounded_roots vazio (sem FailureKind/status no tipo!) : 1
n_value: value==0? 1 error==0? 1 trustworthy=0 exact=0
ap.value == Rational() (zero)? 1
n_value(digits=0 e -5) aceitos sem trap: ok
```

1. Dois tipos de "valor com erro" coexistem com transportes incompatíveis — `BoundedValue`
  (`Expression` midpoint/lower/upper + bool `converged`) e `Approximation`(`Rational` value/error +
   `BoundKind`) — e **nenhuma função converte** um no outro. A regra matemática óbvia
   (`error = (upper−lower)/2`, `value = midpoint`) não está codificada em lugar algum; quem
   escrever o integrador reinventará a cota.
2. `Approximation{}` padrão tem `value == Rational()` = **zero**; consumidor que lê `.value` sem
   checar `trustworthy()` obtém zero mágico (exatamente o que `numeric_value.hpp` diz querer evitar).
3. `bounded_roots`/`bracketed_root`/`definite_integral` retornam contêineres sem campo `FailureKind`/status
   — único módulo de resultados do repo onde "não suportado" e "vazio" colidem silenciosamente.
4. `n_value(expr, digits)` não valida `digits <= 0` (trap ausente onde o resto do repo valida).

Gravidade: **MÉDIO**.

---

## F11 — IdentifierGenerator/custom_function/RewriteTable: gates assimétricos e Origin na identidade
**Pares:** core/identifier_generator ↔ core/expression ↔ engine/definitions. Probes: `p8_numeric_id.cpp`, `p7b cfgen`.

```
generated id text=x#0 origin Generated? 1
head(symbol(x#0)) eh symbolic? 1
rules_for(head) acha regra de 'x'? 0    (origin differs: Generated != User)
```

1. `symbol(Identifier{"f#0"})` é aceito; `custom_function(Identifier{"f#0"}, …)` **aborta**
   ("marcador '#' pertence ao gerador"). Ou seja: após renomeação alfa (beta-reduction), o termo
   pode continuar como símbolo, mas não pode receber/ser alvo de definição de usuário — pipelines
   renomear→definir viram beco sem saída. Os dois portões devem ter a mesma política.
2. `Identifier::operator==` inclui `Origin`: regras registradas sob `Identifier("x", User)` nunca
   casam com `symbol(gen.generate())` mesmo com texto idêntico — comportamento provavelmente
   desejável, mas invisível na superfície de `RewriteTable` (nem `rules_for` nem a doc mencionam
   que a lookup é sensível a procedência). Combinado com F2 (head de função custom não é
   Symbolic), qualquer despacho `head→rules_for` errará em silêncio após renomeação.

Gravidade: **MÉDIO**.

---

## F12 — Traps vs documentos: sob SYMMATH_NO_EXCEPTIONS todo "lança" vira abort sem FailureKind
**Par:** core/trap ↔ todos os cabeçalhos (`index.hpp`, `matrix.hpp`, `differentiate.hpp`, `expression.hpp`). Probe: `p7b_traps.cpp`.

Casos testados em processos isolados (build `-DSYMMATH_NO_EXCEPTIONS`):

```
m.at(0,1)                    -> morte do processo (exit 0xC0000409 / SIGABRT), sem mensagem
m.block(position(9), all())  -> idem
differentiate(x, x, -1)      -> idem
custom_function("f#0", ...)  -> idem
```

Os cabeçalhos prometem `std::domain_error`/`std::logic_error` ("indice invalido por construcao =
excecao na fabrica", "ordem negativa ... lanca std::domain_error"). No binário entregue, a mesma
situação termina o processo. Há um enums `FailureKind::InvalidArgument` que serviria justamente para
esse caso, porém **nenhuma fábrica o usa** — quem passa dados externos por `position()/from_end()/
at()/derivative_of()` não tem caminho de recuperação estruturada, só `try_at` em Matrix. Recomenda-se
variantes try_* para as fábricas de Index/ordem, ou registrar a política por escrito por módulo.

Gravidade: **MÉDIO** (decisão de build legítima, mas o contrato público mente para esse perfil).

---

## F13 — engine/composition: operações que ignoram os passos sem reportar falha
**Par:** engine/composition ↔ consumidores. Probe: `p9_engine.cpp`.

```
compose aplicou passos? chamadas=0 resultado==e? 1   (doc: f3(f2(f1(e))))
nest(e,3,f)==e? 1 ; nest_list vazio? 1               (nest_list deveria conter ao menos o inicial)
map_terms identidade? 1
select_subexpressions vazio? 1
fixed_point identidade? 1
RuleSet sizes=1,2 (rs intacto=1)                     (imutabilidade OK)
transform: failure=not-supported stop=no-rules converged=0 failed=1   (honesto)
```

Incompatibilidade interna do engine: `transform`/`rewrite` se declaram `NotSupported`
(honestidade de stub, item 3.3), mas `compose/nest/nest_while/map_terms/fold_left/fixed_point/
select_subexpressions/map_thread` devolvem identidade/vazio **sem nenhum canal de falha**
(são functions puras que devolvem `Expression`, sem struct de resultado). Pipeline construído
sobre `compose` acha que executou. Além disso `compose` viola literalmente o contrato documentado
(no canto superior de `composition.hpp`: "compose(e, {f1,f2,f3}) == f3(f2(f1(e)))" — observado:
0 chamadas). `nest_list(e, n, f)` devolve `{}`; o mínimo coerente seria `{e}` para n=0.

Gravidade: **MÉDIO** (stub), mas a decisão de tipo afeta implementadores futuros: ou essas APIs
ganham struct de resultado, ou a doc passa a prometer identidade silenciosa.

---

## Notas sobre pureza/imutabilidade (categoria d)

Não foi encontrada violação observável hoje: `RuleSet::with_rule`, `RewriteTable::with_rule`,
`Matrix::with_entry/block/transpose` devolvem valores novos e preservam originais (verificado em
p7/p9); `IdentifierGenerator::advance` é imutável; `MatchResult` é read-only. Riscos futuros a
vigiar: (i) `Node` é compartilhado via `shared_ptr<const Node>` — seguro enquanto nenhuma rota
muta through `node()`; (ii) `RewriteRule::right` de `rule_immediate` compartilha o mesmo
`Expression` entre tentativas — vale enquanto `Expression` for imutável de verdade.

## Nota sobre conformidade-mat

O agente `conformidade-mat` trabalha no mesmo repo produzindo `docs/test_conformance_plan.md`
(gates matemáticos por módulo). Este relatório é complementar: cobre interfaces ENTRE módulos, não
a matemática intra-módulo. Os cenários de integração propostos abaixo (§suíte) devem ser
cross-referenciados com o plano dele quando existir.

---

# Suíte proposta de testes de integração POR PAR de módulos

Nomes no padrão `tests/modules/integration_<par>.cpp`; cada cenário nomeia entrada concreta e
propriedade esperada. Marcação: [stub-ok] = passável hoje pela política de stubs;
[gate] = só passa quando implementado (xfail esperado hoje).

### integration_core_expression_engine (F1)
1. `distinct_extended_values_not_equal`: `positive_infinity() != indeterminate()` etc. (4 pares). [gate]
2. `distinct_numeric_payloads_not_equal`: `approximate(0.5) != approximate(0.25)`. [gate]
3. `custom_functions_distinguished_by_identity`: `custom_function("f",{x}) != custom_function("g",{x})`;
   `fn_kind()`/`try_fn_kind()` devem revelar None-vs-desconhecido. [gate]
4. `structural_order_agrees_with_eq`: se `structural_order(a,b)==0` então `a==b` e vice-versa. [stub-ok]

### integration_core_head_definitions (F2)
1. `null_expression_has_no_head_ansiwiguo`: `head(Expression())` deve ser distingüível de qualquer
   head real (ou API proíbe chamá-lo — testar contrato escolhido). [gate]
2. `custom_function_head_is_lookupable`: regra em `RewriteTable` sob `fn_identity` é alcançável via
   `head(e)`. [gate]
3. `rewrite_dispatches_on_defined_symbol`: `rewrite(f(x), table(f:=…))` marca `applied` com o id certo. [gate]

### integration_structural_index_matrix (F3)
1. `part_roundtrip_over_length`: para `list(a,b,c)`, `part(l, position(i))` não-nulo para i∈[1,3]
   e nulo fora; `length` consistente com `part(all())`. [gate]
2. `same_index_same_policy`: `Index` fora do alcance → mesma política em `part`(nulo) e `Matrix`
   (decidir e fixar; hoje divergem). [gate]
3. `numerator_denominator_true_extraction`: `denominator((x²−1)/(x−1))` é fator do denominador, não a
   expressão inteira. [gate]

### integration_rational_structural (F4)
1. `cancel_preserves_domain_condition`: `cancel_with_domain((x²−1)/(x−1)).conditions` contém `x≠1`. [gate]
2. `guarded_flows_through_substitute`: substituição sobre `GuardedExpression` mantém/restrição (API a criar). [gate]
3. `evaluate_at_excluded_point_flagged`: avaliar em x=1 sob condição `x≠1` produz motivo estruturado, não valor. [gate]

### integration_expand_factor_simplify (F5)
1. `pipeline_idempotent_nonvacuous`: `simplify(e)` muda algo não-trivial para `e=(x+1)(x−1)+x−x`. [gate]
2. `factor_consistent_with_factor_list`: `factor(e)` não-nulo ⇔ `factor_list(e)` não-vazio. [stub-ok hoje: ambos "vazios"/identity — testar consistência mútua]
3. `expand_undo_factor`: `expand(factor(expand(e))) == expand(e)` para polinômio concreto. [gate]

### integration_differentiate_limit (F6)
1. `overload_null_policy_uniform`: nenhuma sobrecarga de `differentiate` devolve nulo quando as
   outras devolvem identidade (fixar política). [gate]
2. `mixed_partial_keeps_variables`: `d/dx(d/dy f)` distinto de `(d/dx)² f` na forma operador. [gate]
3. `symbolic_order_reported`: ordem simbólica em Derivative vira `ResourceLimit`/motivo, não sumiço. [gate]
4. `negative_order_trap_consistency`: `series`/`big_o` rejeitam ordem negativa como `differentiate`. [gate]

### integration_series_bigo (F7)
1. `series_carries_residual`: `has_residual_term(series(sin x, x, 5).expression)` true quando implementado. [gate]
2. `truncate_appends_residual`: `truncate_to_order(sin x, x, 5)` contém `O(x)^5` e preserva expoentes <5. [gate]
3. `negative_order_rejected`: `series(e,x,-1)` e `big_o(x,-1)` trap/FailureKind explícito. [gate]
4. `infinity_expansion_distinct`: expansão em `positive_infinity()` não idêntica à de Maclaurin. [gate]

### integration_solve_linalg_structural (F8)
1. `unique_implies_resolved`: `unique()==true` só quando `failure==None && consistency==Consistent`. [gate]
2. `projection_channels_failure`: `solve_values/find_instance` carregam motivo quando o núcleo falha. [gate]
3. `replacement_actually_substitutes`: `substitute(x²−1, {x→1}) == 0` e `x→−1` dá 0. [gate]
4. `solution_set_roundtrip_equation`: solução aplicada via `substitute` zera a equação original;
   `coefficient_arrays` rejeita não-linearidade com FailureKind::InvalidArgument explícito. [gate]

### integration_matrix_expression_solver (F9)
1. `nested_list_tagged_origin`: List vindo de solver não é relida como Matrix (tag ou factory dedicada). [gate]
2. `empty_block_shape_survives_bridge`: `to_expression(block(span(2,1),all()))` distingüível de ausência. [gate]
3. `replace_part_index_typed`: índice de `replace_part` migra para `Index` base-1 tipado. [gate]
4. `immutability_under_composition`: cadeia `with_entry→to_expression→try_matrix→matmul` não muta entradas. [stub-ok]

### integration_numeric_value_solver (F10)
1. `bounded_to_approximation_converter`: existe conversão `[lower,upper]→(midpoint,(upper−lower)/2,Rigorous)`. [gate]
2. `untrusted_value_never_read_as_zero`: acesso a `.value` sem `trustworthy()` falha/documentado. [gate]
3. `bounded_roots_reports_support`: tipo carrega FailureKind/status como os demais módulos. [gate]
4. `digits_validation`: `n_value(e, 0)` e `n_value(e, −1)` trap/InvalidArgument. [gate]

### integration_identifier_custom_rewrite (F11)
1. `alpha_rename_then_define`: símbolo renomeado (`x#1`) pode receber definição (política unificada
   com `custom_function`). [gate]
2. `rules_table_origin_documented`: lookup `rules_for` sensível a Origin está documentado e testado. [stub-ok]
3. `generator_counter_overflow_trap`: contador que excede max_length=31 → rejectOverflow testável. [stub-ok]

### integration_trap_failure_kinds (F12)
1. `reject_maps_to_failure_kind`: em modo sem exceções, fábricas hot (Index/ordem/coordenada) têm
   variante try_* ligada a `FailureKind::InvalidArgument`. [gate]
2. `header_docs_match_build_config`: doc pública declara o comportamento abort-no-exception. [stub-ok]

### integration_engine_composition (F13)
1. `compose_applies_in_order`: `compose(e,{f1,f2,f3}) == f3(f2(f1(e)))` com contadores de chamada. [gate]
2. `nest_list_contains_initial`: `nest_list(e,0,f) == {e}`; `nest_list(e,n,f).size()==n+1`. [gate]
3. `silent_operations_report_support`: `map_terms/fixed_point/select_subexpressions` distinguem
   "executado" de "stub" (FailureKind ou flag). [gate]