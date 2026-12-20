// solve_detail.cpp — implementacao das primitivas polinomiais. Ver solve_detail.hpp.
#include "internal/ast_args.hpp"
#include "internal/linear_form.hpp"   /* [DESIG-FASE2/REUSE] dono único da leitura afim a·v+b */
#include "solver/solve_detail.hpp"

#include <algorithm>

#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"
#include "internal/small_sort.hpp"
#include "internal/nonzero_canon.hpp"   /* [CANON-NONZERO] forma canônica do sujeito nonzero(...) */
#include "symmath/algebra/simplify.hpp"  // full_simplify: guard de raiz tripla paramétrica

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
  const auto root = exact_sqrt(radicand);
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

// re ± term sem numeral espurio: re == 0 devolve o termo direto (com sinal quando pedido).
Expression combine_signed(const Rational& real_part, const Expression& term, bool plus) {
  const Expression base = canon_rat_expr(real_part);
  if (base == number(0)) return plus ? term : -term;
  return plus ? base + term : base - term;
}

// Par conjugado em forma complex_number: o slot im guarda o COEFICIENTE REAL (contrato
// complex.hpp "ambas REAIS"; gr-X01 cross-domain). Literal vira Rational canônico negativo;
// símbolo-genérico usa o operador de sinal existente (forma estrutural consistente com o resto).
std::vector<Expression> conjugate_pair(const Expression& re_expr, const Expression& imag) {
  const Expression neg_imag = imag.type() == NodeType::Rational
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
  const auto square = exact_sqrt(disc);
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
bool mentions(const Expression& node, const Expression& var) {
  if (node == var) return true;
  for (const Expression& child : node.args())
    if (mentions(child, var)) return true;
  return false;
}

// Le UM somaendo como coeff*x^k com k ∈ {0,1,2}: fatores iguais a var acumulam grau; o resto
// vira coeficiente. Nullopt quando o fator foge do polinomio (expoente nao-inteiro/negativo,
// grau > 2) ou quando o coeficiente reintroduz var — ausencia honesta, nunca palpite.
std::optional<std::pair<long long, Expression>> read_x_term(const Expression& term,
                                                            const Expression& var,
                                                            long long max_degree = 2) {
  std::vector<Expression> factors;
  if (term.type() == NodeType::Mul) canon_flatten(term, NodeType::Mul, factors);
  else factors.push_back(term);
  long long degree = 0;
  std::vector<Expression> coefficient;
  for (const Expression& factor : factors) {
    if (factor == var) { ++degree; continue; }
    const bool x_power = factor.type() == NodeType::Pow && ast_arg_at(factor, 0) == var;
    if (x_power) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (!exponent || !exponent->is_integer()) return std::nullopt;
      degree += exponent->numerator().to_long_long();
      if (degree < 0) return std::nullopt;
      continue;
    }
    coefficient.push_back(factor);
  }
  if (degree > max_degree) return std::nullopt;
  Expression coeff = coefficient.empty() ? number(1)
                       : coefficient.size() == 1 ? coefficient.front()
                                                : make_mul(coefficient);
  if (mentions(coeff, var)) return std::nullopt;
  return std::make_pair(degree, coeff);
}

bool is_rational_one(const Expression& value) {
  return value.type() == NodeType::Rational && value.rational_value() == Rational{1};
}

// Termo estruturalmente nulo (0 puro ou produto com fator literal zero em QUALQUER profundidade
// aninhada — push_operand preserva Mul{Mul{0,x},x}): nao vaza para os coeficientes como espurio
// "-0" nem contamina o slot de lider quando o equation vem de lhs - rhs.
bool is_zero_term(const Expression& term) {
  if (term.type() == NodeType::Rational) return term.rational_value().is_zero();
  if (term.type() == NodeType::Mul) {
    std::vector<Expression> factors;
    canon_flatten(term, NodeType::Mul, factors);
    for (const Expression& factor : factors)
      if (factor.type() == NodeType::Rational && factor.rational_value().is_zero()) return true;
  }
  return false;
}

// SLD-07 — DISTRIBUIÇÃO ESTRUTURAL de somas/produtos/potências em monômios (grau ≤ 2) com
// coeficientes livres de var. Mecanismo: convolução por fator; expoente inteiro não-negativo
//iterado até k_max_power_exponent (teto declarado contra auto-multiplicação sem fim). Boundary
// da regra: grau > 2, expoente fora de Z≥0 e folha que menciona var fora de var^k ⇒ nullopt —
// ausencia honesta, jamais palpite nem pattern-matching de forma famosa (anti-SOLV-003).
using Monomials = std::vector<std::pair<long long, std::vector<Expression>>>;

constexpr long long k_max_power_exponent = 64;

std::optional<Monomials> read_poly_monomials(const Expression& node, const Expression& var,
                                             long long max_degree = 2);

std::optional<Monomials> convolve_monomials(const Monomials& left, const Monomials& right,
                                            long long max_degree = 2) {
  Monomials product;
  for (const auto& l : left)
    for (const auto& r : right) {
      if (l.first + r.first > max_degree) return std::nullopt;
      std::vector<Expression> factors = l.second;
      factors.insert(factors.end(), r.second.begin(), r.second.end());
      product.emplace_back(l.first + r.first, std::move(factors));
    }
  return product;
}

std::optional<Monomials> read_power_monomials(const Expression& node, const Expression& var,
                                             long long max_degree = 2) {
  const auto exponent = ast_arg_at(node, 1).try_rational();
  if (!exponent || !exponent->is_integer() || exponent->is_negative()) return std::nullopt;
  const long long n = exponent->numerator().to_long_long();
  if (n > k_max_power_exponent) return std::nullopt;
  const auto base = read_poly_monomials(ast_arg_at(node, 0), var, max_degree);
  if (!base) return std::nullopt;
  Monomials power{{{0, {}}}};
  for (long long i = 0; i < n; ++i) {
    const auto next = convolve_monomials(power, *base, max_degree);
    if (!next) return std::nullopt;
    power = std::move(*next);
  }
  return power;
}

std::optional<Monomials> read_product_monomials(const Expression& node, const Expression& var,
                                               long long max_degree = 2) {
  std::vector<Expression> factors;
  canon_flatten(node, NodeType::Mul, factors);
  Monomials product{{{0, {}}}};
  for (const Expression& factor : factors) {
    const auto read = read_poly_monomials(factor, var, max_degree);
    if (!read) return std::nullopt;
    const auto next = convolve_monomials(product, *read, max_degree);
    if (!next) return std::nullopt;
    product = std::move(*next);
  }
  return product;
}

std::optional<Monomials> read_poly_monomials(const Expression& node, const Expression& var,
                                             long long max_degree) {
  if (node.type() == NodeType::Add) {
    std::vector<Expression> parts;
    canon_flatten(node, NodeType::Add, parts);
    Monomials sum;
    for (const Expression& part : parts) {
      const auto read = read_poly_monomials(part, var, max_degree);
      if (!read) return std::nullopt;
      sum.insert(sum.end(), read->begin(), read->end());
    }
    return sum;
  }
  if (node.type() == NodeType::Mul) return read_product_monomials(node, var, max_degree);
  if (node.type() == NodeType::Pow && ast_arg_count(node) == 2)
    return read_power_monomials(node, var, max_degree);
  if (node == var) return Monomials{{{1, {}}}};
  if (!mentions(node, var)) return Monomials{{{0, {node}}}};
  return std::nullopt;
}

// Le UM somaendo como lista de monомios: caminho LEGADO primeiro (arvores pre-existentes saem
// byte-identicas — determinismo C1); so quando ele recusa a distribuicao estrutural entra,
// fechando a familia fatoreada (x-a)^2+b etc. sem alterar nenhum desfecho anterior.
std::optional<std::vector<std::pair<long long, Expression>>> term_monomials(
    const Expression& term, const Expression& var, long long max_degree = 2) {
  if (const auto single = read_x_term(term, var, max_degree))
    return std::vector<std::pair<long long, Expression>>{{single->first, single->second}};
  const auto distributed = read_poly_monomials(term, var, max_degree);
  if (!distributed) return std::nullopt;
  std::vector<std::pair<long long, Expression>> monomials;
  for (const auto& [degree, factors] : *distributed)
    monomials.emplace_back(degree, factors.empty()   ? number(1)
                                                   : factors.size() == 1 ? factors.front()
                                                                         : make_mul(factors));
  return monomials;
}

// Coeficientes [C, B, A] crescente como Expressões livres de var (null == coeficiente AUSENTE
// ⇒ zero; nunca unidade — regressão SOLV-001). Nullopt fora da leitura parametrica quadratica.
std::optional<std::vector<Expression>> read_param_coeffs(const Expression& expr,
                                                        const Expression& var,
                                                        std::size_t max_degree = 2) {
  std::vector<Expression> terms;
  canon_flatten(expr, NodeType::Add, terms);
  std::vector<Expression> coeffs(max_degree + 1);  // grau crescente; null == coeficiente zero ausente
  for (const Expression& term : terms) {
    if (is_zero_term(term)) continue;
    const auto monomials = term_monomials(term, var);
    if (!monomials) return std::nullopt;
    for (const auto& [degree, coeff] : *monomials) {
      if (degree > static_cast<long long>(max_degree)) return std::nullopt;
      Expression& slot = coeffs[static_cast<std::size_t>(degree)];
      slot = slot.is_null() ? coeff : make_add({slot, coeff});
    }
  }
  return coeffs;
}

// Leitura paramétrica de grau exatamente 3 (Cardano paramétrico): distribui termos
// fatorados (x-a)^3, (x-a)(x-b)(x-c) via term_monomials com teto 3.
std::optional<std::vector<Expression>> read_param_cubic_coeffs(const Expression& expr,
                                                              const Expression& var) {
  std::vector<Expression> terms;
  canon_flatten(expr, NodeType::Add, terms);
  std::vector<Expression> coeffs(4);  // grau crescente; null == coeficiente zero ausente
  for (const Expression& term : terms) {
    if (is_zero_term(term)) continue;
    const auto monomials = term_monomials(term, var, 3);
    if (!monomials) return std::nullopt;
    for (const auto& [degree, coeff] : *monomials) {
      Expression& slot = coeffs[static_cast<std::size_t>(degree)];
      slot = slot.is_null() ? coeff : make_add({slot, coeff});
    }
  }
  return coeffs;
}

bool is_structural_zero(const Expression& value) {
  return value.type() == NodeType::Rational && value.rational_value().is_zero();
}

// Pecas compartilhadas de Bhaskara: denominador 2A e termo cruzado 4AC — fonte unica da
// montagem de literais (sem segunda verdade entre formula e discriminante B^2-4AC).
struct BhaskaraParts {
  Expression denominator;
  Expression cross;
};

// Funde todos os fatores racionais de um produto em UM fator Rational (preserva a ordem dos
// não-racionais). Evita árvores como mul(2, mul(11/10, mul(4, mul(-1, a)))): o denominador
// 2A e o termo cruzado 4AC nascem já fundidos (ex.: mul(11/5, ...) e mul(-4, a)).
Expression rationalize_product(const Expression& expr) {
  if (expr.type() != NodeType::Mul) return expr;
  std::vector<Expression> factors;
  canon_flatten(expr, NodeType::Mul, factors);
  Rational product{1};
  std::vector<Expression> others;
  for (const Expression& factor : factors) {
    if (factor.type() == NodeType::Rational) {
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

// Nega sem introduzir numeral espúrio: racional nega no valor; produto nega o fator racional
// fundido (mul(-4, a) -> mul(4, a)); demais formas ganham um único mul(-1, ...).
Expression negate_clean(const Expression& expr) {
  if (expr.type() == NodeType::Rational)
    return canon_rat_expr(canon_rat_neg(expr.rational_value()));
  if (expr.type() == NodeType::Mul) {
    std::vector<Expression> factors;
    canon_flatten(expr, NodeType::Mul, factors);
    for (Expression& factor : factors) {
      if (factor.type() == NodeType::Rational) {
        factor = canon_rat_expr(canon_rat_neg(factor.rational_value()));
        return rationalize_product(make_mul(factors));
      }
    }
  }
  return make_mul({number(-1), expr});
}

// Divide por denominador racional via fator recíproco único (mul(1/2, radical), não
// pow(mul(2,11/10),-1)); denominador não-racional segue pela divisão estrutural.
Expression divide_by(const Expression& expr, const Expression& denominator) {
  if (denominator.type() == NodeType::Rational) {
    if (denominator.rational_value() == Rational{1}) return expr;
    const auto reciprocal = canon_rat_div(Rational{1}, denominator.rational_value());
    if (reciprocal)
      return rationalize_product(make_mul({canon_rat_expr(*reciprocal), expr}));
  }
  return expr / denominator;
}

// √D com extração de fator quadrado RACIONAL: √((4·a)) vira 2·√a (signed_sqrt já extrai o
// quadrado do racional); √D com D racional negativo ou sem fator quadrado fica formal.
Expression simplified_sqrt(const Expression& disc) {
  if (disc.type() == NodeType::Rational) {
    if (disc.rational_value().is_negative()) return sqrt(disc);
    if (const auto root = signed_sqrt(Rational{1}, disc.rational_value())) return *root;
    return sqrt(disc);
  }
  if (disc.type() == NodeType::Mul) {
    std::vector<Expression> factors;
    canon_flatten(disc, NodeType::Mul, factors);
    Rational product{1};
    std::vector<Expression> others;
    for (const Expression& factor : factors) {
      if (factor.type() == NodeType::Rational) {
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
        if (root->type() == NodeType::Rational) {
          const Expression rest = others.size() == 1 ? others.front() : make_mul(others);
          return make_mul({*root, sqrt(rest)});
        }
        return sqrt(rationalize_product(disc));
      }
    }
  }
  return sqrt(disc);
}

// √D / den com den racional: dobra den² DENTRO do radicando (√D/den = √(D/den²)),
// um único radical: sqrt(22a/5) / (11/5) vira sqrt(10a/11), não 5/11 * sqrt(22a/5).
Expression sqrt_over_rational_denominator(const Expression& disc,
                                          const Expression& denominator) {
  if (denominator.type() != NodeType::Rational || denominator.rational_value().is_zero())
    return divide_by(simplified_sqrt(disc), denominator);
  const Rational den = denominator.rational_value();
  const Rational den_sq = canon_rat_mul(den, den);
  if (disc.type() == NodeType::Rational) {
    if (const auto q = canon_rat_div(disc.rational_value(), den_sq))
      return simplified_sqrt(canon_rat_expr(*q));
    return divide_by(simplified_sqrt(disc), denominator);
  }
  if (disc.type() == NodeType::Mul) {
    if (const auto reciprocal_sq = canon_rat_div(Rational{1}, den_sq))
      return simplified_sqrt(rationalize_product(make_mul({disc, canon_rat_expr(*reciprocal_sq)})));
  }
  return divide_by(simplified_sqrt(disc), denominator);
}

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

// Par Bhaskara formal (−B ∓ √(B²−4AC))/(2A) em ordem deterministica (- primeiro, depois +),
// com literais neutros/ausentes FORA da arvore: sem numeral espurio do tipo mul(2,1) ou
// mul(mul(4,a),1), sem termo "0 -" quando B = 0, e com fator quadrado extraído do radicando.
std::vector<Expression> bhaskara_pair_from(const BhaskaraParts& parts, const Expression& b) {
  const Expression disc = is_structural_zero(b) ? negate_clean(parts.cross) : b * b - parts.cross;
  const Expression radical = simplified_sqrt(disc);
  if (is_structural_zero(b)) {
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
  const auto coeffs = read_param_coeffs(expr, var);
  if (!coeffs) return std::nullopt;
  const Expression& leading = (*coeffs)[2];
  // Grau exatamente 2 com lider estruturalmente nao-nulo: simbolo livre e tratado como parametro
  // GENERICO (formula formal). Lider literal zero => equacao degenerada: ausencia preservada.
  if (leading.is_null() || is_structural_zero(leading)) return std::nullopt;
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

// Folhas Symbol livres em ordem de primeira aparicao (coeficientes polinomiais nao escondem
// atomos; racionais/literais contribuem nada).
void collect_symbol_leaves(const Expression& node, std::vector<Expression>& out) {
  if (node.type() == NodeType::Symbol) {
    if (std::find(out.begin(), out.end(), node) == out.end()) out.push_back(node);
    return;
  }
  for (const Expression& child : node.args()) collect_symbol_leaves(child, out);
}

/* [FOLLOW-UP/nonzero-pivô] Payload da ilha (~D29) também PODE ser zero — double opaco não prova
 * não-nulidade por aritmética como o racional prova. Onde a emissão de Nonzero(líder) dependia só
 * de símbolos livres, um pivô APROXIMADO escapava da obrigação (assimetria medida com a família de
 * zeros trig, que já emitia nonzero(slope)). Este colisor cobre os nós Numeric para o MESMO gate. */
bool contains_numeric_leaf(const Expression& node) {
  if (node.type() == NodeType::Numeric) return true;
  for (const Expression& child : node.args())
    if (contains_numeric_leaf(child)) return true;
  return false;
}

// Conditions da classificacao real: cada Symbol livre dos coeficientes DEVE ser Real declarado
// (D ≷ 0 pressoe corpo REAL) e vai publicado em real(...). Falta alguma => false (ausencia).
bool real_coefficient_conditions(const std::vector<Expression>& coeffs,
                                 const Assumptions& assumptions, Assumptions* conditions) {
  std::vector<Expression> symbols;
  for (const Expression& coeff : coeffs)
    if (!coeff.is_null()) collect_symbol_leaves(coeff, symbols);
  for (const Expression& sym : symbols) {
    if (!assumptions.has_real(sym)) return false;
    *conditions = conditions->with(real(sym));
  }
  return true;
}

// Contribui Nonzero(lider) SOMENTE quando o lider menciona simbolo livre: lider racional
// nao-nulo ja e nao-nulo por aritmetica — sem hypothesis espuria exigida nem publicada.
bool leading_nonzero_condition(const Expression& leading, const Assumptions& assumptions,
                               Assumptions* conditions) {
  std::vector<Expression> symbols;
  collect_symbol_leaves(leading, symbols);
  if (symbols.empty()) return true;
  if (!assumptions.has_nonzero(leading)) return false;
  // [CANON-NONZERO] publica a forma canônica dos zeros do líder (b^e -> b); o portão acima
  // continua lendo a forma DECLARADA pelo chamador (hipóteses não são reescritas aqui).
  *conditions = conditions->with(detail::nonzero_canonical(leading));
  return true;
}

// Um lado da claim normalizado como CanonPoly (literal zero => polinomio nulo).
std::optional<CanonPoly> canon_side(const Expression& side, const Assumptions& assumptions) {
  if (is_zero_term(side)) return CanonPoly{};
  CanonBudget budget{4096};
  return canon_polynomial(side, assumptions, budget);
}

// Veredito de UMA item: D ≷/= 0 modulo normalizacao polinomial nos dois lados (orientacao
// invertida aceita: greater(0, D) e less(D, 0) provam ambos D < 0).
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
    default:
      break;
  }
  return std::nullopt;
}

// Casus do discriminante: D ≡ 0 fecha raiz dupla SEM claim externa; fora disso exige a claim
// Greater/Less/Equal declarada. Sem nenhuma aplicavel => nullopt (status quo formal+Unknown).
std::optional<CasusMatch> casus_for(const CanonPoly& disc, const Assumptions& assumptions) {
  if (canon_is_zero(disc)) return CasusMatch{DiscCasus::Zero, Assumption{}, false};
  for (const Assumption& item : assumptions.items()) {
    const auto matched = casus_of_item(item, disc, assumptions);
    if (matched) return matched;
  }
  return std::nullopt;
}

// Raizes fechadas por casus: D>0 par generico de Bhaskara; D=0 raiz dupla −B/(2A); D<0 par
// conjugado Complex cujo slot im carrega o COEFICIENTE REAL ±√(−D)/(2A) (contrato complex).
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
  const auto coeffs = read_param_coeffs(expr, var);
  if (!coeffs) return std::nullopt;
  const Expression& leading = (*coeffs)[2];
  if (leading.is_null() || is_structural_zero(leading)) return std::nullopt;
  Assumptions base_conditions;
  if (!real_coefficient_conditions(*coeffs, assumptions, &base_conditions)) return std::nullopt;
  if (!leading_nonzero_condition(leading, assumptions, &base_conditions)) return std::nullopt;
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
  const auto coeffs = read_param_coeffs(expr, var);
  if (!coeffs) return std::nullopt;
  std::vector<Expression> symbols;
  collect_symbol_leaves((*coeffs)[2], symbols);
  /* [FOLLOW-UP/nonzero-pivô] líder com payload ~ também carrega a obrigação Nonzero(líder):
   * medição pinou que a rota quadrática publicava raízes com ~2 em condições VAZIAS. */
  if (symbols.empty() && !contains_numeric_leaf((*coeffs)[2]))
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
   * comportamento observável IDÊNTICO ao leitor histórico (read_param_coeffs → slots), mesma
   * decomposição/montagem/ordem — pinado byte-a-byte pela suíte solver (rotas exp/log/Bhaskara). */
  const auto form = internal::linear_form(expr, var);
  if (!form) return std::nullopt;   // grau≠0/1, material com a variável ou expoente fora: ausência
  const Expression leading = form->coeff.is_null() ? Expression() : form->coeff;
  if (leading.is_null() || is_structural_zero(leading)) return std::nullopt;   // degenerado: ausência
  const Expression b = form->rest.is_null() ? number(0) : form->rest;          // SOLV-001: B ausente = 0
  ParametricLinearRoot result;
  result.root = (-b) / leading;
  std::vector<Expression> symbols;
  collect_symbol_leaves(leading, symbols);   // líder com símbolo livre ⇒ caso degenerado possível
  /* [FOLLOW-UP/nonzero-pivô] ~payload também exige a obrigação: double opaco não prova ≠0. */
  if (!symbols.empty() || contains_numeric_leaf(leading))
    result.conditions = result.conditions.with(detail::nonzero_canonical(leading));
  return result;
}

// Cardano paramétrico: ver contrato em solve_detail.hpp. Depressão x = t - shift com
// shift = B/3A; p = (3AC - B²)/3A², q = (2B³ - 9ABC + 27A²D)/27A³.
std::optional<ParametricPolynomialRoots> parametric_cubic_roots(const Expression& expr,
                                                          const Expression& var) {
  const auto coeffs = read_param_cubic_coeffs(expr, var);
  if (!coeffs || coeffs->size() != 4) return std::nullopt;
  const Expression& leading = (*coeffs)[3];
  if (leading.is_null() || is_structural_zero(leading)) return std::nullopt;  // degenerado
  const auto coeff_or_zero = [&](std::size_t index) {
    return (*coeffs)[index].is_null() ? number(0) : (*coeffs)[index];
  };
  const Expression d = coeff_or_zero(0), c = coeff_or_zero(1);
  const Expression b = coeff_or_zero(2), a = leading;
  // Simplifica os polinômios em parâmetros (dobra mul(2,0)/mul(3,1) etc.); u/v abaixo
  // herdam a forma limpa sem que simplify toque na raiz cúbica.
  const Expression shift = simplify(b / (number(3) * a));
  const Expression p = simplify((number(3) * a * c - b * b) / (number(3) * a * a));
  const Expression q = simplify((number(2) * b * b * b - number(9) * a * b * c + number(27) * a * a * d) /
                                (number(27) * a * a * a));
  ParametricPolynomialRoots result;
  std::vector<Expression> symbols;
  collect_symbol_leaves(leading, symbols);
  if (!symbols.empty() || contains_numeric_leaf(leading))
    result.conditions = result.conditions.with(detail::nonzero_canonical(leading));
  const auto is_zero_rational = [](const Expression& value) {
    const auto rational = full_simplify(value).try_rational();
    return rational && rational->is_zero();
  };
  if (is_zero_rational(p) && is_zero_rational(q)) {   // raiz tripla: t = 0
    result.roots.push_back(-shift);
    return result;
  }
  // Cúbica PURA a*x^3 + d = 0 (b = c = 0): raízes u, ωu, ω²u com u = (-d/a)^(1/3).
  // Ramo limpo: o Cardano genérico abaixo herda p/q de simplify(), que NÃO cancela
  // fatores simbólicos comuns (b/(3b) fica b*(3b)^(-1)) e gerava raízes monstruosas
  // que estouravam o orçamento do simplify do adaptador (solve(b*x^3-4.1) -> ResourceLimit).
  if (is_zero_rational(b) && is_zero_rational(c)) {
    if (is_zero_rational(d)) {
      result.roots.push_back(number(0));
      return result;
    }
    const Expression omega = complex_number(canon_rat_expr(Rational(-1, 2)), sqrt(number(3)) / number(2));
    const Expression omega2 = complex_number(canon_rat_expr(Rational(-1, 2)), -sqrt(number(3)) / number(2));
    const Expression u = make_pow(negate_clean(d) / a, canon_rat_expr(Rational(1, 3)));
    result.roots = {u, omega * u, omega2 * u};
    return result;
  }
  const Expression half_q = q / number(2);
  const Expression disc = half_q * half_q + pow(p / number(3), number(3));
  const Expression u = make_pow(-half_q + sqrt(disc), canon_rat_expr(Rational(1, 3)));
  const Expression v = simplify(-p / (number(3) * u));   // uv = -p/3 por construção (consistente)
  const Expression omega = complex_number(canon_rat_expr(Rational(-1, 2)), sqrt(number(3)) / number(2));
  const Expression omega2 = complex_number(canon_rat_expr(Rational(-1, 2)), -sqrt(number(3)) / number(2));
  result.roots = {(u + v) - shift, (omega * u + omega2 * v) - shift,
                  (omega2 * u + omega * v) - shift};
  return result;
}

// Quártico PAR paramétrico: A4*x^4 + A2*x^2 + A0 = 0 com coeficientes livres de var.
// Substituição y = x^2 reduz à Bhaskara paramétrica em y (sem resolvente cúbica);
// x = ±sqrt(y) por raiz y. Nullopt fora do caso (grau ímpar presente, grau < 4, lider zero).
std::optional<ParametricPolynomialRoots> parametric_even_quartic_roots(const Expression& expr,
                                                                  const Expression& var) {
  std::vector<Expression> terms;
  canon_flatten(expr, NodeType::Add, terms);
  std::vector<Expression> slot(3);  // [A0, A2, A4] por y = x^2
  for (const Expression& term : terms) {
    if (is_zero_term(term)) continue;
    const auto monomial = read_x_term(term, var, 4);
    if (!monomial || monomial->first % 2 != 0) return std::nullopt;
    Expression& target = slot[static_cast<std::size_t>(monomial->first / 2)];
    target = target.is_null() ? monomial->second : make_add({target, monomial->second});
  }
  const Expression& leading = slot[2];
  if (leading.is_null() || is_structural_zero(leading)) return std::nullopt;
  const Expression b = slot[1].is_null() ? number(0) : slot[1];
  const std::vector<Expression> y_coeffs{slot[0], slot[1], leading};
  const auto y_roots = bhaskara_pair_from(bhaskara_parts(y_coeffs), b);
  ParametricPolynomialRoots result;
  std::vector<Expression> symbols;
  collect_symbol_leaves(leading, symbols);
  if (!symbols.empty() || contains_numeric_leaf(leading))
    result.conditions = result.conditions.with(detail::nonzero_canonical(leading));
  for (const Expression& y : y_roots) {
    result.roots.push_back(sqrt(y));
    result.roots.push_back(-sqrt(y));
  }
  return result;
}

namespace {

// Conversão ÚNICA CanonPoly -> DensePoly monovar (grau crescente, grau <= 1024): nullopt quando
// algum monômio traz outro átomo (paramétrico) ou expoente fora do domínio. Compartilhada por
// univariate_coeffs (fluxo polinomial) e pela redução racional F1-1 — sem segunda verdade.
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

std::optional<DensePoly> univariate_coeffs(const Expression& expr, const Expression& var,
                                           const Assumptions& assumptions) {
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

// Coleta genérica (anti-SOLV-003): toda base de potência de expoente INTEIRO NEGATIVO na AST é
// um denominador original; dedup estrutural, ordem de primeira aparição, teto honesto.
void collect_denominator_bases(const Expression& node, std::vector<Expression>& out,
                               bool* overflow) {
  if (node.type() == NodeType::Pow && ast_arg_count(node) == 2) {
    const auto exponent = ast_arg_at(node, 1).try_rational();
    if (exponent && exponent->is_integer() && exponent->is_negative()) {
      const Expression base = ast_arg_at(node, 0);   // cópia: args() devolve vetor temporário
      const bool seen = std::find(out.begin(), out.end(), base) != out.end();
      if (!seen) {
        if (out.size() >= kMaxRationalDenominators) *overflow = true;
        else out.push_back(base);
      }
    }
  }
  for (const Expression& child : node.args()) collect_denominator_bases(child, out, overflow);
}

}  // namespace

std::optional<RationalEquationForm> rational_equation_form(const Expression& difference,
                                                           const Expression& var) {
  CanonBudget budget{4096};
  const auto var_key = canon_atom_key(var, budget);
  if (!var_key) return std::nullopt;
  std::vector<Expression> denominators;
  bool overflow = false;
  collect_denominator_bases(difference, denominators, &overflow);
  if (overflow) return std::nullopt;   // teto estourado: ausência honesta, nunca truncamento
  RationalEquationForm result;
  result.denominators = std::move(denominators);
  for (const Expression& denom : result.denominators)
    if (is_structural_zero(denom)) result.zero_denominator = true;   // domínio vazio por construção
  const auto form = canon_rational_form(difference, Assumptions{}, budget);
  if (!form || canon_is_zero(form->den)) return result;   // não redutível: o chamador decide
  result.numerator = dense_univariate_from(form->num, *var_key);
  return result;
}

Rational poly_value(const DensePoly& poly, const Rational& x) {
  Rational accumulator;
  for (long long index = static_cast<long long>(poly.size()) - 1; index >= 0; --index) {
    accumulator = canon_rat_add(canon_rat_mul(accumulator, x), poly[static_cast<std::size_t>(index)]);
  }
  return accumulator;
}

std::optional<DensePoly> deflate_by_root(DensePoly poly, const Rational& root) {
  if (poly.size() < 2) return std::nullopt;
  const std::size_t n = poly.size();
  // Sintetico de Ruffini em ordem DECRESCENTE (a unica direção estável da recorrência),
  // depois convertido de volta para grau crescente.
  std::vector<Rational> quotient(n - 1);
  quotient[0] = poly[n - 1];
  for (std::size_t step = 1; step < n - 1; ++step)
    quotient[step] = canon_rat_add(poly[n - 1 - step], canon_rat_mul(root, quotient[step - 1]));
  if (!poly_value(poly, root).is_zero()) return std::nullopt;   // resto deve ser EXATAMENTE zero
  DensePoly result(n - 1);
  for (std::size_t index = 0; index < n - 1; ++index)
    result[index] = quotient[n - 2 - index];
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
  if (node.is_null() || node.type() != NodeType::RootOf) return std::nullopt;
  const auto args = node.args();
  if (args.size() != 2 || args[0].is_null()) return std::nullopt;
  const auto index = args[1].try_rational();
  if (!index || !index->is_integer() || !index->numerator().fits_long_long())
    return std::nullopt;   // indice exige literal integral exato (invariante do no)
  RootOfParts parts;
  parts.polynomial = args[0];
  parts.index = index->numerator().to_long_long();
  return parts;
}

namespace {

// Unico atomo-Symbol livre de uma arvore polinomial (numero/Pow racional nao contam).
void collect_symbols(const Expression& node, std::vector<Expression>* symbols) {
  if (node.type() == NodeType::Symbol) {
    for (const Expression& seen : *symbols)
      if (seen == node) return;
    symbols->push_back(node);
    return;
  }
  for (const Expression& child : node.args()) collect_symbols(child, symbols);
}

std::optional<Expression> single_free_symbol(const Expression& polynomial) {
  std::vector<Expression> symbols;
  collect_symbols(polynomial, &symbols);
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
}  // namespace symmath