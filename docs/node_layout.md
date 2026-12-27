# NODE-UNION — representação compacta do AST (medido antes/depois)

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: Opções 2/3 de §“Fora deste lote” seguem pendentes de decisão (L-NODE-OPT); F6 executado.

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

> Seção removida na limpeza 2026-12-27 — pendência viva centralizada em `docs/PENDENCIAS.md` §L (L-NODE-OPT).
- Arena/índices: NÃO revisitado — recusa estrutural do size_ledger (ROM-12/PAS-4) permanece válida.

## L-NODE-OPT — Opções 2 e 3: veredito (2026-12-27)

Avaliação, não implementação às cegas. Nenhuma linha de `src/`/`include/` muda neste
lote; o que muda é o veredito registrado e os pins da fronteira já existente.

### Opção 2 — limbs fast-path para >2 limbs: RECUSADO (manter `kInlineCapacity = 2`)

- Estado medido no código: `Limbs` já guarda até 2 limbs (≤64 bits sem sinal) inline
  em `inline_words_` (`include/symmath/core/integer.hpp:175-190`), sinal no bit alto do
  meta-word. Orçamento decorrente, pinado: `sizeof(Integer) == 24 B`,
  `sizeof(Rational) == 48 B`, `sizeof(Node) == 88 B` (`tests/core_expression_test.cpp`,
  `[CONTRACT-INTEGER-INLINE]` / `[CONTRACT-NODE-BUDGET]`).
- O caminho heap já é amortizado, não o `std::vector` por literal da versão pré-inline:
  `grow_to` dobra a capacidade (O(log n) realocações, `src/core/integer.cpp:28-47`),
  atribuição por cópia/movimento REUSA o buffer do destino quando `cap_` comporta a
  cópia (`:87-106`, `:117-137`) e move rouba o buffer. O custo residual do heap é
  UMA alocação por valor distinto >2 limbs; o trabalho aritmético sobre esses valores
  é O(n) em limbs, dominante sobre a alocação O(1).
- Por que subir a capacidade não paga (aritmética de sizeof, sem benchmark de tempo):
  ampliar para 4 limbs inline levaria `Limbs`/`Integer` de 24 → 32 B,
  `Rational` de 48 → 64 B e `Node` de volta a 96 B — ou seja, 8 B pagos em TODO
  nó/literal (a esmagadora maioria com ≤2 limbs, que já não aloca nada) para economizar
  uma alocação rara em valores >64 bits. É o mesmo trade-off que a arbitragem original
  mediu e rejeitou na direção oposta (ver cabeçalho de `integer.hpp`). Não há
  consumidor medido de literais >64 bits em laço quente que sustente a troca.
- Pins da fronteira (proxies observáveis — `heap_words_` é privado por design, então
  o pin usa `limbs()`/`fits_long_long()`/comportamento, não inspeção do ponteiro):
  `tests/core_numbers_test.cpp`, cenário `integer_limbs_inline_limite_e_heap`
  (1 limb: 255/2³²−1; 2 limbs: 2³², LLONG_MAX, LLONG_MIN, 2⁶⁴−1; 3 limbs: 2⁶⁴ via
  `from_decimal` e via `2^64`, 2¹²⁸ em 5 limbs; cruzamento 2↔3 limbs por `+1`/`−1`,
  cópia/atribuição/negativo no ramo heap). O caso histórico heap-trimado (≤2 limbs
  com dados no heap, dispatch por propriedade) segue pinado em
  `inline_limbs_dispatch_por_propriedade` no mesmo arquivo.
- Veredito: **nenhum fast-path >2 limbs**. Se um perfil futuro medir alocação de
  heap como gargalo dominante num laço concreto de >64 bits, reabrir com benchmark
  do laço — não por analogia com o caso ≤2 limbs, que já está resolvido.

### Opção 3 — hash-consing de literais/nós de AST: RECUSADO (global)

- Estado: ausente para nós de AST. O interning existente é de CHAVES DE MONÔMIO
  do canon (`src/internal/atom_intern.hpp:52-58`, `src/internal/poly_canon.cpp:1761`,
  `src/internal/rat_z.cpp:267`), não de `Node`. `Node` segue ownership intrusivo
  single-thread (`include/symmath/core/expression.hpp:198-210` — 1 alocação/nó, sem
  `shared_ptr` de controle) e imutável após adoção.
- Motivos da recusa global: (a) ROM-12/PAS-4 (`docs/size_ledger.md:825,1031`): arena/
  pool exigiria promover slots de volta a nós independentes em toda fronteira pública
  (condições, proveniência, auxiliares escapam), carregando as DUAS representações no
  caminho mais pesado, para atacar um overhead medido em KB; (b) um interner global
  seria estado global mutável de ciclo de vida de processo, em conflito com o
  contrato C1/determinismo ("SEM estado global nem cache compartilhado",
  `include/symmath/core/integer.hpp` cabeçalho) e com a imutabilidade pós-adoção;
  (c) ganho não medido: sem contador de nós idênticos por workload, não há evidência
  de que o sharing pague o custo de hash+lookup por construção.
- Decisão: **não construir interner global de nós**. Manter o interning de canon no
  seu escopo atual. Se um workload concreto medir repetição massiva de literais
  idênticos, a forma aceita é interner POR-WORKLOAD (escopo de uma operação, sem
  estado global), gated por medição — nunca tabela global de AST.

## L-ARENA — veredito (2026-12-27, decisão adotada)

Veredito registrado; nenhuma linha de `src/`/`include/` muda neste lote — não
foi construído interner `MonoId` nem arena/pool de nós.

### Decisão

1. **Arena/pool de nós: RECUSADO.** O modelo intrusivo já é uma alocação por
   nó — `[u32 rc + pad][Node]`, `UMA chamada de ::operator new por nó`, com
   destruição iterativa em rc→0 (`include/symmath/core/expression.hpp`, comentário
   `[INTRUSIVE-RC]` — citado como `:194-205` no HEAD da auditoria
   `/tmp/pendencias_audit/audit_legacy_1.md` §11 e localizado em `:218-228` no
   HEAD atual). Um pool exigiria casar a liberação do bloco com `~Node()` e
   promover slots de volta a nós independentes em toda fronteira pública, sem
   evidência de ganho (o desenho e o risco estão em `docs/churn_patterns.md`
   Padrão 4 e `docs/plano_alocacao.md` R2, adiado até benchmarks consolidados).
   Mantém-se também a recusa estrutural do `size_ledger` (ROM-12/PAS-4) já
   registrada acima.
2. **`MonoId` (internamento de monômios): apenas experimento gateado.** O
   desenho existe (`docs/churn_patterns.md` Padrão 2: entrada do mapa 72→56 B,
   cópia da chave = 4 B, ordem léxica por conteúdo preservada), mas só pode
   virar representação se vencer o gate abaixo. Antes disso, mantém-se a
   representação atual.

### Estado atual pinado (verificado no HEAD atual)

- `MonoKey` é `std::vector<MonoEntry>` — `src/internal/poly_canon.hpp:85`
  (`MonoEntry = std::pair<AtomId, std::uint32_t>`, `:84`).
- `CanonPoly` é `flat_ordered_map<MonoKey, Rational>` —
  `src/internal/poly_canon.hpp:109`.
- Internamento de **átomos** existe e é o ponto único dono de nomes/textos:
  `src/internal/atom_intern.hpp` (política/contrato single-thread sem lock em
  `:13-16`; `using AtomId = std::uint32_t` em `:50`; `class AtomInterner` em
  `:52`). Não há `MonoId` em `src/`/`include/` (grep vazio).
- SBO de `MonoKey` (cap. 1 wash / cap. 2 regredia `expand384`) já foi medido e
  revertido — `docs/churn_patterns.md` Padrão 1.

### Medição (2026-12-27, sobre a árvore com os 53 renames Q-11 — renames puros)

- Alvo ctest: `alloc_stress` (`CMakeLists.txt:312-315`, `tests/alloc_stress_test.cpp`).
- `timeout 300 ctest --test-dir build -R '^alloc_stress$'` — **PASS**
  (1/1, 0.41 s).
- Execução direta do binário para os números dos pins:
  `624 verificações, 0 falhas`; em particular `expand384` —
  `churn/R5/expand384_bytes` medido 25 911 500 B ≤ teto 26 300 000 B e
  `alloc/R5/expand384_alocs` medido 872 804 ≤ teto 910 000.
  (O `alloc_stress` é o gate que inclui `expand384`; `integrate` é coberto
  indiretamente pelos pins `churn/ode_lin2_*` / `factor_grau5_x20` do mesmo
  alvo — nenhum golden de `integrate`/`expand384` foi alterado por renames.)

### Gate para o experimento `MonoId` — não iniciado

O experimento só deve prosseguir se, medido antes/depois na mesma árvore,
(a) o `alloc_stress` passar com ganho mensurável nos pins de `expand384`
(bytes/alocs), e (b) os goldens de `expand384`/`integrate` ficarem
byte-a-byte idênticos (ordem léxica por conteúdo, nunca por id). Sem vencer
os dois, manter `std::vector<MonoEntry>`. Estado: **não iniciado** — esta
entrega é só o veredito + a medição de baseline acima.