# Hotspots de churn de alocação — onde otimizar (caracterização)

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: 2ª rodada feita (`args()` 504→31); itens 2/3 residuais seguem abertos.

Complemento de `docs/benchmark_everyday.md` (tempos/alocações por operação).
Este documento responde **de onde** as alocações nascem. Medido em 2026-12-21,
build `host-dev` + `-g -fno-omit-frame-pointer` (`build-dbg/`), workloads do
dia a dia, 200 reps/operação. **Nenhuma otimização foi aplicada.**

## Método

- `tools/bench_alloc_sites.cpp`: substitui `operator new` e registra o
  endereço do chamador imediato (`__builtin_return_address(1)`) numa tabela
  hash de armazenamento estático (zero-init — `std::map` quebrava na
  inicialização estática). Resolução com `addr2line -i` (delta de ASLR via
  `main` no gdb). Top-15 sítios por operação (contagens são pisos da categoria
  quando o top-15 não cobre o total).
- `gprof` (build `-pg`): flat profile vazio neste binário MinGW — não usado.
- Restrição de projeto (confirmada pelo dono): **lib e REPL sem RTTI**
  (`-fno-rtti`) e embed sem exceções — otimizações propostas aqui não podem
  usar `typeid`/`dynamic_cast` nem `try/catch` no caminho da lib; só
  switches tipados (`NodeType`/`FnKind`).

## Sítios dominantes (alocações/operação, top da medição)

| Sítio | integrate | reduce_ineq | diff. ord. 2 | simplify | series | expand |
|---|---:|---:|---:|---:|---:|---:|
| `Expression::args()` — `reserve()` (`src/core/expression.cpp:278`) | **1066** | **686** | **850** | 413 | 118 | 4 |
| `IntrusivePtr::make` — nó novo (`expression.hpp:159`) | 450 | 158 | 126 | 51 | 101 | 7 |
| `operand_at_depth_ceiling` — crescimento de `vector` (`node_build.cpp:40/46`) | 630 | 76 | 405 | 70 | 87 | 7 |
| `calc_detail::fold_exact` (`calc_detail.cpp:511`) | 251 | 158 | 126 | 51 | — | — |
| `canon_render` / cópia de `flat_ordered_map` (`poly_canon.cpp:759/771`, `canon_flat_map.hpp:60`) | ~500* | ~450* | — | ~400* | ~100* | ~50* |
| `atom_poly` / `mono_single` (`poly_canon.cpp:286/216`) | 59 | — | — | 24 | — | — |
| `wrap` (`src/solver/solve.cpp:474`) | 205 | — | 143 | — | — | — |

\* agregando os sítios de `vector<pair<vector<pair<uint,uint>>, Rational>>`
(render/cópia de mapas de polinômios). Totais por operação (bench_everyday):
integrate 5317, reduce_inequality 3547, differentiate ord. 2: 2128,
simplify 1679, series 990, expand 108 alocações/op.

## Onde otimizar (por evidência × risco)

1. **`Expression::args()` — maior sítio único em 5 de 6 workloads caros.**
   Cada chamada aloca um `vector` (504 call sites em `src/`). Já existe
   `src/internal/ast_args.hpp` (`ast_arg_at`/`ast_arg_count`, leitura sem
   alocação) — migrar os call sites *quentes* (rebuilds de `node_build`,
   `fold_exact`, `diff_detail`, `poly_canon`) para a API de leitura sem
   cópia, mantendo `args()` só onde o vetor é de fato consumido como
   contêiner. Risco baixo-médio; ganho medível por sítio. **Começar aqui.**
2. **Cópias de `flat_ordered_map` na renderização de polinômios**
   (`canon_render`/`canon_flat_map.hpp:60`): cada entrada carrega um
   `vector<pair<uint,uint>>` (monômio) — copiar o mapa copia todos os
   monômios. Passar por `const&` onde já se copia, ou renderizar direto do
   mapa sem materializar cópia. Domina `expand`/`factor` (canon).
3. **Crescimento de vetores intermediários** (`operand_at_depth_ceiling`,
   `wrap`): `push_back` sem `reserve` conhecido — reservar a capacidade
   exata quando o número de operandos já é conhecido (rebuilds).
4. **`fold_exact` / construção de nós** — `IntrusivePtr::make` é 1 alocação
   por nó (192 B). Pool/arena de `Node` reduziria churn em tudo, mas muda
   o modelo de posse (risco alto, decisão de arquitetura — não é tweak).
5. **`default_rewrite_functors` por chamada de `simplify`** — aloca o
   vetor de functors a cada `simplify` (8800 alocações em 200 reps de
   `reduce_inequality`, que chama `simplify` internamente). Cache estático
   read-only do preset por escopo. Ganho pequeno, risco baixo.

## Não fazer (testado e revertido)

Dobrar `0`/`1` em `build_mul`/`make_mul`: quebra soundness (D04: `0·(1/x)`
não é `0` em `x=0` — o normalizador valida fatores antes de absorver o
zero), pins estruturais de divisão/ordem total e o orçamento de `OAD-103`.
`build_mul`/`make_mul` são construtores crus por contrato; identidades
pertencem à normalização. Ver `docs/benchmark_everyday.md` §5.

## Re-medição pós-migração de `args()` → `ast_args` (2026-12-21, HEAD `b803178`)

Migração aplicada em 3 batches (`args/calculus`, `args/algebra`, `args/solver` —
só acessos de leitura; `node_build.cpp` já operava direto sobre `NodePtr->args`).
`bench_everyday` (mesmo harness, Release `-O3`):

| Operação | µs/op antes → depois | allocs/op antes → depois |
|---|---:|---:|
| integrate `x²·exp(-x)` | 345 → **329** | 5317 → **5009** (−5,8%) |
| reduce_inequality `(x+1)/(x-1)>0` | 362 → **357** | 3547 → **3345** (−5,7%) |
| reduce_inequality `x²>1` | 232 → **230** | 2214 → **2054** (−7,2%) |
| differentiate ordem 2 | 124 → **112** | 2128 → **1951** (−8,3%) |
| simplify `(x²−1)/(x−1)` | 118 → **114** | 1679 → **1576** (−6,1%) |
| full_simplify `sin²+cos²` | 122 → **115** | — |
| series `exp(x)` ord. 6 | — | 990 → **906** (−8,5%) |
| expand `(x+1)³` | — | 108 → **106** (~0, esperado: `args()` não era o hotspot dele) |

Leitura honesta: o `args()` era ~20% das alocações do `integrate` e só os
sítios de leitura migraram; o restante do churn (criação de nós,
crescimento de vetores, cópias de `flat_ordered_map`) continua intacto.
Os próximos alvos, na ordem do §“Onde otimizar”, são o item 2 (cópias de
mapa canônico) e o item 3 (`reserve` em rebuilds) — nenhum iniciado.

## 2ª rodada — migração completa + reserves (2026-12-21, HEAD `4db2327`)

Sítios restantes de `args()` (504 → **31**, todos com o vetor de fato
necessário: helpers que tomam `const std::vector<Expression>&` ou retorno
por valor) migrados em 53 arquivos; `reserve(8)` na pilha de
`operand_at_depth_ceiling` (o `reserve(16)` pedido estouraria o teto de
`alloc_stress`: 1.076.730 B > 1.010.000 B — o 8 ficou medido em 976.738 B);
`terms.reserve()` no `canon_render` e `factors.reserve()` no
`render_monomial`; cache estático do preset em `default_rewrite_functors`
(rota quente de `build_candidates`, sem mudar a assinatura pública).

| Operação | allocs/op: original → 1ª → **2ª** | µs/op: original → 1ª → **2ª** |
|---|---:|---:|
| integrate `x²·exp(-x)` | 5317 → 5009 → **4178** (−21,4%) | 345 → 329 → **290** |
| differentiate ordem 2 | 2128 → 1951 → **1231** (−42,1%) | 124 → 112 → **80** |
| reduce_inequality `(x+1)/(x-1)>0` | 3547 → 3345 → **2813** (−20,7%) | 362 → 357 → **331** |
| reduce_inequality `x²>1` | 2214 → 2054 → **1724** (−22,1%) | 232 → 230 → **214** |
| simplify `(x²−1)/(x−1)` | 1679 → 1576 → **1240** (−26,2%) | 118 → 114 → **98** |
| full_simplify `sin²+cos²` | — → 1697 → **1315** | 122 → 115 → **100** |
| differentiate `sin(x²)·exp(x)` | — → 239 → **186** | — → 14,0 → **11,6** |
| series `exp(x)` ord. 6 | 990 → 906 → **854** | — → 65,4 → **62,5** |
| expand_all `(x+y)³·z` | — → 488 → **452** | — → 33,5 → **31,4** |
| format `x²+3x+1` | — → 21 → **18** | 1,09 → 1,09 → **0,98** |

O que sobra agora é estrutural, não acessos: criação de nós
(`IntrusivePtr::make`, 1 alocação de 88 B por nó), crescimento de vetores
de monômios em `poly_canon` e cópias de `flat_ordered_map`. Atacar isso
é decisão de representação (ex.: arena de nós / chave de monômio sem
vetor), não de call site — fora desta rodada por risco.

## Reproduzir

```sh
cmake --preset host-dev -B build-dbg -DCMAKE_CXX_FLAGS="-g -O2 -fno-omit-frame-pointer"
cmake --build build-dbg --target symmath -j
g++ -std=c++17 -O2 -g -fno-omit-frame-pointer -I include tools/bench_alloc_sites.cpp build-dbg/libsymmath.a -o bench_alloc_sites.exe
./bench_alloc_sites.exe 200
```
