# size_ledger — baseline e trilha de medição da missão de tamanho

> Regido por `docs/missao_otimizacao_tamanho.md` (texto canônico). Este ledger é o artefato
> vivo: baseline (§3), candidatos (§4) e histórico do ciclo (§6/§9).

## 0. Estado do repositório no baseline

- HEAD no momento da coleta: `16a3444a` ; durante a coleta o HEAD avançou para `2b0f1da`
  (mantenedor commitou lotes de outras frentes: `8be92b2` COR-05, `170ce6b` texto canônico, `2b0f1da` todo).
- **Working tree SUJA por frente ATIVA DO SOLVER**: `src/solver/solve.cpp`, `solve_detail.{cpp,hpp}` —
  e neste instante o WIP está QUEBRADO (`solve_detail.cpp:383: error: no match for operator[]` em ambos os
  proxies). Regra §2.9/§8: NÃO tocado; ciclo de mudanças BLOQUEADO até essa frente compilar de novo.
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
| `embedded_min.stripped` (= flash) | **44 046 B** | **116 936 B** |
| text vinculado | 212 256 B (soma `.text*`; seção agregada em COFF) | 108 418 B |
| data vinculado | 192 B (.data) + 11 360 B (.rdata) | 1 088 B |
| bss | 400 B | 88 B |
| soma de objetos symmath.dir | 609 408 B código / 14 880 B dados | 622 085 B código / 14 081 B dados |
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
                    -DSYMMATH_EMBEDDED_PROFILE=ON -DSYMMATH_NO_IO=ON -DBUILD_TESTING=OFF
                    (mesmas flags do perfil; ELF nativo Linux)
```

### Reprodutibilidade

- MinGW: `stat -c %s embedded_min.stripped.exe` 2× → 44 046 / 44 046 (md5 `6d7eee8f2c81b771e8f3a20493eef06d`).
- WSL: `stat -c %s embedded_min.stripped` 2× → 116 936 / 116 936.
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

## 3. LTO — dado de PROPOSTA (medido no WSL; NÃO aplicado aos builds do repo — regra §2.10)

| Build | stripped total | text | data | bss |
|---|---:|---:|---:|---:|
| build-wsl (baseline) | 116 936 | 108 418 | 1 088 | 88 |
| build-wsl-lto (+`-flto` comp&link, IPO ON) | **26 824** | **20 279** | 840 | 40 |

Delta LTO: **−90 112 B (−77%) no texto**. É a maior alavanca visível, mas é flag global nova →
decisão humana (§9 PROPOSTA P-LTO). Nada neste ledger é aceito por ele; nenhum build do repo usa essa flag.
Obs.: parte do delta vem de eliminação inter-TU que gc-sections sozinho não alcança; em xtensa real
o ganho será diferente (mensurar lá quando houver toolchain).

## 4. Candidatos (ordem propuesta — aguardando gate humano §8 ADAP-G)

Exclusões temporárias ativas (§2 canônico ⟦ADAP-E⟧): `poly_canon.cpp`, `trig_identities.cpp`,
`calc_detail.cpp` fold_sum. Arquivos quentes de outras frentes intocados: `simplify.cpp`,
`structural.cpp` (WIP visível na árvore), manifest/TODO/decisiones.

| # | Candidato | Local | Categoria (§4) | Ganho est. | Risco | Regra §2 |
|---|---|---|---|---|---|---|
| C1 | `std::function` interno do kernel numérico de integração → dispatch direto (template/fn+ctx); `integrate_kernel(std::function...)` era 3 792 B COFF | src/numeric/integrate.cpp:97,408 + calc_detail.hpp:51 (parâmetro interno) | overhead de abstração | centenas–~1 KB proxy | médio (numéricos bit-idênticos exigidos; pegadinhas/int-10 cobrem) | §2.6 ordem/semântica |
| C2 | std::function por valor em helpers internos de regras → const&/template (drop_from_add etc.) | src/engine/rules.cpp:44,63; engine/definitions.cpp:131; internal/walk.hpp:22,32 | overhead de abstração + allocs | dezenas–centenas + K allocs/op | médio | §2.6 |
| C3 | dead code confirmado por `.map` (regra 8): symbols vivos por registro/ctor que embedded_min não usa | levantar com -Wl,-map no build-wsl | código morto | variável | baixo-médio | §2.8/§4.8 |
| C4 | reserve()/acúmulo no caminho de frações parciais (14k allocs/op medido no probe) | src/algebra/rational.cpp (apart_common, 4 368–4 473 B) | heap/allocs | flash neutro+, RAM↓ | baixo | §2.3/§2.6 |
| C5 | tabelas static não-const → constexpr/const | grep inicial não achou candidatas óbvias; revarredura fina pós-gate | RAM estática | provável ~0 | baixo | — |
| C6 | duplicação near-duplicate entre integ_* (lista jscpd/CPD apenas informativo) | calculus/integ_*.cpp | helper único | dezenas | médio-alto (equivalência difícil) | §5.2 |

Fora de alcance nesta fase (excluídos/quentes): `integrate_node` (14 136 B ELF — maior símbolo do
alvo; reescrita ampla exige ganho medido prévio §5.4), trig_id_node_rule/rat_of/atom_key_of/candidate_impl/
fold_operands (trig_identities.cpp — DEC-04/06), canon_polynomial/rat_of/canon_render (poly_canon.cpp —
DEC-02/08), fold_exact (calc_detail.cpp — N3 pendente apenas p/ fold_sum; outros símbolos de calc_detail
serão reavaliados quando N3 executar).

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
| 8 | 2185 | 2000 | `solver_detail::signed_sqrt(Rational const&, Rational const&)` | src/solver/solve_detail.cpp |
| 9 | 1905 | 1824 | `(anonymous namespace)::subst_node(Expression const&, (anonymous namespa…` | src/engine/term_apply.cpp |
| 10 | 1895 | 1808 | `limit_detail::eval_at(Expression const&, Expression const&, Rational co…` | src/calculus/limit_detail.cpp |
| 11 | 1832 | 1840 | `calc_integ::(anonymous namespace)::read_poly(Expression const&, Express…` | src/calculus/integ_detail.cpp |
| 12 | 1829 | - | `detail::rat_determinant(std::vector<std::vector<Rational, std::allocato…` | src/linalg/rat_detail.cpp |
| 13 | 1796 | 1760 | `(anonymous namespace)::fold_operands(bool, Expression const&, CanonBudg…` | src/internal/trig_identities.cpp |
| 14 | 1795 | 1600 | `(anonymous namespace)::reduce_tree(Expression const&)` | src/algebra/trigonometric.cpp |
| 15 | 1556 | - | `(anonymous namespace)::split_fraction(Expression const&)` | src/algebra/structural.cpp |
| 16 | 1392 | 1600 | `solver_detail::quadratic_roots(Rational const&, Rational const&, Ration…` | src/solver/solve_detail.cpp |
| 17 | 1368 | - | `calc_integ::(anonymous namespace)::coordinates_of(Expression const&)` | src/calculus/integ_closure.cpp |
| 18 | 1334 | - | `lu_solve(LUFactors const&, std::vector<Expression, std::allocator<Expre…` | src/linalg/solve.cpp |
| 19 | 1334 | - | `(anonymous namespace)::run_rewrites(Expression const&, RewriteTable con…` | src/engine/definitions.cpp |
| 20 | 1332 | - | `algebra_detail::poly_eval_at(std::map<std::vector<std::pair<std::__cxx1…` | src/algebra/simplify_detail.cpp |
| 21 | 1313 | - | `division_step(std::map<std::vector<std::pair<std::__cxx11::basic_string…` | src/internal/poly_canon.cpp |
| 22 | 1282 | - | `(anonymous namespace)::lit_of_depth(Expression const&, int)` | src/algebra/complex.cpp |
| 23 | 1171 | 1600 | `truncate_to_order(Expression const&, Expression const&, long long)` | src/calculus/series.cpp |
| 24 | 1169 | - | `.LC6` | src/engine/status.cpp |
| 25 | 1157 | - | `(anonymous namespace)::run_scan(Expression const&, Expression const&, R…` | src/numeric/roots.cpp |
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
| 41 | 899 | - | `inverse(Matrix const&, LinalgOptions const&)` | src/linalg/solve.cpp |
| 42 | 873 | - | `ef::(anonymous namespace)::int_square_root(Integer const&, Integer*)` | src/algebra/expand_factor_detail.cpp |
| 43 | 873 | - | `(anonymous namespace)::leaf_key(Expression const&)` | src/internal/poly_canon.cpp |
| 44 | 856 | - | `reduce_equations(std::vector<Expression, std::allocator<Expression> > c…` | src/solver/solve.cpp |
| 45 | 853 | - | `(anonymous namespace)::match_squared(Expression const&, FnKind, (anonym…` | src/internal/trig_identities.cpp |
| 46 | 853 | - | `.LC31` | src/engine/status.cpp |
| 47 | 840 | - | `Integer::operator*(Integer const&) const` | src/core/integer.cpp |
| 48 | 834 | - | `(anonymous namespace)::solve_linear_system(std::vector<Expression, std:…` | src/solver/solve.cpp |
| 49 | 823 | - | `solver_detail::univariate_coeffs(Expression const&, Expression const&, …` | src/solver/solve_detail.cpp |
| 50 | 822 | - | `(anonymous namespace)::tidy(Expression const&)` | src/calculus/diff_detail.cpp |
| 51 | 818 | - | `(anonymous namespace)::univariate_view(Expression const&, Expression co…` | src/numeric/roots.cpp |
| 52 | 803 | - | `integrate_definite(Expression const&, IteratedRange const&, IntegrateOp…` | src/calculus/integrate.cpp |
| 53 | 802 | - | `(anonymous namespace)::apply_definitions(Expression const&, RewriteTabl…` | src/engine/definitions.cpp |
| 54 | 800 | - | `(anonymous namespace)::factor_polynomial(Expression const&, Assumptions…` | src/algebra/factor.cpp |
| 55 | 792 | - | `Integer::divmod(Integer const&) const` | src/core/integer.cpp |
| 56 | 785 | - | `solver_detail::(anonymous namespace)::push_cube_side(std::vector<Expres…` | src/solver/cardano_detail.cpp |
| 57 | 649 | - | `algebra_detail::rf_reduce(algebra_detail::RatFn const&, CanonBudget&)` | src/algebra/simplify_detail.cpp |
| 58 | 644 | - | `Integer::operator+(Integer const&) const` | src/core/integer.cpp |
| 59 | 642 | - | `differentiate(Expression const&, std::initializer_list<DiffVar>)` | src/calculus/differentiate.cpp |
| 60 | 641 | - | `monomial_list(Expression const&)` | src/algebra/polynomial.cpp |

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

  OBSERVAÇÃO DE DESCOBERTA (material p/ proposta futura, NÃO implementada): o kernel numérico faz
  ~1.1M alocações por operação porque cada amostra re-avalia a árvore Expressão inteira — a maior
  alavanca de heap medida até agora; reescrever o sampler foge do escopo mínimo atual (§5.4 sem
  ganho medido prévio), portanto vira PROPOSTA se o usuário quiser atacá-la.

