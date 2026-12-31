// Aritmetica complexa LITERAL em Q(i): fechamento de expressoes explicitamente construidas
// via complex_number/constant("I"), conjugado e modulo absolutos.
// Design completo e gaps justificados em §CPL (missao frente D).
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
#include "algebra/expand_detail.hpp"

#include "internal/gauss_detail.hpp"   // DONA ÚNICA da aritmética Q(i) (Lote 1/§5.0)
#include "internal/sqrt_detail.hpp"   // [REUSE] detail::exact_sqrt — raiz exata compartilhada
#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/trap.hpp"

#include <algorithm>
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
  // [D-08 ordem 3] Hipóteses do overload com Assumptions; o overload simples passa
  // uma coleção vazia (ponteiro sempre válido durante o percurso). Regras guardadas
  // consultam *assumptions e ficam inativas quando ela é vazia.
  const Assumptions* assumptions = nullptr;
};

// Par literal em Q x Q: agora um ALIAS da dona compartilhada (detail::Gauss, internal/gauss_detail).
// As operações add/mul/inv/pow vivem LÁ — este TU mantém só o reconhecimento literal e a convenção
// de saída (lit_of_depth/canonical_c), sem segunda verdade aritmetica (precedente audit Tabela 2).
using LitC = detail::Gauss;

/**
 * @details Extrai o valor racional de uma expressão de nó racional.
 * @param value Expressão consultada.
 * @return Valor racional quando o nó é Rational; nullopt caso contrário.
 */
std::optional<Rational> rat_rational_atom(const Expression& value) {
  if (value.type() == identity_of(NumericNodeType::Rational)) return value.rational_value();
  return std::nullopt;
}

/**
 * @details Obtém a parte real achatada de um literal racional ou Complex com parte imaginária zero.
 * @param value Expressão consultada.
 * @return Parte real quando racional ou Complex com imaginária literal zero; nullopt caso contrário.
 */
std::optional<Rational> flat_real(const Expression& value) {
  if (auto direct = rat_rational_atom(value)) return direct;
  if (!is_complex_number(value)) return std::nullopt;
  const auto im = rat_rational_atom(ast_arg_at(value, 1));
  if (im && im->is_zero()) return rat_rational_atom(ast_arg_at(value, 0));
  return std::nullopt;
}


/**
 * @details Soma dois pares literais em Q(i) na representação compartilhada.
 * @return Soma dos pares complexos.
 */
LitC add_c(const LitC& a, const LitC& b) { return detail::gauss_add(a, b); }

/**
 * @details Multiplica dois pares literais em Q(i) na representação compartilhada.
 * @return Produto dos pares complexos.
 */
LitC mul_c(const LitC& a, const LitC& b) { return detail::gauss_mul(a, b); }

/**
 * @details Declara o reconhecimento de pares literais em Q(i) com limite de profundidade.
 * @param value Expressão reconhecida.
 * @param depth Profundidade atual.
 * @return Par literal quando a forma é constante I, racional, Complex achatável ou combinação literal de Add/Mul; nullopt caso contrário.
 */
std::optional<LitC> lit_of_depth(const Expression& value, int depth);

/**
 * @details Avalia um produto de fatores como par literal em Q(i) dentro do limite de profundidade.
 * @param factors Fatores do produto.
 * @param depth Profundidade atual do reconhecimento.
 * @return Par literal quando todos os fatores são literais; nullopt fora do alcance ou do limite.
 */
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

/**
 * @details Avalia uma soma de termos como par literal em Q(i) dentro do limite de profundidade.
 * @param terms Termos da soma.
 * @param depth Profundidade atual do reconhecimento.
 * @return Par literal quando todos os termos são literais; nullopt fora do alcance ou do limite.
 */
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

/**
 * @details Reconhece uma expressão como par literal em Q(i) dentro do limite de profundidade.
 * @param value Expressão reconhecida.
 * @param depth Profundidade atual do reconhecimento.
 * @return Par literal quando a forma é constante i, racional, Complex achatável ou combinação literal de Add/Mul; nullopt caso contrário.
 */
std::optional<LitC> lit_of_depth(const Expression& value, int depth) {
  if (is_constant_named(value, "I")) return LitC{Rational{}, Rational{1}};
  if (auto real = rat_rational_atom(value)) return LitC{*real, Rational{}};
  if (depth >= 8) return std::nullopt;
  if (value.type() == identity_of(AlgebraicNodeType::Mul)) return mul_lit(value.args(), depth);
  if (value.type() == identity_of(AlgebraicNodeType::Add)) return add_lit(value.args(), depth);
  if (!is_complex_number(value)) return std::nullopt;
  const auto re = flat_real(ast_arg_at(value, 0));
  const auto im = flat_real(ast_arg_at(value, 1));
  if (!re || !im) return std::nullopt;
  return LitC{*re, *im};
}

/**
 * @details Reconhece uma expressão como par literal em Q(i) a partir da profundidade inicial.
 * @param value Expressão reconhecida.
 * @return Par literal quando a forma é reconhecível; nullopt caso contrário.
 */
std::optional<LitC> lit_of(const Expression& value) { return lit_of_depth(value, 0); }

/**
 * @details Calcula o inverso exato de um par literal em Q(i).
 * @param z Par literal invertido.
 * @return Inverso conj(z)/|z|² na representação compartilhada.
 */
std::optional<LitC> inv_c(const LitC& z) { return detail::gauss_inv(z); }

/**
 * @details Renderiza um par literal em Q(i) na forma canônica de saída.
 * @param value Par literal renderizado.
 * @return Racional quando imaginária é zero, ±I quando pura, ou complex_number(re, im) caso contrário.
 */
Expression canonical_c(const LitC& value) {
  if (value.im.is_zero()) return canon_rat_expr(value.re);
  if (value.re.is_zero() && value.im == Rational{1}) return constant("I");
  if (value.re.is_zero() && value.im == Rational{-1}) return -constant("I");
  return complex_number(canon_rat_expr(value.re), canon_rat_expr(value.im));
}

/**
 * @details Eleva um par literal em Q(i) a um expoente inteiro não negativo.
 * @param base Base literal.
 * @param exponent Expoente inteiro não negativo.
 * @return Forma canônica da potência; nullopt quando a potência não é computável.
 */
std::optional<Expression> pow_c_expression(LitC base, unsigned long long exponent) {
  const auto powered = detail::gauss_pow(base, exponent);
  if (!powered) return std::nullopt;
  return canonical_c(*powered);
}

// --- Fechadores de nó ------------------------------------------------------

/**
 * @details Fecha um nó Add cujos termos são todos literais em Q(i).
 * @param node Nó Add a fechar.
 * @return Forma canônica da soma quando todos os termos são literais; nullopt caso contrário.
 */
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

/**
 * @details Fecha um nó Mul cujos fatores são todos literais em Q(i).
 * @param node Nó Mul a fechar.
 * @return Forma canônica do produto quando todos os fatores são literais; nullopt caso contrário.
 */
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

/**
 * @details Fecha um nó Pow de base literal em Q(i) com expoente inteiro limitado.
 * @param node Nó Pow a fechar.
 * @return Forma canônica quando base é literal e |k| ≤ 4096; nullopt fora do limite.
 */
std::optional<Expression> fold_pow(const Expression& node) {
  if (ast_arg_count(node) != 2) return std::nullopt;
  const auto base = lit_of(ast_arg_at(node, 0));
  const auto exponent = ast_arg_at(node, 1).try_rational();
  if (!base || !exponent) return std::nullopt;
  // [SHC-108/111 / BUG-22] Base gaussiana ZERO com expoente RACIONAL > 0 vale 0 exato
  // (inclusive expoente não-inteiro, ex.: (0+0i)^(1/2)). 0^0 é DEC-13: ausência, nunca 1
  // (antes pow_c_expression(0, 0) publicava 1); 0^r com r fracionário <= 0: ausência.
  if (detail::gauss_is_zero(*base)) {
    if (exponent->sign() > 0) return number(0);
    if (exponent->is_zero() || !exponent->is_integer()) return std::nullopt;
    // Expoente inteiro negativo: segue abaixo (gauss_pow(0, ...) -> inv_c(nullopt) -> ausência).
  }
  if (!exponent->is_integer()) return std::nullopt;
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

/**
 * @details Colapsa um Complex com parte imaginária literal zero para sua parte real.
 * @param node Nó Complex consultado.
 * @return Parte real quando imaginária é literal zero; nullopt caso contrário.
 */
std::optional<Expression> collapse_zero_im(const Expression& node) {
  const auto im = flat_real(ast_arg_at(node, 1));
  if (!im || !im->is_zero()) return std::nullopt;
  const auto re = flat_real(ast_arg_at(node, 0));
  if (!re) return std::nullopt;
  return canon_rat_expr(*re);
}

// --- Regras guardadas por Assumptions (D-08, ordem 3) -------------------------
// Política: a sobrecarga sem hipóteses usa Assumptions{} e nenhuma regra guardada
// dispara (identidade onde o sinal/realidade é indecidível). A sobrecarga com
// Assumptions só reescreve quando a guarda é PROVÁVEL pela coleção declarada:
//   * sqrt(-u) -> I*sqrt(u) sse u >= 0 é provável (positive/nonnegative/greater);
//     real(u) ou nonzero(u) SOZINHOS não decidem o sinal -> recusa nomeada
//     `undecidable_sign` (identidade, nunca palpite).
//   * conj/exp/sin/cos de argumento complexo -> forma real/imaginária sse cada
//     parte real e o ângulo são prováveis reais (real/integer/positive/negative/
//     nonnegative declarados, ou produto/soma de tais partes).
// Literais racionais negativos sob raiz (sqrt(-1) -> I, ramo principal) são
// decidíveis sem hipóteses e valem nos dois overloads.

/**
 * @details Testa se a expressão é provavelmente real sob as hipóteses declaradas.
 * @param expr Expressão consultada.
 * @param assume Hipóteses declaradas.
 * @return true por predicado real/integer/positive/negative/nonnegative, por literal
 *         racional, ou por produto/soma cujos fatores/termos são todos reais.
 */
bool assumed_real_expr(const Expression& expr, const Assumptions& assume) {
  if (assume.has_real(expr) || assume.has_integer(expr) || assume.has_positive(expr) ||
      assume.has_negative(expr) || assume.has_nonnegative(expr))
    return true;
  std::vector<Expression> parts;
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    canon_flatten(expr, identity_of(AlgebraicNodeType::Mul), parts);
    return !parts.empty() &&
           std::all_of(parts.begin(), parts.end(), [&](const Expression& part) {
             return assumed_real_expr(part, assume);
           });
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    canon_flatten(expr, identity_of(AlgebraicNodeType::Add), parts);
    return !parts.empty() &&
           std::all_of(parts.begin(), parts.end(), [&](const Expression& part) {
             return assumed_real_expr(part, assume);
           });
  }
  // REVIEW(unhandled)[LIKELY]: assumed_real_expr(2) -> false (rational literals and constants pi/e are not handled), so e.g. exp(2+I*a) refuses under assumptions; expected true for rational literals (safe refusal, missed rewrite).
  return false;
}

/**
 * @details Junta uma lista de contribuições num nó único (única, ou n-ário).
 * @param parts Contribuições.
 * @param join Construtor n-ário (make_add ou make_mul).
 * @return Expressão única ou nó n-ário das contribuições.
 */
template <typename Join>
Expression join_parts(const std::vector<Expression>& parts, Join join) {
  return parts.size() == 1 ? parts.front() : join(parts);
}

struct ComplexParts {
  Expression real_part;   // soma dos termos sem fator I (nula quando ausente)
  bool has_real = false;
  Expression imag_angle;  // soma dos restos dos termos com exatamente um fator I
};

/**
 * @details Separa um argumento em parte real e ângulo imaginário (fator I único por termo).
 * @param arg Argumento inspecionado.
 * @param parts Destino: partes separadas.
 * @return true quando há ao menos um termo imaginário e nenhum termo tem dois ou mais I.
 */
bool split_complex_argument(const Expression& arg, ComplexParts& parts) {
  std::vector<Expression> terms;
  canon_flatten(arg, identity_of(AlgebraicNodeType::Add), terms);
  std::vector<Expression> real_terms;
  std::vector<Expression> angle_terms;
  for (const Expression& term : terms) {
    std::vector<Expression> factors;
    canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
    std::vector<Expression> rest;
    std::size_t i_count = 0;
    for (const Expression& factor : factors) {
      if (is_constant_named(factor, "I")) ++i_count;
      else rest.push_back(factor);
    }
    if (i_count > 1) return false;   // I duplo: coeficiente ambíguo, recusa honesta
    if (i_count == 1) {
      angle_terms.push_back(rest.empty() ? number(1) : join_parts(rest, make_mul));
    } else {
      real_terms.push_back(term);
    }
  }
  if (angle_terms.empty()) return false;
  parts.has_real = !real_terms.empty();
  if (parts.has_real) parts.real_part = join_parts(real_terms, make_add);
  parts.imag_angle = join_parts(angle_terms, make_add);
  return true;
}

/**
 * @details Conjuga um valor sob hipóteses de realidade (fallback literal em complex_conjugate).
 * @param value Valor conjugado.
 * @param assume Hipóteses declaradas.
 * @return Conjugado quando cada folha simbólica é provavelmente real; nullopt caso contrário.
 */
std::optional<Expression> conj_under_assumptions(const Expression& value,
                                                 const Assumptions& assume) {
  if (auto literal = complex_conjugate(value)) return literal;   // Q(i) literal / distribuível
  if (assumed_real_expr(value, assume)) return value;
  if (value.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> terms;
    for (std::size_t i = 0; i < ast_arg_count(value); ++i) {
      const auto conj_term = conj_under_assumptions(ast_arg_at(value, i), assume);
      if (!conj_term) return std::nullopt;
      terms.push_back(*conj_term);
    }
    return make_add(terms);
  }
  if (value.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(value, identity_of(AlgebraicNodeType::Mul), factors);
    std::vector<Expression> out;
    for (const Expression& factor : factors) {
      if (is_constant_named(factor, "I")) {
        out.push_back(number(-1));
        out.push_back(constant("I"));
      } else if (assumed_real_expr(factor, assume)) {
        out.push_back(factor);
      } else {
        return std::nullopt;
      }
    }
    return make_mul(out);
  }
  if (value.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(value) == 2) {
    const auto exponent = ast_arg_at(value, 1).try_rational();
    if (!exponent || !exponent->is_integer()) return std::nullopt;
    const auto base = conj_under_assumptions(ast_arg_at(value, 0), assume);
    if (!base) return std::nullopt;
    return make_pow(*base, ast_arg_at(value, 1));
  }
  return std::nullopt;   // `undecidable_reality`: folha sem provavel realidade, identidade
}

/**
 * @details Converte exp(b + I*a) em Euler quando b e a são provavelmente reais.
 * @param node Nó Fn Exp candidato.
 * @param assume Hipóteses declaradas.
 * @return cos(a) + I*sin(a) (vez exp(b) * (...)); nullopt sem parte imaginária ou sem prova.
 */
std::optional<Expression> exp_euler_under(const Expression& node, const Assumptions& assume) {
  if (node.type() != identity_of(FunctionalNodeType::Fn) || node.fn_kind() != FnKind::Exp ||
      ast_arg_count(node) != 1)
    return std::nullopt;
  ComplexParts parts;
  if (!split_complex_argument(ast_arg_at(node, 0), parts)) return std::nullopt;
  if (!assumed_real_expr(parts.imag_angle, assume)) return std::nullopt;
  if (parts.has_real && !assumed_real_expr(parts.real_part, assume)) return std::nullopt;
  const Expression trig = make_add({make_fn(FnKind::Cos, {parts.imag_angle}),
                                    make_mul({constant("I"), make_fn(FnKind::Sin, {parts.imag_angle})})});
  return parts.has_real ? make_mul({make_fn(FnKind::Exp, {parts.real_part}), trig}) : trig;
}

/**
 * @details Expande sin/cos de argumento complexo em partes real/imaginária.
 * @param node Nó Fn Sin/Cos candidato.
 * @param assume Hipóteses declaradas.
 * @return Forma expandida quando x e y são provavelmente reais; nullopt caso contrário.
 */
std::optional<Expression> trig_complex_under(const Expression& node, const Assumptions& assume) {
  if (node.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(node) != 1 ||
      (node.fn_kind() != FnKind::Sin && node.fn_kind() != FnKind::Cos))
    return std::nullopt;
  ComplexParts parts;
  if (!split_complex_argument(ast_arg_at(node, 0), parts)) return std::nullopt;
  if (!assumed_real_expr(parts.imag_angle, assume)) return std::nullopt;
  if (parts.has_real && !assumed_real_expr(parts.real_part, assume)) return std::nullopt;
  const Expression& x = parts.real_part;
  const Expression& y = parts.imag_angle;
  if (!parts.has_real) {
    // sin(I*y) = I*sinh(y); cos(I*y) = cosh(y) para y real.
    return node.fn_kind() == FnKind::Sin
               ? std::optional<Expression>{make_mul({constant("I"), make_fn(FnKind::Sinh, {y})})}
               : std::optional<Expression>{make_fn(FnKind::Cosh, {y})};
  }
  if (node.fn_kind() == FnKind::Sin) {
    return make_add({make_mul({make_fn(FnKind::Sin, {x}), make_fn(FnKind::Cosh, {y})}),
                     make_mul({constant("I"), make_fn(FnKind::Cos, {x}), make_fn(FnKind::Sinh, {y})})});
  }
  return make_add({make_mul({make_fn(FnKind::Cos, {x}), make_fn(FnKind::Cosh, {y})}),
                   make_mul({number(-1), constant("I"), make_fn(FnKind::Sin, {x}),
                             make_fn(FnKind::Sinh, {y})})});
}

/**
 * @details Expande sqrt de radicando negativo: literal (ramo principal) e -u com u >= 0 provável.
 * @param node Nó Pow candidato.
 * @param assume Hipóteses declaradas (nullptr = nenhuma).
 * @return I*sqrt(|base|) / I*sqrt(u) quando decidível; nullopt quando o sinal é indecidível.
 */
std::optional<Expression> sqrt_negative_under(const Expression& node,
                                              const Assumptions* assume) {
  if (node.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(node) != 2)
    return std::nullopt;
  const auto exponent = ast_arg_at(node, 1).try_rational();
  if (!exponent || *exponent != Rational(1, 2)) return std::nullopt;
  const Expression base = ast_arg_at(node, 0);
  if (const auto literal = base.try_rational()) {
    if (!literal->is_negative()) return std::nullopt;
    const Rational magnitude = canon_rat_neg(*literal);
    if (const auto root = detail::exact_sqrt(magnitude)) return canonical_c(LitC{Rational{}, *root});
    return make_mul({constant("I"), sqrt(canon_rat_expr(magnitude))});
  }
  if (base.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(base, identity_of(AlgebraicNodeType::Mul), factors);
  Rational coeff{Rational{1}};
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    if (const auto lit = factor.try_rational()) coeff = canon_rat_mul(coeff, *lit);
    else rest.push_back(factor);
  }
  if (rest.empty() || !coeff.is_negative()) return std::nullopt;   // base nao-negativa: sem I
  const Expression rest_expr = join_parts(rest, make_mul);
  const Expression candidate = coeff == Rational{-1}
                                   ? rest_expr
                                   : make_mul({canon_rat_expr(canon_rat_neg(coeff)), rest_expr});
  // Guarda: candidate >= 0 provavel (positive/nonnegative/greater >= 0, ou o resto
  // provavel >= 0 com coeficiente racional positivo). Real/nonzero nao decidem:
  // recusa `undecidable_sign` -> identidade.
  if (!assume || !(assume->has_nonnegative(candidate) || assume->has_nonnegative(rest_expr)))
    return std::nullopt;
  return make_mul({constant("I"), sqrt(candidate)});
}

/**
 * @details Testa se um nó pertence a uma das cabeças percorridas pela expansão complexa.
 * @param node Nó consultado.
 * @return true para Add, Mul, Pow, Complex, Fn e List; false para formas inertes como Hold e Lambda.
 */
bool walks_into(const Expression& node) {
  
    
  if (is_any_of(node.type(), AlgebraicNodeType::Add, AlgebraicNodeType::Mul,
                AlgebraicNodeType::Pow, FunctionalNodeType::Fn, NumericNodeType::Complex,
                StructuralNodeType::List)) {
      return true;
  }
  return false;  // Hold/Inactive/Lambda/Apply etc.: formas inertes/intencionais não se tocam
}

/**
 * @details Tenta fechar um nó Add, Mul, Pow ou Complex de operandos literais.
 * @param node Nó a fechar.
 * @return Forma fechada quando o fechamento é possível; nullopt caso contrário.
 */
std::optional<Expression> reduce_node(const Expression& node, const Assumptions* assumptions) {
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (node.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(node.type().subtype)) {
        case NumericNodeType::Complex:
          return collapse_zero_im(node);
          break;
        case NumericNodeType::Rational:
          return std::nullopt;
          break;
        case NumericNodeType::Approximate:
          return std::nullopt;
          break;
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(node.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(node.type().subtype)) {
        case AlgebraicNodeType::Add:
          return fold_add(node);
          break;
        case AlgebraicNodeType::Mul:
          return fold_mul(node);
          break;
        case AlgebraicNodeType::Pow:
          if (auto folded = fold_pow(node)) return folded;
          return sqrt_negative_under(node, assumptions);
          break;
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(node.type().subtype)) {
        case FunctionalNodeType::Fn:
          // [R13] Conj(arg): fold via complex_conjugate (Q(i) literal/distributable, involution);
          // nullopt keeps the inert Conj node built by walk() (symbolic argument, no guess).
          if (node.fn_kind() == FnKind::Conj && ast_arg_count(node) == 1) {
            if (assumptions && !assumptions->empty())
              if (auto hit = conj_under_assumptions(ast_arg_at(node, 0), *assumptions)) return hit;
            return complex_conjugate(ast_arg_at(node, 0));
          }
          // [D-08 ordem 3] Exp/Sin/Cos de argumento complexo: só sob hipóteses
          // declaradas (realidade das partes); sem elas, identidade conservadora.
          if (assumptions && !assumptions->empty()) {
            if (node.fn_kind() == FnKind::Exp && ast_arg_count(node) == 1)
              if (auto hit = exp_euler_under(node, *assumptions)) return hit;
            if (ast_arg_count(node) == 1)
              if (auto hit = trig_complex_under(node, *assumptions)) return hit;
          }
          break;
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(node.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(node.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(node.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(node.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(node.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:
      switch (static_cast<QuantumNodeType>(node.type().subtype)) {
        case QuantumNodeType::Commutator:
        case QuantumNodeType::AntiCommutator:
        case QuantumNodeType::Adjoint:
        case QuantumNodeType::TensorProduct:
        case QuantumNodeType::Count: break;
      }
      break;
    case NodeFamily::Count: break;
  }
  return std::nullopt;
}

/**
 * @details Percorre uma expressão em pós-ordem dobrando nós literais em Q(i).
 * @param expression Expressão percorrida.
 * @param ctx Contexto de orçamento e profundidade.
 * @return Expressão com nós literais fechados; entrada local preservada ao estourar orçamento ou profundidade.
 */
Expression walk(const Expression& expression, WalkCtx& ctx);

/**
 * @details Reconstrói um nó após expandir recursivamente todos os seus filhos.
 * @param expression Nó reconstruído.
 * @param ctx Contexto de orçamento e profundidade do percurso.
 * @return Nó com os filhos já processados.
 */
Expression grow_children(const Expression& expression, WalkCtx& ctx) {
  ++ctx.depth;
  std::vector<Expression> children;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    children.push_back(walk(ast_arg_at(expression, i), ctx));
  --ctx.depth;
  return Expression(rebuild_node(expression, children, "complex_expand"));
}

/**
 * @details Percorre uma expressão em pós-ordem dobrando nós literais em Q(i) dentro do orçamento.
 * @param expression Expressão percorrida.
 * @param ctx Contexto de orçamento e profundidade, marcado como truncado ao estourar.
 * @return Expressão com os nós literais fechados; entrada local preservada quando o orçamento ou a profundidade é estourado.
 */
Expression walk(const Expression& expression, WalkCtx& ctx) {
  if (expression.is_null()) return expression;
  // Interromper por orçamento/profundidade NÃO pode publicar a subárvore ainda não normalizada:
  // marca truncamento e devolve a entrada local; o topo converte isso em ausência.
  // REVIEW(defect)[LIKELY]: walk: ctx.budget-- underflows from 0 to SIZE_MAX after the first truncation, so later calls stop being budget-limited (the truncated flag still forces null at the top); expected saturate the budget at 0.
  if (ctx.budget-- == 0 || ctx.depth >= 128) {
    ctx.truncated = true;
    return expression;
  }
  if (!walks_into(expression)) return expression;
  const Expression grown = grow_children(expression, ctx);
  if (auto folded = reduce_node(grown, ctx.assumptions)) return *folded;
  return grown;
}

/**
 * @details Nega uma parte imaginária literal ou simbólica.
 * @param part Parte negada.
 * @return Negativo racional dobrado quando literal; unary minus canônica caso contrário.
 */
Expression negated_part(const Expression& part) {
  if (auto value = rat_rational_atom(part)) return canon_rat_expr(canon_rat_neg(*value));
  return -part;
}

/**
 * @details Testa se um expoente é um número inteiro racional.
 * @param exponent Expressão do expoente.
 * @return true quando o valor racional existe e é inteiro.
 */
bool integer_exponent(const Expression& exponent) {
  const auto value = exponent.try_rational();
  return value && value->is_integer();
}

/**
 * @details Distribui o conjugado sobre um contêiner n-ário exigindo todos os operandos redutíveis.
 * @param value Contêiner conjugado.
 * @param rebuild Reconstrutor dos operandos conjugados.
 * @return Contêiner reconstruído quando todos os operandos conjugam; nullopt se qualquer um falha.
 */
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

/**
 * @details Expande uma expressão tratando os componentes como complexos exatos em Q(i).
 * @param expression Expressão expandida.
 * @return Forma expandida em Q(i); Expression nulo quando o percurso é truncado por orçamento ou profundidade.
 */
Expression complex_expand(const Expression& expression) {
  const Assumptions empty;   // [D-08 ordem 3] sem hipóteses: regras guardadas inativas
  WalkCtx ctx{};
  ctx.assumptions = &empty;
  const Expression expanded = walk(expression, ctx);
  return ctx.truncated ? Expression() : expanded;   // [COR-02] truncado => ausência, nunca parcial
}

/**
 * @details Expande uma expressão como complexo exato em Q(i) sob hipóteses.
 * @param expression Expressão expandida.
 * @param assumptions Hipóteses avaliadas: sqrt(-u) -> I*sqrt(u) sse u >= 0 provável;
 *        conj/exp/sin/cos de argumento complexo expandem sse as partes são provavelmente
 *        reais. Sinal/realidade indecidível (ex.: só real(u) ou nonzero(u) em sqrt(-u))
 *        fica identidade (recusa `undecidable_sign`/`undecidable_reality`, nunca palpite).
 * @return Forma expandida em Q(i); Expression nulo quando o percurso é truncado.
 */
Expression complex_expand(const Expression& expression, const Assumptions& assumptions) {
  WalkCtx ctx{};
  ctx.assumptions = &assumptions;
  const Expression expanded = walk(expression, ctx);
  return ctx.truncated ? Expression() : expanded;
}

/**
 * @details Relata a expansao complexa sem hipoteses, espelhando a face pura.
 * @param expression Expressao expandida.
 * @return FrontierReport com a forma de `complex_expand(expression)` em sucesso;
 *         InvalidArgument "null_expression" para entrada nula e BudgetExhausted
 *         "budget_exhausted" quando o resultado puro e nulo por truncamento (COR-02:
 *         `walk` so devolve nulo a partir de entrada nao-nula quando `truncated`).
 */
FrontierReport complex_expand_report(const Expression& expression) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::NullExpression, false};
  const Expression expanded = complex_expand(expression);
  if (expanded.is_null())
    return FrontierReport{Expression(), FailureKind::BudgetExhausted, FailureDetail::BudgetExhausted, false};
  return FrontierReport{expanded, FailureKind::None, FailureDetail::None, false};
}

/**
 * @details Relata a expansao complexa sob hipoteses, espelhando a face pura.
 * @param expression Expressao expandida.
 * @param assumptions Hipoteses avaliadas pelo percurso (canal honesto S-12: consultadas).
 * @return FrontierReport com a forma de `complex_expand(expression, assumptions)` em
 *         sucesso; InvalidArgument "null_expression" para entrada nula e BudgetExhausted
 *         "budget_exhausted" quando truncado (COR-02). `assumptions_consulted` e true.
 */
FrontierReport complex_expand_report(const Expression& expression,
                                     const Assumptions& assumptions) {
  if (expression.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::NullExpression, true};
  const Expression expanded = complex_expand(expression, assumptions);
  if (expanded.is_null())
    return FrontierReport{Expression(), FailureKind::BudgetExhausted, FailureDetail::BudgetExhausted, true};
  return FrontierReport{expanded, FailureKind::None, FailureDetail::None, true};
}

/**
 * @details Conjuga um valor literal ou distribuível em Q(i).
 * @param value Valor conjugado.
 * @return Conjugado quando literal ou distribuível sobre soma, produto ou potência inteira; nullopt fora do alcance.
 */
std::optional<Expression> complex_conjugate(const Expression& value) {
  if (value.is_null()) return std::nullopt;
  // [R13] Conj(x) involui: conj(Conj(x)) = x.
  if (value.type() == identity_of(FunctionalNodeType::Fn) && value.fn_kind() == FnKind::Conj &&
      ast_arg_count(value) == 1) return ast_arg_at(value, 0);
  if (auto literal = lit_of(value))
    return canonical_c(LitC{literal->re, canon_rat_neg(literal->im)});
  if (is_complex_number(value)) {
    if (ast_arg_count(value) != 2) return std::nullopt;
    // Partes que são próprias Complex aninhadas (ex.: Complex(Complex(1,2),3) = 1+5i)
    // NÃO são coeficientes reais: negar só a parte 1 produz Complex(Complex(1,2),-3) = 1-i,
    // errado. lit_of acima já recusou essas formas (flat_real); aqui a recusa segue.
    if (is_complex_number(ast_arg_at(value, 0)) || is_complex_number(ast_arg_at(value, 1)))
      return std::nullopt;
    return complex_number(ast_arg_at(value, 0), negated_part(ast_arg_at(value, 1)));
  }
  if (value.type() == identity_of(AlgebraicNodeType::Add))
    return distribute_conjugate(value, [](std::vector<Expression> terms) {
      return make_add(terms);
    });
  if (value.type() == identity_of(AlgebraicNodeType::Mul))
    return distribute_conjugate(value, [](std::vector<Expression> factors) {
      return make_mul(factors);
    });
  if (value.type() == identity_of(AlgebraicNodeType::Pow) && integer_exponent(ast_arg_at(value, 1))) {
    const auto base = complex_conjugate(ast_arg_at(value, 0));
    if (!base) return std::nullopt;
    return make_pow(*base, ast_arg_at(value, 1));
  }
  return std::nullopt;   // ausência honesta: símbolo livre segue sem redução (a representação inerte é conj(), não uma redução de complex_conjugate)
}

/**
 * @details Relata o conjugado com canal estruturado de recusa.
 * @param value Valor conjugado.
 * @return FrontierReport com o conjugado em sucesso; InvalidArgument "null_expression" para entrada nula e NotSupported fora do alcance.
 */
FrontierReport complex_conjugate_report(const Expression& value) {
  if (value.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::NullExpression};
  const auto result = complex_conjugate(value);
  if (!result) return FrontierReport{value, FailureKind::NotSupported, FailureDetail::None};
  return FrontierReport{*result, FailureKind::None, FailureDetail::None};
}

/**
 * @details Calcula o módulo de um valor em Q(i) ou racional.
 * @param value Valor cujo módulo é calculado.
 * @return Módulo exato quando literal, forma sqrt(re²+im²) para Complex, ou valor absoluto para racional; nullopt fora do alcance.
 */
std::optional<Expression> complex_abs(const Expression& value) {
  if (value.is_null()) return std::nullopt;
  if (auto literal = lit_of(value)) {
    const Rational norm_sq =
        canon_rat_add(canon_rat_mul(literal->re, literal->re),
                      canon_rat_mul(literal->im, literal->im));
    if (auto exact = detail::exact_sqrt(norm_sq)) return canon_rat_expr(*exact);
    return sqrt(canon_rat_expr(norm_sq));   // |1+i| = sqrt(2): exato, sem aproximação (D29)
  }
  if (is_complex_number(value)) {
    if (ast_arg_count(value) != 2) return std::nullopt;
    // Mesma guarda do conjugado: Complex aninhado (Complex(Complex(1,2),3) = 1+5i) tem
    // |z| = sqrt(26), não sqrt((1+2i)^2 + 9). Recusa honesta em vez de sqrt de complexo.
    if (is_complex_number(ast_arg_at(value, 0)) || is_complex_number(ast_arg_at(value, 1)))
      return std::nullopt;
    return sqrt(make_add({make_pow(ast_arg_at(value, 0), number(2)),
                          make_pow(ast_arg_at(value, 1), number(2))}));
  }
  if (auto real = rat_rational_atom(value))
    return canon_rat_expr(real->is_negative() ? canon_rat_neg(*real) : *real);
  return std::nullopt;   // fora do alcance reconhecido: ausencia, nunca palpite
}

/**
 * @details Relata o módulo com canal estruturado de recusa.
 * @param value Valor cujo módulo é calculado.
 * @return FrontierReport com o módulo em sucesso; InvalidArgument "null_expression" para entrada nula e NotSupported fora do alcance.
 */
FrontierReport complex_abs_report(const Expression& value) {
  if (value.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::NullExpression};
  const auto result = complex_abs(value);
  if (!result) return FrontierReport{value, FailureKind::NotSupported, FailureDetail::None};
  return FrontierReport{*result, FailureKind::None, FailureDetail::None};
}

}  // namespace symmath