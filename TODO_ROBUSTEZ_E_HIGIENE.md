# TODO: Robustez, contratos e higiene de repositório

> **Estado 2026-12-11 (ler antes de usar este documento como guia):** a árvore mudou desde
> que ele foi escrito — módulos moram em `src/core/<módulo>/` e a fronteira (parser, APIs que
> aceitam texto, report) em `src/frontend/<módulo>/`; o build produz `algebra_core` +
> `algebra_frontend`. O módulo de integração legado (`src/integration/`, opção
> `ALGEBRA_WITH_INTEGRATION`) foi DELETADO: só existe o Engine v2
> (`algebra::engine::integrate`). Referências antigas a esses caminhos/opção são históricas.
> Visão corrente: `README.md`, `ARCHITECTURE.md`, `TODO_PRIORITARIO.md`,
> `CORE_TEXT_INVENTORY.md`, `SIZE_PROFILER_BLOATY.md`.

Itens de segurança de execução e de manutenção que **não** são lacunas matemáticas.

**Status (2026-10-22):** itens 1 (parcial), 2, 3 (parcial), 4 e parte do 5/6 implementados.
**Status (2026-10-23):** as causas estruturais do §6b foram fechadas (`RationalForm` sem
default, `PolyLimits`, `clang-tidy` na CI, `-Wshadow` no GCC, gate de posse). O §6b lista o
que continua aberto e por quê.
**Status (2026-12, complementando):** o contrato do `funclib.hpp` ("consumers pass
around Kind / Entry*, construction strings live HERE only") agora vale para a árvore
ATIVA inteira: a varredura final zerou os literais de nome de função em
`derivative`, `expr_eval_2`, `trig` (expand/reduce), `domain` (inclusive as chaves do
`default_function_registry`, via `name_of`), `formal` e nas chaves de lookup do engine —
restando apenas a prosa do próprio header e o legado `src/integration/` (excluído por
design, candidate to removal). Predicados estruturais (`abs`/`sign`/`floor`/`ceil`) e
símbolos reservados (`i`/`pi`/`e`) permanecem como literais comentados onde vivem.
Also: `src/memory/pool_alloc.cpp` (237) foi restaurado na allow-list do gate de linhas
— o bootstrap de `check_line_limits.sh` a havia pulado.

**Status (2026-12):** auditoria de throw encerrada — `src/` tem **zero**
`throw std::runtime_error` (único resto: `bad_alloc` guardado do pool build) e o contrato
exceptions/RTTI-free virou gate automático (`tests/check_ownership.sh` §6, ver
`TODO_TAMANHO_ESP32.md` §1). Presets `gcc`/`clang`/`debug`/`sanitize` existem em
`CMakePresets.json`. **Nota:** o workflow de CI foi desativado de propósito
(`8d7f161`: "CI gate is costing more than it saves for now") — as suítes rodam localmente;
as menções a "CI" abaixo descrevem gates que existem como scripts/configuração, não como
pipeline ativo no GitHub.
Build `gcc -Wall -Wextra -Wvla -Wformat=2 -Wcast-qual -Wshadow` → **0 warnings**; com
`-DALGEBRA_WERROR=ON` e também com ASan+UBSan, `ctest --test-dir build` → **2/2 verde**;
`clang-tidy` (config `.clang-tidy`) → **0 achados** nos 71 TUs da biblioteca e nos testes
**depois de triar os 105 que apareceram quando o `clang-tidy` passou a encontrar o libstdc++**
(ver R23: sem as paths de include, ele não analisava nada e o verde era falso).

---

## 1. Exceções onde o contrato pede status — **feito (2026-12)**

O `README.md` afirma "*mathematical incompleteness is reported, never thrown*". Dos dois
caminhos que abortavam:

```
polynomial_divide(parse("x"), parse("x-x"), "x")
  -> era THROW: polynomial_divide: zero divisor      src/polynomial/polynomial_ops.cpp
derivative(parse("fact(x)"), "x")
  -> THROW: derivative: fact() of non-constant requires Gamma function
                                                    src/derivative/derivative.cpp:128
```

**Feito:** o divisor zero não lança mais. `divide_maps` devolve `std::nullopt` para
qualquer recusa (lado não polinomial, overflow de coeficiente, divisor identicamente zero)
e as funções públicas reportam: `polynomial_divide` devolve as duas árvores expandidas
intactas; `polynomial_remainder` devolve o dividendo intacto (contrato escrito em
`include/algebra/polynomial/polynomial_ops.hpp`). Teste: ROB-06.

**Ação:**
- [x] Trocar o `throw` do divisor zero por caminho gracioso (item 2 de `TODO_POLYNOMIAL.md`).
- [x] Auditar todos os `throw std::runtime_error` de `src/` e separar: erro de uso da API (exceção) vs. limitação matemática (status/`Unknown`/expressão preservada). **Encerrado (2026-12):** `grep` sobre `src/` retorna **zero** `std::runtime_error` — os dois pendentes convergiram: `derivative` de `fact(f(x))` reporta via `*err` (`src/derivative/derivative_detail.cpp:130`) e `full_simplify` não lança mais. Único `throw` remanescente na árvore: o `std::bad_alloc()` do caminho `operator new` do pool (`src/memory/pool_alloc.cpp:169`), protegido por `#ifdef __cpp_exceptions` (cai em `abort()` sem exceções). `solve_system` saiu da lista em 2026-06-11 (reporta via `err`; testes S1–S6).
- [x] Adicionar teste que percorre a matriz de casos adversariais exigindo "nunca lança". **Feito:** `tests/expression_robustness_tests.cpp` codifica a política (tetos degradam para "inalterado", recusas saem pelo valor de retorno — ROB-06) e as suítes `equality_adversarial_*` rodam sob ASan/UBSan. A classe também está fechada na origem pelo gate §6 de `check_ownership.sh` (nenhum `throw`/RTTI novo entra em `src/`+`include/`).

## 2. Limites de trabalho inconsistentes — **feito**

**Era:** `expand((w+x+y+z)^20)` → 9,8 s e 58.909 caracteres; `expand((x+y+z+w)^100)` e
`expand((x+1)^400)` voltavam inalterados depois de gastar o trabalho. O teto só valia
quando `max_monomials > 0`, e o default era `0` = sem limite.

**Feito:** um único ponto de verdade, `<algebra/limits.hpp>` (`include/algebra/core/limits.hpp`):

| constante | valor | onde vale |
|---|---|---|
| `kDefaultMaxMonomials` | 4096 | `try_to_polynomial` quando o chamador pede 0 ( pipelines de valor: `expand`, `factor`, `coefficient`, `horner`, `together`, `cancel`, tier polinomial sem limites explícitos) |
| `kDefaultMaxPolyDegree` | 4096 | idem, teto de grau total |
| `kMaxExpandMonomials` | 1024 | `expand()` só distribui um `Pow` pelo backend polinomial se o resultado couber |
| `kMaxExpandSteps` | 100000 | passos de distribuição Add/Mul em um `expand()` |
| `kMaxParseDepth` | 2000 | profundidade de aninhamento no parser (expr e condição) |

A extração `Pow` verifica os tetos **a cada passo** da exponenciação binária; `expand()`
para no orçamento e deixa a potência/produto não distribuído de pé (expressão equivalente,
nunca um resultado errado). Os tiers de igualdade continuam usando `ResourceLimits`
próprio — o comportamento de `check_equality` não mudou.

```
expand((w+x+y+z)^20)     -> (w + x + y + z)^20        (antes: 9,8 s / 58.909 chars)
expand((x+y+z+w)^100)    -> (x + y + z + w)^100       (antes: 347 ms desperdiçados)
expand((x+1)^100)        -> 101 termos                (abaixo do teto: expande)
try_to_polynomial((x+y+z+w)^30)         -> false      (5456 > 4096)
try_to_polynomial((x+y+z+w)^30, 1<<20)  -> true       (teto explícito continua opt-in)
```
Testes: ROB-01, ROB-02, ROB-03.

**Ação:**
- [x] Teto duro interno (independente do `0` do chamador) em `try_to_polynomial`.
- [x] Orçamento de passos no `expand()`.
- [ ] Padronizar a mesma ordem de grandeza em `simplify`/`full_simplify` (hoje só herdado do teto polinomial; `full_simplify` não tem orçamento de busca próprio).
- [ ] Medir e registrar tempo/nós/memória no benchmark do README. **Parcial (2026-12):** tempo por operação já existe em `tools/api_bench.cpp` (parse/derivative/simplify/apart/integrate, intercalado via `tools/perf_ab.py`) e o perfil está gravado em `PROFILING.md`; falta o eixo nós/memória por transformação.

## 3. Recursão: árvores profundas derrubam o processo — **parcialmente feito**

**Era:** `parse` + `simplify` de `((((x+1)+1)…)`: `n=5000` ok, `n=20000` → SIGSEGV ainda no
parser.

**Feito:**
- Limite de profundidade no parser (`Parser::DepthGuard`, 2000 níveis ≈ 5 quadros/nível):
  aninhamento patológico vira **erro de entrada** relatado, não crash. Vale para
  `parse` e `parse_condition` (parâmetro opcional `max_nesting`).
- `Expr` ganhou destrutor **iterativo** (o destrutor implícito encadeava um quadro por
  nível ao liberar — liberar uma árvore de 20k já derrubava o processo), e `clone()`,
  `free_variables()` iterativos + `depth()` público (iterativo, limitado por
  `kMaxReportedDepth`).
- Soma de 20 000 termos agora parseia; árvore de 100 000 níveis é clonada, percorrida e
  liberada sem crash (ROB-04, ROB-05). Rodando sob ASan/UBSan o suite inteiro passa.
  *(2026-06-11: de fato voltava a falhar sob sanitize — o `DepthGuard` registrava a
  falha mas não interrompia a descida, e sob ASan o stack estourava antes do unwind;
  corrigido com bail imediato em `expr()`/`unary()` + teste de regressão ROB-04.)*

**Ação:**
- [x] Limite de profundidade no parser, reportando erro de entrada.
- [x] Destrutor de `Expr` não recursivo; `clone()`/`free_variables()`/`depth()` iterativos.
- [x] Guarda de profundidade nas transformações: `Expr::too_deep()` (`kMaxTransformDepth` 4096) é checada na entrada de `simplify`, `expand`, `canonicalize`, `together`, `cancel_checked`, `full_simplify`, `factor`, `collect`, `horner_form`, `replace`, `coefficient` e `derivative`. Uma árvore funda demais volta **intacta** (ou é reportada) em vez de derrubar o processo. Evidência: a cadeia de 20 000 `(x+1)+` dava `stack-overflow` em `src/simplify/simplify.cpp:74`; agora recusa.
- [ ] Converter as transformações mais quentes (`simplify`, `canonicalize`, `expand`, `derivative`) para forma iterativa com pilha explícita — a recusa protege o processo, mas **profundidade acima de 4096 continua não suportada**, só tratada como entrada recusada. Item "Iterative (non-recursive) transforms for deep trees" do roadmap do `README.md`.
- [x] **Printer iterativo**: `print_into_impl` era recursivo com fronteira própria
      sob sanitize (~150–200 níveis com ASan+UBSan+Debug, medida 2026-12) — bem
      abaixo do teto de transformações. **Feito (2026-12)**: walk por pilha de
      tarefas explícita (`src/expr/expr_print_walk.cpp`); profundidade custa heap,
      não quadros de pilha. Evidência: PRN-01…03 (cadeia de 100 000 níveis imprime;
      quirks de precedência round-trip em profundidade; `short_print` inalterado)
      + toda a frota `expect_print` verde byte-a-byte — saída idêntica.
      O item irmão (transformações quentes iterativas) continua aberto.
- [x] **(2026-12) Guard de detecção de sanitizer era dead code no clang**: `__SANITIZE_ADDRESS__` não é definido pelo clang (usa `__has_feature(address_sanitizer)`), então `kMaxTransformDepth` sanitário (1500) nunca valeu e o teto ficava 4096 — a cadeia `ceiling/4` de DEF-06 estourava sob ASan. Guard corrigido (`__has_feature` + macros) e teto re-medido: **250 sob sanitize** (fronteira ~325 após o `NumValue` complexo 48→112 B inflar os quadros; binário de busca, macOS), 4096 re-verificado sem sanitize até 8192.
- [x] **(2026-12) `parse_boolean` não checava `guard.over`**: o probe `(` do parser de condições recursionava além do teto (3 quadros/nível) e estourava sob ASan antes do contador alcançar `max_depth` (ROB-04 condition ceiling). Bail imediato adicionado, igual `expr()`/`unary()`.
- [x] **(2026-12) `isqrt` de negativo era UB**: `sqrt(double(negativo))` = NaN e cast NaN→int64 é UB (UBSan apanhou via discriminante negativo no solver quadrático). Recusa honesta (`nullopt`) na função.

## 4. Avisos de compilação e CI — **feito**

**Era:** 35 warnings (19× `-Wunused-result`, 5× `-Wunused-but-set-variable`,
4× `-Wunused-local-typedefs`, 3× `-Wredundant-move`, 1× `-Wpessimizing-move`,
2× `skey` "used but never defined").

**Feito:** **zero warnings**. `CMakeLists.txt` define `ALGEBRA_WARNINGS`
(`-Wall -Wextra -Wvla -Wformat=2 -Wcast-qual`) e a opção `ALGEBRA_WERROR`;
`.github/workflows/ci.yml` compila com GCC 13 e Clang 16 em Release e Debug com
`-Werror`, roda `ctest`, e acrescenta um job ASan+UBSan (que já pegou um vazamento real —
ver `ISSUES.md` 2026-10-22). Os `-Wunused-result` de `add_term` foram tratados como bugs de
overflow, não como ruído: ver `TODO_POLYNOMIAL.md` §4.

**Ação:**
- [x] Zerar os warnings; `-Werror` disponível e usado na CI.
- [x] CI (GitHub Actions) com GCC + Clang, `ctest`, sanitizador ASan/UBSan. *(2026-12: o workflow foi renomeado para `ci.yml.disabled` de propósito — `8d7f161`; os gates seguem válidos como scripts locais.)*
- [x] **`ctest` virou o portão único e granular** *(2026-12)*: uma entrada por seção (`<suíte>.<tier>.<id>`, ids derivados da tabela `SEC(...)` dos drivers — fonte única, sem lista espelho no CMake), os dois gates shell registrados como `hygiene.*`, e `<suíte>.sections_listed` comparando a lista registrada com o `--list` do próprio binário (`tools/check_section_registration.cmake`). Antes eram três blobs (binário inteiro + a mesma passada com `ALGEBRA_STRESS=1`): agora `ctest -R expression.derivative` nomeia uma preocupação, `ctest -L stress` isola o nível pesado e `ctest -j` paraleliza. Evidência: **87/87 verde**; as execuções isoladas por seção somam exatamente os 2018 checks do monólito (a independência entre seções foi medida, não suposta), e `ALGEBRA_WITH_INTEGRATION_ENGINE=OFF` re-registra 83 entradas com o gate de lista concordando. Defect colateral corrigido no caminho: a allowlist do gate de linhas tinha uma entrada morta e o gate estava **vermelho sem ninguém rodá-lo** — ver `ISSUES.md` 2026-12-10.
- [x] Ligar `-Wshadow` depois de varrer os sombreamentos pré-existentes — **feito (2026-10-23)**: ver §6b (eram 2 declarações, renomeadas; flag ligada no GCC com a árvore limpa). O lado Clang permanece aberto (§6b).
- [ ] Rodar `cmake --build build --target format` (config `.clang-format` já existe; o reformat em massa é commit isolado, por isso `format-check` ainda não está no gate).
- [ ] Decidir e publicar `LICENSE` (o repositório não tem — é decisão do dono, não um item técnico).

## 5. Documentação desalinhada com o código — **parcialmente feito**

- [x] Roadmap do `README.md` reescrito: AC matching e `factor`/`apart` não aparecem mais como pendentes; o roadmap aponta para `TODO_CAPACIDAD.md`, `TODO_FUNCOES_CAS.md`, `TODO_POLYNOMIAL.md` e este arquivo.
- [x] Arquivo órfão `pattern_matching_stress_50.cpp` (raiz) removido: era duplicata byte-a-byte de `tests/expression_match_stress_50_tests.cpp` e não entrava no build.
- [x] `<algebra/algebra.hpp>` (header guarda prometido pelo README) criado — e ao compilar ele expôs uma colisão ODR real: `struct ResourceUsage` definido em `equality/equality_types.hpp` **e** em `rewrite/replace.hpp` com campos diferentes. A de rewrite passou a `RewriteUsage`.
- [x] Referências a especificações que não estão no repositório: `Algebra_Equality_Engine_Design.md`, `Algebra_Equality_Context_and_Policies.md`, `Phase_4_Rational_Function_Equality.md`, `Phase_5_Elementary_Functions_and_Derivatives.md`, `Phase_6_Proof_Traces_and_Resource_Budgets.md`, `Phase_6_Adversarial_Proof_Test_Specification.md` (aposentadas em `df037c0`). **Feito (2026-12):** os 3 comentários (`equality/equality.hpp`, `polynomial/polynomial_detail.hpp`, `rational/rational.hpp`) e as menções do README agora apontam para `ARCHITECTURE.md` §"Equality engine" / `API.md` Part II.
- [ ] Comentários internos com caminhos antigos pós-mudança de layout (ex.: `include/algebra/simplify/simplify.hpp` citando `<algebra/simplify_detail.hpp>`).

## 6. Build e toolchain — **parcialmente feito**

- [x] Testes de expressão não dependem mais de `assert()`: o harness ganhou `TEST_ASSERT`
  (sempre ativo, reporta por `test::check`), porque em `Release` com `-DNDEBUG` aquelas
  checagens simplesmente **não existiam**. Os 5 `-Wunused-but-set-variable` eram o sintoma.
- [x] Alvo `install` para a biblioteca estática + headers (`install(TARGETS algebra …)`).
- [ ] Subir para C++23 (`std::format`, `std::print`, `std::expected`) quando a toolchain alvo for GCC 13+ / Clang 16+ — decisão registrada no próprio `CMakeLists.txt`.
- [x] `CMakePresets.json` (`gcc`, `clang`, `debug`, `sanitize`) — **existe**: os quatro presets estão no arquivo, então a compatibilidade Clang é verificável localmente.
- [x] `clang-tidy` (config `.clang-tidy` + comando documentado no topo do arquivo) — **existe**; o job CI correspondente mora dentro do `ci.yml.disabled` (desativado de propósito, `8d7f161`). A triagem dos 105 achados está registrada no §6b.

## 6b. Defesas contra a *classe* do defeito — estado (2026-10-23)

A rodada de 2026-10-22 listou as barreiras; a de 2026-10-23 fechou as causas
estruturais. O que ficou aberto está no fim desta seção, com o motivo.

**Fechado por construção (o defeito deixa de ser expressável):**

- [x] **`RationalForm` sem construtor padrão** (ISSUES R10/R12). Fábricas `zero()`,
  `one()`, `constant(c)`, `from(num, den)`; invariantes *por definição*, e os dois eixos
  de mapa vazio são **independentes**: `num` vazio é o polinômio zero (o zero *definido*
  tem `num` vazio e `den = {1}`, **não** `den` vazio), enquanto `den` vazio é a forma
  indefinida (`1/0`) — e vale qualquer que seja o `num`. Ou seja, `num == 0` **não**
  implica `den == 0`. `invariant()` (nenhum coeficiente zero nos mapas) é verificado com
  `assert` na fronteira de extração sob `#ifndef NDEBUG`. Os oito `RationalForm{}` que
  existiam foram reescritos.
  Barreiras: `static_assert(!is_default_constructible)` no `DEF-03`, `grep` no
  `tests/check_ownership.sh`, e o compilador recusando qualquer `RationalForm x;`.
- [x] **`PolyLimits`** (ISSUES R17) no lugar de `int max_monomials, int max_degree`:
  `struct PolyLimits { int monomials; std::int64_t degree; }` em `<algebra/limits.hpp>`,
  com `defaults()`, `rational_tier()` (o par `4096, 512` que aparecia duplicado em três
  lugares) e `normalized()`, que é onde "campo não-positivo = teto da biblioteca, nunca
  ilimitado" mora uma única vez. Ao trocar o tipo, o compilador rejeitou os sete chamados
  posicionais — exatamente o ponto. Coberto por `DEF-07`.
- [x] **Colisões de nome entre subsistemas** (R1, R7, R15 e agora R18): as barreiras A/B
  (83 TUs geradas) pegam as que mudam a *superfície*; o `clang-tidy` pegou a que o
  compilador não vê — `struct Parser;` declarado em `namespace algebra` enquanto o tipo
  real é `algebra::detail::parser::Parser`, com `parse_primary(Parser&)` resolvendo para o
  tipo errado por busca no namespace externo.
- [x] **`-Wshadow` no conjunto de avisos (GCC).** Os "193 choques" que adiavam a flag eram,
  medidos, 338 avisos vindos de **duas** declarações: `NumValue::Kind::Real` e
  `Constraint::Real` sombreando `using Real = double;` algumas linhas acima. Renomear os
  dois enumeradores (`Kind::RealValue`, `Constraint::RealValued`) apagou 334; os quatro
  restantes eram um lambda redeclarando os parâmetros da função que o contém e dois locais
  chamados `coeffs` na mesma função. Clang ainda está fora (conjunto mais estrito — ver
  abaixo).

**Fechado por barreira automática:**

- [x] **`clang-tidy` na CI** (job `static-analysis`, config em `.clang-tidy`):
  `bugprone-*` + `performance-*` + três `modernize`/`readability`. Achou R18 e quatro
  estreitamentos `__int128 → int64` sem anotação; os quatro foram triados à mão e anotados
  in-place, e `bugprone-narrowing-conversions` continua **ligado**. As exclusões têm o motivo
  escrito no arquivo.
  **R23 corrige a medição anterior:** localmente o `clang-tidy` não encontrava o libstdc++
  (o *compile database* é do GCC), cada TU morria em `'cstdint' file not found`, e o "0
  achados" significava "não analisou nada". O comando que analisou de verdade está no topo do
  `.clang-tidy`:
  ```sh
  ARGS=$(g++ -E -x c++ /dev/null -v 2>&1 | sed -n '/search starts here/,/End of search list/p' \
         | grep '^ /' | sed 's|^ /|--extra-arg=-isystem/|' | tr '\n' ' ')
  find src tests -name '*.cpp' -print0 | xargs -0 clang-tidy -p build-tidy --quiet $ARGS
  ```
  Achei **105 achados**; triagem: 3 `bugprone-narrowing-conversions` reais (consertados — R24),
  1 `use-after-move` falso (NOLINT com motivo), 11 `std::move` que não moviam nada (removidos),
  `clang-analyzer-*` e quatro famílias `performance-*` desligadas com motivo escrito. Hoje: 0.
- [ ] **Famílias `performance-*` ligadas de novo** (74 achados: `find("x")` vs `find('x')`,
  concatenação em loop, parâmetro por valor, `reserve`): são afinação de caminho quente, não
  classe de defeito — mexer nelas pede medição antes/depois, não um *sed* em massa.
- [x] **Gate de posse sem toolchain** (`tests/check_ownership.sh`, job `hygiene` na CI):
  recusa `std::move(*p.release())` (R2 vazava um `Expr` por `Pattern` construído),
  `new`/`delete` cru de objetos do motor e um `RationalForm()` defaultável. Roda em todo
  push porque não precisa de sanitizer nem de build. Falsificado: um arquivo contendo
  `*p = std::move(*p.release())` faz o gate falhar apontando a linha.
- [x] **Barreiras A/B/C/D expandidas**: a tabela de contratos agora é `DEF-01..09` (222
  checagens: `DEF-04` alargado para os racionais que o motor constrói — R21 — e para as somas
  com sinal cujo impresso não round-tripa — R28; `DEF-08` para expoentes que estouram o `int`
  — R24; `DEF-09` para grau lido como `int` — R25), e o gate de valor voltou a incluir `apart`
  — limiar anti-vacuidade elevado de 250 para 400 comparações por oráculo.

- [x] **Pin exato das respostas da camada polinomial (`PV`, 2026-10-23, R31).** A ordem
  lexicográfica dos monómios não é translacionalmente invariante, então a divisão parava num
  resto nulo-falso para um divisor que divide — e `gcd`/`cancel` liam a parada como
  "coprimo". A classe **não** cai num oráculo de valor: o valor é igual antes e depois, só
  muda *qual fator é encontrado*. Por isso o conjunto PV em
  `tests/expression_formula_tests.cpp` fixa `q`, `r` e `gcd` exatos (12 pares + a identidade
  `a = q·b + r` a 3 pontos cada + a soidão do `gcd`), e não apenas o valor — reverto só o
  comparador (mantendo a apresentação descendente) derruba 24 checagens. Falsificado.

- [x] **Oráculo de valor estrutural, multi-variável (`VP-2`, 2026-10-23).** O oráculo antigo
  substituía a variável no *texto impresso* e re-parseava: serve para uma variável, e para
  `a - (b - (c - d))` simplesmente descartava o caso. `VP-2` substitui nós `Variable` na árvore
  (`replace`) e avalia a constante — corpus de formas com sinal aninhado × 7 transformações ×
  3 pontos, ≥ 400 comparações. Medido com o *diff probe* (72 entradas × 9 transformações):
  **156 de 1497 comparações de valor corrompidas na biblioteca antes do lote, 0 depois**
  (`horner_form` 39, `collect` 36, `factor_terms` 33, `expand` 33, `simplify` 15). Foi
  falsificado em duas metades: distribuir o menos só um nível (R29) derruba mais de 50
  checagens; devolver o `nullptr` que engolia o sinal em `strip_var` (R30) derruba 26.
- [x] **Round-trip de impressão como propriedade, não como string (DEF-04, R28).** Uma forma
  que o parser nunca escreve — `Add(x, Neg(Add(b,c)))`, que é o que `x + -(b+c)` produz — era
  impressa `x - b + c`, outro valor ao re-parsear. O `DEF-04` agora imprime, re-parseia e
  compara o *valor* num ponto, em vez de comparar strings; falsificado devolvendo a
  precedência antiga: 5 checagens `DEF-04`, todas com valor trocado.
- [x] **Um único harness de teste (2026-10-23, `f58e570`).** Os suítes de expressão e de
  igualdade cada um rolava o próprio reporte de falha: seis arquivos faziam
  `cerr << "FAIL"` + `++g_failures` direto e quatro headers "framework" guardavam cópias
  sobrepostas dos mesmos helpers. Agora `tests/framework.hpp` é a camada única
  (`check`/`fail`/`defer`/`section`/`expect_print`/`squash`/`TEST_ASSERT`) e
  `tests/expression_framework.hpp` carrega os `expect_*` do domínio — toda falha passa pelo
  *um* choke-point (`fail`) e o *um* contador. Migrados os seis arquivos que contornavam a
  API (trig, solve, simplify_low, systems, rewrite_rules + os dois `main`); saldo −70 linhas.
  Ambos os binários seguem verdes e warning-clean.

**Custo medido:** o gate de valores custa ~15 ms (agora dous oráculos, ~680 + ~400 comparações) e derrubou R10, R12, R13, R14, R27, R29 e R30; as
barreiras A/B compilam 83 TUs geradas e derrubaram R15 no primeiro uso; `clang-tidy`,
quando encontra o libstdc++, roda em segundos sobre os 71 TUs e achou R18, três
estreitamentos reais e 11 `std::move` que não moviam nada; o gate de posse roda em <1 s. Antes delas, 656
asserções somadas não tinham visto nenhum dos quatro defeitos de valor.

**Ainda aberto (com o motivo):**

- [ ] **`-Wshadow` no Clang.** O conjunto do Clang é outro (mais estrito, e com falsos
  positivos em tags/parâmetros que o GCC não emite). Exige uma varredura própria; hoje a
  flag é aplicada só quando `CMAKE_CXX_COMPILER_ID MATCHES "GNU"`.
- [ ] **Formatar a árvore e cobrar `format-check` na CI.** `clang-format` existe como alvo
  (`format`/`format-check`), mas a diferença entre versões (23 local × 16/18 na CI) muda o
  resultado: formatar com uma versão e cobrar outra cria um gate instável. Precisa primeiro
  fixar uma versão única (ex.: `apt install clang-format-18` na CI + a mesma local), então
  um commit isolado de formatação (~21,5 mil linhas de diff em 326 arquivos medidos com a
  versão 23) e só depois o `format-check` bloqueante.
- [ ] **Transformações recursivas ainda são recursivas** (`simplify`, `expand`,
  `canonicalize`, `together`, `derivative`, `simplify_low`, fatoração/cancelamento): hoje a
  defesa é recusar acima de `kMaxTransformDepth`; suportar profundidade real pede worklists
  explícitas. `simplify_low` entra sabendo — é uma passada única, então uma versão iterativa
  é o caminho mais barato da família.
- [ ] **Os dois oráculos do gate de valor coexistem.** O textual (uma variável, rápido, lê o
  que o usuário vê) e o estrutural (várias variáveis, não depende do impressor). O textual já
  não é confiável como oráculo — escondeu R29 e já teve de trocar de substituição por causa
  do `2x` (R27); a razão para mantê-lo é que exercita o impressor. Ou se unifica num só
  (estrutural, com checagem de round-trip separada), ou se escreve no cabeçalho do arquivo
  qual é o papel de cada um.
- [x] **Uma barreira de resposta, não de valor, é a que pega a classe R31.** **Fechada:**
  o PV (pin exato das respostas da camada polinomial, 2026-10-23) é exatamente essa barreira
  — fixa `q`/`r`/`gcd` exatos, algo que nenhum oráculo de valor enxerga. O candidato
  natural citado aqui (o loop de GCD multivariado de `TODO_POLYNOMIAL.md` §1b) foi
  encerrado pelo R32 (GCD completo + kernel inteiro com CRT modular). O princípio
  permanece como método para futuros defeitos "sadio mas incompleto".
- [ ] **A precedência do impressor é mantida à mão.** `expr_print.cpp` decide quadro a quadro
  quando parentetiza; R13, R21 e R28 são três decisões erradas dessa tabela. Um corpus gerado
  de árvores que o motor constrói (produto de `Neg`, `Div` de `Neg`, `Pow` de `Neg`, somas com
  `Neg` aninhado), com round-trip verificado por valor, é o que falta para a tabela falhar
  sozinha em vez de depender de quem revisa.
- [x] **Duplicação e helpers internos** (`TODO_DUPRICAO_E_HELPERS.md`, medido 2026-10-23):
  **consumido** — lotes 1 (`as_var_power`, `degree_of_var`/`monomial_degree`), 2
  (`num_key`, `gcd_exact`, `pow_map`, `tan`) e 5 feitos (rastreado na §6 Progresso
  daquele arquivo); o lote 4 virou decisão registrada de não-fazer (`determinant_of`
  opera sobre `UExpr`, domínio diferente); as 2 cópias restantes do gate exact-leaf
  divergem de propósito. Confirmação independente: `TODO_TAMANHO_ESP32.md` §2 revisou o
  saldo — nada do que resta move o ponteiro de tamanho no alvo.
- [x] **Auditoria dos `throw std::runtime_error`**: **encerrada (2026-12)** — zero sítios
  remanescentes em `src/`; evidência no §1 acima, enforcement pelo gate §6 de
  `check_ownership.sh` (contrato exceptions/RTTI-free do alvo embedded).
- [ ] **Orçamento próprio do `full_simplify`** e **benchmarks das transformações que produzem
  valor** (hoje só *pattern matching* é cronometrado).
- [ ] **`NotEqual` do motor de igualdade amostra pontos onde a derivada é
  indefinida.** Descoberto ao corrigir a fabricação IN-50: para a primitiva
  correta `(x·√(x²−1)−acosh(x))/2` de `√(x²−1)`, `SameDomain` devolve
  **NotEqual falso** — o motor amostra `x=±1`, onde a derivada tem `1/√0`
  (veneno) e o integrando vale `0`, e trata isso como contraexemplo, embora a
  identidade `dF/dx = f` só devesse ser cobrada onde `F` é diferenciável
  (domínio aberto). E `CommonDomain` devolve `Unknown` quando os domínios são
  disjuntos (mascara primitiva fabricada de domínio errado). Consequência: os
  testes de integração de kernels radicais (IN-50…50g) usam um oráculo
  **numérico** (deriva a primitiva e compara com o integrando num ponto seguro
  do domínio) em vez do motor. Vale investigar se o tier de amostragem do
  `check_equality` deveria pular pontos não-finitos/fora do domínio comum ao
  montar um contraexemplo `NotEqual`.
