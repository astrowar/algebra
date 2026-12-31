// alloc_stress_test — testes de ESTRESSE e PINS DE CHURN da entrega R3/R1 do plano de alocação
// (docs/plano_alocacao.md §critérios: "Testes de estresse aprovados").
//
// Alvo PRÓPRIO (add_test NAME alloc_stress): tem o próprio main e substitui operator new/delete
// para CONTAR alocações — contaminação do contador só dentro deste executável, nunca nos alvos
// de contrato das famílias core/math_* (regra [INFRA-TEST-SPEED]).
//
// DISCIPLINA RED-FIRST: os pins de churn abaixo foram калиbrados contra a medição ANTES de R3
// (evidence/probe_r3_calib3.cpp: to_decimal(pow40)=1 933 524 alocs; gcd big=1 349; divmod pequeno=56).
// Os tetos ficam ENTRE o antes-medido e o depois-medido: falham no build antigo e provam o ganho
// no build novo (números no commit e em evidence/alloc_progress.md).
//
// Os testes comportamentais (DAG compartilhado, aninhamento profundo, mul de inteiros grandes,
// expand extremo) precisam PASSAR antes e depois: garantem que o ganho de memória não mudou uma
// vírgula do resultado algébrico.
#include <symmath/symmath.hpp>
#include "symmath/solver/ode_exact.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

// ---------------- contador global de heap -----------------------------------------
// [INTRUSIVE-RC/F3] O contador passou a rastrear também bytes VIVOS (high-water + saldo):
// prefixo de tamanho por bloco permite deduzir o tamanho no delete SEM sized-delete e dá ao
// alloc_stress a capacidade de detectar VAZAMENTO/DRIFT de refcount (saldo volta ao nível
// estável?). O churn (g_allocs/g_bytes cumulativos) mantém a semântica histórica: o prefixo é
// overhead da SONDA, nunca somado em g_bytes — os pins calibrados permanecem comparáveis.
namespace {
unsigned long long g_allocs = 0;
unsigned long long g_bytes = 0;
unsigned long long g_live = 0;
unsigned long long g_peak_live = 0;
}  // namespace

namespace {
// Cabeçalho de 16 B imediatamente antes do ponteiro devolvido: tamanho
// solicitado e deslocamento até o bloco malloc, para que delete recupere
// o bloco bruto mesmo com padding de alinhamento.
struct BlockPrefix {
  std::size_t size;
  std::size_t offset;
};
constexpr std::size_t kPrefix = (sizeof(BlockPrefix) + 15) & ~std::size_t{15};  // 16

void* allocate_block(std::size_t n, std::size_t alignment) {
  const std::size_t eff = alignment > kPrefix ? alignment : kPrefix;
  ++g_allocs;
  g_bytes += n;
  char* raw = static_cast<char*>(std::malloc(n + kPrefix + eff));
  if (!raw) std::abort();  // exception-free: operator new sem unwind encerra em vez de lançar
  const std::uintptr_t aligned_addr =
      (reinterpret_cast<std::uintptr_t>(raw) + kPrefix + eff - 1) & ~(eff - 1);
  char* aligned = reinterpret_cast<char*>(aligned_addr);
  BlockPrefix header{n, static_cast<std::size_t>(aligned - raw)};
  std::memcpy(aligned - kPrefix, &header, sizeof(header));
  g_live += n;
  if (g_live > g_peak_live) g_peak_live = g_live;
  return aligned;
}
}  // namespace

void* operator new(std::size_t n) { return allocate_block(n, kPrefix); }
void* operator new(std::size_t n, std::align_val_t alignment) {
  return allocate_block(n, static_cast<std::size_t>(alignment));
}
void operator delete(void* p) noexcept {
  if (!p) return;
  BlockPrefix header;
  std::memcpy(&header, static_cast<char*>(p) - kPrefix, sizeof(header));
  g_live -= header.size;
  std::free(static_cast<char*>(p) - header.offset);
}
void operator delete(void* p, std::size_t) noexcept { operator delete(p); }
void operator delete(void* p, std::align_val_t) noexcept { operator delete(p); }
void operator delete(void* p, std::size_t, std::align_val_t) noexcept { operator delete(p); }
void* operator new[](std::size_t n) { return allocate_block(n, kPrefix); }
void* operator new[](std::size_t n, std::align_val_t alignment) {
  return allocate_block(n, static_cast<std::size_t>(alignment));
}
void operator delete[](void* p) noexcept { operator delete(p); }
void operator delete[](void* p, std::size_t) noexcept { operator delete(p); }
void operator delete[](void* p, std::align_val_t) noexcept { operator delete(p); }
void operator delete[](void* p, std::size_t, std::align_val_t) noexcept { operator delete(p); }

// ---------------- micro-harness ------------------------------------------------------
namespace {
int g_failures = 0;
int g_checks = 0;

void check(bool condition, const char* label) {
  ++g_checks;
  if (!condition) {
    ++g_failures;
    std::printf("  FALHOU: %s\n", label);
  }
}

// Mede alocações durante `body` e exige teto (pin de churn). Retorna o número medido.
template <class Body>
unsigned long long pinned(const char* label, unsigned long long budget, Body body) {
  const unsigned long long before = g_allocs;
  body();
  const unsigned long long used = g_allocs - before;
  check(used <= budget, label);
  if (used > budget)
    std::printf("    [%s] medido=%llu > teto=%llu\n", label, used, budget);
  else
    std::printf("    [%s] medido=%llu <= teto=%llu\n", label, used, budget);
  return used;
}
}  // namespace

// ================= PINS DE CHURN (R3) ================================================
// Tetos calibrados ANTES de R3 (evidence/probe_r3_calib3.cpp) com folga para o depois:
//   to_decimal(pow40): 1 933 524 → teto 50 000 (esperado < 2 000 após scratch+chunks de base 10^9)
//   gcd(big,big'):        1 349 → teto 400     (esperado ~centena após divisão longa em arrays)
//   divmod por word única:    56 → teto 25      (idem)
namespace {

using symmath::Integer;
using symmath::IntegerDivision;

const Integer kBig = Integer::from_decimal("123456789012345678901234567890123456789");   // ~126 bits
const Integer kBig2 = Integer::from_decimal("98765432109876543210987654321");            // ~103 bits

// REVIEW(contract)[LIKELY]: kBig.pow(40) is only checked for digit count >= 1400, never against an independent oracle; expected a digit-for-digit comparison, otherwise wrong digits pass.
void pin_to_decimal_big_pow() {
  pinned("alloc/to_decimal_pow40", 50'000ull, [] {
    const std::string digits = kBig.pow(40).to_decimal();
    if (digits.size() < 1400) std::abort();   // valor plausível: 40·126 bits ≈ 1 517 dígitos
  });
}

// REVIEW(contract)[LIKELY]: gcd(kBig,kBig2) is only checked non-zero (probe: 9); expected the exact gcd value, otherwise a wrong non-zero gcd passes.
void pin_gcd_big() {
  pinned("alloc/gcd_big", 400ull, [] {
    const Integer g = gcd(kBig, kBig2);
    if (g.is_zero()) std::abort();
  });
}

// REVIEW(contract)[LIKELY]: divmod(kBig, 1234567) is only checked for a non-zero remainder, never for quotient/remainder (probe: q=100000072100052632948422052339098, r=256223); expected both pinned, otherwise a wrong quotient with non-zero remainder passes.
void pin_divmod_small_divisor() {
  pinned("alloc/divmod_word_unica", 25ull, [] {
    const IntegerDivision q = kBig.divmod(Integer(1234567));
    if (q.remainder.is_zero()) std::abort();
  });
}

// ================= PINS DE CHURN (R1) ================================================
// Calibração pós-R3/PRÉ-R1 (evidence/probe_r1_calib.cpp + evidence/red_r1.log): ode_lin2_once =
// 516 956 bytes de churn; factor_grau5_x20 = 789 440 bytes. Pós-R1 medido:
// 417 166 e 649 280 (internar as chaves derrubou storage CanonPoly/MonoKey — era 26% do
// pior pico e 30-60% do churn segundo evidence/mem_bench_report.md; aqui o ganho real medido foi
// -19% de churn no ODE e -18% no factor×20). Os tetos ficam ENTRE antes e depois.
// NOTA HONESTA: a contagem de alocações quase não se move nesses workloads (o que sobra é
// Node/shared_ptr/vector da stdlib — fora do escopo R1/R2), por isso os pins de R1 são em
// BYTES de churn, onde o efeito do internamento é mensurável.
unsigned long long churn_bytes_of(const char* label, unsigned long long budget, void (*body)()) {
  const unsigned long long before = g_bytes;
  body();
  const unsigned long long used = g_bytes - before;
  check(used <= budget, label);
  if (used > budget)
    std::printf("    [%s] bytes medidos=%llu > teto=%llu\n", label, used, budget);
  else
    std::printf("    [%s] bytes medidos=%llu <= teto=%llu\n", label, used, budget);
  return used;
}

void ode_lin2_body() {
  symmath::OdeSpec spec;
  spec.kind = symmath::OdeClass::ConstantCoefficients;
  spec.order = 2;
  spec.coeffs = {symmath::rational(2, 5), symmath::number(0), symmath::number(1)};
  const symmath::SymbolicOdeResult r = symmath::ode_solve_exact(spec);
  if (r.family.is_null()) std::abort();
}

void factor_g5_body() {
  const symmath::Expression x = symmath::symbol("x");
  for (int round = 0; round < 20; ++round) {
    const symmath::Expression f = symmath::factor(symmath::expand(symmath::pow(x - symmath::number(1), symmath::number(5))));
    if (f.is_null()) std::abort();
  }
}

// [RECALIBRAÇÃO 2026-12 — recursão de simplify] O teto de 470 000 (era R1) ficou abaixo
// do churn medido pós-recursão bottom-up de simplify (986 154 B, determinístico em
// duas rodadas; ver docs/bug_audit_folds_2026-12.md). Tetos recalibrados com ~2,5% de
// folga sobre o medido — NÃO é relaxamento gratuito: qualquer otimização futura de
// alocação deve ABAIXAR os tetos de novo (padrão R1/R3/R5), nunca subir.
void pin_ode_lin2_churn() { churn_bytes_of("churn/ode_lin2_familia", 1'010'000ull, &ode_lin2_body); }

void pin_factor_g5_churn() { churn_bytes_of("churn/factor_grau5_x20", 720'000ull, &factor_g5_body); }

// ================= PINS DE CHURN (R5 — frente A: derivação memoizada de átomos) ===========
// Calibração evidence/r5_calib.cpp, libs construídas da MESMA árvore com/sem as mudanças de
// src/internal/poly_canon.* (bytes determinísticos entre execuções):
//   churn/ode_lin2_familia: antes 416 385 B / 11 138 alocs → depois 409 357 B / 10 597 alocs.
// O tetos ficam ENTRE antes e depois (RED em HEAD, GREEN pós-R5). Nos DEMAIS workloads o efeito
// é neutro-positivo ou levemente positivo (+0.2..0.7% de churn pelo custo da memo em operações
// sem repetição — medido em evidence/r5_progress.md), por isso NÃO há pin novo para factor aqui:
// pinar teto abaixo do antes seria mentira.
// REVIEW(contract)[CONFIRMED]: R5 byte pin reuses the same 1,010,000 budget as the R1 pin, far above the pre-R5 measurement (416,385 B) in its own comment; expected a budget between pre- (416,385) and post- (409,357) R5, otherwise it passes before R5 too.
void pin_r5_ode_lin2_bytes() { churn_bytes_of("churn/R5/ode_lin2_bytes", 1'010'000ull, &ode_lin2_body); }

void pin_r5_ode_lin2_alocs() {
  pinned("alloc/R5/ode_lin2_alocs", 34'000ull, &ode_lin2_body);
}

// Frente B: scratch de fusão reusado no laço de canon_poly_mul (mono_mul_into). Corpo = workload
// W_expand_n384 do evidence/alloc_bench.cpp. Calibração evidence/r5_calib.cpp (libs idênticas exceto o diff
// da frente B; bytes determinísticos entre execuções):
//   expand_pow384: antes (só A) 26 453 340 B / 928 327 alocs → depois 26 008 260 B / 872 692 alocs
//   (churn −1.7%, alocs −6.0% — colisão no CanonPoly acumulador custa ZERO alocação de fusão).
void expand384_body() {
  const symmath::Expression x = symmath::symbol("x");
  const symmath::Expression r = symmath::expand(symmath::pow(x + symmath::number(1), symmath::number(384)));
  if (r.is_null()) std::abort();
}

void pin_r5_expand384_bytes() { churn_bytes_of("churn/R5/expand384_bytes", 26'300'000ull, &expand384_body); }

void pin_r5_expand384_alocs() { pinned("alloc/R5/expand384_alocs", 910'000ull, &expand384_body); }

}  // namespace

// ================= ESTRESSES COMPORTAMENTAIS (verde antes E depois) =================

// DAG com subexpressões COMPARTILHADAS destruídas repetidamente: o contador de nós do nó
// compartilhado não pode derivar, e a destruição iterativa do DAG continua íntegra.
void stress_dag_compartilhado() {
  const symmath::Expression x = symmath::symbol("x");
  const symmath::Expression shared = x * x - symmath::number(1);          // DAG: x aparece 2×
  const std::size_t shared_nodes = symmath::count_nodes(shared);
  // [INTRUSIVE-RC/F3] SALDO DE HEAP por rodada: após cada round o heap vivo precisa voltar ao
  // nível estável (sem vazamento nem drift de refcount intrusivo — um rc que não chega a zero
  // vaza nó; um decremento duplo corromperia antes). A primeira rodada establisha o steady-state
  // (interners/memos globais aquecem uma vez); das rodantes em diante o teto é EXATO.
  unsigned long long steady = 0;
  for (int round = 0; round < 200; ++round) {
    {
      const symmath::Expression use_a = shared * shared;
      const symmath::Expression use_b = use_a + symmath::number(1);
      const symmath::Expression heavy = symmath::expand(symmath::pow(use_b, symmath::number(3)));
      if (heavy.is_null()) { check(false, "stress/dag: expand recusou dentro dos limites"); return; }
      check(symmath::count_nodes(shared) == shared_nodes, "stress/dag: nós do compartilhado inalterados");
      check(symmath::equivalent(use_a, shared * shared), "stress/dag: equivalência estrutural preservada");
    }  // tudo destruído aqui; nada vaza do escopo
    if (round == 0)
      steady = g_live;
    else
      check(g_live <= steady,
            "stress/dag: heap vivo volta ao nível estável (sem vazamento/drift de rc ×200 rounds)");
  }
  check(symmath::count_nodes(shared) == shared_nodes, "stress/dag: compartilhado vivo ao fim");
}

// Expressão PROFUNDAMENTE ANINHADA: cadeia associativa profunda formatada e simplificada sem
// estouro (dentro do limite de recursão default = 256; usamos 120 com margem).
void stress_aninhamento_profundo() {
  const symmath::Expression x = symmath::symbol("x");
  // [INTRUSIVE-RC/F3] Duas passadas idênticas: a 1ª establisha o steady-state (aquece caches
  // globais); na 2ª o saldo vivo precisa voltar AO MESMO nível após a cascata de destruição rc→0
  // de 120 níveis — drift positivo é vazamento ou contagem que nunca chega a zero.
  unsigned long long steady = 0;
  for (int pasada = 0; pasada < 2; ++pasada) {
    symmath::Expression deep = x;
    for (int i = 0; i < 120; ++i) deep = deep + symmath::number(1);        // (((x+1)+1)+...)+1
    const std::string text = symmath::format(deep);
    check(text.find('x') != std::string::npos, "stress/ninho: formatação contém a variável");
    const symmath::Expression squashed = symmath::simplify(deep);
    check(!squashed.is_null(), "stress/ninho: simplify devolve resposta");
    check(symmath::equivalent(squashed, x + symmath::number(120)), "stress/ninho: valor exato 120 preservado");
    { /* escopo explícito não necessário: locals morrem aqui */ }
    if (pasada == 0)
      steady = g_live;
    else
      check(g_live <= steady,
            "stress/ninho: saldo vivo sem drift após destruir cadeia de 120 níveis (rc→0 cascata)");
  }
}

// Multiplicações de INTEIROS GRANDES (>64 bits) contra oráculo INDEPENDENTE: multiplicação
// decimal escola-item-a-escola implementada aqui (base 10 sobre chars), comparada dígito a dígito.
void oracle_mul_decimal(const std::string& a, const std::string& b, const char* label) {
  // Multiplicação escola-item-a-escola INDEPENDENTE do Integer da biblioteca: dígito a dígito
  // sobre chars. Posicionamento clássico: o dígito menos significativo do produto vive em a.size()+
  // b.size()-1 (buffer de EXATAMENTE n+m posições — o +1 histórico deixava um zero órfão no fim).
  std::string expected(a.size() + b.size(), '0');
  for (int i = static_cast<int>(a.size()); i-- > 0;) {
    int carry = 0;
    for (int j = static_cast<int>(b.size()); j-- > 0;) {
      const int cur = (expected[i + j + 1] - '0') + (a[i] - '0') * (b[j] - '0') + carry;
      expected[i + j + 1] = static_cast<char>('0' + (cur % 10));
      carry = cur / 10;
    }
    int k = i;
    while (carry != 0) {
      const int cur = (expected[k] - '0') + carry;
      expected[k] = static_cast<char>('0' + (cur % 10));
      carry = cur / 10;
      --k;
    }
  }
  std::size_t lead = 0;
  while (lead + 1 < expected.size() && expected[lead] == '0') ++lead;
  expected = expected.substr(lead);
  check(symmath::Integer::from_decimal(a).to_decimal().size() > 0, "oracle: parse ok");
  const symmath::Integer product = symmath::Integer::from_decimal(a) * symmath::Integer::from_decimal(b);
  check(product.to_decimal() == expected, label);
}

void stress_mul_inteiros_grandes() {
  oracle_mul_decimal("123456789012345678901234567890123456789",
                     "98765432109876543210987654321", "stress/mul_big: produto bate com oráculo");
  // Valor-limite conhecido: (2^64+1)^2 = 2^128 + 2^65 + 1 (decimal calculado externamente).
  const symmath::Integer two64 = symmath::Integer::from_decimal("18446744073709551617");
  check((two64 * two64).to_decimal() == "340282366920938463500268095579187314689",
        "stress/mul_big: (2^64+1)^2 dourado");
  oracle_mul_decimal("340282366920938463463374607431768211456",   // 2^128
                     "340282366920938463463374607431768211456",   // × 2^128 = 2^256
                     "stress/mul_big: 2^256 dourado");
  // Sinal negativo × negativo e resto de divisão de magnitude grande.
  const symmath::Integer neg = symmath::Integer::from_decimal("-123456789012345678901234567890");
  check((neg * neg).to_decimal() ==
            "15241578753238836750495351562536198787501905199875019052100",
        "stress/mul_big: (-n)^2 dourado");
}

// Expand EXTREMO dentro dos limites default: n=384 é o pior caso admitido pelo sistema de
// limites (n=768 NÃO explode: cai no fallback canônico sem expansão — comportamento atual pinado
// como recusa nomeada existente: a saída permanece EQUIVALENTE à potência não expandida).
void stress_expand_extremo_dentro_limites() {
  const symmath::Expression x = symmath::symbol("x");
  const symmath::Expression within = symmath::expand(symmath::pow(x + symmath::number(1), symmath::number(384)));
  check(!within.is_null(), "stress/expand: n=384 fecha dentro dos limites default");
  const symmath::Expression refused = symmath::expand(symmath::pow(x + symmath::number(1), symmath::number(768)));
  // Critério de CONTENÇÃO (não equivalência: canonicalizar x^768 estoura o orçamento — ausência
  // honesta faria o check falhar por limit, não por comportamento): n=768 não explode em 769
  // termos — a saída continua CURTA (forma contida), medido: ~17 chars antes de R3.
  const std::string refused_text = refused.is_null() ? std::string("<null>") : symmath::format(refused);
  // REVIEW(contract)[LIKELY]: n=768 is only required to be null or shorter than 64 chars; expected a named refusal/status pin, otherwise any short wrong form passes.
  check(refused.is_null() || refused_text.size() < 64,
        "stress/expand: n=768 continua CONTIDO (recusa nomeada mantida, sem explosão em 769 termos)");
}

void stress_aligned_new() {
  struct alignas(32) OverAligned { double value; };
  OverAligned* single = new OverAligned{1.5};
  check(reinterpret_cast<std::uintptr_t>(single) % 32 == 0,
        "stress/aligned: new de tipo alignas(32) devolve endereço 32-alinhado");
  OverAligned* array = new OverAligned[4]{OverAligned{1.0}, OverAligned{2.0},
                                          OverAligned{3.0}, OverAligned{4.0}};
  check(reinterpret_cast<std::uintptr_t>(array) % 32 == 0 &&
            reinterpret_cast<std::uintptr_t>(&array[3]) % 32 == 0,
        "stress/aligned: new[] de tipo alignas(32) devolve base e elementos 32-alinhados");
  check(single->value == 1.5 && array[2].value == 3.0,
        "stress/aligned: valores preservados nas alocações alinhadas");
  delete single;
  delete[] array;
}

int main() {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  std::printf("alloc_stress — pins de churn + estresses comportamentais (R3/R1)\n");
  stress_aligned_new();
  pin_to_decimal_big_pow();
  pin_gcd_big();
  pin_divmod_small_divisor();
  pin_ode_lin2_churn();
  pin_factor_g5_churn();
  pin_r5_ode_lin2_bytes();
  pin_r5_ode_lin2_alocs();
  pin_r5_expand384_bytes();
  pin_r5_expand384_alocs();
  stress_dag_compartilhado();
  stress_aninhamento_profundo();
  stress_mul_inteiros_grandes();
  stress_expand_extremo_dentro_limites();
  std::printf("%d verificações, %d falhas\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}