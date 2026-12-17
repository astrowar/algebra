# NODE-UNION — representação compacta do AST (medido antes/depois)

Arbitragem do dono (dez/2026): *"a representação de Dados numéricos é muito ineficiente — Node tem
espaço de memória para CADA tipo possível"*. Confirmado por medição e corrigido com union-payload.

## Medição ANTES (layout plano, um espaço para cada tipo)

| Tipo | sizeof | Campos usados de fato | Desperdício |
|---|---|---|---|
| `Node` inteiro | **192 B** | — | — |
| Símbolo `x` | 192 B | ~68 B (type+symbol_id+args) | 124 B |
| `number(3)` | 192 B | ~92 B (type+rational+args) | 100 B |
| Componentes | `Rational` 64 B (2×Integer 32B), `Identifier` 40 B (nome inline ≤31 chars, sem heap), vector 24 B | | |

Por nó ainda somavam: bloco de controle `shared_ptr` (~32–48 B) + alocações heap dos limbs dos
Integers (`vector<uint32>` por literal). Um polinômio pagava ~256+ B por constante, <⅓ dado útil.

## Mudança

`Node` passou a **união anônima de payload** com ciclo de vida manual:

```cpp
struct FnPayload { FnKind kind; Identifier identity; };   // coabitam sempre
union { Rational rational; Identifier symbol_id; FnPayload fn_payload;
         double numeric_payload; ExtendedKind extended; };
```

- `Node(NodeType)` placement-new SOMENTE o membro ativo; tipos estruturais (Add/Mul/Pow/List/…)
  deixam storage cru — destrutor/cópia/movimento ramificam por `type`.
- Nomes públicos preservados (`rational`, `symbol_id`, `numeric_payload`, `extended`, `args`);
  `fn`+`fn_identity` agruparam em `fn_payload.{kind,identity}` (~18 sítios callers, mecânicos).
- Construção segue centralizada em `new_node`/`rebuild_node` (node_build.hpp) — factories continuam
  atribuindo campos SOBRE membro já-construído.
- **Lição pinada pelo contrato [B2]**: leitura SEM guarda de campo da união relê bytes alheios —
  `numeric_payload()` voltou a portar por tipo, e três leituras diretas fora-do-núcleo ganharam
  guarda (`structural.cpp` n_evaluate, `calc_detail.cpp` exp_identity_of, `num_detail.cpp`
  eval_fn_exact/sample_fn). Portões por tipo agora são OBRIGATÓRIOS em leitura direta.

## Medição DEPOIS

| Métrica | Antes | Depois |
|---|---|---|
| `sizeof(Node)` | 192 B | **96 B** (−50%) |
| Pin RED-first | `[CONTRACT-NODE-BUDGET]` falhou em 192 (medido) | verde em 96 |
| Suítes | — | biblioteca 13/13 + adaptador 11/11 verdes |
| Estresse de ciclo de vida | — | 21 tipos de nó (todos os payloads ativos + estruturais, funções custom/hold/lambda/list/equaldade) × 10.000 iterações com cópia/rebuild/n_evaluate — limpo |

## Fora deste lote (registrado, decisão pendente)

**[F6] EXECUTADO**: a união do `Node` guarda agora UM campo numérico — `NumericValue` servindo
`NodeType::Rational` E `NodeType::Numeric`. Orçamento re-medido: **96 → 104 B** (+8 = índice do
`std::variant<Rational,double>`), pin `[CONTRACT-NODE-BUDGET]` atualizado com o histórico
192→96→104. Troco recebido: dois formatos de número viraram um; o switch de ciclo de vida perdeu
um caso; a AST fala a mesma língua da facade (`numeric_facade.hpp` foi extraído sem dependência
da AST para quebrar o include cycle). Cópia/movimento/destruição do NumericValue são do variant —
código manual diminuiu. Verificação: biblioteca 13/13 + adaptador 11/11 + estresse 21 tipos × 10k.

- **Opção 2 (fast-path de limbs inline em `Integer`)**: `Rational` 64→~16 B eliminaria as alocações heap dos
  limbs de literais pequenos e derrubaria o Node de volta para ~56–72 B MESMO com o variant.
- **Opção 3 (interning/hash-cons of literais/símbolos)**: complementar — árvores típicas param de
  realocar as mesmas constantes. Muda identidade de ponteiro (nova capacidade, não regressão).
- Arena/índices: NÃO revisitado — recusa estrutural do size_ledger (ROM-12/PAS-4) permanece válida.