# MAP e APPLY sobre listas — superfície pública e REPL

Missão do dono (branch v2): combinadores funcionais `Map`/`Apply` da referência
Mathematica na API pública (`include/symmath/engine/composition.hpp`) e na gramática
do REPL (`ui/`). Medição própria no oráculo ANTES de codar:
`evidence/map_apply_probe.wl` via WolframScript 12.3 (`evidence/map_apply_probe.exe` para as
saídas SymMath coladadas abaixo — ambas versionadas em `evidence/` como evidência).

## 1. Medição do oráculo Mathematica 12.3 (evidência bruta)

| id | expressão Wolfram | saída medida |
|----|--------------------|--------------|
| M1 | `Map[f,{a,b,c}]` | `{f[a], f[b], f[c]}` |
| M2 | `Map[Sqrt,{1,4,9}]` | `{1, 2, 3}` |
| M3 | `Apply[f,{a,b,c}]` | `f[a, b, c]` (troca de cabeça) |
| M4 | `Apply[Plus,{a,b,c}]` | `a + b + c` |
| M5 | `Apply[Times,{2,3,4}]` | `24` |
| M7 | `Map[f,{}]` | `{}` (lista vazia = caso definido) |
| M8 | `Apply[f,x]` | `x` (cabeca do escalar é o próprio x) |
| M9 | `Map[f,{1,2,{3,4}}]` | `{f[1], f[2], f[{3,4}]}` (profundidade-1; aninhada intacta) |
| M10 | `Apply[f,{{a,b},{c,d}}]` | `f[{a,b}, {c,d}]` |
| M11 | `Thread[f[{a,b},{c,d}]]` | `{f[a,c], f[b,d]}` (zip posicional) |
| M12 | `Thread[List[{a,b},{c,d}]]` | `{{a,c},{b,d}}` |
| M14 | `Map[Function[t,t^2-1],{x,y}]` | `{-1+x^2, -1+y^2}` |
| M16 | `Map[DiffOp,{u^2,v^3},1]` | `{DiffOp[u^2], DiffOp[v^3]}` (cabeça definida pelo usuário permanece RESIDUAL) |

## 2. O que a casa expõe (depois desta missão)

Todas as rotas novas vivem em `engine/composition.hpp` (o lar idiomaticamente canônico
das operações funcionais: `map_terms`/`map_thread`/`nest`/`fold_left` já moravam lá —
desvio registrado: a missão sugeria `core/algebra`, mas engine é o dono funcional real).

**Declaração de política**: nenhum destes operadores transporta strings/nomes livres na
semântica — funções elementares viajam como `FnKind` (enumerador fechado), cabeças de
usuário como `Identifier` (token de identidade), motivos de recusa como literais canônicos
normatizados em `core/failure_matrix.hpp` (apêndice normativa §Engine). Texto só existe na
borda (`format`, mensagens) — política de `docs/politica_strings.md`.

### Operações → saídas REAIS (SymMath, dump canônico da casa)

| operação | chamada | saída REAL | paridade oráculo |
|---|---|---|---|
| `map_list(fn, list)` | `map_list(sen, list({a,b,x}))` onde `sen(e)=make_fn(FnKind::Sin,{e})` | `list(sin(a),sin(b),sin(x))` | M1 (ordem literal) |
| lista vazia | `map_list(fn, list({}))` | `list()` | M7 (sucesso classe-L) |
| profundidade-1 | elemento `list(...)` interno passa INTACTO | (pin `map_list_elementos`) | M9 |
| `map_term(lam, list)` | `map_term(lambda({t}, t²−1), list({x,y}))` | `list(add(pow(x,2),mul(-1,1)),add(pow(y,2),mul(-1,1)))` | M14 (beta por elemento; resíduo não-normalizado é o dump canônico honesto — normalização é papel de `expand`/`simplify`) |
| `apply_fn(cabeca, list)` | `apply_fn(abstract_function(f), list({a,b,x}))` | `apply(f(),a,b,x)` | M3/M10 (forma estrutural idêntica a `apply_to_args`; nada reduzido nesta etapa, D10) |
| `apply_fn(custom,…)` | `apply_fn(custom_function(f,{a}), list({x,y}))` | `apply(f(a),x,y)` | M16 (residual honesto) |

Composições de alto valor pinadas (saídas coladas da sonda `evidence/map_apply_probe.cpp`,
rodada contra `build/libsymmath.a`):

```text
map(diff,dx,{x^2,x^3})                                = list(mul(2,x),mul(3,pow(x,2)))
map(simplify,{sen²+cos²,(x+1)(x−1)−(x²−1)})           = list(1,0)
map_term(lambda(t,t²−1),{x,y})                        = list(add(pow(x,2),mul(-1,1)),add(pow(y,2),mul(-1,1)))
apply_fn(abstract f,{a,b,c})                          = apply(f(),a,b,x)
apply_fn(custom f(a),{x,y})                           = apply(f(a),x,y)
try_map_list(alvo=add(x,y))                           => reason=map_list_operand_not_a_list
try_apply_fn(cabeca, alvo escalar)                    => reason=apply_fn_target_not_a_list
```

(`diff` entra como functor C++ capturando a variável — `[](e){ return differentiate(e, x); }`
— composição com o motor de derivação existente sem nenhuma semântica nova.)

### Recusas nomeadas (append-only em `core/failure_matrix.hpp`, família Engine)

| literal | sítio | gatilho |
|---|---|---|
| `map_list_null_functor` | `try_map_list` | `std::function` vazio (função incapaz) |
| `map_list_operand_not_a_list` | `try_map_list`, `map_term` | alvo não é nó List |
| `map_list_element_returns_absence` | `try_map_list`, `map_term` | um passo devolve ausência → rota inteira ausente (DIR-8) |
| `map_term_null_function_term` | `map_term` | termo funcional nulo |
| `apply_fn_null_term` | `try_apply_fn` | cabeça nula |
| `apply_fn_target_not_a_list` | `try_apply_fn` | alvo não é nó List |

Faces puras (`map_list`/`map_term`/`apply_fn`) devolvem `Expression()` nulo nas mesmas
condições — ausência declarada, nunca palpite; o canal `try_*`/report carrega o motivo.

## 3. Superfície REPL (`ui/`)

Três comandos novos na tabela de comandos da sessão (`ui/src/session.c`, append-only antes
do marcafim de `sm_op` em `ui/include/sym/engine.h`):

| comando | aridade | exemplo | saída REAL do REPL |
|---|---|---|---|
| `list(a,b,...)` | 1..16 | `list(1,2,3)` | `list(1,2,3)` |
| `map(f,[e1,..])` | 2 | `map(sin,[1,4,9])` | `list(sin(1),sin(4),sin(9))` |
| `apply(g,[a1,..])` | 2 | `apply(f,[a,b,c])` | `f(a,b,c)` |

Semântica decidida (registrada para não virar mágica):

- `map` aplica uma função do catálogo CONFIRMADO (`fn_kind_of`) elemento a elemento;
  nome fora do catálogo é recusa nomeada (`map_head_not_in_catalog`, canal qualifier do
  adaptador) — o parser de nomes fechados da sessão continua sendo a única porta.
- `apply` troca a cabeça: cabeça do catálogo respeita a aridade validada pelo núcleo
  (`apply(sin,[x])` fecha; três elementos recusam — o núcleo valida aridade por espécie);
  cabeça identificador vira `custom_function(name, elementos)` — identidade viaja no nó,
  nunca texto solto (colisões com o catálogo seguem recusadas pelo gate de `custom_function`).
- Colchetes `[a,b,c]` JÁ eram gramática de lista do parser (`SYM_N_LIST` → nó List da lib);
  `list(...)` é a forma-comando espelho pedida pela missão.

## 4. Matriz antes/depois (faces observáveis)

| face | ANTES | DEPOIS |
|---|---|---|
| lib: Map sobre elementos de List | só `map_terms` (AST inteira) / `map_thread` (zip) | `map_list`/`try_map_list`/`map_term` |
| lib: Apply cabeça×lista | só `apply_to_args` cru (sem porta nomeada) | `apply_fn`/`try_apply_fn` + literais na matriz normativa |
| REPL: `list(1,2,3)` | `erro[nome-desconhecido] ... unknown function name` | `list(1,2,3)` |
| REPL: `map(sin,[1,4,9])` | `unknown function name: ... 'map'` | `list(sin(1),sin(4),sin(9))` |
| REPL: `apply(f,[a,b,c])` | `unknown function name: ... 'apply'` | `f(a,b,c)` |
| REPL: `map(banana,[1,2])` | idem desconhecido | recusa nomeada `map_head_not_in_catalog` |
| REPL: `apply(g,3)` | sintaxe parseava, sem operador | recusa nomeada `apply_fn_target_not_a_list` |

Goldens restantes byte-a-byte intactos: aditivo puro (nenhuma assinatura/enum existente
foi renumerado; ctest raiz 17/17 + corpus ui completos após cada commit).

## 5. Limites registrados ([ADIADO] com motivo — regra anti-bloqueio do dono)

- **[ADIADO] `Apply` sobre alvo não-lista** (M8: `Apply[f,x]→x`): a fatia publica apenas o
  alvo List; qualquer outra forma cai na porta nomeada `apply_fn_target_not_a_list`. Motivo:
  a troca-de-cabeça geral exige decidir o que `args()` de um escalar SIGNIFICA na AST tipada
  (Pow tem exatamente 2 operandos com discriminação fixa — `args()[0]` não é "cabeça" lá);
  generalizar sem esse vocabulário seria palpite. `rebuild(NodeType,…)` cobre o caso manual.
- **[ADIADO] beta automático multi-argumento em `apply_fn`**: a forma residual é publicada
  (paridade com `apply_to_args` e com o comportamento residual do oráculo em M16). Motivo:
  a redução beta pertence ao Algebra Engine (D10) e a unidade `term_apply` é contrato
  ARIDADE-ÚNICA hoje; currying multi-parameteria muda esse contrato — fica para missão própria.
- **[ADIADO] `Thread` como operador dedicado** (M11/M12 medidos): o escopo pedido é
  Map/Apply; o zip posicional que `Thread` faz JÁ existe na casa como `map_thread`
  (`try_map_thread`, recusas normatizadas). Publicar `thread_fn` seria um segundo nome para
  a mesma verdade — alias redundante vetado pela norma [B1].
- **[ADIADO] lambda dentro de `map` NA SUPERFÍCIE REPL**: a gramática da sessão não tem
  construto de função anônima (sem `#`/slots nem `Function[...]` no catálogo confirmado);
  inventar sintaxe aqui excederia o escopo. A composição lambda∘map existe na biblioteca
  (`map_term`, tabela acima) e o REPL cobre `map` com funções do catálogo. Destravar depois:
  extensão de gramática própria do dono (como foi `D(f,x,n)`).
- **[ADIADO] `map` com cabeças variádicas do catálogo em `apply`** (`apply(times,[2,3,4])`
  à la M5): o núcleo valida aridade POR ESPÉCIE em `make_fn`, então cabeça variádica de
  catálogo recusa em vez de publicar `times(2,3,4)` residual. Motivo: a aridade dos nós Fn
  é invariante de construção (node_invariants); afrouxá-la é mudança de esquema do núcleo,
  fora desta fatia. Cabeças identificador-as (custom) aceitam qualquer número de argumentos
  e cobrem o caso útil do dia a dia.