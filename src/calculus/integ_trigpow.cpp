// integ_trigpow.cpp — normalizador de base de potências (UNIDADE 5). Ver o header para o contrato.
// Regras MECÂNICAS citadas na tabela G&R: piragráficas 2.511/2.512 (sen/cos) e 2.414 família
// (sinh/cosh); peel de expoente ímpar é a lei de expoentes a^k = a·a^{k−1}. Nada de forma
// específica casada: qualquer potência de base coberta passa pelas mesmas duas regras.
#include "integ_trigpow.hpp"

#include "calc_detail.hpp"

#include "symmath/algebra/expand.hpp"

#include <vector>

namespace symmath {
namespace calc_integ {

namespace {

constexpr long long kTwo = 2;

// Piragráfica em nós Pow: cos²t → 1 − sin²t; cosh²t → 1 + sinh²t (ambas incondicionais).
// GÊMEO CONSCIENTE: src/internal/trig_identities.cpp também reescreve cos²→1−sin² no motor geral,
// mas LÁ sinh/cosh são reescritos via exp ANTES de qualquer piragráfica — nesta camada de prova
// de integração as quatro bases precisam coexistir simultâneas, por isso a regra reexiste (decisão
// registrada na revisão da Unidade 5; fundir exigiria unificar os dois pipelines de rewrite).
std::optional<Expression> pythagorean_node(const Expression& node) {
  if (node.type() != NodeType::Pow) return std::nullopt;
  const auto args = node.args();
  if (args.size() != 2 || args[0].type() != NodeType::Fn || args[0].args().size() != 1)
    return std::nullopt;
  const auto exponent = args[1].try_rational();
  if (!exponent || *exponent != Rational(kTwo)) return std::nullopt;
  const Expression angle = args[0].args()[0];
  const auto kind = args[0].fn_kind();
  if (kind == FnKind::Cos) {
    const Expression partner =
        make_pow(make_fn(FnKind::Sin, {angle}), number(kTwo));
    return make_add({number(1), make_mul({number(-1), partner})});
  }
  if (kind == FnKind::Cosh) {
    const Expression partner =
        make_pow(make_fn(FnKind::Sinh, {angle}), number(kTwo));
    return make_add({number(1), partner});
  }
  return std::nullopt;   // sin²/sinh² já estão na base-alvo: sem reescrita
}

// Peel de expoente ÍMPAR k ≥ 3 nas quatro bases cobertas: f^k → f·f^{k−1} (lei de expoentes;
// expõe o fator par à piragráfica recursivamente — base para as primitivas de potências
// ímpares, G&R 2.511-3/2.512-3 e 2.414 ímpares).
std::optional<Expression> odd_peel_node(const Expression& node) {
  if (node.type() != NodeType::Pow) return std::nullopt;
  const auto args = node.args();
  if (args.size() != 2 || args[0].type() != NodeType::Fn || args[0].args().size() != 1)
    return std::nullopt;
  const auto exponent = args[1].try_rational();
  const auto kind = args[0].fn_kind();
  const bool peelable = kind == FnKind::Sin || kind == FnKind::Cos ||
                        kind == FnKind::Sinh || kind == FnKind::Cosh;
  if (!peelable || !exponent || !exponent->is_integer()) return std::nullopt;
  const auto& power = exponent->numerator();
  if (!power.fits_long_long()) return std::nullopt;
  const long long value = power.to_long_long();
  if (value < 3 || value % 2 == 0) return std::nullopt;
  return make_mul({args[0], make_pow(args[0], number(value - 1))});
}

}  // namespace

// REGRA do nó: piragráfica primeiro, peel depois; o resultado é RENORMALIZADO (o peel expõe um
// pow par que a piragráfica ainda pode reduzir). A varredura post-order/compartilhada vive em
// calc_detail::normalize_container (mesma usada pelo colapso de torres no integrate).
std::optional<Expression> basis_self_rule(const Expression& node) {
  if (const auto hit = pythagorean_node(node)) return power_basis_normalize(*hit);
  if (const auto peeled = odd_peel_node(node)) return power_basis_normalize(*peeled);
  return std::nullopt;
}

Expression power_basis_normalize(const Expression& node) {
  return calc_detail::normalize_container(node, basis_self_rule);
}

bool power_basis_equal(const Expression& left, const Expression& right, CanonBudget& budget) {
  const Expression lhs = calc_detail::fold_exact(expand(power_basis_normalize(left)));
  const Expression rhs = calc_detail::fold_exact(expand(power_basis_normalize(right)));
  if (expr_equal(lhs, rhs)) return true;
  return canon_rat_functions_equal(lhs, rhs, Assumptions{}, budget);
}

}  // namespace calc_integ
}  // namespace symmath