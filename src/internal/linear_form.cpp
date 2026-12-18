// linear_form.cpp — DONO ÚNICO da leitura afim a·v + b (ver cabeçalho para a arbitragem do dono).
// O algoritmo ESPELHA o leitor histórico do solver (read_x_term/read_poly_monomials em
// src/solver/solve_detail.cpp): achatamento aditivo, DECOMPOSIÇÃO POR TERMO COM DISTRIBUIÇÃO
// ESTRUTURAL (convolução de produtos — 2·(x+3) contribui 2x e 2·3 como termos separados, como
// a rota histórica faz), montagem canônica dos slots por make_add/make_mul na ordem de primeira
// aparição. Comportamento observável IDÊNTICO é critério de aceitação da fusão (goldens
// byte-a-byte da suíte solver pinam as rotas exp/log/Bhaskara que consomem este leitor).
#include "internal/linear_form.hpp"

#include "internal/poly_canon.hpp"   // canon_flatten (achatamento aditivo/multiplicativo único)

namespace symmath {
namespace internal {

namespace {

// Menção estrutural à variável (espelho do `mentions` do solver).
bool mentions_var(const Expression& node, const Expression& var) {
  if (node == var) return true;
  for (const Expression& child : node.args())
    if (mentions_var(child, var)) return true;
  return false;
}

// Termo estruturalmente nulo (0 puro ou produto com fator literal zero em profundidade 1 —
// espelho do `is_zero_term` do solver). Guardas de higiene de ENTRADA, não aritmética.
bool is_zero_term_local(const Expression& term) {
  if (term.type() == NodeType::Rational) return term.rational_value().is_zero();
  if (term.type() == NodeType::Mul) {
    symmath::internal::small_vector<Expression, 4> factors;   // F2b: SBO no achatamento local
    canon_flatten(term, NodeType::Mul, factors);
    for (const Expression& factor : factors)
      if (factor.type() == NodeType::Rational && factor.rational_value().is_zero()) return true;
  }
  return false;
}

// Decomposição de UM termo em monômios (grau, materiais-do-coeficiente), com distribuição
// estrutural de produtos — o mesmo conceito de read_poly_monomials restrito ao mundo linear.
struct Monomial {
  long long degree;
  std::vector<Expression> materials;
};

std::optional<std::vector<Monomial>> decompose(const Expression& term, const Expression& var,
                                               unsigned depth) {
  if (depth > 32u) return std::nullopt;   // teto de recursos local (guarda honesta)
  if (term == var) return std::vector<Monomial>{{1, {}}};
  if (term.type() == NodeType::Pow && term.args().size() == 2u && term.args()[0] == var) {
    const auto exponent = term.args()[1].try_rational();
    if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
      return std::nullopt;
    const long long k = exponent->numerator().to_long_long();
    if (k < 0 || k > 1) return std::nullopt;   // x^-1/x^2...: fora do mundo linear
    return std::vector<Monomial>{{k, {}}};
  }
  if (term.type() == NodeType::Add) {
    std::vector<Monomial> acc;
    for (const Expression& child : term.args()) {
      auto part = decompose(child, var, depth + 1u);
      if (!part) return std::nullopt;
      for (Monomial m : *part) acc.push_back(std::move(m));
    }
    return acc;
  }
  if (term.type() == NodeType::Mul) {
    symmath::internal::small_vector<Expression, 4> factors;   // F2b: SBO no achatamento local
    canon_flatten(term, NodeType::Mul, factors);
    std::vector<Monomial> acc{{0, {}}};   // identidade multiplicativa: grau 0 sem materiais
    for (const Expression& factor : factors) {
      auto part = decompose(factor, var, depth + 1u);
      if (!part) return std::nullopt;
      std::vector<Monomial> next;
      for (const Monomial& left : acc) {
        for (const Monomial& right : *part) {
          const long long degree = left.degree + right.degree;
          if (degree < 0 || degree > 1) continue;   // produtos fora do mundo linear caem aqui
          Monomial m;
          m.degree = degree;
          m.materials = left.materials;
          for (const Expression& material : right.materials) m.materials.push_back(material);
          next.push_back(std::move(m));
        }
      }
      if (next.empty()) return std::nullopt;   // todo produto tem grau fora de {0,1}: não-linear
      acc = std::move(next);
    }
    return acc;
  }
  // Folha não-dependente da variável (símbolo, constante, Fn, pow de outra base...):
  // entra como material de coeficiente de grau 0; se MENCIONA a variável, o consumidor
  // rejeita (mesma regra do `mentions` histórico).
  return std::vector<Monomial>{{0, {term}}};
}

}  // namespace

std::optional<LinearForm> linear_form(const Expression& expr, const Expression& var) {
  if (expr.is_null() || var.is_null()) return std::nullopt;
  std::vector<Expression> terms;
  canon_flatten(expr, NodeType::Add, terms);
  Expression coeff_slot;   // líder A (grau 1); nulo = ausente (nunca unidade — SOLV-001)
  Expression rest_slot;    // constante B (grau 0); idem
  for (const Expression& term : terms) {
    if (is_zero_term_local(term)) continue;
    const auto monomials = decompose(term, var, 0u);
    if (!monomials) return std::nullopt;
    for (const Monomial& m : *monomials) {
      Expression coeff = m.materials.empty()   ? number(1)
                        : m.materials.size() == 1 ? m.materials.front()
                                                  : make_mul(m.materials);
      if (mentions_var(coeff, var)) return std::nullopt;   // material menciona a variável
      Expression& slot = m.degree == 1 ? coeff_slot : rest_slot;
      slot = slot.is_null() ? coeff : make_add({slot, coeff});
    }
  }
  LinearForm form;
  form.coeff = coeff_slot;
  form.rest = rest_slot;
  return form;
}

}  // namespace internal
}  // namespace symmath