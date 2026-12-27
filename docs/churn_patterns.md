# Padrões de churn estrutural — busca e possibilidades (2026-12-21)

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: internamento de monômios e arena de nós seguem não implementados (L-ARENA).

Seguimento de `docs/alloc_churn_hotspots.md` após as duas rodadas de
`args()` → `ast_args`. Restava o churn **estrutural** (não call site):
criação de nós, monômios e mapas canônicos. Investigado e medido; o que
ficou implementado está no fim.

## O que já está resolvido (não reabrir)

- `Integer`/`Limbs` tem SBO inline (≤64 bits, `kInlineCapacity=2`) —
  cópias de `Rational` pequenas não alocam. Não é fonte de churn.
- `merge_scratch` (fusão de monômios em `canon_poly_mul`) já é scratch
  reusado; colisão custa zero alocação.
- `CanonMemoEntry`/`atom_memo` já é armazenamento plano (R5) — a variante
  `unordered_map` foi medida e regredia.
- `operand_at_depth_ceiling` tem `reserve(8)` (o 16 estourou o pin de
  `alloc_stress`).

## Padrão 1 — `MonoKey` (vetor heap por monômio): MEDIDO, SBO NÃO VALE

`MonoKey = std::vector<MonoEntry>` (124 usos): cada entrada de `CanonPoly`
aloca um vetor heap, inclusive monômio de 1 átomo. Tentado SBO próprio:

| Variante | expand | simplify | integrate | alloc_stress |
|---|---:|---:|---:|---|
| `std::vector` (baseline) | 88 | 1232 | 4180 | ✅ |
| SBO capacidade 1 (24 B) | **57** | 1285 (+53) | 4240 (+60) | ✅ |
| SBO capacidade 2 (40 B) | — | — | — | ❌ `expand384` 30,6M > teto 26,3M |

Capacidade 2 infla a entrada do mapa de 72 B para 88 B (bytes dominam em
polinômios grandes). Capacidade 1 é wash: ganha onde o monômio é 1 átomo,
perde onde chaves heap são copiadas e regrowam. **Revertido.**

## Padrão 2 — internamento de monômios (o caminho certo)

Espelhar o internamento de átomos (`internal/atom_intern.hpp`, AtomId u32):
tabela global content-addressed de `MonoKey` → `MonoId`; `CanonPoly` vira
`flat_ordered_map<MonoId, Rational>` com comparador por conteúdo via
interner (ordem léxica preservada, como já se faz para átomos). Efeito:

- cópia de chave = memcpy de 4 B, **zero alocação** em qualquer aridade;
- `canon_poly_mul`/`add`: lookup por conteúdo sem materializar vetor novo
  (o `merge_scratch` continua sendo o buffer de montagem);
- tamanho da entrada do mapa cai de 72 B para 56 B.

Custo/risco: representação nova em `poly_canon` + consumidores
(`expand_factor_detail`, `factor`, `calc_detail` groups, `linear_programming`);
ciclo de vida do interner (global, single-thread — mesma disciplina dos
átomos); golden de formatação deve ficar byte-a-byte (ordem léxica por
conteúdo, não por id). **Não implementado** — é o próximo passo estrutural.

## Padrão 3 — `canon_poly_add`/`sub`/`mul` sem `reserve` (IMPLEMENTADO)

`flat_ordered_map` não tinha `reserve`; `canon_poly_add` copiava `left` e
inseria `right` crescendo por duplicação. Adicionado `reserve()` e usado:
`add` (teto exato `left.size()+right.size()`), `sub` (`right.size()`),
`mul` (teto limitado a 64 — o teto exato `left*right`/orçamento restante
desperdiçava quando o resultado é muito menor; medido em `expand384`).
Efeito isolado: ~ruído no `bench_everyday` (o crescimento já era amortizado
e o custo real é a alocação de cada `MonoKey`, item 1/2) — mantido porque
é seguro, exato nos tetos e remove reallocações em mapas grandes.

## Padrão 4 — criação de nós (`IntrusivePtr::make`, 1 alocação de 88 B/nó)

Último resíduo dominante (450 allocs/op no `integrate`). Pool/arena com
freelist reaproveitaria blocos de nós destruídos (rc→0). Risco alto: o
destrutor drena filhos iterativamente (QV2) e a posse é intrusiva com
contadores embutidos — a liberação do bloco precisa casar exatamente com
`~Node()`. **Decisão de arquitetura**, não tweak; fora desta rodada.

## Resumo

| Padrão | Estado |
|---|---|
| `MonoKey` SBO cap 1/2 | Medido e revertido (wash / pin de bytes) |
| Internamento de monômios | Desenhado, não implementado (próximo) |
| `reserve` em `canon_*` | Implementado (seguro, efeito marginal) |
| Arena de nós | Arquitetura, não iniciada |

Estado final: 37/37 raiz, 372/372 UI; `alloc_stress` verde.
