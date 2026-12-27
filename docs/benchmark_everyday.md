# Benchmark do dia a dia — CPU e memória (caracterização)

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: caracterização histórica; as otimizações propostas não foram aplicadas aqui (ver `alloc_churn_hotspots.md`).

Medido em 2026-12-21, build `host-dev` (Release, `-O3`, exceções ligadas),
MinGW-W64 16.2.0, Windows. **Não são testes de stress**: os workloads são
operações representativas tiradas das suítes reais da lib (expand, factor,
simplify, differentiate, integrate, solve, reduce_inequality, Groebner…).
Objetivo: *caracterizar* pontos de otimização potenciais, não provar
regressão. Nenhuma otimização foi aplicada nesta campanha.

## Metodologia

- **Harness:** `tools/bench_everyday.cpp` — 29 operações; entrada pré-construída
  (custo da API, não da construção da entrada), warmup + janela alvo de
  200 ms por operação (reps em dobro até atingir a janela). Cada caso inclui
  `format()` do resultado (custo de apresentação do REPL, como no uso real).
  Repetição dupla: alocações/bytes **idênticos** entre runs; tempos dentro de
  ~2%.
- **Alocações:** contadores globais substituindo `operator new/delete`
  (conta alocações de nós, vetores, strings — tudo). `peak live` foi
  descartado: `delete` sem tamanho não decrementa o contador de bytes vivos
  (artefato de medição, não vazamento).
- **Suítes:** tempo de parede de cada `ctest` individual (27+8 suítes,
  `alloc_stress` excluído por ser stress).
- **Primitivas:** `tools/bench_primitives.cpp` — custo isolado de
  `args()`, construtores, `expr_equal`, `format`.
- **gprof:** build `-pg` (`build-prof/`) concluído, mas o flat profile do
  `gprof` 2.47 (MinGW) sai vazio neste binário (instrumentação e `gmon.out`
  presentes, tabela vazia) — perfil por função **não obtido**; as primitivas
  e o ranking por operação servem de evidência substituta. Registrar como
  pendência de ferramenta, não como dado.

## Ranking por tempo (µs/op) e memória

| Operação | µs/op | alocações/op | B/op |
|---|---:|---:|---:|
| `reduce_inequality (x+1)/(x-1)>0` | **362** | **3547** | **160.596** |
| `integrate x²·exp(-x)` | **345** | **5317** | **152.734** |
| `reduce_inequality x²>1` | 232 | 2214 | 98.636 |
| `differentiate` ordem 2 | 124 | 2128 | 45.911 |
| `full_simplify sin²+cos²` | 122 | 1817 | 60.420 |
| `simplify (x²-1)/(x-1)` | 118 | 1679 | 64.432 |
| `series exp(x)`, ordem 6 | 68 | 990 | 31.409 |
| `expand_all (x+y)³·z` | 34 | 501 | 22.346 |
| `groebner` sistema pequeno | 27 | 390 | 22.776 |
| `factor x⁴-5x²+4` | 29 | 201 | 10.559 |
| `factor x⁶-1` | 26 | 155 | 8.893 |
| `solve` linear 2×2 | 19 | 210 | 9.832 |
| `differentiate` ordem 1 | 15 | 266 | 6.220 |
| `solve_one x³-2==0` | 16 | 130 | 6.152 |
| `trig_factor sin²-cos²` | 14 | 196 | 7.163 |
| `trig_reduce sin²+cos²` | 13 | 183 | 7.704 |
| `expand (x+1)³` | 9 | 108 | 5.789 |
| `solve_one x²-3x+2==0` | 9 | 100 | 4.968 |
| `limit sin(x)/x @ 0` | 8 | 125 | 4.176 |
| `replace_all f(x_,x_)` | 6 | 108 | 6.969 |
| `piecewise_expand 2·\|x\|` | 5 | 94 | 2.625 |
| `determinant 3×3` | 4 | 39 | 2.952 |
| `complex_expand (1+2i)(3+4i)` | 4 | 30 | 960 |
| `power_expand (xy)^(1/2)` | 2 | 40 | 1.178 |
| `equivalent(x+1, 1+x)` | 3 | 49 | 2.344 |
| `format x²+3x+1` | 1 | 21 | 640 |
| `match_with_bindings` | 1 | 15 | 1.656 |

Observação central: **alocações/op ≈ 10–15× o tempo em µs** nas operações
caras — o custo é churn de alocação (nós `IntrusivePtr`), não aritmética.
`make_mul`/`make_add` custam ~300 ns e 6 alocações cada (ver primitivas);
uma operação com 5000 alocações paga ~1,5 ms só em alocações brutas antes
de qualquer lógica.

## Primitivas (tools/bench_primitives.cpp)

| Primitiva | ns/op | alocações/op |
|---|---:|---:|
| `symbol("x")` (cache estático) | 5,9 | 0 |
| `args()` em cadeia de 20 `Add` | 17,5 | 1 |
| `args()` em `Add` de 9 termos | 22,8 | 1 |
| `try_rational(number(42))` | 102 | 1 |
| `number(42)` (fora do cache -10..10) | 145 | 1 (96 B) |
| `make_mul` / `make_add` (3 fatores) | ~300 | 6 (200 B) |
| `format` (cadeia de 20) | 1121 | 25 |
| `expr_equal` (cadeia de 20) | 1530 | 40 |

`args()` é barato (17–23 ns) apesar de 504 call sites em `src/` — não é o
gargalo. O custo mora na construção de nós e no `format`/`expr_equal`
recursivos.

## Suítes (tempo de parede, `ctest` individual)

`gaussian` 3,37 s · `noint_multidim` 2,74 s · `math_calculus` 1,36 s ·
`math_ndsolve_parity` 0,32 s · demais ≤ 0,18 s (total ≈ 10,5 s).
As três primeiras concentram ~72% do tempo de teste do dia a dia.

## Pontos de otimização (caracterizados, não implementados)

1. **`reduce_inequality` e `integrate`** — piores em tempo *e* memória
   (150–160 KB/op). Provavelmente varreduras repetidas sobre a árvore
   (`collect_critical_boundaries` chama `solve` + prova de rootness por
   substituição; `integrate` tenta múltiplas estratégias). Medir primeiro
   por função (resolver o gprof ou instrumentar com contadores) antes de
   qualquer micro-otimização.
2. **`simplify`/`full_simplify`/`differentiate` ordem 2** — 120–124 µs e
   ~1700–2100 alocações: candidatos naturais são memoização de subárvores
   já canonicalizadas e evitar reconstruções intermediárias no
   `build_candidates`.
3. **Construção de nós** — ~300 ns/6 alocações por `make_*`: um pool/arena
   de `Node` reduziria churn em *todas* as operações, mas muda o modelo
   `IntrusivePtr` (risco alto, decisão de arquitetura — não é tweak local).
4. **`expr_equal`/`format` recursivos** — 40/25 alocações numa árvore de
   20 nós: varredura iterativa com pilha própria evitaria a alocação por
   nível de `args()`.
5. **Não fazer:** dobrar `0`/`1` em `build_mul`/`make_mul`. Testado e
   revertido (experimento registrado): quebra soundness (D04 `0·(1/x)`),
   pins estruturais de ordem/divisão e o orçamento de `OAD-103`.
   Identidades pertencem à normalização, que valida denominadores.

## Reproduzir

```sh
cmake --preset host-dev && cmake --build --preset host-dev -j
g++ -std=c++17 -O2 -I include tools/bench_everyday.cpp build/libsymmath.a -o bench_everyday.exe
./bench_everyday.exe 200
g++ -std=c++17 -O2 -I include tools/bench_primitives.cpp build/libsymmath.a -o bench_primitives.exe
./bench_primitives.exe 200
```

`build-prof/` (build `-pg`) e os executáveis `bench_*.exe`/`gmon.out` são
artefatos locais, fora do versionamento.
