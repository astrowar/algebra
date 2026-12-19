# Precisão da máquina como parâmetro de configuração

Missão do dono: *"precisa de um parametro de configuracao para a precisao numerica da maquina"*.
Hoje a precisão do mundo aproximado (double IEEE754 binary64) estava ASSUMIDA implicitamente em
vários pontos; agora existe um PONTO ÚNICO consultável e configurável —
`include/symmath/core/machine_precision.hpp` + `src/core/machine_precision.cpp` — pensado para o
alvo embarcado ESP32 (que pode declarar binary32/FPU diverso).

**Lei da casa preservada**: esta config governa APENAS as fronteiras do mundo aproximado. O mundo
EXATO (racionais arbitrários, `interval.hpp`, `AlgebraicNumber`/bisseção F4, `equals` estrutural)
continua sem epsilon — promotion exato→aproximado continua não existindo (ausência nomeada).

## 1. A config (API pública mínima)

```cpp
#include "symmath/core/machine_precision.hpp"

struct MachinePrecision {
  unsigned    mantissa_bits;   // bits significativos (binary64 = 53, binary32 = 24)
  unsigned    exponent_bits;   // campo expoente IEEE (binary64 = 11, binary32 = 8)
  std::size_t decimal_digits;  // dígitos decimais distinguíveis (binary64 = 16, binary32 = 7)
  double      eps;             // ulp em 1.0 (DBL_EPSILON / FLT_EPSILON)
};

// MEDIR o host real (default do processo): numeric_limits<double>, nenhum literal solto.
MachinePrecision machine_precision_measure_binary64();
// DECLARAR um formato IEEE (embedder: alvo embarcado). eps = ldexp(1, 1−mantissa) EXATO;
// decimal_digits = floor((bits−1)·log10 2)+1 derivado (53→16, 24→7, 32→10).
MachinePrecision machine_precision_from_ieee(unsigned mantissa_bits, unsigned exponent_bits);

// Config global única. SEM lock (contrato single-thread 902a475): set_machine_precision é
// INICIALIZAÇÃO-BEFORE-USE; reconfiguração EM RUNTIME é responsabilidade do embedder (readers
// pagam só uma leitura de struct trivial — relevante para o alvo embarcado).
const MachinePrecision& machine_precision();
void set_machine_precision(MachinePrecision precision);

// Consultas DERIVADAS por subsistema (recalculadas da config corrente):
double       machine_eps();               // == machine_precision().eps
std::size_t  machine_decimal_digits();
long long    machine_working_digits();    // floor((bits−1)·log10 2): binary64 → 15
double       machine_default_tolerance(); // pow10(−(digits−4)): binary64 → 1e-12 EXATO
double       machine_power_of_ten(long long exponent);  // tabela de literais (sem pow() runtime)
```

Configuração típica do embedder (uma vez, antes do primeiro uso numérico):

```cpp
symmath::set_machine_precision(symmath::machine_precision_from_ieee(24, 8));  // FPU binary32
```

## 2. Pontos plumbed (antes → depois, por arquivo)

Os defaults REPRODUZEM os literais históricos bit-a-bit — a tabela de potências de dez usa
literais compilados (`machine_power_of_ten`) porque `pow()` em runtime pode diferir 1 ulp e
quebrar a equivalência com goldens existentes. Pin de equivalência: `tests/machine_precision_test.cpp`.

| Arquivo | Antes (hardcoded) | Depois (derivado da config) | Default reproduz |
|---|---|---|---|
| `include/symmath/core/numeric_value.hpp` | `approximately_equal/compare(tolerance = 1e-12)` | default arg → `machine_default_tolerance()` | `1e-12` |
| `include/symmath/core/numeric_facade.hpp` | `RationalRecognition{representative, achieved_error}` | + proveniência `machine_mantissa_bits`, `machine_resolution_floor` | aceite idêntico |
| `src/core/numeric_core.cpp` `recognize_rational` | teto `\|v\| ≥ 1e15` | `≥ machine_power_of_ten(machine_working_digits())` | `1e15` |
| 〃 (ciclo de convergentes) | corte `remainder > 1e-16` | `> machine_power_of_ten(-machine_decimal_digits())` | `1e-16` |
| 〃 (NOVO portão de coerência) | — | tolerância pedida `< machine_eps()` ⇒ AUSÊNCIA nomeada com piso reportado | no-op (1e-12 ≫ eps) |
| 〃 (aceite) | — | witness rotula `machine_mantissa_bits` da config | `53` |
| `src/numeric/integrate.cpp` | `QuadKernel::tol_total = 1e-12` | `machine_default_tolerance()` | `1e-12` |
| 〃 (piso de ruído BUG-18) | `8.0·numeric_limits<double>::epsilon()·…` | `8.0·machine_eps()·…` | mesmo valor medido |
| 〃 `effective_digits`/`precision_capped` | caps `15` ("ilha double") | cap `machine_working_digits()` | `15` |
| `src/numeric/num_detail.cpp` `rational_of_double` | magnitude `≥ 1e12`; cap `digits > 15` | `≥ pow10(working−3)`; cap `working_digits()` | `1e12`/`15` |
| `src/numeric/ode.cpp` `node_digits`, `WalkState::digits` | caps/inicial `15` | `machine_working_digits()` | `15` |
| `src/numeric/optimize.cpp` `value_digits` | cap `15` | `machine_working_digits()` | `15` |
| 〃 `resolution_floor()` | `decimal_unit(7)` | `decimal_unit(machine_working_digits()/2)` | `1e-7` |
| `src/numeric/roots.cpp` `effective_digits` | cap `15` | `machine_working_digits()` | `15` |

### Regras de derivação

* **eps** — declarado pelo formato (ou medido do host via `numeric_limits`); nunca recalibrado.
* **decimal_digits** — `floor((mantissa−1)·log10 2)+1`: quantos dígitos decimais a mantissa
  distingue (53→16, 24→7). Governa cortes de fração contínua (`1e-16` → `1e-7` em binary32).
* **working_digits** — `floor((mantissa−1)·log10 2)`: dígitos GARANTIDOS ao publicar (53→15,
  24→6). É o antigo teto "ilha double" dos módulos numeric; pedir dígitos acima dele gera o aviso
  `GoalAboveWorkingPrecision` já existente, agora contra a config real.
* **default_tolerance** — banda de guarda de 4 dígitos ABAIXO da resolução:
  `pow10(−(decimal_digits−4))` (binary64 → `1e-12`; binary32 → `1e-3`). Bandas maiores que a
  resolução não são certificáveis — quem precisa mais estrito passa tolerância EXPLÍCITA acima de
  `machine_eps()`.
* **resolution_floor** — metade dos working_digits: a busca navega mais grosso que o dígito publicado.

### Semântica honesta (binary32 simulada)

Se a config declara binary32, tolerâncias sobem PROPORCIONALMENTE e os recognizers **recusam com
justificativa nomeada** o que binary64 aceitava: pedir `1e-12` numa máquina de resolução `~1.19e-7`
é pedir certificação abaixo do ulp — sai ausência com `machine_resolution_floor` reportado, jamais
um representante fingindo precisão. Acceptances carregam `achieved_error` E a mantissa usada
(`machine_mantissa_bits`), permitindo ao chamador rotular o witness contra o eps efetivo.

## 3. Probe de impacto (ESP32-simulado, só números)

Sonda: `evidence/machine_precision_probe.cpp` (compilar: `g++ -std=c++23 -O2 -Iinclude
evidence/machine_precision_probe.cpp build/libsymmath.a -o evidence/mp_probe.exe`). Saída REAL medida:

```
== mundo MEDIDO do host (default da lib) ==
binary64 medido        mantissa=53  expoente=11  decimal_digits=16  eps=2.220446e-16
  derivados: working_digits=15  default_tolerance=1.000e-12  pow10(-digits)=1.000e-16
  1/3 @ 1e-12 (pin histórico)           ACEITO  rep=1/3 err=0.000e+00 mantissa=53
  pi(double) @ 2e-3, den<=100            ACEITO  rep=355/113 err=2.668e-07 mantissa=53
  pi(double) @ 1e-15, den<=100           RECUSADO (nenhum representante na tolerância)
  compare(0.1+0.2, 0.3) sem argumento = 0 (default tolerado)

== ALVO EMBARCADO SIMULADO: binary32 declarado via from_ieee(24, 8) ==
binary32 simulada      mantissa=24  expoente= 8  decimal_digits= 7  eps=1.192093e-07
  derivados: working_digits=6  default_tolerance=1.000e-03  pow10(-digits)=1.000e-07
  1/3 @ 1e-12 (aceito em binary64)       RECUSADO (abaixo da resolução 1.192e-07)
  1/3 @ 1e-6 (coerente com ~7 dígitos)  ACEITO  rep=1/3 err=0.000e+00 mantissa=24
  pi(double) @ 1e-15 (era recusa apertada) RECUSADO (abaixo da resolução 1.192e-07)
  compare(1.0, 1.0+1e-4) sem argumento = 0 (tolerância subiu proporcionalmente)

restaurado: eps=2.220446e-16 (bate com numeric_limits<double>: sim)
```

Leitura embarcada: no binary32 declarado, todo dígito além do ~7º deixa de ser publicável — os
caps de `find_root/n_integrate/n_sum/optimize/dsolve` passam a avisar (`GoalAboveWorkingPrecision`)
já em 6 dígitos, e recognizers/herdados `1e-12` viram recusas nomeadas em vez de aceitações mudas.

## 4. Desvios documentados (ajuste à arquitetura real)

* **Mundo EXATO intocado** — `AlgebraicNumber`/`algebraic_compare` (F4) refinam por bisseção EXATA
  em Q "sem epsilon, sem palpite" (documentado no próprio header), e `interval.hpp` decide relações
  em Q fechado. Não há tolerância floating-point ali para plumbar; forçar a config de máquina em
  comparação exata violaria a lei exato≠aproximado. Nada a fazer — registrado como decisão.
* **EDGE_LEVEL_TOL (1e-9) / EDGE_CERT_TRIGGER (1e-6)** em `integrate.cpp` permanecem literais:
  são calibração de custo/ruído do pipeline Simpson do mundo de referência, não limiares de
  correção; derivação proporcional para binary32 exigiria recalibração de port (comentário no
  código aponta cá).
* **Amostragem segue double do host** — a config declara a máquina-alvo; até a lib portar de fato,
  o cálculo roda nas doubles do host e os tetos/limites usam a config como política de publicação.
  No binário embarcado real (float nativo), `machine_precision_measure_*` passa a medir o host.
* **Conexão numv(pi)/numv(e)** (evidence/repl_expand_progress.md item 4): FECHADA pela missão
  [TRANSCENDENTES] (passo 3 do roadmap): a digitação consulta ESTA config — política de dígitos
  (`decimal_digits`), guarda da referência e teto de publicação (`working_digits`) — nunca constantes
  soltas (src/numeric/transcendent.cpp). O gate `<transcendent_not_digitized>` permanece SOMENTE
  para formas COMPOSTAS com pi/e ([ADIADO], docs/transcendentes_digitados.md §4); pi/e brutos
  publicam `[aproximado] <machine-approximation>` rotulados.

## 5. Verificação

* RED-first: `58eae84` (pin falha em compilação — API inexistente); GREEN: plumbing completo.
* ctest raiz: **18/18** (17 históricos verdes inalterados + `machine_precision` novo).
* Guard `tools/check_internal_strings.sh`: verde (zero `std::string` novo em src/include).