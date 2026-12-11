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
| A | comparação por identidade textual (`name_eq`, `== "lit"`) | 48 (30 em `.cpp`) | migrável para id |
| E | chave/canonicalização (`"v:"`, `sort_key`, `num_key`) | 37 | fronteira de representação |
| F | formato numérico (`snprintf "%.*g"`) | 4 | legítimo: buffer, não stream |

## 2. Onde o `std::string` realmente está (G, 391 linhas)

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

## 5. Mensagens no core (C, 125 linhas; 80 com `*err`/`fail`)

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
python tools/core_text_inventory.py     # o script que gerou estes números (adicionado junto)
```