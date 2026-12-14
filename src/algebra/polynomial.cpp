// Inspecao de polinomios sobre a camada canonica compartilhada (internal/poly_canon):
// Collect, Coefficient*, MonomialList/TermsList, Exponent/Degree e divisao/gcd
// polinomiais. Toda verdade de forma-canônica vem do normalizador unico; fora do dominio
// polinomial as consultas devolvem AUSENCIA explicita (null/vazio/flag honesto).
// [ALG-02] polynomial_gcd ganhou fallback PARAMETRICO: quando >= 2 atomos livres aparecem,
// roda Euclides sobre Q(atomos-livres)[v] com coeficientes em fracao canonica (helpers
// abaixo); convenção: MÔNICO em v, constante/coprimos -> null. Entradas puramente
// racionais/univariadas mantêm o caminho histórico intacto.
// [ALG-05] polynomial_quotient/remainder relaxaram o gate "só x": átomos-símbolo LIVRES viram
// COEFICIENTES no domínio Q(átomos-livres)[variável] ((x^2-a^2)/(x-a) -> x+a, resto 0). A
// identidade euclidiana num = q*den + r com deg(r) < deg(den) vale por canonicalização EXATA;
// exige leading coefficient do divisor == Rational nao-nulo (atomos possivelmente nulos =>
// nulidade condicional sem canal público de Assumptions => AUSENÇA honesta, nunca palpite).
#include "symmath/algebra/polynomial.hpp"

#include <algorithm>

#include "algebra/simplify_detail.hpp"

namespace symmath {

namespace {

using algebra_detail::AtomMap;
using algebra_detail::collect_atoms;
using algebra_detail::poly_degree_in;
using algebra_detail::poly_gcd;
using algebra_detail::poly_univariate_in;
using algebra_detail::render_poly;

constexpr std::size_t kWorkBudget = 4096;

// Contexto pronto para consulta/renderização: canon + mapa chave->subarvore original.
struct PolyContext {
  CanonPoly poly;
  AtomMap atoms;
};

std::optional<PolyContext> canonicalize(const Expression& expr) {
  if (expr.is_null()) return std::nullopt;
  CanonBudget canon_budget{kWorkBudget};
  const auto poly = canon_polynomial(expr, Assumptions(), canon_budget);
  if (!poly) return std::nullopt;
  CanonBudget atom_budget{kWorkBudget};
  auto atoms = collect_atoms(expr, atom_budget);
  // [ALG-05] Polinômio PURAMENTE NUMÉRICO (zero ou constante em Q, nenhum monômio com
  // átomo) é legítimo sem registro: não há chave a reconstruir. Coleta falhando com
  // monômios não-constantes continua sendo ausência honesta.
  if (!atoms)
    for (const auto& [mono, coeff] : *poly)
      if (!mono.empty()) return std::nullopt;
  return PolyContext{*poly, atoms ? *atoms : AtomMap{}};
}

// Funções elementares na árvore: para Degree/Exponent a resposta honesta é
// "não é polinômio" (P05: sin(x)+x), mesmo que o canon as trate como átomos.
bool has_elementary_fn(const Expression& expr) {
  if (expr.type() == NodeType::Fn) return true;
  for (const Expression& arg : expr.args())
    if (has_elementary_fn(arg)) return true;
  return false;
}

std::optional<std::string> atom_of(const Expression& variable) {
  if (variable.is_null()) return std::nullopt;
  CanonBudget budget{kWorkBudget};
  return canon_atom_key(variable, budget);
}

// Posição do monômio "esta variável com expoente n": exige exatamente uma ocorrência da
// chave; os demais átomos seguem como coeficientes (semântica de Coefficient do Wolfram).
// n == 0 aceita também monômios SEM a chave (é o termo constante).
std::optional<MonoKey> mono_rest_for(const MonoKey& mono, const std::string& key, long long n) {
  long long seen = 0;
  long long exponent = -1;
  for (const auto& [atom, exp] : mono)
    if (atom == key) {
      ++seen;
      exponent = exp;
    }
  if (seen == 1 && exponent == n) {
    MonoKey rest;
    for (const auto& [atom, exp] : mono)
      if (atom != key) rest.emplace_back(atom, exp);
    return rest;
  }
  if (seen == 0 && n == 0) return mono;
  return std::nullopt;
}

std::optional<CanonPoly> accumulate_coefficient(const CanonPoly& poly, const std::string& key,
                                                long long n) {
  CanonPoly acc;
  bool found = false;
  for (const auto& [mono, coeff] : poly) {
    const auto rest = mono_rest_for(mono, key, n);
    if (!rest) continue;
    acc = canon_poly_add(acc, CanonPoly{{*rest, coeff}});
    found = true;
  }
  if (!found) return std::nullopt;      // ausência explícita, nunca zero mágico
  return acc;
}

// Variáveis ordenadas por chave-átomo: alinhamento determinístico das coordenadas em
// coefficient_rules (expoentes alinhados a esta lista ordenada).
std::vector<std::string> sorted_variables(const CanonPoly& poly) {
  std::vector<std::string> keys;
  for (const auto& [mono, coeff] : poly)
    for (const auto& [key, exp] : mono) keys.push_back(key);
  std::sort(keys.begin(), keys.end());
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  return keys;
}

long long exponent_of_variable(const MonoKey& mono, const std::string& key) {
  for (const auto& [atom, exp] : mono)
    if (atom == key) return exp;
  return 0;
}

void flatten_add_terms(const Expression& expr, std::vector<Expression>& out) {
  if (expr.type() == NodeType::Add)
    for (const Expression& term : expr.args()) flatten_add_terms(term, out);
  else
    out.push_back(expr);
}

// Um átomo compartilhado entre os dois operandos, caso exista exatamente um.
std::optional<std::string> shared_atom_key(const CanonPoly& lhs, const CanonPoly& rhs) {
  const std::vector<std::string> left = sorted_variables(lhs);
  const std::vector<std::string> right = sorted_variables(rhs);
  std::optional<std::string> shared;
  for (const std::string& key : left)
    if (std::find(right.begin(), right.end(), key) != right.end()) {
      if (shared) return std::nullopt;   // mais de um candidato: sem escolha determinística
      shared = key;
    }
  return shared;
}

// --- [ALG-02] gcd paramétrico: Euclides sobre Q(átomos-livres)[variável-principal] ------------
// Domínio de coeficientes K = Frac(CanonPoly nos átomos livres): fração num/den exata. Um
// polinômio na variável principal v é um vetor indexado por expoente (posição == potência de v).
// Convenção de normalização: MÔNICO em v (divide pelo líder); resultado constante (grau 0)
// devolve AUSENÇA (null honesto — coprimos não carregam informação útil). Toda falha de
// orçamento/decisão é nullopt, nunca palpite.
struct KFrac {
  CanonPoly num;
  CanonPoly den;   // nunca zero
};

KFrac kf_zero() {
  return KFrac{CanonPoly{}, CanonPoly{{MonoKey{}, Rational(1)}}};
}

bool kf_is_zero(const KFrac& frac) {
  return canon_is_zero(frac.num);
}

bool kf_den_is_one(const KFrac& frac) {
  return frac.den.size() == 1 && frac.den.begin()->first.empty() && frac.den.begin()->second.is_one();
}

KFrac kf_negated(const KFrac& frac) {
  CanonPoly num;
  for (const auto& [mono, coeff] : frac.num) num.emplace(mono, canon_rat_neg(coeff));
  return KFrac{num, frac.den};
}

std::optional<KFrac> kf_add(const KFrac& left, const KFrac& right, CanonBudget& budget) {
  const auto lhs = canon_poly_mul(left.num, right.den, budget);
  const auto rhs = canon_poly_mul(right.num, left.den, budget);
  const auto den = canon_poly_mul(left.den, right.den, budget);
  if (!lhs || !rhs || !den) return std::nullopt;
  return KFrac{canon_poly_add(*lhs, *rhs), *den};
}

std::optional<KFrac> kf_sub(const KFrac& left, const KFrac& right, CanonBudget& budget) {
  return kf_add(left, kf_negated(right), budget);
}

std::optional<KFrac> kf_mul(const KFrac& left, const KFrac& right, CanonBudget& budget) {
  const auto num = canon_poly_mul(left.num, right.num, budget);
  const auto den = canon_poly_mul(left.den, right.den, budget);
  if (!num || !den) return std::nullopt;
  return KFrac{*num, *den};
}

std::optional<KFrac> kf_div(const KFrac& left, const KFrac& right, CanonBudget& budget) {
  if (kf_is_zero(right)) return std::nullopt;
  return kf_mul(left, KFrac{right.den, right.num}, budget);
}

using PVoly = std::vector<KFrac>;   // posição == expoente da variável principal

long long pv_degree(const PVoly& poly) {
  for (long long i = static_cast<long long>(poly.size()) - 1; i >= 0; --i)
    if (!kf_is_zero(poly[static_cast<std::size_t>(i)])) return i;
  return -1;
}

void pv_trim(PVoly& poly) {
  while (!poly.empty() && kf_is_zero(poly.back())) poly.pop_back();
}

// CanonPoly -> polinômio em v: cada monômio contribui com seu resto (átomos ≠ v) como coeficiente.
std::optional<PVoly> pv_split(const CanonPoly& poly, const std::string& key, CanonBudget& budget) {
  PVoly powers;
  for (const auto& [mono, coeff] : poly) {
    long long exponent = 0;
    MonoKey rest;
    for (const auto& [atom, exp] : mono)
      if (atom == key) exponent = exp; else rest.emplace_back(atom, exp);
    if (exponent < 0) return std::nullopt;
    while (powers.size() <= static_cast<std::size_t>(exponent)) powers.push_back(kf_zero());
    const auto term = kf_add(powers[static_cast<std::size_t>(exponent)],
                             KFrac{CanonPoly{{rest, coeff}}, kf_zero().den}, budget);
    if (!term) return std::nullopt;
    powers[static_cast<std::size_t>(exponent)] = *term;
  }
  return powers;
}

// Divisão euclidiana COMUM sobre o corpo K: quociente/resto com deg(resto) < deg(den).
std::optional<std::pair<PVoly, PVoly>> pv_divrem(const PVoly& numerator, const PVoly& denominator,
                                                CanonBudget& budget) {
  const long long top = pv_degree(numerator);
  const long long bottom = pv_degree(denominator);
  if (bottom < 0) return std::nullopt;                        // divisor zero: ausência honesta
  PVoly remainder = numerator;
  if (top < bottom) return std::make_pair(PVoly{}, remainder);
  PVoly quotient(static_cast<std::size_t>(top - bottom) + 1, kf_zero());
  for (long long power = top; power >= bottom; --power) {
    const auto factor = kf_div(remainder[static_cast<std::size_t>(power)],
                               denominator[static_cast<std::size_t>(bottom)], budget);
    if (!factor) return std::nullopt;
    quotient[static_cast<std::size_t>(power - bottom)] = *factor;
    for (long long j = 0; j <= bottom; ++j) {
      const auto term = kf_mul(*factor, denominator[static_cast<std::size_t>(j)], budget);
      const auto next = term ? kf_sub(remainder[static_cast<std::size_t>(power - bottom + j)],
                                      *term, budget)
                             : std::nullopt;
      if (!next) return std::nullopt;
      remainder[static_cast<std::size_t>(power - bottom + j)] = *next;
    }
  }
  pv_trim(quotient);
  pv_trim(remainder);
  return std::make_pair(quotient, remainder);
}

std::optional<PVoly> pv_monic(const PVoly& poly, CanonBudget& budget) {
  const long long top = pv_degree(poly);
  PVoly monic;
  monic.reserve(poly.size());
  for (const auto& coeff : poly) {
    const auto scaled = kf_div(coeff, poly[static_cast<std::size_t>(top)], budget);
    if (!scaled) return std::nullopt;
    monic.push_back(*scaled);
  }
  return monic;
}

std::optional<PVoly> pv_gcd(const PVoly& a, const PVoly& b, CanonBudget& budget) {
  PVoly left = a;
  PVoly right = b;
  long long guard = static_cast<long long>(budget.limit) + 1;
  while (pv_degree(right) >= 0) {
    if (guard-- <= 0) return std::nullopt;                    // laço fora do orçamento: ausência
    const auto step = pv_divrem(left, right, budget);
    if (!step) return std::nullopt;
    left = right;
    right = step->second;
  }
  if (pv_degree(left) < 0) return std::nullopt;               // ambos nulos: indeterminado
  return pv_monic(left, budget);
}

// Renderiza UMA fração de coeficiente K: tenta reduzir num/den quando a divisão é exata
// (evita publicar (k·g)/(k)-forma); den == 1 vira o numerador direto.
std::optional<Expression> kfrac_render(const KFrac& frac, const AtomMap& atoms,
                                       CanonBudget& budget) {
  KFrac acc = frac;
  if (!kf_den_is_one(acc)) {
    const auto reduced = canon_poly_div(acc.num, acc.den, budget);
    if (reduced && canon_is_zero(reduced->second)) acc = KFrac{reduced->first, kf_zero().den};
  }
  const auto numerator = render_poly(acc.num, atoms);
  const auto denominator = render_poly(acc.den, atoms);
  if (!numerator || !denominator) return std::nullopt;
  if (kf_den_is_one(acc)) return numerator;
  return make_mul({*numerator, make_pow(*denominator, number(-1))});
}

// Polinômio mônico -> Expression: soma das frações coef·v^e como num/den único e render.
// Fração FINAL é reduzida quando a divisão num/den é EXATA (resto zero) — evita publicar
// ((k·g)/(k))-forma que equivalent() público não prova sem hipótese de domínio.
std::optional<Expression> pv_render(const PVoly& poly, const std::string& key,
                                    const AtomMap& atoms, CanonBudget& budget) {
  KFrac acc = kf_zero();
  for (std::size_t power = 0; power < poly.size(); ++power) {
    if (kf_is_zero(poly[power])) continue;
    const auto mono_power = power == 0 ? MonoKey{} : MonoKey{{key, static_cast<int>(power)}};
    const auto term = kf_mul(poly[power], KFrac{CanonPoly{{mono_power, Rational(1)}},
                                                kf_zero().den}, budget);
    const auto next = term ? kf_add(acc, *term, budget) : std::nullopt;
    if (!next) return std::nullopt;
    acc = *next;
  }
  return kfrac_render(acc, atoms, budget);
}


// [ALG-05] Leading coefficient do divisor na variável principal precisa ser um RATIONAL
// nao-nulo: átomo/fracao paramétrica pode anular sob especialização e a divisão só valeria
// CONDICIONALMENTE. Sem canal público para Assumptions nesta assinatura, a ausência é o
// canal honesto (a condição vive fora: reexigir Nonzero(lead) via refine/rational_equivalent).
bool pv_leading_is_rational(const PVoly& poly) {
  const long long top = pv_degree(poly);
  if (top < 0) return false;
  const KFrac& lead = poly[static_cast<std::size_t>(top)];
  if (!kf_den_is_one(lead)) return false;
  return lead.num.size() == 1 && lead.num.begin()->first.empty();
}

std::pair<std::optional<Expression>, std::optional<Expression>> divide_full(
    const Expression& numerator, const Expression& denominator, const Expression& variable) {
  const auto key = atom_of(variable);
  const auto lhs = canonicalize(numerator);
  const auto rhs = canonicalize(denominator);
  if (!key || !lhs || !rhs || canon_is_zero(rhs->poly)) return {};
  // Funções elementares (sin, ...): fora do domínio polinomial declarado — mesmo pin da P05.
  if (has_elementary_fn(numerator) || has_elementary_fn(denominator)) return {};
  CanonBudget budget{kWorkBudget};
  // Átomos != variável viram coeficientes em Frac(CanonPoly); outros símbolos são permitidos.
  const auto left = pv_split(lhs->poly, *key, budget);
  const auto right = pv_split(rhs->poly, *key, budget);
  if (!left || !right || !pv_leading_is_rational(*right)) return {};
  const auto result = pv_divrem(*left, *right, budget);
  if (!result) return {};
  AtomMap atoms = lhs->atoms;
  for (const auto& [atom_key, expr] : rhs->atoms) atoms.emplace(atom_key, expr);
  const auto quotient = pv_render(result->first, *key, atoms, budget);
  const auto remainder = pv_render(result->second, *key, atoms, budget);
  if (!quotient || !remainder) return {};
  return {quotient, remainder};
}

}  // namespace

Expression collect(const Expression& expression, const Expression& variable) {
  return collect(expression, std::vector<Expression>{variable});
}

// --- [API-collect] AGRUPAMENTO REAL por potência da variável -------------------------
// Cada expoente e recebe seu próprio coeficiente K renderizado à parte (fração dos átomos
// restantes), multiplicado por v^e. É a regra genérica de Collect: coeficientes de uma mesma
// potência se Fundem ANTES da renderização (pv_split acumula), então 2xy+5x -> x·(2y+5).
std::optional<Expression> collected_term(const KFrac& coeff, long long power,
                                         const Expression& variable, const AtomMap& atoms,
                                         CanonBudget& budget) {
  const auto rendered_coeff = kfrac_render(coeff, atoms, budget);
  if (!rendered_coeff) return std::nullopt;
  if (power == 0) return rendered_coeff;
  const auto value = rendered_coeff->try_rational();
  if (value && value->is_one())   // coeficiente unitario omitido (forma mais curta vence)
    return power == 1 ? variable : make_pow(variable, number(power));
  const Expression factor =
      power == 1 ? variable : make_pow(variable, number(power));
  return make_mul({*rendered_coeff, factor});
}

std::optional<Expression> collect_powers(const PolyContext& context, const std::string& key,
                                         const Expression& variable) {
  CanonBudget budget{kWorkBudget};
  const auto powers = pv_split(context.poly, key, budget);
  if (!powers) return std::nullopt;
  std::vector<Expression> terms;
  for (long long power = static_cast<long long>(powers->size()) - 1; power >= 0; --power)
    if (!kf_is_zero((*powers)[static_cast<std::size_t>(power)])) {
      const auto term = collected_term((*powers)[static_cast<std::size_t>(power)], power,
                                       variable, context.atoms, budget);
      if (!term) return std::nullopt;
      terms.push_back(*term);
    }
  if (terms.empty()) return render_poly(context.poly, context.atoms);   // polinômio nulo
  return terms.size() == 1 ? std::optional<Expression>(terms.front())
                           : std::optional<Expression>(make_add(terms));
}

// Uma variável por passo: fora do domínio polinomial a identidade honesta é mantida (pin P-fraction);
// falha de AGRUPAMENTO/renderização é AUSÊNCIA (convenção COR-02), nunca identidade disfarçada.
namespace {

// [DES12-F] Resultado duplo do pipeline de collect (fonte unica): os DOIS canais públicos leem
// deste mesmo corpo — a API antiga preserva seu contrato EXATO (ausência mudo nas faltas duras,
// identidade no skip de domínio) e o canal adjunto nomeia cada frente com FailedKind estruturado.
struct CollectResult {
  Expression collected;                 // forma agrupada (identidade preservada no skip de domínio)
  bool domain_skipped = false;          // alguma variável caiu fora do domínio polinomial
  const char* hard_failure = nullptr;   // non_atomic_variable / collect_render_failed (COR-02)
};

CollectResult collect_internal(const Expression& expression,
                               const std::vector<Expression>& variables) {
  CollectResult result;
  result.collected = expression;
  for (const Expression& variable : variables) {
    // [COR-02] Variável NÃO atômica é entrada fora do domínio, não "nada a fazer": devolve AUSÊNCIA
    // em vez da identidade silenciosa, alinhando com as irmãs coefficient()/exponent().
    const auto key = atom_of(variable);
    if (!key) {
      result.hard_failure = "non_atomic_variable";
      return result;
    }
    const auto context = canonicalize(result.collected);
    if (!context) {
      result.domain_skipped = true;                        // fora do domínio: identidade honesta
      continue;
    }
    const auto grouped = collect_powers(*context, *key, variable);
    if (!grouped) {
      result.hard_failure = "collect_render_failed";       // renderização falhou: ausência muda
      return result;
    }
    result.collected = *grouped;
  }
  return result;
}

FrontierReport frontier_collect(const CollectResult& result, const Expression& expression) {
  if (result.hard_failure)
    return FrontierReport{expression, FailureKind::InvalidArgument, result.hard_failure};
  // Política conservadora documentada no header: qualquer variável fora do domínio marca a operação
  // inteira como recusa com eco da entrada ORIGINAL (ausência > palpite: saída parcial não pode ser
  // lida como coleta completa). No caso univariado isto coincide exatamente com a identidade antiga.
  if (result.domain_skipped)
    return FrontierReport{expression, FailureKind::InvalidArgument, "outside_polynomial_domain"};
  return FrontierReport{result.collected, FailureKind::None, nullptr};
}

}  // namespace

Expression collect(const Expression& expression, const std::vector<Expression>& variables) {
  const CollectResult result = collect_internal(expression, variables);
  return result.hard_failure ? Expression() : result.collected;   // contrato antigo intacto
}

// [DES12-F] Canais adjuntos de recusa NOMEADA (contrato DES-12 §5): mesmo resultado matemático
// da API pura + motivo estruturado quando houve recusa.
FrontierReport collect_report(const Expression& expression, const Expression& variable) {
  return frontier_collect(collect_internal(expression, {variable}), expression);
}

FrontierReport collect_report(const Expression& expression,
                              const std::vector<Expression>& variables) {
  return frontier_collect(collect_internal(expression, variables), expression);
}

Expression coefficient(const Expression& expression, const Expression& variable) {
  return coefficient(expression, variable, 1);
}

Expression coefficient(const Expression& expression, const Expression& variable, long long n) {
  const auto key = atom_of(variable);
  const auto context = canonicalize(expression);
  if (!key || !context || n < 0) return Expression();
  const auto acc = accumulate_coefficient(context->poly, *key, n);
  if (!acc) return Expression();                   // coeficiente ausente é NULL, não zero mágico
  const auto rendered = render_poly(*acc, context->atoms);
  return rendered ? *rendered : Expression();
}

std::vector<Expression> coefficient_list(const Expression& expression, const Expression& variable) {
  const auto key = atom_of(variable);
  const auto context = canonicalize(expression);
  if (!key || !context || !poly_univariate_in(context->poly, *key)) return {};
  const long long top = std::max(poly_degree_in(context->poly, *key), 0LL);
  std::vector<Expression> coefficients;
  for (long long power = 0; power <= top; ++power) {
    const auto picked = coefficient(expression, variable, power);
    coefficients.push_back(picked.is_null() ? number(0) : picked);
  }
  return coefficients;
}

std::vector<CoefficientRule> coefficient_rules(const Expression& expression) {
  const auto context = canonicalize(expression);
  if (!context) return {};
  const std::vector<std::string> variables = sorted_variables(context->poly);
  std::vector<CoefficientRule> rules;
  for (const auto& [mono, coeff] : context->poly) {
    CoefficientRule rule;
    for (const std::string& variable : variables)
      rule.exponents.push_back(exponent_of_variable(mono, variable));
    rule.coefficient = canon_rat_expr(coeff);
    rules.push_back(rule);
  }
  return rules;
}

std::vector<Expression> monomial_list(const Expression& expression) {
  const auto context = canonicalize(expression);
  if (!context) return {};
  std::vector<Expression> monomials;
  for (const auto& [mono, coeff] : context->poly) {
    if (mono.empty()) continue;                    // o termo constante não é monômio de variável
    const auto bare = render_poly(CanonPoly{{mono, Rational(1)}}, context->atoms);
    if (bare) monomials.push_back(*bare);
  }
  return monomials;
}

std::vector<Expression> terms_list(const Expression& expression) {
  std::vector<Expression> terms;
  flatten_add_terms(expression, terms);
  return terms;
}

Expression exponent(const Expression& expression, const Expression& variable) {
  const auto key = atom_of(variable);
  const auto context = canonicalize(expression);
  if (!key || !context) return Expression();
  const long long found = poly_degree_in(context->poly, *key);
  return found < 0 ? Expression() : number(found);
}

DegreeResult degree(const Expression& expression, const Expression& variable) {
  DegreeResult result;
  const auto key = atom_of(variable);
  const auto context = canonicalize(expression);
  if (!key || !context || has_elementary_fn(expression)) return result;   // nao-polynomial honesto
  result.is_polynomial = true;
  if (canon_is_zero(context->poly)) {
    result.is_zero = true;
    return result;
  }
  result.degree = std::max(poly_degree_in(context->poly, *key), 0LL);
  return result;
}

Expression polynomial_quotient(const Expression& numerator, const Expression& denominator,
                               const Expression& variable) {
  return divide_full(numerator, denominator, variable).first.value_or(Expression());
}

Expression polynomial_remainder(const Expression& numerator, const Expression& denominator,
                                const Expression& variable) {
  return divide_full(numerator, denominator, variable).second.value_or(Expression());
}

namespace {

// Caminho histórico (um átomo compartilhado): intacto para entradas puramente racionais/univariadas.
std::optional<Expression> shared_atom_gcd(const PolyContext& lhs, const PolyContext& rhs) {
  const auto shared = shared_atom_key(lhs.poly, rhs.poly);
  if (!shared) return std::nullopt;             // sem átomo comum único: gcd indeterminado
  CanonBudget budget{kWorkBudget};
  const auto gcd = poly_gcd(lhs.poly, rhs.poly, budget);
  if (!gcd) return std::nullopt;
  AtomMap atoms = lhs.atoms;
  for (const auto& [key, expr] : rhs.atoms) atoms.emplace(key, expr);
  const auto rendered = render_poly(*gcd, atoms);
  if (!rendered) return std::nullopt;
  return rendered;
}

// ≥2 átomos livres no universo dos operandos => domínio paramétrico Q(params)[v].
bool parametric_domain(const CanonPoly& lhs, const CanonPoly& rhs) {
  std::vector<std::string> keys = sorted_variables(lhs);
  const std::vector<std::string> more = sorted_variables(rhs);
  keys.insert(keys.end(), more.begin(), more.end());
  std::sort(keys.begin(), keys.end());
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  return keys.size() >= 2;
}

// Variável principal determinística: átomo presente EM AMBOS os operandos com maior grau somado;
// empate pela MAIOR chave-átomo (convenção documentada: dá x em gcd(x²−a², x−a)).
std::optional<std::string> param_main_key(const CanonPoly& lhs, const CanonPoly& rhs) {
  const std::vector<std::string> left = sorted_variables(lhs);
  const std::vector<std::string> right = sorted_variables(rhs);
  std::optional<std::string> best;
  long long best_score = -1;
  for (const std::string& key : left)
    if (std::find(right.begin(), right.end(), key) != right.end()) {
      const long long score = poly_degree_in(lhs, key) + poly_degree_in(rhs, key);
      if (!best || score > best_score || (score == best_score && key > *best)) {
        best = key;
        best_score = score;
      }
    }
  return best;
}

// gcd sobre Q(átomos-livres)[v]: Euclides com coeficientes em Fração canônica; mônico em v.
std::optional<Expression> parametric_gcd(const PolyContext& lhs, const PolyContext& rhs) {
  const auto key = param_main_key(lhs.poly, rhs.poly);
  if (!key) return std::nullopt;
  CanonBudget budget{kWorkBudget};
  const auto left = pv_split(lhs.poly, *key, budget);
  const auto right = pv_split(rhs.poly, *key, budget);
  if (!left || !right) return std::nullopt;
  const auto gcd = pv_gcd(*left, *right, budget);
  if (!gcd || pv_degree(*gcd) < 1) return std::nullopt;       // constante: ausência honesta
  AtomMap atoms = lhs.atoms;
  for (const auto& [atom_key, expr] : rhs.atoms) atoms.emplace(atom_key, expr);
  const auto rendered = pv_render(*gcd, *key, atoms, budget);
  if (!rendered) return std::nullopt;
  return rendered;
}

}  // namespace

Expression polynomial_gcd(const Expression& a, const Expression& b) {
  const auto lhs = canonicalize(a);
  const auto rhs = canonicalize(b);
  if (!lhs || !rhs) return Expression();
  const auto decided = parametric_domain(lhs->poly, rhs->poly)
                            ? parametric_gcd(*lhs, *rhs)
                            : shared_atom_gcd(*lhs, *rhs);
  return decided.value_or(Expression());
}

}  // namespace symmath