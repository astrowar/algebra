// Expressoes racionais sobre a camada canonica compartilhada (internal/poly_canon via
// algebra_detail): Together junta frações num denominador comum; Cancel reduz por gcd;
// Apart decompoe em fracoes parciais SIMPLES (polo simples, fator linear ESTRUTURAL do
// denominador original — limites documentados no relatorio); cancel_with_domain e
// domain_restrictions preservam o dominio ORIGINAL junto da forma nova; rational_equivalent
// [DEC-01(B)] prova igualdade como funcao racional sobre o motor canonico e publica o dominio.
#include "symmath/algebra/rational.hpp"

#include <algorithm>

#include "internal/ast_args.hpp"
#include "algebra/expand_factor_detail.hpp"
#include "algebra/simplify_detail.hpp"
#include "internal/poly_canon.hpp"   // [ONDA-1/L item2] canon_* (dono único da aritmética canônica)
#include "internal/small_sort.hpp"

namespace symmath {

namespace {

using algebra_detail::AtomMap;
using algebra_detail::LinearForm;
using algebra_detail::RatFn;
using algebra_detail::as_linear;
using algebra_detail::collect_atoms;
using algebra_detail::collect_denominators;
using algebra_detail::linear_root;
using algebra_detail::poly_mentions;
using algebra_detail::poly_degree_in;
using algebra_detail::poly_eval_at;
using algebra_detail::poly_univariate_in;
using algebra_detail::rf_from_expr;
using algebra_detail::rf_reduce;
using algebra_detail::rf_to_expr;
using algebra_detail::Tagged;
namespace ef = symmath::ef;

constexpr std::size_t kWorkBudget = 4096;
constexpr long long kMaxPoleCount = 8;   // trava anti-souffle na decomposicao

struct RationalContext {
  RatFn fn;
  AtomMap atoms;
};

/**
 * @details Converte uma expressão em razão de polinômios canônicos com o registro de átomos.
 * @param expression Expressão convertida.
 * @return RationalContext com a razão e os átomos quando a conversão é possível; nullopt fora do domínio racionalizável.
 */
std::optional<RationalContext> rational_form(const Expression& expression) {
  CanonBudget budget{kWorkBudget};
  const auto fn = rf_from_expr(expression, Assumptions(), budget);
  if (!fn) return std::nullopt;
  CanonBudget atom_budget{kWorkBudget};
  auto atoms = collect_atoms(expression, atom_budget);
  // Constantes/racionais puros não têm átomos: mapa vazio é suficiente (antes só o
  // zero passava; cancel(1)/cancel(2) recusavam not_rationalizable — medido pelo
  // mutation_probe). Verificado por inspeção: todo monômio é o monômio vazio.
  if (!atoms) {
    bool atom_free = true;
    for (const auto& [mono, coeff] : fn->num)
      if (!mono.empty()) atom_free = false;
    for (const auto& [mono, coeff] : fn->den)
      if (!mono.empty()) atom_free = false;
    if (atom_free) return RationalContext{*fn, AtomMap{}};
    return std::nullopt;
  }
  return RationalContext{*fn, *atoms};
}

/**
 * @details Constrói a hipótese de não nulo para um sujeito.
 * @param subject Expressão declarada não nula.
 * @return Assumption de predicado Nonzero sobre o sujeito.
 */
Assumption nonzero_of(const Expression& subject) {
  Assumption item;
  item.kind = PredicateKind::Nonzero;
  item.subject = subject;
  return item;
}

/**
 * @details Testa se uma condição Nonzero sobre o sujeito já está entre as condições dadas.
 * @param conditions Condições já registradas.
 * @param subject Sujeito pesquisado.
 * @return true quando existe condição Nonzero igual ao sujeito.
 */
bool already_condioned(Assumptions& conditions, const Expression& subject) {
  for (const Assumption& item : conditions.items())
    if (item.kind == PredicateKind::Nonzero && expr_equal(item.subject, subject)) return true;
  return false;
}

/**
 * @details Registra as condições Nonzero dos denominadores de uma expressão em Assumptions.
 * @param conditions Condições atualizadas.
 * @param expression Expressão inspecionada.
 * @return Nenhum valor; denominadores já condicionados são ignorados.
 */
void note_denominator_conditions(Assumptions& conditions, const Expression& expression) {
  std::vector<Expression> denominators;
  collect_denominators(expression, denominators);
  for (const Expression& denominator : denominators)
    if (!already_condioned(conditions, denominator))
      conditions = conditions.with(nonzero_of(denominator));
}

// --- Restricoes de dominio --------------------------------------------------------

/**
 * @details Lista os átomos distintos de um polinômio canônico em ordem léxica de chave.
 * @param poly Polinômio consultado.
 * @return AtomIds únicos ordenados por atom_key_less.
 */
std::vector<AtomId> canon_keys(const CanonPoly& poly) { return sorted_atom_keys(poly); }

/**
 * @details Constrói a restrição de domínio de um denominador.
 * @param denominator Denominador consultado.
 * @return Restrição x != r para denominador linear univariado; denom != 0 caso contrário.
 */
Expression restriction_for(const Expression& denominator) {
  CanonBudget budget{kWorkBudget};
  const auto poly = canon_polynomial(denominator, Assumptions(), budget);
  CanonBudget atom_budget{kWorkBudget};
  const auto atoms = collect_atoms(denominator, atom_budget);
  const Expression generic = cond_not_equal(denominator, number(0));
  if (!poly || !atoms) return generic;
  const std::vector<AtomId> keys = canon_keys(*poly);
  if (keys.size() != 1) return generic;
  // [A.9/L-STRINGS P1] CanonAtoms keyed por AtomId: lookup direto da Expression da variável.
  const auto found = atoms->find(keys.front());
  if (found == atoms->end()) return generic;
  const auto linear = as_linear(*poly, keys.front(), found->second);
  if (!linear) return generic;
  return cond_not_equal(found->second, canon_rat_expr(linear_root(*linear)));
}

// --- Apart: fatoracao Estrutural do denominador ORIGINAL ------------------------------

struct DenominatorShape {
  std::vector<Expression> factors;   // cada fator é um binômio linear estrutural
  std::vector<LinearForm> forms;     // forma canonica correspondente (slope != 0)
};


/**
 * @details Obtém o único símbolo de um registro de átomos.
 * @param atoms Registro de átomos.
 * @return AtomId quando há exatamente um símbolo distinto; nullopt caso contrário.
 */
std::optional<AtomId> sole_symbol_id(const AtomMap& atoms) {
  std::optional<AtomId> found;
  for (const auto& [key, expr] : atoms) {
    if (expr.type() != identity_of(AtomicNodeType::Symbol)) continue;
    if (found && *found != key) return std::nullopt;   // multiplas variaveis: ambiguo
    found = key;   // [A.9/L-STRINGS P1] chave do registro já é o AtomId
  }
  return found;
}

/**
 * @details Analisa a forma de denominador como produto de fatores lineares na variável.
 * @param denominator Denominador achatado.
 * @param var Átomo da variável.
 * @param atoms Registro de átomos.
 * @return DenominatorShape com formas lineares; nullopt quando um fator não é linear.
 */
std::optional<DenominatorShape> linear_mul_shape(const Expression& denominator,
                                             AtomId var, const AtomMap& atoms) {
  std::vector<Expression> raw;
  canon_flatten(denominator, identity_of(AlgebraicNodeType::Mul), raw);
  if (raw.empty()) return std::nullopt;
  DenominatorShape shape;
  CanonBudget budget{kWorkBudget};
  for (const Expression& factor : raw) {
    const auto canonical = canon_polynomial(factor, Assumptions(), budget);
    if (!canonical) return std::nullopt;
    // [A.9/L-STRINGS P1] Registro keyed por AtomId: lookup direto da Expression da variável.
    const auto variable = atoms.find(var);
    if (variable == atoms.end()) return std::nullopt;
    const auto form = as_linear(*canonical, var, variable->second);
    if (!form) return std::nullopt;                 // fator nao-linear ou constante pura
    shape.factors.push_back(factor);
    shape.forms.push_back(*form);
  }
  return shape;
}

/**
 * @details Decompõe um denominador polinômio em polos simples lineares por fatoração sobre Q.
 * @param denominator Polinômio do denominador.
 * @param var Átomo da variável.
 * @param atoms Registro de átomos.
 * @param variable Expressão da variável.
 * @return DenominatorShape com polos simples; nullopt para polos repetidos ou fatores não lineares.
 */
std::optional<DenominatorShape> rational_linear_shape(const CanonPoly& denominator,
                                                      AtomId var,
                                                      const AtomMap& atoms,
                                                      const Expression& variable) {
  CanonBudget budget{ef::kDefaultBudget};
  const auto factored = ef::factorize(denominator, budget);
  if (!factored || factored->pieces.empty() || factored->content.is_zero()) return std::nullopt;
  DenominatorShape shape;
  bool content_dobrado = false;
  for (const ef::FactorPiece& piece : factored->pieces) {
    if (piece.exponent != 1) return std::nullopt;             // polo multiplo: fora da dobra
    CanonPoly factor_poly = piece.poly;
    auto factor = ef::rebuild(factor_poly, atoms);
    if (!content_dobrado && !factored->content.is_one()) {
      factor_poly = ef::scale_poly(factor_poly, factored->content);
      factor = ef::rebuild(factor_poly, atoms);
    }
    content_dobrado = true;
    const auto form = as_linear(factor_poly, var, variable);   // exige slope != 0 em `var`
    if (!form || !factor) return std::nullopt;
    shape.factors.push_back(*factor);
    shape.forms.push_back(*form);
  }
  return shape;
}

/**
 * @details Analisa a forma de denominador preferindo a forma estrutural e tentando fatoração sobre Q.
 * @param base Base estrutural do denominador.
 * @param denominator Polinômio do denominador.
 * @param var Átomo da variável.
 * @param atoms Registro de átomos.
 * @return DenominatorShape quando um dos caminhos reconhece os fatores lineares; nullopt caso contrário.
 */
std::optional<DenominatorShape> denominator_shape(const Expression& base,
                                                  const CanonPoly& denominator,
                                                  AtomId var, const AtomMap& atoms) {
  if (const auto structural = linear_mul_shape(base, var, atoms)) return structural;
  // [A.9/L-STRINGS P1] Registro keyed por AtomId: lookup direto da Expression da variável.
  const auto variable = atoms.find(var);
  if (variable == atoms.end()) return std::nullopt;
  return rational_linear_shape(denominator, var, atoms, variable->second);
}

/**
 * @details Testa se todos os polos de uma forma de denominador têm raízes distintas.
 * @param shape Forma do denominador com as formas lineares dos fatores.
 * @return true somente quando há ao menos um polo e nenhuma raiz se repete.
 */
bool poles_are_distinct(const DenominatorShape& shape) {
  if (shape.forms.empty()) return false;
  for (std::size_t i = 0; i < shape.forms.size(); ++i)
    for (std::size_t j = i + 1; j < shape.forms.size(); ++j)
      if (linear_root(shape.forms[i]) == linear_root(shape.forms[j])) return false;
  return true;
}

/**
 * @details Avalia uma forma linear em um ponto racional.
 * @param form Forma linear c*v + d.
 * @param point Valor racional de v.
 * @return Valor slope*point + intercept.
 */
Rational linear_value(const LinearForm& form, const Rational& point) {
  return canon_rat_add(canon_rat_mul(form.slope, point), form.intercept);
}

/**
 * @details Calcula o resíduo de um polo por cobertura.
 * @param numerator Numerador polinômio canônico.
 * @param shape Forma do denominador.
 * @param index Índice do polo.
 * @param var Átomo da variável.
 * @param budget Orçamento consumido.
 * @return Resíduo exato N(raiz)/prod L_j(raiz); nullopt quando a avaliação ou o produto falha.
 */
std::optional<Rational> cover_up_residue(const CanonPoly& numerator, const DenominatorShape& shape,
                                         std::size_t index, AtomId var,
                                         CanonBudget& budget) {
  const Rational at_root = linear_root(shape.forms[index]);
  const auto evaluated = poly_eval_at(numerator, var, at_root, budget);
  if (!evaluated) return std::nullopt;
  Rational product(1);
  for (std::size_t j = 0; j < shape.forms.size(); ++j) {
    if (j == index) continue;
    product = canon_rat_mul(product, linear_value(shape.forms[j], at_root));
  }
  if (product.is_zero()) return std::nullopt;
  return canon_rat_div(*evaluated, product);
}

/**
 * @details Monta o termo de fração parcial de um resíduo sobre um fator linear.
 * @param residue Resíduo racional.
 * @param factor Fator linear do polo.
 * @return Polo unitário quando resíduo é 1; caso contrário, resíduo vezes o inverso do fator.
 */
std::optional<Expression> term_from_residue(const Rational& residue, const Expression& factor) {
  const Expression pole = make_pow(factor, number(-1));
  if (residue.is_one()) return pole;
  return make_mul({canon_rat_expr(residue), pole});
}

/**
 * @details Decompõe um numerador polinômio em frações parciais sobre a forma de denominador dada.
 * @param numerator Numerador polinômio canônico.
 * @param shape Forma do denominador com fatores lineares.
 * @param var Átomo da variável.
 * @return Soma das frações parciais com resíduos não nulos; nullopt quando nenhum termo é produzido ou um resíduo falha.
 */
std::optional<Expression> partial_fractions(const CanonPoly& numerator,
                                            const DenominatorShape& shape,
                                            AtomId var) {
  CanonBudget budget{kWorkBudget};
  std::vector<Expression> terms;
  for (std::size_t i = 0; i < shape.factors.size(); ++i) {
    const auto residue = cover_up_residue(numerator, shape, i, var, budget);
    // REVIEW(defect)[LIKELY]: partial_fractions: a cover_up_residue failure (nullopt, e.g. budget/eval) silently skips the term and publishes a partial sum; expected abort with nullopt (only a zero residue may be skipped).
    if (!residue || residue->is_zero()) continue;
    const auto term = term_from_residue(*residue, shape.factors[i]);
    if (!term) return std::nullopt;
    terms.push_back(*term);
  }
  if (terms.empty()) return std::nullopt;
  if (terms.size() == 1) return terms.front();
  return make_add(terms);
}

/**
 * @details Encontra a base estrutural cujo canon casa com o denominador da razão.
 * @param expression Expressão inspecionada.
 * @param denominator Polinômio do denominador.
 * @return Base estrutural encontrada; nullopt quando nenhuma base casa.
 */
std::optional<Expression> matching_base(const Expression& expression, const CanonPoly& denominator) {
  std::vector<Expression> denominators;
  collect_denominators(expression, denominators);
  CanonBudget budget{kWorkBudget};
  for (const Expression& base : denominators) {
    const auto canonical = canon_polynomial(base, Assumptions(), budget);
    if (canonical && *canonical == denominator) return base;
  }
  return std::nullopt;
}

// [DES12-F]/[DEC-12] Parte própria com o QUOCIENTE registrado: o contrato DEC-12 exige
// publicar a decomposição COMPLETA Q(x)+Σ Kᵢ/(x−rᵢ). quotient nullopt <=> Q==0.
struct ProperPart {
  std::optional<CanonPoly> quotient;
  CanonPoly remainder;   // vazio <=> divisão exata (resto zero)
};

/**
 * @details Separa a parte própria de uma fração polinômio pelo quociente e o resto da divisão.
 * @param num Numerador polinômio canônico.
 * @param den Denominador polinômio canônico.
 * @param var Átomo da variável.
 * @param degree Grau do denominador.
 * @param why Destino opcional do motivo de falha.
 * @return ProperPart com quociente e resto; nullopt quando a divisão falha, registrando o motivo.
 */
std::optional<ProperPart> proper_part(const CanonPoly& num, const CanonPoly& den,
                                     AtomId var, long long degree,
                                     FailureDetail* why) {
  if (poly_degree_in(num, var) < degree) return ProperPart{std::nullopt, num};
  CanonBudget budget{kWorkBudget};
  const auto step = canon_poly_div(num, den, budget);
  if (!step) {
    *why = FailureDetail::PolyDivisionFailed;
    return std::nullopt;
  }
  ProperPart part;
  if (!canon_is_zero(step->first)) part.quotient = step->first;
  part.remainder = step->second;
  return part;
}

/**
 * @details Monta a decomposição completa de frações parciais com quociente.
 * @param part Parte própria com quociente opcional.
 * @param shape Forma do denominador.
 * @param var Átomo da variável.
 * @param atoms Registro de átomos.
 * @return Quociente mais frações parciais; nullopt quando não há peças.
 */
std::optional<Expression> assemble_decomposition(const ProperPart& part,
                                                const DenominatorShape& shape,
                                                AtomId var, const AtomMap& atoms) {
  std::vector<Expression> pieces;
  if (part.quotient) {
    CanonPoly one;
    one.emplace(MonoKey{}, Rational(1));
    const auto quotient_expr = rf_to_expr(RatFn{*part.quotient, one}, atoms);
    if (!quotient_expr) return std::nullopt;
    pieces.push_back(*quotient_expr);
  }
  const auto fractions = partial_fractions(part.remainder, shape, var);
  if (fractions) pieces.push_back(*fractions);
  if (pieces.empty()) return std::nullopt;
  if (pieces.size() == 1) return pieces.front();
  return make_add(pieces);
}

/**
 * @details Decompõe em frações parciais rotulando o motivo de ausência.
 * @param expression Expressão decomposta.
 * @param forced_key Chave de variável forçada opcional.
 * @return Tagged com a decomposição em sucesso ou entrada preservada com motivo nomeado.
 */
Tagged apart_tagged(const Expression& expression, const std::optional<std::string>& forced_key) {
  const auto context = rational_form(expression);
  if (!context) return Tagged{expression, FailureDetail::NotRationalizable};
  const std::optional<AtomId> var =
      forced_key ? std::optional<AtomId>(atom_intern(*forced_key)) : sole_symbol_id(context->atoms);
  if (!var) return Tagged{expression, FailureDetail::NoUniqueSymbol};
  // [POLÍTICA-STRINGS] conversão texto→ID UMA vez na borda deste subsistema; daqui em diante
  // transporta-se AtomId (o registro CanonAtoms é keyed por AtomId, A.9/L-STRINGS P1).
  if (!poly_mentions(context->fn.den, *var))
    return Tagged{expression, FailureDetail::VariableAbsentFromDenominator};
  if (!poly_univariate_in(context->fn.num, *var))
    return Tagged{expression, FailureDetail::NumeratorNotUnivariate};   // residuos exigem polo numerico
  const auto base = matching_base(expression, context->fn.den);
  if (!base) return Tagged{expression, FailureDetail::DenominatorBaseNotMatched};
  const auto shape = denominator_shape(*base, context->fn.den, *var, context->atoms);
  if (!shape) return Tagged{expression, FailureDetail::PoleShapeUnsupported};
  if (!poles_are_distinct(*shape)) return Tagged{expression, FailureDetail::PolesNotDistinct};
  const long long degree = poly_degree_in(context->fn.den, *var);
  if (degree <= 0 || degree > static_cast<long long>(kMaxPoleCount))
    return Tagged{expression, FailureDetail::DegreeOutOfRange};
  FailureDetail division_failure = FailureDetail::None;
  const auto proper = proper_part(context->fn.num, context->fn.den, *var, degree, &division_failure);
  if (!proper) return Tagged{expression, division_failure};
  const auto decomp = assemble_decomposition(*proper, *shape, *var, context->atoms);
  return decomp ? Tagged{*decomp} : Tagged{expression, FailureDetail::PartialFractionsFailed};
}

/**
 * @details Coloca sobre denominador comum rotulando o motivo de ausência.
 * @param expression Expressão colocada sobre denominador comum.
 * @return Tagged com a forma em sucesso ou entrada preservada com motivo nomeado.
 */
Tagged together_tagged(const Expression& expression) {
  const auto context = rational_form(expression);
  if (!context) return Tagged{expression, FailureDetail::NotRationalizable};
  const auto result = rf_to_expr(context->fn, context->atoms);
  return result ? Tagged{*result} : Tagged{expression, FailureDetail::RebuildFailed};
}

// [C-F20 FU] Termo fracionário: Pow de expoente racional negativo, ou Mul
// com algum fator Pow de expoente racional negativo (1/x, 2/(x+1), ...).
bool fu_term_is_fractional(const Expression& term) {
  if (term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2) {
    const auto exponent = ast_arg_at(term, 1).try_rational();
    return exponent && exponent->sign() < 0;
  }
  if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
    for (std::size_t i = 0; i < ast_arg_count(term); ++i) {
      const Expression& factor = ast_arg_at(term, i);
      if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
        const auto exponent = ast_arg_at(factor, 1).try_rational();
        if (exponent && exponent->sign() < 0) return true;
      }
    }
  }
  return false;
}

// [C-F20 FU] Forma de fração única: Pow de expoente negativo, ou Mul com
// exatamente um fator Pow de expoente negativo (o denominador).
bool fu_is_single_fraction(const Expression& form) {
  if (form.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(form) == 2) {
    const auto exponent = ast_arg_at(form, 1).try_rational();
    return exponent && exponent->sign() < 0;
  }
  if (form.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::size_t negative_factors = 0;
    std::vector<Expression> factors;
    canon_flatten(form, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
        const auto exponent = ast_arg_at(factor, 1).try_rational();
        if (exponent && exponent->sign() < 0) ++negative_factors;
      }
    }
    return negative_factors == 1;
  }
  return false;
}

Expression fu_tagged_expr(const Expression& expression) {
  if (expression.is_null() || expression.type() != identity_of(AlgebraicNodeType::Add))
    return expression;
  std::vector<Expression> terms;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Add), terms);
  if (terms.size() < 2) return expression;
  std::size_t fractional = 0;
  for (const Expression& term : terms)
    if (fu_term_is_fractional(term)) ++fractional;
  if (fractional < 2) return expression;
  const Tagged joined = together_tagged(expression);
  if (joined.reason != FailureDetail::None || joined.expr == expression) return expression;
  return fu_is_single_fraction(joined.expr) ? joined.expr : expression;
}

/**
 * @details Cancela fatores comuns de uma expressão racional rotulando o motivo de ausência.
 * @param expression Expressão a cancelar.
 * @return Tagged com a forma cancelada em sucesso, ou com a entrada preservada e o motivo nomeado da recusa.
 */
Tagged cancel_tagged(const Expression& expression) {
  const auto context = rational_form(expression);
  if (!context) return Tagged{expression, FailureDetail::NotRationalizable};
  CanonBudget budget{kWorkBudget};
  const auto reduced = rf_reduce(context->fn, budget);
  if (!reduced) return Tagged{expression, FailureDetail::ReduceFailed};
  const auto result = rf_to_expr(*reduced, context->atoms);
  return result ? Tagged{*result} : Tagged{expression, FailureDetail::RebuildFailed};
}

/**
 * @details Adapta um resultado rotulado ao canal público FrontierReport.
 * @param tagged Resultado rotulado.
 * @return FrontierReport de sucesso quando sem motivo; InvalidArgument com o motivo caso contrário.
 */
FrontierReport frontier_of(const Tagged& tagged) {
  if (tagged.reason == FailureDetail::None) return FrontierReport{tagged.expr, FailureKind::None, FailureDetail::None};
  return FrontierReport{tagged.expr, FailureKind::InvalidArgument, tagged.reason};
}

}  // namespace

/**
 * @details Coloca uma soma de frações sobre denominador comum único.
 * @param expression Expressão colocada sobre denominador comum.
 * @return Forma sobre denominador comum via together_tagged.
 */
Expression together(const Expression& expression) {
  return together_tagged(expression).expr;
}

Expression fu(const Expression& expression) { return fu_tagged_expr(expression); }

GuardedExpression fu_with_domain(const Expression& expression) {
  if (expression.is_null()) return GuardedExpression{};
  const Expression result = fu(expression);
  if (result == expression) return GuardedExpression{result, Assumptions{}};
  Assumptions conditions;
  note_denominator_conditions(conditions, expression);   // denominadores ORIGINAIS
  note_denominator_conditions(conditions, result);       // denominadores remanescentes
  const SimplifiedConditions simplified = simplify_conditions(conditions);
  if (!simplified.unsatisfiable) conditions = simplified.conditions;
  return GuardedExpression{result, conditions};
}

/**
 * @details Decompõe uma expressão racional em frações parciais.
 * @param expression Expressão decomposta.
 * @return Decomposição via apart_tagged sem variável forçada.
 */
Expression apart(const Expression& expression) {
  return apart_tagged(expression, std::nullopt).expr;
}

/**
 * @details Decompõe uma expressão racional em frações parciais na variável indicada.
 * @param expression Expressão decomposta.
 * @param variable Variável da decomposição.
 * @return Decomposição via apart_tagged com a chave da variável.
 */
Expression apart(const Expression& expression, const Expression& variable) {
  CanonBudget budget{kWorkBudget};
  const auto key = canon_atom_key(variable, budget);
  return apart_tagged(expression, key).expr;
}

/**
 * @details Cancela fatores comuns entre numerador e denominador.
 * @param expression Expressão cancelada.
 * @return Forma cancelada via cancel_tagged.
 */
Expression cancel(const Expression& expression) {
  return cancel_tagged(expression).expr;
}

/**
 * @details Cancela fatores comuns registrando Nonzero dos denominadores.
 * @param expression Expressão cancelada.
 * @return GuardedExpression com a forma cancelada e as restrições de domínio.
 */
GuardedExpression cancel_with_domain(const Expression& expression) {
  GuardedExpression guarded{cancel(expression), Assumptions()};
  std::vector<Expression> denominators;
  collect_denominators(expression, denominators);
  for (const Expression& denominator : denominators)
    if (!already_condioned(guarded.conditions, denominator))
      guarded.conditions = guarded.conditions.with(nonzero_of(denominator));
  // [PRED-SIMPL] Publicação simplificada (unsatisfiable preserva o original).
  const SimplifiedConditions simplified = simplify_conditions(guarded.conditions);
  if (!simplified.unsatisfiable) guarded.conditions = simplified.conditions;
  return guarded;
}

/**
 * @details Lista as restrições de domínio explícitas de uma expressão.
 * @param original Expressão inspecionada.
 * @return DomainRestrictions únicas para denominadores sintáticos.
 */
std::vector<DomainRestriction> domain_restrictions(const Expression& original) {
  std::vector<Expression> denominators;
  collect_denominators(original, denominators);
  std::vector<DomainRestriction> restrictions;
  for (const Expression& denominator : denominators) {
    const Expression condition = restriction_for(denominator);
    bool duplicate = false;
    for (const DomainRestriction& existing : restrictions)
      if (expr_equal(existing.condition, condition)) duplicate = true;
    if (!duplicate) restrictions.push_back(DomainRestriction{condition});
  }
  return restrictions;
}

/**
 * @details Prova igualdade como função racional no domínio comum publicado.
 * @param lhs Lado esquerdo.
 * @param rhs Lado direito.
 * @param premises Premissas dadas.
 * @return GuardedExpression com lhs e condições Nonzero dos denominadores; nullopt sem prova.
 */
std::optional<GuardedExpression> rational_equivalent(const Expression& lhs, const Expression& rhs,
                                                     const Assumptions& premises) {
  if (lhs.is_null() || rhs.is_null()) return std::nullopt;   // malformado: ausencia honesta
  CanonBudget budget{kWorkBudget};
  if (!canon_rat_functions_equal(lhs, rhs, premises, budget)) return std::nullopt;
  GuardedExpression guarded{lhs, premises};
  note_denominator_conditions(guarded.conditions, lhs);
  note_denominator_conditions(guarded.conditions, rhs);
  return guarded;
}

/**
 * @details Relata a colocação sobre denominador comum com canal estruturado de recusa.
 * @param expression Expressão colocada sobre denominador comum.
 * @return FrontierReport com o mesmo resultado da API pura em sucesso ou motivo nomeado em recusa.
 */
FrontierReport together_report(const Expression& expression) {
  return frontier_of(together_tagged(expression));
}

/**
 * @details Relata a decomposição em frações parciais com canal estruturado de recusa.
 * @param expression Expressão decomposta.
 * @return FrontierReport com o mesmo resultado da API pura em sucesso ou motivo nomeado em recusa.
 */
FrontierReport apart_report(const Expression& expression) {
  return frontier_of(apart_tagged(expression, std::nullopt));
}

/**
 * @details Relata a decomposição em frações parciais na variável indicada com canal estruturado de recusa.
 * @param expression Expressão decomposta.
 * @param variable Variável da decomposição.
 * @return FrontierReport com o mesmo resultado da API pura em sucesso ou motivo nomeado em recusa.
 */
FrontierReport apart_report(const Expression& expression, const Expression& variable) {
  CanonBudget budget{kWorkBudget};
  const auto key = canon_atom_key(variable, budget);
  return frontier_of(apart_tagged(expression, key));
}

/**
 * @details Relata o cancelamento com canal estruturado de recusa.
 * @param expression Expressão cancelada.
 * @return FrontierReport com o mesmo resultado da API pura em sucesso ou motivo nomeado em recusa.
 */
FrontierReport cancel_report(const Expression& expression) {
  return frontier_of(cancel_tagged(expression));
}

// --- [ONDA-1/LIB item2] rational_reduce/report — redução racional canônica compacta --------
// Ver o bloco de decisão em include/symmath/algebra/rational.hpp (motivação medida Ex 6.7,
// opção (b) com certificado embutido). Peças: internal/poly_canon é a ÚNICA verdade
// (canon_polynomial/canon_poly_mul/add/render + canon_rat_functions_equal como portão);
// nada aqui redistribui produtos nem reescreve aritmética.

}  // namespace symmath
