// diff_detail.cpp — regras de derivacao REAL (ver diff_detail.hpp). Aritmetica de coeficientes
// vem da camada canonica compartilhada (internal/poly_canon); nada de segunda verdade numerica.
#include "calculus/diff_detail.hpp"
#include <climits>

#include "internal/ast_args.hpp"
#include "symmath/algebra/structural.hpp"  // substitute (Leibniz: integrando avaliado nas bordas)
#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"
#include "internal/fn_catalog.hpp"
#include "internal/trace.hpp"

namespace symmath {

namespace {

struct Ctx {
  const Expression* var;
  const Assumptions* hyp;
};

/**
 * @details Devolve o racional 1 como constante exata de aritmética compartilhada.
 * @return Rational(1).
 */
Rational one_rational() { return Rational(1); }

/**
 * @details Subtrai 1 de um racional exato usando a aritmética canônica compartilhada.
 * @param r valor de partida.
 * @return r − 1.
 */
Rational rational_minus_one(const Rational& r) {   // [CONSTREF] corpo só lê; cópia do param eliminada
  // r - 1 exato via aritmetica canonica compartilhada.
  return canon_rat_add(r, canon_rat_neg(one_rational()));
}

/**
 * @details Limpeza DETERMINISTA e obvia: remove termos nulos em somas, fatores 0/1 em produtos e potencias de expoente 0/1.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note NAO reordena nem expande — forma canônica fica com expand().
 * A reconstrucao preserva o ESCALAR do no (fn/fn_identity/symbol_id/extended): rebuild()
 * publica copia apenas operandos, e sem isso sin(x) perderia o proprio FnKind.
 */
bool is_rational_value(const Expression& expression, int value) {
  return expression.type() == identity_of(NumericNodeType::Rational) &&
         expression.rational_value() == Rational(value);
}

/**
 * @details Colapsos OBVIOS de soma/produto (identidades aritmeticas, sem reordenar).
 * @return Expression produzido pela operação.
 */
Expression collapse_add(const std::vector<Expression>& terms) {   // [CONSTREF] só lê os termos
  std::vector<Expression> kept;
  for (const Expression& term : terms)
    if (!is_rational_value(term, 0)) kept.push_back(term);
  if (kept.empty()) return number(0);
  if (kept.size() == 1) return kept[0];
  return make_add(kept);
}

/**
 * @details Colapsa um produto removendo fatores 1, propagando fator 0 e reduzindo produto unitário.
 * @param factors fatores do produto.
 * @return Produto sem fatores triviais; 0 se houver fator zero; 1 se todos forem 1.
 */
Expression collapse_mul(const std::vector<Expression>& factors) {   // [CONSTREF] só lê os fatores
  for (const Expression& factor : factors)
    if (is_rational_value(factor, 0)) return number(0);
  std::vector<Expression> kept;
  for (const Expression& factor : factors)
    if (!is_rational_value(factor, 1)) kept.push_back(factor);
  if (kept.empty()) return number(1);
  if (kept.size() == 1) return kept[0];
  return make_mul(kept);
}

/**
 * @details Limpa recursivamente identidades aritméticas óbvias de uma expressão derivada, sem reordenar nem expandir.
 * @param expression expressão a limpar.
 * @return Expressão com termos/fatores nulos ou unitários e potências 0/1 removidos.
 */
Expression tidy(const Expression& expression) {
  std::vector<Expression> kids;
  bool changed = false;
  const std::size_t arg_count = ast_arg_count(expression);
  for (std::size_t i = 0; i < arg_count; ++i) {
    const Expression kid = ast_arg_at(expression, i);
    const Expression cleaned = tidy(kid);
    changed = changed || !(cleaned == kid);
    kids.push_back(cleaned);
  }
  const bool container = expression.type() == identity_of(AlgebraicNodeType::Add) ||
                         expression.type() == identity_of(AlgebraicNodeType::Mul) ||
                         expression.type() == identity_of(AlgebraicNodeType::Pow);
  if (!changed && !container) return expression;   // payloads intocados
  if (expression.type() == identity_of(AlgebraicNodeType::Add)) return collapse_add(kids);
  if (expression.type() == identity_of(AlgebraicNodeType::Mul)) return collapse_mul(kids);
  if (expression.type() == identity_of(AlgebraicNodeType::Pow) && kids.size() == 2) {
    if (is_rational_value(kids[1], 0)) return number(1);
    if (is_rational_value(kids[1], 1)) return kids[0];
  }
  if (kids.empty()) return expression;
  return Expression(rebuild_node(expression, kids, "diff_tidy"));
}

/**
 * @details Deriva um subexpressão recursivamente e limpa o resultado, propagando ausência quando a subderivada não existe.
 * @param ctx contexto com variável e hipóteses.
 * @param inner subexpressão a derivar.
 * @return Derivada limpa, ou nullopt quando a regra formal não cobre a subexpressão.
 */
std::optional<Expression> diff_child(const Ctx& ctx, const Expression& inner) {
  auto result = diff_core(inner, *ctx.var, *ctx.hyp);
  if (!result) return std::nullopt;
  const Expression cleaned = tidy(*result);
  TRACE_STEP("differentiate/chain", inner, cleaned,
             "subderivada por recursao (regra da cadeia): no interno derivado e recolocado");
  return cleaned;
}

/**
 * @details Soma de contributos ja calculados: descarta nulos e colapsa identidades obvias.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> sum_terms(const std::vector<Expression>& terms) {   // [CONSTREF]
  std::vector<Expression> kept;
  for (const Expression& term : terms) {
    auto cleaned = tidy(term);
    if (cleaned.type() != identity_of(NumericNodeType::Rational) || !cleaned.rational_value().is_zero())
      kept.push_back(cleaned);
  }
  if (kept.empty()) return number(0);
  if (kept.size() == 1) return kept[0];
  return make_add(kept);
}

/**
 * @details Deriva cada termo de uma soma e soma as contribuições, propagando ausência quando algum termo não é derivável.
 * @param terms termos da soma.
 * @param ctx contexto com variável e hipóteses.
 * @return Soma das derivadas dos termos, ou nullopt quando algum termo fica fora das regras.
 */
std::optional<Expression> diff_sum(const std::vector<Expression>& terms, const Ctx& ctx) {
  std::vector<Expression> contributions;
  for (const Expression& term : terms) {
    auto derivative = diff_child(ctx, term);
    if (!derivative) {
      TRACE_STEP("differentiate/sum", make_add(terms), Expression(),
                 "cadeia sobre forma desconhecida: ausencia honesta da soma");
      return std::nullopt;   // cadeia sobre forma desconhecida: ausencia
    }
    contributions.push_back(*derivative);
  }
  const auto total = sum_terms(contributions);
  if (total) TRACE_STEP("differentiate/sum", make_add(terms), *total,
                        "soma: cada termo derivado e contribuido");
  return total;
}

/**
 * @details Regra do produto n-aria: soma dos produtos em que o i-esimo fator e derivado.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> diff_product(const std::vector<Expression>& factors, const Ctx& ctx) {
  for (const Expression& factor : factors)
    if (factor.type() == identity_of(NumericNodeType::Rational) && factor.rational_value().is_zero())
      return number(0);
  std::vector<Expression> contributions;
  for (std::size_t i = 0; i < factors.size(); ++i) {
    auto derivative = diff_child(ctx, factors[i]);
    if (!derivative) {
      TRACE_STEP("differentiate/product", make_mul(factors), Expression(),
                 "fator sem regra: ausencia honesta do produto");
      return std::nullopt;
    }
    std::vector<Expression> term = factors;
    term[i] = *derivative;
    contributions.push_back(make_mul(term));
  }
  const auto total = sum_terms(contributions);
  if (total)
    TRACE_STEP("differentiate/product", make_mul(factors), *total,
               "produto n-ario: soma dos produtos com o i-esimo fator derivado");
  return total;
}

/**
 * @details Potencia: expoente RACIONAL usa a regra geral (inteiro cai no mesmo caminho); expoente simbolico usa a forma logaritmica u^v * (v' ln u + v u'/u), que cobre x^x e afins.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> diff_power(const Expression& base, const Expression& exponent,
                                     const Ctx& ctx) {
  auto inner = diff_child(ctx, base);
  if (!inner) return std::nullopt;
  const auto exp_value = exponent.try_rational();
  if (!exp_value) {
    auto outer = diff_child(ctx, exponent);
    if (!outer) return std::nullopt;
    const auto general = make_add({make_mul({*outer, log(base)}),
                                   make_mul({exponent, *inner, pow(base, number(-1))})});
    const Expression result = tidy(make_mul({make_pow(base, exponent), general}));
    TRACE_STEP("differentiate/power", make_pow(base, exponent), result,
               "expoente simbolico: forma logaritmica u^v * (v' ln u + v u'/u)");
    return result;
  }
  if (exp_value->is_zero()) return number(0);
  const auto shifted = rational_minus_one(*exp_value);
  const Expression result =
      tidy(make_mul({canon_rat_expr(*exp_value), make_pow(base, canon_rat_expr(shifted)), *inner}));
  TRACE_STEP("differentiate/power", make_pow(base, exponent), result,
             "potencia de expoente racional: n*u^(n-1)*u'");
  return result;
}

/**
 * @details Constrói o quadrado de uma expressão como potência de expoente 2.
 * @param u base.
 * @return u² como nó Pow.
 */
Expression square_of(const Expression& u) { return make_pow(u, number(2)); }
/**
 * @details Constrói 1 − u² a partir de uma expressão.
 * @param u base do quadrado.
 * @return 1 − u².
 */
Expression one_minus(const Expression& u) {
  return make_add({number(1), make_mul({number(-1), square_of(u)})});
}
/**
 * @details Constrói o inverso de √(1 − u²) para identidades de funções trigonométricas inversas.
 * @param u argumento interno.
 * @return (√(1 − u²))⁻¹.
 */
Expression inv_sqrt(const Expression& u) { return pow(sqrt(one_minus(u)), number(-1)); }
/**
 * @details Constrói o recíproco de uma expressão como potência de expoente −1.
 * @param expression expressão.
 * @return expression⁻¹.
 */
Expression reciprocal_of(const Expression& expression) { return pow(expression, number(-1)); }

/**
 * @details |x|: derivavel apenas com hipotese declarada. nonzero -> sign(x); positive -> 1.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Sem hipotese a derivacao e AUSENTE (palpite proibido pela politica de falhas).
 * [SHC-DIF-01] Família |q·x| sob nonzero(x): d|qx|/dx = sign(q·x)·q para q∈ℚ\{0}. Prova por
 * ramo linear: x≠0 fixa o ramo; inclinação ±q conforme sign(qx) — vale para qualquer q real ≠0
 * (não só racional). Fora da dobra (u símbolo-composto, offset afim, u≠0 não provado pela
 * hipótese) permanece AUSÊNCIA honesta — nonzero(x) sozinho NÃO prova x·y≠0 nem qx+b≠0.
 */
std::optional<Rational> rational_slope_mul_of(const Expression& u, const Expression& var) {
  if (expr_equal(u, var)) return one_rational();
  if (u.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  Rational factor{1};
  std::size_t atom_count = 0;
  const std::size_t arg_count = ast_arg_count(u);
  for (std::size_t i = 0; i < arg_count; ++i) {
    const Expression child = ast_arg_at(u, i);
    if (expr_equal(child, var)) { ++atom_count; continue; }
    const auto piece = child.try_rational();
    if (!piece) return std::nullopt;
    factor = canon_rat_mul(factor, *piece);
  }
  // Exatamente UM átomo da variável (família linear |q·x|): x·x NÃO é slope 1 —
  // contagem booleana aceitava duplicado e publicava Sign(x·x) para d/dx |x·x|.
  if (atom_count != 1 || factor.is_zero()) return std::nullopt;
  return factor;
}

/**
 * @details Indica se a derivada de |u| pode ser dobrada sob as hipóteses dadas: positive(var) com u == var, nonzero/positive sobre a BASE u (qualquer u derivável), ou nonzero(var) com u na forma q·var.
 * @param u argumento do valor absoluto.
 * @param var variável de derivação.
 * @param hyp hipóteses declaradas.
 * @return True somente quando uma hipótese fixa o ramo de |u| (u != 0 provado).
 */
bool abs_derivable(const Expression& u, const Expression& var, const Assumptions& hyp) {
  if (hyp.has_positive(var) && expr_equal(u, var)) return true;
  if (hyp.has_nonzero(u) || hyp.has_positive(u)) return true;   // guarda sobre a base: u != 0
  return hyp.has_nonzero(var) && rational_slope_mul_of(u, var).has_value();   // q·var com q != 0
}

/**
 * @details Deriva |u| somente quando hipótese declarada (nonzero/positive) fixa o ramo, devolvendo sign(u)·u′ ou 1.
 * @param u argumento do valor absoluto.
 * @param ctx contexto com variável e hipóteses.
 * @return Derivada sob hipótese, ou nullopt sem hipótese que fixe o ramo.
 * @note Guarda sobre a BASE: nonzero(u)/positive(u) prova u != 0 para qualquer u derivável,
 * logo d|u| = sign(u)·u′ (inclui afim q·x+b, quadráticos e compostos — o que a dobra antiga
 * q·x não cobria). nonzero(var) sozinho continua bastando só para u = q·var (q != 0), onde
 * u != 0 equivale a var != 0. positive(var) com u == var mantém a forma histórica 1.
 */
std::optional<Expression> diff_abs(const Expression& u, const Ctx& ctx) {
  const Expression& var = *ctx.var;
  if (ctx.hyp->has_positive(var) && expr_equal(u, var)) {
    TRACE_STEP("differentiate/abs", u, number(1), "hipotese positive: d|x| = 1");
    return number(1);
  }
  if (ctx.hyp->has_nonzero(u) || ctx.hyp->has_positive(u)) {
    const auto inner = diff_child(ctx, u);
    if (!inner) {
      TRACE_STEP("differentiate/abs", u, Expression(),
                 "guarda sobre a base mas u sem derivada: ausencia honesta");
      return std::nullopt;
    }
    const Expression result = tidy(make_mul({make_fn(FnKind::Sign, {u}), *inner}));
    TRACE_STEP("differentiate/abs", u, result,
               "hipotese nonzero/positive sobre a base: d|u| = sign(u)*u'");
    return result;
  }
  if (ctx.hyp->has_nonzero(var)) {
    const auto slope = rational_slope_mul_of(u, var);
    if (!slope) {
      TRACE_STEP("differentiate/abs", u, Expression(),
                 "nonzero(hyp) mas u fora da dobra q*var: ausencia honesta (prova nao existe)");
      return std::nullopt;
    }
    const Expression result = tidy(make_mul({make_fn(FnKind::Sign, {u}), canon_rat_expr(*slope)}));
    TRACE_STEP("differentiate/abs", u, result,
               "hipotese nonzero(var): d|q*x| = sign(q*x)*q (SHC-DIF-01; q=1 colapsa p/ sign(x))");
    return result;
  }
  TRACE_STEP("differentiate/abs", u, Expression(),
             "sem hipotese aplicavel: derivacao AUSENTE (palpite proibido pela politica de falhas)");
  return std::nullopt;
}

/**
 * @details Fecho das regras de Fn: registra o passo (regra vencida ou ausência honesta) e aplica tidy.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Extraído para manter diff_fn abaixo do teto de 30 linhas da missão.
 */
std::optional<Expression> fn_rule_result(const Expression& expression,
                                         std::optional<Expression> result) {
  (void)expression;   // só o canal de tracing consome (evapora quando SYMMATH_TRACE está off)
  // O nome do estagio e construído DENTRO dos argumentos da macro: com o flag off ele
  // evapora junto (nenhuma alocação no caminho shipped).
  if (!result) {
    TRACE_STEP(std::string("differentiate/") + std::string(fn_kind_name(expression.fn_kind())),
               expression, Expression(), "FnKind fora das regras: ausencia honesta");
    return std::nullopt;
  }
  const Expression final_form = tidy(*result);
  TRACE_STEP(std::string("differentiate/") + std::string(fn_kind_name(expression.fn_kind())),
             expression, final_form,
             "regra direta por FnKind com regra da cadeia no argumento");
  return final_form;
}

/**
 * @details Função ABSTRATA (Fase 1, DEC-A=A1 + GAP-G1=(ii) convenção ODE generalizada): a folha f(u) sai como DERIVADA APLICADA derivative_term(f(u), {1}) — assento de f'(u) — e a cadeia já existente multiplica por u'.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Consequências pinadas: d/dx f(x)=D[f(x),(1)]; d/dx f(g(x))= D[f(g(x)),(1)]·g'(x); substitute x→aproduz D[f(a),(1)] (=f'(a)) sem tocar o engine (replace_deep desce em Derivative preservando fn_identity). Aridade ≠ 1 segue AUSÊNCIA honesta (DEC-D=D1).
 * [DIFF-OP] Ordens >1 sobre nó Derivative FECHARAM: ver diff_derivative_atom abaixo
 * (antes deste lote era gap documentado; agora é operação de primeira classe).
 */
std::optional<Expression> diff_abstract_fn(const Expression& expression, const Ctx& ctx) {
  if (ast_arg_count(expression) != 1) return std::nullopt;   // D1: aridade 1; f(x,y) não diferenciável aqui
  const auto inner = diff_child(ctx, ast_arg_at(expression, 0));
  if (!inner) return std::nullopt;
  TRACE_STEP("differentiate/abstract_fn", expression,
             mul({derivative_term(expression, {1}), *inner}),
             "fn abstrata: D[f(u),(1)]·u' (convenção ODE generalizada, GAP-G1 ii)");
  return fn_rule_result(expression,
                        mul({derivative_term(expression, {1}), *inner}));
}

/**
 * @details [CAT-B] Consumidor UNIVERSAL do catálogo de famílias (TRA-30 migrado): monta a árvore a partir da FORMA derivacional declarada em fn_catalog (dado), não de um switch por kind.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Adicionar uma família que reuse uma forma existente NÃO toca lógica aqui; forma genuinamente nova exige um case no builder paramétrico (uma linha) — nunca uma busca por todo o motor.
 * Ordens de operando preservadas EXATAMENTE dos cases originais (saída byte-idêntica pinada pela suíte).
 */
std::optional<Expression> catalog_derivative(const internal::FnSpec& spec, const Expression& u,
                                             const Expression& inner) {
  const Expression partner_atom = make_fn(spec.deriv_partner, {u});
  std::optional<Expression> result;
  switch (spec.derivative) {
    case internal::DerivShape::PartnerFirst:
      result = mul({partner_atom, inner});
      return spec.deriv_sign < 0 ? negated(*result) : result;
    case internal::DerivShape::InnerInvSquare:
      return mul({inner, pow(partner_atom, number(-2))});
    case internal::DerivShape::InvSqrtSigned: {
      result = mul({inner, inv_sqrt(u)});
      return spec.deriv_sign < 0 ? negated(*result) : result;
    }
    case internal::DerivShape::ReciprocalU:
      return mul({inner, reciprocal_of(u)});
    case internal::DerivShape::ReciprocalOnePlusSq:
      return mul({inner, reciprocal_of(add({number(1), square_of(u)}))});
    /* [ERF] forma própria (o header do catálogo exige UM case no builder para forma genuinamente
     * nova): erf'(u) = (2·π^(−1/2))·e^(−u²)·u'. O coeficiente é montado com os átomos canônicos —
     * π^(1/2)·π^(−1/2)=1 dobra na camada compartilhada (medido), então o oráculo confirma as
     * primitivas √π/2·erf sem segunda verdade. */
    case internal::DerivShape::GaussianExp:
      return mul({number(2), make_pow(constant("pi"), rational(-1, 2)),
                  exp(mul({number(-1), square_of(u)})), inner});
    case internal::DerivShape::ImaginaryGaussianExp:
      return mul({number(2), make_pow(constant("pi"), rational(-1, 2)),
                  exp(square_of(u)), inner});
    /* [SI/EI] formas próprias: Si'(u) = (sin u / u)·u'; Ei'(u) = (e^u / u)·u'. */
    case internal::DerivShape::SinOverU:
      return mul({make_fn(FnKind::Sin, {u}), reciprocal_of(u), inner});
    case internal::DerivShape::CosOverU:
      return mul({make_fn(FnKind::Cos, {u}), reciprocal_of(u), inner});
    /* [ARCSINH/ARCCOSH] formas próprias: arcsinh′(u) = u′·(1+u²)^(−1/2);
     * arccosh′(u) = u′·(u²−1)^(−1/2) (expoente racional −1/2, sem raiz
     * explícita — a primitiva de sqrt no oráculo de integração lê a mesma
     * forma Pow(·, −1/2)). */
    case internal::DerivShape::ReciprocalSqrtOnePlusSq:
      return mul({inner, make_pow(add({number(1), square_of(u)}), rational(-1, 2))});
    case internal::DerivShape::ReciprocalSqrtSqMinusOne:
      return mul({inner, make_pow(add({square_of(u), number(-1)}), rational(-1, 2))});
    /* [ARCTANH] forma própria: arctanh′(u) = u′·(1−u²)⁻¹ (expoente inteiro −1,
     * sem raiz — mesma ortografia de 1/(1+u²) de ArcTan, com sinal trocado). */
    case internal::DerivShape::ReciprocalOneMinusSq:
      return mul({inner, reciprocal_of(add({number(1), make_mul({number(-1), square_of(u)})}))});
    case internal::DerivShape::ExpOverU:
      return mul({exp(u), reciprocal_of(u), inner});
    /* [LAMBERT] forma própria: W'(u) = W(u)/(u·(1+W(u)))·u' (derivação de W·e^W = u).
     * Vale para W_0 e W_−1 — o kind sai do próprio nó, não fixado. */
    case internal::DerivShape::LambertW: {
      const Expression w = make_fn(spec.kind, {u});   // kind do próprio spec (W_0 ou W_−1)
      return mul({w, reciprocal_of(u), reciprocal_of(add({number(1), w})), inner});
    }
    case internal::DerivShape::ZetaDeriv: {
      // ζ′(u) = zeta_deriv(1, u)·u′ (só o nó Zeta chega aqui; ZetaDeriv é
      // tratado em diff_fn, que lê a ordem k do primeiro argumento).
      return mul({make_fn(FnKind::ZetaDeriv, {number(1), u}), inner});
    }
    case internal::DerivShape::None:
      return std::nullopt;
  }
  return std::nullopt;
}

/**
 * @details Trig diretas/inversas, hiperbolicas, exp, log e ERF ([ERF]) por regra da cadeia via CATÁLOGO ([CAT-B]): a relação por família vive em src/internal/fn_catalog.cpp (dono único); kinds fora da tabela (gamma/floor/sign/relacionais) mantêm a ausência honesta do default:nullopt antigo.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> diff_fn(const Expression& expression, const Ctx& ctx) {
  /* [INDEF-INTEGRAL] FTC: d/dx intg(g, x) = g (variável da integral == variável
   * da derivada). Outra variável: 0 só quando o integrando não depende dela;
   * senão ausência honesta (derivada parcial de integral é outro problema). */
  // Integral definida (FTC/Leibniz): variável de integração distinta da de
  // derivação e integrando independente dela → só termos de fronteira
  // f(b)·b′ − f(a)·a′. Variável igual ou integrando dependente: ausência.
  if (is_kind(expression.type(), CalculusNodeType::Integral) && ast_arg_count(expression) == 4u) {
    const Expression integrand = ast_arg_at(expression, 0);
    const Expression integral_var = ast_arg_at(expression, 1);
    const Expression lower = ast_arg_at(expression, 2);
    const Expression upper = ast_arg_at(expression, 3);
    if (expr_equal(integral_var, *ctx.var) || mentions_symbol(integrand, *ctx.var))
      return std::nullopt;
    if (!mentions_symbol(lower, *ctx.var) && !mentions_symbol(upper, *ctx.var)) return number(0);
    const auto dl = diff_child(ctx, lower);
    const auto du = diff_child(ctx, upper);
    if (!dl || !du) return std::nullopt;
    const Expression at_lower = substitute(integrand, integral_var, lower);
    const Expression at_upper = substitute(integrand, integral_var, upper);
    return make_add({make_mul({at_upper, *du}), make_mul({number(-1), at_lower, *dl})});
  }
  if (is_kind(expression.type(), CalculusNodeType::Integral) && ast_arg_count(expression) == 2u) {
    const Expression integrand = ast_arg_at(expression, 0);
    const Expression integral_var = ast_arg_at(expression, 1);
    if (expr_equal(integral_var, *ctx.var)) return integrand;
    if (!mentions_symbol(integrand, *ctx.var)) return number(0);
    return std::nullopt;
  }
  if (!expression.node()->fn_payload_ref().identity.empty()) return diff_abstract_fn(expression, ctx);
  /* zeta_deriv(k, u) é bivariado: d/dx = zeta_deriv(k+1, u)·u′ (ordem sobe,
   * sem rebaixar k=0 — a fábrica já dobra k=0 para zeta). Ordem não-inteira
   * literal é ausência honesta. */
  if (expression.fn_kind() == FnKind::ZetaDeriv && ast_arg_count(expression) == 2) {
    const auto order = ast_arg_at(expression, 0).try_rational();
    if (!order || !order->is_integer() || !order->numerator().fits_long_long() ||
        order->numerator().to_long_long() == LLONG_MAX)
      return std::nullopt;   // k+1 estouraria LLONG_MAX
    const Expression s = ast_arg_at(expression, 1);
    const auto inner = diff_child(ctx, s);
    if (!inner) return std::nullopt;
    return fn_rule_result(expression,
                          mul({make_fn(FnKind::ZetaDeriv,
                                       {number(order->numerator().to_long_long() + 1), s}),
                               *inner}));
  }
  if (ast_arg_count(expression) != 1) return std::nullopt;
  const Expression u = ast_arg_at(expression, 0);
  /* log(|v|): d log|v| = v′/v, sem guarda — a fórmula vale exatamente onde
   * log|v| é definida (v != 0), espelhando a precedência do catálogo de
   * d log(v) = v′/v sem hipóteses. A forma crua sign(v)·v′/|v| dobraria pela
   * identidade sign(v)/|v| = 1/v (regra de simplify); aqui a cadeia Abs é
   * ensinada de uma vez, sem deixar o resultado na forma sign/|·|. A guarda
   * nonzero continua exigida para |v| SOLO (diff_abs) — o Abs sob Log não é
   * um ramo aberto, é a definição real de log|·|. */
  if (expression.fn_kind() == FnKind::Log && u.type() == identity_of(FunctionalNodeType::Fn) &&
      u.fn_kind() == FnKind::Abs && ast_arg_count(u) == 1) {
    const auto inner_v = diff_child(ctx, ast_arg_at(u, 0));
    if (!inner_v) return std::nullopt;
    return fn_rule_result(expression, mul({*inner_v, reciprocal_of(ast_arg_at(u, 0))}));
  }
  const auto inner = diff_child(ctx, u);
  if (!inner) return std::nullopt;
  if (expression.fn_kind() == FnKind::Abs) return diff_abs(u, ctx);   // rota estrutural própria
  const auto spec = internal::fn_spec(expression.fn_kind());
  if (!spec || spec->derivative == internal::DerivShape::None) return std::nullopt;
  return fn_rule_result(expression, catalog_derivative(*spec, u, *inner));
}

/**
 * @details Regra mínima completa da diretriz do dono: d/dx(D(f,x,n)) = D(f,x,n+1) com SOMA DE ORDENS reaproveitando as convenções existentes (total_order/derivative_orders/try_derivative_orders).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Duas formas do nó, decisão POR FORMA (nada inventado):
 * • PAR misto {{v,n},...}: variável EXPLÍCITA no próprio nó — soma estrutural, dispensa
 * hypothesis (d/dx não pode errar o alvo que o nó carrega). Sem par casando com dx a
 * derivação é INDETERMINÁVEL (o átomo é wrt outra variável; independência não se prova)
 * => AUSÊNCIA honesta, nomeada pelo canal differentiate_with_reason.
 * • SÓ-DE-ORDENS {n,...}: a forma não carrega variável (convenção mono-variável da casa).
 * Somar ordem ASSUME dependência — publicada somente sob hypothesis DECLARADA
 * FunctionOf(raiz-cadeia, dx); sem ela é ausência nomeada, nunca palpite.
 * Chains aninhadas D(D(y,{1}),{1}) são COLAPSADAS na forma canônica total_order+1 (mesma
 * convenção de leitura do engine — pins 198/199 esperam 'derivative(y,list(n))') —
 * ordens fracionárias/símbolo/fora-do-intervalo seguem recusadas (irmã de try_derivative_orders).
 */
bool integer_orders_available(const Expression& orders_list) {
  const std::size_t arg_count = ast_arg_count(orders_list);
  for (std::size_t i = 0; i < arg_count; ++i) {
    const Expression element = ast_arg_at(orders_list, i);
    const auto value = element.try_rational();
    if (!value || !value->is_integer()) return false;
    if (!value->numerator().fits_long_long()) return false;
  }
  return true;
}

/**
 * @details Deriva um átomo Derivative somando 1 à ordem correspondente a `dx`, colapsando cadeias só-de-ordens sob FunctionOf declarado.
 * @param expression átomo Derivative.
 * @param ctx contexto com variável e hipóteses.
 * @return Átomo com ordem incrementada, ou nullopt quando a dependência não é provável.
 */
std::optional<Expression> diff_derivative_atom(const Expression& expression, const Ctx& ctx) {
  if (ast_arg_count(expression) != 2 || !is_list(ast_arg_at(expression, 1)))
    return std::nullopt;   // átomos malformados: ilegível
  const Expression inner = ast_arg_at(expression, 0);
  const Expression orders_list = ast_arg_at(expression, 1);

  // Forma PAR mista: soma estrutural na entrada cuja variável é exatamente dx.
  bool pair_form = false;
  bool matched = false;
  std::vector<Expression> elements;
  const std::size_t orders_count = ast_arg_count(orders_list);
  for (std::size_t ei = 0; ei < orders_count; ++ei) {
    const Expression element = ast_arg_at(orders_list, ei);
    if (is_list(element)) {
      pair_form = true;
      if (ast_arg_count(element) != 2) return std::nullopt;
      const auto order = ast_arg_at(element, 1).try_rational();
      if (!order || !order->is_integer() || !order->numerator().fits_long_long())
        return std::nullopt;   // ordem não-inteira: mesma recusa das leitoras existentes
      if (expr_equal(ast_arg_at(element, 0), *ctx.var)) {
        matched = true;
        const Integer bumped = order->numerator() + Integer(1);
        // REVIEW(defect)[LIKELY]: differentiating Derivative[f,{{x,LLONG_MAX}}] wrt x -> bumped.to_long_long() overflows (Integer+1 not re-checked for fits_long_long).
        // Guard bumped.fits_long_long() before converting, mirroring the check on the original order.
        elements.push_back(list({ast_arg_at(element, 0), number(bumped.to_long_long())}));
      } else {
        elements.push_back(element);
      }
    } else {
      elements.push_back(element);   // entrada só-de-ordens dentro de estrutura mista: atravessa
    }
  }
  if (pair_form) {
    if (!matched)
      return std::nullopt;   // derivada wrt OUTRA variável: independência não se prova aqui
    TRACE_STEP("differentiate/derivative_pair", expression,
               rebuild(identity_of(CalculusNodeType::Derivative), {inner, list(elements)}),
               "par explícito: ordem da entrada casada com dx soma +1 (estrutura no nó)");
    return rebuild(identity_of(CalculusNodeType::Derivative), {inner, list(elements)});
  }

  // Forma SÓ-DE-ORDENS: caminhar a CADEIA inteira somando as ordens de CADA nível e colapsar
  // na raiz como soma-total+1 (medição RED: somar só o topo deu list(2) em D(D(y,{1}),{1})
  // onde a matemática dá list(3); mesma convenção de leitura de total_order atravessando níveis)
  // — SOMENTE sob FunctionOf(raiz, dx) declarado; sem hypothesis a dependência é
  // indeterminável (ausência honesta, nomeada no canal differentiate_with_reason).
  long long summed = 0;
  Expression root = expression;
  while (is_derivative(root) && ast_arg_count(root) == 2 && is_list(ast_arg_at(root, 1))) {
    const Expression chain_orders = ast_arg_at(root, 1);
    if (!integer_orders_available(chain_orders)) return std::nullopt;
    const std::size_t chain_count = ast_arg_count(chain_orders);
    for (std::size_t i = 0; i < chain_count; ++i) {
      const auto value = ast_arg_at(chain_orders, i).try_rational();
      summed += value->numerator().to_long_long();   // integralidade verificada acima
    }
    root = ast_arg_at(root, 0);
  }
  if (!ctx.hyp->has_function_of(root, *ctx.var)) {
    TRACE_STEP("differentiate/derivative_chain", expression, Expression(),
               "forma só-de-ordens sem FunctionOf(raiz,dx) declarado: dependencia indeterminavel");
    return std::nullopt;
  }
  const Expression result = derivative_term(root, {summed + 1});
  TRACE_STEP("differentiate/derivative_chain", expression, result,
             "cadeia declarada FunctionOf: colapso canonico soma-dos-niveis+1 (soma de ordens)");
  return result;
}

}  // namespace

std::optional<Expression> diff_core(const Expression& expression, const Expression& variable,
                                    const Assumptions& assumptions) {
  if (expression.is_null() || variable.is_null()) return std::nullopt;
  const Ctx ctx{&variable, &assumptions};
  if (is_any_of(expression.type(), NumericNodeType::Rational, NumericNodeType::Approximate,
                AtomicNodeType::Constant, NumericNodeType::Extended)) {
    return number(0);
  }
  if (is_kind(expression.type(), NumericNodeType::Complex) && ast_arg_count(expression) == 2) {
    // Complex(u, v) tem filhos: derivar componente a componente (nunca 0).
    const auto du = diff_core(ast_arg_at(expression, 0), variable, assumptions);
    const auto dv = diff_core(ast_arg_at(expression, 1), variable, assumptions);
    if (!du || !dv) return std::nullopt;
    if (*du == number(0) && *dv == number(0)) return number(0);  // constante: colapsa (REP01)
    return complex_number(*du, *dv);
  }
  if (is_kind(expression.type(), AtomicNodeType::Symbol)) {
    // [DIFF-OP] declaração-first: símbolo DECLARADO function_of(var) tem dependência PROVADA
    // pelo chamador e deriva a si próprio como nó formal (y' — espelho do que o gate ui já
    // publicava via declaration registry; agora a lib é a dona da regra). SEM hypothesis o
    // default permanece IDÊNTICO byte-a-byte (símbolo livre = constante; goldens!).
    if (expr_equal(expression, variable)) return number(1);
    if (assumptions.has_function_of(expression, variable))
      return derivative_term(expression, {1});
    return number(0);
  }
  if (is_kind(expression.type(), AlgebraicNodeType::RootOf)) return number(0);  // valor atômico (polinômio interno ligado): derivada 0, como Rational/Constant
  if (is_kind(expression.type(), AlgebraicNodeType::Add)) return diff_sum(expression.args(), ctx);
  if (is_kind(expression.type(), AlgebraicNodeType::Mul)) return diff_product(expression.args(), ctx);
  if (is_kind(expression.type(), AlgebraicNodeType::Pow)) {
    if (ast_arg_count(expression) != 2) return std::nullopt;
    return diff_power(ast_arg_at(expression, 0), ast_arg_at(expression, 1), ctx);
  }
  if (is_any_of(expression.type(), FunctionalNodeType::Fn, CalculusNodeType::Integral)) {
    return diff_fn(expression, ctx);
  }
  if (is_kind(expression.type(), CalculusNodeType::Derivative)) {
    // [DIFF-OP] antes caía no default (ausência silenciosa em TODAS as formas — medição do
    // dono: differentiate(der(y,1),x)=NULL). Agora é operação estrutural de primeira classe.
    return diff_derivative_atom(expression, ctx);
  }
  return std::nullopt;   // Lambda/Apply/Hold/Piecewise/...: ausencia honesta
}

// --- [ONDA-1/LIB item1] classificador PRIVADO do motivo do bloqueio ----------------------
// Espelho DIAGNOSTICO do dispatch acima (mesmas decisãoes POR FORMA — nenhuma segunda verdade
// aritmética): em pré-ordem, o primeiro nó que bloqueia a derivação nomeia a causa. As folds de
// |u| REUSAM os helpers já existentes (rational_slope_mul_of) — mesma régua do diff_abs.
namespace {

/**
 * @details Indica se a derivada de |u| pode ser dobrada sob as hipóteses dadas (mesma régua de abs_derivable do diff_abs).
 * @param u argumento do valor absoluto.
 * @param var variável de derivação.
 * @param hyp hipóteses declaradas.
 * @return True somente quando uma hipótese fixa o ramo de |u|.
 */
bool abs_fold_available(const Expression& u, const Expression& var, const Assumptions& hyp) {
  return abs_derivable(u, var, hyp);
}

/**
 * @details Classifica em pré-ordem o primeiro nó que bloqueia a derivação, distinguindo família fora das regras de falta de hipótese de sinal.
 * @param expression nó examinado.
 * @param variable variável de derivação.
 * @param assumptions hipóteses declaradas.
 * @return Causa tipada do bloqueio, ou Unknown quando nada estrutural é atribuível.
 */
ComponentBlockCause classify_node(const Expression& expression, const Expression& variable,
                                  const Assumptions& assumptions) {
  if (expression.is_null() || variable.is_null()) return ComponentBlockCause::Unknown;
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn: {
          // Função ABSTRATA: aridade ≠ 1 não tem forma derivada DEC-D=D1 — mesmo sitio semântico
          // de "fora das regras" para fins de diagnóstico.
          if (!expression.node()->fn_payload_ref().identity.empty())
            return ast_arg_count(expression) == 1 ? ComponentBlockCause::Unknown
                                                  : ComponentBlockCause::OutsideDerivationRules;
          if (ast_arg_count(expression) != 1) return ComponentBlockCause::OutsideDerivationRules;
          if (expression.fn_kind() == FnKind::Abs) {
            if (!abs_fold_available(ast_arg_at(expression, 0), variable, assumptions))
              return ComponentBlockCause::SignHypothesisUndeclared;   // falta nonzero/positive
            // fold existe: desce aos filhos (abaixo)
          } else {
            const auto spec = internal::fn_spec(expression.fn_kind());
            if (!spec || spec->derivative == internal::DerivShape::None)
              return ComponentBlockCause::OutsideDerivationRules;       // família sem regra no catálogo
            // regra existe: desce aos filhos (abaixo)
          }
          break;
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expression.type().subtype)) {
        case CalculusNodeType::Derivative:
          // Átomos Derivative têm canal DEDEDICADO ('derivative_chain_undetermined' via
          // differentiate_with_reason) — quando chegam aqui sem reason, nada estrutural adicional
          // a atribuir: Unknown mantém o contrato kind-only INTACTO.
          return ComponentBlockCause::Unknown;
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expression.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expression.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expression.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expression.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  // Demais formas (e Fn com regra/fold): desce aos filhos.
  const std::size_t arg_count = ast_arg_count(expression);
  for (std::size_t i = 0; i < arg_count; ++i) {
    const ComponentBlockCause cause =
        classify_node(ast_arg_at(expression, i), variable, assumptions);
    if (cause != ComponentBlockCause::Unknown) return cause;
  }
  return ComponentBlockCause::Unknown;
}

}  // namespace

ComponentBlockCause classify_component_block(const Expression& expression,
                                             const Expression& variable) {
  return classify_node(expression, variable, Assumptions{});
}

}  // namespace symmath
