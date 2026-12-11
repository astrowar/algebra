# Inventário de texto no CORE — 2026-12-11

Medido, não estimado: varredura de `src/core/**` (165 arquivos) e dos headers públicos
`include/algebra/**` fora do parser (106 arquivos), ignorando comentários. Método no fim
da página para repetir o número.

Regra em jogo (firmada em `TODO_PRIORITARIO.md`): **o core não possui texto** — no máximo
`const char*` para storage estático ou para a arena do symbol-store. Texto IN (parse) e
texto OUT (mensagens, relatório) são da fronteira. Desde 2026-12-11 isso já é barreira
parcial (`hygiene.layer`, `hygiene.core_strings` para headers); este documento mede o que
resta nos CORPOS, que nenhum gate cobre hoje.

---

## 1. Panorama

| Superfície | Arquivos | Linhas com texto |
|---|---|---|
| `src/core/**` (.cpp + hpp privados) | 165 | **799** |
| `include/algebra/**` (menos parser) | 106 | 233 |

Por categoria em `src/core/**`:

| # | Categoria | Linhas | Veredito |
|---|---|---|---|
| G | `std::string` (containers, parâmetros, retornos) | **391** | dívida real — é o volume dominante |
| D | construção de nó por nome (`E::apply/variable(...)`) | 130 | 81 já passam pelo dono; **7 literais**; 51 nomes de runtime |
| C | mensagens/diagnóstico (`*err`, `fail(...)`) | 125 | texto OUT morando no core |
| B | dono de nomes (`funclib`, `MathConst`, `intern_name`) | 64 | legítimo: É o dono |
| A | comparação por identidade textual (`name_eq`, `== "lit"`) | 48 (30 em `.cpp`) | **migrado p/ id em solve/matching/eliminate/polynomial (2026-12-11)** — restam 12 arquivos congelados |
| E | chave/canonicalização (`"v:"`, `sort_key`, `num_key`) | 37 | fronteira de representação |
| F | formato numérico (`snprintf "%.*g"`) | 4 | legítimo: buffer, não stream |

### Correção medida (2026-12-11): o volume de MENSAGEM era subcontado

As categorias acima contavam `*err`/`fail(...)`. Mas um diagnosticador monta texto sem
usar esses nomes (`note += ...`, `rule_log->push_back(...)`, `diagnostic = ...`). A medição
por **literal de frase** (cadeia com duas palavras — pega mensagem, exclui chave `"v:"`,
formato `"%d"` e nome de função) acha o volume real:

```sh
sh tests/check_core_messages.sh     # 22 arquivos / 239 linhas em src/core
python tools/text_sites.py --count-all   # quebra por FORMA de uso, com amostras
```

Mais **4 frases em headers públicos** (`equality_types.hpp` 2, `systems_normalize.hpp` 1,
`core/status.hpp` 1) — estes são contrato visível ao consumidor.

Quebra por FORMA (contagem independente, `--count-all`; uma linha pode ser várias formas):

| Forma | Linhas | Piores módulos |
|---|---|---|
| `container_ops` (API de container — NÃO é texto por si) | 1 194 | manipulation, polynomial, elementary, simplify |
| `literal_msg` (frase) | 322 | equality 116, proof 45, elementary 41, expr 30 |
| `param` (recebe `std::string(_view)`) | 201 | integration_engine, manipulation, polynomial |
| `concat` (monta frase/chave) | 172 | elementary 80, equality 17 |
| `container` (`map/vector/set<…string…>`) | 145 | elementary, systems |
| `builder` (constrói nó por nome) | 141 | elementary, trig, derivative |
| `return` / `field` (superfície pública) | 78 / 58 | equality, expr, core, domain |
| `format` (`snprintf`/`to_string`) | 78 | equality, expr, numeric |
| `identity` (comparação por texto) | 17 | elementary, manipulation, rules, derivative |
| `buffer` (`char[]`/`memcpy`) | 15 | expr, numeric, memory |
| `str_op` (`substr`/`c_str` sobre texto) | **0** | — (era 1: ver §5) |


## 2. Onde o `std::string` realmente está (G)

> **Status 2026-12-11 — campanha Monomial → SymbolId executada.** A chave dos monômios era
> `std::string`; virou `SymbolId`:
>
> ```cpp
> using Monomial      = std::map<SymbolId, std::int64_t>;            // era map<string,int64>
> using CoefficientMap = std::map<Monomial, Rational, MonomialLess>;
> ```
>
> O que isso exigeu decidir (e fica registrado no código):
> - **Ordem grevlex**: com chave-id a iteração do `std::map` segue IDS, não nomes — então
>   `MonomialLess` passa a montar a lista de variáveis explicitamente (`VarOrder`, buffer
>   inline de 8 + fallback para heap) e ordená-la por nome. A prioridade ALFABÉTICA é a
>   mesma de antes; a decodificação mora em UMA função (`var_less`) chamada por essa lista.
> - **Prioridade de variável** virou vocabulário da camada: `var_less(a,b)` e
>   `main_variable(map)` — perguntar "qual variável vem primeiro/última" nunca decodifica fora
>   dali (gcd_checked parou de coletar nomes num `KeyList`, o witness parou de rodar o
>   round-trip nome→id).
> - **Fronteiras explícitas**: quem ainda fala por nome resolve UMA vez com `find_symbol()`
>   (`coefficient`, `coefficient_list`, `exponent`, `Context::var_sym()` do engine) ou
>   DECODIFICA ao reconstruir árvores (`from_polynomial`, `horner`, `factor_terms`).
> - **Onde o texto continua de propósito** (dívida medida, não esquecida): as caixas/soluções
>   de `systems` (`Assignment = map<string,int64>`, `boxes`), `DensePoly::var`,
>   `ScalarPowers::powers` em expr_shape, tabelas de aliases de `rewrite`. Cada uma é contrato
>   de resposta ao frontend ou convenção de apresentação.
>
> Efeito MEDIDO (baseline = HEAD anterior, mesma máquina, `tools/bin_code_hogs.py` no exe
> linkado): templates STL/runtime **259,4 KB → 237,0 KB (−22,4 KB)**; módulo polynomial
> **114,8 KB → 105,5 KB**; `.text` total ~−37 KB. Runtime no `algebra_gcd_bench` dentro do
> ruído (deg 100: 4,51 ms → 4,38 ms; deg 50: 1,39 → 1,35). Budget `core_text`:
> **103 arquivos / 407 linhas → 88 / 357**; budget de headers (`core_strings`): 39 → 33.



Por módulo: elementary 54, expr 41, manipulation 41, integration_engine 40, equality 33,
solve 32, polynomial 30, systems 29, domain 22, simplify 21, rewrite 17, eliminate 12,
rules 12, key_list.cpp 11, derivative 10, condition 8, canonicalize 6, funclib 6, formal 2,
proof 2, rational 1, trig 1.

Formas de uso: variável/parâmetro 146, containers `<vector/map/set<string>>` 92, retorno/assinatura 27, outras 166.

Top arquivos: `elementary/elementary_rules_1.cpp` 21, `rewrite/rule.cpp` 17,
`elementary/elementary_trig.cpp` 16, `equality/constraint_map.cpp` 14,
`integration_engine/engine_detail.hpp` 14, `manipulation/product_pairs.cpp` 13,
`solve/solve_2.cpp` 13, `key_list.cpp` 11.

Nota honesta: o gate `hygiene.stl_core` congela só os HEADERS (67 arquivos) porque a medição
original deu 164/191 corpos violadores — congelar esse número seria orçamento, não barreira.
Este inventário é a base para trocar "orçamento" por "plano", módulo a módulo.

## 3. Nomes: quem constrói nós (D, 130 sítios)

| Origem do nome | Sítios | Situação |
|---|---|---|
| `fl::name_of(Kind)` / id | 81 | já passa pelo dono único |
| nome em runtime (parâmetro) | 51 | precisa de `SymbolId` na assinatura |
| **literal** | **7** | conserto imediato, sem decisão de API |

Os 7 literais restantes:

```
derivative/derivative_detail.cpp:120   E::apply("sign", ...)
elementary/simplify_elementary_3.cpp:148   E::apply("abs", ...)
formal/formal.cpp:125               E::variable("i")
funclib/funclib.cpp:74              Expr::apply("log", ...)      <- ESTE é o dono, ok
rules/rules_trig.cpp:21,52          E::variable("pi")            <- idem (dono de constantes? não: reuso)
simplify/simplify.cpp:111           E::apply("abs", ...)
```

Dois deles (`funclib.cpp`, e `rules_trig.cpp` se virar `MathConst::Pi`) são casos onde o
arquivo É o dono — resto real: 5 sítios.

## 4. Comparação por identidade textual (A, 30 em `.cpp`)

`solve` 18, `matching` 8, `eliminate` 4. Todas comparam contra um nome RECEBIDO como
parâmetro (`var`, `func`, `target_var`), ex.:

```
derivative/derivative.cpp:42        name_eq(node->name(), var)
derivative/derivative_detail.cpp:82 name == "acot"
elementary/elementary_factors.cpp:124  name_eq(e.name(), func)
include/algebra/polynomial/dense_poly.hpp:126  name_eq(e.name(), target_var)
```

Conserto: assinar `SymbolId`/`Var` em vez de `std::string_view`. Toca chamadores (é mudança
de API interna e, em `dense_poly.hpp`, pública).

> **Status 2026-12-11 — os 30 sítios desta lista SAÍRAM.** Mecanismo usado (replicável):
>
> ```cpp
> const Var target = find_var(name);                       // resolve UMA vez, na borda
> if (node.op == E::Op::Variable && target.matches(node.sym_id())) { … }   // inteiro
> ```
> e entre duas árvores `a.sym_id() == b.sym_id()` (op já sabido). Onde a borda ainda
> precisa de nome (`replace()`, `variable()`, `Expr::is_var`), o texto é DECODIFICO uma vez
> com `name_of(target.id())` — nunca por nó.
>
> O que mudou de forma além da comparação:
> - `solve`/`eliminate`: assinaturas internas receberam `Var` (`classify_term`,
>   `polynomial_coefficients`, `has_var`, `is_linear_in`, `split_linear`, `poly_coeffs_in`,
>   `try_resultant`, `eliminate_one`); `solve()` e `eliminate()` resolvem no topo.
> - `LinearEq::coeffs` / `StrictLinear::coeffs` / a solução de Gauss saíram de
>   `map<std::string,…>` para **slots indexáveis**: além de matar a comparação, remove a
>   ambiguidade de chave-de-texto ("termo constante" vs variável chamada `"").
> - `DensePoly::from_expr` divide entrada de texto (`from_expr`) do núcleo por identidade
>   (`from_expr_id`); `Var` inválido = "alvo ainda não fixado", o papel do `""` antigo.
> - `find_symbol` passou a ESPELHAR `intern_name` exatamente, inclusive para o nome vazio —
>   uma lookup que discordasse do interner transformaria "é este símbolo" em "não casa".
>
> Restante (12 arquivos / 15 sítios) está congelado em `tests/core_identity_allow.txt`, com
> plano por família escrito lá e barreira automática em `hygiene.core_identity`.

## 5. Mensagens no core (C, 125 linhas; 80 com `*err`/`fail`)

> **Correção medida:** este número estava baixo porque só contava `*err`/`fail`. Contando
> por **literal de frase** o volume é **22 arquivos / 239 linhas** em `src/core` (+4 frases
> em headers públicos). A barreira correspondente é `hygiene.core_messages`
> (`tests/check_core_messages.sh` + `tests/core_message_allow.txt`, ratchet por arquivo).
>
> Já eliminado nesta rodada: o único sítio que MANIPULAVA texto para recuperar estrutura —
> `equality_axiom_premiss.cpp` montava a nota com `print().substr(name.size() + 1)`;
> agora imprime o subnó do argumento diretamente. `str_op` no core está em ZERO.

`equality` 44, `elementary` 7, `derivative` 6, `rules` 5, `systems` 5, `manipulation` 4,
`proof` 4, `domain` 3, `solve` 2. Exemplos:

```
derivative/derivative.cpp:167       fail("derivative: unsupported node");
derivative/derivative_detail.cpp:138 *err = "derivative: unknown function '" + std::string{name} + "'";
```

Pela regra, ISSO é texto OUT: o core deveria devolver **códigos** (já existe essa família —
`core/status.hpp`, `UnknownReason`, `SystemReason`, `MatchStop`) e o frontend traduzir.
`equality_types.hpp` ainda monta frases inline (`"symbol '" + name + "' has contradictory
assumptions"`), inclusive dentro de header público.

## 6. Chave de canonicalização (E, 37)

`canonicalize_detail.cpp` monta chaves `"n:" + num_key(...)` / `"v:" + name`, e
`simplify_term.cpp` faz o mesmo com `key_parts`. É representação, não I/O — mas é texto
dentro do pipeline quente (é o dominador de runtime apontado em `PROFILING.md`). Migrar para
chave inteira (id + op + valor) resolve tamanho E velocidade; é trabalho de mecanismo, não
limpeza.

## 7. Ordem de ataque sugerida

> **Status 2026-12-11:** passos **1** e **2** executados — os literais residuais viraram
> `fl::name_of(Kind)` / `const_name(MathConst)` (resta UM literal no core e ele é o dono,
> `funclib.cpp`) e o gate `hygiene.core_text` existe com ratchet sobre estes números
> (107 arquivos / 431 linhas congeladas; violação nova falha, entrada obsoleta falha). Os
> passos 3–5 continuam abertos e estão na fila de `TODO_PRIORITARIO.md` §Próximo incremento.

1. **5 literais residuais** (§3) — mecânico, sem decisão.
2. **Gate `hygiene.core_text`** com ratchet por categoria sobre os números deste documento
   (violação nova falha; entrada obsoleta falha) — transforma este inventário em barreira.
3. **Assinaturas por id** em solve/matching/eliminate/dense_poly (§4) — 30 sítios.
4. **Códigos em vez de frases** (§5) — maior volume de texto, exige decidir quem traduz
   (frontend já tem `explain`/`render_trace`).
5. **Chaves inteiras** (§6) — maior ganho de runtime; escopo de sessão própria.

## Como reproduzir

```sh
python tools/core_text_inventory.py      # panorama por CATEGORIA (§1–§6)
python tools/text_sites.py --count-all   # quebra por FORMA de uso, com amostras
sh tests/check_core_text.sh              # budget: std::string no corpo + literais em builders
sh tests/check_core_identity.sh          # comparacoes por identidade textual
sh tests/check_core_messages.sh          # frases montadas dentro do core
```

Os três gates rodam em `ctest` como `hygiene.core_text`, `hygiene.core_identity` e
`hygiene.core_messages`: violação NOVA falha e entrada OBSOLETA também falha, então a queda
do orçamento é forçada a cada limpeza. Sem `sh` no PATH eles não são registrados (só um
STATUS), logo a barreira é local — o CI está desabilitado (`ci.yml.disabled`).