// Somas e produtos numéricos — FASE 5b. Ver include/symmath/numeric/sum.hpp.
//
// Implementado: Direct sobre intervalos FINITOS com extremos racionais — cada parcela é avaliada na
// trajetória EXATA (num_detail::eval_exact); uma soma finita de valores exatos é EXATA, logo a cota
// sai Rigorous com erro zero e convergence_verified = true (esgotamento da lista É a prova).
// GAP declarado: limites fora de Q (ex.: infinito) pedem Euler–Maclaurin/Wynn/AlternatingSigns, que
// assumem propriedades dos termos; quando a suposição falha o resultado fica ERRADO sem sinalizar
// (lição registrada da Wolfram), então o caminho infinito permanece AUSENTE com aviso
// ConvergenceNotVerified — nunca palpite.
#include "symmath/numeric/sum.hpp"

#include <array>
#include <optional>

#include "internal/poly_canon.hpp"
#include "num_detail.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

const char* sum_method_name(SumMethod method) {
  switch (method) {
    case SumMethod::Auto: return "auto";
    case SumMethod::Direct: return "direct";
    case SumMethod::EulerMaclaurin: return "euler-maclaurin";
    case SumMethod::WynnEpsilon: return "wynn-epsilon";
    case SumMethod::AlternatingSigns: return "alternating-signs";
  }
  return "?";
}

namespace {

using num_detail::eval_exact;

struct Accumulator {
  Rational total;      // identidade aditiva/multiplicativa conforme o operador
  bool complete = true;
};

// Percorre k = first, first+step, ... até last (inclusive). Qualquer parcela não amostrável aborta:
// acumulação parcial não se publica como resultado (ausência honesta no chamador).
Accumulator accumulate(const Expression& term, const Expression& index, const Rational& first,
                       const Rational& last, const Rational& step, Rational identity,
                       bool is_product) {
  Accumulator acc{identity, true};
  for (Rational k = first; ((step.sign() > 0 ? k <= last : k >= last));
       k = canon_rat_add(k, step)) {
    const auto value = eval_exact(term, index, k);
    if (!value) { acc.complete = false; break; }
    acc.total = is_product ? canon_rat_mul(acc.total, *value) : canon_rat_add(acc.total, *value);
  }
  return acc;
}

NSumResult direct_result(const Accumulator& acc) {
  NSumResult result;
  result.value = Approximation{acc.total, Rational(0), BoundKind::Rigorous};
  result.method_used = SumMethod::Direct;
  result.convergence_verified = true;   // esgotamento de intervalo finito É a prova
  result.status = NumericStatus::Converged;
  result.failure = FailureKind::None;
  return result;
}

NSumResult absent_sum() {
  NSumResult result;
  result.warnings.push_back(NumericWarning::ConvergenceNotVerified);
  return result;   // status NotConverged + failure NotSupported por padrão: ausência declarada
}

// Valida a forma estrutural (índice símbolo, step racional != 0). Extremos fora de Q NÃO são erro
// estrutural: viram ausência (método de aceleração de séries ainda não existe nesta fase).
std::optional<std::array<Rational, 3>> finite_operands(const Expression& index,
                                                       const Expression& first_expr,
                                                       const Expression& last_expr,
                                                       const Expression& step_expr) {
  if (index.type() != NodeType::Symbol) reject("nsum/nproduct: índice deve ser símbolo");
  const auto step = step_expr.try_rational();
  if (!step || step->is_zero()) reject("nsum/nproduct: step deve ser racional != 0");
  const auto first = first_expr.try_rational();
  const auto last = last_expr.try_rational();
  if (!first || !last) return std::nullopt;
  return std::array<Rational, 3>{*first, *last, *step};
}

NSumResult finite_accumulation(const Expression& term, const Expression& index,
                               const std::array<Rational, 3>& operands, Rational identity,
                               bool is_product) {
  const Accumulator acc = accumulate(term, index, operands[0], operands[1], operands[2], identity,
                                     is_product);
  return acc.complete ? direct_result(acc) : absent_sum();
}

}  // namespace

NSumResult nsum(const Expression& term, const Expression& index, const Expression& first_expr,
                const Expression& last_expr, const Expression& step_expr, const NSumOptions&) {
  const auto operands = finite_operands(index, first_expr, last_expr, step_expr);
  if (!operands) return absent_sum();   // limites fora de Q: GAP de aceleração declarado
  return finite_accumulation(term, index, *operands, Rational(0), false);
}

NSumResult nproduct(const Expression& factor, const Expression& index, const Expression& first_expr,
                    const Expression& last_expr, const Expression& step_expr, const NSumOptions&) {
  const auto operands = finite_operands(index, first_expr, last_expr, step_expr);
  if (!operands) return absent_sum();
  return finite_accumulation(factor, index, *operands, Rational(1), true);
}

}  // namespace symmath