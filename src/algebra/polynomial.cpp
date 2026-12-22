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

#include "internal/ast_args.hpp"
#include "algebra/simplify_detail.hpp"
#include "internal/rat_detail.hpp"   // [ROAD-008] Bareiss racional da matriz de Sylvester (dono único)
#include "internal/small_sort.hpp"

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
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (has_elementary_fn(ast_arg_at(expr, i))) return true;
  return false;
}

// [POLÍTICA-STRINGS docs/politica_strings.md] A identidade da variável é o AtomId que JÁ vive na
// chave canônica; a conversão texto→id acontece UMA vez aqui (borda do canon_atom_key) e daqui
// em diante o subsistema transporta u32, nunca string transitória.
std::optional<AtomId> atom_of(const Expression& variable) {
  if (variable.is_null()) return std::nullopt;
  CanonBudget budget{kWorkBudget};
  const auto key = canon_atom_key(variable, budget);
  if (!key) return std::nullopt;
  return atom_intern(*key);
}

// Posição do monômio "esta variável com expoente n": exige exatamente uma ocorrência da
// chave; os demais átomos seguem como coeficientes (semântica de Coefficient do Wolfram).
// n == 0 aceita também monômios SEM a chave (é o termo constante).
std::optional<MonoKey> mono_rest_for(const MonoKey& mono, AtomId var, long long n) {
  long long seen = 0;
  long long exponent = -1;
  for (const auto& [atom, exp] : mono)
    // [POLÍTICA-STRINGS] comparação por ID internado (igualdade unívoca na tabela do dono).
    if (atom == var) {
      ++seen;
      exponent = exp;
    }
  if (seen == 1 && exponent == n) {
    MonoKey rest;
    for (const auto& [atom, exp] : mono)
      if (atom != var) rest.emplace_back(atom, exp);   // id transportado direto
    return rest;
  }
  if (seen == 0 && n == 0) return mono;
  return std::nullopt;
}

std::optional<CanonPoly> accumulate_coefficient(const CanonPoly& poly, AtomId var,
                                                long long n) {
  CanonPoly acc;
  bool found = false;
  for (const auto& [mono, coeff] : poly) {
    const auto rest = mono_rest_for(mono, var, n);
    if (!rest) continue;
    acc = canon_poly_add(acc, CanonPoly{{*rest, coeff}});
    found = true;
  }
  if (!found) return std::nullopt;      // ausência explícita, nunca zero mágico
  return acc;
}

// Variáveis ordenadas por chave-átomo: alinhamento determinístico das coordenadas em
// coefficient_rules (expoentes alinhados a esta lista ordenada). [POLÍTICA-STRINGS]
// vector<AtomId> ordenado por atom_key_less — ORDEM LÉXICA IDÊNTICA à histórica (a ordem dos
// expoentes publicados não pode mudar; atom_key_less ≡ < byte-a-byte das strings).
std::vector<AtomId> sorted_variables(const CanonPoly& poly) {
  std::vector<AtomId> keys;
  for (const auto& [mono, coeff] : poly)
    for (const auto& [key, exp] : mono) keys.push_back(key);
  internal::small_sort(keys.begin(), keys.end(),
                       [](AtomId left, AtomId right) { return atom_key_less(left, right); });
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  return keys;
}

long long exponent_of_variable(const MonoKey& mono, AtomId var) {
  for (const auto& [atom, exp] : mono)
    if (atom == var) return exp;   // [POLÍTICA-STRINGS] id direto
  return 0;
}

// Um átomo compartilhado entre os dois operandos, caso exista exatamente um.
std::optional<AtomId> shared_atom_key(const CanonPoly& lhs, const CanonPoly& rhs) {
  const std::vector<AtomId> left = sorted_variables(lhs);
  const std::vector<AtomId> right = sorted_variables(rhs);
  std::optional<AtomId> shared;
  for (const AtomId key : left)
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
std::optional<PVoly> pv_split(const CanonPoly& poly, AtomId var, CanonBudget& budget) {
  PVoly powers;
  for (const auto& [mono, coeff] : poly) {
    long long exponent = 0;
    MonoKey rest;
    for (const auto& [atom, exp] : mono)
      // [POLÍTICA-STRINGS] split por ID; átomos restantes seguem como coeficientes.
      if (atom == var) exponent = exp; else rest.emplace_back(atom, exp);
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
std::optional<Expression> pv_render(const PVoly& poly, AtomId var,
                                    const AtomMap& atoms, CanonBudget& budget) {
  KFrac acc = kf_zero();
  for (std::size_t power = 0; power < poly.size(); ++power) {
    if (kf_is_zero(poly[power])) continue;
    const auto mono_power =
        power == 0 ? MonoKey{} : MonoKey{{var, static_cast<std::uint32_t>(power)}};   // [POLÍTICA-STRINGS]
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

std::optional<Expression> collect_powers(const PolyContext& context, AtomId var,
                                         const Expression& variable) {
  CanonBudget budget{kWorkBudget};
  const auto powers = pv_split(context.poly, var, budget);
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

std::optional<Expression> coefficient(const Expression& expression, const Expression& variable) {
  return coefficient(expression, variable, 1);
}

std::optional<Expression> coefficient(const Expression& expression, const Expression& variable,
                                      long long n) {
  const auto key = atom_of(variable);
  const auto context = canonicalize(expression);
  if (!key || !context || n < 0) return std::nullopt;
  const auto acc = accumulate_coefficient(context->poly, *key, n);
  if (!acc) return std::nullopt;                   // coeficiente ausente, não zero mágico
  return render_poly(*acc, context->atoms);
}

std::vector<Expression> coefficient_list(const Expression& expression, const Expression& variable) {
  const auto key = atom_of(variable);
  const auto context = canonicalize(expression);
  if (!key || !context || !poly_univariate_in(context->poly, *key)) return {};
  const long long top = std::max(poly_degree_in(context->poly, *key), 0LL);
  std::vector<Expression> coefficients;
  // Passagem única sobre o contexto já canonicalizado: o laço anterior chamava
  // coefficient() por potência, re-canonicalizando a árvore a cada iteração.
  for (long long power = 0; power <= top; ++power) {
    const auto acc = accumulate_coefficient(context->poly, *key, power);
    if (!acc) {
      coefficients.push_back(number(0));
      continue;
    }
    const auto rendered = render_poly(*acc, context->atoms);
    coefficients.push_back(rendered ? *rendered : number(0));
  }
  return coefficients;
}

std::vector<CoefficientRule> coefficient_rules(const Expression& expression) {
  const auto context = canonicalize(expression);
  if (!context) return {};
  const std::vector<AtomId> variables = sorted_variables(context->poly);
  std::vector<CoefficientRule> rules;
  for (const auto& [mono, coeff] : context->poly) {
    CoefficientRule rule;
    for (const AtomId variable : variables)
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
  canon_flatten(expression, NodeType::Add, terms);
  return terms;
}

std::optional<Expression> exponent(const Expression& expression, const Expression& variable) {
  const auto key = atom_of(variable);
  const auto context = canonicalize(expression);
  if (!key || !context) return std::nullopt;
  const long long found = poly_degree_in(context->poly, *key);
  return found < 0 ? std::nullopt : std::optional<Expression>{number(found)};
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

// [B4/DES12-F] Resultado rotulado do pipeline de MDC (FONTE ÚNICA): os DOIS canais públicos leem
// deste mesmo corpo — a API antiga preserva seu contrato EXATO (ausência = Expression nulo) e o canal
// adjunto nomeia cada frente. Mesma disciplina de CollectResult logo acima neste TU.
struct GcdResult {
  Expression gcd;                                // MESMO valor da face pura (nulo quando não publicado)
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

// Caminho histórico (um átomo compartilhado): intacto para entradas puramente racionais/univariadas.
// [B4] versão ROTULADA: mesma aritmética e mesma ordem de checagens de antes; cada ausência passa a
// carregar o motivo canônico (matriz core/failure_matrix.hpp). A API pura continua ignorando-o.
std::optional<Expression> shared_atom_gcd(const PolyContext& lhs, const PolyContext& rhs,
                                         GcdResult& out) {
  const auto shared = shared_atom_key(lhs.poly, rhs.poly);
  if (!shared) {                                   // sem átomo comum único: gcd indeterminado
    out.failure = FailureKind::InvalidArgument;
    out.reason = "gcd_no_shared_atom";
    return std::nullopt;
  }
  CanonBudget budget{kWorkBudget};
  const auto gcd = poly_gcd(lhs.poly, rhs.poly, budget);
  if (!gcd) {                                     // canon_poly_div só falha por orçamento/guarda
    out.failure = FailureKind::ResourceLimit;
    out.reason = "gcd_euclid_over_budget";
    return std::nullopt;
  }
  AtomMap atoms = lhs.atoms;
  for (const auto& [key, expr] : rhs.atoms) atoms.emplace(key, expr);
  const auto rendered = render_poly(*gcd, atoms);
  if (!rendered) {
    out.failure = FailureKind::InvalidArgument;
    out.reason = "gcd_render_failed";
    return std::nullopt;
  }
  return rendered;
}

// ≥2 átomos livres no universo dos operandos => domínio paramétrico Q(params)[v].
bool parametric_domain(const CanonPoly& lhs, const CanonPoly& rhs) {
  std::vector<AtomId> keys = sorted_variables(lhs);
  const std::vector<AtomId> more = sorted_variables(rhs);
  keys.insert(keys.end(), more.begin(), more.end());
  internal::small_sort(keys.begin(), keys.end(),
                       [](AtomId left, AtomId right) { return atom_key_less(left, right); });
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  return keys.size() >= 2;
}

// Variável principal determinística: átomo presente EM AMBOS os operandos com maior grau somado;
// empate pela MAIOR chave-átomo (convenção documentada: dá x em gcd(x²−a², x−a)).
// [POLÍTICA-STRINGS] desempate por atom_key_less — mesma ordem léxica histórica byte-a-byte.
std::optional<AtomId> param_main_key(const CanonPoly& lhs, const CanonPoly& rhs) {
  const std::vector<AtomId> left = sorted_variables(lhs);
  const std::vector<AtomId> right = sorted_variables(rhs);
  std::optional<AtomId> best;
  long long best_score = -1;
  for (const AtomId key : left)
    if (std::find(right.begin(), right.end(), key) != right.end()) {
      const long long score = poly_degree_in(lhs, key) + poly_degree_in(rhs, key);
      // "maior chave" lexico: id distinto e NÃO-menor via atom_key_less (< histórico).
      if (!best || score > best_score || (score == best_score && !atom_key_less(key, *best))) {
        best = key;
        best_score = score;
      }
    }
  return best;
}

// gcd sobre Q(átomos-livres)[v]: Euclides com coeficientes em Fração canônica; mônico em v.
std::optional<Expression> parametric_gcd(const PolyContext& lhs, const PolyContext& rhs,
                                        GcdResult& out) {
  const auto key = param_main_key(lhs.poly, rhs.poly);
  if (!key) {                                    // mesmo sítio semântico do caminho univariado
    out.failure = FailureKind::InvalidArgument;
    out.reason = "gcd_no_shared_atom";
    return std::nullopt;
  }
  CanonBudget budget{kWorkBudget};
  const auto left = pv_split(lhs.poly, *key, budget);
  const auto right = pv_split(rhs.poly, *key, budget);
  if (!left || !right) {
    out.failure = FailureKind::ResourceLimit;
    out.reason = "gcd_parametric_split_failed";
    return std::nullopt;
  }
  const auto gcd = pv_gcd(*left, *right, budget);
  // Constante/coprimos: matematicamente o gcd é una — a casa DECIDIU não publicar unidade (decisão
  // registrada no header). Ausência legítima de publicação, portanto NOT SUPPORTED e não invalidade.
  if (!gcd || pv_degree(*gcd) < 1) {
    out.failure = FailureKind::NotSupported;
    out.reason = "gcd_unit_not_published";
    return std::nullopt;
  }
  AtomMap atoms = lhs.atoms;
  for (const auto& [atom_key, expr] : rhs.atoms) atoms.emplace(atom_key, expr);
  const auto rendered = pv_render(*gcd, *key, atoms, budget);
  if (!rendered) {
    out.failure = FailureKind::ResourceLimit;
    out.reason = "gcd_parametric_render_failed";
    return std::nullopt;
  }
  return rendered;
}

}  // namespace

// Corpo único do MDC: canonicalização dos dois lados + escolha de domínio (paramétrico x univariado).
namespace {

GcdResult gcd_internal(const Expression& a, const Expression& b) {
  GcdResult result;
  const auto lhs = canonicalize(a);
  const auto rhs = canonicalize(b);
  if (!lhs || !rhs) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "outside_polynomial_domain";
    return result;
  }
  // Os helpers devolvem a forma por optional e escrevem o MOTIVO em `out`: o valor publicado é
  // exatamente o `value_or(Expression())` da face pura anterior — ausência segue sendo Expression nulo.
  const std::optional<Expression> decided =
      parametric_domain(lhs->poly, rhs->poly) ? parametric_gcd(*lhs, *rhs, result)
                                              : shared_atom_gcd(*lhs, *rhs, result);
  result.gcd = decided.value_or(Expression());
  return result;
}

}  // namespace

Expression polynomial_gcd(const Expression& a, const Expression& b) { return gcd_internal(a, b).gcd; }

// [B4] Canal adjunto: MESMO corpo (`gcd_internal`) que alimenta a face pura — nenhuma segunda verdade.
FrontierReport polynomial_gcd_report(const Expression& a, const Expression& b) {
  const GcdResult result = gcd_internal(a, b);
  if (result.reason != nullptr)
    // Fail-closed: todo sítio que nomeia motivo também categoriza (InvalidArgument/ResourceLimit/
    // NotSupported). O default aqui é defensivo contra um futuro sítio que esqueça o FailureKind.
    return FrontierReport{a, result.failure == FailureKind::None ? FailureKind::InvalidArgument
                                                                : result.failure,
                          result.reason};
  return FrontierReport{result.gcd, FailureKind::None, nullptr};
}

// --- [ROAD-008..010] Fundamentos algébricos sobre Q[x] ------------------------------------------
// Fatia RACIONAL univariada: coeficientes ASCENDENTES (posição == expoente) + átomos para render.
// Qualquer átomo != variável cai fora do domínio declarado → ausência honesta, nunca palpite.
namespace {

struct RationalSlice {
  std::vector<Rational> coeffs;   // ascendente, sem cauda zero (grau = size-1)
  AtomMap atoms;
};

std::optional<RationalSlice> rational_slice(const Expression& expr, const Expression& variable) {
  const auto key = atom_of(variable);
  const auto context = canonicalize(expr);
  if (!key || !context) return std::nullopt;
  RationalSlice slice{ {}, context->atoms };
  long long degree = -1;
  for (const auto& [mono, coeff] : context->poly) {
    long long exponent = 0;
    bool pura = true;
    for (const auto& [atom, exp] : mono)
      // [POLÍTICA-STRINGS] pureza em Q[v] verificada por ID internado.
      if (atom == *key) exponent = exp; else pura = false;
    if (!pura || exponent < 0) return std::nullopt;   // fora de Q[v]: ausência
    while (slice.coeffs.size() <= static_cast<std::size_t>(exponent))
      slice.coeffs.push_back(Rational{});
    slice.coeffs[static_cast<std::size_t>(exponent)] =
        canon_rat_add(slice.coeffs[static_cast<std::size_t>(exponent)], coeff);
    degree = std::max(degree, exponent);
  }
  if (degree < 0) return std::nullopt;                // polinômio nulo: nada a decidir
  slice.coeffs.resize(static_cast<std::size_t>(degree) + 1);
  return slice;
}

long long rat_deg(const std::vector<Rational>& poly) {
  for (long long i = static_cast<long long>(poly.size()) - 1; i >= 0; --i)
    if (!poly[static_cast<std::size_t>(i)].is_zero()) return i;
  return -1;
}

std::vector<Rational> rat_derivative(const std::vector<Rational>& poly) {
  std::vector<Rational> out;
  for (std::size_t k = 1; k < poly.size(); ++k)
    out.push_back(canon_rat_mul(poly[k], Rational(static_cast<long long>(k))));
  if (out.empty()) out.push_back(Rational{});
  return out;
}

// Divisão euclidiana COMUM sobre Q[v] (frações exatas; resto menor que o divisor).
std::optional<std::pair<std::vector<Rational>, std::vector<Rational>>>
rat_divrem(const std::vector<Rational>& numerator, const std::vector<Rational>& denominator) {
  const long long top = rat_deg(numerator);
  const long long bottom = rat_deg(denominator);
  if (bottom < 0) return std::nullopt;
  std::vector<Rational> remainder = numerator;
  if (top < bottom) return std::make_pair(std::vector<Rational>{}, remainder);
  std::vector<Rational> quotient(static_cast<std::size_t>(top - bottom) + 1);
  const Rational lead = denominator[static_cast<std::size_t>(bottom)];
  for (long long power = top; power >= bottom && !quotient.empty(); --power) {
    const auto factor = canon_rat_div(remainder[static_cast<std::size_t>(power)], lead);
    if (!factor) return std::nullopt;
    quotient[static_cast<std::size_t>(power - bottom)] = *factor;
    for (long long j = 0; j <= bottom; ++j) {
      const auto term = canon_rat_mul(*factor, denominator[static_cast<std::size_t>(j)]);
      remainder[static_cast<std::size_t>(power - bottom + j)] =
          canon_rat_add(remainder[static_cast<std::size_t>(power - bottom + j)], canon_rat_neg(term));
    }
  }
  while (!quotient.empty() && quotient.back().is_zero()) quotient.pop_back();
  while (!remainder.empty() && remainder.back().is_zero()) remainder.pop_back();
  return std::make_pair(quotient, remainder);
}

// Quociente EXATO: devolve nullopt se o divisor não divide (ausência > palpite).
std::optional<std::vector<Rational>> rat_exact_quotient(const std::vector<Rational>& numerator,
                                                        const std::vector<Rational>& denominator) {
  const auto step = rat_divrem(numerator, denominator);
  if (!step) return std::nullopt;
  if (!step->second.empty()) return std::nullopt;
  return step->first;
}

// Conteúdo RACIONAL canônico: escala pelo MMC dos denominadores e divide pelo MDC dos inteiros,
// leaving a parte primitiva em Z[x]; f == content·prim exato (aritmética Integer/igcd donos únicos).
std::optional<std::pair<Rational, std::vector<Rational>>> rational_primitive_part(
    const std::vector<Rational>& coeffs) {
  Integer scale{1};
  for (const Rational& coeff : coeffs) {
    const Integer& den = coeff.denominator();
    scale = scale / igcd(scale, den) * den;
  }
  Integer common{0};
  for (const Rational& coeff : coeffs) {
    const Integer numer = coeff.numerator() * (scale / coeff.denominator());
    common = igcd(common, numer < Integer{0} ? -numer : numer);
  }
  if (common.is_zero()) return std::nullopt;             // polinômio nulo (defensivo)
  std::vector<Rational> prim;
  for (const Rational& coeff : coeffs) {
    const Integer numer = coeff.numerator() * (scale / coeff.denominator());
    prim.push_back(Rational(numer / common));
  }
  return std::make_pair(Rational(common, scale), prim);
}

// ===== Euclides mônico sobre Q[v] com ESTRATÉGIA-ANTI-EXPLOSÃO (PERFORMANCE; cartão-formal
// pendente — curva S5 do QA-s125 amplificada por medição própria: linprod expandido
// deg4≈0.6ms → deg8≈106ms → deg10≈0.7s → deg12≈4.6s por CHAMADA, numeric-evidence rotulada) =====
// A causa-raiz do super-linear-era a explosão-de-coeficientes-intermediários do Euclides-ingênuo
// sobre racionais (cada divrem aloca Integer cada vez maiores). Correção MEDIDA neste arquivo:
// após cada divrem, o lado direito é substituído pela sua parte PRIMITIVA inteira (dono existente
// rational_primitive_part) — resto-definido-salvo-CONSTANTE, e constantes são irrelevantes para o
// gcd mônico único ⇒ saída final byte-idêntica à rota-ingênua onde ambas definem (aritmética
// exata nas duas; sem aproximação no caminho). Guard/nulo/indeterminado: contagem idêntica
// (1 decremento por divrem-da-rota-antiga) ⇒ limiares-de-recusa preservados literalmente.
namespace {

// Normalização mônica canônica idêntica à da rota-ingênua (canon_rat_div pelo líder).
std::optional<std::vector<Rational>> monic_normalize(std::vector<Rational> poly) {
  if (rat_deg(poly) < 0) return std::nullopt;
  const Rational lead = poly[static_cast<std::size_t>(rat_deg(poly))];
  for (auto& coeff : poly) {
    const auto scaled = canon_rat_div(coeff, lead);
    if (!scaled) return std::nullopt;
    coeff = *scaled;
  }
  return poly;
}

}  // namespace

std::optional<std::vector<Rational>> rat_gcd(std::vector<Rational> left, std::vector<Rational> right) {
  long long guard = static_cast<long long>(kWorkBudget) + 1;
  while (rat_deg(right) >= 0) {
    if (guard-- <= 0) return std::nullopt;
    const auto step = rat_divrem(left, right);
    if (!step) return std::nullopt;
    left = std::move(right);
    if (const auto primitive = rational_primitive_part(step->second))
      right = std::move(primitive->second);            // representante primitivo: trava o inchaço
    else
      right = std::move(step->second);                 // polinômio nulo: termina o laço
  }
  if (rat_deg(left) < 0) return std::nullopt;          // ambos nulos: indeterminado
  return monic_normalize(std::move(left));
}

// Renderiza coeficientes ascendentes em Q[v] como Expression (forma canônica única do módulo).
std::optional<Expression> render_rational_poly(const std::vector<Rational>& coeffs,
                                              AtomId var, const AtomMap& atoms) {
  CanonPoly poly;
  for (std::size_t power = 0; power < coeffs.size(); ++power)
    if (!coeffs[power].is_zero()) {
      const MonoKey mono =
          power == 0 ? MonoKey{} : MonoKey{{var, static_cast<std::uint32_t>(power)}};   // [POLÍTICA-STRINGS]
      poly.emplace(mono, coeffs[power]);
    }
  if (poly.empty()) return number(0);
  return render_poly(poly, atoms);
}

// Matriz de Sylvester de f (grau m) e g (grau n): n linhas com os coeficientes DESCENDENTES
// de f deslocados uma linha cada, seguidas de m linhas análogas de g. det == Resultante.
detail::RatGrid sylvester_grid(const std::vector<Rational>& f, const std::vector<Rational>& g) {
  const long long m = rat_deg(f);
  const long long n = rat_deg(g);
  const auto size = static_cast<std::size_t>(m + n);
  detail::RatGrid grid(size, detail::RatVec(size, Rational{}));
  for (long long row = 0; row < n; ++row)
    for (long long k = 0; k <= m; ++k)
      grid[static_cast<std::size_t>(row)][static_cast<std::size_t>(row + k)] =
          f[static_cast<std::size_t>(m - k)];
  for (long long row = 0; row < m; ++row)
    for (long long k = 0; k <= n; ++k)
      grid[static_cast<std::size_t>(n + row)][static_cast<std::size_t>(row + k)] =
          g[static_cast<std::size_t>(n - k)];
  return grid;
}

// Resultante EXATO por Bareiss racional (internal/rat_detail: dono único da aritmética integral).
std::optional<Rational> rational_resultant_value(const std::vector<Rational>& f,
                                                 const std::vector<Rational>& g) {
  if (rat_deg(f) < 1 || rat_deg(g) < 1) return std::nullopt;   // contrato: ambos grau >= 1
  return detail::rat_determinant(sylvester_grid(f, g));
}

}  // namespace

std::optional<Expression> polynomial_resultant(const Expression& a, const Expression& b,
                                               const Expression& variable) {
  const auto left = rational_slice(a, variable);
  const auto right = rational_slice(b, variable);
  if (!left || !right) return std::nullopt;               // fora de Q[v]: ausência honesta
  const auto value = rational_resultant_value(left->coeffs, right->coeffs);
  return value ? std::optional<Expression>{canon_rat_expr(*value)} : std::nullopt;
}

FrontierReport polynomial_resultant_report(const Expression& a, const Expression& b,
                                           const Expression& variable) {
  if (a.is_null() || b.is_null() || variable.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  const auto value = polynomial_resultant(a, b, variable);
  if (!value) return FrontierReport{a, FailureKind::NotSupported, nullptr};
  return FrontierReport{*value, FailureKind::None, nullptr};
}

std::optional<Expression> polynomial_discriminant(const Expression& poly,
                                                  const Expression& variable) {
  const auto slice = rational_slice(poly, variable);
  if (!slice || rat_deg(slice->coeffs) < 1) return std::nullopt;   // exige grau >= 2 real
  const auto& coeffs = slice->coeffs;
  const long long n = rat_deg(coeffs);
  std::vector<Rational> derivative;
  for (std::size_t k = 1; k < coeffs.size(); ++k)
    derivative.push_back(canon_rat_mul(coeffs[k], Rational(static_cast<long long>(k))));
  const auto resultant = rational_resultant_value(coeffs, derivative);
  if (!resultant) return Expression();
  // disc(f) = (-1)^{n(n-1)/2}·Res(f,f')/lc(f) — definição clássica exata sobre Q.
  Rational disc = *resultant;
  if ((n * (n - 1) / 2) % 2 == 1) disc = canon_rat_neg(disc);
  const auto scaled = canon_rat_div(disc, coeffs[static_cast<std::size_t>(n)]);
  return scaled ? std::optional<Expression>{canon_rat_expr(*scaled)} : std::nullopt;
}

FrontierReport polynomial_discriminant_report(const Expression& poly, const Expression& variable) {
  if (poly.is_null() || variable.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, "null_expression"};
  const auto value = polynomial_discriminant(poly, variable);
  if (!value) return FrontierReport{poly, FailureKind::NotSupported, nullptr};
  return FrontierReport{*value, FailureKind::None, nullptr};
}

namespace {


// Classes de deflação: h_{j+1} = gcd(h_j, h_j') com h_1 = gcd(prim, prim'); cada classe C_j é
// S_j/S_{j+1} com S_j = ∏ fatores de multiplicidade >= j. Termina quando h fica constante.
std::optional<std::vector<std::pair<long long, std::vector<Rational>>>>
squarefree_classes(const std::vector<Rational>& primitive) {
  std::vector<Rational> h = rat_gcd(primitive, rat_derivative(primitive)).value_or(std::vector<Rational>{});
  std::vector<std::pair<long long, std::vector<Rational>>> classes;
  if (rat_deg(h) < 1) {                                // gcd CONSTANTE: já square-free
    classes.push_back({1, primitive});
    return classes;
  }
  auto s_prev = rat_exact_quotient(primitive, h);
  if (!s_prev) return std::nullopt;
  long long guard = static_cast<long long>(primitive.size()) + 2;
  long long multiplicity = 1;
  while (rat_deg(h) >= 1) {
    if (guard-- <= 0) return std::nullopt;              // laço fora do orçamento: ausência
    const auto next_h = rat_gcd(h, rat_derivative(h));
    if (!next_h) return std::nullopt;
    auto s_next = rat_exact_quotient(h, *next_h);
    if (!s_next) return std::nullopt;
    const auto cls = rat_exact_quotient(*s_prev, *s_next);
    if (!cls) return std::nullopt;
    if (rat_deg(*cls) >= 1) classes.push_back({multiplicity, *cls});
    s_prev = std::move(s_next);
    h = *next_h;
    ++multiplicity;
  }
  if (rat_deg(*s_prev) >= 1) classes.push_back({multiplicity, *s_prev});
  return classes;
}

// Produto de vetores racionais ascendentes (multiplicação em Q[v]): convolução sobre a aritmética
// canônica Integer/Rational (mesma verdade do slice). Cauda zero aparada; operands não-nulos é
// pré-condição do chamador (cada classe publicada tem grau >= 1).
std::vector<Rational> rat_vec_mul(const std::vector<Rational>& lhs,
                                  const std::vector<Rational>& rhs) {
  if (lhs.empty() || rhs.empty()) return {Rational{}};
  std::vector<Rational> out(lhs.size() + rhs.size() - 1, Rational{});
  for (std::size_t i = 0; i < lhs.size(); ++i)
    for (std::size_t j = 0; j < rhs.size(); ++j)
      out[i + j] = canon_rat_add(out[i + j], canon_rat_mul(lhs[i], rhs[j]));
  while (out.size() > 1 && out.back().is_zero()) out.pop_back();
  return out;
}

}  // namespace

SquareFreeResult square_free_decomposition(const Expression& poly, const Expression& variable) {
  SquareFreeResult result;
  const auto key = atom_of(variable);
  const auto slice = rational_slice(poly, variable);
  if (!key || !slice) return result;                    // fora de Q[v]: ausência honesta
  const auto primitive = rational_primitive_part(slice->coeffs);
  if (!primitive || rat_deg(slice->coeffs) < 1) return result;   // constante/nulo: nada a decompor
  const auto classes = squarefree_classes(primitive->second);
  if (!classes) return result;
  for (const auto& [multiplicity, coeffs] : *classes) {
    const auto factor = render_rational_poly(coeffs, *key, slice->atoms);
    if (!factor) return SquareFreeResult{};            // renderização falhou: ausência muda
    result.parts.push_back(SquareFreePart{multiplicity, *factor});
  }
  // [SHC-125] Escalar-TOTAL da decomposição: quociente EXATO f/(∏ C_j^m_j) — dobra no content as
  // constantes que a deflação descartava (classe-de-grau-0/cauda-constante), cobrindo a família
  // 'conteúdo-expandido==1 ∧ líder≠±1'. Divisão que não fecha em constante ⇒ recomposição não
  // fecha ⇒ AUSENÇA fail-closed: nunca publica decomposição sob failure=None sem fechamento.
  std::vector<Rational> produto{Rational{1}};
  for (const auto& [multiplicity, coeffs] : *classes)
    for (long long m = 0; m < multiplicity; ++m) produto = rat_vec_mul(produto, coeffs);
  const auto escalar = rat_exact_quotient(slice->coeffs, produto);
  if (!escalar || escalar->empty() || rat_deg(*escalar) != 0) return SquareFreeResult{};
  if (!escalar->front().is_one()) result.content = canon_rat_expr(escalar->front());
  result.failure = FailureKind::None;
  return result;
}

}  // namespace symmath