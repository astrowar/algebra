// Aritmetica complexa LITERAL em Q(i): fechamento de expressoes explicitamente construidas
// via complex_number/constant("I"), conjugado e modulo absolutos.
// Design completo e gaps justificados em docs/TODO.md §CPL (missao frente D).
//
// Politicas:
//   * so fecha operandos LITERAIS com partes racionais (Constant "I" conta como (0,1));
//     distribuicao com simbolos ((x+i)(x-i)=x^2+1) exige poly_canon em Q(i) — GAP D-complex-6;
//   * usa a aritmética canônica compartilhada (canon_rat_*, internal/poly_canon.hpp), sem segunda
//     verdade aritmetica — mesmo precedente de core/equivalence.cpp;
//   * saida na CONVENCAO DE PARTES: im != 0 vira complex_number(re, im) com im o COEFICIENTE
//     (o formatador acrescenta o 'i'; solver/solve_detail.cpp usa a mesma forma para k*i);
//   * Zero exceções: divisão por zero complexo e entrada inválida viram reject() (D8/D17).
#include "internal/ast_args.hpp"
#include "symmath/algebra/complex.hpp"

#include "internal/gauss_detail.hpp"   // DONA ÚNICA da aritmética Q(i) (Lote 1/§5.0)
#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/trap.hpp"

#include <cstddef>
#include <optional>
#include <vector>

namespace symmath {

namespace {

// Orçamento determinístico do percurso (mesma política de CanonBudget: esgotado = não reescreve).
// [COR-02] `truncated` registra que o percurso foi INTERROMPIDO por orçamento/profundidade: nesse
// caso a forma devolvida é PARCIAL e o contrato público reporta ausência em vez dela.
struct WalkCtx {
  std::size_t budget = 2048;
  int depth = 0;
  bool truncated = false;
};

// Par literal em Q x Q: agora um ALIAS da dona compartilhada (detail::Gauss, internal/gauss_detail).
// As operações add/mul/inv/pow vivem LÁ — este TU mantém só o reconhecimento literal e a convenção
// de saída (lit_of_depth/canonical_c), sem segunda verdade aritmetica (precedente audit Tabela 2).
using LitC = detail::Gauss;

std::optional<Rational> rat_atom(const Expression& value) {
  if (value.type() == NodeType::Rational) return value.rational_value();
  return std::nullopt;
}

// Parte real achatada: literal racional OU Complex cuja parte imaginária é literal zero
// (coerção REP01/CMP07: 3+0i vale 3; old COMPLEX_VALIDATION Parte III).
std::optional<Rational> flat_real(const Expression& value) {
  if (auto direct = rat_atom(value)) return direct;
  if (!is_complex_number(value)) return std::nullopt;
  const auto im = rat_atom(ast_arg_at(value, 1));
  if (im && im->is_zero()) return rat_atom(ast_arg_at(value, 0));
  return std::nullopt;
}


LitC add_c(const LitC& a, const LitC& b) { return detail::gauss_add(a, b); }

LitC mul_c(const LitC& a, const LitC& b) { return detail::gauss_mul(a, b); }

// Reconhece pares literais em Q(i): Constant "I" = (0,1), racional, Complex achatável e
// combinac¸o˜es PURAMENTE literais de Add/Mul (profundidade limitada: p.ex. −2·i vale (0,−2)).
std::optional<LitC> lit_of_depth(const Expression& value, int depth);

std::optional<LitC> mul_lit(const std::vector<Expression>& factors, int depth) {
  if (factors.empty() || depth >= 8) return std::nullopt;
  std::optional<LitC> acc{LitC{Rational{1}, Rational{}}};
  for (const Expression& factor : factors) {
    const auto part = lit_of_depth(factor, depth + 1);
    if (!part) return std::nullopt;
    acc = mul_c(*acc, *part);
  }
  return acc;
}

std::optional<LitC> add_lit(const std::vector<Expression>& terms, int depth) {
  if (terms.empty() || depth >= 8) return std::nullopt;
  std::optional<LitC> acc;
  for (const Expression& term : terms) {
    const auto part = lit_of_depth(term, depth + 1);
    if (!part) return std::nullopt;
    acc = acc ? std::optional<LitC>{add_c(*acc, *part)} : part;
  }
  return acc;
}

std::optional<LitC> lit_of_depth(const Expression& value, int depth) {
  if (is_constant_named(value, "I")) return LitC{Rational{}, Rational{1}};
  if (auto real = rat_atom(value)) return LitC{*real, Rational{}};
  if (depth >= 8) return std::nullopt;
  if (value.type() == NodeType::Mul) return mul_lit(value.args(), depth);
  if (value.type() == NodeType::Add) return add_lit(value.args(), depth);
  if (!is_complex_number(value)) return std::nullopt;
  const auto re = flat_real(ast_arg_at(value, 0));
  const auto im = flat_real(ast_arg_at(value, 1));
  if (!re || !im) return std::nullopt;
  return LitC{*re, *im};
}

std::optional<LitC> lit_of(const Expression& value) { return lit_of_depth(value, 0); }

// Inverso exato: z⁻¹ = conj(z)/|z|² (racionalização clássica; CA09: 1/i = -i) — na dona compartilhada.
std::optional<LitC> inv_c(const LitC& z) { return detail::gauss_inv(z); }

// Saída canônica: im==0 colapsa para o real (REP01); ±i puros valem constant("I") com sinal
// (mesma convenção de solver/solve_detail.cpp:94-107); senão complex_number(re, im) na
// convenção de partes (coeficiente antes do 'i' do formatador).
Expression canonical_c(const LitC& value) {
  if (value.im.is_zero()) return canon_rat_expr(value.re);
  if (value.re.is_zero() && value.im == Rational{1}) return constant("I");
  if (value.re.is_zero() && value.im == Rational{-1}) return -constant("I");
  return complex_number(canon_rat_expr(value.re), canon_rat_expr(value.im));
}

// Potência inteira na dona compartilhada (valor puro; a conversão à AST é papel do chamador).
std::optional<Expression> pow_c_expression(LitC base, unsigned long long exponent) {
  const auto powered = detail::gauss_pow(base, exponent);
  if (!powered) return std::nullopt;
  return canonical_c(*powered);
}

// Raiz inteira exata por busca binária sobre Integer arbitrário (determinística e pura).
Integer int_sqrt(const Integer& value) {
  Integer low{};
  Integer high{1};
  while (!(high * high > value)) {
    low = high;
    high = high + high;
  }
  while (low + Integer{1} < high) {
    const Integer mid = (low + high) / Integer{2};
    if (mid * mid <= value) low = mid; else high = mid;
  }
  return low;
}

// sqrt exato de racional não-negativo normalizado (gcd(num,den)==1 ⇒ ambos quadrados perfeitos).
std::optional<Rational> exact_rat_sqrt(const Rational& value) {
  if (value.is_negative()) return std::nullopt;
  const Integer num_root = int_sqrt(value.numerator());
  const Integer den_root = int_sqrt(value.denominator());
  if (num_root * num_root != value.numerator()) return std::nullopt;
  if (den_root * den_root != value.denominator()) return std::nullopt;
  return Rational(num_root, den_root);
}

// --- Fechadores de nó ------------------------------------------------------

std::optional<Expression> fold_add(const Expression& node) {
  if (ast_arg_count(node) == 0) return std::nullopt;
  std::optional<LitC> acc;
  for (std::size_t i = 0; i < ast_arg_count(node); ++i) {
    const Expression term = ast_arg_at(node, i);
    const auto part = lit_of(term);
    if (!part) return std::nullopt;
    acc = acc ? std::optional<LitC>{add_c(*acc, *part)} : part;
  }
  return canonical_c(*acc);
}

std::optional<Expression> fold_mul(const Expression& node) {
  if (ast_arg_count(node) == 0) return std::nullopt;
  std::optional<LitC> acc{LitC{Rational{1}, Rational{}}};
  for (std::size_t i = 0; i < ast_arg_count(node); ++i) {
    const Expression factor = ast_arg_at(node, i);
    const auto part = lit_of(factor);
    if (!part) return std::nullopt;
    acc = mul_c(*acc, *part);
  }
  return canonical_c(*acc);
}

// Potência inteira limitada: expoente inteiro racional, |k| <= 4096 (teto determinístico barato;
// CP01–CP07 e CS01 ficam dentro). Fora disso, ausência honesta (nodo permanece inerte).
std::optional<Expression> fold_pow(const Expression& node) {
  if (ast_arg_count(node) != 2) return std::nullopt;
  const auto base = lit_of(ast_arg_at(node, 0));
  const auto exponent = ast_arg_at(node, 1).try_rational();
  if (!base || !exponent || !exponent->is_integer()) return std::nullopt;
  const Integer& count = exponent->numerator();
  if (!count.fits_long_long()) return std::nullopt;
  const long long k = count.to_long_long();   // seguro: fits_long_long foi provado acima
  if (k < -4096 || k > 4096) return std::nullopt;
  if (k >= 0) return pow_c_expression(*base, static_cast<unsigned long long>(k));
  const auto powered_negative = detail::gauss_pow(*base, static_cast<unsigned long long>(-k));
  if (!powered_negative) return std::nullopt;
  const auto inverted = inv_c(*powered_negative);
  if (!inverted) return std::nullopt;
  return canonical_c(*inverted);
}

// Normalização de coerção: complex_number(re, 0) colapsa para re (REP01; casa com a regra de
// transform kComplexRealOnly do catálogo, engine/rules.cpp).
std::optional<Expression> collapse_zero_im(const Expression& node) {
  const auto im = flat_real(ast_arg_at(node, 1));
  if (!im || !im->is_zero()) return std::nullopt;
  const auto re = flat_real(ast_arg_at(node, 0));
  if (!re) return std::nullopt;
  return canon_rat_expr(*re);
}

bool walks_into(const Expression& node) {
  switch (node.type()) {
    case NodeType::Add:
    case NodeType::Mul:
    case NodeType::Pow:
    case NodeType::Complex:
    case NodeType::Fn:
    case NodeType::List:
      return true;
    default:
      return false;   // Hold/Inactive/Lambda/Apply etc.: formas inertes/intencionais não se tocam
  }
}

std::optional<Expression> reduce_node(const Expression& node) {
  switch (node.type()) {
    case NodeType::Add: return fold_add(node);
    case NodeType::Mul: return fold_mul(node);
    case NodeType::Pow: return fold_pow(node);
    case NodeType::Complex: return collapse_zero_im(node);
    default: return std::nullopt;
  }
}

// Percurso pós-ordem com orçamento: cresce os filhos primeiro, tenta fechar o nó reconstruído.
Expression walk(const Expression& expression, WalkCtx& ctx);

Expression grow_children(const Expression& expression, WalkCtx& ctx) {
  ++ctx.depth;
  std::vector<Expression> children;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    children.push_back(walk(ast_arg_at(expression, i), ctx));
  --ctx.depth;
  return Expression(rebuild_node(expression, children, "complex_expand"));
}

Expression walk(const Expression& expression, WalkCtx& ctx) {
  if (expression.is_null()) return expression;
  // Interromper por orçamento/profundidade NÃO pode publicar a subárvore ainda não normalizada:
  // marca truncamento e devolve a entrada local; o topo converte isso em ausência.
  if (ctx.budget-- == 0 || ctx.depth >= 128) {
    ctx.truncated = true;
    return expression;
  }
  if (!walks_into(expression)) return expression;
  const Expression grown = grow_children(expression, ctx);
  if (auto folded = reduce_node(grown)) return *folded;
  return grown;
}

// Sinal de parte imaginária: literais reduzem direto; simbólicos usam a unary minus canônica.
Expression negated_part(const Expression& part) {
  if (auto value = rat_atom(part)) return canon_rat_expr(canon_rat_neg(*value));
  return -part;
}

bool integer_exponent(const Expression& exponent) {
  const auto value = exponent.try_rational();
  return value && value->is_integer();
}

// Distribuição do conjugado sobre contêiner n-ário: exige TODOS os operandos redutíveis; qualquer
// ausência contamina o todo (ausência honesta em vez de forma parcial enganosa).
template <typename Rebuild>
std::optional<Expression> distribute_conjugate(const Expression& value, Rebuild rebuild) {
  std::vector<Expression> operands;
  for (std::size_t i = 0; i < ast_arg_count(value); ++i) {
    const auto conj = complex_conjugate(ast_arg_at(value, i));
    if (!conj) return std::nullopt;   // ausência contamina o todo (honesta, sem forma parcial)
    operands.push_back(*conj);
  }
  return rebuild(operands);
}

}  // namespace

Expression complex_expand(const Expression& expression) {
  WalkCtx ctx{};
  const Expression expanded = walk(expression, ctx);
  return ctx.truncated ? Expression() : expanded;   // [COR-02] truncado => ausência, nunca parcial
}

// As hipóteses viajam sem efeito colateral: o fechamento só toca operandos LITERAIS, que não
// dependem das variáveis hipotecadas (docs/TODO.md §CPL §7).
Expression complex_expand(const Expression& expression, const Assumptions&) {
  WalkCtx ctx{};
  const Expression expanded = walk(expression, ctx);
  return ctx.truncated ? Expression() : expanded;
}

std::optional<Expression> complex_conjugate(const Expression& value) {
  if (value.is_null()) return std::nullopt;
  if (auto literal = lit_of(value))
    return canonical_c(LitC{literal->re, canon_rat_neg(literal->im)});
  if (is_complex_number(value)) {
    if (ast_arg_count(value) != 2) return std::nullopt;
    return complex_number(ast_arg_at(value, 0), negated_part(ast_arg_at(value, 1)));
  }
  if (value.type() == NodeType::Add)
    return distribute_conjugate(value, [](std::vector<Expression> terms) {
      return make_add(terms);
    });
  if (value.type() == NodeType::Mul)
    return distribute_conjugate(value, [](std::vector<Expression> factors) {
      return make_mul(factors);
    });
  if (value.type() == NodeType::Pow && integer_exponent(ast_arg_at(value, 1))) {
    const auto base = complex_conjugate(ast_arg_at(value, 0));
    if (!base) return std::nullopt;
    return make_pow(*base, ast_arg_at(value, 1));
  }
  return std::nullopt;   // ausência honesta: sem representação de conj inerte na AST
}

FrontierReport complex_conjugate_report(const Expression& value) {
  if (value.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  const auto result = complex_conjugate(value);
  if (!result) return FrontierReport{value, FailureKind::NotSupported, nullptr};
  return FrontierReport{*result, FailureKind::None, nullptr};
}

std::optional<Expression> complex_abs(const Expression& value) {
  if (value.is_null()) return std::nullopt;
  if (auto literal = lit_of(value)) {
    const Rational norm_sq =
        canon_rat_add(canon_rat_mul(literal->re, literal->re),
                      canon_rat_mul(literal->im, literal->im));
    if (auto exact = exact_rat_sqrt(norm_sq)) return canon_rat_expr(*exact);
    return sqrt(canon_rat_expr(norm_sq));   // |1+i| = sqrt(2): exato, sem aproximação (D29)
  }
  if (is_complex_number(value)) {
    if (ast_arg_count(value) != 2) return std::nullopt;
    return sqrt(make_add({make_pow(ast_arg_at(value, 0), number(2)),
                          make_pow(ast_arg_at(value, 1), number(2))}));
  }
  if (auto real = rat_atom(value))
    return canon_rat_expr(real->is_negative() ? canon_rat_neg(*real) : *real);
  return std::nullopt;   // fora do alcance reconhecido: ausencia, nunca palpite
}

FrontierReport complex_abs_report(const Expression& value) {
  if (value.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  const auto result = complex_abs(value);
  if (!result) return FrontierReport{value, FailureKind::NotSupported, nullptr};
  return FrontierReport{*result, FailureKind::None, nullptr};
}

}  // namespace symmath