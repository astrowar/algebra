// solve_detail.cpp — implementacao das primitivas polinomiais. Ver solve_detail.hpp.
#include "internal/ast_args.hpp"
#include "internal/free_symbols.hpp"  // free_symbols_of: binder-aware (dono único)
#include "internal/linear_form.hpp"   /* [DESIG-FASE2/REUSE] dono único da leitura afim a·v+b */
#include "solver/solve_detail.hpp"

#include <algorithm>

#include "internal/dense_rat_poly.hpp"   // densepoly::horner/ruffini_deflate (donos únicos)
#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"
#include "internal/small_sort.hpp"
#include "internal/nonzero_canon.hpp"   /* [CANON-NONZERO] forma canônica do sujeito nonzero(...) */

namespace symmath {
namespace solver_detail {

// [D6-move] isqrt_floor/exact_sqrt implementations relocated verbatim to src/internal/sqrt_detail.cpp
// (forwarding inline aliases remain in solve_detail.hpp for legacy callers).

std::optional<std::vector<Rational>> divisor_candidates(const Integer& value, std::size_t limit) {
  const Integer magnitude = value.abs();
  if (magnitude.is_zero()) return std::vector<Rational>{};
  std::vector<Rational> divisors;
  std::size_t trials = 0;
  for (Integer factor = Integer{1}; factor * factor <= magnitude; factor = factor + Integer{1}) {
    if (++trials > limit) return std::nullopt;   // teto honesto, nunca lista silenciosamente curta
    if (magnitude % factor == Integer{0}) {
      const Integer cofactor = magnitude / factor;
      divisors.push_back(Rational(factor));
      if (cofactor != factor) divisors.push_back(Rational(cofactor));
    }
  }
  internal::small_sort(divisors.begin(), divisors.end());
  return divisors;
}

namespace {

// ALG-03: maior fator QUADRADO PERFECTO extraido de value por divisao crescente
// DETERMINISTICA: devolve (t, rest) com value == t^2*rest e rest
// livre de quadrados perfectos. nullopt quando o teto de tentativas estoura (ausencia
// honesta — quem chama decide o fallback, nunca truncamento silencioso).
constexpr unsigned kSquareFactorTrials = 4096;

/**
 * @details Separa um inteiro maior ou igual a 2 em um fator quadrado extraído e um resto livre de quadrados.
 * @param value inteiro a fatorar
 * @return par (fator fora da raiz, resto), ou nullopt quando o valor é menor que 2 ou o teto de tentativas é atingido.
 */
std::optional<std::pair<Integer, Integer>> split_square_factor(const Integer& value) {
  if (!(value >= Integer{2})) return std::nullopt;
  Integer rest = value;
  Integer outside{1};
  unsigned trials = 0;
  for (Integer factor = Integer{2}; factor * factor <= rest; factor = factor + Integer{1}) {
    const Integer squared = factor * factor;
    if (++trials > kSquareFactorTrials) return std::nullopt;
    while (rest % squared == Integer{0}) {
      rest = rest / squared;
      outside = outside * factor;
    }
  }
  return std::make_pair(outside, rest);
}

}  // namespace

std::optional<Expression> signed_sqrt(const Rational& coeff, const Rational& radicand) {
  if (coeff.is_zero()) return std::nullopt;
  const auto root = solver_detail::exact_sqrt(radicand);
  if (root) return canon_rat_expr(canon_rat_mul(coeff, *root));   // quadrado perfeito => puro
  if (radicand.is_negative()) return std::nullopt;                // i e papel do consumidor
  // ALG-03 forma canonica c*sqrt(r) com r SEM fator quadrado perfeito: sqrt(n/d) =
  // sqrt(n*d)/d e n*d = t^2*r => (t/d)*sqrt(r); o coeficiente final passa pelo canon
  // unico (ex.: disc 8 com coeff 1/2 sai como sqrt(2), nao (1/2)*sqrt(8)).
  const auto split =
      split_square_factor(radicand.numerator() * radicand.denominator());
  if (!split) return make_mul({canon_rat_expr(coeff), sqrt(canon_rat_expr(radicand))});
  const auto scaled =
      canon_rat_div(canon_rat_mul(coeff, Rational(split->first)), Rational(radicand.denominator()));
  if (!scaled) return make_mul({canon_rat_expr(coeff), sqrt(canon_rat_expr(radicand))});
  const Expression sqrt_term = sqrt(canon_rat_expr(split->second));
  if (*scaled == Rational{1}) return sqrt_term;
  if (*scaled == Rational{-1}) return -sqrt_term;
  return make_mul({canon_rat_expr(*scaled), sqrt_term});
}

namespace {

/**
 * @details Combina uma parte real racional com um termo, somando ou subtraindo, sem numeral supérfluo quando a parte real é zero.
 * @param real_part parte real racional
 * @param term termo a combinar
 * @param plus true para somar, false para subtrair
 * @return expressão combinada.
 */
Expression combine_signed(const Rational& real_part, const Expression& term, bool plus) {
  const Expression base = canon_rat_expr(real_part);
  if (base == number(0)) return plus ? term : -term;
  return plus ? base + term : base - term;
}

/**
 * @details Monta o par de conjugados complexos re ± i·im no formato canônico, guardando o coeficiente real no slot imaginário.
 * @param re_expr parte real comum
 * @param imag coeficiente imaginário
 * @return par (re + i·im, re − i·im).
 */
std::vector<Expression> conjugate_pair(const Expression& re_expr, const Expression& imag) {
  const Expression neg_imag = imag.type() == identity_of(NumericNodeType::Rational)
                                  ? canon_rat_expr(canon_rat_neg(imag.rational_value()))
                                  : -imag;
  return {complex_number(re_expr, imag), complex_number(re_expr, neg_imag)};
}

}  // namespace

std::vector<Expression> quadratic_roots(const Rational& a, const Rational& b, const Rational& c) {
  const Rational double_a = canon_rat_mul(a, Rational{2});
  const Rational real_part = canon_rat_neg(canon_rat_div(b, double_a).value_or(Rational{}));
  const Rational disc = detail::rat_sub(canon_rat_mul(b, b), canon_rat_mul(Rational{4}, canon_rat_mul(a, c)));
  if (disc.is_zero()) return {canon_rat_expr(real_part)};
  const auto square = solver_detail::exact_sqrt(disc);
  if (square) {
    // exato >= 0 => re - offset < re + offset: ordem crescente já vem da fórmula; valores
    // racionais saem por canon_rat_expr (sem árvore não-reduzida tipo mul(-1,1)).
    const auto offset = canon_rat_div(*square, double_a);
    if (!offset) return {};
    const Rational lower = canon_rat_add(real_part, canon_rat_neg(*offset));
    const Rational upper = canon_rat_add(real_part, *offset);
    return {canon_rat_expr(lower), canon_rat_expr(upper)};
  }
  const auto half_over_a = canon_rat_div(Rational{1}, double_a);
  if (!half_over_a) return {};
  if (disc.is_negative()) {
    const auto imag = signed_sqrt(*half_over_a, canon_rat_neg(disc));
    if (!imag) return {};
    // A unidade i é papel do formatador/consumidor — colocá-la no slot im produzia '0+ii' na
    // impressão e |i|=sqrt(i²) falso no complex_abs (bug gr-X01 da auditoria cross-domain).
    return conjugate_pair(canon_rat_expr(real_part), *imag);
  }
  const auto radical = signed_sqrt(*half_over_a, disc);
  if (!radical) return {};
  // Ordem deterministica: raiz MENOR primeiro (re - |term|), como nos racionais.
  return {combine_signed(real_part, *radical, false), combine_signed(real_part, *radical, true)};
}

namespace {

// SLD-02: verdadeiro quando a subarvore CONTEM o atom structurally igual a var.
// mentions: versão única em internal/ast_args.hpp.

/**
 * @details Lê um somando como coeficiente vezes xᵏ com k em {0, 1, 2}, acumulando ocorrências da variável e potências inteiras.
 * @param term somando a ler
 * @param var variável do polinômio
 * @return grau e coeficiente livres da variável; nullopt para expoente não inteiro ou negativo, grau acima de 2 ou coeficiente que reintroduz a variável.
 */
std::optional<std::pair<long long, Expression>> read_x_term(const Expression& term,
                                                            const Expression& var) {
  std::vector<Expression> factors;
  if (term.type() == identity_of(AlgebraicNodeType::Mul)) canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  else factors.push_back(term);
  long long degree = 0;
  std::vector<Expression> coefficient;
  for (const Expression& factor : factors) {
    if (factor == var) { ++degree; continue; }
    const bool x_power = factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_at(factor, 0) == var;
    if (x_power) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (!exponent || !exponent->is_integer()) return std::nullopt;
// REVIEW(defect)[confirmed]: exponent integer > LLONG_MAX (e.g. x^(10^30)) -> to_long_long traps/aborts; expected fits_long_long check and nullopt refusal.
      degree += exponent->numerator().to_long_long();
      if (degree < 0) return std::nullopt;
      continue;
    }
    coefficient.push_back(factor);
  }
  if (degree > 2) return std::nullopt;
  Expression coeff = coefficient.empty() ? number(1)
                       : coefficient.size() == 1 ? coefficient.front()
                                                : make_mul(coefficient);
  if (mentions(coeff, var)) return std::nullopt;
  return std::make_pair(degree, coeff);
}

/**
 * @details Indica se uma expressão é exatamente o racional 1.
 * @param value expressão a testar
 * @return true somente para o racional 1.
 */
bool is_rational_one(const Expression& value) {
  return value.type() == identity_of(NumericNodeType::Rational) && value.rational_value() == Rational{1};
}

// SLD-07 — DISTRIBUIÇÃO ESTRUTURAL de somas/produtos/potências em monômios (grau ≤ 2) com
// coeficientes livres de var. Mecanismo: convolução por fator; expoente inteiro não-negativo
//iterado até k_max_power_exponent (teto declarado contra auto-multiplicação sem fim). Boundary
// da regra: grau > 2, expoente fora de Z≥0 e folha que menciona var fora de var^k ⇒ nullopt —
// ausencia honesta, jamais palpite nem pattern-matching de forma famosa (anti-SOLV-003).
using Monomials = std::vector<std::pair<long long, std::vector<Expression>>>;

constexpr long long k_max_power_exponent = 64;

std::optional<Monomials> read_poly_monomials(const Expression& node, const Expression& var);

/**
 * @details Convolve duas listas de monômios somando graus, recusando graus acima de 2.
 * @param left primeira lista de monômios
 * @param right segunda lista de monômios
 * @return produto de monômios, ou nullopt quando um grau excede 2.
 */
std::optional<Monomials> convolve_monomials(const Monomials& left, const Monomials& right) {
  Monomials product;
  for (const auto& l : left)
    for (const auto& r : right) {
      if (l.first + r.first > 2) return std::nullopt;
      std::vector<Expression> factors = l.second;
      factors.insert(factors.end(), r.second.begin(), r.second.end());
      product.emplace_back(l.first + r.first, std::move(factors));
    }
  return product;
}

/**
 * @details Lê uma potência de expoente inteiro não negativo como lista de monômios, expandindo a base repetidamente por convolução.
 * @param node nó de potência a ler
 * @param var variável do polinômio
 * @return monômios da potência, ou nullopt para expoente fracionário, negativo ou acima do teto.
 */
std::optional<Monomials> read_power_monomials(const Expression& node, const Expression& var) {
  const auto exponent = ast_arg_at(node, 1).try_rational();
  if (!exponent || !exponent->is_integer() || exponent->is_negative()) return std::nullopt;
// REVIEW(defect)[confirmed]: same unguarded to_long_long before the >64 check; expected fits_long_long check first.
  const long long n = exponent->numerator().to_long_long();
  if (n > k_max_power_exponent) return std::nullopt;
  const auto base = read_poly_monomials(ast_arg_at(node, 0), var);
  if (!base) return std::nullopt;
  Monomials power{{{0, {}}}};
  for (long long i = 0; i < n; ++i) {
    const auto next = convolve_monomials(power, *base);
    if (!next) return std::nullopt;
    power = std::move(*next);
  }
  return power;
}

/**
 * @details Lê um produto como lista de monômios convolando os monômios de cada fator.
 * @param node nó de produto a ler
 * @param var variável do polinômio
 * @return monômios do produto, ou nullopt quando algum fator não é legível.
 */
std::optional<Monomials> read_algebraic_mul_monomials(const Expression& node, const Expression& var) {
  std::vector<Expression> factors;
  canon_flatten(node, identity_of(AlgebraicNodeType::Mul), factors);
  Monomials product{{{0, {}}}};
  for (const Expression& factor : factors) {
    const auto read = read_poly_monomials(factor, var);
    if (!read) return std::nullopt;
    const auto next = convolve_monomials(product, *read);
    if (!next) return std::nullopt;
    product = std::move(*next);
  }
  return product;
}

/**
 * @details Lê uma expressão polinomial como lista de monômios por grau, tratando somas, produtos, potências, a própria variável e coeficientes livres dela.
 * @param node expressão a ler
 * @param var variável do polinômio
 * @return monômios por grau, ou nullopt quando a forma não é polinomial na variável.
 */
std::optional<Monomials> read_poly_monomials(const Expression& node, const Expression& var) {
  if (node.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> parts;
    canon_flatten(node, identity_of(AlgebraicNodeType::Add), parts);
    Monomials sum;
    for (const Expression& part : parts) {
      const auto read = read_poly_monomials(part, var);
      if (!read) return std::nullopt;
      sum.insert(sum.end(), read->begin(), read->end());
    }
    return sum;
  }
  if (node.type() == identity_of(AlgebraicNodeType::Mul)) return read_algebraic_mul_monomials(node, var);
  if (node.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(node) == 2)
    return read_power_monomials(node, var);
  if (node == var) return Monomials{{{1, {}}}};
  if (!mentions(node, var)) return Monomials{{{0, {node}}}};
  return std::nullopt;
}

/**
 * @details Lê um somando como lista de monômios, tentando primeiro a leitura legada de coeficiente vezes xᵏ e, se ela recusar, a distribuição estrutural sobre formas fatoradas.
 * @param term somando a ler
 * @param var variável do polinômio
 * @return monômios do somando, ou nullopt quando nenhuma leitura se aplica.
 */
std::optional<std::vector<std::pair<long long, Expression>>> term_monomials(
    const Expression& term, const Expression& var) {
  if (const auto single = read_x_term(term, var))
    return std::vector<std::pair<long long, Expression>>{{single->first, single->second}};
  const auto distributed = read_poly_monomials(term, var);
  if (!distributed) return std::nullopt;
  std::vector<std::pair<long long, Expression>> monomials;
  for (const auto& [degree, factors] : *distributed)
    monomials.emplace_back(degree, factors.empty()   ? number(1)
                                                   : factors.size() == 1 ? factors.front()
                                                                         : make_mul(factors));
  return monomials;
}

/**
 * @details Lê uma expressão como coeficientes paramétricos [C, B, A] em ordem crescente, usando nulo como coeficiente ausente, isto é, zero, nunca unidade.
 * @param expr expressão a ler como quadrática paramétrica
 * @param var variável quadrática
 * @return coeficientes em ordem crescente; nullopt fora da leitura paramétrica quadrática.
 */
std::optional<std::vector<Expression>> read_param_add_coeffs(const Expression& expr,
                                                        const Expression& var) {
  std::vector<Expression> terms;
  canon_flatten(expr, identity_of(AlgebraicNodeType::Add), terms);
  std::vector<Expression> coeffs(3);   // grau crescente; null == coeficiente zero ausente
  for (const Expression& term : terms) {
    if (is_zero_term(term)) continue;
    const auto monomials = term_monomials(term, var);
    if (!monomials) return std::nullopt;
    for (const auto& [degree, coeff] : *monomials) {
      Expression& slot = coeffs[static_cast<std::size_t>(degree)];
      slot = slot.is_null() ? coeff : make_add({slot, coeff});
    }
  }
  return coeffs;
}

/**
 * @details Indica se uma expressão é estruturalmente o racional zero.
 * @param value expressão a testar
 * @return true somente para o racional zero.
 */
bool is_rational_zero(const Expression& value) {
  return value.type() == identity_of(NumericNodeType::Rational) && value.rational_value().is_zero();
}

// Pecas compartilhadas de Bhaskara: denominador 2A e termo cruzado 4AC — fonte unica da
// montagem de literais (sem segunda verdade entre formula e discriminante B^2-4AC).
struct BhaskaraParts {
  Expression denominator;
  Expression cross;
};

/**
 * @details Funde todos os fatores racionais de um produto em um único fator racional, preservando a ordem dos fatores não racionais.
 * @param expr expressão a racionalizar
 * @return produto com fatores racionais fundidos, ou a expressão intacta quando não é produto.
 */
Expression rationalize_product(const Expression& expr) {
  if (expr.type() != identity_of(AlgebraicNodeType::Mul)) return expr;
  std::vector<Expression> factors;
  canon_flatten(expr, identity_of(AlgebraicNodeType::Mul), factors);
  Rational product{1};
  std::vector<Expression> others;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(NumericNodeType::Rational)) {
      product = canon_rat_mul(product, factor.rational_value());
    } else {
      others.push_back(factor);
    }
  }
  if (others.empty()) return canon_rat_expr(product);
  if (others.size() == 1 && product == Rational{1}) return others.front();
  if (product == Rational{1}) return make_mul(others);
  others.insert(others.begin(), canon_rat_expr(product));
  return make_mul(others);
}

/**
 * @details Nega uma expressão sem numeral supérfluo, negando o valor racional ou o fator racional fundido do produto.
 * @param expr expressão a negar
 * @return expressão negada.
 */
Expression negate_clean(const Expression& expr) {
  if (expr.type() == identity_of(NumericNodeType::Rational))
    return canon_rat_expr(canon_rat_neg(expr.rational_value()));
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(expr, identity_of(AlgebraicNodeType::Mul), factors);
    for (Expression& factor : factors) {
      if (factor.type() == identity_of(NumericNodeType::Rational)) {
        factor = canon_rat_expr(canon_rat_neg(factor.rational_value()));
        return rationalize_product(make_mul(factors));
      }
    }
  }
  return make_mul({number(-1), expr});
}

/**
 * @details Divide uma expressão por um denominador racional usando um único fator recíproco racionalizado, e pela divisão estrutural para denominadores não racionais.
 * @param expr dividendo
 * @param denominator divisor
 * @return quociente.
 */
Expression divide_by(const Expression& expr, const Expression& denominator) {
  if (denominator.type() == identity_of(NumericNodeType::Rational)) {
    if (denominator.rational_value() == Rational{1}) return expr;
    const auto reciprocal = canon_rat_div(Rational{1}, denominator.rational_value());
    if (reciprocal)
      return rationalize_product(make_mul({canon_rat_expr(*reciprocal), expr}));
  }
  return expr / denominator;
}

/**
 * @details Constrói √D extraindo fatores quadrados racionais do radicando quando isso produz um racional fora da raiz.
 * @param disc radicando
 * @return raiz quadrada com fator quadrado racional extraído quando aplicável; formal caso contrário.
 */
Expression simplified_sqrt(const Expression& disc) {
  if (disc.type() == identity_of(NumericNodeType::Rational)) {
    if (disc.rational_value().is_negative()) return sqrt(disc);
    if (const auto root = signed_sqrt(Rational{1}, disc.rational_value())) return *root;
    return sqrt(disc);
  }
  if (disc.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(disc, identity_of(AlgebraicNodeType::Mul), factors);
    Rational product{1};
    std::vector<Expression> others;
    for (const Expression& factor : factors) {
      if (factor.type() == identity_of(NumericNodeType::Rational)) {
        product = canon_rat_mul(product, factor.rational_value());
      } else {
        others.push_back(factor);
      }
    }
    if (!product.is_negative() && !product.is_zero() && product != Rational{1} && !others.empty()) {
      if (const auto root = signed_sqrt(Rational{1}, product)) {
        // Só extrai quando sqrt(P) é RACIONAL (P quadrado perfeito): sqrt(4*a) = 2*sqrt(a).
        // Se sqrt(P) é radical (ex.: sqrt(22/5) = sqrt(110)/5), extrair quebra o radical
        // em dois (sqrt(110) * sqrt(a)) — fica um único sqrt sobre o produto racionalizado.
        if (root->type() == identity_of(NumericNodeType::Rational)) {
          const Expression rest = others.size() == 1 ? others.front() : make_mul(others);
          return make_mul({*root, sqrt(rest)});
        }
        return sqrt(rationalize_product(disc));
      }
    }
  }
  return sqrt(disc);
}

/**
 * @details Calcula √D/den dobrando den² dentro do radicando para produzir um único radical, quando o denominador é racional não nulo.
 * @param disc radicando
 * @param denominator denominador racional
 * @return √(D/den²) quando aplicável; divisão estrutural caso contrário.
 */
Expression sqrt_over_rational_denominator(const Expression& disc,
                                          const Expression& denominator) {
  if (denominator.type() != identity_of(NumericNodeType::Rational) || denominator.rational_value().is_zero())
    return divide_by(simplified_sqrt(disc), denominator);
  const Rational den = denominator.rational_value();
  const Rational den_sq = canon_rat_mul(den, den);
  if (disc.type() == identity_of(NumericNodeType::Rational)) {
    if (const auto q = canon_rat_div(disc.rational_value(), den_sq))
      return simplified_sqrt(canon_rat_expr(*q));
    return divide_by(simplified_sqrt(disc), denominator);
  }
  if (disc.type() == identity_of(AlgebraicNodeType::Mul)) {
    if (const auto reciprocal_sq = canon_rat_div(Rational{1}, den_sq))
      return simplified_sqrt(rationalize_product(make_mul({disc, canon_rat_expr(*reciprocal_sq)})));
  }
  return divide_by(simplified_sqrt(disc), denominator);
}

/**
 * @details Calcula as peças de Bhaskara — denominador 2A e termo cruzado 4AC — fundindo os coeficientes racionais e tratando coeficiente constante ausente como zero.
 * @param coeffs coeficientes [C, B, A] em ordem crescente
 * @return denominador e termo cruzado da fórmula quadrática.
 */
BhaskaraParts bhaskara_parts(const std::vector<Expression>& coeffs) {
  Expression denominator = number(2);
  Expression cross = number(4);
  if (!is_rational_one(coeffs[2])) {
    denominator = rationalize_product(denominator * coeffs[2]);
    cross = rationalize_product(cross * coeffs[2]);
  }
  // Regressão SOLV-001: slot nulo é coeficiente ZERO (ausente), nunca unidade — C nulo anula
  // o termo cruzado 4AC por completo (antes vazava cross=4A espúrio em equações sem termo C).
  if (coeffs[0].is_null()) return {denominator, number(0)};
  if (!is_rational_one(coeffs[0])) cross = rationalize_product(cross * coeffs[0]);
  return {denominator, cross};
}

/**
 * @details Monta o par formal de Bhaskara (−B ∓ √(B² − 4AC))/(2A) em ordem determinística, sinal negativo primeiro, sem numerais supérfluos.
 * @param parts denominador e termo cruzado de Bhaskara
 * @param b coeficiente linear B
 * @return duas raízes formais em ordem determinística.
 */
std::vector<Expression> bhaskara_pair_from(const BhaskaraParts& parts, const Expression& b) {
  const Expression disc = is_rational_zero(b) ? negate_clean(parts.cross) : b * b - parts.cross;
  const Expression radical = simplified_sqrt(disc);
  if (is_rational_zero(b)) {
    const Expression root = sqrt_over_rational_denominator(disc, parts.denominator);
    return {negate_clean(root), root};
  }
  const Expression neg_b = negate_clean(b);
  return {divide_by(neg_b - radical, parts.denominator),
          divide_by(neg_b + radical, parts.denominator)};
}

}  // namespace

std::optional<std::vector<Expression>> parametric_quadratic_roots(const Expression& expr,
                                                                 const Expression& var) {
  const auto coeffs = read_param_add_coeffs(expr, var);
  if (!coeffs) return std::nullopt;
  const Expression& leading = (*coeffs)[2];
  // Grau exatamente 2 com lider estruturalmente nao-nulo: simbolo livre e tratado como parametro
  // GENERICO (formula formal). Lider literal zero => equacao degenerada: ausencia preservada.
  if (leading.is_null() || is_rational_zero(leading)) return std::nullopt;
  const Expression b = (*coeffs)[1].is_null() ? number(0) : (*coeffs)[1];   // SOLV-001: B ausente = 0
  return bhaskara_pair_from(bhaskara_parts(*coeffs), b);
}

namespace {

// N1=B: casus do discriminante uma vez que as hypotheses foram conferidas.
enum class DiscCasus { Positive, Negative, Zero };

struct CasusMatch {
  DiscCasus casus;
  Assumption claim;          // hypothesis declarada usada (ignored quando claimed == false)
  bool claimed = false;
};

/**
 * @details Coleta as folhas de símbolo de uma árvore em ordem de primeira aparição, sem duplicatas.
 * @param node árvore a percorrer
 * @return folhas de símbolo livres, em ordem de primeira aparição, sem duplicatas.
 */
std::vector<Expression> collect_symbol_leaves(const Expression& node) {
  // Binder-aware (NI-23/24): só símbolos livres (ligantes/dummy de RootOf
  // excluídos), em ordem de primeira aparição, sem duplicatas.
  std::vector<Expression> symbols;
  for (const Identifier& id : internal::free_symbols_of(node)) {
    const Expression sym = symbol(id);
    if (std::find(symbols.begin(), symbols.end(), sym) == symbols.end())
      symbols.push_back(sym);
  }
  return symbols;
}

/**
 * @details Indica se uma árvore contém algum nó numérico opaco, cuja não nulidade não é provável por aritmética racional.
 * @param node árvore a inspecionar
 * @return true quando há folha numérica em qualquer profundidade.
 */
bool contains_numeric_approximate_leaf(const Expression& node) {
  if (node.type() == identity_of(NumericNodeType::Approximate)) return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    if (contains_numeric_approximate_leaf(ast_arg_at(node, ast_arg_i))) return true;
  }
  return false;
}

/**
 * @details Produz as condições de realismo exigidas para a classificação real, exigindo que cada símbolo livre dos coeficientes seja declarado real.
 * @param coeffs coeficientes a julgar
 * @param assumptions hipóteses declaradas
 * @return delta de hipóteses reais a conjugar, ou nullopt quando alguma falta.
 */
std::optional<Assumptions> real_coefficient_conditions(
    const std::vector<Expression>& coeffs, const Assumptions& assumptions) {
  std::vector<Expression> symbols;
  for (const Expression& coeff : coeffs) {
    if (coeff.is_null()) continue;
    for (const Expression& sym : collect_symbol_leaves(coeff)) {
      if (std::find(symbols.begin(), symbols.end(), sym) == symbols.end())
        symbols.push_back(sym);
    }
  }
  Assumptions delta;
  for (const Expression& sym : symbols) {
    if (!assumptions.has_real(sym)) return std::nullopt;
    delta = delta.with(real(sym));
  }
  return delta;
}

/**
 * @details Contribui a condição nonzero da líder somente quando ela menciona símbolos livres, publicando-a na forma canônica dos zeros.
 * @param leading coeficiente líder
 * @param assumptions hipóteses declaradas
 * @return delta com nonzero da líder, vazio quando a líder é racional; nullopt quando a hipótese declarada falta.
 */
std::optional<Assumptions> leading_nonzero_condition(const Expression& leading,
                                                     const Assumptions& assumptions) {
  const std::vector<Expression> symbols = collect_symbol_leaves(leading);
  if (symbols.empty()) return Assumptions{};
  if (!assumptions.has_nonzero(leading)) return std::nullopt;
  // [CANON-NONZERO] publica a forma canônica dos zeros do líder (b^e -> b); o portão acima
  // continua lendo a forma DECLARADA pelo chamador (hipóteses não são reescritas aqui).
  return Assumptions{}.with(detail::nonzero_canonical(leading));
}

/**
 * @details Normaliza um lado de uma afirmação como polinômio canônico, tratando literal zero como polinômio nulo.
 * @param side lado da afirmação
 * @param assumptions hipóteses de normalização
 * @return polinômio canônico do lado, ou nullopt quando não normalizável.
 */
std::optional<CanonPoly> canon_side(const Expression& side, const Assumptions& assumptions) {
  if (is_zero_term(side)) return CanonPoly{};
  CanonBudget budget{4096};
  return canon_polynomial(side, assumptions, budget);
}

/**
 * @details Veredita uma única afirmação comparando seus lados normalizados com o discriminante e com zero, aceitando orientação invertida.
 * @param item afirmação a vereditar
 * @param disc polinômio canônico do discriminante
 * @param assumptions hipóteses de normalização
 * @return casus positivo, negativo ou zero quando a afirmação prova o sinal do discriminante; nullopt caso contrário.
 */
std::optional<CasusMatch> casus_of_item(const Assumption& item, const CanonPoly& disc,
                                        const Assumptions& assumptions) {
  const auto lhs = canon_side(item.lhs, assumptions);
  const auto rhs = canon_side(item.rhs, assumptions);
  if (!lhs || !rhs) return std::nullopt;
  const bool lhs_disc = *lhs == disc;
  const bool rhs_disc = *rhs == disc;
  const bool lhs_zero = canon_is_zero(*lhs);
  const bool rhs_zero = canon_is_zero(*rhs);
  switch (item.kind) {
    case PredicateKind::Greater:
      if (lhs_disc && rhs_zero) return CasusMatch{DiscCasus::Positive, item, true};
      if (lhs_zero && rhs_disc) return CasusMatch{DiscCasus::Negative, item, true};
      break;
    case PredicateKind::Less:
      if (lhs_disc && rhs_zero) return CasusMatch{DiscCasus::Negative, item, true};
      if (lhs_zero && rhs_disc) return CasusMatch{DiscCasus::Positive, item, true};
      break;
    case PredicateKind::Equal:
      if ((lhs_disc && rhs_zero) || (lhs_zero && rhs_disc))
        return CasusMatch{DiscCasus::Zero, item, true};
      break;

    case PredicateKind::Real:

    case PredicateKind::Integer:

    case PredicateKind::Positive:

    case PredicateKind::Nonzero:

    case PredicateKind::Even:

    case PredicateKind::Odd:

    case PredicateKind::Periodic:

    case PredicateKind::Injective:

    case PredicateKind::Increasing:

    case PredicateKind::Decreasing:

    case PredicateKind::FunctionOf:
    default:
      break;
  }
  return std::nullopt;
}

/**
 * @details Determina o casus do discriminante: zero quando ele é identicamente zero, e caso contrário por uma afirmação declarada aplicável.
 * @param disc polinômio canônico do discriminante
 * @param assumptions hipóteses declaradas
 * @return casus do discriminante, ou nullopt quando nenhuma afirmação aplicável existe.
 */
std::optional<CasusMatch> casus_for(const CanonPoly& disc, const Assumptions& assumptions) {
  if (canon_is_zero(disc)) return CasusMatch{DiscCasus::Zero, Assumption{}, false};
  for (const Assumption& item : assumptions.items()) {
    const auto matched = casus_of_item(item, disc, assumptions);
    if (matched) return matched;
  }
  return std::nullopt;
}

/**
 * @details Calcula as raízes fechadas conforme o casus do discriminante: par genérico de Bhaskara, raiz dupla ou par conjugado complexo.
 * @param casus sinal do discriminante
 * @param parts denominador e termo cruzado de Bhaskara
 * @param b coeficiente linear B
 * @return raízes fechadas do casus.
 */
std::vector<Expression> casus_roots(DiscCasus casus, const BhaskaraParts& parts,
                                    const Expression& b) {
  switch (casus) {
    case DiscCasus::Positive: return bhaskara_pair_from(parts, b);
    case DiscCasus::Zero: return {(-b) / parts.denominator};
    case DiscCasus::Negative:
      return conjugate_pair((-b) / parts.denominator,
                            sqrt(parts.cross - b * b) / parts.denominator);
    default:
      break;
  }
  return {};
}

}  // namespace

std::optional<CasedQuadratic> cased_quadratic_roots(const Expression& expr, const Expression& var,
                                                    const Assumptions& assumptions) {
  const auto coeffs = read_param_add_coeffs(expr, var);
  if (!coeffs) return std::nullopt;
  const Expression& leading = (*coeffs)[2];
  if (leading.is_null() || is_rational_zero(leading)) return std::nullopt;
  Assumptions base_conditions;
  if (const auto delta = real_coefficient_conditions(*coeffs, assumptions))
    base_conditions = base_conditions && *delta;
  else
    return std::nullopt;
  if (const auto delta = leading_nonzero_condition(leading, assumptions))
    base_conditions = base_conditions && *delta;
  else
    return std::nullopt;
  const Expression b = (*coeffs)[1].is_null() ? number(0) : (*coeffs)[1];   // SOLV-001: B ausente = 0
  const BhaskaraParts parts = bhaskara_parts(*coeffs);
  CanonBudget budget{4096};
  const auto disc_poly = canon_polynomial(b * b - parts.cross, assumptions, budget);
  if (!disc_poly) return std::nullopt;
  const auto matched = casus_for(*disc_poly, assumptions);
  if (!matched) return std::nullopt;
  CasedQuadratic result;
  result.roots = casus_roots(matched->casus, parts, b);
  result.conditions = matched->claimed ? base_conditions.with(matched->claim) : base_conditions;
  return result;
}

std::optional<Assumptions> parametric_formal_conditions(const Expression& expr,
                                                       const Expression& var) {
  const auto coeffs = read_param_add_coeffs(expr, var);
  if (!coeffs) return std::nullopt;
  const std::vector<Expression> symbols = collect_symbol_leaves((*coeffs)[2]);
  /* [FOLLOW-UP/nonzero-pivô] líder com payload ~ também carrega a obrigação Nonzero(líder):
   * medição pinou que a rota quadrática publicava raízes com ~2 em condições VAZIAS. */
  if (symbols.empty() && !contains_numeric_approximate_leaf((*coeffs)[2]))
    return Assumptions{};   // lider sem parâmetros nem aproximação: sem valor degenerado pendente
  Assumptions conditions;
  return conditions.with(detail::nonzero_canonical((*coeffs)[2]));
}

// [F1-2] Caso degenerado grau-1 da Bhaskara formal: A·x+B=0 com A símbolo livre ⇒ raiz única
// (-B)/A sob Nonzero(A) publicada. Fora do caso (grau≠1 ou lider zero/ausente) nullopt —
// o chamador preserva a ausência anterior intacta (decisão documentada no hpp).
std::optional<ParametricLinearRoot> parametric_linear_root(const Expression& expr,
                                                          const Expression& var) {
  /* [DESIG-FASE2/REUSE — arbitragem do dono] A extração afim a·v+b agora tem DONO ÚNICO em
   * internal/linear_form.hpp (fusões REUSE/CANON 51ec302: nenhuma segunda verdade aritmética).
   * Este sítio mantém APENAS sua camada semântica: root=(-b)/A + condições nonzero(líder);
   * comportamento observável IDÊNTICO ao leitor histórico (read_param_add_coeffs → slots), mesma
   * decomposição/montagem/ordem — pinado byte-a-byte pela suíte solver (rotas exp/log/Bhaskara). */
  const auto form = internal::linear_form(expr, var);
  if (!form) return std::nullopt;   // grau≠0/1, material com a variável ou expoente fora: ausência
  const Expression leading = form->coeff.is_null() ? Expression() : form->coeff;
  if (leading.is_null() || is_rational_zero(leading)) return std::nullopt;   // degenerado: ausência
  const Expression b = form->rest.is_null() ? number(0) : form->rest;          // SOLV-001: B ausente = 0
  ParametricLinearRoot result;
  result.root = (-b) / leading;
  const std::vector<Expression> symbols =
      collect_symbol_leaves(leading);   // líder com símbolo livre ⇒ caso degenerado possível
  /* [FOLLOW-UP/nonzero-pivô] ~payload também exige a obrigação: double opaco não prova ≠0. */
  if (!symbols.empty() || contains_numeric_approximate_leaf(leading))
    result.conditions = result.conditions.with(detail::nonzero_canonical(leading));
  return result;
}

namespace {

/**
 * @details Converte um polinômio canônico univariado em polinômio denso em grau crescente, rejeitando monômios com outro átomo ou expoente fora do domínio.
 * @param poly polinômio canônico
 * @param var_key chave do único átomo permitido
 * @return coeficientes densos aparados, ou nullopt para monômio paramétrico ou expoente fora do domínio.
 */
std::optional<DensePoly> dense_univariate_from(const CanonPoly& poly, const std::string& var_key) {
  DensePoly coeffs;
  for (const auto& [mono, coeff] : poly) {
    if (mono.empty()) {
      coeffs.resize(std::max(coeffs.size(), static_cast<std::size_t>(1)), Rational{});
      coeffs[0] = canon_rat_add(coeffs[0], coeff);
      continue;
    }
    // [ALLOC-R1] borda string<->id via tabela inversa do interner.
    if (mono.size() != 1 || atom_key_text(mono[0].first) != var_key)
      return std::nullopt;   // outro átomo: parametrico
    const long long degree = mono[0].second;
    if (degree < 0 || degree > 1024) return std::nullopt;
    coeffs.resize(static_cast<std::size_t>(degree) + 1, Rational{});
    coeffs[static_cast<std::size_t>(degree)] =
        canon_rat_add(coeffs[static_cast<std::size_t>(degree)], coeff);
  }
  while (!coeffs.empty() && coeffs.back().is_zero()) coeffs.pop_back();
  return coeffs;
}

}  // namespace

namespace {

/**
 * @details Calcula o grau exato de uma expressão em uma variável por varredura barata sobre somas, produtos e potências de expoente inteiro não negativo.
 * @param expr expressão a medir
 * @param var variável do grau
 * @return grau exato, ou nullopt quando o grau é desconhecido; nunca rejeita por palpite.
 */
std::optional<std::size_t> exact_degree_in_var(const Expression& expr, const Expression& var) {
  constexpr std::size_t kDegreeSaturation = 100000;
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    std::size_t degree = 0;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
      const auto child = exact_degree_in_var(ast_arg_at(expr, ast_arg_i), var);
      if (!child) return std::nullopt;
      if (*child > degree) degree = *child;
    }
    return degree;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::size_t degree = 0;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
      const auto child = exact_degree_in_var(ast_arg_at(expr, ast_arg_i), var);
      if (!child) return std::nullopt;
      degree += *child;
      if (degree > kDegreeSaturation) return std::nullopt;  // saturou: desconhecido
    }
    return degree;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto exponent = ast_arg_at(expr, 1).try_rational();
    if (!exponent || !exponent->is_integer() || exponent->is_negative() ||
        !exponent->numerator().fits_long_long())
      return std::nullopt;
    const auto base_degree = exact_degree_in_var(ast_arg_at(expr, 0), var);
    if (!base_degree) return std::nullopt;
    const std::size_t e = static_cast<std::size_t>(exponent->numerator().to_long_long());
    if (e > kDegreeSaturation || *base_degree > kDegreeSaturation ||
        e * *base_degree > kDegreeSaturation)
      return std::nullopt;
    return e * *base_degree;
  }
  if (expr.type() == identity_of(AtomicNodeType::Symbol)) return expr_equal(expr, var) ? std::size_t{1} : std::size_t{0};
  if (expr.type() == identity_of(NumericNodeType::Rational) || expr.type() == identity_of(AtomicNodeType::Constant) ||
      expr.type() == identity_of(NumericNodeType::Extended))
    return std::size_t{0};
  return std::nullopt;  // Fn e demais cabeçalhos: grau desconhecido
}

}  // namespace

/**
 * @details Normaliza uma expressão como polinômio univariado na variável dada, com parada precoce quando o grau exato conhecido passa do teto.
 * @param expr expressão a normalizar
 * @param var variável do polinômio
 * @param assumptions hipóteses sobre parâmetros
 * @param max_degree teto de grau; ilimitado por padrão
 * @return coeficientes densos, ou nullopt quando o grau passa do teto ou a forma não é polinomial na variável.
 */
std::optional<DensePoly> univariate_coeffs(const Expression& expr, const Expression& var,
                                           const Assumptions& assumptions, std::size_t max_degree) {
  if (max_degree != std::numeric_limits<std::size_t>::max()) {
    const auto degree = exact_degree_in_var(expr, var);
    if (degree && *degree > max_degree) return std::nullopt;  // teto estourado: sem canon_polynomial
  }
  CanonBudget budget{4096};
  const auto var_key = canon_atom_key(var, budget);
  if (!var_key) return std::nullopt;
  const auto poly = canon_polynomial(expr, assumptions, budget);
  if (!poly) return std::nullopt;
  return dense_univariate_from(*poly, *var_key);
}

namespace {

// [F1-1] Teto honesto de coleta de denominadores (padrão kMaxPoleConditions do core de cálculo):
// estourado ⇒ ausência por recurso, NUNCA lista truncada disfarçada de domínios completos.
constexpr std::size_t kMaxRationalDenominators = 64;

/**
 * @details Coleta genericamente as bases de potências de expoente inteiro negativo na árvore, deduplicadas em ordem de primeira aparição, como denominadores originais.
 * @param node árvore a percorrer
 * @return bases coletadas, ou nullopt quando o teto de denominadores é estourado.
 */
std::optional<std::vector<Expression>> collect_denominator_pow_bases(const Expression& node) {
  std::vector<Expression> out;
  if (node.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(node) == 2) {
    const auto exponent = ast_arg_at(node, 1).try_rational();
    if (exponent && exponent->is_integer() && exponent->is_negative()) {
      const Expression base = ast_arg_at(node, 0);   // cópia: args() devolve vetor temporário
      const bool seen = std::find(out.begin(), out.end(), base) != out.end();
      if (!seen) {
        if (out.size() >= kMaxRationalDenominators) return std::nullopt;
        out.push_back(base);
      }
    }
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const auto sub = collect_denominator_pow_bases(ast_arg_at(node, ast_arg_i));
    if (!sub) return std::nullopt;
    out.insert(out.end(), sub->begin(), sub->end());
  }
  // dedup GLOBAL entre níveis: bases coletadas nos filhos já cobrem os níveis abaixo;
  // o chamador dedup por primeira aparição é preservado por este filtro final.
  std::vector<Expression> deduped;
  for (const Expression& base : out)
    if (std::find(deduped.begin(), deduped.end(), base) == deduped.end()) deduped.push_back(base);
  return deduped;
}

}  // namespace

std::optional<RationalEquationForm> rational_equation_form(const Expression& difference,
                                                           const Expression& var) {
  CanonBudget budget{4096};
  const auto var_key = canon_atom_key(var, budget);
  if (!var_key) return std::nullopt;
  const auto denominators = collect_denominator_pow_bases(difference);
  if (!denominators) return std::nullopt;   // teto estourado: ausência honesta, nunca truncamento
  RationalEquationForm result;
  result.denominators = *denominators;
  for (const Expression& denom : result.denominators)
    if (is_rational_zero(denom)) result.zero_denominator = true;   // domínio vazio por construção
  const auto form = canon_rational_form(difference, Assumptions{}, budget);
  if (!form || canon_is_zero(form->den)) return result;   // não redutível: o chamador decide
  result.numerator = dense_univariate_from(form->num, *var_key);
  return result;
}

// Horner e deflação por raiz delegam a densepoly (dono único das duas recorrências);
// deflate_by_root preserva o contrato local: nullopt quando o resto não é EXATAMENTE zero
// e aparagem de coeficientes líderes nulos no quociente.
Rational poly_value(const DensePoly& poly, const Rational& x) { return densepoly::horner(poly, x); }

std::optional<DensePoly> deflate_by_root(DensePoly poly, const Rational& root) {
  if (poly.size() < 2 || !poly_value(poly, root).is_zero()) return std::nullopt;
  DensePoly result = densepoly::ruffini_deflate(poly, root);
  while (!result.empty() && result.back().is_zero()) result.pop_back();
  return result;
}

// --- [SLD-03] Normalizacao e parts de RootOf --------------------------------------

std::optional<DensePoly> normalize_monic(DensePoly poly) {
  while (!poly.empty() && poly.back().is_zero()) poly.pop_back();
  if (poly.empty()) return std::nullopt;                 // polinomio identicamente nulo
  const auto factor = canon_rat_div(Rational{1}, poly.back());   // 1/lider: torna o novo lider == 1
  if (!factor) return std::nullopt;
  for (auto& coeff : poly) coeff = canon_rat_mul(coeff, *factor);
  while (!poly.empty() && poly.back().is_zero()) poly.pop_back();
  return poly;
}

std::optional<RootOfParts> root_of_parts(const Expression& node) {
  if (node.is_null() || node.type() != identity_of(AlgebraicNodeType::RootOf)) return std::nullopt;
  if (ast_arg_count(node) != 2 || ast_arg_at(node, 0).is_null()) return std::nullopt;
  const auto index = ast_arg_at(node, 1).try_rational();
  if (!index || !index->is_integer() || !index->numerator().fits_long_long())
    return std::nullopt;   // indice exige literal integral exato (invariante do no)
  RootOfParts parts;
  parts.polynomial = ast_arg_at(node, 0);
  parts.index = index->numerator().to_long_long();
  return parts;
}

namespace {

/**
 * @details Extrai o único símbolo livre de um polinômio, quando há exatamente um.
 * @param polynomial polinômio a inspecionar
 * @return único símbolo livre, ou nullopt quando há zero ou mais de um (ambiguidade nunca resolvida por palpite).
 */
std::optional<Expression> single_free_symbol(const Expression& polynomial) {
  std::vector<Expression> symbols;
  collect_symbol_nodes(polynomial, [&symbols](const Expression& symbol) {
    for (const Expression& seen : symbols)
      if (seen == symbol) return;
    symbols.push_back(symbol);
  });
  if (symbols.size() != 1) return std::nullopt;   // ambiguo/parametrico: ausencia honesta
  return symbols.front();
}

}  // namespace

std::optional<long long> root_of_degree(const Expression& node) {
  const auto parts = root_of_parts(node);
  if (!parts) return std::nullopt;
  const auto var = single_free_symbol(parts->polynomial);
  if (!var) return std::nullopt;
  const auto coeffs = univariate_coeffs(parts->polynomial, *var, Assumptions{});
  if (!coeffs || coeffs->empty()) return std::nullopt;
  return static_cast<long long>(coeffs->size()) - 1;
}

PolynomialResidue rational_residual_status(const Expression& expr, const Expression& var,
                                           const Rational& candidate) {
  const auto coeffs = univariate_coeffs(expr, var, Assumptions{});
  if (!coeffs) return PolynomialResidue::Undecided;
  return poly_value(*coeffs, candidate).is_zero() ? PolynomialResidue::IsZero
                                                  : PolynomialResidue::IsNonZero;
}

RootOfComparison compare_root_of_families(const Expression& left, const Expression& right) {
  const auto lhs = root_of_parts(left);
  const auto rhs = root_of_parts(right);
  if (!lhs || !rhs) return RootOfComparison::Undecided;
  const auto lhs_var = single_free_symbol(lhs->polynomial);
  const auto rhs_var = single_free_symbol(rhs->polynomial);
  if (!lhs_var || !rhs_var) return RootOfComparison::Undecided;
  const auto lhs_poly = univariate_coeffs(lhs->polynomial, *lhs_var, Assumptions{});
  const auto rhs_poly = univariate_coeffs(rhs->polynomial, *rhs_var, Assumptions{});
  if (!lhs_poly || !rhs_poly) return RootOfComparison::Undecided;
  const auto lhs_monic = normalize_monic(*lhs_poly);
  const auto rhs_monic = normalize_monic(*rhs_poly);
  if (!lhs_monic || !rhs_monic) return RootOfComparison::Undecided;
  if (*lhs_monic != *rhs_monic) return RootOfComparison::Different;   // familias distintas (PROVA)
  return lhs->index == rhs->index ? RootOfComparison::Identical
                                  : RootOfComparison::SamePolynomial;
}

}  // namespace solver_detail

// --- corpos inline extraídos do header (declarações ficam no .hpp) ---
namespace solver_detail {

std::optional<Rational> exact_sqrt(const Rational& value) {
  return detail::exact_sqrt(value);
}

Integer isqrt_floor(const Integer& value) { return detail::isqrt_floor(value); }

}  // namespace solver_detail
}  // namespace symmath