// Fatos medidos do Gauss ℝ² ([TODO-E6-GAUSS]) — sonda de INVESTIGAÇÃO (não vai para ctest).
// Imprime status/causa/forma das três superfícies relevantes para o adiamento registrado:
//   (a) o witness literal pinado hoje em tests/noint_multidim_test.cpp:120;
//   (b) a forma corretamente sinalizada e^-x^2-y^2 (GT Wolfram = Pi);
//   (c) o produto explicitamente fatorado mul(e^-x^2, e^-y^2);
// mais as PEÇAS que existem (meia-reta [0,+inf) = √π/2) e as que faltam (borda -inf).
#include <symmath/calculus/integrate.hpp>
#include <symmath/core/expression.hpp>
#include <symmath/core/format.hpp>

#include <cstdio>
#include <string>

using namespace symmath;

namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Expression NN(long long v) { return number(v); }

void show(const char* label, const IntegrationResult& r) {
  std::printf("%-34s status=%-22s failure=%d refusal=%-28s value=%s resolved=%d\n", label,
              integration_status_name(r.status), static_cast<int>(r.failure),
              integration_refusal_name(r.refusal), format(r.value).c_str(),
              r.resolved() ? 1 : 0);
}

IteratedRange full_real(const Expression& var) {
  return IteratedRange{var, negative_infinity(), positive_infinity()};
}

}  // namespace

int main() {
  // (a) witness PINADO hoje: add(-1, x^2, -1, y^2) => expoente POSITIVO (diverge em R^2).
  const Expression pinned = exp(add({NN(-1), pow(X(), 2), NN(-1), pow(Y(), 2)}));
  std::printf("witness pinado: %s\n", format(pinned).c_str());
  show("iter[pin, -inf..inf x2]", integrate_iterated(pinned, {full_real(X()), full_real(Y())}));

  // (b) forma corretamente sinalizada: e^{-(x^2+y^2)} (GT Wolfram Integrate = Pi).
  const Expression neg = exp(mul({NN(-1), add({pow(X(), 2), pow(Y(), 2)})}));
  std::printf("gauss negativo: %s\n", format(neg).c_str());
  show("iter[-(x^2+y^2), -inf..inf x2]", integrate_iterated(neg, {full_real(X()), full_real(Y())}));

  // (c) produto fatorado: cada fator depende de UMA variável.
  const Expression factored = mul({exp(mul({NN(-1), pow(X(), 2)})), exp(mul({NN(-1), pow(Y(), 2)}))});
  show("iter[prod(e^-x^2,e^-y^2)]", integrate_iterated(factored, {full_real(X()), full_real(Y())}));

  // Peças EXISTENTES: meio-reta [0,+inf) da gaussiana monica (ja publicada como Closed √π/2).
  show("definite[e^-x^2, 0..+inf)",
       integrate_definite(exp(mul({NN(-1), pow(X(), 2)})), IteratedRange{X(), NN(0), positive_infinity()}));
  // Peças FALTANTES: qualquer borda -inf na definida, mesmo com primitiva elemental existente.
  const Expression arctan_deriv = NN(1) / add({pow(X(), 2), NN(1)});
  show("definite[1/(x^2+1), -inf..0]",
       integrate_definite(arctan_deriv, IteratedRange{X(), negative_infinity(), NN(0)}));
  // Controle: a mesma definida com bordas racionais fecha (prova que o gap é a borda, não a forma).
  show("definite[1/(x^2+1), -1..0]",
       integrate_definite(arctan_deriv, IteratedRange{X(), NN(-1), NN(0)}));
  // Iterada finita (controle de sanidade: faixas racionais funcionam na mesma superficie).
  show("iter[x*y, [0,1]x[0,x]]",
       integrate_iterated(mul({X(), Y()}), {IteratedRange{X(), NN(0), NN(1)}, IteratedRange{Y(), NN(0), X()}}));
  return 0;
}
