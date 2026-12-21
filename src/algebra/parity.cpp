// Paridade — implementacao. Ver include/symmath/algebra/parity.hpp para as decisoes de design.
#include "symmath/algebra/parity.hpp"

#include <optional>
#include <utility>
#include <vector>

#include "symmath/algebra/expand.hpp"
#include "internal/ast_args.hpp"
#include "symmath/algebra/rational.hpp"   // together(): recolhe somas em num/den único
#include "symmath/algebra/structural.hpp" // substitute(): f(−x) nasce da MESMA face pública
#include "symmath/core/equivalence.hpp"

namespace symmath {

namespace {

// −x como substituto canônico: a negação do núcleo é produto por −1 (não existe nó Neg;
// medido em probes evidence/sprint1_probe*.cpp antes de codar).
Expression negated(const Expression& variable) {
  return make_mul({number(-1), variable});
}

// Decomposição num/den de uma forma JÁ normalizada (together+expand): percorre a cadeia Mul e
// separa fatores de expoente inteiro negativo (denominador) do restante (numerador). Add/Pow/
// símbolo/racional são numerador puro. Falha (nullopt) quando um Add mistura termos com e sem
// denominador — together() deveria ter recolhido; se não recolheu, ausência honesta.
bool decompose_fraction(const Expression& normalized, Expression* numerator, Expression* denominator) {
  if (normalized.is_null()) return false;
  std::vector<Expression> num_factors;
  std::vector<Expression> den_factors;
  const bool is_mul = normalized.type() == NodeType::Mul;
  const std::size_t factor_count = is_mul ? ast_arg_count(normalized) : 1;
  for (std::size_t factor_index = 0; factor_index < factor_count; ++factor_index) {
    const Expression factor = is_mul ? ast_arg_at(normalized, factor_index) : normalized;
    bool sent_to_denominator = false;
    if (factor.type() == NodeType::Pow && ast_arg_count(factor) == 2u) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() < 0) {
        // expoente inteiro negativo ⇒ fator vai para o denominador com expoente trocado:
        // base^k (k<0) contribui base^(-k) ao denominador. Oexpoente trocado nasce como
        // INTEIRO LITERAL (number(-k)): pow com expoente não-racional cairia em átomo opaco
        // no poly_canon e mataria a prova do produto cruzado (medido no pin RED da F2).
        const long long flipped = -exponent->numerator().to_long_long();
        den_factors.push_back(pow(ast_arg_at(factor, 0), number(flipped)));
        sent_to_denominator = true;
      }
    }
    if (!sent_to_denominator) {
      if (factor.type() == NodeType::Add) {
        // soma solta dentro de fator: só legítima como NUMERADOR quando não há denominador
        if (!den_factors.empty()) return false;
      }
      num_factors.push_back(factor);
    } else if (normalized.type() != NodeType::Mul && !num_factors.empty()) {
      return false;   // forma única com denominador não pode ter outro numerador solto
    }
  }
  *numerator = num_factors.empty() ? number(1) : (num_factors.size() == 1 ? num_factors.front()
                                                                         : make_mul(num_factors));
  *denominator = den_factors.empty() ? number(1) : (den_factors.size() == 1 ? den_factors.front()
                                                                            : make_mul(den_factors));
  return true;
}

}  // namespace

const char* parity_name(Parity parity) {
  switch (parity) {
    case Parity::Even: return "even";
    case Parity::Odd: return "odd";
    case Parity::Neither: return "neither";
    case Parity::Unknown: return "unknown";
  }
  return "unknown";
}

ParityReport parity(const Expression& f, const Expression& variable) {
  ParityReport report;
  if (f.is_null() || variable.is_null()) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "parity_null_operand";
    return report;
  }
  // Normalização dos DOIS lados pelo mesmo molde determinístico: expand achata ((-x)^n);
  // together recolhe somas/racionais em fração única (num/den visíveis à decomposição).
  const Expression at_x = together(expand(f));
  const Expression at_neg_x = together(expand(substitute(f, variable, negated(variable))));
  Expression n_a, d_a, n_b, d_b;
  if (!decompose_fraction(at_x, &n_a, &d_a) || !decompose_fraction(at_neg_x, &n_b, &d_b)) {
    report.kind = Parity::Unknown;
    report.reason = "parity_form_outside_rational_domain";
    return report;
  }
  // Provas por produto cruzado (domínio onde o poly_canon decide de verdade):
  //   par : N_B·D_A ≡ N_A·D_B       ímpar: N_B·D_A ≡ −(N_A·D_B)
  const Expression cross_b_a = make_mul({n_b, d_a});
  const Expression cross_a_b = make_mul({n_a, d_b});
  if (equivalent(cross_b_a, cross_a_b)) {
    report.kind = Parity::Even;
    report.verified = true;
    return report;
  }
  if (equivalent(cross_b_a, make_mul({number(-1), n_a, d_b}))) {
    report.kind = Parity::Odd;
    report.verified = true;
    return report;
  }
  // Sem prova em nenhum sentido: UNKNOWN nomeado. Neither permanece reservado (ver header).
  report.kind = Parity::Unknown;
  report.reason = "parity_not_proved";
  return report;
}

std::optional<Assumption> parity_assumption(const ParityReport& report, const Expression& subject) {
  if (!report.verified || subject.is_null()) return std::nullopt;
  // even()/odd() exigem sujeito FN ABSTRATO (contrato da fábrica de assumptions.hpp): detection
  // vira hipótese declarada somente onde a declaração é legítima — nunca se inventa sujeito.
  const bool abstract_fn = subject.type() == NodeType::Fn &&
                           !subject.node()->fn_payload.identity.empty();
  if (!abstract_fn) return std::nullopt;
  if (report.kind == Parity::Even) return even(subject);
  if (report.kind == Parity::Odd) return odd(subject);
  return std::nullopt;
}

}  // namespace symmath