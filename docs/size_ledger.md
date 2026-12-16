# size_ledger — baseline e trilha de medição da missão de tamanho

> **Retired tooling (owner decision).** The whole `tools/` tree (shell/awk/python gates, probes,
> manifests, baselines) and the historical audit records under `docs/audit/**` were deleted. Build
> tooling is CMake-only now and there is no Python in this project. Citations below to those paths
> are HISTORICAL records whose files no longer exist; recover them with `git show <commit>:<path>`.
> The ctest targets that ran them (`api_docs_inventory`, `trace_gate`, `api_surface_signatures`,
> `static_analysis_baseline`, `api_symbol_coverage`, `api_public_markers`, `text_boundary`,
> `module_budget`, `function_length`, `sanitize_wsl`) no longer exist.


> Regido por `docs/missao_otimizacao_tamanho.md` (texto canônico). Este ledger é o artefato
> vivo: baseline (§3), candidatos (§4) e histórico do ciclo (§6/§9).

## 0. Estado do repositório no baseline

- HEAD no momento da coleta: `16a3444a` ; durante a coleta o HEAD avançou para `2b0f1da`
  (mantenedor commitou lotes de outras frentes: `8be92b2` COR-05, `170ce6b` texto canônico, `2b0f1da` todo).
- **Frentes ativas observadas durante a coleta** (regra §2.9 — intocadas por mim): solver
  (`src/solver/*`, commitado como `10e5619`), linalg (`src/linalg/solve.cpp`, `rat_detail.hpp`) e agora
  **fix-s1-lote** editando `trig_identities.cpp`, `poly_canon.{cpp,hpp}`, `integ_detail.{cpp,hpp}`.
- **ARQUIVOS PROIBIDOS para mim (decisão do usuário, auditoria)**: poly_canon.cpp,
  trig_identities.cpp, solve_detail.cpp/solve.cpp, calculus/integrate.cpp + integ_detail.*.
  Meus candidatos C1/C2/C4 não colidem com essa lista — ordem humana C1→C2→C4→C3→C5 MANTIDA
  (reordem S1..S4 da §5.1 registrada como informativa, NÃO adotada).
- Os artefatos de baseline medidos refletem a árvore de HEAD `16a3444a` + WIP simplify/structural que já
  estava na árvore na medição (posteriormente commitada como `8be92b2`); o baseline atual da árvore viva
  deve ser RE-FEITO quando o solver front voltar a compilar (registrado aqui como pendência P-REFRESH).
- Gate verde antes de começar (MinGW canônico, build-f3): **ctest 36/36 passed, 0 skipped**
  (`timeout 480 ctest -j6`), incluindo goldens D01/D04 (module_core_integrity), conformidade,
  api_docs_inventory/api_surface_signatures, function_length, module_budget. Rebuild incremental
  feito imediatamente antes do ctest para garantir que os binários refletem a árvore atual.

## 1. Baseline dual-proxy (medido 2×, idêntico)

| Métrica | Proxy MinGW/COFF (build-embed) | Proxy WSL/Linux ELF (build-wsl) |
|---|---:|---:|
| `embedded_min.stripped` (= flash) | **44 046 B** | **35 016 B** |
| text vinculado | 28 144 B | 25 523 B |
| data vinculado | 4 232 (.rdata) + ~4 904 (.idata)+688 (.rsrc) | 872 B |
| bss | incluído em .data/.bss COFF | 40 B |
| pdata/xdata/eh_frame (exceções, mesmo desligadas) | 612 + 628 + 4 B | 136 + 44 B (.eh_frame/_hdr) |
| soma de objetos symmath.dir | 609 408 B código / 14 880 B dados | 633 315 B código / 14 057 B dados |
| portão ctest (65 536 B) | ok, sobra 21 490 B | n/a (portão é MinGW) |
| módulo mais pesado | calculus-integral-series 125 KiB/200 | — |

### Configuração exata dos builds

Ambos: GCC MinGW-W64 x86_64-ucrt (BrechtSanders r3) **16.2.0** no caso MinGW; GCC Ubuntu **15.2.0** no WSL.

```
MinGW build-embed : cmake -B build-embed -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=MinSizeRel
                    -DSYMMATH_ALLOW_EXCEPTIONS=OFF -DSYMMATH_EMBEDDED_PROFILE=ON -DSYMMATH_NO_IO=ON
                    (perfil aplica: -Os implícito de MinSizeRel, -fno-threadsafe-statics, -fno-ident,
                     -fno-asynchronous-unwind-tables, -fno-unwind-tables, -DSYMMATH_NO_LIBC_FLOAT,
                     -fno-enforce-eh-specs, -Wl,--gc-sections nos alvos consumidores, strip pós-link)
WSL  build-wsl     : cmake -B build-wsl -DCMAKE_BUILD_TYPE=MinSizeRel -DSYMMATH_ALLOW_EXCEPTIONS=OFF
                    -DSYMMATH_EMBEDDED_PROFILE=ON -DSYMMATH_EMBEDDED_FLAGS=ON -DSYMMATH_NO_IO=ON
                    -DBUILD_TESTING=OFF   (EMBEDDED_FLAGS era obrigatório; primeira configuração
                    a primeira configuração OMISSOU essa flag -> baseline inchado, ver §1.1)
                    (mesmas flags do perfil; ELF nativo Linux)
```

### Reprodutibilidade

- MinGW: `stat -c %s embedded_min.stripped.exe` 2× → 44 046 / 44 046 (md5 `6d7eee8f2c81b771e8f3a20493eef06d`).
- WSL: `stat -c %s embedded_min.stripped` 2× → 35 016 / 35 016 (md5 `03a36882…ac3013`).
- Oscilação COFF entre RE-links futuros é Possível (COMDAT); por isso a reprodução dupla oficial roda no ELF.

### Declaração de desvio (proxy ≈ aproximação, NÃO é xtensa)

- **44 046 B foi produzido pelo build-embed MinGW/COFF DESTE repo** — não é número de xtensa confirmado.
- O proxy é uma APROXIMAÇÃO: codegen x86-COFF/ELF ≠ xtensa `-Os`; inline e libstdc++ diferem.
  −100 B em COFF podem somar bytes no alvo real. Nenhum número de proxy é comparado com o teto 65 536 B
  como se fosse flash do chip.
- Toolchain xtensa: `which xtensa-esp32-elf-gcc` e `~/.espressif` no WSL → **AUSENTES** (verificados;
  não instalado autonomamente). Usuário mencionou ter hardware: verificação real roda ao fim da sessão ou
  a cada 5 mudanças `proxy-accepted`; regressão lá vira candidata a revert.
- Mudanças aceitas aqui entram marcadas **proxy-accepted** (critério: símbolo afetado ↓ em nm/objdump
  --size-sort nos DOIS proxies, não só total oscilante).

## 1.1 Explicação COFF×ELF (o que cada coluna mede — investigação pedida pelo usuário)

- **O que é cada número**: `stripped` = arquivo pós-`strip --strip-all` (é o que cabe em flash:
  sem tabela de símbolos nem debug). Tabela de símbolos NÃO vai para flash; em COFF ela é gigante
  (nomes COMDAT `.text$_<mangled>` por função): aqui 141 341 → 44 046 B ao stripar (~97 KB só de
  símbolos/relocações). Em ELF: 172 744 → 35 016 B.
- **ERRO CORRIGIDO NESTA REVISÃO**: a primeira versão deste ledger reportou "text vinculado
  212 256 B" para o proxy MinGW — esse número era do `symmath_demo.exe` (outro consumidor), não do
  `embedded_min`. Corrigido: text do embedded_min COFF = 28 144 B.
- **CONFIGURAÇÃO ERRADA CORRIGIDA**: o primeiro build-wsl foi configurado SEM
  `-DSYMMATH_EMBEDDED_FLAGS=ON`, que é o que ativa `-ffunction-sections -fdata-sections +
  -Wl,--gc-sections` (CMakeLists.txt:267-277). Sem ele o gc-sections não tinha o que coletar e o
  ELF retinha ~96 KB de código inalcançável → baseline inchado (116 936 B) e delta LTO inflado.
  Reconfigurado com flags idênticas ao build-embed; os números da tabela acima são PÓS-CORREÇÃO.
- **Flags conferidas lado a lado** (flags.make de ambos): `-Os -DNDEBUG -fno-exceptions -fno-rtti
  -ffunction-sections -fdata-sections -fno-threadsafe-statics -fno-ident
  -fno-asynchronous-unwind-tables -fno-unwind-tables -DSYMMATH_NO_LIBC_FLOAT -DSYMMATH_NO_IO
  -DSYMMATH_NO_EXCEPTIONS + gc-sections no link: PRESENTES NOS DOIS proxies. libstdc++ é DINÂMICA
  nos dois lados (libstdc++-6.dll no COFF; libstdc++.so.6 no ELF via ldd) — nenhuma das medidas
  conta runtime da STL; em xtensa real (estático/newlib) isso muda.
- **Resíduo COFF(44 046) > ELF(35 016)** ≈ 9 KB: .idata (4 904 B), .rsrc, .pdata/.xdata e
  codegen/versões distintas (GCC 16.2 UCRT vs GCC 15.2 Ubuntu). Mesma biblioteca, mesmo perfil,
  toolchains diferentes — nada misterioso; o ranking por símbolo é o que governa as decisões.

## 2. RAM dinâmica host — baseline comparativo (NUNCA absoluto; ponteiros 8B x86-64 vs 4B ESP32)

Ferramenta: `tools/probe_alloc.cpp` (hook operator new/delete sobre malloc, conjunto fixo de 6 operações).
Compilado no WSL contra `build-wsl/libsymmath.a`:

```
integrate sin(x)               allocs=473   pico_bytes=3424
integrate 1/(x^2-1)            allocs=14067 pico_bytes=14066   live_final=534
integrate x^3                  allocs=1322  pico_bytes=4364
differentiate sin(3x)          allocs=150   pico_bytes=2420
differentiate (x^2+x)/(x-1)    allocs=907   pico_bytes=8820
limit sin(x)/x@1               allocs=533   pico_bytes=3864   (null/reject legítimo)
```

Observação triagem: `integrate 1/(x^2-1)` dispara ~14 mil alocações — o caminho de frações parciais
(apart_common/rational.cpp) é o maior consumidor de heap por operação; candidato futuro de reserva/
acúmulo. Caveat: pico de bytes do probe é sensível ao pareamento delete-sem-size (aproximado).

### Pilha — maiores frames estáticos (-fstack-usage, build Debug host MinGW `build-sz-host`)

Comparativos antes/depois; caminhos recursivos quentes:

```
  2208  addition_formula          [algebra/trigonometric.cpp]
  2000  row_sqrt_quadratic        [calculus/integrate.cpp]
  1920  sqrt_standard_form        [calculus/integrate.cpp]
  1648  quadratic_roots           [solver/solve_detail.cpp]
  1584  depress_cubic             [solver/cardano_detail.cpp]
  1328  integrate_node            [calculus/integrate.cpp]   <- recursiva
  1280  rat_of_pow                [internal/poly_canon.cpp]  <- EXCLUÍDO (§2 canônico)
```
Somas por arquivo (frames estáticos): integrate.cpp 37 744; trig_identities.cpp 18 672 (EXCLUÍDO);
integ_detail.cpp 18 320; cardano_detail.cpp 16 496; poly_canon.cpp 15 744 (EXCLUÍDO).

### Profundidade MÁXIMA de recursão (medida; risco de crash em pilha pequena de RTOS)

Método: cópias instrumentadas fora da árvore (`.szwork/instr_*.cpp`, RAII counters, sem editar src/)
linkadas ANTES de `libsymmath.a` (`tools/probe_depth.cpp`). Resultados no conjunto fixo:

```
integrate_node (simbólica, kMaxDepth=16 em src/calculus/integrate.cpp:46):
  max observada = 4 em 12 integrandos diversos (exp(x)·cos(x), sen²·cos, x·log(x) etc.)
refine (numérica Simpson, teto kernel.max_depth=256):
  nintegrate sin [0,1] → depth 9;  nintegrate log [0,1] → 34;  nintegrate 1/√x [0,1] → 34
```

Estimativa de PIOR CASO de pilha (frames × profundidade, números host COMPARATIVOS x86-64):

- Simbólica: cadeia por nível ≈ integrate_node(1 328 B) + row_parts(672)/ibp_alone_row(624)/
  improper_primitive(400)+fold_exact(192)… ⇒ ~2,0–2,6 KB/nível; teto estrutural 16 níveis ⇒
  pior caso ~32–42 KB em x86-64. Em ESP32 os frames encolhem (ponteiros 4 B) mas uma task
  FreeRTOS típica (3 584–8 192 B) AINDA PODE ESTOURAR com expressões profundas.
- Numérica: refine 400 B × depth observada 34 ≈ 13,6 KB no host; teto 256 ⇒ limite teórico maior.

REGISTRO DE RISCO (não é achado desta missão corrigir): propostas candidatas p/ decisão humana —
(a) medir watermark real de pilha no hw xtensa quando a toolchain existir; (b) limites de profundidade
configuráveis por task. Valores x86 NÃO transferem para xtensa; repetir com -fstack-usage do
compilador xtensa (pendência da lto-missao).

## 3. LTO — dado de PROPOSTA (medido no WSL; NÃO aplicado aos builds do repo — regra §2.10)

| Build | stripped total | text | data | bss |
|---|---:|---:|---:|---:|
| build-wsl (baseline corrigido, gc-sections ON) | 35 016 | 25 523 | 872 | 40 |
| build-wsl-lto (idem + `-flto` comp&link, IPO ON) | **26 824** | **20 279** | 840 | 40 |

Delta LTO HONESTO (ambos com gc-sections): **−8 192 B (−20,7% do stripped; −20,6% do texto)**.
XTENSA REAL medido pela missão irmã (docs/TODO.md §MED-SZ-P1 §§1–2, toolchain esp-13.2.0_20260203):
controle honesto x-gcf = 192 276 B stripped (text 81 995); x-lto = 99 596 B (text 40 031) ⇒
LTO incremental = −92 680 B (−48% sobre controle) — proporcionalmente ~2× o ganho do proxy x86.
Verificado nos Kconfig do ESP-IDF master: CONFIG_COMPILER_LTO_* default n (baseline IDF real NÃO
inclui LTO; IDF já usa fsections+gc por padrão ⇒ controle correto = config com EMBEDDED_FLAGS=ON).
Goldens byte-idênticos + UBSan limpo sob LTO (lto_report §3); MinGW comprovadamente NÃO aceita
-flto (quebra de link, §3.5 do relatório). module_budget sob LTO semanticamente inválido (objetos
= IR GIMPLE): manter portões no build não-LTO.
Obs.: o primeiro delta reportado (−77%) era ARTIFATO — baseline WSL estava inchado por falta de
-DSYMMATH_EMBEDDED_FLAGS=ON (§1.1). Correção registrada em §6. Missão lto-missao refaz a medição
com goldens/stack/build-time e no xtensa real; este número aqui é só triagem. Flag global nova →
decisão humana (§9 PROPOSTA P-LTO); nenhum build do repo a aplica.
Obs.: parte do delta vem de eliminação inter-TU que gc-sections sozinho não alcança; em xtensa real
o ganho será diferente (mensurar lá quando houver toolchain).

## 4. Candidatos (ORDEM APROVADA pelo usuário: C1→C2→C4→C3→C5; C6 skipado; C7 diagnóstico na fila)

Exclusões temporárias ativas (§2 canônico ⟦ADAP-E⟧): `poly_canon.cpp`, `trig_identities.cpp`,
`calc_detail.cpp` fold_sum. Arquivos quentes de outras frentes intocados: `simplify.cpp`,
`structural.cpp` (WIP visível na árvore), manifest/TODO/decisiones.

| # | Candidato | Local | Categoria (§4) | Ganho est. | Risco | Regra §2 |
|---|---|---|---|---|---|---|
| C1 | `std::function` interno do kernel numérico → fn-pointer+ctx OU único template compartilhado; `integrate_kernel(std::function...)` = 3 792 B COFF. CHAMADORES CONFIRMADOS: só `nintegrate` e `nintegrate_black_box` (mesmo TU; integrate_kernel tem linkage interna). O black-box passa lambda CAPTURANTE (`wrapped`) → template ingênuo instanciaria ≥2× a cadeia refine → preferir ponteiro-de-função+ctx; validar instanciações por nm após a mudança | src/numeric/integrate.cpp:97,359,384,408 | overhead de abstração | centenas–~1 KB proxy | médio (numéricos bit-idênticos; pins em docs/reference/size_char_baseline_c1c2.txt) | §2.6 ordem/semântica |
| C2 | std::function por valor/parâmetro em helpers internos → PREFIRIR `const std::function&` ou function_ref interno pequeno (ptr+fn-ptr, sem alocação); templates só se ≥3 usos e medição mandar (template duplica corpo) | src/engine/rules.cpp:44,63; engine/definitions.cpp:131; internal/walk.hpp:22,32 | overhead de abstração + allocs | dezenas–centenas | médio | §2.6 |
| C3 | dead code confirmado por `.map` (regra 8): symbols vivos por registro/ctor que embedded_min não usa | levantar com -Wl,-map no build-wsl | código morto | variável | baixo-médio | §2.8/§4.8 |
| C4 | frações parciais (14 067 allocs/op): PERFIL DE CALL-SITES FEITO (backtrace, build-wsl-dbg): dominam `expr_equal` (expression.cpp:397/414 via operator==→normalize_container calc_detail.cpp:349) e `leaf_key` (poly_canon.cpp:121) — intermediários/canonicalização, NÃO crescimento de vetor ⇒ reserve() sozinho NÃO resolve; conforme acordado vira PROPOSTA (não reestruturar) | src/algebra/rational.cpp + src/calculus/calc_detail.cpp:349 | heap/allocs | ~14k allocs/op endereçáveis | alto (toca canonicalização) | §5.4 proposta |
| C5 | tabelas static não-const → constexpr/const | grep inicial não achou candidatas óbvias; revarredura fina pós-gate | RAM estática | provável ~0 | baixo | — |
| ~~C6~~ | SKIPADO por decisão do usuário: ganho estimado (dezenas B) viola limiar 64 B + aumenta complexidade (§7). Retomar só com sobra de tempo e portões intactos | calculus/integ_*.cpp | — | <64 B | — | §7 |
| C7 | DIAGNÓSTICO `integrate_node` (14 136 B ELF — maior símbolo): suspect = switch gigante + inlining de lambdas sob -Os; testar `__attribute__((noinline))`/`inline` em subfunções como mudança PEQUENA e MEDIDA (limite de inlining, não reescrita); fila após C4/C3 conforme ganho medido | src/calculus/integrate.cpp:108-840 | tamanho de codegen | variável (medir) | médio (quente c/ regressão documentada) | §5.2/§5.4 |

Fora de alcance nesta fase (excluídos/quentes): `integrate_node` (14 136 B ELF — maior símbolo do
alvo; reescrita ampla exige ganho medido prévio §5.4), trig_id_node_rule/rat_of/atom_key_of/candidate_impl/
fold_operands (trig_identities.cpp — DEC-04/06), canon_polynomial/rat_of/canon_render (poly_canon.cpp —
DEC-02/08), fold_exact (calc_detail.cpp — N3 pendente apenas p/ fold_sum; outros símbolos de calc_detail
serão reavaliados quando N3 executar).

### 4.1 Checklist PRÉ-APLICAÇÃO (exigido pelo usuário; TODOS verdes antes da 1ª mudança aceita)

| # | Item | Status |
|---|---|---|
| 1 | Explicação COFF×ELF publicada (§1.1), incl. correção do erro de config do build-wsl | FEITO |
| 2 | Controle xtensa sem LTO (-Os+gc) | FEITO pela lto-missao: x-gcf=192 276 B / text 81 995 (docs/TODO.md §MED-SZ-P1 §2) |
| 3 | Profundidade máxima de recursão registrada (§2bis: integ_node max 4/teto 16; refine max 34/teto 256) + pior-caso estimado | FEITO |
| 4 | Lista de chamadores lambda-capturante do C1 (só nintegrate/nintegrate_black_box; black-box captura ⇒ fn-ptr+ctx) | FEITO (§4) |
| 5 | Perfil call-site das ~14k alocações do integrate 1/(x²−1): dominam expr_equal/normalize_container/leaf_key → C4 vira PROPOSTA | FEITO (§4) |

## 5. Top-60 símbolos — ranking ELF (proxy WSL, autoritativo p/ aceitação) + coluna COFF

| # | Bytes ELF | Bytes COFF | Símbolo | Módulo |
|---:|---:|---:|---|---|
| 1 | 14136 | 14624 | `(anonymous namespace)::integrate_node(Expression const&, Expression con…` | src/calculus/integrate.cpp |
| 2 | 5747 | 5840 | `(anonymous namespace)::row_sqrt_quadratic(Expression const&, Expression…` | src/calculus/integrate.cpp |
| 3 | 5496 | 5280 | `diff_core(Expression const&, Expression const&, Assumptions const&)` | src/calculus/diff_detail.cpp |
| 4 | 5174 | 5760 | `calc_integ::basis_self_rule(Expression const&)` | src/calculus/integ_trigpow.cpp |
| 5 | 5121 | 4816 | `calc_integ::plan_proper_rational(Expression const&, Expression const&, …` | src/calculus/integ_detail.cpp |
| 6 | 4904 | 4576 | `calc_integ::radical_forms_equal(Expression const&, Expression const&, E…` | src/calculus/integ_radical.cpp |
| 7 | 4473 | 4368 | `(anonymous namespace)::apart_common(Expression const&, std::optional<st…` | src/algebra/rational.cpp |
| 8 | 2099 | 2000 | `solver_detail::signed_sqrt(Rational const&, Rational const&)` | src/solver/solve_detail.cpp |
| 9 | 1905 | 1824 | `(anonymous namespace)::subst_node(Expression const&, (anonymous namespa…` | src/engine/term_apply.cpp |
| 10 | 1895 | 1808 | `limit_detail::eval_at(Expression const&, Expression const&, Rational co…` | src/calculus/limit_detail.cpp |
| 11 | 1832 | 1840 | `calc_integ::(anonymous namespace)::read_poly(Expression const&, Express…` | src/calculus/integ_detail.cpp |
| 12 | 1829 | - | `detail::rat_determinant(std::vector<std::vector<Rational, std::allocato…` | src/linalg/rat_detail.cpp |
| 13 | 1796 | 1760 | `(anonymous namespace)::fold_operands(bool, Expression const&, CanonBudg…` | src/internal/trig_identities.cpp |
| 14 | 1795 | 1600 | `(anonymous namespace)::reduce_tree(Expression const&)` | src/algebra/trigonometric.cpp |
| 15 | 1556 | - | `(anonymous namespace)::split_fraction(Expression const&)` | src/algebra/structural.cpp |
| 16 | 1368 | - | `calc_integ::(anonymous namespace)::coordinates_of(Expression const&)` | src/calculus/integ_closure.cpp |
| 17 | 1334 | - | `lu_solve(LUFactors const&, std::vector<Expression, std::allocator<Expre…` | src/linalg/solve.cpp |
| 18 | 1334 | - | `(anonymous namespace)::run_rewrites(Expression const&, RewriteTable con…` | src/engine/definitions.cpp |
| 19 | 1332 | - | `algebra_detail::poly_eval_at(std::map<std::vector<std::pair<std::__cxx1…` | src/algebra/simplify_detail.cpp |
| 20 | 1313 | - | `division_step(std::map<std::vector<std::pair<std::__cxx11::basic_string…` | src/internal/poly_canon.cpp |
| 21 | 1282 | - | `(anonymous namespace)::lit_of_depth(Expression const&, int)` | src/algebra/complex.cpp |
| 22 | 1173 | 1600 | `solver_detail::quadratic_roots(Rational const&, Rational const&, Ration…` | src/solver/solve_detail.cpp |
| 23 | 1171 | 1600 | `truncate_to_order(Expression const&, Expression const&, long long)` | src/calculus/series.cpp |
| 24 | 1157 | - | `(anonymous namespace)::run_scan(Expression const&, Expression const&, R…` | src/numeric/roots.cpp |
| 25 | 1153 | - | `(anonymous namespace)::dump(Expression const&, text::Buffer&)` | src/core/format.cpp |
| 26 | 1144 | - | `(anonymous namespace)::walk(Expression const&, (anonymous namespace)::W…` | src/algebra/complex.cpp |
| 27 | 1137 | - | `(anonymous namespace)::eval_add_or_mul(Expression const&)` | src/algebra/structural.cpp |
| 28 | 1113 | - | `(anonymous namespace)::fold_pow(Expression const&)` | src/algebra/complex.cpp |
| 29 | 1109 | - | `(anonymous namespace)::bisect(Expression const&, Expression const&, Rat…` | src/numeric/roots.cpp |
| 30 | 1096 | - | `complex_conjugate(Expression const&)` | src/algebra/complex.cpp |
| 31 | 1096 | - | `linear_solve(Matrix const&, std::vector<Expression, std::allocator<Expr…` | src/linalg/solve.cpp |
| 32 | 1072 | - | `calc_integ::param_divide(std::vector<Expression, std::allocator<Express…` | src/calculus/integ_detail.cpp |
| 33 | 1048 | - | `calc_detail::affine_shape(Expression const&, Expression const&)` | src/calculus/calc_detail.cpp |
| 34 | 1042 | - | `find_root_bracketed(Expression const&, Expression const&, Rational cons…` | src/numeric/roots.cpp |
| 35 | 1040 | - | `complex_abs(Expression const&)` | src/algebra/complex.cpp |
| 36 | 1028 | - | `(anonymous namespace)::beta_once(Expression const&)` | src/engine/term_apply.cpp |
| 37 | 1026 | - | `(anonymous namespace)::row_param_quadratic(Expression const&, Expressio…` | src/calculus/integrate.cpp |
| 38 | 913 | - | `solver_detail::divisor_candidates(Integer const&, unsigned long)` | src/solver/solve_detail.cpp |
| 39 | 913 | - | `num_detail::(anonymous namespace)::sample_node(Expression const&, Expre…` | src/numeric/num_detail.cpp |
| 40 | 902 | - | `node_invariants_hold(Expression const&)` | src/core/node_invariants.cpp |
| 41 | 873 | - | `ef::(anonymous namespace)::int_square_root(Integer const&, Integer*)` | src/algebra/expand_factor_detail.cpp |
| 42 | 873 | - | `(anonymous namespace)::leaf_key(Expression const&)` | src/internal/poly_canon.cpp |
| 43 | 853 | - | `(anonymous namespace)::match_squared(Expression const&, FnKind, (anonym…` | src/internal/trig_identities.cpp |
| 44 | 840 | - | `Integer::operator*(Integer const&) const` | src/core/integer.cpp |
| 45 | 834 | - | `(anonymous namespace)::solve_linear_system(std::vector<Expression, std:…` | src/solver/solve.cpp |
| 46 | 822 | - | `(anonymous namespace)::tidy(Expression const&)` | src/calculus/diff_detail.cpp |
| 47 | 818 | - | `(anonymous namespace)::univariate_view(Expression const&, Expression co…` | src/numeric/roots.cpp |
| 48 | 803 | - | `integrate_definite(Expression const&, IteratedRange const&, IntegrateOp…` | src/calculus/integrate.cpp |
| 49 | 802 | - | `(anonymous namespace)::apply_definitions(Expression const&, RewriteTabl…` | src/engine/definitions.cpp |
| 50 | 800 | - | `(anonymous namespace)::factor_polynomial(Expression const&, Assumptions…` | src/algebra/factor.cpp |
| 51 | 792 | - | `Integer::divmod(Integer const&) const` | src/core/integer.cpp |
| 52 | 785 | - | `solver_detail::(anonymous namespace)::push_cube_side(std::vector<Expres…` | src/solver/cardano_detail.cpp |
| 53 | 784 | - | `solver_detail::univariate_coeffs(Expression const&, Expression const&, …` | src/solver/solve_detail.cpp |
| 54 | 649 | - | `algebra_detail::rf_reduce(algebra_detail::RatFn const&, CanonBudget&)` | src/algebra/simplify_detail.cpp |
| 55 | 644 | - | `Integer::operator+(Integer const&) const` | src/core/integer.cpp |
| 56 | 642 | - | `differentiate(Expression const&, std::initializer_list<DiffVar>)` | src/calculus/differentiate.cpp |
| 57 | 641 | - | `monomial_list(Expression const&)` | src/algebra/polynomial.cpp |
| 58 | 632 | - | `detail::grid_to_matrix(std::vector<std::vector<Rational, std::allocator…` | src/linalg/rat_detail.cpp |
| 59 | 632 | - | `(anonymous namespace)::linear_interpolation(Interpolant const&, long lo…` | src/numeric/ode.cpp |
| 60 | 628 | - | `calc_integ::reduce_param_quotient(Expression const&, Expression const&)` | src/calculus/integ_detail.cpp |

Legenda: `-` = símbolo fora do recorte top-60 COFF (≥1 600 B no proxy MinGW) ou nome renderizado
diferentemente entre toolchains (inline/clone divergem); não significa ausência no objeto COFF.

Top-60 COFF sem equivalência direta no ELF (nomes/inline divergem entre toolchains):

- 8384 B — `trig_id_node_rule(Expression const&, Assumptions const&, CanonBudget&)` — src\internal\trig_identities.cpp.obj
- 8368 B — `eigensystem(Matrix const&, ClosedFormPolicy)` — src\linalg\eigen.cpp.obj
- 7776 B — `calc_detail::fold_exact(Expression const&)` — src\calculus\calc_detail.cpp.obj
- 6784 B — `polynomial_gcd(Expression const&, Expression const&)` — src\algebra\polynomial.cpp.obj
- 5584 B — `ef::(anonymous namespace)::recurse_factor(std::map<std::vector<std::pai…` — src\algebra\expand_factor_detail.cpp.obj
- 4800 B — `(anonymous namespace)::verified_vector(Matrix const&, Expression const&…` — src\linalg\eigen.cpp.obj
- 4656 B — `ode_solve_numeric(OdeSystem const&, OdeRange const&, OdeOptions const&)` — src\numeric\ode.cpp.obj
- 3904 B — `calc_integ::closure_antiderivative(Expression const&, Expression const&)` — src\calculus\integ_closure.cpp.obj
- 3824 B — `(anonymous namespace)::solve_single_unknown(std::vector<Expression, std…` — src\solver\solve.cpp.obj
- 3792 B — `(anonymous namespace)::integrate_kernel(std::function<std::optional<dou…` — src\numeric\integrate.cpp.obj
- 3648 B — `canon_polynomial[abi:cxx11](Expression const&, Assumptions const&, Cano…` — src\core\equivalence_canon.cpp.obj
- 3488 B — `solver_detail::ferrari_rational_factorization(std::vector<Rational, std…` — src\solver\cardano_detail.cpp.obj

Gerado por: `python tools/embedded_symbols.py build-embed 60` + `bash tools/wsl_measure.sh build-wsl`
(.szwork/*.tsv intermediários; scripts no repo).

### 5.1 VIVOS NO BINÁRIO VINCULADO (pós-gc-sections) — a realidade da métrica primária

O ranking §5 é POR OBJETO (nm dos .o). No binário vinculado `embedded_min` (o alvo do portão
de flash), o gc-sections remove TUs inteiros não exercitados pelo consumidor mínimo:
integrate_node/diff_core/regras trig/canon NÃO ESTÃO MAIS NO CONJUNTO VIVO. Sobrantes reais
(nm --size-sort no exe, símbolo total vivo 21 073 B, lib ~17,7 KB):

```
  1153  dump(Expression, Buffer)                       [core/format.cpp]
   859  Rational::Rational(Integer, Integer)  ×2 clones [core/rational_value.cpp]
   840  Integer::operator*(Integer)                    [core/integer.cpp]
   792  Integer::divmod(Integer)                       [core/integer.cpp]
   695  structural_order                              [core/equivalence.cpp]
   689  main (exemplo)                                [examples/embedded_min.cpp]
   644  Integer::operator+(Integer)                    [core/integer.cpp]
   478  text::format_fixed(double, uint, string)       [internal/text.*]
   444  Integer::to_decimal                           [core/integer.cpp]
   442  fn_kind_name(FnKind)                          [core/*]
   412+348  format(Assumptions)/format(Assumption)    [core/format.cpp]
   289+237+233  std::vector<unsigned int> _M_fill_append/operator= ×2 (instanciações libstdc++)
```

CONSEQUÊNCIA PARA A ORDEM APROVADA (decisão humana pendente):
- C1/C2 (std::function em numeric/integrate.cpp e engine/rules.cpp) NÃO MOVEM o portão de flash:
  esses TUs nem são linkados no embedded_min. Seguem válidos apenas contra Heap-alocações por
  operação (métrica secundária) ou se o firmware real consumir mais API que embedded_min.
- Candidatos recalculados sobre os SOBREVIVENTES (proposal de reordem, aguardando OK):
  S1 cluster dump/format/fn_kind_name (~3,2 KB somados; core-format) — dedup/compressão de
     switches com saída byte-idêntica coberta por goldens; risco baixo-médio.
  S2 cluster Rational/Integer bignum (~4,4 KB incl. dois clones de 859 B do mesmo ctor) —
     risco ALTO (semântica aritmética exata); só micro-mudanças sem tocar semântica.
  S3 instanciações std::vector<unsigned int> vivas (~0,76 KB + alocações por chamada em
     comparações internas); remover temporários pode cortar instanciação E heap.
  S4 structural_order (695 B) — caminho quente de ordenação canônica: mexer exige prova de
     equivalência total (regra §2.6); provável PROPOSTA.
## 6. Trilha do ciclo (histórico)

- **CONGELADO para aplicação** (ordem aprovada C1→C2→C4→C3→C5→C6; gate humano respondido):
  nenhum edit em código de lib até (a) frente solver compilar de novo, (b) relatório LTO sair
  (missão lto-missao pode mudar ranking), (c) P-REFRESH do baseline feito.
- **Caracterização C1/C2 escrita e capturada ANTES de qualquer mudança** (permitido pelo gate):
  `tools/probe_c1c2.cpp` compilado no WSL contra `build-wsl/libsymmath.a` (pré-WIP solver).
  Saída completa preservada em `.szwork/char_baseline_c1c2.txt`; resumo dos PINs:

  ```
  C1 nint sin [0,1]: Converged failure=0 evals=1837 value=22984884706593/50000000000000
       +- 1/1e15 bound=Estimated; idêntico no caminho black-box e com digits pedido 20 (cap 15)
  C1 nint x^3 [0,1]: Converged evals=5 value=1/4 ±1e-15 Estimated
  C1 nint 1/x [0,1]: Diverged failure=2 evals=4 (polo borda; AUSÊNCIA honesta pineada)
  C1 nint 1/x^2 [-1,1]: NonIntegrableSingularity failure=2 warnings=[Interior,...] evals=0
  C1 nint 1/sqrt(x) [0,1]: EvaluationLimit failure=3 evals=34297 (escada INT-10 esgotada —
       caso caro+ausência honesta; refactor do Sampler deve reproduzir EXATAMENTE este evals)
  C1 nint log(x) [0,1]: Converged evals=12325 value=-1.000000003651343 ±3.1e-6
  C2 simplify pins: x+0→x, 0+x+0→x, x*1→x, x*0→0, x^1→x, x^0→1, sin(0)→0, cos(0)→1,
     exp(0)→1, log(1)→0 (format strings exatos no arquivo de saída)
  Heap/op (hook new/delete, comparativo host): nint sin 1 134 601 allocs; nint_bb sin 1 134 595;
     simplify x+0 406; simplify x*1+x*0 1 014
  C4 referência simbólica: integrate 1/(x²−1) = add(add(mul(1/2,log(add(-1,x))),
     mul(-1/2,log(add(1,x)))),C) — saída pineada p/ teste de caracterização do C4
  ```

- **Correção de método registrada**: primeiro build-wsl vinha SEM SYMMATH_EMBEDDED_FLAGS=ON
  (sem function/data-sections+gc-sections) → baseline WSL inchado em 116 936 B e delta LTO
  inflado em −77%. Reconfigurado; valores honestos: WSL 35 016 B, delta LTO −8 192 B. Tabela e
  explicação em §1/§1.1/§3.
- **Profundidade de recursão medida** por instrumentação externa (`.szwork/instr_*.cpp` +
  `tools/probe_depth.cpp`, sem editar src/): ver §2.
- **Perfil de alocações** (`tools/probe_alloc_sites.cpp`, backtrace raw + addr2line, build
  dedicado build-wsl-dbg): top sites de integrate 1/(x²−1) = expr_equal (expression.cpp:397/414),
  normalize_container (calc_detail.cpp:349), leaf_key (poly_canon.cpp:121). Saída bruta em
  `.szwork/alloc_sites.txt`. Conclusão: intermediários/canonicalização ⇒ C4 vira PROPOSTA.
- **OBSERVAÇÃO DE DESCOBERTA (material p/ proposta futura, NÃO implementada): o kernel numérico faz
  ~1.1M alocações por operação porque cada amostra re-avalia a árvore Expressão inteira — a maior
  alavanca de heap medida até agora; reescrever o sampler foge do escopo mínimo atual (§5.4 sem
  ganho medido prévio), portanto vira PROPOSTA se o usuário quiser atacá-la.

- **Relatório LTO recebido (lto-missao)**: decomposição 90,9% sectioning+gc / 9,1% LTO incremental
  no x86; xtensa real medido (LTO incremental −48%). Confirmado o §1.1/§3 corrigido deste ledger.
  NOVO DADO CRÍTICO (§5.1): no consumer mínimo pós-gc, integrate/diff/trig/canon não são linkados —
  candidatos C1/C2 não movem o portão de flash. REORDEM proposta (S1..S4) aguarda decisão humana.

- **P-REFRESH executado (árvore pós-fix-s1-lote parcial, HEAD a8b886a + WIP)**: proxy MinGW
  44 046 B (mesmo tamanho, md5 novo 31beb3a0…); proxy WSL 35 016 B INALTERADO (text 25 523) —
  consistente: os TUs que o fix-s1-lote edita nem são linkados no consumer mínimo, logo o baseline
  do portão é imune às edições delas. ctest build-f3 rebuildado e 100% verde (36/36; primeira
  passada falhou só por binário stale). Checklist pré-aplicação completo → ciclo destrancado
  nesta ordem; C1 inicia com caracterização já pineada (§ docs/reference/size_char_baseline_c1c2.txt).

- **C1 APLICADO NA WORKING TREE, ACEITAÇÃO PENDENTE DE PORTÕES** (src/numeric/integrate.cpp,
  único arquivo tocado): Sampler std::function → struct fn-ptr+ctx (mesmo TU, sem templates por
  chamador). Medido: objeto integrate.cpp COFF 10 512→9 728 (**−784 B**); ELF 9 281→8 421
  (**−860 B**); binários vinculados inalterados nos dois proxies (44 046 / 35 016 — TU fora do
  conjunto vivo do consumer mínimo, esperado). Caracterização byte-idêntica ao pin
  (docs/reference/size_char_baseline_c1c2.txt); heap/op nint: −2 allocs e pico −64 B por operação.
  Portões: build-embed ok; build-f3 tem 2 falhas EXTERNAS a este diff — module_algebra_trig_identities
  (fix-s1-lote editando o teste agora) e function_length (violação nova de api_shape_test.cpp:2100
  trazida pelo commit NUM-05 de outra frente; nenhum VIOLA em src/numeric/integrate.cpp). Regra §9:
  parado aqui, sem commit, até os portões ficarem verdes por conta das frentes donas ou decisão humana.

- **C1 EM ESPERA DESTRUABLE (decisão humana: opção (a))**: portões vermelhos ALHEIOS não aceitam
  nem rejeitam C1 — apenas aguardam. Destravamento em curso: EQU-001 (fix-s1-lote) e microlote
  FLG-01 (refactor de api_shape_test.cpp:2100 pelo autopiloto). Ao fecharem: rebaser se necessário
  (verificar que src/numeric/integrate.cpp não recebeu WIP alheio), refazer build-f3+ctest completo,
  regravar medições dual-proxy pós-rebase no ledger e pedir commit ao mantenedor com ack serial.
  Estado na última varredura: HEAD 32dcf77; violFLG presente; trig_identities.{cpp,test} ainda em edição.

- **C1 RE-FEITO PÓS-REBASE (HEAD fad5e52) — PRONTO PARA COMMIT**:
  * Passo 1: src/numeric/integrate.cpp sem commits alheios em 32dcf77..fad5e52; diff meu intacto
    (+35/−10). Passo 2: build-f3 rebuildado, ctest COMPLETO 100% verde 36/36 (function_length rc=0,
    ratchet FLG-01/HY-02 landingou antes).
  * Passo 3 medições pós-rebase: objeto integrate.cpp COFF 10 512→9 728 (**−784 B**); ELF
    9 281→8 421 (**−860 B**); embedded_min MinGW 44 046 e WSL 35 016 (inalterados — TU fora do
    consumer mínimo). Caracterização: contra o pré-C1 REAL da base atual (objeto antigo trocado na
    frente da archive), a ÚNICA diferença é o ganho de C1: −2 allocs/op e pico −64 B por operação;
    saídas byte-idênticas. Pino de referência regravado em docs/reference/size_char_baseline_c1c2.txt
    (obs.: simplificação x^0 mudou de comportamento entre 16a3444 e fad5e52 por decisão de outra
    frente — NÃO causada pelo C1; registradas aqui para honestidade do pin).
  * INCIDENTE DE INFRA registado: build-embed foi reconfigurado por terceiro às 18:13 com
    SYMMATH_EMBEDDED_FLAGS=OFF (gc-sections inerte → portão saltou para 121 358 B) e build-wsl foi
    apagado. RESTAUREI ambos à config canônica (EMBEDDED_FLAGS=ON); números acima são pós-restore.
    Agentes que usarem build-embed/build-wsl devem manter esse flag — é o contrato do perfil.
  * Passo 4: pedido de commit disparado ao mantenedor-docs; ack serial antes do C2.

- **C2 APLICADO E MEDIDO (src/engine/rules.cpp)** — drop_from_add(std::function por valor) →
  ponteiro-de-função; captura 8B vive no SBO do libstdc++ ao entrar no RuleFunction. Única mudança;
  chamador único add_zero_rule(is_zero); drop_from_add é interno (namespace anônimo, sem header
  público). Medições: objeto rules.cpp text COFF 9 280→9 072 (**−208 B**), ELF 10 266→10 077
  (**−189 B**); caminho público algebraic_rules()+transform(x+0): allocs 27→25 (**−2/op**) e pico
  heap 1 092→1 060 (**−32 B**, caixa da predicate sumiu). Binários vinculados inalterados
  (44 046 / 35 016 — TU fora do consumer mínimo). Caracterização c1c2: saídas inalteradas.
  Portões: ctest build-f3 36/36 verde; function_length rc=0; module_budget ok. Probe dedicado:
  tools/probe_rules_alloc.cpp (reprodutível). Nota honesta: simplify() NÃO usa RuleSet — ganho de
  heap vale na API pública de transform/rules, não no caminho de simplificação.

- **C4 REGISTRO-ONLY concluído (perfil fechado — vira PROPOSTA formal no size_report)**:
  integrate 1/(x²−1) = 14 065 allocs; agregação por call-site (probe_alloc_sites + addr2line):
  ~11 247 (80%) são temporários de Integer (storage vector<unsigned int>: ctor/divmod/operator-)
  durante normalização racional/polimonial; ~884 nós Expression; ~700 chaves Rb_tree de monômios
  (map<vector<pair<string,int>>,Rational>). reserve() NÃO ataca os 80% → sem código alterado,
  conforme acordo; proposta registrada em docs/TODO.md §MED.
- **C3 INVESTIGADO pelo .map (regra §4.8) — SEM CANDIDATOS**: relink dedicado com -Wl,-Map no WSL;
  text retido no link do consumer mínimo = 17 953 B, todo em módulos-core pequenos (integer.cpp
  5 858, expression.cpp 3 431, format.cpp 2 415…). gc-sections já removeu TODO inalcançável; nada
  morto por teste/registro sobrou. Sem mudança de código.
- **C5 VARREDURA — NO-OP**: único static mutável da lib é o store de trace (sob guarda
  SYMMATH_TRACE, compilado a nada no embarcado). RAM estática do binário vinculado: .data 8 B +
  .bss 40 B — sem tabelas a converter, sem buffers sobredimensionados visíveis.
- **MISSÃO ENCERRADA (fila C1..C5 exaurida; top-60 dos dois proxies analisado — §8)**: relatório
  final escrito em docs/TODO.md §MED. ACEITAS: 8f94d36 (C1) e 5853732 (C2), ambas
  proxy-accepted com ack serial do mantenedor. Próxima onda (S1..S4 sobre sobreviventes do gc)
  depende de decisão humana.

### 6.x MAPEAMENTO EXPLÍCITO DOS ELOS DA ORDEM VINCULANTE (§APÊNDICE QV2) — trilha para leitura humana

- **elo 1 destruição iterativa** ✅ landeado (`f1ec91c`, VIA D ratificada E1-E3; heap ±0 medido:
  allocs=0 em cadeia 500 + DAG; stack-test 64 KB status-quo SEGFAULT rc=139 vs VIA-D rc=0) —
  bisseção NOVA pós-VIA-D ✓ (N\*=509/510, dominator canon-construction; old N\*=202 preservada com
  rótulo módulo-a-módulo, nunca substituída) e fechamento SZ-P4 ✓ (`afe40c1`) com [PROVISÓRIO-TODO]
  512 vivo aguardando DEC humano.
- **elo 2 HWM-com-LTO** ⛔ BLOQUEADO-HONESTAMENTE por tooling, causa registrada: QEMU dinâmico exige
  libSDL2 sem sudo (+ pool 404 na distro) e `-fstack-usage` sob -flto NÃO mede inlining inter-TU
  honestamente. O que existe hoje é HWM ESTÁTICO sem LTO rotulado como tal (~Node 560 B fixo ·
  canon ≈592 B/nível · FreeRTOS 6–14 níveis, §8@`afe40c1`). Saídas propostas ao usuário:
  (i) sudo libsdl2-2.0-0 no WSL ⇒ faltam: execução dinâmica do consumer sob pilha real de task;
  (ii) hardware físico xtensa ⇒ faltam: nada além do acesso físico ao alvo;
  (iii) aceitar HWM estático rotulado como suficiente com risco assumido POR ESCRITO ⇒ falta a
  validação de frames pós-inlining inter-TU — exatamente o que -flto quebra (frames crescem).
- **elo 3 LTO Fase 2** = a PROPOSTA documentada em docs/TODO.md §MED §7 (documento de decisão;
  flip NÃO aplicado). Frase literal exigida pelo usuário:
  "LTO Fase 2 PERMANECE GATED atrás do HWM-com-LTO; pulado para sampler racional diádico por
  bloqueio de tooling documentado".
- **elo 4 sampler racional diádico** — ordem final com os dois pins pré-definidos (byte-idêntico
  evals=1837 sem truncamento + novo pin com cota PROVADA de erro, F10 intacto); avaliação da rota
  potências-de-2 ⇒ divmod vira shift contra o dominador bignum medido em 98,4% das allocs.


## 7. Artifacts host — potencial de encolher os exes de teste (dado medido; SEM flag nova)

Demanda do usuário: ver até onde os executáveis HOST encolhem. Medição em builds dedicados
experimentais (build-hgc-gc/build-hgc-os, MinGW/COFF GCC 16.2; apagados após uso). Builds
canônicos NÃO foram tocados. Resumo durável: docs/reference/size_artifacts_host.md.

| Alvo | f3 bruto | +sectioning+gc | f3 pós-strip | MinSizeRel | MinSizeRel+strip |
|---|---:|---:|---:|---:|---:|
| symmath_api_test | 7 247 KB | 8 881 (+22,5%) | 2 074 KB | 1 410 KB | 893 KB (−87,7%) |
| module_cross_domain | 6 269 KB | 7 498 (+19,6%) | 1 714 KB | 1 198 KB | **746 KB (−88,1%)** |
| physics_math_test | 5 962 KB | 7 158 (+20,1%) | 1 598 KB | 1 122 KB | 683 KB (−88,5%) |
| symmath_usage_test | 5 702 KB | 6 782 (+18,9%) | 1 510 KB | 1 063 KB | 640 KB (−88,8%) |
| module_calculus_integral_series | 4 719 KB | 5 542 (+17,4%) | 1 375 KB | 973 KB | 629 KB (−86,7%) |
| libsymmath.a | 28,7 MB | 31,9 MB (+11,2%) | — | 2,3 MB (−92%) | — |

Diagnósticos refinados:
- gc-sections é INÓCUO nos testes host: eles referenciam quase toda a API (text do cross_domain
  sobe 1 355→1 384 KB com gc ativo). O ganho do embedded_min vem do consumidor-subconjunto
  minúsculo, não da flag isolada → flag SYMMATH_HOST_GC default ON REJEITADA pelo usuário
  (aumentaria artefatos +19% em disco).
- Custo dominante do f3 = BUILD_TYPE vazio (-O0): inline duplicado sem otimização + relocs/
  símbolos (~74% do exe é stripável).
- COMDAT real por objeto (f3, contagem .text$): poly_canon 895, integrate 800, trig_identities
  799, simplify 371, rules 297, expression 230 (refina o diagnóstico original de 3 892 seções).
- ICF indisponível localmente: ld.bfd do MinGW rejeita --icf=all; lld ausente.

Procedimento manual reproduzível (quando quiser artefatos pequenos, sem flag no repo):
```
cmake -S . -B build-host-small -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=MinSizeRel \
      -DSYMMATH_ALLOW_EXCEPTIONS=OFF
cmake --build build-host-small -j6
mkdir out-small && for f in build-host-small/*.exe; do cp "$f" out-small/; \
  strip --strip-all "out-small/$(basename $f)"; done   # ou: strip --strip-all cópia individual
```
- **Demanda USUÁRIO "artifacts host" CONCLUÍDA-DADO (opção 2)**: tabela completa em §7 +
  resumo durável em docs/reference/size_artifacts_host.md. Rational da decisão registrada:
  flag CMake opt-in SYMMATH_HOST_GC REJEITADA pelo usuário após a surpresa negativa mensurada
  (gc+sectioning AUMENTA artefatos host +19%; testes referenciam toda API). Alavancas reais
  documentadas como procedimento manual (MinSizeRel + strip pós-build): −88% em cross_domain.


## 8. D4 high-water-mark xtensa — primeira passada (frames reais esp-13.2.0; QEMU pendente)

Ordem vinculante do usuário coloca D4 ANTES de D2/D3. Toolchain xtensa real do lab da missão
irmã (esp-13.2.0_20260203) sob `-Os` + perfil contratual; `-fstack-usage` por TU (somente leitura
de src/). Profundidades medidas no host são lógicas (corpus idêntico roda em qualquer ISA).

| Família | Frame/nível XTENSA | Profundidade (medida/teto) | Pior caso estimado |
|---|---|---|---|
| integração simbólica | integrate_node 576 + row até 208 (+fold/cadeia) ≈ 0,9–1,2 KB | 4 observada / kMaxDepth=16 | 4 níveis ≈ 3,6–4,8 KB; teto ≈ 14–19 KB |
| derivação | diff_core 336 B | corpus raso | proporcional à árvore |
| canon | rat_of 352 / canon_polynomial 240 B | budget-limited | proporcional |
| numérica refine | 208 B | 34 observada / teto 256 | 34 ≈ 7,1 KB; teórico 53 KB |
| construção (node_build) | push_operand 144 / rebuild 64 B + cascata shared_ptr | — | frame raso; risco = N×~32–64 B no release recursivo (casa abort ~2500 níveis) |

Leitura crítica: uma task FreeRTOS típica (3 584–8 192 B) comportava ~3–8 níveis da família
simbólica — o tetos internos (16/256) foram calibrados para HOST, não para o alvo. Este é o número
que o worker do CORE-DEPTH-ABORT consome via canal stack_budget (dona: esta frente; divisão de posse
confirmada com autopiloto-todo: ele dono do limite local nó-a-nó consumindo meu teto).


### Bisseção COMPLETA do teto defensivo embarcado (lote posterior de unificação bytes-HWM)

- Evidência inicial: ramo derivado=16 fazia SETE binários do ctest build-embed abortarem
  (0xc0000409); controle causal (constante temporária restaurada) ⇒ o tetos por orçamento de bytes
  rejeitaria carga legítima da própria biblioteca — regressão funcional disfarçada de soundness.
- Bisseção empírica sobre os sete binários (perfil contratual NO_EXCEPTIONS+NO_IO): **N* = 202**
  (201 falha em module_algebra_trig_structural; 202 passa todos; amostra: engine_runtime/cross_domain/
  wolfram/quartic/api_shape/trig_structural/engine_rewriting).
- CONTA DOS DOIS MECANISMOS separadamente (frames §8@7c424ce): construção é iterativa no caso das
  cadeias (push_operand 144 B não aninha por nível); DESTRUIÇÃO recursiva ~32-64 B/nível ⇒ N*=202
  custa ~6,5-13 KB de pilha ⇒ INCOMPATÍVEL com task FreeRTOS 3,5-4 KB e APERTADO numa de 8 KB.
- REGISTRO DEC PENDENTE (não inventar meio-termo): decisão humana entre (a) reduzir casos legítimos
  profundos da biblioteca, (b) aumentar task stack/margem do perfil contratual, ou (c) iterativizar
  destruição (~Expression sobre owned children) para remover o mecanismo caro. Enquanto o DEC não sai,
  o accessor mantém PROVISORIAMENTE o teto auditado do host (512) nos dois ramos — documentado no
  código como [PROVISÓRIO-TODO] e re-pinado no teste core_stack_budget.
PENDENTE HWM DINÂMICO: qemu-xtensa baixado via idf_tools mas exige libSDL2 (sem sudo no WSL, pool
archive 404 na distro); alternativa registrada: HWM real quando houver hardware físico do usuário ou
sudo libsdl2. Frames×profundidades acima bastam para a CALIBRAGEM INICIAL do SYMMATH_STACK_BUDGET.
- **Retomada por REGRA DE VARREDURA (timestamp ~22:30, decisão do usuário sobre SZ-P4)**:
  SZ-P4 permanece congelado PARADO-BY-DESIGN na tree (interino [PROVISÓRIO-TODO] seguro; dossier
  N*=202 na fila aguardando DEC humano); próximo elo da ordem vinculante INICIADO sem esperar o DEC:
  D2 Fase 1 — option CMake SYMMATH_LTO default-OFF no perfil embarcado apenas, guard GNU-não-MinGW
  (~16 linhas após CMakeLists do bloco do perfil, receita docs/TODO.md §MED-SZ-P1 §7.1). Verificação:
  default-OFF NÃO altera artefatos canônicos (grep flto = 0 em flags.make/link.txt de build-embed)
  e build-f3 rebuilda limpo; experimental WSL -DSYMMATH_LTO=ON reproduz EXATAMENTE o delta validado
  pelo lab: embedded_min.stripped 35 016 → 26 824 B (−8 192), saída do consumer OK. Goldens sob LTO
  já foram byte-idênticos conforme lto_report §3.1 (não re-verificados aqui:option não muda código).
  D3 S1 segue na sequência após esta etapa.

- **D3 S1 (dedup interno de core/format.cpp) — MEDIDO E REVERTIDO (§6.7)**. Mudança única:
  helpers dump_labeled/dump_pair/copy_out + dump_assumption compartilhado (saídas pinadas
  byte-idênticas via tools/probe_format_pins.cpp contra objeto prévio trocado na linkagem).
  RESULTADO: símbolo AFETADO SUBIU nos dois proxies — objeto format.cpp text COFF 3 008→3 152
  (+144 B) e ELF 3 223→3 482 (+259 B); embedded_min.stripped sem REDUÇÃO em ambos os lados.
  CAUSA RAIZ REGISTRADA: sob -Os o GCC já faz merge/tail-merge dos corpos idênticos do switch;
  helpers explícitos com std::string_view por valor adicionam boilerplate de chamada que excede
  a economia — dedup MANUAL aqui é dominado pelo compilador. Lição p/ ondas futuras: candidatos
  de dedup devem ser medidos ANTES de investir (probe de símbolos), não depois da escrita.
  Revert feito por edição-de-volta (git show HEAD > arquivo); pins de referência preservados em
  docs/reference/size_format_pins_pre_s1.txt (reexecutáveis pós-revert: PINS_IGUAIS confirmado).
  Nota de higiene registrada: um comando intermediário usou `git checkout -- file` antes do padrão canônico
  ser restabelecido — resultado idêntico à reversão pretendida e sem perda de trabalho (hunks S1
  eram os únicos diffs do arquivo); regra de ouro reafirmada: nunca git writes neste repo.

- **MÉTRICA G&R RE-MEDIDA REALMENTE (varredura #28, HEAD 1fc9e46)** — demolida a rotulação
  'incremental-suposto': execucao direta tools/gr_probe.cpp vs build-f3 rebuildado retorna
  **79/89 (88%) IDÊNTICO ao registro 8ad6f23**, tabela SR-a-SR por grupo confere linha-a-linha,
  ZERO FLIPS nas duas direções (protocolo S-golden não acionado; SR-14 segue MISSING apenas por
  ROTEAMENTO documentado — forma Pow(q,-2) pelada; fechamento enrutable de INT-03 medido fora da
  amostra). Linha do TODO atualizada com número MEDIDO (sem rótulo suposto). HUNK ÚNICO e
  destacadO: viaja à parte dos hunks SZ-P4 congelados conforme protocolo de atomicidade.


### Retomada pós-VIA-D — bisseção NOVA e HWM estático xtensa (elo 1/2 da cadeia QV2, `f1ec91c`)

A destruição iterativa (`Node::~Node()`, VIA D ratificada — arbitragem E1-E3 registrada no commit)
removeu o mecanismo recursivo antigo (~32–64 B/nível), therefore a bisseção anterior media o regime
errado. NOVA MEDIÇÃO com método documentado em `tools/probe_nstar.cpp` (flags build-embed canônicas
MinGW/COFF; cadeia esquerda n+1 níveis + traversais expand/format/differentiate/integrate_node com
marcadores fflush por etapa):

- **Fronteira física medida: N\* = 509/510** (n≤509 passa todos os traversais; n=510 falha entre
  step:format-d1 e step:built-sin). Dominador PÓS-VIA-D = **CONSTRUÇÃO/canon da cadeia Add-com-folha
  transcendental** (canonicalização gatilhada pelo operator+ a cada acréscimo) — não destruição,
  não format(d1), não integrate_node isoladamente.
- Frames xtensa esp-13.2.0 (perfil contratual -Os, `-fstack-usage`, SEM LTO — rotulado como tal):
  `~Node()` **560 B FIXO** (worklist K=64 na pilha; destruição deixou de escalar com profundidade;
  break-even vs regime antigo ≈9–18 níveis); canon `rat_of` 352 B + `canon_polynomial` 240 B ⇒
  pior nível encadeado ≈ **592 B**. Margem por task FreeRTOS típica: 3584 B ⇒ ~6 níveis ·
  4096 B ⇒ ~6–7 · 8192 B ⇒ ~13–14 — contraste enorme com a fronteira host 509/510: um único N\*
  global seria misleading (a fronteira depende do alvo).
- O teto PROVISÓRIO 512 permanece INTACTO documentando a fronteira medida (margem efetiva ~2–3
  níveis sob este workload); lowering é decisão humana pendente (opções na fila SZ-P4/DEC).
  Opção-b interina vive no comentário do accessor `src/internal/stack_budget.hpp`.
- PENDÊNCIAS HONESTAS (sem proxy silencioso): HWM dinâmico xtensa/QEMU continua bloqueado
  (libSDL2 sem sudo, pool 404) até hardware físico ou sudo; `-fstack-usage` por TU sob `-flto`
  NÃO mede inlining inter-TU honestamente — remedição pós-LTO junto do HWM dinâmico.

## 9. Inventário de consumidores de KB — rodada `libsize` (2026-12-14, base HEAD `57b79ad`)

Missão "reduzir a API para ~400 KB": inventário Fase 0 (ranking/símbolos/usos/redundâncias/piso físico).
Todas as medições abaixo saíram de build LIMPO (`rm -rf build-embed` + configure com os quatro flags
HY-03) — regra da casa respeitada; nada aqui vem de build incremental.

### 9.1 Baseline revalidado (medido, rebuild limpo)

| Métrica | Valor medido | Nota |
|---|---:|---|
| Total compilado (portão module_budget, code+data) | **761 232 B (743 KiB)** em 24 módulos | código 744 640 + dados 16 592; todos ≤200 KiB/módulo |
| Módulo mais pesado | calculus-integral-series 146 KiB | Follow-up: linalg 79 KiB |
| `embedded_min.stripped.exe` (consumidor mínimo) | **45 070 B** no disco; seções text 39 976 + data 132 + bss 400 | gc-sections ativo via libsymmath.a |
| Link FULL dos 73 objetos da lib + main vazio, stripped | **209 422 B** (text 201 448) | COMDAT funde repetidos; PE não descarta seção sob --gc-sections com objetos diretos |
| Exe estático vazio (CRT MinGW) | **19 982 B** stripped | piso do harness de link, NÃO é custo da lib |
| Contribuição líquida symmath+libstdc++ no link full | ≈ **189 KiB** | 209 422 − 19 982; rótulo estimativa por subtração |

Leitura-chave (responde "onde estão os KB"): o número contratual de módulo (`module_budget`,
743 KiB) é uma SOMA DE OBJETOS que superestima o footprint real por ~3,5×: templates/inline
instantiating por TU viram CÓPIAS separadas nos objetos mas uma só cópia fundida (COMDAT) no link.
O footprint linkado da superfície COMPLETA já vive abaixo de 400 KB neste proxy COFF (~209 KB);
o consumidor mínimo vive em ~45 KB. Builds incrementais/stale já inflaram medições antes
(incidente HY-03): este baseline é de build limpo.

AVISO DE COABITAÇÃO: `examples/api_tour.cpp` na working tree NÃO compila sob o perfil contratual
(WIP do agente `otimiza-tamanho-exemplos`; erros em :629/:746 etc.). O alvo `all` falha nele;
alvo `symmath` e `embedded_min` constroem limpos (rc=0). Nada em src/** foi tocado por isso.

### 9.2 Ranking por TU (top 20, bytes de objeto, medido)

| # | TU | code B | módulo |
|--:|----|-------:|--------|
| 1 | src/calculus/integ_detail.cpp | 48 368 | calculus-integral-series |
| 2 | src/calculus/integrate.cpp | 44 496 | calculus-integral-series |
| 3 | src/linalg/solve.cpp | 37 744 | linalg |
| 4 | src/internal/trig_identities.cpp | 35 520 | canonical-kernel |
| 5 | src/linalg/eigen.cpp | 33 680 | linalg |
| 6 | src/internal/poly_canon.cpp | 28 352 | canonical-kernel |
| 7 | src/solver/solve.cpp | 24 240 | solver-symbolic |
| 8 | src/calculus/limit_detail.cpp | 24 080 | calculus-derivative-limit |
| 9 | src/algebra/polynomial.cpp | 23 824 | algebra-poly-core |
| 10 | src/solver/cardano_detail.cpp | 22 944 | solver-symbolic |
| 11 | src/algebra/trigonometric.cpp | 22 768 | algebra-trig-structural |
| 12 | src/solver/solve_detail.cpp | 21 744 | solver-symbolic |
| 13 | src/numeric/roots.cpp | 19 152 | numeric-solver |
| 14 | src/linalg/linear_programming.cpp | 18 512 | linalg-lp |
| 15 | src/calculus/calc_detail.cpp | 16 768 | calculus-integral-series |
| 16 | src/algebra/rational.cpp | 16 560 | algebra-poly-core |
| 17 | src/algebra/expand_factor_detail.cpp | 16 448 | algebra-expand-factor |
| 18 | src/numeric/ode.cpp | 14 656 | numeric-methods |
| 19 | src/algebra/simplify_detail.cpp | 14 448 | algebra-simplify-rational |
| 20 | src/solver/trig_solve.cpp | 13 904 | solver-symbolic |

Por módulo: calculus-integral-series 145 KiB · linalg 78 · numeric-solver 65 · solver-symbolic 64 ·
canonical-kernel 62 · algebra-trig-structural 43 · calculus-derivative-limit 41 · algebra-poly-core 39 ·
demais 16 módulos somam ~175 KiB.

### 9.3 Top-20 símbolos (seções .text$, medido; pub = visível fora do TU)

| # | Bytes | Visib. | TU (módulo) | Símbolo |
|--:|------:|--------|-------------|---------|
| 1 | 15 264 | público interno-de-TU | linalg/eigen.cpp (linalg) | `symmath::eigensystem` |
| 2 | 14 640 | anon | calculus/integrate.cpp (calculus-integral-series) | `integrate_node` |
| 3 | 10 784 | detail-XTU | calculus/integ_detail.cpp (calc-int series) | `calc_integ::plan_proper_rational` |
| 4 | 10 176 | detail-XTU | internal/trig_identities.cpp (canonical-kernel) | `trig_id_node_rule` |
| 5 | 9 168 | público | linalg/linear_programming.cpp (linalg-lp) | `linear_programming` |
| 6 | 7 904 | anon | solver/solve.cpp (solver-symbolic) | `solve_single_unknown` |
| 7 | 7 808 | detail-XTU | calculus/calc_detail.cpp (calc-int series) | `calc_detail::fold_exact` |
| 8 | 7 696 | detail-XTU | calculus/limit_detail.cpp (calc-deriv-limit) | `limit_detail::finite_limit` |
| 9 | 7 280 | público | numeric/ode.cpp (numeric-methods) | `ode_solve_numeric` |
| 10 | 6 864 | detail-XTU | calculus/diff_detail.cpp (calc-deriv-limit) | `diff_core` |
| 11 | 6 528 | anon | algebra/rational.cpp (algebra-poly-core) | `apart_tagged` |
| 12 | 6 224 | detail-XTU | calculus/integ_trigpow.cpp (calc-int series) | `basis_self_rule` |
| 13 | 5 824 | anon | calculus/integrate.cpp (calc-int series) | `row_sqrt_quadratic` |
| 14 | 5 680 | anon | algebra/expand_factor_detail.cpp (alg-exp-factor) | `recurse_factor` |
| 15 | 5 280 | público | linalg/solve.cpp (linalg) | `lu_factor` |
| 16 | 4 576 | detail-XTU | calculus/integ_radical.cpp (calc-int series) | `radical_forms_equal` |
| 17 | 3 904 | detail-XTU | calculus/integ_closure.cpp (calc-int series) | `closure_antiderivative` |
| 18 | 3 744 | anon | numeric/integrate.cpp (numeric-solver) | `integrate_kernel` |
| 19 | 3 648 | anon | numeric/sum.cpp (numeric-solver) | `sum_or_accelerated` |
| 20 | 3 616 | anon | solver/solve.cpp (solver-symbolic) | `find_roots` |

Nenhum dos top-20 é dead code (§9.4). Dados estáticos totais da lib: 16,5 KiB — tabelas grandes
NÃO são o problema neste repo.

### 9.4 Mapa de usos (quem chama os maiores consumidores)

- varredura automática dos headers privados `src/**/*_detail.hpp`: **0 funções declaradas-sem-uso**
  (todo helper de TU vizinho tem chamador em src/tests/examples).
- grep dirigido dos top símbolos: todos têm callers vivos (ex.: `plan_proper_rational` ← integrate.cpp
  dispatch; `fold_exact` ← simplify/diff/series, ~96 referências; `eigensystem` ← API pública +
  examples/tests; `lu_factor` ← API pública linear_solve/inverse path).
- Conclusão honesta: **não há dead code removível nos consumidores de KB** — as campañas anteriores
  (C1/C2, ondas S1–S4, VIA-D) já removeram o trivial; o que resta é algoritmo coberto por golden.

### 9.5 Redundâncias identificadas (com evidência; fusões exigem decisão)

1. **RatZ × CanonRatForm (maior duplicata estrutural).** `src/internal/trig_identities.cpp:373-408`
   reimplementa aritmética de fração racional (ratz_mul/ratz_add + família atom_key/fn_atom_key/
   leaf_atom_key/pow_atom_key :410-470) sobre a máquina CanonPoly que `src/internal/poly_canon`
   já fornece (canon_rat_form_*). O comentário :374-382 REGISTRA que a fusão foi avaliada e
   RECUSADA: as chaves diferem de propósito (EQ-23 — ordem de operandos preservada; fogem-de-fusão
   `S:text` sem @origin, literais `Q:n/d`), logo fundir muda QUAL expressão casa na prova = 
   mudança semântica observável. Estimativa se o dono aceitasse o risco: **~6–10 KB compilados**
   (rotulada estimativa). Risco: ALTO (semântica de identidade trig). Status: NÃO fusionar sem
   arbitragem humana registrada.
2. **Wrappers racionais one-liner replicados.** `rsub` idêntico em `src/linalg/solve.cpp:34` e
   `src/linalg/lp_detail.cpp:14`; `rs/rm/sq/cube` em `src/solver/cardano_detail.cpp:21-33`.
   Candidatos a um único header interno. Estimativa: ~0,5–1 KB (estimativa). Risco: BAIXO.
3. **flatten_add ×2** (`src/internal/trig_identities.cpp:53` e `src/algebra/polynomial.cpp:122`
   `flatten_add_terms` — mesmo corpo de 5 linhas). Estimativa: ~0,2–0,4 KB. Risco: BAIXO.
4. **Wrapper-morto** `poly_at` (`src/calculus/integ_detail.cpp:40-42`) só delega a
   `solver_detail::poly_value` — indireção sem ganho. Estimativa: ~0,2 KB. Risco: BAIXO.

Verificações NEGATIVAS (o que NÃO é duplicado, evidência file:line): Bhaskara/quadráticas já são ÚNICAS
(`solver_detail::quadratic_roots` consumida por eigen.cpp:92, cardano_detail.cpp:332/390); Gauss/rref
já compartilhado (`internal/rat_detail` rat_rref consumido por solve.cpp:239, lp, eigen); diagnostics
longos NÃO incham o código (varredura: apenas 1 literal ≥12 chars compartilhado entre TUs fora de
paths de include); LU vs rref são algoritmos distintos legitimately separados.

### 9.6 Técnicas custosas (medidas onde possível)

- **Instantiations por TU**: a diferença 743 KiB (objetos) → ~189 KiB líquidos (link) É a medida
  do quanto template/inline repetition custa em BYTES DE OBJETO. Só cosmético para flash (COMDAT),
  mas infla qualquer métrica de objeto.
- **Canonização por string-key** (poly_canon args_key/node_key, trig_id atom keys): caminhos de
  construção `std::string` densos em `to_string`/concatenação — custo real em flash e heap; é o
  motor de 62 KiB do canonical-kernel. Trocar por chave binária internaria seria refatoração grande (risco ALTO).
- **Recursão de dispatch por nó** (integrate_node 14,6 KB; trig_id_node_rule 10,2 KB): árvores de
  switch/if por família; cada ramo carrega seu próprio emitter. Compartilhamento exige tabela
  de regras (design decision pré-existente mantém dispatch explícito por legibilidade).
- Dados: 16,5 KiB totais — SEM tabelas gigantes; diagnóstico fecha aqui.

### 9.7 Piso físico e veredito sobre "~400 KB"

Dois números contratuais possíveis, respostas diferentes:

1. **Footprint REAL linkado+stripped (o que cabe em flash):** JÁ ESTÁ ABAIXO DE 400 KB — link
   completo da superfície ~209 KB; consumidor mínimo 45 KB (proxy COFF x86-64; xtensa diferirá mas
   a razão se mantém; dado LTO histórico mostra −48% adicional gateado em hardware, SZ-P1).
2. **Total compilado de objetos (métrica do portão module_budget):** 743 KiB hoje. Chegar a 400 KiB
   EXIGIRIA remover ~343 KiB de código funcional — impossível sem perder surface/cobertura: os
   top-20 símbolos são todos vivos (§9.4). Redução honesta sem perda funcional nesta rodada:
   itens §9.5-2/3/4 (~1–2 KB) + micro-poda (medido lote a lote). Cada KB ADICIONAL abaixo disso
   custa uma destas escolhas (todas exigem decisão do dono):
   - fatiar famílias pesadas em compilação opt-in (LP ~25 KiB, ode/numeric-methods ~21 KiB,
     série/Ferrari-cardano ~part de solver-symbolic 64 KiB);
   - fundir RatZ→CanonRatForm (§9.5-1, muda semântica EQ-23, risco ALTO);
   - ligar LTO (SZ-P1, gated atrás HWM-com-LTO/tooling).

Piso realista sem perda de surface neste proxy: ~735–741 KiB compilados, depende do lote medido.

### 9.8 Lote executado (Fase 1+, medido com rebuild limpo pós-lote)

| Commit | Mudança | Efeito medido |
|--------|---------|---------------|
| `f45de07` | rsub triplicado (solve/lp_detail/linear_programming) → `detail::rat_sub` único em internal/rat_detail | total compilado 761 232→760 784 B (**−448**); linalg −64 B |
| `ac7758c` | flatten_add_terms/flatten_factors manuais → `canon_flatten` (dono único poly_canon.hpp:94) | algebra-poly-core 40 848→40 624 B (−224) |
| `6ca9b9e` | wrapper-morto poly_at removido (callers → solver_detail::poly_value direto) | Δ bytes ≈ 0 (GCC já inlineava; limpeza de fonte) |

Gates do lote: build-embed limpo HY-03 rc=0 · `module_budget --check` verde (todos ≤200 KiB) ·
ctest contract/math/net 6/6 verde (build-dir dedicado tmp/build-libsize) · function_length --check ok
(33 baseline) · modo default sem warnings novos · embedded_min.stripped INTACTO em 45 070 B
(os símbolos tocados não sobrevivem ao gc do consumidor mínimo). Tool novo: `tools/size_symbols.py`
(reprodutibilidade do ranking §9.2/§9.3).

Veredito da rodada (§9.7 confirmado por execução): a meta "~400 KB" JÁ está cumprida no número que
importa para flash (link completo da superfície ~209 KB stripped; consumidor mínimo 45 KB). A soma
de objetos (métrica do portão module_budget) só desce de forma mensurável via decisões de surface
listadas em §9.7 — nenhuma foi tomada por este lote (exigem arbitragem humana registrada).

---

## 10. Missão "API Tour ≤512 KB no ESP32" (exemplos — sessão 2026-12-14, commits 22081aa/323173f/6118ff0/0230f75)

Escopo: `examples/**` (território exclusivo do agente desta missão). Meta do dono: API Tour
≤512 KiB deixando ROM ao software do usuário; cobertura/saída PROIBIDAS de enfraquecer.

### 10.1 Descoberta estrutural que reconfigurou a medição (medido)

No host MinGW o libstdc++ é **DLL dinâmica** (`objdump -p`: `libstdc++-6.dll` importada): a máquina
iostream/locale vive FORA do exe e o ganho de removê-la fica invisível (tour embed-dinâmico:
798 734→800 270 B stripped, oscilação). No ESP32 o libstdc++ entra **estático**, então o proxy
honesto exige `-static`. Configurado estático, o custo real aparece: monólito com iostream
**1 803 278 B stripped → 985 102 B** só removendo `<iostream>` (−818 176 B). Lição registrada:
comparar exemplos em link dinâmico SUBESTIMA alavancas de lib padrão; usar build estático.

### 10.2 Tabela antes→depois (MinSizeRel + perfil contratual HY-03, rebuild limpo, medido)

Configurações: HOST = RelWithDebInfo-ish default com exceções ON; EMBED-DIN = os quatro flags
canônicos, link dinâmico; EMBED-EST = mesmos flags + `-static` (mundo ESP32). Bytes STRIPPED
(`strip --strip-all`; COFF .rdata/#auto-import não vão para flash):

| Alvo | EMBED-EST antes | EMBED-EST depois | Δ | EMBED-DIN depois |
|---|---:|---:|---:|---:|
| symmath_api_tour (monólito) | 1 803 278* | **984 590** | −818 688 | 799 758 |
| ~~tour_core~~ … ~~tour_solver~~ | — | (fatia REVOGADA pelo dono; dados históricos: 300–485 KB cada) | — | — |
| embedded_min | 230 414 | **230 414** | 0 (intocado) | 45 070 |
| wolfram_recipes | 1 174 030 | **355 342** | −818 688 | 169 998 |
| quartic_oscillator | 1 258 510 | **468 494** | −790 016 | 282 638 |
| physics_throw | 1 298 958 | **445 966** | −852 992 | 259 598 |
| demo_solve_verify | 1 362 446 | **535 054** | −827 392 | 345 614 |
| demo_integral_quadrature | 1 510 414 | **681 998** | −828 416 | 492 558 |
| demo_limit_two_routes | 1 280 526 | **478 222** | −802 304 | 288 270 |

\* antes = fonte 48aaafb recompilada na lib atual (mesmo protocolo do depois). Raw dos binários
também medido (tours por família 807–1 172 KB raw); a métrica de flash é a stripping.

Alavancas isoladas (medidas uma a uma, monólito EMBED-EST): remoção iostream −818 176 B;
gc-sections −47 616 B (link manual sem `--gc-sections`: 1 032 718 vs 985 102 stripped); strip
(raw→stripped ≈ −47%); exceções/RTTI já vêm desligadas pelo perfil contratual nos TU dos exemplos
(o portável `try/catch` do monólito compila só fora de NO_EXCEPTIONS); LTO **não mensurável neste
host** (guard GNU-não-MinGW do repo — link COFF comprovadamente quebra; proposta §10.5).
Refactor do corpo (buffers fixos/tabelas) NÃO aplicado além do necessário: std::string restante é
interface pública (`format` devolve std::string) e o delta esperado é de KB, não de classes.

### 10.3 Veredito da meta e piso físico (números, não opinião)

Meta ≤512 KiB em UM binário de superfície COMPLETA: **alcançada: NÃO** — 984 590 B stripped.
Piso físico argumentado: (i) a biblioteca compilada são 761 232 B de código em 24 módulos
(`module_budget --check`, rebuild limpo) — exercitar TODA a superfície puxa essa code com dedup/COMDAT;
(ii) o piso libstdc++-estático é ~230 KB (embedded_min: quase nada de symmath, 230 414 B stripped —
templates string/vector/map + unwind stubs); (iii) medido: cobertura total = 984 590 B ≈ 761 KB de
lib única + piso + strings literais do tour. Reduzir abaixo disso exigiria CORTAR cobertura (proibido)
ou mudar src/include/libstdc++ (fora do escopo de examples). 

**REGRA DO DONO (pós-medicação): NÃO fatiar.** A fatia em 8 tours (`323173f`) foi REVOGADA pelo dono:
o tour COMPLETO é a régua para embutir um front end futuro e medir quanto o front consome — quebrá-lo
em partes não dá essa ideia. Revert cirúrgico `72657fc` removeu os alvos tour_* e restaurou o monólito
único `examples/api_tour.cpp` (mesmo conteúdo do `22081aa`, iostream já removido). Estado FINAL:
**UM binário, superfície completa, stripped**. Números finais medidos (rebuild limpo):
perfil contratual HY-03 (link dinâmico, régua canônica da casa): **symmath_api_tour.stripped.exe =
799 758 B**; coluna secundária honesta p/ flash real (link ESTÁTICO, `-DCMAKE_EXE_LINKER_FLAGS=-static`):
**984 590 B**. Both acima de 512 KiB — teto físico de §10.3 mantido (lib compilada 761 232 B + piso
libstdc++); a meta ≤512 KiB NÃO é alcançável com cobertura preservada num binário só, e a decisão do
dono é manter a régua completa mesmo assim (o número serve de baseline p/ o front end).

Comando reproduzível da régua canônica (alinha com otimiza-lib-tamanho, registrados mutuamente):
```
rm -rf <build-dir> && cmake -S . -B <build-dir> -G "MinGW Makefiles" \
  -DCMAKE_BUILD_TYPE=MinSizeRel -DSYMMATH_EMBEDDED_PROFILE=ON \
  -DSYMMATH_ALLOW_EXCEPTIONS=OFF -DSYMMATH_NO_IO=ON -DSYMMATH_EMBEDDED_FLAGS=ON \
  && cmake --build <build-dir> -j20
stat -c %s <build-dir>/symmath_api_tour.stripped.exe   # -> 799758 B
# coluna estática (mundo ESP32): acrescentar -DCMAKE_EXE_LINKER_FLAGS="-static"  -> 984590 B
```

### 10.4 Provas de integridade (regra: nada de cobertura enfraquecida)

- Monólito pós-refactor: saída BYTE-IDÊNTICA ao log de referência (diff vazio) nas três configurações.
- Tours por família: união das linhas `=>` das 8 saídas == linhas `=>` do monólito (diff vazio após
  sort — mesmas operações, mesmos valores).
- Demos/receitas/exemplos convertidos: diff vazio contra binários regenerados das fontes 48aaafb
  linkados na lib atual (protocolo de dupla execução rc=0).
- `tools/api_coverage.sh`: 561/561 símbolos públicos exercitados (antes e depois idêntico).
- Gates do lote: ctest 37/37 (8 novos testes `tour_*`), function_length rc=0 (baseline intocado;
  extrações privadas nos próprios arquivos), module_budget rc=0, HY-07 rc=0.
- embedded_min INTACTO (referência do orçamento flash): 45 070 B stripped no perfil contratual.

### 10.5 Pendências registradas (não executadas por estarem fora de examples/**)

- LTO real (GNU-não-MinGW): medir delta em build Linux dedicado; opção `SYMMATH_LTO` já lista os
  alvos tour_* desde 323173f.
- Toolchain xtensa real: validar números deste ledger em hardware (proxy COFF ≠ ELF em densidade).
- Se o dono quiser o MONÓLITO embarcado: exigiria decidir corte de superfície (decisão de design,
  não de exemplo) — nada foi cortado aqui.

### 10.6 Apêndice: top símbolos do link do tour (nm --size-sort, symmath_api_tour.exe embed-dinâmico pós-revert)

Entrada direta para `otimiza-lib-tamanho` (autorização de fundir/remover superfície por tamanho):

| bytes | símbolo |
|---:|---|
| 15 264 | `symmath::eigensystem(Matrix, ClosedFormPolicy)` |
| 14 640 | `integrate_node` (anônimo em integrate.cpp) |
| 10 784 | `calc_integ::plan_proper_rational` |
| 10 176 | `trig_id_node_rule` |
| 9 168 | `symmath::linear_programming` |
| 7 904 | `solve_single_unknown` (solver_detail) |
| 7 808 | `calc_detail::fold_exact` |
| 7 696 | `limit_detail::finite_limit` |
| 7 280 | `symmath::ode_solve_numeric` |
| 6 864 | `diff_core` |
| 6 528 | `apart_tagged` |
| 6 224 | `calc_integ::basis_self_rule` |
| 5 824 | `row_sqrt_quadratic` |
| 5 680 | `ef::recurse_factor` |
| 5 280 | `symmath::lu_factor` |

Total symmath no link ≈ 368 KB de símbolos de texto visíveis; clusters dominantes: integrais
(integrate_node+plan_proper_rational+fold_exact+basis_self_rule+closure_antiderivative ≈ 50 KB),
linalg-espectral (eigensystem+lu_factor+linear_programming+mat04 ≈ 33 KB), solver (solve_single_unknown
+ferrari+find_roots+append_y_roots ≈ 20 KB). Fora de symmath: `d_print_comp_inner` 20 096 B
(pretty-printer debug do libstdc++ estático — sumiria com toolchain sem debug info; no link dinâmico
do host nem aparece no exe).

### 9.9 Rodada pós-reordenação (TAMANHO primário; autorização de remoção de superfície)

**Métrica dupla adotada (alinha com §10 do agente otimiza-tamanho-exemplos):**
- CANÔNICA (build-embed host, libstdc++ DLL dinâmica): `stat -c %s build-embed/symmath_api_tour.stripped.exe`.
- EMBED-EST (coluna honesta p/ flash real, link ESTÁTICO): idem em build-dir com
  `-DCMAKE_EXE_LINKER_FLAGS="-static"`. Baselines medidos nesta rodada:
  - CANÔNICA: embedded_min.stripped 45 070 B · api_tour.stripped **798 734 B**.
  - EMBED-EST: embedded_min.stripped **230 414 B** · api_tour.stripped **983 566 B**.

**Lote unificação inter-módulos (commit `78d5445`):** família `halved` ×5 TUs e `rat_sub` ×5 TUs
fundidas em donos únicos `detail::rat_half`/`detail::rat_sub` (internal/rat_detail); expand_factor_detail
deixa de replicar rat_neg/add/mul e consome canon_rat_* do poly_canon. Medido (rebuild limpo HY-03):
soma de objetos 760 784→**759 456 B (−1 328)**; CANÔNICA intacta (45 070 / 798 734); ctest
contract/math/net 14/14 verde; goldens intactos. Removido (lista p/ o dono): DEFINIÇÕES locais de
`halved`(numeric/{integrate,ode,optimize,roots}, solver/numeric), `rat_sub`(numeric/{ode,roots},
solver/{numeric,solve_detail}), `rat_add`(solver/numeric), `rat_neg/rat_add/rat_mul`
(algebra/expand_factor_detail) — TODAS substituídas por chamadas ao dono único (nenhuma operação
desapareceu da API pública).

**Experimentos de flags (descartados por medição):**
- `-fno-inline`: CANÔNICA PIORA embedded_min 45 070→**59 918 B** (+33%) → REJEITADO (inline do -Os
  está a favor do link). Objetos ~inalterados.
- `-fno-inline-small-functions`: sem efeito mensurável nas duas métricas → descarte.
- `-Oz`: indisponível no GCC MinGW (só clang) → não aplicável nesta toolchain.

**Análise COMDAT (diagnóstico da inflação 742 KiB objetos → ~189 KiB link dinâmico):** ~104 KB dos
bytes de função são instantiations IDÊNTICAS repetidas entre TUs — quase todas template da stdlib
(vector<unsigned>, vector<Expression>, shared_ptr refcount, Rb_tree<string,...>): o linker já as funde;
não há ganho de FLASH em mexer, apenas cosmético na métrica de objeto. Duplicatas EXATAS entre módulos
restantes após varredura textual completa: zero (as 5 encontradas foram unificadas acima ou já tinham
dono único registrado).

**MAIOR ALAVANCA EMBED-EST identificada (próxima rodada): máquina EH/demangle da libstdc++ estática.**
Evidência: strings do embedded_min.estático contêm "terminate called after throwing an instance of"
(handler `__gnu_cxx::__verbose_terminate_handler` VIVO no binário final) e o map de link mostra a cadeia
vterminate.o → cp-demangle.o (~58 KB de seções), mais system_error/stdexcept/cow-string/string-inst
(~40 KB somados). Sob NO_EXCEPTIONS+NO_IO isso é peso morto no caminho conceitual, mas entra via
registration estática/refptr que o gc-sections COFF não coleta. Estimativa (rotulada): 60–90 KB do
piso de 230 KB do EMBED-EST. Correção exige decisão de perfil/toolchain (runtime sem EH, shim
operator-new/terminate, ou libc++/nosrc-static) — NÃO é edição de src isolada; registrado como
candidato #1 com números para arbitragem.

**Superfície std::string na API pública**: confirmada como vetor de instancias (string-inst+cow 40 KB
no link full-estático); alternativas buffer-fornecido (format_into já existe) são aditivas e não
removem nada por si — fusão REAL exigiria remover `format()`/getters-que-devolvem-string da superfície
(autorizado pelo dono); NÃO executado nesta rodada (registrar antes: qual símbolo sai, apêndices
HY-07, consumers examples/tests) — pendente de coordenação com o agente de exemplos, pois o tour consome
essas superfícies.

### 9.10 Shim EH de link (ALTO IMPACTO — revisar primeiro) — MAIOR GANHO EMBED-EST da missão

**O que é:** `src/internal/embedded_eh_shim.cpp` define `__cxa_demangle` (linkage C, retorno
nullptr+status=-1 = ausência honesta) sob `SYMMATH_NO_EXCEPTIONS`, e o perfil embarcado ganha
`-Wl,-u,__cxa_demangle` em `target_link_options(symmath PUBLIC …)` (CMakeLists). Sem o `-u` o
membro do shim nem entra no link (arquivo estático só é escavado sob demanda) — descoberto na hora
com map: `libstdc++.a(vterminate.o) (__cxa_demangle)` puxava `cp-demangle.o` (~58 KB de seções).

**Medido (rebuild limpo, ambos alvos):**
| Métrica | Antes | Depois | Δ |
|---|---:|---:|---:|
| EMBED-EST embedded_min.stripped | 230 414 | **171 534** | **−58 880** |
| EMBED-EST api_tour.stripped | 983 566 | **924 686** | **−58 880** |
| CANÔNICA embedded_min/api_tour | 45 070 / 798 734 | 45 070 / 798 734 | 0 (DLL não pagava o demangler) |
| Soma objetos module_budget | 759 456 | 759 472 | +16 (obj do shim vazio fora do profile) |

**Comportamento antigo→novo (explícito):** em CAMINHOS DE BUG que chamam std::terminate com exceção
ativa, a saída deixa de imprimir o nome mangled do tipo ("terminate called after throwing an
instance of 'X'" → "of unknown type"). Sob NO_EXCEPTIONS a library NUNCA lança (reject()/abort em
core/trap.cpp); o handler verbose é código morto conceitual — nada de resultado matemático muda.
Critério de reversão: remover o flag `-Wl,-u,__cxa_demangle` do bloco SYMMATH_EMBEDDED_PROFILE +
apagar o shim = volta EXATA ao comportamento anterior. Provas: build-embed limpo rc=0 · binários
rodam rc=0 · ctest contract/math/net 14/14 verde (host, exceções ligadas: shim compila VAZIO lá) ·
module_budget/function_length rc=0. Registro no TODO §MED: LIBSIZE-EH-SHIM (ALTO).

**Correção colateral necessária descoberta na rodada:** o blob de `tools/modules.manifest` em git
estava com CRLF (contra `.gitattributes eol=lf`) desde um commit compartilhado anterior — isso
quebrava o token final de cada padrão e o portão de cobertura textual passou a reportar "0 donos"
para arquivos cuja última pattern era a única dono (rat_detail.cpp etc.). Normalizado para LF neste
lote; portão verde de novo. Qualquer futura reescrita do manifest deve preservar LF.

### 9.11 Frente "generaliza-transcendentes" — lote GLD-01 (limites: técnica geral série+termo-líder)

**Mudança:** `src/calculus/limit_detail.cpp` ganha `[GLD-01]` (`leading_term` +
`leading_quotient_limit` + ganho em `finite_limit` após CPL-10): cociente dos líderes de Taylor
(N=a·hⁿ, D=b·hᵐ ⇒ a/b se n=m, 0 se n>m, AUSÊNCIA honesta se n<m) via oráculo do próprio motor
(differentiate público + eval_at exato — mesmo contrato de `series.cpp::derivative_terms`; zero
tabela de formas famosas). CPL-08/CPL-09 (`squeeze_sin_linear`/`squeeze_exp_principal`)
PERMANECEM como fast-path estrutural para coeficientes simbólicos (classe onde eval_at não reduz
a Q; decisão registrada no código e na tabela de variantes da missão).

**Delta medido (rebuild LIMPO nos dois lados, perfil contratual HY-03, MinSizeRel):**

| Métrica | Base (`aad797f`, clone descartável tmp/hclim/base-repo) | Atual (+GLD-01) | Δ |
|---|---|---|---|
| Módulo `calculus-derivative-limit` (objeto compilado) | 42 400 B | 43 488 B | **+1 088 B** |
| Total compilado (24 módulos) | 759 472 B | 760 560 B | +1 088 B |
| `embedded_min.stripped.exe` (régua canônica) | 45 070 B | 45 070 B | 0 (fora do caminho mínimo) |
| `symmath_api_tour.stripped.exe` (régua canônica) | 798 734 B | 799 758 B | **+1 024 B linkado real** |
| `libsymmath.a` (archive) | 2 343 326 B | 2 346 068 B | +2 742 B (COMDAT funde no link) |

**Recomendação ao dono:** +1,1 KB compilados / +1,0 KB linkados por 13 lacunas fechadas com valor
exato (todos conferidos contra sympy.limit — referência externa): sin(coef·x)/(coef·x) com base do
denominador escalada, denominador negativo (assimetria SHC-LIM-02 simetrizada), argumento
não-linear sen(x²)/x→0, alvo deslocado, (sen x−x)/x³→−1/6, (cos x−1)/x²→−1/2, (eˣ−1−x)/x²→1/2,
log(1+x)/x→1, sinh/tanh/cosh−1, tan x/x→1, (tan x−x)/x³→1/3, e⁻serie/x³→1/6. Vale manter: SIM
(correção > bytes); atalhos como fast-path: MANTER até que eval_at cubra coeficientes simbólicos
(LIM-GLD-GAPS no TODO). Comandos reproduzíveis: clone local do HEAD → configure/build embed HY-03
nos dois lados → `bash tools/module_budget.sh report <dir>` + `bash tools/embedded_size.sh <dir>`.
Portões do lote: ctest 29/29 (build-hclim Debug ALLOW_EXCEPTIONS), function_length rc=0,
module_budget --check rc=0, regen_api_inventory/gen_api_surface --check rc=0 (HY-07; headers públicos intactos).

### 9.12 Frente "generaliza-transcendentes" — lote CAT (catálogo canônico de famílias; passos 1-4 da migração do inventário)

**Mudança:** novo `src/internal/fn_catalog.{hpp,cpp}` (módulo canonical-kernel) — dono único dos
dados relacionais por FnKind (máscaras de família, par+sinais de redução, template derivacional,
primitiva elementar, notável em zero), schema §5 de `docs/reference/inventario_especializacoes.md`
(COB-09). Consumidores migrados: diff_detail (TRA-30), integrate primitive+reduction_frame
(TRA-17/20 — o anti-padrão nominal do dono), gates trig6/exp7/trig3/identities11
(TRA-04/09/33/42/10 — quatro noções hardcoded fundidas), liate_rank (TRA-24), pontos-notáveis
duplicados fundidos (TRA-43 ≡ TRA-11). Passos 5-6 (solver chain TR A-37..41, fusão de identidades
TRA-13..16) ADIADOS: risco ALTO MUDA-CASAMENTO (precedente EQ-23) — registrados para arbitragem.

**Delta medido (rebuild LIMPO, perfil contratual HY-03; base = clone descartável de `aad797f`):**

| Métrica | Base | +GLD-01 (§9.11) | +CAT completo | Δ lote total vs base |
|---|---|---|---|---|
| Total compilado (24 módulos) | 759 472 B | 760 560 B | **759 568 B** | **+96 B** |
| calculus-derivative-limit | 42 400 | 43 488 | 42 896 | +496 |
| calculus-integral-series | 149 712 | 149 712 | 148 864 | −848 |
| canonical-kernel (+fn_catalog) | 65 568 | 65 568 | 65 984 | +416 |
| `embedded_min.stripped.exe` | 45 070 | 45 070 | 45 070 | 0 |
| `symmath_api_tour.stripped.exe` | 798 734 | 799 758 | **798 222** | **−512 B linkado real** |

**Leitura:** a tabela canônica quase se paga — os switches/duplicatas removidos custam mais que a
tabela; o tour STRIPPED ficou MENOR que a base apesar das duas frentes. Evidência colateral de
centralização: varredura estática R2 (`grep -rn "FnKind::" src/`) 314→277 linhas e R1 (8 famílias)
215→180 — as ocorrências remanescentes são fronteira legítima (expression.cpp nome↔kind),
lógica-construção (nodes/format) e os pontos adiados (solver/identidades).

**Provas:** ctest 29/29 em cada commit (goldens intactos); set-equivalence das máscaras pinada em
tests/modules/internal_fn_catalog_test.cpp (expectativas independentes citando IDs TRA); probe de
variantes de limites byte-idêntico pós-CAT; modo default (-Wall -Wextra -Wpedantic, NO_EXCEPTIONS)
compila limpo rc=0; module_budget --check rc=0; HY-07 rc=0 (headers públicos intocados).

### 10.7 Coabitação: demo_ode_adaptive (lote `bcbfecd` de impl-odo-roadmap, medido por mim)

Autorizado por coabitação em examples/** sob as condições de tamanho da casa (§10): zero iostream
(fwrite/snprintf), auto-verificação rc, funções ≤30 linhas — conferidas na releitura (grep iostream=0;
demo rc=0 no perfil contratual; function_length rc=0). Medições minhas com rebuild limpo do perfil
contratual HY-03: **stripped canônica (build-embed dinâmico) = 208 398 B**; coluna link estático
(mundo ESP32) = **231 438 B** — ambos folga larga sob 512 KiB. O número 673 806 B reportado pelo autor
é build HOST Debug+exceções (não é a régua; aqui fica rotulado para evitar leitura errada).
Observação estrutural: demo_ode_adaptive NÃO está nas listas foreach de gc-sections/strip/LTO do
CMakeLists (só add_executable/link/add_test) — os demos não são alvos do loop embarcado; se um dia
entrarem na régua, acrescentar aos foreach.

### 11.1 Cadeia AUTORITATIVA limpa pós-lotes `0f9c583`/`08a693c` (integrador, extração isolada de `08a693c`)

Regra de contabilidade registrada nesta rodada: **entre lotes usa-se SEMPRE a cadeia clean-do-integrador**;
números reportados por executors são referências internas de delta e vão rotuladas como incrementais-supostos,
nunca como régua (a regra de higiene da casa veio do incidente 121 KB vs 44 KB — número incremental não pode
bloquear nem escalar sozinho).

| módulo | pré-SLD-07 | pós-SLD-07 (`604c07c`… ) | pós-SLD-05 (`0f9c583`) | Δ real SLD-05 |
|---|---|---|---|---|
| `solver-symbolic` | 135 216 B | 140 624 B | **147 040 B** | **+6 416 B** |

| módulo | gate fronteira anterior | pós-INT-PAR(c) (`08a693c`) | Δ real | teto | headroom |
|---|---|---|---|---|---|
| `calculus-integral-series` | 168 544 B | **171 968 B** | **+3 424 B** | 200 KiB | ~28 KiB |

Causa-raiz das divergências encontradas nesta rodada (não eram perfil nem flag): os relatos incrementais dos
executors ancoraram em **referências obsoletas herdadas dos cards** — sld05 ancorou no valor defasado 133 776 B
do TODO e intparc em 163 808 B. Ambas as classes de erro (referência velha + estado incremental do dir) ficam
documentadas aqui para que o próximo lote não repita a leitura.

Confirmações agregadas na mesma extração: total compilado do modo embed 903 312 B OK; `embedded_min.stripped`
**45 070 B com Δ=0** contra a âncora (regra da missão mantida — este é o alvo cujo tamanho NÃO deve se mover);
suíte 31/31 alvos, binário-wide **3842 verificações / 0 falhas** (≥ o baseline 3756 da sessão — nada diminuiu).

Corolário operacional registrado: portão de confirmação de commit publicado roda sobre extração ISOLADA
(`git archive <hash>`), nunca sobre build-dir da árvore viva enquanto outras frentes escrevem — caso contrário o
rc mede composição que não é a publicada (a frente `examples` tinha oito arquivos WIP durante este ciclo).
