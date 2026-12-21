# Auditoria de layout de structs (padding/alinhamento)

Medido 2026-12-21 com `tools/struct_sizes.cpp` (sizeof/alignof dos públicos) e
inspeção de offsets dos internos (`src/internal/`, `src/*/*_detail.hpp`).

## Veredito geral

A maioria dos structs está **já no layout ótimo** para alinhamento 8 B: o
padding restante é só de cauda (bool/enum no fim), inevitável sem
`[[gnu::packed]]`. `Node` mede 88 B com **zero padding** (enum + união de
56 B + vetor) — o comentário “sizeof(Node)=192B” em `expression.hpp` está
desatualizado. `Identifier` (40 B) já está na ordem ótima: reordenar
aumentaria para 44 B.

`[[gnu::packed]]` **não** é a ferramenta: desalinharia `std::string`/`vector`
e `double`/`long long` (penalidade x86, fault em ARM/ESP32). A correção
segura é **reordenar por alinhamento descendente** — o que foi feito abaixo.

## Corrigidos (reordenação, sem mudança de semântica)

| Struct | Arquivo | Antes | Depois | Causa |
|---|---|---:|---:|---|
| `Term` | `src/internal/pattern_match.hpp` | 112 B | **104 B** | `Kind`/`FnKind` (4 B) no topo empurravam strings/vetor |
| `TermPattern` | `src/internal/pattern_match.hpp` | 120 B | **112 B** | idem |
| `ExactGauss` | `src/internal/rat_detail.hpp` | 72 B | **64 B** | `bool` no topo forçava 7 B de padding antes do `long long` |

Verificado: nenhum inicializador posicional/agregado para os três (uso por
atribuição de campo / construção default). Suítes verdes: 36/36 raiz,
372/372 UI. `Term`/`TermPattern` estão no caminho quente de pattern matching
(`vector<Term>` por unificação); `ExactGauss` no solve linear exato.

## Conhecido, sem correção (valor desprezível)

- `FnSpec` (`src/internal/fn_catalog.hpp`): campos de 1/4 B intercalados
  geram ~4 B de padding; é uma **tabela estática** (um por `FnKind`),
  inicializada posicionalmente — reordenar exigiria tocar a tabela inteira
  por ~4 B. Não vale o risco.
- `CanonMemoEntry`, `FnIdentity`, `PointResult`, `ProperPlan`,
  `RationalRootDeflation`, `ParamQuadratic`, `RootScanResult`, `EvVal`,
  `QuadraticPiece`, `TermApplyOutcome`: padding só de cauda (bool/enum no
  fim) — layout já é o mínimo para a maior alignment dos membros.

## Reproduzir

```sh
g++ -std=c++17 -O2 -I include tools/struct_sizes.cpp build/libsymmath.a -o struct_sizes.exe
./struct_sizes.exe
```
