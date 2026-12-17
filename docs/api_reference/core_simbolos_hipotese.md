# core — símbolos, identidades, atributos, hipóteses, endereços e traps

Fontes: `core/identifier.hpp`, `core/identifier_generator.hpp`, `core/symbol.hpp`,
`core/constants.hpp`, `core/attributes.hpp`, `core/assumptions.hpp`, `core/index.hpp`,
`core/trap.hpp`. (Predicados de espécie `is_symbol/is_constant/is_rational/is_operator/symbol_of`
estão documentados em [core_expressions.md](core_expressions.md).)

## `class Identifier` — token atômico de nome (sem heap)

Buffer fixo `char[32]`; limite EXPLÍCITO: `max_length = 31` bytes sem contar terminador.

| Membro | Semântica | Recusa |
|---|---|---|
| `Identifier(texto, origin=User)` | constrói token | texto > 31 chars LANÇA (`reject`: "nome excede o comprimento máximo admitido"); contém `'#'` LANÇA ("marcador '#' pertence ao gerador") — truncamento silencioso é proibido por design |
| `empty()/origin()/generated()/length()` | consultas puras | Identifier default é vazio |
| `text()` / `data()` | views sem cópia; `data()` sempre terminado em `'\0'` | — |
| `operator==` | igualdade por **texto E procedência** (User ≠ Generated para o mesmo texto) | `<` ordena por texto, depois origem |
| `identifier_text(id)` | nome diagnosticável | nunca consumido semanticamente |
| `std::hash<Identifier>` | hash estável | noexcept |

Procedência (`Origin::{User, Generated}`) distingue quem ESCREVEU o símbolo de quem GEROU
(renomeação alfa): a distinction alimenta o despacho de definições (engine/definitions.hpp).

## `class IdentifierGenerator` — renomeação determinística sem estado global

Cada operação devolve NOVO valor (pureza C1); o sufixo visível `"x#3"` é conveniência de impressão —
a identidade é o Identifier completo.

- `IdentifierGenerator(base, counter=0)`; `base()`, `counter()`.
- `generate()` → token derivado SEM consumir o gerador (mesmo estado ⇒ mesmo resultado):
  saído real `"C#2"`.
- `advance()` → sucessor imutável (counter+1); o objeto permanece intacto. Saída real encadeada:
  `C#2 advance-> C#3`. Consumidor de `IntegrationResult::next_generator` (constante C determinística).

## Constantes matemáticas (`core/constants.hpp`)

| Função | O que devolve |
|---|---|
| `pi()` / `euler()` / `imaginary_unit()` | nós `Constant` com identidade tipada; NENHUM valor numérico no núcleo exato (`sin(pi())` permanece a árvore) |
| `is_constant_named(e, "pi")` | true ⇔ nó Constant com exatamente aquele nome textual (consulta diagnóstica; o nome é parte da identidade) |

Aritmética fechada em Q(i) com `i` vive em `algebra/complex.hpp` (ver [algebra.md](algebra.md)).

## `class SymbolAttributes` + `Attribute` (`core/attributes.hpp`)

Conjunto enumerado que altera COMO a árvore é reduzida (não é texto colado ao símbolo).
Valores: `HoldAll, HoldFirst, HoldRest, SequenceHold, Protected, Orderless, Flat, OneIdentity,
NumericFunction, Listable`. Valor imutável: `has(a)`, `with(a)`, `without(a)` devolvem conjuntos
novos; `attributes()/empty()/size()`. Fábrica `attributes({…})`; `attribute_name(a)` é diagnóstico
(`"Orderless"`, `"Flat"`…).

## Sistema de hipóteses (`core/assumptions.hpp`)

Uma `Assumption` = `{kind, subject?, lhs?, rhs?}`; `Assumptions` = coleção IMUTÁVEL compartilhada
por simplify/integrate/solve/limit/series/factor. Nada aqui INFERE: só o declarado existe
(`implies_positive` devolve apenas o declaration direta).

### Predicados-unários (fábricas)

| Fábrica | Sujeito aceito | Gate de entrada (recusa nomeada por exceção) |
|---|---|---|
| `real(x)` / `integer(n)` / `positive(x)` / `nonzero(x)` | qualquer Expression | — |
| `even(f)` / `odd(f)` | exige FN ABSTRATO (Fn com fn_identity) | símbolo comum e função nativa do catálogo são RECUSADOS: mensagem real — "sujeito precisa ser funcao abstrata (Fn com identidade); paridade de INTEIRO nao tem canal proprio…" |
| `periodic(f, T)` | idem even/odd; T racional positivo exigido (P2); T simbólico passa sem prova | gate idêntico ao de paridade |

Consultas: `has_real/has_integer/has_positive/has_nonzero` casam estruturalmente; `has_even/has_odd/
has_injective/has_increasing/has_decreasing` casam pelas DUAS formas de declaração (token fn_identity
OU igualdade estrutural).

### Propriedades com escopo OBRIGATÓRIO (DEC-33 O1)

- `injective(f, domain)`: domínio não-nulo é pré-condição — escopo nulo → reject("dominio explicito
  obrigatorio (claim global sem escopo recusada)"). Sin NÃO é injetora em R: claim global nem existe.
  O sujeito pode ser função NATIVA desde que o escopo seja declarado.
- `increasing_on(f, lo, hi)` / `decreasing_on(f, lo, hi)`: os DOIS limites não-nulos, mesma disciplina.
- Enumerações append-only: valores 0..9 dos PredicateKind são estáveis bit-a-bit (format/switch vigentes).

### Relacionais como hipótese

`greater(lhs,rhs)`, `less(lhs,rhs)`, `equal(lhs,rhs)` — viajam nos campos lhs/rhs da struct;
DISTINTOS dos relacionais nível-Expression `cond_*` (equações que solve devolve).

### Composição e política

- `conjunction(a,b)` / `operator&&`: conjunto novo, operandos intactos.
- `assumptions({…})`: fábrica canônica. Saída real: `format(assumptions({positive(x)}) && assumptions({nonzero(y)}))`
  = `"positive(x), nonzero(y)"`; `hip.has_positive(x)` = true.
- `ConditionPolicy {Automatic, Always, Never, RejectConditional}` (+ `condition_policy_name` →
  `"reject-conditional"`): GenerateConditions da Wolfram, usado por integrate/limit. O quarto modo
  existe para quem prefere AUSÊNCIA a resultado condicionado.

## Endereços de partes (`core/index.hpp`) — índice base 1 tipado

| Fábrica | Semântica | Recusa na construção |
|---|---|---|
| `position(n)` | parte n-esima, BASE 1 | n ≤ 0 LANÇA ("exige n >= 1; use from_end(-n)") — ambiguidade de sinal eliminada por tipo |
| `from_end(n)` | contada do fim | n < 1 LANÇA |
| `all()` | todas as partes em ordem | — |
| `span(a,b)` | intervalo INCLUSIVO | PERMISSIVO: a > b produz seleção VAZIA (decisão registrada, não erro) |

Validação de ALCANCE pertence a quem extrai (`part` devolve Expression nula fora dos limites).
`index_equal(l,r)` compara estruturalmente; `index_kind_name` diagnostica. Sob `SYMMATH_NO_EXCEPTIONS`
as fábricas validam por trap de plataforma (abort) — mesmo contrato, dois perfis.

## Traps (`core/trap.hpp`) — ponto único de entrada inválida

- `reject(contexto)` / `reject_overflow(contexto)`: `[[noreturn]]`. Padrão lança
  `std::domain_error` (reject) / `std::overflow_error` (overflow) com a mensagem como context.
  Com `SYMMATH_NO_EXCEPTIONS`: gancho `SYMMATH_TRAP(contexto, tipo)` ou abort — sem unwinding.
- Recuperabilidade: quem valida sem romper usa os acessores defensivos `try_*` antes de construir.
  Mensagens reais capturadas: ver gates acima e [calculus.md](calculus.md)/[numeric.md](numeric.md).

## Notas do auditor

1. `Identifier` de 32 bytes fixos foi escolha consciente de tamanho/MCU; nomes descritivos longos
   simplesmente não cabem (lança). Não há caminho de escape — planeje tokens curtos.
2. `has_even`/`has_odd` aceitam duas formas de declaração (fn_identity OU estrutural), enquanto as
   FÁBRICAS `even/odd` recusam símbolo/comuns — assimetria intencional (leitura tolerante, escrita
   estrita), mas merece aviso na referência do usuário final.
3. `RejectConditional` é o único ConditionPolicy que transforma condições em recusa; os outros três
   mantêm resultados condicionados — ler `needs_conditions()` nos resultados é parte do contrato.