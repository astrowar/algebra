// Expressoes racionais sobre a camada canonica compartilhada (internal/poly_canon via
// algebra_detail): Together junta frações num denominador comum; Cancel reduz por gcd;
// Apart decompoe em fracoes parciais SIMPLES (polo simples, fator linear ESTRUTURAL do
// denominador original — limites documentados no relatorio); cancel_with_domain e
// domain_restrictions preservam o dominio ORIGINAL junto da forma nova; rational_equivalent
// [DEC-01(B)] prova igualdade como funcao racional sobre o motor canonico e publica o dominio.
#include "symmath/algebra/rational.hpp"

#include <algorithm>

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

std::optional<RationalContext> rational_form(const Expression& expression) {
  CanonBudget budget{kWorkBudget};
  const auto fn = rf_from_expr(expression, Assumptions(), budget);
  if (!fn) return std::nullopt;
  CanonBudget atom_budget{kWorkBudget};
  auto atoms = collect_atoms(expression, atom_budget);
  // Constantes/racionais puros não têm átomos: mapa vazio é suficiente.
  if (!atoms && canon_is_zero(fn->num)) return RationalContext{*fn, AtomMap{}};
  if (!atoms) return std::nullopt;
  return RationalContext{*fn, *atoms};
}

Assumption nonzero_of(const Expression& subject) {
  Assumption item;
  item.kind = PredicateKind::Nonzero;
  item.subject = subject;
  return item;
}

bool already_condioned(Assumptions& conditions, const Expression& subject) {
  for (const Assumption& item : conditions.items())
    if (item.kind == PredicateKind::Nonzero && expr_equal(item.subject, subject)) return true;
  return false;
}

// [DEC-01(B)] Registra as restricoes de dominio comuns aos dois lados da equivalencia:
// todo denominador sintetico encontrado na arvore vira Nonzero(denominador).
void note_denominator_conditions(Assumptions& conditions, const Expression& expression) {
  std::vector<Expression> denominators;
  collect_denominators(expression, denominators);
  for (const Expression& denominator : denominators)
    if (!already_condioned(conditions, denominator))
      conditions = conditions.with(nonzero_of(denominator));
}

// --- Restricoes de dominio --------------------------------------------------------

// [POLÍTICA-STRINGS docs/politica_strings.md] átomos por ID em ordem léxica histórica
// (atom_key_less ≡ < das strings: mesma determinação de antes, sem texto transitório).
std::vector<AtomId> canon_keys(const CanonPoly& poly) {
  std::vector<AtomId> keys;
  for (const auto& [mono, coeff] : poly)
    for (const auto& [key, exp] : mono) keys.push_back(key);
  internal::small_sort(keys.begin(), keys.end(),
                       [](AtomId left, AtomId right) { return atom_key_less(left, right); });
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  return keys;
}

// Zero de denominador linear univariado vira raiz explicita (x != r); qualquer outro
// denominador vira a restricao generica honesta (b != 0).
Expression restriction_for(const Expression& denominator) {
  CanonBudget budget{kWorkBudget};
  const auto poly = canon_polynomial(denominator, Assumptions(), budget);
  CanonBudget atom_budget{kWorkBudget};
  const auto atoms = collect_atoms(denominator, atom_budget);
  const Expression generic = cond_not_equal(denominator, number(0));
  if (!poly || !atoms) return generic;
  const std::vector<AtomId> keys = canon_keys(*poly);
  if (keys.size() != 1) return generic;
  // Registro DONO é text-keyed por design (CanonAtoms): esta é a ÚNICA conversão id→texto do
  // caminho — lookup da Expression donda da variável no registry central.
  const auto found = atoms->find(atom_key_text(keys.front()));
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


// [POLÍTICA-STRINGS] o registro DONO (CanonAtoms) é text-keyed por design; a iteração resolve
// a identidade e devolve seu AtomId internado — texto não sai daqui como chave transitória.
std::optional<AtomId> sole_symbol_id(const AtomMap& atoms) {
  std::optional<AtomId> found;
  for (const auto& [key, expr] : atoms) {
    if (expr.type() != NodeType::Symbol) continue;
    const AtomId id = atom_intern(key);
    if (found && *found != id) return std::nullopt;   // multiplas variaveis: ambiguo
    found = id;
  }
  return found;
}

// Cada fator achatado deve ser linear na variável; potencias repetidas viram polos moveis.
std::optional<DenominatorShape> linear_shape(const Expression& denominator,
                                             AtomId var, const AtomMap& atoms) {
  std::vector<Expression> raw;
  canon_flatten(denominator, NodeType::Mul, raw);
  if (raw.empty()) return std::nullopt;
  DenominatorShape shape;
  CanonBudget budget{kWorkBudget};
  for (const Expression& factor : raw) {
    const auto canonical = canon_polynomial(factor, Assumptions(), budget);
    if (!canonical) return std::nullopt;
    // Registry DONO text-keyed: conversão única id→texto para localizar a Expression da variável.
    const auto variable = atoms.find(atom_key_text(var));
    if (variable == atoms.end()) return std::nullopt;
    const auto form = as_linear(*canonical, var, variable->second);
    if (!form) return std::nullopt;                 // fator nao-linear ou constante pura
    shape.factors.push_back(factor);
    shape.forms.push_back(*form);
  }
  return shape;
}

// [API-apart] Fallback de FATORACAO sobre Q: quando o denominador nao vem fatorado na
// arvore, ef::factorize (try-division por raizes racionais — o MESMO motor generico de
// factor()) decompo-e em polos simples. Regras de dominio honestas:
//   · polos REPETIDOS (exponent > 1) ficam fora da dobra de polos SIMPLES -> ausencia;
//   · fator nao-linear em `key` (inclui constante pura sem a variavel) -> ausencia;
//   · conteudo racional e dobrado no PRIMEIRO fator para D == prod(factors) valer EXATO.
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
    Expression factor = ef::rebuild(factor_poly, atoms);
    if (!content_dobrado && !factored->content.is_one()) {
      factor_poly = ef::scale_poly(factor_poly, factored->content);
      factor = ef::rebuild(factor_poly, atoms);
    }
    content_dobrado = true;
    const auto form = as_linear(factor_poly, var, variable);   // exige slope != 0 em `var`
    if (!form || factor.is_null()) return std::nullopt;
    shape.factors.push_back(factor);
    shape.forms.push_back(*form);
  }
  return shape;
}

// Caminho estructural primeiro (pins atuais intactos); falhou? entao tenta a fatoracao
// sobre Q. Colisao de polos continua decidida pelo chamador (poles_are_distinct).
std::optional<DenominatorShape> denominator_shape(const Expression& base,
                                                  const CanonPoly& denominator,
                                                  AtomId var, const AtomMap& atoms) {
  if (const auto structural = linear_shape(base, var, atoms)) return structural;
  // Registry DONO text-keyed: conversão única id→texto para o Expression da variável.
  const auto variable = atoms.find(atom_key_text(var));
  if (variable == atoms.end()) return std::nullopt;
  return rational_linear_shape(denominator, var, atoms, variable->second);
}

bool poles_are_distinct(const DenominatorShape& shape) {
  if (shape.forms.empty()) return false;
  for (std::size_t i = 0; i < shape.forms.size(); ++i)
    for (std::size_t j = i + 1; j < shape.forms.size(); ++j)
      if (linear_root(shape.forms[i]) == linear_root(shape.forms[j])) return false;
  return true;
}

Rational linear_value(const LinearForm& form, const Rational& point) {
  return canon_rat_add(canon_rat_mul(form.slope, point), form.intercept);
}

// Residuo por cobertura: K_i = N(raiz_i) / prod_{j!=i} L_j(raiz_i) — racional EXATO.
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

// Termo K * L^-1: coeficiente unitario omitido (forma mais curta vence o criterio).
std::optional<Expression> term_from_residue(const Rational& residue, const Expression& factor) {
  const Expression pole = make_pow(factor, number(-1));
  if (residue.is_one()) return pole;
  return make_mul({canon_rat_expr(residue), pole});
}

std::optional<Expression> partial_fractions(const CanonPoly& numerator,
                                            const DenominatorShape& shape,
                                            AtomId var) {
  CanonBudget budget{kWorkBudget};
  std::vector<Expression> terms;
  for (std::size_t i = 0; i < shape.factors.size(); ++i) {
    const auto residue = cover_up_residue(numerator, shape, i, var, budget);
    if (!residue || residue->is_zero()) continue;
    const auto term = term_from_residue(*residue, shape.factors[i]);
    if (!term) return std::nullopt;
    terms.push_back(*term);
  }
  if (terms.empty()) return std::nullopt;
  if (terms.size() == 1) return terms.front();
  return make_add(terms);
}

// Base estrutural cujo canon casa com o denominador da razao (o denominador "verdadeiro").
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

std::optional<ProperPart> proper_part(const CanonPoly& num, const CanonPoly& den,
                                     AtomId var, long long degree,
                                     const char** why) {
  if (poly_degree_in(num, var) < degree) return ProperPart{std::nullopt, num};
  CanonBudget budget{kWorkBudget};
  const auto step = canon_poly_div(num, den, budget);
  if (!step) {
    *why = "poly_division_failed";
    return std::nullopt;
  }
  ProperPart part;
  if (!canon_is_zero(step->first)) part.quotient = step->first;
  part.remainder = step->second;
  return part;
}

// [DEC-12] Decomposição completa: parte própria + quociente quando não-nulo. Sem nenhuma peça
// (numerador nulo) mantém-se a recusa anterior "partial_fractions_failed" (comportamento pinado).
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

// [DES12-F] Pipeline de parciais com recusa NOMEADA: cada sitio de rejeicao catalogado no
// contrato DES-12 §2.1 carrega seu literal diagnostico em Tagged::reason; sucesso => reason==
// nullptr. As APIs puras antigas ignoram o motivo (comportamento identico ao anterior por
// construcao: mesmo corpo, mesma ordem de checagens); apart_report o empacota no canal adjunto.
Tagged apart_tagged(const Expression& expression, const std::optional<std::string>& forced_key) {
  const auto context = rational_form(expression);
  if (!context) return Tagged{expression, "not_rationalizable"};
  const std::optional<AtomId> var =
      forced_key ? std::optional<AtomId>(atom_intern(*forced_key)) : sole_symbol_id(context->atoms);
  if (!var) return Tagged{expression, "no_unique_symbol"};
  // [POLÍTICA-STRINGS] conversão texto→ID UMA vez na borda deste subsistema; daqui em diante
  // transporta-se AtomId (o registro DONO CanonAtoms permanece text-keyed nas consultas pontuais).
  if (!poly_mentions(context->fn.den, *var))
    return Tagged{expression, "variable_absent_from_denominator"};
  if (!poly_univariate_in(context->fn.num, *var))
    return Tagged{expression, "numerator_not_univariate"};   // residuos exigem polo numerico
  const auto base = matching_base(expression, context->fn.den);
  if (!base) return Tagged{expression, "denominator_base_not_matched"};
  const auto shape = denominator_shape(*base, context->fn.den, *var, context->atoms);
  if (!shape) return Tagged{expression, "pole_shape_unsupported"};
  if (!poles_are_distinct(*shape)) return Tagged{expression, "poles_not_distinct"};
  const long long degree = poly_degree_in(context->fn.den, *var);
  if (degree <= 0 || degree > static_cast<long long>(kMaxPoleCount))
    return Tagged{expression, "degree_out_of_range"};
  const char* division_failure = nullptr;
  const auto proper = proper_part(context->fn.num, context->fn.den, *var, degree, &division_failure);
  if (!proper) return Tagged{expression, division_failure};
  const auto decomp = assemble_decomposition(*proper, *shape, *var, context->atoms);
  return decomp ? Tagged{*decomp} : Tagged{expression, "partial_fractions_failed"};
}

// [DES12-F] Together/Cancel com os MESMOS sitos de recusa nomeados do contrato §2.1.
Tagged together_tagged(const Expression& expression) {
  const auto context = rational_form(expression);
  if (!context) return Tagged{expression, "not_rationalizable"};
  const auto result = rf_to_expr(context->fn, context->atoms);
  return result ? Tagged{*result} : Tagged{expression, "rebuild_failed"};
}

Tagged cancel_tagged(const Expression& expression) {
  const auto context = rational_form(expression);
  if (!context) return Tagged{expression, "not_rationalizable"};
  CanonBudget budget{kWorkBudget};
  const auto reduced = rf_reduce(context->fn, budget);
  if (!reduced) return Tagged{expression, "reduce_failed"};
  const auto result = rf_to_expr(*reduced, context->atoms);
  return result ? Tagged{*result} : Tagged{expression, "rebuild_failed"};
}

// Adapta o resultado rotulado interno ao canal publico adjunto: motivo presente => recusa
// ESTRUTURADA InvalidArgument nomeada; ausencia de motivo => sucesso dentro dos limites.
FrontierReport frontier_of(const Tagged& tagged) {
  if (!tagged.reason) return FrontierReport{tagged.expr, FailureKind::None, nullptr};
  return FrontierReport{tagged.expr, FailureKind::InvalidArgument, tagged.reason};
}

}  // namespace

Expression together(const Expression& expression) {
  return together_tagged(expression).expr;
}

Expression apart(const Expression& expression) {
  return apart_tagged(expression, std::nullopt).expr;
}

Expression apart(const Expression& expression, const Expression& variable) {
  CanonBudget budget{kWorkBudget};
  const auto key = canon_atom_key(variable, budget);
  return apart_tagged(expression, key).expr;
}

Expression cancel(const Expression& expression) {
  return cancel_tagged(expression).expr;
}

GuardedExpression cancel_with_domain(const Expression& expression) {
  GuardedExpression guarded{cancel(expression), Assumptions()};
  std::vector<Expression> denominators;
  collect_denominators(expression, denominators);
  for (const Expression& denominator : denominators)
    if (!already_condioned(guarded.conditions, denominator))
      guarded.conditions = guarded.conditions.with(nonzero_of(denominator));
  return guarded;
}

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

// [DEC-01(B)] Porta aditiva: prova a igualdade como FUNCAO RACIONAL reusando o motor
// canonico compartilhado (canon_rat_functions_equal — sem reimplementar aritmetica).
// A prova vale no dominio COMUM e o GuardedExpression devolvido publica essa fronteira:
// premissas + Nonzero de cada denominador dos lados. Ausencia explicita (nullopt) quando
// nao ha prova: forma fora do dominio racionalizavel, orcamento esgotado ou funcoes
// genuinamente distintas — nunca um true silencioso.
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

// [DES12-F] Canais adjuntos de recusa NOMEADA (contrato docs/reference/
// contrato_des12_identidade_vs_ausencia.md §5): cada report devolve o MESMO resultado da API
// pura correspondente — mais o motivo estruturado quando houve recusa. As APIs antigas continuam
// vivas com seu contrato R original; novos consumers migram para os reports.
FrontierReport together_report(const Expression& expression) {
  return frontier_of(together_tagged(expression));
}

FrontierReport apart_report(const Expression& expression) {
  return frontier_of(apart_tagged(expression, std::nullopt));
}

FrontierReport apart_report(const Expression& expression, const Expression& variable) {
  CanonBudget budget{kWorkBudget};
  const auto key = canon_atom_key(variable, budget);
  return frontier_of(apart_tagged(expression, key));
}

FrontierReport cancel_report(const Expression& expression) {
  return frontier_of(cancel_tagged(expression));
}

// --- [ONDA-1/LIB item2] rational_reduce/report — redução racional canônica compacta --------
// Ver o bloco de decisão em include/symmath/algebra/rational.hpp (motivação medida Ex 6.7,
// opção (b) com certificado embutido). Peças: internal/poly_canon é a ÚNICA verdade
// (canon_polynomial/canon_poly_mul/add/render + canon_rat_functions_equal como portão);
// nada aqui redistribui produtos nem reescreve aritmética.
namespace {

constexpr std::size_t kRegistryBudget = 4096;   // registro de átomos (canon_rational_form)
constexpr std::size_t kReduceBudget = 16384;    // aritmética CanonPoly da combinação
constexpr std::size_t kCertificateBudget = 65536;   // prova cruzada final
constexpr long long kMaxExponent = 64;          // cota de expoente da onda 1
constexpr std::size_t kMaxLeaves = 64;          // cota de folhas distribuídas
constexpr std::size_t kMaxBases = 8;            // cota de bases denominadoras distintas

struct ReduceTerm {
  bool ok = true;
  std::vector<Expression> fragment_parts;                 // fatores do numerador (produto)
  std::vector<std::pair<Expression, long long>> denoms;   // (base, expoente NEGATIVO)
};

// Caminha os FATORES de um produto: Pow(b,k) inteiro => base em denoms (k<0) ou fragmento;
// qualquer outra forma (símbolo/constante/Fn/Add residual) segue para o fragmento — o canon
// polynomializa/expande/atravessa como átomo opaco quando couber.
void collect_product_factors(const Expression& node, ReduceTerm& out) {
  if (!out.ok) return;
  if (node.type() == NodeType::Mul) {
    for (const Expression& factor : node.args()) collect_product_factors(factor, out);
    return;
  }
  if (node.type() == NodeType::Pow) {
    const auto args = node.args();
    if (args.size() != 2) { out.ok = false; return; }
    const auto exponent = args[1].try_rational();
    if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long()) {
      out.ok = false;   // expoente fracionário/simbólico: fora da dobra da onda 1
      return;
    }
    const long long value = exponent->numerator().to_long_long();
    if (value < -kMaxExponent || value > kMaxExponent) { out.ok = false; return; }
    if (value < 0)
      out.denoms.emplace_back(args[0], value);
    else
      out.fragment_parts.push_back(node);
    return;
  }
  out.fragment_parts.push_back(node);
}

// Distribuição produto-sobre-soma até folhas puras de PRODUTO (+ assoc./comm.; distribuição
// exata). Cotas duras: acima delas a redução declara ausência (domínio da onda 1).
std::vector<Expression> distribute_sums(const Expression& root, bool& too_big) {
  if (root.type() == NodeType::Add) {
    std::vector<Expression> leaves;
    for (const Expression& term : root.args()) {
      auto part = distribute_sums(term, too_big);
      for (Expression& leaf : part) leaves.push_back(std::move(leaf));
      if (leaves.size() > kMaxLeaves) { too_big = true; return leaves; }
    }
    return leaves;
  }
  if (root.type() == NodeType::Mul) {
    std::vector<Expression> products{number(1)};
    for (const Expression& factor : root.args()) {
      auto factors = distribute_sums(factor, too_big);
      std::vector<Expression> next;
      for (const Expression& left : products)
        for (const Expression& right : factors) {
          next.push_back(make_mul({left, right}));
          if (next.size() > kMaxLeaves) { too_big = true; return next; }
        }
      products = std::move(next);
    }
    return products;
  }
  return {root};
}

CanonPoly reduce_one_poly() {
  CanonPoly one;
  one.emplace(MonoKey{}, Rational(1));
  return one;
}

bool poly_is_unit(const CanonPoly& poly) {
  return poly.size() == 1 && poly.begin()->first.empty();
}

FrontierReport rational_reduce_impl(const Expression& expression) {
  FrontierReport report;
  report.expression = expression;   // REGRA DE PRECEDÊNCIA D14: sob recusa ecoa a entrada
  if (expression.is_null()) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "null_expression";
    return report;
  }
  // Registro de átomos para render determinístico DegreeDesc: a própria normalização canônica
  // grava cada átomo (mesmo padrão BUG-19/20); a forma devolvida por ela é descartada — aqui
  // só o registry é consumido.
  CanonBudget registry_budget{kRegistryBudget};
  CanonAtoms atoms;
  if (!canon_rational_form(expression, Assumptions{}, registry_budget, &atoms)) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "outside_polynomial_domain";   // approx NS-05/Lambda/Hold... fora do canon
    return report;
  }
  bool too_big = false;
  std::vector<Expression> leaves = distribute_sums(expression, too_big);
  if (too_big || leaves.empty()) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "outside_polynomial_domain";   // cotas da onda 1 são domínio declarado
    return report;
  }
  std::vector<ReduceTerm> terms;
  terms.reserve(leaves.size());
  for (const Expression& leaf : leaves) {
    ReduceTerm parsed;
    collect_product_factors(leaf, parsed);
    if (!parsed.ok) {
      report.failure = FailureKind::InvalidArgument;
      report.reason = "outside_polynomial_domain";
      return report;
    }
    terms.push_back(std::move(parsed));
  }
  // Bases denominadoras globais com E_j = max expoente (igualdade estrutural entre bases).
  std::vector<Expression> bases;
  std::vector<long long> max_exponents;
  for (const ReduceTerm& term : terms)
    for (const auto& entry : term.denoms) {
      bool seen = false;
      for (std::size_t k = 0; k < bases.size(); ++k)
        if (bases[k] == entry.first) {
          max_exponents[k] = std::max(max_exponents[k], -entry.second);
          seen = true;
          break;
        }
      if (!seen) {
        if (bases.size() >= kMaxBases) {
          report.failure = FailureKind::InvalidArgument;
          report.reason = "outside_polynomial_domain";
          return report;
        }
        bases.push_back(entry.first);
        max_exponents.push_back(-entry.second);
      }
    }
  CanonBudget budget{kReduceBudget};
  std::vector<std::vector<CanonPoly>> powers(bases.size());
  for (std::size_t k = 0; k < bases.size(); ++k) {
    CanonBudget base_budget{kRegistryBudget};
    const auto base_poly = canon_polynomial(bases[k], Assumptions{}, base_budget);
    if (!base_poly) {
      report.failure = FailureKind::InvalidArgument;
      report.reason = "outside_polynomial_domain";
      return report;
    }
    powers[k].push_back(reduce_one_poly());
    for (long long e = 1; e <= max_exponents[k]; ++e) {
      auto next = canon_poly_mul(powers[k].back(), *base_poly, budget);
      if (!next) {
        report.failure = FailureKind::ResourceLimit;
        report.reason = "scan_interrupted_by_budget";   // orçamento vigente da família algebra
        return report;
      }
      powers[k].push_back(std::move(*next));
    }
  }
  // Numerador: soma dos fragmentos × prod bases^(E_j − e_ij). Denominador: prod bases^E_j.
  CanonPoly numerator;
  for (const ReduceTerm& term : terms) {
    CanonPoly fragment = reduce_one_poly();
    for (const Expression& part : term.fragment_parts) {
      CanonBudget part_budget{kRegistryBudget};
      const auto part_poly = canon_polynomial(part, Assumptions{}, part_budget);
      if (!part_poly) {
        report.failure = FailureKind::InvalidArgument;
        report.reason = "outside_polynomial_domain";
        return report;
      }
      auto product = canon_poly_mul(fragment, *part_poly, budget);
      if (!product) {
        report.failure = FailureKind::ResourceLimit;
        report.reason = "scan_interrupted_by_budget";
        return report;
      }
      fragment = std::move(*product);
    }
    for (std::size_t k = 0; k < bases.size(); ++k) {
      long long present = 0;
      for (const auto& entry : term.denoms)
        if (bases[k] == entry.first) present = std::max(present, -entry.second);
      const long long needed = max_exponents[k] - present;
      if (needed > 0) {
        auto product = canon_poly_mul(fragment, powers[k][static_cast<std::size_t>(needed)], budget);
        if (!product) {
          report.failure = FailureKind::ResourceLimit;
          report.reason = "scan_interrupted_by_budget";
          return report;
        }
        fragment = std::move(*product);
      }
    }
    numerator = numerator.empty() ? std::move(fragment)
                                  : canon_poly_add(numerator, fragment);
  }
  CanonPoly denominator = reduce_one_poly();
  for (std::size_t k = 0; k < bases.size(); ++k) {
    auto product = canon_poly_mul(denominator, powers[k][static_cast<std::size_t>(max_exponents[k])], budget);
    if (!product) {
      report.failure = FailureKind::ResourceLimit;
      report.reason = "scan_interrupted_by_budget";
      return report;
    }
    denominator = std::move(*product);
  }
  const auto numerator_expr = canon_render(numerator, atoms, CanonRenderOrder::DegreeDesc);
  const auto denominator_expr = canon_render(denominator, atoms, CanonRenderOrder::DegreeDesc);
  if (!numerator_expr || !denominator_expr) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "rebuild_failed";
    return report;
  }
  Expression reduced =
      poly_is_unit(denominator)
          ? *numerator_expr
          : make_mul({*numerator_expr, make_pow(*denominator_expr, number(-1))});
  if (canon_is_zero(numerator)) reduced = number(0);   // zero tem prova estrutural (num nulo)
  // CERTIFICADO: publicação somente mediante prova de igualdade como função racional.
  CanonBudget certificate{kCertificateBudget};
  if (!canon_rat_functions_equal(reduced, expression, Assumptions{}, certificate)) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "rebuild_failed";   // defensivo: forma NÃO provada jamais é publicada
    return report;
  }
  report.expression = reduced;
  return report;
}

}  // namespace

Expression rational_reduce(const Expression& expression) {
  const FrontierReport report = rational_reduce_report(expression);
  return report.failed() ? Expression() : report.expression;
}

FrontierReport rational_reduce_report(const Expression& expression) {
  return rational_reduce_impl(expression);
}

}  // namespace symmath