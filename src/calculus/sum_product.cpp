// Somatórias/produtórios simbólicos — famílias fechadas provadas, resto preservado.
//
// Reuso máximo: dobras exatas e substituição via calc_detail (series/integrate), coeficientes
// polinomiais via coefficient_list() público, apart() público, forma racional canônica
// (canon_rat_functions_equal) para VERIFICAR o telescópio, series_sum() existente (DEC-32)
// para a geométrica infinita. Nada aqui expande milhares de termos: o fallback direto é teto
// local (teto único kDirectRangeCap) só com limites literais inteiros.
#include "internal/ast_args.hpp"
#include "internal/atom_intern.hpp"

// Teto único do fallback direto de Sum e Product (NI-17: antes 64 somas / 32 produtos).
inline constexpr long long kDirectRangeCap = 64;
#include "internal/input_guards.hpp"
#include "symmath/calculus/sum_product.hpp"

#include "calc_detail.hpp"
#include "internal/poly_canon.hpp"

#include "symmath/algebra/expand.hpp"     // expand: apresentação canônica dos polinômios
#include "symmath/algebra/simplify.hpp"   // simplify: razão de Gosper (precedente radius_of_convergence)
#include "symmath/algebra/structural.hpp"  // [C-F13] substitute p/ reindexação de step
#include "symmath/algebra/rational.hpp"
#include "symmath/calculus/series.hpp"
#include "symmath/core/constants.hpp"

#include "internal/dense_rat_poly.hpp"  // [C-F19] gcd/divisão densos exatos de Gosper
#include "limit_detail.hpp"              // [C-F19] split_rat: razão racional de Gosper

#include <algorithm>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

namespace symmath {
// Declaracoes locais (uso so neste TU; removidas do header publico).
Result<Expression> sum_node(const Expression& term, const Expression& index, const Expression& lower, const Expression& upper);
Result<Expression> product_node(const Expression& term, const Expression& index, const Expression& lower, const Expression& upper);
Expression product_term(const Expression& node);
Expression product_index(const Expression& node);
Expression product_lower(const Expression& node);
Expression product_upper(const Expression& node);


namespace {

using calc_detail::fold_exact;

/**
 * @details Adaptador out-param sobre a fonte única input_guards::int_literal (sem segunda verdade de leitura de inteiro-literal); os chamadores deste TU mantêm o idiom local.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool int_literal(const Expression& e, long long& out) {
  const auto value = symmath::int_literal(e);
  if (!value) return false;
  out = *value;
  return true;
}

/**
 * @details Desloca uma expressão inteira literal por `delta`, ou adiciona `delta` simbolicamente quando não é literal.
 * @param e expressão a deslocar.
 * @param delta deslocamento inteiro.
 * @return Expressão deslocada.
 */
Expression shift_expr(const Expression& e, long long delta) {
  long long v;
  if (int_literal(e, v)) return number(v + delta);
  return fold_exact(make_add({e, number(delta)}));
}

/**
 * @details Calcula o número de termos de um intervalo fechado, exato para limites inteiros literais e simbólico caso contrário.
 * @param lo limite inferior.
 * @param hi limite superior.
 * @return hi − lo + 1.
 */
Expression count_expr(const Expression& lo, const Expression& hi) {
  long long l, h;
  if (int_literal(lo, l) && int_literal(hi, h) && h >= l && h - l < 9223372036854775807LL)
    return number(h - l + 1);
  return fold_exact(make_add({hi, make_mul({number(-1), lo}), number(1)}));
}

/**
 * @details Monta um resultado de somatório preservado sem avaliação, com o nó original e falha nomeada.
 * @param node nó Sum preservado.
 * @return SumOutcome UnevaluatedPreserved.
 */
SumOutcome preserved(const Expression& node) {
  SumOutcome o;
  o.value = node;
  o.status = SumStatus::UnevaluatedPreserved;
  o.failure = FailureKind::NotSupported;
  return o;
}

/**
 * @details Monta um resultado de somatório avaliado em forma fechada, sem falha estrutural.
 * @param value forma fechada avaliada.
 * @return SumOutcome Evaluated.
 */
SumOutcome evaluated(Expression value) {
  SumOutcome o;
  o.value = std::move(value);
  o.status = SumStatus::Evaluated;
  o.failure = FailureKind::None;
  return o;
}

/**
 * @details Monta um resultado de somatório divergente, sem valor, para divergência declarada.
 * @return SumOutcome Divergent com failure NotSupported.
 */
SumOutcome divergent() {
  SumOutcome o;
  o.status = SumStatus::Divergent;
  o.failure = FailureKind::NotSupported;
  return o;
}

/**
 * @details Calcula a soma de Faulhaber F_p(m) = Σ_{k=1}^m k^p para expoentes até 7.
 * @param p expoente da soma de potências.
 * @param m limite superior da soma.
 * @return Forma fechada polinomial em m (G&R 0.121).
 */
Expression faulhaber(long long p, const Expression& m) {
  const Expression m1 = fold_exact(make_add({m, number(1)}));
  const Expression two_m1 = fold_exact(make_add({make_mul({number(2), m}), number(1)}));
  switch (p) {
    case 0: return m;
    case 1: return fold_exact(make_mul({m, m1, rational(1, 2)}));
    case 2: return fold_exact(make_mul({m, m1, two_m1, rational(1, 6)}));
    case 3: return fold_exact(make_pow(fold_exact(make_mul({m, m1, rational(1, 2)})), number(2)));
    case 4: {
      const Expression q = fold_exact(make_add({make_mul({number(3), make_pow(m, number(2))}),
                                                make_mul({number(3), m}), number(-1)}));
      return fold_exact(make_mul({m, m1, two_m1, q, rational(1, 30)}));
    }
    case 5: {
      const Expression q = fold_exact(make_add({make_mul({number(2), make_pow(m, number(2))}),
                                                make_mul({number(2), m}), number(-1)}));
      return fold_exact(make_mul({make_pow(m, number(2)), make_pow(m1, number(2)), q, rational(1, 12)}));
    }
    case 6: {
      const Expression q = fold_exact(make_add({make_mul({number(3), make_pow(m, number(4))}),
                                                make_mul({number(6), make_pow(m, number(3))}),
                                                make_mul({number(-3), m}), number(1)}));
      return fold_exact(make_mul({m, m1, two_m1, q, rational(1, 42)}));
    }
    default: {  // p == 7
      const Expression q = fold_exact(make_add({make_mul({number(3), make_pow(m, number(4))}),
                                                make_mul({number(6), make_pow(m, number(3))}),
                                                make_mul({number(-1), make_pow(m, number(2))}),
                                                make_mul({number(-4), m}), number(2)}));
      return fold_exact(make_mul({make_pow(m, number(2)), make_pow(m1, number(2)), q, rational(1, 24)}));
    }
  }
}

/**
 * @details Decomposição polinomial em `index` via canon_polynomial (coeficientes simbólicos OK — coefficient_list() público recusa-os).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Coeficiente que ainda mencione o índice (ex.: sin(k) como átomo opaco) invalida a decomposição: não é constante em k.
 */
std::optional<std::vector<std::pair<long long, Expression>>> decompose_polynomial(
    const Expression& term, const Expression& index) {
  CanonBudget budget{1024};
  CanonAtoms registry;
  const auto poly = canon_polynomial(term, Assumptions{}, budget, &registry);
  if (!poly) return std::nullopt;
  const auto key = canon_atom_key(index, budget);
  if (!key) return std::nullopt;
  const AtomId index_atom = atom_intern(*key);
  std::vector<std::pair<long long, Expression>> terms;
  for (const auto& entry : *poly) {
    long long p = 0;
    std::vector<Expression> coeff_factors;
    for (const auto& monomial_entry : entry.first) {
      if (monomial_entry.first == index_atom) {
        p = static_cast<long long>(monomial_entry.second);
        continue;
      }
      // [A.9/L-STRINGS P1] CanonAtoms keyed por AtomId: lookup direto pelo id do monômio.
      const auto found = registry.find(monomial_entry.first);
      if (found == registry.end()) return std::nullopt;
      coeff_factors.push_back(monomial_entry.second > 1
                                   ? make_pow(found->second, number(monomial_entry.second))
                                   : found->second);
    }
    std::vector<Expression> all_factors{canon_rat_expr(entry.second)};
    all_factors.insert(all_factors.end(), coeff_factors.begin(), coeff_factors.end());
    const Expression coeff = all_factors.size() == 1 ? all_factors.front() : fold_exact(make_mul(all_factors));
    if (const auto r = coeff.try_rational(); r && r->is_zero()) continue;
    if (mentions(coeff, index)) return std::nullopt;
    terms.emplace_back(p, coeff);
  }
  return terms;
}

/**
 * @details Determina o grau máximo em `index` de um termo polinomial, recusando coeficientes que ainda mencionem o índice.
 * @param term termo candidato.
 * @param index índice.
 * @return Grau máximo, ou nullopt quando o termo não decompõe em polinômio.
 */
std::optional<long long> polynomial_degree(const Expression& term, const Expression& index) {
  const auto decomp = decompose_polynomial(term, index);
  if (!decomp || decomp->empty()) return std::nullopt;
  long long top = 0;
  for (const auto& term_entry : *decomp) top = std::max(top, term_entry.first);
  return top;
}

/**
 * @details Soma um polinomial em `index` por Faulhaber, até grau 7, sobre o intervalo dado.
 * @param term termo polinomial.
 * @param index índice.
 * @param lo limite inferior.
 * @param hi limite superior.
 * @return Forma fechada da soma, ou nullopt para grau maior que 7.
 */
std::optional<Expression> polynomial_sum(const Expression& term, const Expression& index,
                                         const Expression& lo, const Expression& hi) {
  const auto decomp = decompose_polynomial(term, index);
  if (!decomp) return std::nullopt;
  std::optional<Expression> acc;   // vazio = nenhum termo somado ainda (não Expression() nula)
  for (const auto& [p, coeff] : *decomp) {
    if (p > 7) return std::nullopt;
    const Expression range = fold_exact(make_add({faulhaber(p, hi),
                                                  make_mul({number(-1), faulhaber(p, shift_expr(lo, -1))})}));
    const Expression piece = fold_exact(make_mul({coeff, range}));
    acc = acc ? fold_exact(make_add({*acc, piece})) : piece;
  }
  return acc.value_or(number(0));   // decomposição vazia: soma vazia é zero exato, não nula
}

// --- Leitura geométrica a·r^{shift + scale·k} (com peso linear opcional k) --------
struct GeoRead {
  Expression coeff;
  Expression ratio;
  long long shift = 0;
  long long scale = 1;
  bool poly_factor = false;
};

/**
 * @details Lê um expoente da forma shift + scale·index, com deslocamento inteiro e escala racional inteira.
 * @param expo expoente a ler.
 * @param index índice.
 * @param shift deslocamento lido.
 * @param scale escala lida.
 * @return True somente para formas index, index + constante ou escala·index.
 */
bool read_exponent(const Expression& expo, const Expression& index, long long& shift, long long& scale) {
  if (expr_equal(expo, index)) { shift = 0; scale = 1; return true; }
  if (expo.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> parts;
    canon_flatten(expo, identity_of(AlgebraicNodeType::Add), parts);
    bool seen = false;
    long long const_sum = 0;
    for (const Expression& part : parts) {
      if (expr_equal(part, index)) {
        if (seen) return false;
        seen = true;
        continue;
      }
      long long v;
      if (!int_literal(part, v)) return false;
      const_sum += v;
    }
    if (!seen) return false;
    shift = const_sum; scale = 1; return true;
  }
  if (expo.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> parts;
    canon_flatten(expo, identity_of(AlgebraicNodeType::Mul), parts);
    bool seen = false;
    Rational mult(1);
    for (const Expression& part : parts) {
      if (expr_equal(part, index)) {
        if (seen) return false;
        seen = true;
        continue;
      }
      const auto lit = part.try_rational();
      if (!lit) return false;
      mult = canon_rat_mul(mult, *lit);
    }
    if (!seen || !mult.is_integer() || !mult.numerator().fits_long_long() || mult.is_zero())
      return false;
    shift = 0; scale = mult.numerator().to_long_long(); return true;
  }
  return false;
}

/**
 * @details Lê um termo como forma geométrica a·r^{shift+scale·k}, com peso linear opcional no índice.
 * @param term termo a ler.
 * @param index índice.
 * @return Leitura com coeficiente, razão, deslocamento, escala e flag de fator polinomial, ou nullopt.
 */
std::optional<GeoRead> read_geometric(const Expression& term, const Expression& index) {
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.empty()) factors.push_back(term);
  GeoRead read;
  std::vector<Expression> rest;
  bool ratio_seen = false;
  for (const Expression& factor : factors) {
    if (expr_equal(factor, index)) {
      if (read.poly_factor) return std::nullopt;
      read.poly_factor = true;
      continue;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        mentions(ast_arg_at(factor, 1), index)) {
      long long shift = 0, scale = 1;
      if (!read_exponent(ast_arg_at(factor, 1), index, shift, scale)) return std::nullopt;
      if (ratio_seen || mentions(ast_arg_at(factor, 0), index)) return std::nullopt;
      read.ratio = scale == 1 ? ast_arg_at(factor, 0)
                              : fold_exact(make_pow(ast_arg_at(factor, 0), number(scale)));
      read.shift = shift;
      ratio_seen = true;
      continue;
    }
    if (mentions(factor, index)) return std::nullopt;
    rest.push_back(factor);
  }
  if (!ratio_seen) return std::nullopt;
  read.coeff = rest.empty() ? Expression(number(1)) : fold_exact(make_mul(rest));
  return read;
}

/**
 * @details nonzero(r−1) declarado em qualquer ordem do Add (fold_exact pode inverter operandos).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool nonzero_minus_one_add_declared(const Expression& ratio, const Assumptions& hypotheses) {
  for (const Assumption& item : hypotheses.items()) {
    if (item.kind != PredicateKind::Nonzero) continue;
    if (item.subject.type() != identity_of(AlgebraicNodeType::Add)) continue;
    std::vector<Expression> parts;
    canon_flatten(item.subject, identity_of(AlgebraicNodeType::Add), parts);
    bool has_ratio = false, has_minus_one = false;
    for (const Expression& part : parts) {
      if (expr_equal(part, ratio)) has_ratio = true;
      if (const auto v = int_literal(part); v && *v == -1) has_minus_one = true;
    }
    if (has_ratio && has_minus_one && parts.size() == 2) return true;
  }
  return false;
}

/**
 * @details Forma fechada Σ a·r^k (sem fator polinomial): a_eff recolhe o deslocamento e o termo inicial; o fator geométrico é (r^{contagem} − 1)/(r − 1).
 * @return Expression produzido pela operação.
 * @note Única construção — os ramos racional/simbólico de finite_geometric só diferem nos portões que a antecedem.
 */
Expression geometric_closed_form(const GeoRead& read, const Expression& lo, const Expression& hi) {
  Expression a_eff = read.coeff;
  if (read.shift != 0) a_eff = fold_exact(make_mul({a_eff, make_pow(read.ratio, number(read.shift))}));
  a_eff = fold_exact(make_mul({a_eff, make_pow(read.ratio, lo)}));
  const Expression geom = fold_exact(make_mul({make_add({make_pow(read.ratio, count_expr(lo, hi)),
                                                         number(-1)}),
                                               make_pow(make_add({read.ratio, number(-1)}), number(-1))}));
  return fold_exact(make_mul({a_eff, geom}));
}

/**
 * @details Avalia uma soma geométrica finita a·r^k (ou a·k·r^k) em forma fechada, exigindo hipótese nonzero(r−1) para razão simbólica.
 * @param read leitura geométrica.
 * @param lo limite inferior.
 * @param hi limite superior.
 * @param hypotheses hipóteses declaradas.
 * @return Forma fechada, ou nullopt quando a família ou a hipótese necessária falta.
 */
std::optional<Expression> finite_geometric(const GeoRead& read, const Expression& lo,
                                           const Expression& hi,
                                           const Assumptions& hypotheses) {
  if (read.poly_factor) {
    // Σ a·k·r^k = a·(S(hi) − S(lo−1)), S(m) = (r − (m+1)r^{m+1} + m·r^{m+2})/(1−r)².
    const auto r = read.ratio.try_rational();
    if (r && r->is_one()) return std::nullopt;  // k·1^k é polinômio (caminho anterior)
    if (!r && !nonzero_minus_one_add_declared(read.ratio, hypotheses)) return std::nullopt;
    auto S = [&](const Expression& m) {
      const Expression m1 = fold_exact(make_add({m, number(1)}));
      const Expression numer = fold_exact(make_add({read.ratio,
                                                    make_mul({number(-1), m1,
                                                              make_pow(read.ratio, shift_expr(m, 1))}),
                                                    make_mul({m, make_pow(read.ratio, shift_expr(m, 2))})}));
      return fold_exact(make_mul({numer,
                                  make_pow(fold_exact(make_add({number(1),
                                                                make_mul({number(-1), read.ratio})})), number(-2))}));
    };
    return fold_exact(make_mul({read.coeff,
                                fold_exact(make_add({S(hi), make_mul({number(-1), S(shift_expr(lo, -1))})} ))}));
  }
  if (const auto r = read.ratio.try_rational()) {
    if (r->is_one()) return fold_exact(make_mul({read.coeff, count_expr(lo, hi)}));
    return geometric_closed_form(read, lo, hi);
  }
  if (!nonzero_minus_one_add_declared(read.ratio, hypotheses)) return std::nullopt;
  return geometric_closed_form(read, lo, hi);
}

// --- Telescópio racional de passo d: apart() → Σ c/(k+a); emparelha a com a+d de
// coeficiente −c (d comum a todos os pares). Termo = f(k) − f(k+d), f = Σ c/(k+a).
struct Telescope {
  Expression f;
  long long step = 1;
};
/**
 * @details Reconhece um termo telescópico racional como f(k) − f(k+d) a partir de frações parciais e verifica a diferença pela forma racional canônica.
 * @param term termo a testar.
 * @param index índice.
 * @return Função f e passo d, ou nullopt quando não há pareamento de polos opostos com passo comum.
 */
std::optional<Telescope> telescoping_f(const Expression& term, const Expression& index) {
  const Expression apart_form = apart(term, index);
  if (apart_form.is_null()) return std::nullopt;
  std::vector<Expression> summands;
  canon_flatten(apart_form, identity_of(AlgebraicNodeType::Add), summands);
  if (summands.empty()) summands.push_back(apart_form);
  std::vector<std::pair<long long, Rational>> entries;
  for (const Expression& summand : summands) {
    std::vector<Expression> factors;
    canon_flatten(summand, identity_of(AlgebraicNodeType::Mul), factors);
    if (factors.empty()) factors.push_back(summand);
    Rational coeff(1);
    bool fraction_seen = false;
    for (const Expression& factor : factors) {
      if (const auto lit = factor.try_rational()) {
        coeff = canon_rat_mul(coeff, *lit);
        continue;
      }
      if (factor.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(factor) != 2) return std::nullopt;
      const auto expo = ast_arg_at(factor, 1).try_rational();
      if (!expo || !expo->is_integer() || !expo->is_negative()) return std::nullopt;
      if (!expo->numerator().fits_long_long() || expo->numerator().to_long_long() != -1)
        return std::nullopt;
      std::vector<Expression> base_parts;
      canon_flatten(ast_arg_at(factor, 0), identity_of(AlgebraicNodeType::Add), base_parts);
      bool seen_index = false;
      long long shift = 0;
      for (const Expression& part : base_parts) {
        if (expr_equal(part, index)) {
          if (seen_index) return std::nullopt;
          seen_index = true;
          continue;
        }
        long long v;
        if (!int_literal(part, v)) return std::nullopt;
        shift += v;
      }
      if (!seen_index || fraction_seen) return std::nullopt;
      fraction_seen = true;
      bool merged = false;
      for (auto& entry : entries)
        if (entry.first == shift) {
          entry.second = canon_rat_add(entry.second, coeff);
          merged = true;
          break;
        }
      if (!merged) entries.emplace_back(shift, coeff);
    }
    if (!fraction_seen) return std::nullopt;
  }
  std::sort(entries.begin(), entries.end(),
            [](const auto& a, const auto& b) { return a.first < b.first; });
  std::vector<Expression> f_terms;
  long long step = -1;
  std::size_t i = 0;
  while (i < entries.size()) {
    const auto [a, c] = entries[i];
    if (c.is_zero()) { ++i; continue; }
    bool paired = false;
    for (std::size_t j = i + 1; j < entries.size(); ++j) {
      if (entries[j].second == canon_rat_neg(c) && entries[j].first > a) {
        if (step < 0) step = entries[j].first - a;
        if (entries[j].first - a != step) continue;
        f_terms.push_back(fold_exact(make_mul({canon_rat_expr(c),
                                               make_pow(fold_exact(make_add({index, number(a)})), number(-1))})));
        entries.erase(entries.begin() + static_cast<std::ptrdiff_t>(j));
        paired = true;
        break;
      }
    }
    if (!paired) return std::nullopt;
    ++i;
  }
  if (step < 0 || f_terms.empty()) return std::nullopt;
  const Expression f = f_terms.size() == 1 ? f_terms.front() : fold_exact(make_add(f_terms));
  // Verificação independente: f(k) − f(k+d) ≡ termo pela forma racional canônica.
  const Expression shifted_f = calc_detail::subst_var(f, index, fold_exact(make_add({index, number(step)})));
  const Expression diff = fold_exact(make_add({f, make_mul({number(-1), shifted_f})}));
  CanonBudget budget{1024};
  if (!canon_rat_functions_equal(diff, term, Assumptions{}, budget)) return std::nullopt;
  return Telescope{f, step};
}

/**
 * @details Indica se um termo dobrado é exatamente k·Γ(k+1), o telescópio fatorial.
 * @param folded termo dobrado.
 * @param index índice.
 * @return True somente para um único fator k e um único Γ(k+1).
 */
bool is_factorial_telescope(const Expression& folded, const Expression& index) {
  std::vector<Expression> factors;
  canon_flatten(folded, identity_of(AlgebraicNodeType::Mul), factors);
  bool has_index = false, has_gamma = false;
  for (const Expression& factor : factors) {
    if (expr_equal(factor, index)) {
      if (has_index) return false;
      has_index = true;
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Gamma &&
        ast_arg_count(factor) == 1 &&
        expr_equal(ast_arg_at(factor, 0), fold_exact(make_add({index, number(1)})))) {
      if (has_gamma) return false;
      has_gamma = true;
      continue;
    }
    return false;
  }
  return has_index && has_gamma;
}

/**
 * @details Avalia somas binomiais fechadas sobre o intervalo completo, incluindo Σ C(n,k), Σ (−1)^k C(n,k), Σ k·C(n,k) e hockey-stick.
 * @param folded termo dobrado.
 * @param index índice.
 * @param lo limite inferior.
 * @param hi limite superior.
 * @return Forma fechada, ou nullopt fora das famílias binomiais cobertas.
 */
std::optional<Expression> binomial_sum(const Expression& folded, const Expression& index,
                                       const Expression& lo, const Expression& hi) {
  std::vector<Expression> factors;
  canon_flatten(folded, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.empty()) factors.push_back(folded);
  bool has_nk = false, has_kn = false, has_sign = false, has_index = false;
  Expression n_expr, m_expr;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Binomial &&
        ast_arg_count(factor) == 2) {
      if (expr_equal(ast_arg_at(factor, 1), index)) {
        if (has_nk) return std::nullopt;
        has_nk = true; n_expr = ast_arg_at(factor, 0);
        continue;
      }
      long long m;
      if (expr_equal(ast_arg_at(factor, 0), index) && int_literal(ast_arg_at(factor, 1), m) && m >= 0) {
        if (has_kn) return std::nullopt;
        has_kn = true; m_expr = number(m);
        continue;
      }
      return std::nullopt;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), number(-1)) &&
        (expr_equal(ast_arg_at(factor, 1), index) ||
         (ast_arg_at(factor, 1).type() == identity_of(AlgebraicNodeType::Add) && mentions(ast_arg_at(factor, 1), index)))) {
      if (has_sign) return std::nullopt;
      has_sign = true;
      continue;
    }
    if (expr_equal(factor, index)) {
      if (has_index) return std::nullopt;
      has_index = true;
      continue;
    }
    return std::nullopt;
  }
  long long lo_v;
  const bool full_range = int_literal(lo, lo_v) && lo_v == 0 && expr_equal(hi, n_expr);
  if (has_nk && !has_sign && !has_index && full_range) return fold_exact(make_pow(number(2), n_expr));
  if (has_nk && has_sign && !has_index && full_range) return Expression(number(0));
  if (has_nk && has_index && !has_sign && full_range) {
    long long nv;
    if (int_literal(n_expr, nv) && nv == 0) return Expression(number(0));
    return fold_exact(make_mul({n_expr, make_pow(number(2), shift_expr(n_expr, -1))}));
  }
  if (has_nk && has_sign && has_index && full_range) return Expression(number(0));
  if (has_kn && !has_nk && !has_sign && !has_index && int_literal(lo, lo_v))
    return std::optional<Expression>{value_of(binomial(shift_expr(hi, 1), shift_expr(m_expr, 1)))};
  return std::nullopt;
}

// --- Leituras de séries infinitas ---------------------------------------------
struct PSeriesRead {
  Expression coeff;
  Rational p;  // > 0
};

/**
 * @details Expoente total de `index` numa base que é produto de potências puras do índice (k, k^2, k*k*k): devolve e se base == index^e, senão nullopt.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Necessário porque fold_exact pode deixar (k*k*k)^(-1) em vez de k^(-3) — medido em sum(1/(k*k*k),k,1,n).
 */
std::optional<Rational> index_power_exponent(const Expression& base, const Expression& index) {
  if (expr_equal(base, index)) return Rational(1);
  if (base.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(base) == 2) {
    if (expr_equal(ast_arg_at(base, 0), index)) return ast_arg_at(base, 1).try_rational();
    return std::nullopt;
  }
  if (base.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> parts;
    canon_flatten(base, identity_of(AlgebraicNodeType::Mul), parts);
    Rational total(0);
    for (const Expression& part : parts) {
      const auto e = index_power_exponent(part, index);
      if (!e) return std::nullopt;
      total = canon_rat_add(total, *e);
    }
    return total;
  }
  return std::nullopt;
}

/**
 * @details Lê um termo como p-série C·k^{-p}, expondo coeficiente e expoente total em `index`.
 * @param term termo a ler.
 * @param index índice.
 * @return Leitura com coeficiente e p positivo, ou nullopt quando não há potência negativa do índice.
 */
std::optional<PSeriesRead> read_p_series(const Expression& term, const Expression& index) {
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.empty()) factors.push_back(term);
  std::vector<Expression> rest;
  std::optional<Rational> p;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto base_exp = index_power_exponent(ast_arg_at(factor, 0), index);
      const auto expo = ast_arg_at(factor, 1).try_rational();
      if (base_exp && expo && expo->is_negative() && !p) {
        p = canon_rat_neg(canon_rat_mul(*base_exp, *expo));
        continue;
      }
    }
    if (mentions(factor, index)) return std::nullopt;
    rest.push_back(factor);
  }
  if (!p) return std::nullopt;
  PSeriesRead read;
  read.p = *p;
  read.coeff = rest.empty() ? Expression(number(1)) : fold_exact(make_mul(rest));
  return read;
}

struct AlternatingRead {
  Expression magnitude;
  long long shift = 0;  // expoente é index + shift
};

/**
 * @details Lê um termo alternado com fator (−1)^{index+shift}, expondo magnitude e deslocamento.
 * @param term termo a ler.
 * @param index índice.
 * @return Leitura alternada, ou nullopt quando não há fator de sinal único em `index`.
 */
std::optional<AlternatingRead> read_alternating(const Expression& term, const Expression& index) {
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.empty()) factors.push_back(term);
  std::vector<Expression> rest;
  std::optional<long long> shift;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), number(-1)) && mentions(ast_arg_at(factor, 1), index)) {
      long long s = 0, sc = 1;
      if (!read_exponent(ast_arg_at(factor, 1), index, s, sc) || sc != 1 || shift) return std::nullopt;
      shift = s;
      continue;
    }
    rest.push_back(factor);
  }
  if (!shift) return std::nullopt;
  AlternatingRead read;
  read.shift = *shift;
  read.magnitude = rest.empty() ? Expression(number(1)) : fold_exact(make_mul(rest));
  return read;
}

/**
 * @details Indica se um termo é exatamente 1/Γ(index+1), o inverso fatorial.
 * @param term termo examinado.
 * @param index índice.
 * @return True somente para Pow(Γ(index+1), −1).
 */
bool is_factorial_inverse(const Expression& term, const Expression& index) {
  return term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2 &&
         expr_equal(ast_arg_at(term, 1), number(-1)) &&
         ast_arg_at(term, 0).type() == identity_of(FunctionalNodeType::Fn) &&
         ast_arg_at(term, 0).fn_kind() == FnKind::Gamma && ast_arg_count(ast_arg_at(term, 0)) == 1 &&
         expr_equal(ast_arg_at(ast_arg_at(term, 0), 0), fold_exact(make_add({index, number(1)})));
}

/**
 * @details H(x, p) como nó: p == 1 usa a forma de um argumento (H(x)), como a Wolfram.
 * @return Expression produzido pela operação.
 */
Expression harmonic_number_expr(const Expression& x, long long p) {
  // x é literal/validado pelo chamador: Error aqui é invariante quebrada (trap via value_of).
  return value_of(p == 1 ? harmonic_number(x) : harmonic_number(x, number(p)));
}

/**
 * @details H(m, p) exato em ℚ por soma direta (m ≤ 64, mesmo teto do fallback direto).
 * @return Rational produzido pela operação.
 */
Rational harmonic_rational(long long m, long long p) {
  Rational acc(0);
  for (long long j = 1; j <= m; ++j) {
    Integer jp(1);
    for (long long e = 0; e < p; ++e) jp = jp * Integer(j);
    acc = canon_rat_add(acc, *canon_rat_div(Rational(1), Rational(jp)));
  }
  return acc;
}

/**
 * @details p-série de limites simbólicos: C·k^{-p} (p inteiro ≥ 1) de lo a hi vale C·(H(hi, p) − H(lo−1, p)) — forma de HarmonicNumber da Wolfram.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Só quando ao menos um limite NÃO é inteiro literal (ambos concretos seguem os caminhos existentes: direto ≤ 64 ou preservado); lo inteiro concreto < 1 fica fora.
 */
std::optional<Expression> p_series_symbolic_bounds(const Expression& folded,
                                                   const Expression& index,
                                                   const Expression& lower,
                                                   const Expression& upper) {
  const auto ps = read_p_series(folded, index);
  if (!ps || !ps->p.is_integer() || !ps->p.numerator().fits_long_long()) return std::nullopt;
  const long long p = ps->p.numerator().to_long_long();
  if (p < 1) return std::nullopt;
  if (is_extended(upper) && extended_kind_of(upper) == ExtendedKind::NegInfinity)
    return std::nullopt;
  long long lo_v, hi_v;
  const bool lo_int = int_literal(lower, lo_v), hi_int = int_literal(upper, hi_v);
  if (lo_int && hi_int) return std::nullopt;
  if (lo_int && lo_v < 1) return std::nullopt;
  std::optional<Expression> hi_term;
  if (hi_int && hi_v >= 1 && hi_v <= 64) {
    hi_term = canon_rat_expr(harmonic_rational(hi_v, p));
  } else if (hi_int) {
    return std::nullopt;  // hi ≤ 0 com lo simbólico: fora da família
  } else {
    hi_term = harmonic_number_expr(upper, p);
  }
  Expression diff = *hi_term;
  if (lo_int) {
    const long long m = lo_v - 1;
    if (m >= 1 && m <= 64) {
      diff = fold_exact(make_add({diff, make_mul({number(-1), canon_rat_expr(harmonic_rational(m, p))})}));
    } else if (m > 64) {
      diff = fold_exact(make_add({diff, make_mul({number(-1), harmonic_number_expr(number(m), p)})}));
    }  // m == 0: H(0, p) = 0, subtração omitida
  } else {
    diff = fold_exact(make_add({diff, make_mul({number(-1), harmonic_number_expr(shift_expr(lower, -1), p)})}));
  }
  return fold_exact(make_mul({ps->coeff, diff}));
}

/**
 * @details Devolve ζ(2m) em forma fechada com π para pares até 10, a partir de tabela exata verificada.
 * @param p expoente par.
 * @return π^p dividido pelo denominador tabelado, ou nullopt para p fora da tabela.
 */
std::optional<Expression> zeta_even(long long p) {
  // ζ(2m) = (-1)^{m+1} B_{2m} (2π)^{2m} / (2·(2m)!) — tabela exata verificada no Mathematica.
  struct Entry { long long p; long long denom; };
  static constexpr Entry kTable[] = {{2, 6}, {4, 90}, {6, 945}, {8, 9450}, {10, 93555}};
  for (const Entry& entry : kTable)
    if (entry.p == p) return fold_exact(make_mul({make_pow(pi(), number(p)), rational(1, entry.denom)}));
  return std::nullopt;
}

/**
 * @details Decompõe apart() em Σ c/(k+a) (polos simples, a racional): devolve (shift, coeff) ou nullopt se qualquer parcela não for fração simples (polinômio, polo repetido, denominador não-linear).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Reuso: telescoping_f exige shifts inteiros; digamma aceita ℚ.
 */
std::optional<std::vector<std::pair<Rational, Rational>>> parse_simple_poles(
    const Expression& apart_form, const Expression& index) {
  std::vector<Expression> summands;
  canon_flatten(apart_form, identity_of(AlgebraicNodeType::Add), summands);
  if (summands.empty()) summands.push_back(apart_form);
  std::vector<std::pair<Rational, Rational>> entries;
  for (const Expression& summand : summands) {
    std::vector<Expression> factors;
    canon_flatten(summand, identity_of(AlgebraicNodeType::Mul), factors);
    if (factors.empty()) factors.push_back(summand);
    Rational coeff(1);
    bool fraction_seen = false;
    for (const Expression& factor : factors) {
      if (const auto lit = factor.try_rational()) {
        coeff = canon_rat_mul(coeff, *lit);
        continue;
      }
      if (factor.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(factor) != 2) return std::nullopt;
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (!exponent || *exponent != Rational(-1)) return std::nullopt;   // expoente não-racional: fora
      Rational shift(0);
      if (!expr_equal(ast_arg_at(factor, 0), index)) {
        std::vector<Expression> parts;
        canon_flatten(ast_arg_at(factor, 0), identity_of(AlgebraicNodeType::Add), parts);
        bool seen = false;
        for (const Expression& part : parts) {
          if (expr_equal(part, index)) {
            if (seen) return std::nullopt;
            seen = true;
            continue;
          }
          const auto lit = part.try_rational();
          if (!lit) return std::nullopt;
          shift = canon_rat_add(shift, *lit);
        }
        if (!seen) return std::nullopt;
      }
      if (fraction_seen) return std::nullopt;
      fraction_seen = true;
      entries.emplace_back(shift, coeff);
    }
    if (!fraction_seen) return std::nullopt;
  }
  return entries;
}

/**
 * @details Σ_{k=lo}^{hi} c/(k+a) = c·(ψ(hi+1+a) − ψ(lo+a)) — só limite finito (hi→∞ diverge salvo telescópio, já tratado antes).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Polos simples via apart() sobre ℚ.
 */
std::optional<Expression> digamma_linear_sum(const Expression& folded, const Expression& index,
                                             const Expression& lower, const Expression& upper) {
  if (is_extended(upper) && extended_kind_of(upper) == ExtendedKind::PosInfinity)
    return std::nullopt;
  const Expression apart_form = apart(folded, index);
  if (apart_form.is_null()) return std::nullopt;
  const auto entries = parse_simple_poles(apart_form, index);
  if (!entries) return std::nullopt;
  std::vector<Expression> terms;
  for (const auto& [shift, coeff] : *entries) {
    const Expression shift_e = canon_rat_expr(shift);
    const Expression hi_arg = fold_exact(make_add({upper, number(1), shift_e}));
    const Expression lo_arg = fold_exact(make_add({lower, shift_e}));
    terms.push_back(fold_exact(make_mul(
        {canon_rat_expr(coeff),
         make_add({value_of(digamma(hi_arg)), make_mul({number(-1), value_of(digamma(lo_arg))})})} )));
  }
  return terms.size() == 1 ? terms.front() : fold_exact(make_add(terms));
}

/**
 * @details Coeficiente de um monômio em `index`: devolve (coeff, grau) ou nullopt.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<std::pair<Rational, int>> poly_term(const Expression& part,
                                                  const Expression& index) {
  if (const auto lit = part.try_rational()) return std::make_pair(*lit, 0);
  if (expr_equal(part, index)) return std::make_pair(Rational(1), 1);
  if (part.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(part) == 2 &&
      expr_equal(ast_arg_at(part, 0), index)) {
    const auto e = ast_arg_at(part, 1).try_rational();
    if (e && e->is_integer() && e->numerator().fits_long_long() &&
        e->numerator().to_long_long() >= 0 && e->numerator().to_long_long() <= 2)
      return std::make_pair(Rational(1), static_cast<int>(e->numerator().to_long_long()));
    return std::nullopt;
  }
  if (part.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(part, identity_of(AlgebraicNodeType::Mul), factors);
    Rational coeff(1);
    int degree = -1;
    for (const Expression& f : factors) {
      if (const auto lit = f.try_rational()) {
        coeff = canon_rat_mul(coeff, *lit);
        continue;
      }
      if (degree >= 0) return std::nullopt;
      const auto sub = poly_term(f, index);
      if (!sub || sub->first != Rational(1) || sub->second < 1) return std::nullopt;
      degree = sub->second;
    }
    if (degree < 0) return std::nullopt;
    return std::make_pair(coeff, degree);
  }
  return std::nullopt;
}

/**
 * @details C/(lead·k² + b·k + c) com discriminante < 0 (irredutível sobre ℚ): raízes r± = (−b' ± i√(−D))/2 (b', c' mônicos); frações parciais sobre ℚ(i): Σ = C·A·[(ψ(hi+1−r₊) − ψ(lo−r₊)) − (ψ(hi+1−r₋) − ψ(lo−r₋))],  A = −i/√(−D) Infinito: ψ(hi+1−r) ~ log hi cancela no par ⇒ Σ = C·A·(ψ(lo−r₋) − ψ(lo−r₊)).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> quadratic_digamma_sum(const Expression& folded,
                                                const Expression& index,
                                                const Expression& lower,
                                                const Expression& upper, bool infinite) {
  std::vector<Expression> factors;
  canon_flatten(folded, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.empty()) factors.push_back(folded);
  Expression coeff_expr = number(1);
  const Expression* denom_pow = nullptr;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 1), number(-1))) {
      if (denom_pow) return std::nullopt;
      denom_pow = &factor;
      continue;
    }
    if (mentions(factor, index)) return std::nullopt;
    coeff_expr = fold_exact(make_mul({coeff_expr, factor}));
  }
  if (!denom_pow) return std::nullopt;
  std::vector<Expression> parts;
  canon_flatten(ast_arg_at(*denom_pow, 0), identity_of(AlgebraicNodeType::Add), parts);
  Rational lead(0), b(0), c(0);
  for (const Expression& part : parts) {
    const auto t = poly_term(part, index);
    if (!t) return std::nullopt;
    if (t->second == 2) lead = canon_rat_add(lead, t->first);
    else if (t->second == 1) b = canon_rat_add(b, t->first);
    else c = canon_rat_add(c, t->first);
  }
  if (lead.is_zero()) return std::nullopt;
  const Rational bp = canon_rat_div(b, lead).value_or(Rational(0));
  const Rational cp = canon_rat_div(c, lead).value_or(Rational(0));
  const Rational disc = canon_rat_add(canon_rat_mul(bp, bp), canon_rat_mul(Rational(-4), cp));
  if (!(disc < Rational(0))) return std::nullopt;  // D ≥ 0: apart() cobre o real
  const Rational neg_disc = canon_rat_mul(Rational(-1), disc);
  const Expression sqrt_disc = make_pow(canon_rat_expr(neg_disc), rational(1, 2));
  const Expression half_bp = canon_rat_expr(canon_rat_mul(bp, Rational(1, 2)));
  // Shifts com I EXPLÍCITO (não complex_number): fold_exact dobra √4→2 e
  // −1/2·2·I→−I; Complex como nó não dobra em Add (medido).
  const Expression shift_plus = fold_exact(
      make_add({half_bp, make_mul({rational(-1, 2), sqrt_disc, constant("I")})}));  // −r₊
  const Expression shift_minus = fold_exact(
      make_add({half_bp, make_mul({rational(1, 2), sqrt_disc, constant("I")})}));  // −r₋
  const Expression amp = fold_exact(make_mul(
      {number(-1), make_pow(canon_rat_expr(neg_disc), rational(-1, 2)), constant("I")}));
  const auto psi = [&](const Expression& shift) {
    return fold_exact(make_add({lower, shift}));
  };
  const Expression lo_plus = psi(shift_plus);
  const Expression lo_minus = psi(shift_minus);
  Expression total;
  if (infinite) {
    total = fold_exact(make_mul(
        {amp, make_add({make_mul({number(-1), value_of(digamma(lo_plus))}), value_of(digamma(lo_minus))})}));
  } else {
    const Expression hi_plus = fold_exact(make_add({upper, number(1), shift_plus}));
    const Expression hi_minus = fold_exact(make_add({upper, number(1), shift_minus}));
    const Expression diff_plus =
        make_add({value_of(digamma(hi_plus)), make_mul({number(-1), value_of(digamma(lo_plus))})});
    const Expression diff_minus =
        make_add({value_of(digamma(hi_minus)), make_mul({number(-1), value_of(digamma(lo_minus))})});
    total = fold_exact(make_mul({amp, make_add({diff_plus, make_mul({number(-1), diff_minus})})}));
  }
  return fold_exact(make_mul({coeff_expr, total}));
}

/**
 * @details Avalia somas infinitas de famílias fechadas (geométrica, p-série, alternada, fatorial e telescópio), divergência provada ou preservação sem palpite.
 * @param folded termo dobrado.
 * @param index índice.
 * @param lo limite inicial.
 * @param hypotheses hipóteses declaradas.
 * @return Forma fechada, divergência declarada ou nó Sum preservado.
 */
SumOutcome infinite_sum(const Expression& folded, const Expression& index, const Expression& lo,
                        const Assumptions& hypotheses) {
  if (!mentions(folded, index)) {
    if (const auto r = folded.try_rational()) {
      if (!r->is_zero()) return divergent();
      return evaluated(number(0));
    }
    return preserved(value_of(sum_node(folded, index, lo, positive_infinity())));
  }
  // Polinômio de grau ≥ 1: termos não tendem a 0 ⇒ diverge.
  if (const auto degree = polynomial_degree(folded, index); degree && *degree >= 1) return divergent();
  // Geométrica / aritmético-geométrica: delega a series_sum (DEC-32).
  long long start;
  if (int_literal(lo, start) && start >= -64 && start <= 64) {
    const SeriesSumOutcome outcome = series_sum(folded, index, lo, hypotheses);
    if (outcome.resolved()) {
      SumOutcome o;
      o.value = outcome.value;
      o.status = SumStatus::Evaluated;
      o.failure = FailureKind::None;
      o.conditions = outcome.conditions;
      return o;
    }
    if (outcome.status == SeriesSumStatus::RefusedDivergent) return divergent();
  }
  // p-série: C·k^{-p}.
  if (const auto ps = read_p_series(folded, index)) {
    bool coeff_ok = false;
    if (const auto c = ps->coeff.try_rational()) coeff_ok = !c->is_zero();
    else coeff_ok = hypotheses.has_positive(ps->coeff);
    if (coeff_ok) {
      if (ps->p.is_integer() && ps->p.numerator().fits_long_long() &&
          ps->p.numerator().to_long_long() > 1) {
        const long long p = ps->p.numerator().to_long_long();
        Expression total;
        if (const auto zeta_even_value = zeta_even(p)) {
          total = *zeta_even_value;
        } else {
          // Ímpar (3, 5, 7, ...): sem forma elementar em π — nó Zeta(p) fechado.
          total = value_of(zeta(number(p)));
        }
        // lo ≠ 1: subtrai a soma parcial Σ_{k<lo} (exata ≤ 64; acima, H(lo−1, p)).
        long long lo_v;
        if (int_literal(lo, lo_v) && lo_v > 1) {
          if (lo_v - 1 <= 64) {
            total = fold_exact(make_add({total, make_mul({number(-1), canon_rat_expr(harmonic_rational(lo_v - 1, p))})}));
          } else {
            total = fold_exact(make_add({total, make_mul({number(-1), harmonic_number_expr(number(lo_v - 1), p)})}));
          }
        } else if (!int_literal(lo, lo_v) || lo_v < 1) {
          return preserved(value_of(sum_node(folded, index, lo, positive_infinity())));
        }
        return evaluated(fold_exact(make_mul({ps->coeff, total})));
      }
      if (!ps->p.is_integer() || ps->p.numerator().to_long_long() <= 1)
        return divergent();
      return preserved(value_of(sum_node(folded, index, lo, positive_infinity())));
    }
  }
  // Alternada com magnitude 1/k a partir de 1: Σ(-1)^{k+c}/k = -(-1)^c · ln 2.
  if (const auto alt = read_alternating(folded, index)) {
    if (const auto ps = read_p_series(alt->magnitude, index)) {
      if (const auto c = ps->coeff.try_rational(); c && c->is_one() && ps->p.is_integer() &&
          ps->p.numerator().to_long_long() == 1) {
        long long lo_v;
        if (int_literal(lo, lo_v) && lo_v == 1) {
          const long long sign = (alt->shift % 2 == 0) ? -1 : 1;
          return evaluated(fold_exact(make_mul({number(sign), log(number(2))})));
        }
      }
    }
  }
  // Σ 1/k! a partir de lo ∈ [0,16]: e − Σ_{j<lo} 1/j! (fatorial racional exato).
  if (is_factorial_inverse(folded, index)) {
    long long lo_v;
    if (int_literal(lo, lo_v) && lo_v >= 0 && lo_v <= 16) {
      Rational partial(1);  // j = 0
      Rational fact(1);
      for (long long j = 1; j < lo_v; ++j) {
        fact = canon_rat_mul(fact, Rational(j));
        partial = canon_rat_add(partial, *canon_rat_div(Rational(1), fact));
      }
      if (lo_v == 0) return evaluated(euler());
      return evaluated(fold_exact(make_add({euler(), make_mul({number(-1), canon_rat_expr(partial)})})));
    }
  }
  // Telescópio infinito: f(k) − f(k+1) com f = Σ c/(k+a) → 0 ⇒ Σ = f(lo).
  if (const auto telescope = telescoping_f(folded, index)) {
    // Σ_{k≥lo} = Σ_{j=0}^{d−1} f(lo+j) (f(hi+1+j) → 0 por ser soma de c/(k+a)).
    std::vector<Expression> parts;
    for (long long j = 0; j < telescope->step; ++j)
      parts.push_back(calc_detail::subst_var(telescope->f, index, shift_expr(lo, j)));
    return evaluated(parts.size() == 1 ? parts.front() : fold_exact(make_add(parts)));
  }
  if (const auto d = quadratic_digamma_sum(folded, index, lo, positive_infinity(), true))
    return evaluated(*d);
  return preserved(value_of(sum_node(folded, index, lo, positive_infinity())));
}

/**
 * @details Avalia um nó Sum existente lendo termo, índice e limites dele.
 * @param node nó Sum.
 * @return Resultado da avaliação, ou preservação do nó quando algum campo está ausente.
 */
SumOutcome evaluate_sum_node(const Expression& node) {
  const Expression term = sum_term(node), index = sum_index(node);
  const Expression lo = sum_lower(node), hi = sum_upper(node);
  if (term.is_null() || index.is_null() || lo.is_null() || hi.is_null())
    return preserved(node);
  return evaluate_sum(term, index, lo, hi);
}

}  // namespace

// --- Nós Sum/Product/Binomial ---------------------------------------------------
Result<Expression> sum_node(const Expression& term, const Expression& index, const Expression& lower,
                    const Expression& upper) {
  if (term.is_null() || index.is_null() || lower.is_null() || upper.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::SumNodeTermoELimitesDevemSerExpressoesNaoNulas};
  // Core factory (Calculus::Sum, Expression-returning): desambiguar do overload
  // Result-returning acima via ponteiro de função tipado.
  using CoreMakeSum = Expression (*)(const Expression&, const Expression&, const Expression&,
                                     const Expression&);
  return static_cast<CoreMakeSum>(&make_sum)(term, index, lower, upper);
}

Result<Expression> product_node(const Expression& term, const Expression& index, const Expression& lower,
                        const Expression& upper) {
  if (term.is_null() || index.is_null() || lower.is_null() || upper.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::ProductNodeTermoELimitesDevemSerExpressoesNaoNulas};
  // Core factory (Calculus::Product, Expression-returning): desambiguar do overload
  // Result-returning acima via ponteiro de função tipado.
  using CoreMakeProduct = Expression (*)(const Expression&, const Expression&, const Expression&,
                                         const Expression&);
  return static_cast<CoreMakeProduct>(&make_product)(term, index, lower, upper);
}

Result<Expression> binomial(const Expression& n, const Expression& k) {
  if (n.is_null() || k.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::BinomialArgumentosNaoNulosExigidos};
  return make_fn(FnKind::Binomial, {n, k});
}

Result<Expression> harmonic_number(const Expression& x) {
  if (x.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::HarmonicNumberArgumentoNaoNuloExigido};
  return make_fn(FnKind::HarmonicNumber, {x});
}

Result<Expression> harmonic_number(const Expression& x, const Expression& p) {
  if (x.is_null() || p.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::HarmonicNumberArgumentosNaoNulosExigidos};
  return make_fn(FnKind::HarmonicNumber, {x, p});
}

Result<Expression> zeta(const Expression& p) {
  if (p.is_null()) return Error{FailureKind::InvalidArgument, FailureDetail::ZetaArgumentoNaoNuloExigido};
  return make_fn(FnKind::Zeta, {p});
}

Result<Expression> zeta_deriv(const Expression& k, const Expression& s) {
  if (k.is_null() || s.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::ZetaDerivArgumentosNaoNulosExigidos};
  const auto order = k.try_rational();
  if (!order || !order->is_integer() || !order->numerator().fits_long_long() ||
      order->numerator().to_long_long() < 0)
    return Error{FailureKind::InvalidArgument, FailureDetail::ZetaDerivOrdemKDeveSerInteiro0};
  if (order->numerator().to_long_long() == 0) return zeta(s);
  return make_fn(FnKind::ZetaDeriv, {k, s});
}

Result<Expression> polygamma(const Expression& n, const Expression& z) {
  if (n.is_null() || z.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::PolygammaArgumentosNaoNulosExigidos};
  return make_fn(FnKind::PolyGamma, {n, z});
}

Result<Expression> digamma(const Expression& z) { return polygamma(number(0), z); }

// --- Polinômios especiais [C-F15] ---------------------------------------------
// Driver único das recorrências de três termos: P_0/P_1 explícitos, depois
// step(P_{k-1}, P_k, k) -> P_{k+1} para k = 1..n-1, com coeficientes
// exatos em ℚ (Integer/Rational da casa). A forma final é expandida.
namespace {
constexpr long long kSpecialPolyNMax = 64;  // teto local (mesmo do Hermite de ode_exact)

/// Driver de recorrência de três termos de polinômio especial (P0, P1, step), com teto n≤64 e expansão final.
Result<Expression> special_poly_recurrence(long long n, const Expression& x, const char* family,
                                          Expression p0, Expression p1,
                                          const std::function<Expression(const Expression&, const Expression&,
                                                                         long long)>& step) {
  (void)family;
  if (x.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::SpecialPolynomialVariavelNaoNulaExigida};
  if (n < 0)
    return Error{FailureKind::InvalidArgument, FailureDetail::SpecialPolynomialNNegativo};
  if (n > kSpecialPolyNMax)
    return Error{FailureKind::ResourceLimit, FailureDetail::SpecialPolynomialNAcimaDoTetoLocal64};
  Expression current = (n == 0) ? p0 : (n == 1 ? p1 : p0);
  if (n >= 2) {
    Expression previous = p0;
    current = p1;
    for (long long k = 1; k < n; ++k) {
      Expression next = step(previous, current, k);
      if (next.is_null())
        return Error{FailureKind::NotSupported, FailureDetail::SpecialPolynomialRecorrenciaSemForma};
      previous = current;
      current = next;
    }
  }
  const Expression expanded = expand(current);
  return expanded.is_null() ? current : expanded;
}

/// Dispatche o polinômio especial pelo n como Expression (inteiro >= 0); a fábrica make gera a recorrência.
Result<Expression> special_poly_from_expression(const Expression& n_expr, const Expression& x,
                                               const char* family,
                                               Result<Expression> (*make)(long long, const Expression&)) {
  (void)family;
  if (n_expr.is_null() || x.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::SpecialPolynomialArgumentosNaoNulosExigidos};
  const auto order = n_expr.try_rational();
  if (!order || !order->is_integer() || !order->numerator().fits_long_long())
    return Error{FailureKind::InvalidArgument, FailureDetail::SpecialPolynomialNDeveSerInteiro0};
  return make(order->numerator().to_long_long(), x);
}
}  // namespace

Result<Expression> legendre_p(long long n, const Expression& x) {
  return special_poly_recurrence(n, x, "legendre_p", number(1), x,
                                 [&](const Expression& previous, const Expression& current,
                                     long long k) {
                                   // (n+1)P_{n+1} = (2n+1)x P_n - n P_{n-1}
                                   const Expression numerator = fold_exact(make_add({
                                       make_mul({number(2 * k + 1), x, current}),
                                       make_mul({number(-k), previous})}));
                                   return fold_exact(make_mul({canon_rat_expr(Rational(1, k + 1)), numerator}));
                                 });
}
Result<Expression> legendre_p(const Expression& n, const Expression& x) {
  return special_poly_from_expression(n, x, "legendre_p", &legendre_p);
}

Result<Expression> chebyshev_t(long long n, const Expression& x) {
  return special_poly_recurrence(n, x, "chebyshev_t", number(1), x,
                                 [&](const Expression& previous, const Expression& current,
                                     long long) {
                                   // T_{n+1} = 2x T_n - T_{n-1}
                                   return fold_exact(make_add({make_mul({number(2), x, current}),
                                                               make_mul({number(-1), previous})}));
                                 });
}
Result<Expression> chebyshev_t(const Expression& n, const Expression& x) {
  return special_poly_from_expression(n, x, "chebyshev_t", &chebyshev_t);
}

Result<Expression> chebyshev_u(long long n, const Expression& x) {
  if (x.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::SpecialPolynomialVariavelNaoNulaExigida};
  return special_poly_recurrence(n, x, "chebyshev_u", number(1),
                                 fold_exact(make_mul({number(2), x})),
                                 [&](const Expression& previous, const Expression& current,
                                     long long) {
                                   // U_{n+1} = 2x U_n - U_{n-1}
                                   return fold_exact(make_add({make_mul({number(2), x, current}),
                                                               make_mul({number(-1), previous})}));
                                 });
}
Result<Expression> chebyshev_u(const Expression& n, const Expression& x) {
  return special_poly_from_expression(n, x, "chebyshev_u", &chebyshev_u);
}

Result<Expression> laguerre_l(long long n, const Expression& x) {
  if (x.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::SpecialPolynomialVariavelNaoNulaExigida};
  return special_poly_recurrence(n, x, "laguerre_l", number(1),
                                 fold_exact(make_add({number(1), make_mul({number(-1), x})})),
                                 [&](const Expression& previous, const Expression& current,
                                     long long k) {
                                   // (n+1)L_{n+1} = (2n+1-x) L_n - n L_{n-1}
                                   const Expression numerator = fold_exact(make_add({
                                       make_mul({make_add({number(2 * k + 1), make_mul({number(-1), x})}),
                                                 current}),
                                       make_mul({number(-k), previous})}));
                                   return fold_exact(make_mul({canon_rat_expr(Rational(1, k + 1)), numerator}));
                                 });
}
Result<Expression> laguerre_l(const Expression& n, const Expression& x) {
  return special_poly_from_expression(n, x, "laguerre_l", &laguerre_l);
}

Result<Expression> laguerre_l_alpha(long long n, const Rational& alpha, const Expression& x) {
  if (alpha.is_negative())
    return Error{FailureKind::InvalidArgument, FailureDetail::SpecialPolynomialAlphaDeveSerRacional0};
  if (alpha.is_zero()) return laguerre_l(n, x);  // alpha = 0: redução exata a L_n
  if (x.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::SpecialPolynomialVariavelNaoNulaExigida};
  return special_poly_recurrence(
      n, x, "laguerre_l_alpha", number(1),
      fold_exact(make_add({canon_rat_expr(canon_rat_add(Rational(1), alpha)),
                           make_mul({number(-1), x})})),
      [&](const Expression& previous, const Expression& current, long long k) {
        // (k+1)L_{k+1}^(alpha) = (2k+1+alpha-x) L_k^(alpha) - (k+alpha) L_{k-1}^(alpha)
        const Expression numerator = fold_exact(make_add({
            make_mul({make_add({canon_rat_expr(canon_rat_add(Rational(2 * k + 1), alpha)),
                                make_mul({number(-1), x})}),
                      current}),
            make_mul({canon_rat_expr(canon_rat_neg(canon_rat_add(Rational(k), alpha))), previous})}));
        return fold_exact(make_mul({canon_rat_expr(Rational(1, k + 1)), numerator}));
      });
}
Result<Expression> laguerre_l_alpha(long long n, const Expression& alpha, const Expression& x) {
  if (alpha.is_null() || x.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::SpecialPolynomialArgumentosNaoNulosExigidos};
  const auto alpha_rational = alpha.try_rational();
  if (!alpha_rational)
    return Error{FailureKind::InvalidArgument, FailureDetail::SpecialPolynomialAlphaDeveSerRacional0};
  return laguerre_l_alpha(n, *alpha_rational, x);
}
Result<Expression> laguerre_l_alpha(const Expression& n, const Expression& alpha,
                                    const Expression& x) {
  if (n.is_null() || alpha.is_null() || x.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::SpecialPolynomialArgumentosNaoNulosExigidos};
  const auto order = n.try_rational();
  if (!order || !order->is_integer() || !order->numerator().fits_long_long())
    return Error{FailureKind::InvalidArgument, FailureDetail::SpecialPolynomialNDeveSerInteiro0};
  return laguerre_l_alpha(order->numerator().to_long_long(), alpha, x);
}

Result<Expression> hermite_h(long long n, const Expression& x) {
  if (x.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::SpecialPolynomialVariavelNaoNulaExigida};
  return special_poly_recurrence(n, x, "hermite_h", number(1),
                                 fold_exact(make_mul({number(2), x})),
                                 [&](const Expression& previous, const Expression& current,
                                     long long k) {
                                   // H_{n+1} = 2x H_n - 2n H_{n-1}
                                   return fold_exact(make_add({make_mul({number(2), x, current}),
                                                               make_mul({number(-2 * k), previous})}));
                                 });
}
Result<Expression> hermite_h(const Expression& n, const Expression& x) {
  return special_poly_from_expression(n, x, "hermite_h", &hermite_h);
}

// [C-F20 hyperexpand] Série de Pochhammer de 2F1: coeficiente k+1 a partir
// de k pela recorrência exata em ℚ coeff *= (a+k)(b+k)/((c+k)(k+1)). A série
// terminante (a ou b inteiro <= 0) vira polinômio finito em z. Quando só a
// forma de Kummer termina — 2F1(a,b;c;z) = (1-z)^(c-a-b) * 2F1(c-a,c-b;c;z)
// com c-a ou c-b inteiro <= 0 — publica-se (1-z)^(c-a-b) vezes o polinômio
// transformado (grau <= 64). Sem terminação em nenhuma das duas formas,
// recusa 'hyperexpand_series_not_terminating'; z racional fora de |z| < 1
// também recusa nesse canal (fatia verificada pela série original, |z| < 1).
Result<Expression> hyperexpand(const Expression& expression) {
  if (expression.is_null() || expression.type() != identity_of(FunctionalNodeType::Fn) ||
      expression.fn_kind() != FnKind::Hypergeometric2F1 || ast_arg_count(expression) != 4)
    return Error{FailureKind::InvalidArgument, FailureDetail::HyperexpandInvalidExpression};
  const Expression a_expr = ast_arg_at(expression, 0);
  const Expression b_expr = ast_arg_at(expression, 1);
  const Expression c_expr = ast_arg_at(expression, 2);
  const Expression z_expr = ast_arg_at(expression, 3);
  const auto a = a_expr.try_rational();
  const auto b = b_expr.try_rational();
  const auto c = c_expr.try_rational();
  if (!a || !b || !c)
    return Error{FailureKind::NotSupported, FailureDetail::HyperexpandParametersNotRational};
  if (c->is_integer() && c->sign() <= 0)
    return Error{FailureKind::NotSupported, FailureDetail::HyperexpandCPole};
  auto nonpositive_degree = [](const Rational& value) -> std::optional<long long> {
    if (!value.is_integer() || value.sign() > 0 || !value.numerator().fits_long_long())
      return std::nullopt;
    return -value.numerator().to_long_long();
  };
  const auto z_rational = z_expr.try_rational();
  // Polinômio terminante em ℚ para os parâmetros dados (mesma recorrência da
  // fatia original); `degree` já é min dos graus não-positivos presentes.
  auto terminating_polynomial = [&](const Rational& a_eff, const Rational& b_eff,
                                    const Rational& c_eff, long long degree) -> Result<Expression> {
    Rational coefficient(1);
    Rational z_power(1);
    std::vector<Expression> terms;
    for (long long k = 0; k <= degree; ++k) {
      if (k > 0) {
        const Rational numerator = canon_rat_mul(canon_rat_add(a_eff, Rational(k - 1)),
                                                 canon_rat_add(b_eff, Rational(k - 1)));
        const Rational denominator =
            canon_rat_mul(canon_rat_add(c_eff, Rational(k - 1)), Rational(k));
        if (denominator.is_zero())
          return Error{FailureKind::NotSupported, FailureDetail::HyperexpandCPole};
        const auto next = canon_rat_div(canon_rat_mul(coefficient, numerator), denominator);
        if (!next) return Error{FailureKind::NotSupported, FailureDetail::HyperexpandCPole};
        coefficient = *next;
        if (z_rational) z_power = canon_rat_mul(z_power, *z_rational);
      }
      if (coefficient.is_zero()) continue;
      Expression term;
      if (z_rational) {
        term = canon_rat_expr(canon_rat_mul(coefficient, z_power));
      } else if (k == 0) {
        term = canon_rat_expr(coefficient);
      } else {
        term = fold_exact(make_mul({canon_rat_expr(coefficient), make_pow(z_expr, number(k))}));
      }
      if (!term.is_null() && !(term.type() == identity_of(NumericNodeType::Rational) &&
                               term.try_rational().value_or(Rational(0)).is_zero()))
        terms.push_back(term);
    }
    if (terms.empty()) return Result<Expression>(number(0));
    const Expression joined = terms.size() == 1 ? terms.front() : make_add(terms);
    const Expression expanded = expand(joined);
    return Result<Expression>(expanded.is_null() ? joined : expanded);
  };
  const auto degree_a = nonpositive_degree(*a);
  const auto degree_b = nonpositive_degree(*b);
  if (degree_a || degree_b) {
    const long long degree =
        degree_a && degree_b ? std::min(*degree_a, *degree_b)
                             : (degree_a ? *degree_a : *degree_b);
    if (degree > kSpecialPolyNMax)
      return Error{FailureKind::ResourceLimit, FailureDetail::HyperexpandDegreeOverBudget};
    return terminating_polynomial(*a, *b, *c, degree);
  }
  // Kummer: só quando a forma transformada termina (c-a ou c-b inteiro <= 0)
  // e a original não termina (caminho acima já tratou esse caso).
  const Rational a_prime = canon_rat_sub(*c, *a);
  const Rational b_prime = canon_rat_sub(*c, *b);
  const auto degree_ap = nonpositive_degree(a_prime);
  const auto degree_bp = nonpositive_degree(b_prime);
  if (!degree_ap && !degree_bp)
    return Error{FailureKind::NotSupported, FailureDetail::HyperexpandSeriesNotTerminating};
  const long long degree_t =
      degree_ap && degree_bp ? std::min(*degree_ap, *degree_bp)
                             : (degree_ap ? *degree_ap : *degree_bp);
  if (degree_t > kSpecialPolyNMax)
    return Error{FailureKind::ResourceLimit, FailureDetail::HyperexpandDegreeOverBudget};
  if (z_rational && (*z_rational <= Rational(-1) || *z_rational >= Rational(1)))
    return Error{FailureKind::NotSupported, FailureDetail::HyperexpandSeriesNotTerminating};
  const auto transformed = terminating_polynomial(a_prime, b_prime, *c, degree_t);
  if (!ok(transformed)) return transformed;
  const Rational exponent = canon_rat_sub(canon_rat_sub(*c, *a), *b);  // c - a - b
  const Expression polynomial = value_of(transformed);
  if (z_rational) {
    const Rational base = canon_rat_sub(Rational(1), *z_rational);  // 1 - z, > 0 em |z| < 1
    const Expression factor =
        fold_exact(make_pow(canon_rat_expr(base), canon_rat_expr(exponent)));
    const Expression combined = fold_exact(make_mul({factor, polynomial}));
    return Result<Expression>(combined.is_null() ? make_mul({factor, polynomial}) : combined);
  }
  const Expression base_expr = fold_exact(make_add({number(1), make_mul({number(-1), z_expr})}));
  const Expression factor = make_pow(base_expr, canon_rat_expr(exponent));
  // Forma fatorada de Kummer: expand() reescreveria (1-z)^-2 como
  // 1/(z^2-2z+1), perdendo a forma publicada (mesma disciplina do expoente
  // nao-inteiro, onde expand() nao se aplica).
  const Expression combined = fold_exact(make_mul({factor, polynomial}));
  return Result<Expression>(combined);
}

// [C-F20 hyperexpand 3F2] Sem nó FnKind::Hypergeometric3F2 (append-only),
// a entrada é por parâmetros: 3F2(a1,a2,a3; b1,b2; z) terminante vira o
// polinômio Σ (a1)_k (a2)_k (a3)_k / ((b1)_k (b2)_k · k!) · z^k pelo
// mesmo desenho do caminho terminante de 2F1 acima — recorrência exata
// em ℚ coeff_{k} = coeff_{k-1} · (a1+k-1)(a2+k-1)(a3+k-1)
// / ((b1+k-1)(b2+k-1)·k), terminação quando algum a_i é inteiro <= 0
// (grau = min(-a_i), teto 64), refusas nos canais nomeados do 2F1.
Result<Expression> hyperexpand_3f2(const Expression& a1_expr, const Expression& a2_expr,
                                   const Expression& a3_expr, const Expression& b1_expr,
                                   const Expression& b2_expr, const Expression& z_expr) {
  if (a1_expr.is_null() || a2_expr.is_null() || a3_expr.is_null() || b1_expr.is_null() ||
      b2_expr.is_null() || z_expr.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::HyperexpandInvalidExpression};
  const auto a1 = a1_expr.try_rational();
  const auto a2 = a2_expr.try_rational();
  const auto a3 = a3_expr.try_rational();
  const auto b1 = b1_expr.try_rational();
  const auto b2 = b2_expr.try_rational();
  if (!a1 || !a2 || !a3 || !b1 || !b2)
    return Error{FailureKind::NotSupported, FailureDetail::HyperexpandParametersNotRational};
  if ((b1->is_integer() && b1->sign() <= 0) || (b2->is_integer() && b2->sign() <= 0))
    return Error{FailureKind::NotSupported, FailureDetail::HyperexpandCPole};
  auto nonpositive_degree = [](const Rational& value) -> std::optional<long long> {
    if (!value.is_integer() || value.sign() > 0 || !value.numerator().fits_long_long())
      return std::nullopt;
    return -value.numerator().to_long_long();
  };
  std::optional<long long> degree;
  for (const Rational* upper : {&*a1, &*a2, &*a3}) {
    if (const auto candidate = nonpositive_degree(*upper))
      degree = degree ? std::min(*degree, *candidate) : *candidate;
  }
  if (!degree)
    return Error{FailureKind::NotSupported, FailureDetail::HyperexpandSeriesNotTerminating};
  if (*degree > kSpecialPolyNMax)
    return Error{FailureKind::ResourceLimit, FailureDetail::HyperexpandDegreeOverBudget};
  const auto z_rational = z_expr.try_rational();
  Rational coefficient(1);
  Rational z_power(1);
  std::vector<Expression> terms;
  for (long long k = 0; k <= *degree; ++k) {
    if (k > 0) {
      const Rational numerator =
          canon_rat_mul(canon_rat_mul(canon_rat_add(*a1, Rational(k - 1)),
                                       canon_rat_add(*a2, Rational(k - 1))),
                         canon_rat_add(*a3, Rational(k - 1)));
      const Rational denominator =
          canon_rat_mul(canon_rat_mul(canon_rat_add(*b1, Rational(k - 1)),
                                       canon_rat_add(*b2, Rational(k - 1))),
                         Rational(k));
      if (denominator.is_zero())
        return Error{FailureKind::NotSupported, FailureDetail::HyperexpandCPole};
      const auto next = canon_rat_div(canon_rat_mul(coefficient, numerator), denominator);
      if (!next) return Error{FailureKind::NotSupported, FailureDetail::HyperexpandCPole};
      coefficient = *next;
      if (z_rational) z_power = canon_rat_mul(z_power, *z_rational);
    }
    if (coefficient.is_zero()) continue;
    Expression term;
    if (z_rational) {
      term = canon_rat_expr(canon_rat_mul(coefficient, z_power));
    } else if (k == 0) {
      term = canon_rat_expr(coefficient);
    } else {
      term = fold_exact(make_mul({canon_rat_expr(coefficient), make_pow(z_expr, number(k))}));
    }
    if (!term.is_null() && !(term.type() == identity_of(NumericNodeType::Rational) &&
                             term.try_rational().value_or(Rational(0)).is_zero()))
      terms.push_back(term);
  }
  if (terms.empty()) return Result<Expression>(number(0));
  const Expression joined = terms.size() == 1 ? terms.front() : make_add(terms);
  const Expression expanded = expand(joined);
  return Result<Expression>(expanded.is_null() ? joined : expanded);
}

// [C-F20 hyperexpand 4F3] Espelho de `hyperexpand_3f2` acima: sem nó
// FnKind para 4F3 (append-only), a entrada é por parâmetros:
// 4F3(a1,a2,a3,a4; b1,b2,b3; z) terminante vira o polinômio
// Σ (a1)_k (a2)_k (a3)_k (a4)_k / ((b1)_k (b2)_k (b3)_k · k!) · z^k
// pela recorrência exata em ℚ coeff_{k} = coeff_{k-1} ·
// (a1+k-1)(a2+k-1)(a3+k-1)(a4+k-1) / ((b1+k-1)(b2+k-1)(b3+k-1)·k),
// terminação quando algum a_i é inteiro <= 0 (grau = min(-a_i), teto 64),
// refusas nos canais nomeados do 2F1/3F2.
Result<Expression> hyperexpand_4f3(const Expression& a1_expr, const Expression& a2_expr,
                                   const Expression& a3_expr, const Expression& a4_expr,
                                   const Expression& b1_expr, const Expression& b2_expr,
                                   const Expression& b3_expr, const Expression& z_expr) {
  if (a1_expr.is_null() || a2_expr.is_null() || a3_expr.is_null() || a4_expr.is_null() ||
      b1_expr.is_null() || b2_expr.is_null() || b3_expr.is_null() || z_expr.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::HyperexpandInvalidExpression};
  const auto a1 = a1_expr.try_rational();
  const auto a2 = a2_expr.try_rational();
  const auto a3 = a3_expr.try_rational();
  const auto a4 = a4_expr.try_rational();
  const auto b1 = b1_expr.try_rational();
  const auto b2 = b2_expr.try_rational();
  const auto b3 = b3_expr.try_rational();
  if (!a1 || !a2 || !a3 || !a4 || !b1 || !b2 || !b3)
    return Error{FailureKind::NotSupported, FailureDetail::HyperexpandParametersNotRational};
  if ((b1->is_integer() && b1->sign() <= 0) || (b2->is_integer() && b2->sign() <= 0) ||
      (b3->is_integer() && b3->sign() <= 0))
    return Error{FailureKind::NotSupported, FailureDetail::HyperexpandCPole};
  auto nonpositive_degree = [](const Rational& value) -> std::optional<long long> {
    if (!value.is_integer() || value.sign() > 0 || !value.numerator().fits_long_long())
      return std::nullopt;
    return -value.numerator().to_long_long();
  };
  std::optional<long long> degree;
  for (const Rational* upper : {&*a1, &*a2, &*a3, &*a4}) {
    if (const auto candidate = nonpositive_degree(*upper))
      degree = degree ? std::min(*degree, *candidate) : *candidate;
  }
  if (!degree)
    return Error{FailureKind::NotSupported, FailureDetail::HyperexpandSeriesNotTerminating};
  if (*degree > kSpecialPolyNMax)
    return Error{FailureKind::ResourceLimit, FailureDetail::HyperexpandDegreeOverBudget};
  const auto z_rational = z_expr.try_rational();
  Rational coefficient(1);
  Rational z_power(1);
  std::vector<Expression> terms;
  for (long long k = 0; k <= *degree; ++k) {
    if (k > 0) {
      Rational numerator(1);
      for (const Rational* upper : {&*a1, &*a2, &*a3, &*a4})
        numerator = canon_rat_mul(numerator, canon_rat_add(*upper, Rational(k - 1)));
      Rational denominator(1);
      for (const Rational* lower : {&*b1, &*b2, &*b3})
        denominator = canon_rat_mul(denominator, canon_rat_add(*lower, Rational(k - 1)));
      denominator = canon_rat_mul(denominator, Rational(k));
      if (denominator.is_zero())
        return Error{FailureKind::NotSupported, FailureDetail::HyperexpandCPole};
      const auto next = canon_rat_div(canon_rat_mul(coefficient, numerator), denominator);
      if (!next) return Error{FailureKind::NotSupported, FailureDetail::HyperexpandCPole};
      coefficient = *next;
      if (z_rational) z_power = canon_rat_mul(z_power, *z_rational);
    }
    if (coefficient.is_zero()) continue;
    Expression term;
    if (z_rational) {
      term = canon_rat_expr(canon_rat_mul(coefficient, z_power));
    } else if (k == 0) {
      term = canon_rat_expr(coefficient);
    } else {
      term = fold_exact(make_mul({canon_rat_expr(coefficient), make_pow(z_expr, number(k))}));
    }
    if (!term.is_null() && !(term.type() == identity_of(NumericNodeType::Rational) &&
                             term.try_rational().value_or(Rational(0)).is_zero()))
      terms.push_back(term);
  }
  if (terms.empty()) return Result<Expression>(number(0));
  const Expression joined = terms.size() == 1 ? terms.front() : make_add(terms);
  const Expression expanded = expand(joined);
  return Result<Expression>(expanded.is_null() ? joined : expanded);
}

// [C-F20 hyperexpand 5F4] Espelho de `hyperexpand_4f3` acima: sem nó
// FnKind para 5F4 (append-only), a entrada é por parâmetros:
// 5F4(a1,a2,a3,a4,a5; b1,b2,b3,b4; z) terminante vira o polinômio
// Σ (a1)_k (a2)_k (a3)_k (a4)_k (a5)_k / ((b1)_k (b2)_k (b3)_k (b4)_k · k!) · z^k
// pela recorrência exata em ℚ coeff_{k} = coeff_{k-1} ·
// (a1+k-1)(a2+k-1)(a3+k-1)(a4+k-1)(a5+k-1)
// / ((b1+k-1)(b2+k-1)(b3+k-1)(b4+k-1)·k), terminação quando algum a_i é
// inteiro <= 0 (grau = min(-a_i), teto 64), refusas nos canais nomeados
// do 2F1/3F2/4F3.
Result<Expression> hyperexpand_5f4(const Expression& a1_expr, const Expression& a2_expr,
                                   const Expression& a3_expr, const Expression& a4_expr,
                                   const Expression& a5_expr, const Expression& b1_expr,
                                   const Expression& b2_expr, const Expression& b3_expr,
                                   const Expression& b4_expr, const Expression& z_expr) {
  if (a1_expr.is_null() || a2_expr.is_null() || a3_expr.is_null() || a4_expr.is_null() ||
      a5_expr.is_null() || b1_expr.is_null() || b2_expr.is_null() || b3_expr.is_null() ||
      b4_expr.is_null() || z_expr.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::HyperexpandInvalidExpression};
  const auto a1 = a1_expr.try_rational();
  const auto a2 = a2_expr.try_rational();
  const auto a3 = a3_expr.try_rational();
  const auto a4 = a4_expr.try_rational();
  const auto a5 = a5_expr.try_rational();
  const auto b1 = b1_expr.try_rational();
  const auto b2 = b2_expr.try_rational();
  const auto b3 = b3_expr.try_rational();
  const auto b4 = b4_expr.try_rational();
  if (!a1 || !a2 || !a3 || !a4 || !a5 || !b1 || !b2 || !b3 || !b4)
    return Error{FailureKind::NotSupported, FailureDetail::HyperexpandParametersNotRational};
  if ((b1->is_integer() && b1->sign() <= 0) || (b2->is_integer() && b2->sign() <= 0) ||
      (b3->is_integer() && b3->sign() <= 0) || (b4->is_integer() && b4->sign() <= 0))
    return Error{FailureKind::NotSupported, FailureDetail::HyperexpandCPole};
  auto nonpositive_degree = [](const Rational& value) -> std::optional<long long> {
    if (!value.is_integer() || value.sign() > 0 || !value.numerator().fits_long_long())
      return std::nullopt;
    return -value.numerator().to_long_long();
  };
  std::optional<long long> degree;
  for (const Rational* upper : {&*a1, &*a2, &*a3, &*a4, &*a5}) {
    if (const auto candidate = nonpositive_degree(*upper))
      degree = degree ? std::min(*degree, *candidate) : *candidate;
  }
  if (!degree)
    return Error{FailureKind::NotSupported, FailureDetail::HyperexpandSeriesNotTerminating};
  if (*degree > kSpecialPolyNMax)
    return Error{FailureKind::ResourceLimit, FailureDetail::HyperexpandDegreeOverBudget};
  const auto z_rational = z_expr.try_rational();
  Rational coefficient(1);
  Rational z_power(1);
  std::vector<Expression> terms;
  for (long long k = 0; k <= *degree; ++k) {
    if (k > 0) {
      Rational numerator(1);
      for (const Rational* upper : {&*a1, &*a2, &*a3, &*a4, &*a5})
        numerator = canon_rat_mul(numerator, canon_rat_add(*upper, Rational(k - 1)));
      Rational denominator(1);
      for (const Rational* lower : {&*b1, &*b2, &*b3, &*b4})
        denominator = canon_rat_mul(denominator, canon_rat_add(*lower, Rational(k - 1)));
      denominator = canon_rat_mul(denominator, Rational(k));
      if (denominator.is_zero())
        return Error{FailureKind::NotSupported, FailureDetail::HyperexpandCPole};
      const auto next = canon_rat_div(canon_rat_mul(coefficient, numerator), denominator);
      if (!next) return Error{FailureKind::NotSupported, FailureDetail::HyperexpandCPole};
      coefficient = *next;
      if (z_rational) z_power = canon_rat_mul(z_power, *z_rational);
    }
    if (coefficient.is_zero()) continue;
    Expression term;
    if (z_rational) {
      term = canon_rat_expr(canon_rat_mul(coefficient, z_power));
    } else if (k == 0) {
      term = canon_rat_expr(coefficient);
    } else {
      term = fold_exact(make_mul({canon_rat_expr(coefficient), make_pow(z_expr, number(k))}));
    }
    if (!term.is_null() && !(term.type() == identity_of(NumericNodeType::Rational) &&
                             term.try_rational().value_or(Rational(0)).is_zero()))
      terms.push_back(term);
  }
  if (terms.empty()) return Result<Expression>(number(0));
  const Expression joined = terms.size() == 1 ? terms.front() : make_add(terms);
  const Expression expanded = expand(joined);
  return Result<Expression>(expanded.is_null() ? joined : expanded);
}

namespace {

/**
 * @details Indica se um nó é uma faixa Sum ou Product bem formada com lista de três limites.
 * @param node nó examinado.
 * @param kind Sum ou Product (CalculusNodeType).
 * @return True somente para nó Calculus desse tipo com lista de três argumentos.
 */
bool range_node(const Expression& node, CalculusNodeType kind) {
  switch (node.type().family) {
    case NodeFamily::Calculus: {
      // `kind` é um parâmetro em tempo de execução (Sum ou Product): o switch
      // interno enumera a família inteira e a igualdade com `kind` decide.
      bool kind_ok = false;
      switch (static_cast<CalculusNodeType>(node.type().subtype)) {
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
          kind_ok = static_cast<CalculusNodeType>(node.type().subtype) == kind;
          break;
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      if (!kind_ok || ast_arg_count(node) != 2) break;
      const Expression bounds = ast_arg_at(node, 1);
      switch (bounds.type().family) {
        case NodeFamily::Structural:
          switch (static_cast<StructuralNodeType>(bounds.type().subtype)) {
            case StructuralNodeType::List: return ast_arg_count(bounds) == 3;
            case StructuralNodeType::Piecewise:
            case StructuralNodeType::Count: break;
          }
          break;
        case NodeFamily::Numeric:
        case NodeFamily::Atomic:
        case NodeFamily::Algebraic:
        case NodeFamily::Functional:
        case NodeFamily::Evaluation:
        case NodeFamily::Calculus:
        case NodeFamily::LinearAlgebra:
        case NodeFamily::Logic:
        case NodeFamily::Quantum:
        case NodeFamily::Count: break;
      }
      break;
    }
    case NodeFamily::Numeric:
    case NodeFamily::Atomic:
    case NodeFamily::Algebraic:
    case NodeFamily::Functional:
    case NodeFamily::Evaluation:
    case NodeFamily::Structural:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
  }
  return false;
}

/**
 * @details Lê uma parte da lista de limites de um nó Sum ou Product, devolvendo nulo quando o nó está malformado.
 * @param node nó de faixa.
 * @param kind Sum ou Product (CalculusNodeType).
 * @param which 0 índice, 1 inferior, 2 superior.
 * @return Expressão lida, ou Expression() quando malformado.
 */
std::optional<Expression> range_part(const Expression& node, CalculusNodeType kind, std::size_t which) {
  if (!range_node(node, kind)) return std::nullopt;
  return ast_arg_at(ast_arg_at(node, 1), which);
}

}  // namespace

bool is_sum_node(const Expression& expression) { return range_node(expression, CalculusNodeType::Sum); }
bool is_product_node(const Expression& expression) { return range_node(expression, CalculusNodeType::Product); }
bool is_binomial(const Expression& expression) {
  return expression.type() == identity_of(FunctionalNodeType::Fn) && expression.fn_kind() == FnKind::Binomial &&
         ast_arg_count(expression) == 2;
}
Expression sum_term(const Expression& node) { return is_sum_node(node) ? ast_arg_at(node, 0) : Expression(); }
Expression sum_index(const Expression& node) { return range_part(node, CalculusNodeType::Sum, 0).value_or(Expression()); }
Expression sum_lower(const Expression& node) { return range_part(node, CalculusNodeType::Sum, 1).value_or(Expression()); }
Expression sum_upper(const Expression& node) { return range_part(node, CalculusNodeType::Sum, 2).value_or(Expression()); }
Expression product_term(const Expression& node) { return is_product_node(node) ? ast_arg_at(node, 0) : Expression(); }
Expression product_index(const Expression& node) { return range_part(node, CalculusNodeType::Product, 0).value_or(Expression()); }
Expression product_lower(const Expression& node) { return range_part(node, CalculusNodeType::Product, 1).value_or(Expression()); }
Expression product_upper(const Expression& node) { return range_part(node, CalculusNodeType::Product, 2).value_or(Expression()); }

// --- evaluate_sum ---------------------------------------------------------------
SumOutcome evaluate_sum(const Expression& term, const Expression& index, const Expression& lower,
                        const Expression& upper, const Assumptions& hypotheses) {
  if (index.type() != identity_of(AtomicNodeType::Symbol) || term.is_null() || lower.is_null() || upper.is_null()) {
    SumOutcome refused;
    refused.failure = FailureKind::InvalidArgument;
    return refused;
  }
  const Expression folded = fold_exact(term);
  if (const auto r = folded.try_rational(); r && r->is_zero()) return evaluated(number(0));
  // Inferior −∞ não tem rota infinita (só superior +∞): preservar, nunca
  // publicar forma fechada com contagem infinita (finite_geometric etc.).
  if (is_extended(lower) && extended_kind_of(lower) == ExtendedKind::NegInfinity)
    return preserved(value_of(sum_node(term, index, lower, upper)));
  if (is_extended(upper) && extended_kind_of(upper) == ExtendedKind::PosInfinity)
    return infinite_sum(folded, index, lower, hypotheses);
  long long lo_v = 0, hi_v = 0;
  const bool int_bounds = int_literal(lower, lo_v) && int_literal(upper, hi_v);
  if (int_bounds && lo_v > hi_v) return evaluated(number(0));  // soma vazia
  if (!mentions(folded, index))
    return evaluated(fold_exact(make_mul({folded, count_expr(lower, upper)})));
  // Split aditivo: publica só se TODAS as partes provam (cancelamento entre divergentes
  // nunca é calculado — mesma política de geometric_split em series_sum).
  {
    std::vector<Expression> summands;
    canon_flatten(folded, identity_of(AlgebraicNodeType::Add), summands);
    if (summands.size() >= 2) {
      std::vector<Expression> values;
      bool all = true;
      for (const Expression& summand : summands) {
        SumOutcome part = evaluate_sum(summand, index, lower, upper, hypotheses);
        if (part.status == SumStatus::Divergent) return divergent();
        if (!part.resolved()) { all = false; break; }
        values.push_back(part.value);
      }
      if (all)
        return evaluated(values.size() == 1 ? values.front() : fold_exact(make_add(values)));
      return preserved(value_of(sum_node(term, index, lower, upper)));
    }
  }
  if (const auto poly = polynomial_sum(folded, index, lower, upper)) return evaluated(*poly);
  if (const auto harm = p_series_symbolic_bounds(folded, index, lower, upper))
    return evaluated(*harm);
  if (const auto geo = read_geometric(folded, index))
    if (const auto value = finite_geometric(*geo, lower, upper, hypotheses)) return evaluated(*value);
  if (is_factorial_telescope(folded, index)) {
    const Expression value = fold_exact(make_add({gamma(shift_expr(upper, 2)),
                                                  make_mul({number(-1), gamma(shift_expr(lower, 1))})}));
    return evaluated(value);
  }
  if (const auto telescope = telescoping_f(folded, index)) {
    std::vector<Expression> parts;
    for (long long j = 0; j < telescope->step; ++j) {
      const Expression at_lower = calc_detail::subst_var(telescope->f, index, shift_expr(lower, j));
      const Expression at_upper = calc_detail::subst_var(telescope->f, index, shift_expr(upper, 1 + j));
      parts.push_back(fold_exact(make_add({at_lower, make_mul({number(-1), at_upper})})));
    }
    return evaluated(parts.size() == 1 ? parts.front() : fold_exact(make_add(parts)));
  }
  if (const auto d = digamma_linear_sum(folded, index, lower, upper)) return evaluated(*d);
  if (const auto d = quadratic_digamma_sum(folded, index, lower, upper, false))
    return evaluated(*d);
  if (const auto value = binomial_sum(folded, index, lower, upper)) return evaluated(*value);
  // Fallback direto: limites literais inteiros e teto local — nunca expansão de milhares.
  if (int_bounds) {
    const long long count = hi_v - lo_v + 1;
    if (count >= 1 && count <= kDirectRangeCap) {
      std::vector<Expression> values;
      for (long long k = lo_v; k <= hi_v; ++k) {
        Expression v = calc_detail::subst_var(term, index, number(k));
        if (is_sum_node(v)) {
          SumOutcome inner = evaluate_sum_node(v);
          if (!inner.resolved()) return preserved(value_of(sum_node(term, index, lower, upper)));
          v = inner.value;
        }
        if (mentions(v, index)) return preserved(value_of(sum_node(term, index, lower, upper)));
        values.push_back(fold_exact(v));
      }
      return evaluated(values.size() == 1 ? values.front() : fold_exact(make_add(values)));
    }
  }
  return preserved(value_of(sum_node(term, index, lower, upper)));
}

SumOutcome evaluate_sum_multi(const Expression& term, const std::vector<SumRange>& ranges,
                              const Assumptions& hypotheses) {
  if (ranges.empty()) {
    SumOutcome refused;
    refused.failure = FailureKind::InvalidArgument;
    return refused;
  }
  for (std::size_t i = 0; i < ranges.size(); ++i) {
    for (std::size_t j = 0; j < i; ++j)
      if (ranges[i].index.symbol_identity() == ranges[j].index.symbol_identity()) {
        SumOutcome refused;  // índice duplicado: faixas sobre o mesmo ligante
        refused.failure = FailureKind::InvalidArgument;
        return refused;
      }
  }
  Expression current = term;
  for (std::size_t level = 0; level < ranges.size(); ++level) {
    Expression eff_lower = ranges[level].lower;
    Expression eff_upper = ranges[level].upper;
    // [C-F13] step != 1: reindexa k -> lower + (k-1)*step (k = 1..contagem)
    // apenas com passo e limites inteiros literais; senão, recusa nomeada.
    if (ranges[level].step &&
        !(ranges[level].step->try_rational() && ranges[level].step->try_rational()->is_one())) {
      long long step_v = 0, lo_v = 0, hi_v = 0;
      const auto step_rat = ranges[level].step->try_rational();
      if (!step_rat || !step_rat->is_integer() || step_rat->numerator().to_long_long() < 1 ||
          !int_literal(ranges[level].lower, lo_v) || !int_literal(ranges[level].upper, hi_v)) {
        SumOutcome refused;
        refused.failure = FailureKind::NotSupported;
        return refused;
      }
      step_v = step_rat->numerator().to_long_long();
      const long long count = (hi_v - lo_v) / step_v + 1;
      current = substitute(current, {Replacement{
          ranges[level].index,
          make_add({ranges[level].lower,
                    make_mul({make_add({ranges[level].index, number(-1)}), number(step_v)})})}});
      eff_lower = number(1);
      eff_upper = number(count);
    }
    SumOutcome outcome = evaluate_sum(current, ranges[level].index, eff_lower, eff_upper,
                                      hypotheses);
    if (outcome.status == SumStatus::Divergent) return outcome;
    if (!outcome.resolved()) {
      // Preserva do nível que falhou para fora, envolvendo os intervalos restantes.
      // Com step, a forma preservada usa a faixa reindexada (k = 1..count).
      Expression node = value_of(sum_node(current, ranges[level].index, eff_lower, eff_upper));
      for (std::size_t outer = level + 1; outer < ranges.size(); ++outer)
        node = value_of(sum_node(node, ranges[outer].index, ranges[outer].lower, ranges[outer].upper));
      return preserved(node);
    }
    current = outcome.value;
  }
  return evaluated(std::move(current));
}
/**
 * @details Razão telescópica (k+a)/(k+a+1): produto parcial = (lo+a)/(hi+a+1) → 0 em hi→∞.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool is_telescoping_ratio(const Expression& folded, const Expression& index) {
  std::vector<Expression> factors;
  canon_flatten(folded, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.size() != 2) return false;
  auto linear_const = [&](const Expression& base, Rational& out) {
    if (expr_equal(base, index)) {  // k puro: a = 0
      out = Rational(0);
      return true;
    }
    if (base.type() != identity_of(AlgebraicNodeType::Add)) return false;
    std::vector<Expression> parts;
    canon_flatten(base, identity_of(AlgebraicNodeType::Add), parts);
    bool seen = false;
    Rational total(0);
    for (const Expression& part : parts) {
      if (expr_equal(part, index)) {
        if (seen) return false;
        seen = true;
        continue;
      }
      const auto lit = part.try_rational();
      if (!lit) return false;
      total = canon_rat_add(total, *lit);
    }
    out = total;
    return seen;
  };
  auto base_and_expo = [&](const Expression& factor, Expression& base, Rational& expo) {
    if (expr_equal(factor, index)) {  // k puro: pow(k, 1)
      base = factor;
      expo = Rational(1);
      return true;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto e = ast_arg_at(factor, 1).try_rational();
      if (!e) return false;
      base = ast_arg_at(factor, 0);
      expo = *e;
      return true;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Add)) {  // pow(base, 1) dobrado por fold_exact
      base = factor;
      expo = Rational(1);
      return true;
    }
    return false;
  };
  for (int first = 0; first < 2; ++first) {
    const int second = 1 - first;
    Expression up_base, dn_base;
    Rational eu, ed;
    if (!base_and_expo(factors[first], up_base, eu) || !base_and_expo(factors[second], dn_base, ed))
      continue;
    if (!eu.is_integer() || !ed.is_integer() || eu.numerator().to_long_long() != 1 ||
        ed.numerator().to_long_long() != -1)
      continue;
    Rational a, b;
    // b > a: produto parcial = (lo+a)...(lo+a+d−1) / ((hi+a+1)...(hi+b)), d = b−a > 0 ⇒ → 0.
    // (b == a+1 é o caso clássico; b ≤ a diverge para ∞ ou vale 1 — preservado.)
    if (linear_const(up_base, a) && linear_const(dn_base, b) && a < b) return true;
  }
  return false;
}

namespace {

/**
 * @details Constrói o outcome preservado (UnevaluatedPreserved) de um produto não avaliado.
 * @return Outcome com o produto preservado e falha NotSupported.
 */
ProductOutcome product_preserved(const Expression& term, const Expression& index,
                                 const Expression& lower, const Expression& upper) {
  ProductOutcome o;
  o.value = value_of(product_node(term, index, lower, upper));
  o.status = ProductStatus::UnevaluatedPreserved;
  o.failure = FailureKind::NotSupported;
  return o;
}

/**
 * @details Constrói o outcome avaliado (Evaluated) de um produto fechado.
 * @return Outcome com o valor fechado e falha None.
 */
ProductOutcome product_evaluated(Expression value) {
  ProductOutcome o;
  o.value = std::move(value);
  o.status = ProductStatus::Evaluated;
  o.failure = FailureKind::None;
  return o;
}

/* Superior +∞: constante c^∞ e séries p/telescópicas de magnitude → 0. */
/**
 * @details Avalia produtos com superior +∞: constante c^∞ e séries p/telescópicas de magnitude → 0.
 * @return Outcome fechado ou preservado, sempre presente quando o gate se aplica.
 */
std::optional<ProductOutcome> evaluate_product_infinite_upper(const Expression& term,
                                                              const Expression& index,
                                                              const Expression& lower,
                                                              const Expression& upper) {
  // Constante c: c^∞ vale 1 se c == 1, 0 se |c| < 1 (inclui c == 0); |c| > 1
  // diverge para ∞ e c == −1 oscila — preservado (sem status de infinito).
  if (!mentions(term, index)) {
    if (const auto r = fold_exact(term).try_rational()) {
      if (r->is_one()) return product_evaluated(number(1));
      if (r->is_zero()) return product_evaluated(number(0));
      const Rational abs_r = r->is_negative() ? canon_rat_mul(Rational(-1), *r) : *r;
      if (abs_r < Rational(1)) return product_evaluated(number(0));
    }
    return product_preserved(term, index, lower, upper);
  }
  // c·k^{-p} (p > 0): magnitude → 0 ⇒ produto → 0. Razão telescópica: parcial → 0.
  if (read_p_series(fold_exact(term), index)) return product_evaluated(number(0));
  if (is_telescoping_ratio(fold_exact(term), index)) return product_evaluated(number(0));
  return product_preserved(term, index, lower, upper);
}

/* Geométrica: Π C·r^k = C^count · r^{Σk}. */
/**
 * @details Avalia produtos geométricos Π C·r^k = C^count · r^{Σk}.
 * @return Outcome fechado quando a forma é geométrica, ou nullopt quando não é.
 */
std::optional<ProductOutcome> evaluate_product_geometric(const Expression& folded,
                                                         const Expression& index,
                                                         const Expression& lower,
                                                         const Expression& upper,
                                                         long long lo_v, long long hi_v,
                                                         bool int_bounds) {
  const auto geo = read_geometric(folded, index);
  if (!geo || geo->poly_factor || geo->shift != 0) return std::nullopt;
  Expression sum_k;
  if (int_bounds) {
    const Rational sum_r{lo_v + hi_v};
    const Rational count_r{hi_v - lo_v + 1};
    sum_k = canon_rat_expr(*canon_rat_div(canon_rat_mul(count_r, sum_r), Rational(2)));
  } else {
    sum_k = fold_exact(make_mul({count_expr(lower, upper), make_add({lower, upper}), rational(1, 2)}));
  }
  if (const auto r = geo->ratio.try_rational(); r && r->is_zero()) {
    long long sk;
    if (int_literal(sum_k, sk) && sk < 0) return product_preserved(folded, index, lower, upper);
  }
  std::vector<Expression> factors;
  const auto coeff_rat = geo->coeff.try_rational();
  if (!coeff_rat || !coeff_rat->is_one())
    factors.push_back(make_pow(geo->coeff, count_expr(lower, upper)));
  factors.push_back(make_pow(geo->ratio, sum_k));
  return product_evaluated(factors.size() == 1 ? factors.front() : fold_exact(make_mul(factors)));
}

/* Razão telescópica (k+a)/(k+a+1): produto = (lo+a)/(hi+a+1). */
/**
 * @details Avalia razões telescópicas (k+a)/(k+a+1): produto = (lo+a)/(hi+a+1).
 * @return Outcome fechado quando a forma é telescópica, ou nullopt quando não é.
 */
std::optional<ProductOutcome> evaluate_product_telescoping(const Expression& folded,
                                                           const Expression& index,
                                                           const Expression& lower,
                                                           const Expression& upper) {
  std::vector<Expression> factors;
  canon_flatten(folded, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.size() != 2) return std::nullopt;
  auto linear_const = [&](const Expression& base, Rational& out) {
    if (base.type() != identity_of(AlgebraicNodeType::Add)) return false;
    std::vector<Expression> parts;
    canon_flatten(base, identity_of(AlgebraicNodeType::Add), parts);
    bool seen = false;
    Rational total(0);
    for (const Expression& part : parts) {
      if (expr_equal(part, index)) {
        if (seen) return false;
        seen = true;
        continue;
      }
      const auto lit = part.try_rational();
      if (!lit) return false;
      total = canon_rat_add(total, *lit);
    }
    if (!seen) return false;
    out = total;
    return true;
  };
  auto base_and_expo = [](const Expression& factor, Expression& base, Rational& expo) {
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto e = ast_arg_at(factor, 1).try_rational();
      if (!e) return false;
      base = ast_arg_at(factor, 0);
      expo = *e;
      return true;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Add)) {  // pow(base, 1) dobrado por fold_exact
      base = factor;
      expo = Rational(1);
      return true;
    }
    return false;
  };
  for (int first = 0; first < 2; ++first) {
    const int second = 1 - first;
    Expression up_base, dn_base;
    Rational eu, ed;
    if (!base_and_expo(factors[first], up_base, eu) || !base_and_expo(factors[second], dn_base, ed))
      continue;
    if (!eu.is_integer() || !ed.is_integer() || eu.numerator().to_long_long() != 1 ||
        ed.numerator().to_long_long() != -1)
      continue;
    Rational a, b;
    if (linear_const(up_base, a) && linear_const(dn_base, b) &&
        canon_rat_add(a, Rational(1)) == b)
      return product_evaluated(fold_exact(make_mul({make_add({lower, canon_rat_expr(a)}),
                                                     make_pow(make_add({upper, canon_rat_expr(b)}), number(-1))})));
  }
  return std::nullopt;
}

/* Polinômio linear (k+a): Π = Γ(hi+a+1)/Γ(lo+a) (hi simbólico OK; lo inteiro prova lo+a>0). */
/**
 * @details Avalia polinômios lineares (k+a): Π = Γ(hi+a+1)/Γ(lo+a), com razão de fatoriais exata quando ambos inteiros.
 * @return Outcome fechado quando a forma é linear, ou nullopt quando não é.
 */
std::optional<ProductOutcome> evaluate_product_linear_add_gamma(const Expression& folded,
                                                            const Expression& index,
                                                            const Expression& lower,
                                                            const Expression& upper,
                                                            long long lo_v, long long hi_v,
                                                            bool int_bounds) {
  bool linear = expr_equal(folded, index);  // k puro: a = 0
  Rational a(0);
  if (folded.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> parts;
    canon_flatten(folded, identity_of(AlgebraicNodeType::Add), parts);
    bool seen = false;
    bool ok = true;
    Rational total(0);
    for (const Expression& part : parts) {
      if (expr_equal(part, index)) {
        if (seen) ok = false;
        seen = true;
        continue;
      }
      const auto lit = part.try_rational();
      if (!lit) ok = false;
      else total = canon_rat_add(total, *lit);
    }
    linear = seen && ok;
    a = total;
  }
  if (!linear || !int_literal(lower, lo_v)) return std::nullopt;
  const Rational start = canon_rat_add(Rational(lo_v), a);
  if (start.is_negative() || start.is_zero()) return std::nullopt;
  // Ambos inteiros: razão de fatoriais exata em Rational (sem Γ literal).
  if (int_bounds) {
    const Rational end_r = canon_rat_add(Rational(hi_v + 1), a);
    if (start.is_integer() && end_r.is_integer()) {
      Rational ratio(1);
      for (long long j = start.numerator().to_long_long();
           j < end_r.numerator().to_long_long(); ++j)
        ratio = canon_rat_mul(ratio, Rational(j));
      return product_evaluated(canon_rat_expr(ratio));
    }
  }
  const Expression end_expr = fold_exact(make_add({upper, canon_rat_expr(a), number(1)}));
  return product_evaluated(fold_exact(make_mul({gamma(end_expr),
                                                 make_pow(gamma(canon_rat_expr(start)), number(-1))})));
}

// [C-F13] Produto racional geral via cofatores de gamma: ∏ ∏_i (k+a_i)^{e_i}
// = ∏_i (Γ(hi+1+a_i)/Γ(lo+a_i))^{e_i}, e_i inteiro. lo inteiro prova lo+a_i>0
// (sem polo de Γ); hi simbólico OK. Um único fator linear já é linear_gamma
// (chamado antes, byte-idêntico); aqui servem produtos de vários fatores.
std::optional<ProductOutcome> evaluate_product_rational_gamma(const Expression& folded,
                                                              const Expression& index,
                                                              const Expression& lower,
                                                              const Expression& upper) {
  long long lo_v = 0;
  if (!int_literal(lower, lo_v)) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(folded, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.size() < 2) return std::nullopt;
  auto linear_shift = [&](const Expression& base, Rational& out) {
    if (expr_equal(base, index)) { out = Rational(0); return true; }
    if (base.type() != identity_of(AlgebraicNodeType::Add)) return false;
    std::vector<Expression> parts;
    canon_flatten(base, identity_of(AlgebraicNodeType::Add), parts);
    bool seen = false;
    Rational total(0);
    for (const Expression& part : parts) {
      if (expr_equal(part, index)) {
        if (seen) return false;
        seen = true;
        continue;
      }
      const auto lit = part.try_rational();
      if (!lit) return false;
      total = canon_rat_add(total, *lit);
    }
    if (!seen) return false;
    out = total;
    return true;
  };
  std::vector<std::pair<Rational, Rational>> terms;   // (a_i, e_i)
  for (const Expression& factor : factors) {
    Expression base = factor;
    Rational exponent(1);
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto e = ast_arg_at(factor, 1).try_rational();
      if (!e || !e->is_integer() || e->is_zero()) return std::nullopt;
      base = ast_arg_at(factor, 0);
      exponent = *e;
    }
    Rational a;
    if (!linear_shift(base, a) || canon_rat_add(Rational(lo_v), a).sign() <= 0) return std::nullopt;
    terms.emplace_back(a, exponent);
  }
  if (terms.size() < 2) return std::nullopt;
  std::vector<Expression> gamma_factors;
  for (const auto& [a, e] : terms) {
    const Expression ratio = fold_exact(make_mul({
        gamma(fold_exact(make_add({upper, canon_rat_expr(a), number(1)}))),
        make_pow(gamma(canon_rat_expr(canon_rat_add(Rational(lo_v), a))), number(-1))}));
    if (ratio.is_null()) return std::nullopt;
    gamma_factors.push_back(e.is_one() ? ratio : make_pow(ratio, canon_rat_expr(e)));
  }
  return product_evaluated(fold_exact(make_mul(gamma_factors)));
}

/* Fallback direto (teto único kDirectRangeCap). */
/**
 * @details Avalia produtos por enumeração direta sobre bordas inteiras (teto local de kDirectRangeCap termos).
 * @return Outcome fechado quando dentro do teto, ou nullopt quando fora dele.
 */
std::optional<ProductOutcome> evaluate_product_direct(const Expression& term,
                                                      const Expression& index,
                                                      long long lo_v, long long hi_v,
                                                      bool int_bounds) {
  if (!int_bounds || hi_v - lo_v + 1 < 1 || hi_v - lo_v + 1 > kDirectRangeCap) return std::nullopt;
  std::vector<Expression> values;
  for (long long k = lo_v; k <= hi_v; ++k) {
    const Expression v = fold_exact(calc_detail::subst_var(term, index, number(k)));
    if (mentions(v, index)) return std::nullopt;  // fora do teto: preserva
    values.push_back(v);
  }
  return product_evaluated(values.size() == 1 ? values.front() : fold_exact(make_mul(values)));
}

}  // namespace

ProductOutcome evaluate_product(const Expression& term, const Expression& index,
                                const Expression& lower, const Expression& upper) {
  if (index.type() != identity_of(AtomicNodeType::Symbol) || term.is_null() || lower.is_null() || upper.is_null()) {
    ProductOutcome refused;
    refused.failure = FailureKind::InvalidArgument;
    return refused;
  }
  // Inferior −∞ não tem rota infinita: preservar (mesma política do Sum).
  if (is_extended(lower) && extended_kind_of(lower) == ExtendedKind::NegInfinity)
    return product_preserved(term, index, lower, upper);
  if (is_extended(upper) && extended_kind_of(upper) == ExtendedKind::PosInfinity)
    return evaluate_product_infinite_upper(term, index, lower, upper).value_or(
        product_preserved(term, index, lower, upper));
  long long lo_v = 0, hi_v = 0;
  const bool int_bounds = int_literal(lower, lo_v) && int_literal(upper, hi_v);
  if (int_bounds && lo_v > hi_v) return product_evaluated(number(1));  // produto vazio
  const Expression folded = fold_exact(term);
  if (!mentions(folded, index))
    return product_evaluated(fold_exact(make_pow(folded, count_expr(lower, upper))));
  if (const auto geo = evaluate_product_geometric(folded, index, lower, upper, lo_v, hi_v,
                                                  int_bounds))
    return *geo;
  if (const auto tele = evaluate_product_telescoping(folded, index, lower, upper)) return *tele;
  if (const auto lin = evaluate_product_linear_add_gamma(folded, index, lower, upper, lo_v, hi_v,
                                                     int_bounds))
    return *lin;
  if (const auto rat = evaluate_product_rational_gamma(folded, index, lower, upper)) return *rat;
  if (const auto direct = evaluate_product_direct(term, index, lo_v, hi_v, int_bounds))
    return *direct;
  return product_preserved(term, index, lower, upper);
}

// --- Análise de convergência --------------------------------------------------------
namespace {

/**
 * @details Monta um resultado de convergência provado com veredito, teste e condições dados.
 * @param v veredito.
 * @param t test aplicado.
 * @param conditions hipóteses que o veredito usa.
 * @return ConvergenceOutcome sem falha estrutural.
 */
ConvergenceOutcome verdict(ConvergenceVerdict v, ConvergenceTest t, Assumptions conditions = {}) {
  ConvergenceOutcome o;
  o.verdict = v;
  o.test = t;
  o.failure = FailureKind::None;
  o.conditions = std::move(conditions);
  return o;
}

/**
 * @details Monta um resultado de convergência indeterminado, com teste nenhum e falha nomeada.
 * @return ConvergenceOutcome Unknown.
 */
ConvergenceOutcome unknown() {
  ConvergenceOutcome o;
  o.verdict = ConvergenceVerdict::Unknown;
  o.test = ConvergenceTest::None;
  o.failure = FailureKind::NotSupported;
  return o;
}

/**
 * @details Monta as hipóteses de banda |r| < 1 como par less(r, 1) e greater(r, −1).
 * @param r razão.
 * @return Assumptions com as duas desigualdades.
 */
Assumptions band(const Expression& r) {
  return Assumptions{less(r, number(1)), greater(r, number(-1))};
}

// band_declared: versão única em calc_detail.

}  // namespace

ConvergenceOutcome convergence_analysis(const Expression& term, const Expression& index,
                                        const Expression& lower, const Expression& upper,
                                        const Assumptions& hypotheses) {
  if (index.type() != identity_of(AtomicNodeType::Symbol) || term.is_null() || lower.is_null() || upper.is_null()) {
    ConvergenceOutcome refused;
    refused.failure = FailureKind::InvalidArgument;
    return refused;
  }
  if (!is_extended(upper) || extended_kind_of(upper) != ExtendedKind::PosInfinity)
    return verdict(ConvergenceVerdict::Converges, ConvergenceTest::None);  // soma finita
  const Expression folded = fold_exact(term);
  if (const auto r = folded.try_rational(); r && r->is_zero())
    return verdict(ConvergenceVerdict::ConvergesAbsolutely, ConvergenceTest::TermTest);
  if (!mentions(folded, index)) {
    if (const auto r = folded.try_rational(); r && !r->is_zero())
      return verdict(ConvergenceVerdict::Diverges, ConvergenceTest::TermTest);
    return unknown();
  }
  if (const auto degree = polynomial_degree(folded, index); degree && *degree >= 1)
    return verdict(ConvergenceVerdict::Diverges, ConvergenceTest::TermTest);
  // p-série (teste da integral).
  if (const auto ps = read_p_series(folded, index)) {
    bool coeff_ok = false;
    if (const auto c = ps->coeff.try_rational()) coeff_ok = !c->is_zero();
    else coeff_ok = hypotheses.has_positive(ps->coeff);
    if (coeff_ok)
      return ps->p > Rational(1) ? verdict(ConvergenceVerdict::ConvergesAbsolutely, ConvergenceTest::IntegralTest)
                                 : verdict(ConvergenceVerdict::Diverges, ConvergenceTest::IntegralTest);
  }
  // Razão.
  if (const auto geo = read_geometric(folded, index)) {
    if (const auto r = geo->ratio.try_rational()) {
      const Rational mag = r->is_negative() ? canon_rat_neg(*r) : *r;
      if (mag < Rational(1)) return verdict(ConvergenceVerdict::ConvergesAbsolutely, ConvergenceTest::RatioTest);
      if (mag > Rational(1)) return verdict(ConvergenceVerdict::Diverges, ConvergenceTest::RatioTest);
      return verdict(ConvergenceVerdict::Diverges, ConvergenceTest::TermTest);  // |r|=1: termos não → 0
    }
    if (calc_detail::band_declared(geo->ratio, hypotheses))
      return verdict(ConvergenceVerdict::ConvergesAbsolutely, ConvergenceTest::RatioTest, band(geo->ratio));
  }
  // Raiz: c^k · polinômio(k), c racional literal.
  {
    std::vector<Expression> factors;
    canon_flatten(folded, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
          expr_equal(ast_arg_at(factor, 1), index)) {
        const auto c = ast_arg_at(factor, 0).try_rational();
        if (!c) continue;
        std::vector<Expression> rest;
        for (const Expression& other : factors)
          if (!expr_equal(other, factor)) rest.push_back(other);
        const Expression remainder = rest.empty() ? Expression(number(1)) : fold_exact(make_mul(rest));
        if (decompose_polynomial(remainder, index)) {
          const Rational mag = c->is_negative() ? canon_rat_neg(*c) : *c;
          if (mag < Rational(1)) return verdict(ConvergenceVerdict::ConvergesAbsolutely, ConvergenceTest::RootTest);
          if (mag > Rational(1)) return verdict(ConvergenceVerdict::Diverges, ConvergenceTest::RootTest);
        }
      }
    }
  }
  // Leibniz: alternada com magnitude decrescente → 0 (famílias 1/k^p e r^k, 0<r<1).
  if (const auto alt = read_alternating(folded, index)) {
    if (const auto ps = read_p_series(alt->magnitude, index)) {
      if (const auto c = ps->coeff.try_rational(); c && !c->is_zero())
        return ps->p > Rational(1) ? verdict(ConvergenceVerdict::ConvergesAbsolutely, ConvergenceTest::LeibnizTest)
                                   : verdict(ConvergenceVerdict::Converges, ConvergenceTest::LeibnizTest);
    }
    if (const auto geo = read_geometric(alt->magnitude, index)) {
      if (const auto r = geo->ratio.try_rational(); r && !r->is_negative() && *r < Rational(1))
        return verdict(ConvergenceVerdict::ConvergesAbsolutely, ConvergenceTest::LeibnizTest);
    }
    if (is_factorial_inverse(alt->magnitude, index))
      return verdict(ConvergenceVerdict::ConvergesAbsolutely, ConvergenceTest::LeibnizTest);
  }
  // Comparação: multiplicador literal positivo de família conhecida.
  {
    std::vector<Expression> factors;
    canon_flatten(folded, identity_of(AlgebraicNodeType::Mul), factors);
    Rational coeff(1);
    std::vector<Expression> rest;
    for (const Expression& factor : factors) {
      if (const auto lit = factor.try_rational()) {
        coeff = canon_rat_mul(coeff, *lit);
        continue;
      }
      if (mentions(factor, index)) rest.push_back(factor);
    }
    if (!rest.empty() && !coeff.is_negative() && !coeff.is_zero()) {
      const Expression base = rest.size() == 1 ? rest.front() : fold_exact(make_mul(rest));
      if (const auto ps = read_p_series(base, index))
        return ps->p > Rational(1) ? verdict(ConvergenceVerdict::ConvergesAbsolutely, ConvergenceTest::ComparisonTest)
                                   : verdict(ConvergenceVerdict::Diverges, ConvergenceTest::ComparisonTest);
      if (const auto geo = read_geometric(base, index)) {
        if (const auto r = geo->ratio.try_rational()) {
          const Rational mag = r->is_negative() ? canon_rat_neg(*r) : *r;
          if (mag < Rational(1)) return verdict(ConvergenceVerdict::ConvergesAbsolutely, ConvergenceTest::ComparisonTest);
          if (mag > Rational(1)) return verdict(ConvergenceVerdict::Diverges, ConvergenceTest::ComparisonTest);
        }
      }
      if (is_factorial_inverse(base, index))
        return verdict(ConvergenceVerdict::ConvergesAbsolutely, ConvergenceTest::ComparisonTest);
    }
  }
  return unknown();
}

const char* convergence_test_name(ConvergenceTest test) {
  switch (test) {
    case ConvergenceTest::None: return "none";
    case ConvergenceTest::TermTest: return "term_test";
    case ConvergenceTest::RatioTest: return "ratio_test";
    case ConvergenceTest::RootTest: return "root_test";
    case ConvergenceTest::IntegralTest: return "integral_test";
    case ConvergenceTest::ComparisonTest: return "comparison_test";
    case ConvergenceTest::LeibnizTest: return "leibniz_test";
    case ConvergenceTest::CauchyCriterion: return "cauchy_criterion";
  }
  return "?";
}

// --- Diferencas finitas [C-F19] ----------------------------------------------
Expression finite_difference(const Expression& f, const Expression& variable,
                             const Expression& step) {
  if (f.is_null() || variable.is_null() || step.is_null()) return Expression();
  const Expression shifted = substitute(f, variable, fold_exact(make_add({variable, step})));
  if (shifted.is_null()) return Expression();
  return fold_exact(make_add({shifted, make_mul({number(-1), f})}));
}

Result<Expression> finite_difference(const Expression& f, const Expression& variable,
                                    const Expression& step, long long order) {
  if (f.is_null() || variable.is_null() || step.is_null())
    return Error{FailureKind::InvalidArgument, FailureDetail::FiniteDifferenceOperandoNulo};
  if (order < 0)
    return Error{FailureKind::InvalidArgument, FailureDetail::FiniteDifferenceOrdemNegativa};
  if (order > 64)
    return Error{FailureKind::InvalidArgument, FailureDetail::FiniteDifferenceOrdemAcimaDoTetoLocal64};
  Expression current = f;
  for (long long step_order = 0; step_order < order; ++step_order) {
    current = finite_difference(current, variable, step);
    if (current.is_null())
      return Error{FailureKind::NotSupported, FailureDetail::FiniteDifferenceIteracaoSemForma};
  }
  return current;
}

// --- Gosper/Guess [C-F19] -----------------------------------------------------
// Gosper sobre a razao racional r(k) = P(k)/Q(k) de coeficientes em Q:
//   1) fatoracao de Gosper r(k) = A(k)/B(k) * C(k+1)/C(k) por extracao
//      iterada de gcd_monic(A(k), B(k+1)) (deslocamento de grau 1):
//      A /= g(k), B /= g(k-1), C *= g(k-1); termina com gcd(A, B(k+1)) = 1
//      e gcd(A,B) = 1 (P/Q reduzido antes). A fatoracao preserva r porque
//      g(k-1)/g(k) * g(k)/g(k-1) = 1 em cada passo.
//   2) equacao polinomial A(k) X(k+1) - B(k-1) X(k) = C(k). Com
//      S(k) = B(k-1) X(k)/C(k) * T(k), a diferenca S(k+1)-S(k) vale
//      [A(k) X(k+1) - B(k-1) X(k)]/C(k) * T(k), logo vale T(k) sse X
//      resolve a equacao. Teto de grau: deg A > deg B -> deg C - deg A;
//      caso contrario deg C - deg A + deg B + 1, e o grau critico de
//      cancelamento de lideres (L*d + K = 0) quando deg A == deg B e os
//      lideres coincidem — acima dele a diferenca teria grau > deg C, e
//      no grau critico o lider cancela por construcao (logo o teto e
//      suficiente: sem solucao ate ele, nao ha certificado polinomial).
//   3) verificacao DIRETA: R(k+1) r(k) - R(k) - 1 como funcao racional
//      densa deve ter numerador identicamente nulo.
namespace {
using GosperDense = densepoly::Dense;
constexpr long long kGosperDegreeCap = 32;
constexpr long long kGosperUnknownCap = 64;

/// Remove coeficientes nulos de alto grau de um polinômio denso de Gosper.
void gosper_trim(GosperDense& poly) { densepoly::trim_high(poly); }
/// Grau do polinômio denso (após trim); -1 quando vazio.
long long gosper_degree(const GosperDense& poly) {
  GosperDense trimmed = poly;
  gosper_trim(trimmed);
  return trimmed.empty() ? -1 : static_cast<long long>(trimmed.size()) - 1;
}

/// Subtração densa de polinômios de Gosper em Q, com trim.
GosperDense gosper_poly_sub(const GosperDense& a, const GosperDense& b) {
  GosperDense result(std::max(a.size(), b.size()), Rational(0LL));
  for (std::size_t i = 0; i < a.size(); ++i) result[i] = canon_rat_add(result[i], a[i]);
  for (std::size_t i = 0; i < b.size(); ++i) result[i] = canon_rat_sub(result[i], b[i]);
  gosper_trim(result);
  return result;
}
/// Multiplicação densa de polinômios de Gosper em Q, com trim.
GosperDense gosper_poly_mul(const GosperDense& a, const GosperDense& b) {
  if (a.empty() || b.empty()) return GosperDense{};
  GosperDense result(a.size() + b.size() - 1, Rational(0LL));
  for (std::size_t i = 0; i < a.size(); ++i)
    if (!a[i].is_zero())
      for (std::size_t j = 0; j < b.size(); ++j)
        result[i + j] = canon_rat_add(result[i + j], canon_rat_mul(a[i], b[j]));
  gosper_trim(result);
  return result;
}

/// Binomial C(n,k) exata em long long (divisão exata a cada passo); 0 fora de 0≤k≤n.
long long gosper_binom(long long n, long long k) {
  if (k < 0 || k > n) return 0;
  long long result = 1;
  for (long long j = 1; j <= k; ++j) result = result * (n - k + j) / j;
  return result;
}
// P(k+delta) para delta inteiro: expansao binomial exata.
GosperDense gosper_poly_shift(const GosperDense& poly, long long delta) {
  GosperDense trimmed = poly;
  gosper_trim(trimmed);
  if (trimmed.empty()) return GosperDense{};
  GosperDense result(trimmed.size(), Rational(0LL));
  for (std::size_t i = 0; i < trimmed.size(); ++i) {
    if (trimmed[i].is_zero()) continue;
    for (long long j = 0; j <= static_cast<long long>(i); ++j) {
      // (k+delta)^i = sum_j C(i,j) delta^(i-j) k^j
      long long delta_pow = 1;
      for (long long e = 0; e < static_cast<long long>(i) - j; ++e) delta_pow *= delta;
      const Rational term = canon_rat_mul(
          canon_rat_mul(trimmed[i], Rational(gosper_binom(static_cast<long long>(i), j))),
          Rational(delta_pow));
      result[static_cast<std::size_t>(j)] = canon_rat_add(result[static_cast<std::size_t>(j)], term);
    }
  }
  gosper_trim(result);
  return result;
}

/// Polinômio denso de Gosper de volta para Expression em x (termos zero omitidos).
Expression gosper_expr_from_dense(const GosperDense& coeffs, const Expression& x) {
  std::vector<Expression> terms;
  for (std::size_t i = 0; i < coeffs.size(); ++i) {
    if (coeffs[i].is_zero()) continue;
    const Expression coeff = canon_rat_expr(coeffs[i]);
    if (i == 0) terms.push_back(coeff);
    else if (i == 1) terms.push_back(fold_exact(make_mul({coeff, x})));
    else terms.push_back(fold_exact(make_mul({coeff, make_pow(x, number(static_cast<long long>(i)))})));
  }
  if (terms.empty()) return number(0);
  if (terms.size() == 1) return terms.front();
  return fold_exact(make_add(terms));
}

/// Polinômio CanonPoly univariado em var_atom como polinômio denso; nullopt com átomo estrangeiro.
std::optional<GosperDense> gosper_dense_from_canon(const CanonPoly& poly, AtomId var_atom) {
  std::size_t max_deg = 0;
  bool any = false;
  for (const auto& entry : poly) {
    const MonoKey& key = entry.first;
    if (key.empty()) { any = true; continue; }
    if (key.size() != 1 || key[0].first != var_atom) return std::nullopt;
    max_deg = std::max(max_deg, static_cast<std::size_t>(key[0].second));
    any = true;
  }
  GosperDense coeffs(max_deg + 1, Rational(0LL));
  for (const auto& entry : poly) {
    const std::size_t deg = entry.first.empty() ? 0 : static_cast<std::size_t>(entry.first[0].second);
    coeffs[deg] = entry.second;
  }
  gosper_trim(coeffs);
  if (coeffs.empty() && !any) return GosperDense{};
  return coeffs;
}

// split_rat de um fator como par denso (numerador, denominador).
bool gosper_split_dense(const Expression& expr, const Expression& index, GosperDense& num_out,
                        GosperDense& den_out) {
  CanonBudget budget{65536};
  const auto parts = limit_detail::split_rat(expr, index, budget);
  if (!parts) return false;
  const auto key = canon_atom_key(index, budget);
  if (!key) return false;
  const AtomId var_atom = atom_intern(*key);
  auto num = gosper_dense_from_canon(parts->num, var_atom);
  auto den = gosper_dense_from_canon(parts->den, var_atom);
  if (!num || !den || den->empty()) return false;
  num_out = *num;
  den_out = *den;
  return true;
}

/// Potência inteira de polinômio denso por multiplicação repetida.
GosperDense gosper_poly_pow(const GosperDense& poly, long long exponent) {
  GosperDense result{Rational(1LL)};
  for (long long i = 0; i < exponent; ++i) result = gosper_poly_mul(result, poly);
  return result;
}
/// Potência inteira de racional em out; false em 0^(negativo) ou divisão não exata.
bool gosper_rational_pow(const Rational& base, long long exponent, Rational& out) {
  if (exponent < 0 && base.is_zero()) return false;
  Rational result(1LL);
  for (long long i = 0; i < (exponent < 0 ? -exponent : exponent); ++i)
    result = canon_rat_mul(result, base);
  if (exponent < 0) {
    const auto inv = canon_rat_div(Rational(1LL), result);
    if (!inv) return false;
    out = *inv;
  } else {
    out = result;
  }
  return true;
}

// Razao de UM fator: fator(k+1)/fator(k) como par denso. Famílias:
// constante (1), potência de expoente inteiro (recursão na base),
// r^(a*k+b) com r em Q e a inteiro (razão constante r^a),
// Gamma(k+a) (razão k+a), e qualquer função racional em k (deslocamento
// de num/den). Fora destas: false (não-hipergeométrico nesta fatia).
bool gosper_factor_ratio_dense(const Expression& factor, const Expression& index, GosperDense& num_out,
                               GosperDense& den_out) {
  if (const auto constant = factor.try_rational()) {
    if (constant->is_zero()) return false;
    num_out = GosperDense{Rational(1LL)};
    den_out = GosperDense{Rational(1LL)};
    return true;
  }
  if (factor.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> subfactors;
    canon_flatten(factor, identity_of(AlgebraicNodeType::Mul), subfactors);
    GosperDense num{Rational(1LL)}, den{Rational(1LL)};
    for (const Expression& sub : subfactors) {
      GosperDense sub_num, sub_den;
      if (!gosper_factor_ratio_dense(sub, index, sub_num, sub_den)) return false;
      num = gosper_poly_mul(num, sub_num);
      den = gosper_poly_mul(den, sub_den);
    }
    num_out = num;
    den_out = den;
    return true;
  }
  if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
    const Expression base = ast_arg_at(factor, 0);
    const Expression exponent = ast_arg_at(factor, 1);
    if (const auto e = exponent.try_rational(); e && e->is_integer() && e->numerator().fits_long_long()) {
      GosperDense base_num, base_den;
      if (!gosper_factor_ratio_dense(base, index, base_num, base_den)) return false;
      const long long power = e->numerator().to_long_long();
      if (power >= 0) {
        num_out = gosper_poly_pow(base_num, power);
        den_out = gosper_poly_pow(base_den, power);
      } else {
        num_out = gosper_poly_pow(base_den, -power);
        den_out = gosper_poly_pow(base_num, -power);
      }
      return true;
    }
    if (const auto base_rational = base.try_rational()) {
      if (const auto affine = calc_detail::affine_shape(exponent, index)) {
        const auto intercept = affine->intercept.try_rational();
        if (intercept && affine->slope.is_integer() && affine->slope.numerator().fits_long_long()) {
          Rational power_value;
          if (!gosper_rational_pow(*base_rational, affine->slope.numerator().to_long_long(), power_value))
            return false;
          num_out = GosperDense{power_value};
          den_out = GosperDense{Rational(1LL)};
          return true;
        }
      }
    }
    return false;
  }
  if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Gamma &&
      ast_arg_count(factor) == 1) {
    if (const auto affine = calc_detail::affine_shape(ast_arg_at(factor, 0), index)) {
      const auto intercept = affine->intercept.try_rational();
      if (intercept && affine->slope == Rational(1LL)) {
        num_out = GosperDense{*intercept, Rational(1LL)};  // k + a
        den_out = GosperDense{Rational(1LL)};
        return true;
      }
    }
    return false;
  }
  GosperDense num, den;
  if (!gosper_split_dense(factor, index, num, den)) return false;
  num_out = gosper_poly_mul(gosper_poly_shift(num, 1), den);
  den_out = gosper_poly_mul(gosper_poly_shift(den, 1), num);
  return true;
}

// Razao T(k+1)/T(k) como par denso P/Q: primeiro split_rat sobre a razao
// dobrada/simplificada (precedente radius_of_convergence); se a razao
// mantem Pow de Mul nao distribuido (ex.: (k*2^k)^{-1}), cai para a
// decomposicao estrutural fator a fator acima.
std::optional<std::pair<GosperDense, GosperDense>> gosper_ratio_dense(const Expression& folded,
                                                                      const Expression& index) {
  const Expression shifted = substitute(folded, index, fold_exact(make_add({index, number(1)})));
  if (shifted.is_null()) return std::nullopt;
  const Expression ratio_raw = fold_exact(make_mul({shifted, make_pow(folded, number(-1))}));
  if (ratio_raw.is_null()) return std::nullopt;
  Expression ratio = simplify(ratio_raw);
  if (ratio.is_null()) ratio = ratio_raw;
  GosperDense num, den;
  if (gosper_split_dense(ratio, index, num, den))
    return std::pair<GosperDense, GosperDense>{num, den};
  std::vector<Expression> factors;
  canon_flatten(folded, identity_of(AlgebraicNodeType::Mul), factors);
  GosperDense total_num{Rational(1LL)}, total_den{Rational(1LL)};
  for (const Expression& factor : factors) {
    GosperDense factor_num, factor_den;
    if (!gosper_factor_ratio_dense(factor, index, factor_num, factor_den)) return std::nullopt;
    total_num = gosper_poly_mul(total_num, factor_num);
    total_den = gosper_poly_mul(total_den, factor_den);
  }
  if (total_den.empty()) return std::nullopt;
  return std::pair<GosperDense, GosperDense>{total_num, total_den};
}

struct GosperRatFunc { GosperDense num; GosperDense den; };
/// Produto de funções racionais densas (numeradores e denominadores separados).
GosperRatFunc gosper_rat_mul(const GosperRatFunc& a, const GosperRatFunc& b) {
  return GosperRatFunc{gosper_poly_mul(a.num, b.num), gosper_poly_mul(a.den, b.den)};
}
/// Subtração de funções racionais densas com denominador comum.
GosperRatFunc gosper_rat_sub(const GosperRatFunc& a, const GosperRatFunc& b) {
  return GosperRatFunc{gosper_poly_sub(gosper_poly_mul(a.num, b.den), gosper_poly_mul(b.num, a.den)),
                       gosper_poly_mul(a.den, b.den)};
}

/// Fatora razão r(k)=P/Q em a·b(k+1)/b(k)·c (algoritmo de Gosper), por GCD monic iterado.
bool gosper_factor_ratio(const GosperDense& p, const GosperDense& q, GosperDense& a_out,
                         GosperDense& b_out, GosperDense& c_out) {
  GosperDense a = p, b = q, c{Rational(1LL)};
  for (int iter = 0; iter < 64; ++iter) {
    GosperDense g = densepoly::poly_gcd_monic(a, gosper_poly_shift(b, 1));
    gosper_trim(g);
    if (gosper_degree(g) <= 0) break;
    const auto a_q = densepoly::poly_exact_quotient(a, g);
    if (!a_q) return false;
    const GosperDense g_minus = gosper_poly_shift(g, -1);
    const auto b_q = densepoly::poly_exact_quotient(b, g_minus);
    if (!b_q) return false;
    c = gosper_poly_mul(c, g_minus);
    a = *a_q;
    b = *b_q;
  }
  a_out = a;
  b_out = b;
  c_out = c;
  return true;
}

/// Limite de grau para a solução X(k) de a·X(k+1)−b·X(k)=c (com correção de cancelamento de líderes).
std::optional<long long> gosper_degree_bound(const GosperDense& a, const GosperDense& b,
                                             const GosperDense& c) {
  if (a.empty() || b.empty()) return std::nullopt;
  const long long deg_a = gosper_degree(a);
  const long long deg_b = gosper_degree(b);
  const long long deg_c = gosper_degree(c);
  long long bound = deg_a > deg_b ? deg_c - deg_a : deg_c - deg_a + deg_b + 1;
  if (deg_a == deg_b && deg_a > 0 && a.back() == b.back()) {
    // Cancelamento de lideres: lider da diferenca vale L*(d + deg) + (a1-b1);
    // some exatamente no grau critico d = -(a1-b1+deg*L)/L (se inteiro).
    const Rational lead = a.back();
    const Rational k_coeff = canon_rat_add(canon_rat_sub(a[static_cast<std::size_t>(deg_a - 1)],
                                                         b[static_cast<std::size_t>(deg_b - 1)]),
                                           canon_rat_mul(Rational(deg_a), lead));
    if (const auto d_crit = canon_rat_div(canon_rat_neg(k_coeff), lead);
        d_crit && d_crit->is_integer() && d_crit->numerator().fits_long_long()) {
      const long long d_val = d_crit->numerator().to_long_long();
      if (d_val >= 0) bound = std::max(bound, d_val);
    }
  }
  if (bound < 0) return std::nullopt;
  return bound;
}

// Gauss-Jordan exato em Q; nullopt se inconsistente.
std::optional<std::vector<Rational>> gosper_solve_linear(std::vector<std::vector<Rational>> mat,
                                                         std::vector<Rational> rhs) {
  const std::size_t n_eq = mat.size();
  const std::size_t n_var = n_eq == 0 ? 0 : mat[0].size();
  std::vector<std::vector<Rational>> aug(n_eq, std::vector<Rational>(n_var + 1));
  for (std::size_t i = 0; i < n_eq; ++i) {
    for (std::size_t j = 0; j < n_var; ++j) aug[i][j] = mat[i][j];
    aug[i][n_var] = rhs[i];
  }
  std::vector<int> where(n_var, -1);
  std::size_t row = 0;
  for (std::size_t col = 0; col < n_var && row < n_eq; ++col) {
    std::size_t pivot = n_eq;
    for (std::size_t r = row; r < n_eq; ++r)
      if (!aug[r][col].is_zero()) { pivot = r; break; }
    if (pivot == n_eq) continue;
    std::swap(aug[pivot], aug[row]);
    where[col] = static_cast<int>(row);
    const Rational pivot_val = aug[row][col];
    for (std::size_t j = col; j <= n_var; ++j)
      aug[row][j] = *canon_rat_div(aug[row][j], pivot_val);
    for (std::size_t r = 0; r < n_eq; ++r) {
      if (r == row || aug[r][col].is_zero()) continue;
      const Rational factor = aug[r][col];
      for (std::size_t j = col; j <= n_var; ++j)
        aug[r][j] = canon_rat_sub(aug[r][j], canon_rat_mul(factor, aug[row][j]));
    }
    ++row;
  }
  for (std::size_t i = 0; i < n_eq; ++i) {
    bool all_zero = true;
    for (std::size_t j = 0; j < n_var; ++j)
      if (!aug[i][j].is_zero()) all_zero = false;
    if (all_zero && !aug[i][n_var].is_zero()) return std::nullopt;
  }
  std::vector<Rational> solution(n_var, Rational(0LL));
  for (std::size_t col = 0; col < n_var; ++col)
    if (where[col] >= 0) solution[col] = aug[static_cast<std::size_t>(where[col])][n_var];
  return solution;
}

/// Resolve a·X(k+1)−b·X(k)=c por sistema linear exato em Q até max_degree; nullopt se inconsistente.
std::optional<GosperDense> gosper_solve_equation(const GosperDense& a, const GosperDense& b,
                                                const GosperDense& c, long long max_degree) {
  std::vector<GosperDense> contributions;
  long long max_deg = gosper_degree(c);
  for (long long j = 0; j <= max_degree; ++j) {
    GosperDense unit(static_cast<std::size_t>(j) + 1, Rational(0LL));
    unit[static_cast<std::size_t>(j)] = Rational(1LL);
    const GosperDense term_a = gosper_poly_mul(a, gosper_poly_shift(unit, 1));
    const GosperDense term_b = gosper_poly_mul(gosper_poly_shift(b, -1), unit);
    contributions.push_back(gosper_poly_sub(term_a, term_b));
    max_deg = std::max(max_deg, gosper_degree(contributions.back()));
  }
  std::vector<std::vector<Rational>> mat;
  std::vector<Rational> rhs;
  for (long long p = 0; p <= max_deg; ++p) {
    std::vector<Rational> row;
    for (long long j = 0; j <= max_degree; ++j)
      row.push_back(p < gosper_degree(contributions[static_cast<std::size_t>(j)]) + 1 &&
                            static_cast<std::size_t>(p) < contributions[static_cast<std::size_t>(j)].size()
                        ? contributions[static_cast<std::size_t>(j)][static_cast<std::size_t>(p)]
                        : Rational(0LL));
    mat.push_back(row);
    rhs.push_back(p < static_cast<long long>(c.size()) ? c[static_cast<std::size_t>(p)] : Rational(0LL));
  }
  const auto solution = gosper_solve_linear(mat, rhs);
  if (!solution) return std::nullopt;
  GosperDense x = *solution;
  gosper_trim(x);
  return x;
}

// Verificacao direta: R(k+1) r(k) - R(k) - 1 deve ser identicamente zero,
// com R(k) = B(k-1) X(k)/C(k) e r = P/Q — aritmetica racional densa exata.
bool gosper_verify(const GosperDense& p, const GosperDense& q, const GosperDense& b,
                   const GosperDense& c, const GosperDense& x) {
  const GosperDense r_num = gosper_poly_mul(gosper_poly_shift(b, -1), x);
  const GosperDense r_den = c;
  if (r_den.empty()) return false;
  GosperRatFunc diff = gosper_rat_sub(gosper_rat_mul(GosperRatFunc{gosper_poly_shift(r_num, 1),
                                                                  gosper_poly_shift(r_den, 1)},
                                                     GosperRatFunc{p, q}),
                                      GosperRatFunc{r_num, r_den});
  diff = gosper_rat_sub(diff, GosperRatFunc{GosperDense{Rational(1LL)}, GosperDense{Rational(1LL)}});
  if (diff.den.empty()) return false;
  gosper_trim(diff.num);
  return diff.num.empty();
}
}  // namespace

GosperOutcome gosper(const Expression& term, const Expression& index) {
  GosperOutcome outcome;
  if (term.is_null() || index.is_null()) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::GosperNullOperand;
    return outcome;
  }
  if (index.type() != identity_of(AtomicNodeType::Symbol)) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::GosperNonSymbolIndex;
    return outcome;
  }
  const Expression folded = fold_exact(term);
  if (folded.is_null()) {
    outcome.failure = FailureKind::NotSupported;
    outcome.reason = FailureDetail::GosperNotHypergeometric;
    return outcome;
  }
  if (const auto zero = folded.try_rational(); zero && zero->is_zero()) {
    outcome.failure = FailureKind::NotSupported;
    outcome.reason = FailureDetail::GosperZeroTerm;
    return outcome;
  }
  const auto ratio = gosper_ratio_dense(folded, index);
  if (!ratio) {
    outcome.failure = FailureKind::NotSupported;
    outcome.reason = FailureDetail::GosperNotHypergeometric;
    return outcome;
  }
  GosperDense p = ratio->first;
  GosperDense q = ratio->second;
  if (p.empty()) {
    outcome.failure = FailureKind::NotSupported;
    outcome.reason = FailureDetail::GosperZeroRatio;
    return outcome;
  }
  if (gosper_degree(p) > kGosperDegreeCap || gosper_degree(q) > kGosperDegreeCap) {
    outcome.failure = FailureKind::ResourceLimit;
    outcome.reason = FailureDetail::GosperBudgetExceeded;
    return outcome;
  }
  // Reduz P/Q por gcd monico (condicao gcd(A,B) = 1 da fatoracao).
  {
    const GosperDense g = densepoly::poly_gcd_monic(p, q);
    if (gosper_degree(g) > 0) {
      const auto p_q = densepoly::poly_exact_quotient(p, g);
      const auto q_q = densepoly::poly_exact_quotient(q, g);
      if (!p_q || !q_q) {
        outcome.failure = FailureKind::NotSupported;
        outcome.reason = FailureDetail::GosperFactorizationFailed;
        return outcome;
      }
      p = *p_q;
      q = *q_q;
    }
  }
  GosperDense a, b, c;
  if (!gosper_factor_ratio(p, q, a, b, c)) {
    outcome.failure = FailureKind::NotSupported;
    outcome.reason = FailureDetail::GosperFactorizationFailed;
    return outcome;
  }
  const auto bound = gosper_degree_bound(a, b, c);
  if (!bound) {
    outcome.failure = FailureKind::NotSupported;
    outcome.reason = FailureDetail::GosperNoTelescopingCertificate;
    return outcome;
  }
  if (*bound > kGosperUnknownCap) {
    outcome.failure = FailureKind::ResourceLimit;
    outcome.reason = FailureDetail::GosperBudgetExceeded;
    return outcome;
  }
  const auto x_poly = gosper_solve_equation(a, b, c, *bound);
  if (!x_poly) {
    outcome.failure = FailureKind::NotSupported;
    outcome.reason = FailureDetail::GosperNoTelescopingCertificate;
    return outcome;
  }
  if (!gosper_verify(p, q, b, c, *x_poly)) {
    outcome.failure = FailureKind::NotSupported;
    outcome.reason = FailureDetail::GosperVerificationFailed;
    return outcome;
  }
  const Expression r_num_expr = gosper_expr_from_dense(gosper_poly_mul(gosper_poly_shift(b, -1), *x_poly), index);
  const Expression r_den_expr = gosper_expr_from_dense(c, index);
  if (r_num_expr.is_null() || r_den_expr.is_null()) {
    outcome.failure = FailureKind::NotSupported;
    outcome.reason = FailureDetail::GosperVerificationFailed;
    return outcome;
  }
  const Expression ratio_expr = fold_exact(make_mul({r_num_expr, make_pow(r_den_expr, number(-1))}));
  const auto s_expr = ratio_expr.is_null()
                          ? std::nullopt
                          : std::optional<Expression>{fold_exact(make_mul({ratio_expr, folded}))};
  if (ratio_expr.is_null() || !s_expr || s_expr->is_null()) {
    outcome.failure = FailureKind::NotSupported;
    outcome.reason = FailureDetail::GosperVerificationFailed;
    return outcome;
  }
  outcome.value = *s_expr;
  outcome.ratio = ratio_expr;
  outcome.verified = true;
  outcome.failure = FailureKind::None;
  outcome.reason = FailureDetail::GosperTelescopingFound;
  return outcome;
}

GuessOutcome guess(const Expression& term, const Expression& index) {
  GuessOutcome outcome;
  if (term.is_null() || index.is_null()) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::GuessNullOperand;
  }
  return outcome;
}

// --- Toolkit modular e combinatório exato [L-MOD] -----------------------------
namespace {

constexpr long long kTrialDivisionBudget = 10000000;  // divisores candidatos por laço

/// Resto euclidiano de value módulo modulus (sempre em [0, |modulus|)).
Integer euclidean_mod(const Integer& value, const Integer& modulus) {
  Integer remainder = value % modulus;
  if (remainder.is_negative()) remainder = remainder + modulus;
  return remainder;
}

struct ExtendedGcd { Integer g; Integer x; Integer y; };

/// Euclides estendido: retorna g, x, y com a·x + b·y = g (a, b ≥ 0).
ExtendedGcd extended_gcd(Integer a, Integer b) {  // a, b >= 0; a*x + b*y = g
  Integer old_r = a;
  Integer r = b;
  Integer old_s = Integer(1);
  Integer s = Integer(0);
  Integer old_t = Integer(0);
  Integer t = Integer(1);
  while (!r.is_zero()) {
    const Integer q = old_r / r;
    const Integer next_r = old_r - q * r;
    const Integer next_s = old_s - q * s;
    const Integer next_t = old_t - q * t;
    old_r = r;
    r = next_r;
    old_s = s;
    s = next_s;
    old_t = t;
    t = next_t;
  }
  return {old_r, old_s, old_t};
}

/// Inverso de a_reduced módulo modulus via Euclides estendido; nullopt se mdc ≠ 1.
std::optional<Integer> modular_inverse_internal(const Integer& a_reduced, const Integer& modulus) {
  const ExtendedGcd eg = extended_gcd(a_reduced, modulus);
  if (eg.g != Integer(1)) return std::nullopt;
  return euclidean_mod(eg.x, modulus);
}

/// Núcleo de binomial_coefficient: C(n,k) exato em Integer (k>n vale 0; n/k negativos recusam).
BinomialResult binomial_core(const Integer& n, const Integer& k) {
  BinomialResult result;
  if (n.is_negative() || k.is_negative()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::BinomialNegativeArgument;
    return result;
  }
  result.origin = ProofOrigin::ExactComputation;
  if (k > n) {
    result.value = Integer(0);  // Lemma 7.32: valor provado, não recusa
    return result;
  }
  const Integer k_eff = k < n - k ? k : n - k;
  Integer value(1);
  for (Integer i(1); i <= k_eff; i = i + Integer(1)) {
    const IntegerDivision div = (value * (n - i + Integer(1))).divmod(i);
    if (!div.remainder.is_zero()) {  // inalcançável: C(n, i) é inteiro
      result.value = Integer(0);
      result.failure = FailureKind::NotSupported;
      result.reason = FailureDetail::BinomialDivisionNotExact;
      result.origin = ProofOrigin::Unverified;
      return result;
    }
    value = div.quotient;
  }
  result.value = value;
  return result;
}

/// Núcleo de factorial: n! exato em Integer (negativo recusa).
FactorialResult factorial_core(const Integer& n) {
  FactorialResult result;
  if (n.is_negative()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::FactorialNegative;
    return result;
  }
  result.origin = ProofOrigin::ExactComputation;
  Integer value(1);
  for (Integer i(2); i <= n; i = i + Integer(1)) value = value * i;
  result.value = value;
  return result;
}

/// Núcleo de multinomial_coefficient: n!/(k1!…km!) por produto de binomials; valida soma das partes.
MultinomialResult multinomial_core(const Integer& n, const std::vector<Integer>& parts) {
  MultinomialResult result;
  if (n.is_negative()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::MultinomialNegativeTotal;
    return result;
  }
  if (parts.empty()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::MultinomialEmpty;
    return result;
  }
  Integer sum(0);
  for (const Integer& part : parts) {
    if (part.is_negative()) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::MultinomialNegativePart;
      return result;
    }
    sum = sum + part;
  }
  if (sum != n) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::MultinomialSumMismatch;
    return result;
  }
  result.origin = ProofOrigin::ExactComputation;
  Integer value(1);
  Integer remaining = n;
  for (const Integer& part : parts) {
    value = value * binomial_core(remaining, part).value;
    remaining = remaining - part;
  }
  result.value = value;
  return result;
}

}  // namespace

BinomialResult binomial_coefficient(const Integer& n, const Integer& k) { return binomial_core(n, k); }
BinomialResult binomial_coefficient(long long n, long long k) {
  return binomial_core(Integer(n), Integer(k));
}
FactorialResult factorial(const Integer& n) { return factorial_core(n); }
FactorialResult factorial(long long n) { return factorial_core(Integer(n)); }
MultinomialResult multinomial_coefficient(const Integer& n, const std::vector<Integer>& parts) {
  return multinomial_core(n, parts);
}
MultinomialResult multinomial_coefficient(const std::vector<Integer>& parts) {
  Integer sum(0);
  for (const Integer& part : parts) sum = sum + part;
  return multinomial_core(sum, parts);
}
MultinomialResult multinomial_coefficient(long long n, const std::vector<long long>& parts) {
  std::vector<Integer> converted;
  converted.reserve(parts.size());
  for (long long part : parts) converted.push_back(Integer(part));
  return multinomial_core(Integer(n), converted);
}
MultinomialResult multinomial_coefficient(const std::vector<long long>& parts) {
  std::vector<Integer> converted;
  converted.reserve(parts.size());
  for (long long part : parts) converted.push_back(Integer(part));
  Integer sum(0);
  for (const Integer& part : converted) sum = sum + part;
  return multinomial_core(sum, converted);
}

PowModResult mod_pow(const Integer& base, const Integer& exponent, const Integer& modulus) {
  PowModResult result;
  if (modulus <= Integer(0)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::ModPowNonpositiveModulus;
    return result;
  }
  if (exponent.is_negative()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::NegativeExponentNeedsInverse;
    return result;
  }
  result.origin = ProofOrigin::ExactComputation;
  Integer value = Integer(1) % modulus;
  Integer current = euclidean_mod(base, modulus);
  Integer remaining = exponent;
  while (!remaining.is_zero()) {
    if ((remaining % Integer(2)) != Integer(0)) value = (value * current) % modulus;
    remaining = remaining / Integer(2);
    current = (current * current) % modulus;
  }
  result.value = value;
  return result;
}
PowModResult mod_pow(long long base, long long exponent, long long modulus) {
  return mod_pow(Integer(base), Integer(exponent), Integer(modulus));
}

PrimalityReport primeQ(const Integer& n) {
  PrimalityReport report;
  if (n.is_negative()) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = FailureDetail::PrimeqNegative;
    return report;
  }
  if (n < Integer(2)) {
    report.origin = ProofOrigin::ExactComputation;  // 0 e 1: não-primos decididos
    return report;
  }
  report.origin = ProofOrigin::ExhaustiveEnumeration;
  Integer divisor(2);
  Integer last_tested(1);
  long long tested = 0;
  while (divisor <= n / divisor) {
    if (++tested > kTrialDivisionBudget) {
      report.is_prime = false;
      report.origin = ProofOrigin::Unverified;
      report.failure = FailureKind::ResourceLimit;
      report.reason = FailureDetail::PrimeqBudgetExceeded;
      return report;
    }
    if ((n % divisor) == Integer(0)) {
      report.is_prime = false;
      report.witness = PrimalityWitness::FactorFound;
      report.certifier = divisor;
      return report;
    }
    last_tested = divisor;
    divisor = divisor == Integer(2) ? Integer(3) : divisor + Integer(2);
  }
  report.is_prime = true;
  report.witness = PrimalityWitness::TrialDivisionBound;
  report.certifier = last_tested;
  return report;
}
PrimalityReport primeQ(long long n) { return primeQ(Integer(n)); }
bool is_prime(const Integer& n) {
  const PrimalityReport report = primeQ(n);
  return report.is_prime && report.failure == FailureKind::None;
}
bool is_prime(long long n) { return is_prime(Integer(n)); }

ModularInverseResult modular_inverse(const Integer& a, const Integer& n) {
  ModularInverseResult result;
  if (n <= Integer(0)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::ModularInverseNonpositiveModulus;
    return result;
  }
  result.gcd_value = gcd(a.abs(), n);
  if (result.gcd_value != Integer(1)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::NotCoprime;
    return result;
  }
  const auto inverse = modular_inverse_internal(euclidean_mod(a, n), n);
  result.origin = ProofOrigin::ExactComputation;
  result.inverse = inverse ? *inverse : Integer(0);
  return result;
}
ModularInverseResult modular_inverse(long long a, long long n) {
  return modular_inverse(Integer(a), Integer(n));
}

EulerPhiResult euler_phi(const Integer& n) {
  EulerPhiResult result;
  if (n <= Integer(0)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::EulerPhiNonpositive;
    return result;
  }
  result.origin = ProofOrigin::ExactComputation;
  Integer remaining = n;
  Integer value = n;
  Integer divisor(2);
  long long tested = 0;
  while (divisor <= remaining / divisor) {
    if (++tested > kTrialDivisionBudget) {
      result.origin = ProofOrigin::Unverified;
      result.failure = FailureKind::ResourceLimit;
      result.reason = FailureDetail::FactorizationIncomplete;
      return result;
    }
    if ((remaining % divisor) == Integer(0)) {
      while ((remaining % divisor) == Integer(0)) remaining = remaining / divisor;
      value = value / divisor * (divisor - Integer(1));
    }
    divisor = divisor == Integer(2) ? Integer(3) : divisor + Integer(2);
  }
  if (remaining > Integer(1)) value = value / remaining * (remaining - Integer(1));
  result.value = value;
  return result;
}
EulerPhiResult euler_phi(long long n) { return euler_phi(Integer(n)); }

CrtResult chinese_remainder(const std::vector<Integer>& residues, const std::vector<Integer>& moduli) {
  CrtResult result;
  if (residues.empty() || moduli.empty()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::CrtEmpty;
    return result;
  }
  if (residues.size() != moduli.size()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::CrtSizeMismatch;
    return result;
  }
  for (const Integer& modulus : moduli)
    if (modulus <= Integer(0)) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::CrtNonpositiveModulus;
      return result;
    }
  result.origin = ProofOrigin::ExactComputation;
  Integer solution = euclidean_mod(residues.front(), moduli.front());
  Integer modulus_lcm = moduli.front();
  for (std::size_t i = 1; i < moduli.size(); ++i) {
    const Integer modulus = moduli[i];
    const Integer target = euclidean_mod(residues[i], modulus);
    const Integer common = gcd(modulus_lcm, modulus);
    const Integer difference = target - solution;
    if ((difference % common) != Integer(0)) {
      result.origin = ProofOrigin::Unverified;
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::CrtInsoluble;
      return result;
    }
    const Integer next_lcm = modulus_lcm / common * modulus;
    const auto step = modular_inverse_internal(modulus_lcm / common, modulus / common);
    if (!step) {  // inalcançável: os quocientes são coprimos por construção
      result.origin = ProofOrigin::Unverified;
      result.failure = FailureKind::NotSupported;
      result.reason = FailureDetail::CrtInverseUnavailable;
      return result;
    }
    const Integer t = euclidean_mod((difference / common) * *step, modulus / common);
    solution = euclidean_mod(solution + modulus_lcm * t, next_lcm);
    modulus_lcm = next_lcm;
  }
  result.solution = solution;
  result.uniqueness_modulus = modulus_lcm;
  result.congruences_satisfied = residues.size();
  return result;
}
CrtResult chinese_remainder(const std::vector<long long>& residues,
                            const std::vector<long long>& moduli) {
  std::vector<Integer> converted_residues;
  std::vector<Integer> converted_moduli;
  converted_residues.reserve(residues.size());
  converted_moduli.reserve(moduli.size());
  for (long long value : residues) converted_residues.push_back(Integer(value));
  for (long long value : moduli) converted_moduli.push_back(Integer(value));
  return chinese_remainder(converted_residues, converted_moduli);
}

}  // namespace symmath
