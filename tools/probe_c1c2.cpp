// probe_c1c2.cpp — CARACTERIZAÇÃO pré-mudança dos candidatos C1/C2 da missão de tamanho.
// Pina o comportamento ATUAL (valores bit-a-bit, status, failure, avisos, nº de avaliações e
// contagem de alocações) para que qualquer refactor interno tenha de reproduzir EXATAMENTE isto.
// Rodar contra o mesmo libsymmath antes/depois; saída deve ser idêntica byte a byte.
//
// Compilar no WSL: g++ -std=c++17 -I include tools/probe_c1c2.cpp build-wsl/libsymmath.a -o probe_c1c2
#include "symmath/algebra/simplify.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"
#include "symmath/numeric/integrate.hpp"

#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
unsigned long long g_live = 0, g_peak = 0, g_allocs = 0;
bool g_armed = false;
void note(size_t bytes) {
  if (!g_armed) return;
  ++g_allocs;
  g_live += static_cast<long long>(bytes);
  if (static_cast<unsigned long long>(g_live) > g_peak) g_peak = g_live;
}
void unnote(size_t bytes) {
  if (!g_armed || !bytes) return;
  g_live -= static_cast<long long>(bytes);   // g_allocs é cumulativo: nao decresce
}
}  // namespace

void* operator new(size_t sz) { void* p = std::malloc(sz ? sz : 1); note(sz); return p; }
void operator delete(void* p) noexcept { if (p) { unnote(8); std::free(p); } }
void operator delete(void* p, size_t sz) noexcept { if (p) { unnote(sz); std::free(p); } }
void* operator new[](size_t sz) { void* p = std::malloc(sz ? sz : 1); note(sz); return p; }
void operator delete[](void* p) noexcept { if (p) { unnote(8); std::free(p); } }
void operator delete[](void* p, size_t sz) noexcept { if (p) { unnote(sz); std::free(p); } }

using namespace symmath;

Expression X() { return symbol("x"); }
Expression one() { return number(1); }

const char* status_name(NumericStatus s) {
  switch (s) {
    case NumericStatus::Converged: return "Converged";
    case NumericStatus::GoalNotReached: return "GoalNotReached";
    case NumericStatus::EvaluationLimit: return "EvaluationLimit";
    case NumericStatus::RecursionLimit: return "RecursionLimit";
    case NumericStatus::NonIntegrableSingularity: return "NonIntegrableSingularity";
    case NumericStatus::StepTooSmall: return "StepTooSmall";
    case NumericStatus::Diverged: return "Diverged";
    case NumericStatus::NotConverged: return "NotConverged";
  }
  return "?";
}

void dump_n(const char* tag, const NIntegrationResult& r) {
  std::printf("%s | status=%s failure=%d evals=%lld warnings=[", tag, status_name(r.status),
              static_cast<int>(r.failure), r.evaluations);
  for (const auto w : r.warnings) std::printf("%d,", static_cast<int>(w));
  std::printf("] value=");
  if (r.value.trustworthy()) {
    const Rational v = r.value.value;
    const Rational e = r.value.error;
    std::printf("%lld/%lld +- %lld/%lld bound=%d", v.numerator().to_long_long(),
                v.denominator().to_long_long(), e.numerator().to_long_long(),
                e.denominator().to_long_long(), static_cast<int>(r.value.bound));
  } else {
    std::printf("<untrustworthy>");
  }
  std::printf("\n");
}

template <typename Fn>
void measured(const char* tag, Fn fn) {
  (void)fn();  // warm-up fora do contador
  g_armed = true;
  g_live = g_peak = g_allocs = 0;
  fn();
  g_armed = false;
  std::printf("%s | allocs=%llu pico=%llu live_final=%lld\n", tag, g_allocs, g_peak, g_live);
}

int main() {
  std::printf("=== C1: kernel numerico (std::function Sampler) ===\n");
  auto run_case = [](const Expression& f, const IteratedRange& range) {
    return nintegrate(f, {range});
  };

  NIntegrationResult sine = run_case(sin(X()), IteratedRange{X(), number(0), one()});
  dump_n("nint sin [0,1]", sine);
  NIntegrationResult parab = run_case(pow(X(), 3), IteratedRange{X(), number(0), one()});
  dump_n("nint x^3 [0,1]", parab);
  NIntegrationResult pole_edge = run_case(one() / X(), IteratedRange{X(), number(0), one()});
  dump_n("nint 1/x [0,1] (polo borda)", pole_edge);
  NIntegrationResult pole_inner = run_case(one() / pow(X(), 2),
                                           IteratedRange{X(), number(-1), one()});
  dump_n("nint 1/x^2 [-1,1] (polo interior)", pole_inner);
  // INT-10: raiz algebraica em borda nao amostravel (escada de cortes)
  NIntegrationResult root_edge =
      run_case(one() / sqrt(X()), IteratedRange{X(), number(0), one()});
  dump_n("nint 1/sqrt(x) [0,1] (escada INT-10)", root_edge);
  // log em borda: assinatura logaritmica
  NIntegrationResult log_edge = run_case(log(X()), IteratedRange{X(), number(0), one()});
  dump_n("nint log(x) [0,1]", log_edge);
  // precision cap: digits>15 gera aviso, nunca silencio
  NIntegrateOptions capped;
  capped.goals.accuracy_digits = 20;
  NIntegrationResult cap_case = nintegrate(sin(X()),
                                           {IteratedRange{X(), number(0), one()}}, capped);
  dump_n("nint sin precisao pedida 20 (cap 15)", cap_case);
  // black-box: caminho envuelto proprio
  NIntegrationResult black_box = nintegrate_black_box(
      [](const std::vector<Numeric>& point) { return Numeric{std::sin(point[0].value())}; },
      {IteratedRange{X(), number(0), one()}});
  dump_n("nint_bb sin [0,1]", black_box);

  std::printf("=== C1: alocacoes por operacao (hook new/delete) ===\n");
  measured("alloc nint sin", [&] { (void)run_case(sin(X()), IteratedRange{X(), number(0), one()}); });
  measured("alloc nint_bb sin", [&] {
    (void)nintegrate_black_box(
        [](const std::vector<Numeric>& point) { return Numeric{std::sin(point[0].value())}; },
        {IteratedRange{X(), number(0), one()}});
  });

  std::printf("=== C2: regras de identidade (std::function drop) ===\n");
  struct SCase { const char* tag; Expression (*make)(); };
  auto show_s = [](const SCase& c) {
    Expression out = simplify(c.make());
    std::printf("%s | simplified=%s\n", c.tag, format(out).c_str());
  };
  show_s({"simplify x+0", [] { return add({X(), number(0)}); }});
  show_s({"simplify 0+x+0", [] { return add({number(0), X(), number(0)}); }});
  show_s({"simplify x*1", [] { return mul({X(), one()}); }});
  show_s({"simplify x*0", [] { return mul({X(), number(0)}); }});
  show_s({"simplify x^1", [] { return pow(X(), one()); }});
  show_s({"simplify x^0", [] { return pow(X(), number(0)); }});
  show_s({"simplify sin(0)", [] { return sin(number(0)); }});
  show_s({"simplify cos(0)", [] { return cos(number(0)); }});
  show_s({"simplify exp(0)", [] { return exp(number(0)); }});
  show_s({"simplify log(1)", [] { return log(one()); }});

  std::printf("=== C2: alocacoes por simplificacao ===\n");
  measured("alloc simplify x+0", [] { (void)simplify(add({X(), number(0)})); });
  measured("alloc simplify x*1+x*0", [] {
    (void)simplify(mul({X(), one()}));
    (void)simplify(mul({X(), number(0)}));
  });

  std::printf("=== C4 (referencia): saida simbolica integrate 1/(x^2-1) ===\n");
  IntegrationResult rat = integrate(one() / (pow(X(), 2) - one()), X());
  std::printf("status=%d resolved=%d value=%s\n", static_cast<int>(rat.status),
              rat.resolved() ? 1 : 0, rat.resolved() ? format(rat.value).c_str() : "<ausente>");
  return 0;
}