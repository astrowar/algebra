# Relatório de diagnóstico — travamento pré-main dos binários de teste

**Branch:** v2 · **Estado:** mudanças SSO não commitadas (`include/symmath/core/integer.hpp` + `src/core/integer.cpp`, classe `Limbs` nova) · **Data do diag:** 2026-12-17

## 1. CAUSA RAIZ (exata)

**Arquivo:** `src/core/integer.cpp` · **Funções:** `Limbs::Limbs(const Limbs&)` (linhas 38–49, ramo inline nas linhas 45–48) e `Limbs::operator=(const Limbs&)` (linhas 62–77, cópia inline nas linhas 74–75).

**Lógica do bug — divergência entre TAMANHO e PROPRIEDADE (dono do armazenamento):**

A classe `Limbs` guarda a magnitude em dois lugares possíveis: `inline_words_[2]` (SSO) ou
`heap_words_` (buffer heap). Os caminhos de transferência usam critérios DIFERENTES para decidir
de onde copiar:

- O **move-ctor** (linhas 51–60) e o **move-assign** (linhas 79–93) despacham corretamente por
  `other.heap_words_ != nullptr` (propriedade). ✅
- O **copy-ctor** (linha 40: `if (count > kInlineCapacity)`) e o **copy-assign** (linha ~67:
  idem) despacham por **TAMANHO**. ❌

O problema: `grow_to()` aloca o heap sempre que o tamanho **requerido** excede 2, mesmo quando o
conteúdo atual cabe inline; e `trim()`/`pop_back()` reduzem `meta_` sem devolver os dados ao
inline. Logo existe um estado legítimo e FREQUENTE: **`size() <= 2` mas `heap_words_ != nullptr`**,
com os dados reais no buffer heap e `inline_words_ == {0,0}`.

Nesse estado, uma cópia lê `other.inline_words_` (zeros) e perde todo o valor silenciosamente.

**Como o loop infinito nasce (cadeia completa):**

1. `Integer::operator+` chama `add_magnitude(a, b)` que faz `result.resize(max+1)` — para dois
   operandos de 2 limbs (≥ 2^32), isso exige 3 words ⇒ **aloca heap** (`grow_to`, linha 31). Após
   a soma, `trim()` devolve o tamanho para ≤ 2 ⇒ objeto **heap-backed com size 2**.
2. `result.magnitude_ = add_magnitude(...)` executa o copy-assign → entra no ramo "inline" →
   **resultado da soma vira ZERO** (dados do heap descartados). Mesmo vale para o copy-ctor.
3. Consequência dupla, ambas observadas:
   - Aritmética errada: `4294967296 + 1 == 0`, `798839224740874 + 625184474251719 == 0`,
     `divmod` devolvendo restos impossíveis (ex.: `10^15 % 141592653589793` → `r = 73785985176780656037`).
   - `Integer::gcd` é um laço `while (!b.is_zero()) { rest = a % b; ... }`: com resto lixo, `b`
     nunca chega a zero (e/ou cresce) ⇒ **loop infinito**.

**Por que trava ANTES do main:** `src/calculus/integ_detail.cpp:1754–1755` define globais de
namespace-scope:

```cpp
const Rational kPiLo{3141592653589793LL, 1000000000000000LL};
const Rational kPiHi{3141592653589794LL, 1000000000000000LL};
```

O normalizador de `Rational(long long, long long)` chama `gcd` durante a inicialização estática
(`__static_initialization_and_destruction` → `Rational::Rational` → `gcd` → `operator%` →
`divmod` → loop). Confirmado por backtrace gdb (attach com `gdb -nx -batch -ex bt -p <pid>`):

```
#0 symmath::Limbs::size() const
#1 sub_magnitude / #2 Integer::operator+ / #4 Integer::divmod / #5 operator%
#6 symmath::gcd / #7 Rational::Rational(Integer const&, ...) / #8 Rational(long long, long long)
#9 __static_initialization_and_destruction_0 / #11 __do_global_ctors
```

Qualquer executável que puxe o TU de `integ_detail.cpp` (diretamente ou transitivamente) morre no
load, antes de `main` — daí zero bytes de stdout mesmo com filtro inexistente. Binários que NÃO
puxam esse TU (nem outros globais com `Rational`/`Integer` de 2 limbs) passam.

## 2. PROVAS (tudo em `tmp/`, nada em src/include/tests foi alterado)

| Artefato | O que prova |
|---|---|
| `tmp/diag_proof.cpp` / `.exe` | Réplica isolada e autossuficiente da classe `Limbs`: mostra `resize(3)`→heap, `trim()`→size 2 **com heap intacto**, e a cópia resultando `[0,0]` em vez de `[1,1]`. Saída: `BUG REPRODUZIDO: copia perdeu os dados do heap`. |
| `tmp/diag_repro.cpp` / `tmp/diag_repro.exe` | Reproduz o hang com a lib real: `gcd(3141592653589793, 1000000000000000)` trava (timeout); é exatamente o par de `kPiLo`. Com o object corrigido (`diag_integer_fixed.o`) imprime `ok -> 1`. |
| `tmp/diag_single.cpp` | Em processo fresco, `4294967296 + 1 → 0` (errado; correto: 4294967297) e `10^15 divmod 141592653589793 → r lixo`. |
| `tmp/diag_fuzz.cpp` / `tmp/diag_fuzz2.cpp` | Fuzz vs `__int128`: **sem correção** ≈ 50 mil falhas de add/sub/div em 200k amostras; **com correção** 0 falhas (`fails add=0 sub=0 mul=0 cmp=0 div=0`). |
| `tmp/diag_integer_fixed.cpp` / `.o` | Cópia PATCHADA de `src/core/integer.cpp` (só em tmp/) usada para validar a correção ponta-a-ponta. |

Bissect por TU (`tmp/diag_bisect.sh`): dos 14 TUs de `symmath_contract_core`, os que travam sozinhos
são `core_failure_matrix`, `core_failure_channels` e `numeric_injection` — os três são os únicos que
puxam símbolos de `calculus/numeric/linalg` e, portanto, o objeto `integ_detail.cpp.o` com os
globais `kPiLo/kPiHi`.

## 3. PROPOSTA DE CORREÇÃO (DESCRITA — não aplicada)

Fazer TODOS os caminhos de transferência despacharem por **propriedade** (`heap_words_`), nunca por
tamanho — exatamente como os move-ctor/assign já fazem:

1. **Copy-ctor** (`src/core/integer.cpp:38–49`): trocar `if (count > kInlineCapacity)` por
   `if (other.heap_words_ != nullptr)`; no ramo heap alocar `new std::uint32_t[count]()` e copiar
   de `other.data()` (que já resolve heap ou inline). O ramo else continua copiando `inline_words_`.
2. **Copy-assign** (`src/core/integer.cpp:62–77`): trocar a condição de criação de `fresh` de
   `count > kInlineCapacity` para `other.heap_words_ != nullptr` (mesma lógica).

Alternativa complementar (opcional, melhora locality e mantém o invariant "size ≤ 2 ⇒ dados inline"):
em `pop_back()`/`trim()`, quando `heap_words_ != nullptr && size() == kInlineCapacity`, realocar os
2 words para o inline e liberar o heap. Mas a troca das duas condições acima **sozinha elimina o
hang e todas as falhas de aritmética** (validado pelo fuzz).

Testes de regressão recomendados após aplicar: pinar `Integer{4294967296} + Integer{1}`,
`gcd(3141592653589793, 10^15)`, e qualquer par cuja soma passe temporariamente de 2 limbs
(ex.: `(2^32)+1`, `(2^49)+(2^49)`).

## 4. MAPA ctest (15 testes, medidos individualmente com timeout de 8–20 s)

| Teste (ctest) | Binário | Estado |
|---|---|---|
| contract_core | symmath_contract_core | **TRAVA** (>10 s, pré-main) |
| math_algebra | symmath_math_algebra | **TRAVA** |
| math_calculus | symmath_math_calculus | **TRAVA** |
| math_ode_advanced | symmath_math_ode_advanced | **TRAVA** |
| math_ode_families | symmath_math_ode_families | **TRAVA** |
| api_tour | symmath_api_tour | **TRAVA** (>8 s) |
| wolfram_recipes | wolfram_recipes | **TRAVA** (>8 s) |
| demo_integral_quadrature | demo_integral_quadrature | **TRAVA** (>20 s) |
| demo_limit_two_routes | demo_limit_two_routes | **TRAVA** (>20 s) |
| demo_ode_adaptive | demo_ode_adaptive | **TRAVA** (>20 s) |
| math_solver | symmath_math_solver | PASS (<1 s) |
| physics_example | physics_throw | PASS |
| embedded_min | embedded_min | PASS |
| quartic_oscillator | quartic_oscillator | PASS |
| demo_solve_verify | demo_solve_verify | PASS |

Padrão: os 10 travados linkam/puxam o TU com globais `Rational` de 2 limbs (`kPiLo/kPiHi` em
`src/calculus/integ_detail.cpp` ou equivalentes); os 5 que passam nem tocam esse caminho. Não há
"lentidão parcial": é tudo-ou-nada por causa do init estático. Dentro de `contract_core`, os TUs
gatilho são `core_failure_matrix_test.cpp`, `core_failure_channels_test.cpp` e
`numeric_injection_test.cpp` (quaisquer deles sozinho já trava o binário).

## Observação sobre evidências anteriores

As sondas anteriores ("gcd/div ok", "cópias ok") testavam apenas valores ≤ 2^31 ou whose somas
cabiam em 2 limbs — estados que ficam INLINE e mascaram o bug. O gatilho exige pelo menos um
operando ≥ 2^32 cujo resultado temporário ocupe ≥ 3 words antes do trim.
## DESFECHO (correção APLICADA a pedido do dono)

Correção aplicada em `src/core/integer.cpp` nos copy-ctor (linhas 38–53) e copy-assign
(linhas 66–82): dispatch agora por `other.heap_words_ != nullptr` (propriedade), como já faziam
os move-ctor/assign. Verificação pós-fix:

- `gcd(3141592653589793, 10^15)` → `1` (antes: loop infinito).
- Fuzz vs `__int128`: `fails add=0 sub=0 mul=0 cmp=0 div=0`.
- `symmath_contract_core filtro_inexistente` imprime "NENHUMA suíte" (rc=2) — init estático saudável.
- `ctest --test-dir build -j8`: **15/15 Passed**, total real 4,73 s (antes: 10 de 15 travavam).
