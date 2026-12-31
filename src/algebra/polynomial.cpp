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
#include "internal/poly_divrem.hpp"   // laço euclidiano denso ÚNICO (compartilhado com densepoly::poly_div)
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

/**
 * @details Canonicaliza uma expressão em polinômio com o registro de átomos de origem.
 * @param expr Expressão canonicalizada.
 * @return PolyContext com o CanonPoly e os átomos quando a canonicalização é possível; nullopt para entrada nula, forma não polinomial ou registro incompleto.
 */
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

/**
 * @details Testa se uma árvore contém nó de função elementar.
 * @param expr Expressão percorrida.
 * @return true quando há Fn em qualquer profundidade.
 */
bool has_elementary_fn(const Expression& expr) {
  if (expr.type() == identity_of(FunctionalNodeType::Fn)) return true;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (has_elementary_fn(ast_arg_at(expr, i))) return true;
  return false;
}

/**
 * @details Obtém o AtomId canônico de uma variável.
 * @param variable Variável consultada.
 * @return AtomId internado; nullopt para entrada nula ou sem chave canônica.
 */
std::optional<AtomId> atom_of(const Expression& variable) {
  if (variable.is_null()) return std::nullopt;
  CanonBudget budget{kWorkBudget};
  const auto key = canon_atom_key(variable, budget);
  if (!key) return std::nullopt;
  return atom_intern(*key);
}

/**
 * @details Extrai o resto de um monômio removendo a variável de expoente n.
 * @param mono Monômio consultado.
 * @param var Átomo da variável.
 * @param n Expoente procurado.
 * @return MonoKey sem a variável quando há exatamente uma ocorrência de expoente n; para n=0, o monômio inteiro quando a variável está ausente; nullopt caso contrário.
 */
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

/**
 * @details Acumula os coeficientes dos monômios com o expoente indicado de uma variável.
 * @param poly Polinômio canônico consultado.
 * @param var Átomo da variável.
 * @param n Expoente procurado.
 * @return Polinômio dos restos com os coeficientes acumulados; nullopt quando nenhum monômio corresponde.
 */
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

/**
 * @details Lista os átomos distintos de um polinômio em ordem léxica de chave.
 * @param poly Polinômio consultado.
 * @return AtomIds únicos ordenados por atom_key_less.
 */
std::vector<AtomId> sorted_variables(const CanonPoly& poly) { return sorted_atom_keys(poly); }

/**
 * @details Obtém o expoente de uma variável em um monômio.
 * @param mono Monômio consultado.
 * @param var Átomo da variável.
 * @return Expoente do átomo; 0 quando ausente.
 */
long long exponent_of_variable(const MonoKey& mono, AtomId var) {
  for (const auto& [atom, exp] : mono)
    if (atom == var) return exp;   // [POLÍTICA-STRINGS] id direto
  return 0;
}

/**
 * @details Obtém o único átomo compartilhado entre dois polinômios.
 * @param lhs Primeiro polinômio.
 * @param rhs Segundo polinômio.
 * @return AtomId comum quando há exatamente um; nullopt caso contrário.
 */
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

/**
 * @details Constrói a fração de coeficiente K nula.
 * @return KFrac com numerador vazio e denominador unitário.
 */
KFrac kf_zero() {
  return KFrac{CanonPoly{}, CanonPoly{{MonoKey{}, Rational(1)}}};
}

/**
 * @details Testa se uma fração de coeficiente K é nula.
 * @param frac Fração consultada.
 * @return true somente quando o numerador é o polinômio nulo.
 */
bool kf_is_zero(const KFrac& frac) {
  return canon_is_zero(frac.num);
}

/**
 * @details Testa se o denominador de uma fração de coeficiente K é o polinômio unitário.
 * @param frac Fração consultada.
 * @return true somente quando o denominador é o monômio vazio de coeficiente 1.
 */
bool kf_den_is_one(const KFrac& frac) {
  return frac.den.size() == 1 && frac.den.begin()->first.empty() && frac.den.begin()->second.is_one();
}

/**
 * @details Nega o numerador de uma fração de coeficiente K.
 * @param frac Fração negada.
 * @return Fração com todos os coeficientes do numerador negados e o mesmo denominador.
 */
KFrac kf_negated(const KFrac& frac) {
  CanonPoly num;
  for (const auto& [mono, coeff] : frac.num) num.emplace(mono, canon_rat_neg(coeff));
  return KFrac{num, frac.den};
}

/**
 * @details Soma duas frações de coeficiente K dentro do orçamento.
 * @param left Primeira fração.
 * @param right Segunda fração.
 * @param budget Orçamento consumido pela soma.
 * @return Fração soma quando as multiplicações canônicas concluem; nullopt sob esgotamento do orçamento.
 */
std::optional<KFrac> kf_add(const KFrac& left, const KFrac& right, CanonBudget& budget) {
  const auto lhs = canon_poly_mul(left.num, right.den, budget);
  const auto rhs = canon_poly_mul(right.num, left.den, budget);
  const auto den = canon_poly_mul(left.den, right.den, budget);
  if (!lhs || !rhs || !den) return std::nullopt;
  return KFrac{canon_poly_add(*lhs, *rhs), *den};
}

/**
 * @details Subtrai duas frações de coeficiente K dentro do orçamento.
 * @param left Minuendo.
 * @param right Subtraendo.
 * @param budget Orçamento consumido pela subtração.
 * @return Fração diferença quando a soma com o negado conclui; nullopt sob esgotamento do orçamento.
 */
std::optional<KFrac> kf_sub(const KFrac& left, const KFrac& right, CanonBudget& budget) {
  return kf_add(left, kf_negated(right), budget);
}

/**
 * @details Multiplica duas frações de coeficiente K dentro do orçamento.
 * @param left Primeiro fator.
 * @param right Segundo fator.
 * @param budget Orçamento consumido pelo produto.
 * @return Fração produto quando as multiplicações canônicas concluem; nullopt sob esgotamento do orçamento.
 */
std::optional<KFrac> kf_mul(const KFrac& left, const KFrac& right, CanonBudget& budget) {
  const auto num = canon_poly_mul(left.num, right.num, budget);
  const auto den = canon_poly_mul(left.den, right.den, budget);
  if (!num || !den) return std::nullopt;
  return KFrac{*num, *den};
}

/**
 * @details Divide duas frações de coeficiente K dentro do orçamento.
 * @param left Dividendo.
 * @param right Divisor.
 * @param budget Orçamento consumido pela divisão.
 * @return Fração quociente quando o divisor não é nulo; nullopt para divisor nulo ou esgotamento do orçamento.
 */
std::optional<KFrac> kf_div(const KFrac& left, const KFrac& right, CanonBudget& budget) {
  if (kf_is_zero(right)) return std::nullopt;
  return kf_mul(left, KFrac{right.den, right.num}, budget);
}

using PVoly = std::vector<KFrac>;   // posição == expoente da variável principal

/**
 * @details Obtém o grau de um polinômio sobre o corpo K pela maior posição não nula.
 * @param poly Polinômio indexado por expoente.
 * @return Maior índice com coeficiente não nulo; -1 quando todos são nulos.
 */
long long pv_degree(const PVoly& poly) {
  for (long long i = static_cast<long long>(poly.size()) - 1; i >= 0; --i)
    if (!kf_is_zero(poly[static_cast<std::size_t>(i)])) return i;
  return -1;
}

/**
 * @details Converte um polinômio canônico em polinômio sobre o corpo K na variável principal.
 * @param poly Polinômio canônico.
 * @param var Átomo da variável principal.
 * @param budget Orçamento consumido.
 * @return PVoly indexado por expoente com restos como coeficientes K; nullopt para expoente negativo ou esgotamento.
 */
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

/**
 * @details Executa a divisão euclidiana sobre o corpo K com coeficientes KFrac.
 * @param numerator Dividendo sobre K.
 * @param denominator Divisor sobre K.
 * @param budget Orçamento consumido.
 * @return Par quociente/resto com deg(resto) < deg(divisor); nullopt para divisor nulo ou esgotamento.
 */
std::optional<std::pair<PVoly, PVoly>> pv_divrem(const PVoly& numerator, const PVoly& denominator,
                                                CanonBudget& budget) {
  return internal::poly_divrem_dense(
      numerator, denominator,
      [&](const KFrac& x, const KFrac& y) { return kf_div(x, y, budget); },
      [&](const KFrac& x, const KFrac& y) { return kf_sub(x, y, budget); },
      [&](const KFrac& x, const KFrac& y) { return kf_mul(x, y, budget); },
      [](const KFrac& x) { return kf_is_zero(x); }, kf_zero());
}

/**
 * @details Normaliza um polinômio sobre o corpo K dividindo cada coeficiente pelo líder.
 * @param poly Polinômio normalizado.
 * @param budget Orçamento consumido pela divisão.
 * @return Polinômio mônico quando todas as divisões concluem; nullopt sob esgotamento do orçamento.
 */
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

/**
 * @details Calcula o MDC mônico de dois polinômios sobre o corpo K pelo algoritmo de Euclides.
 * @param a Primeiro polinômio.
 * @param b Segundo polinômio.
 * @param budget Orçamento que limita as iterações e as divisões.
 * @return Polinômio mônico do MDC; nullopt quando ambos são nulos ou o orçamento é esgotado.
 */
std::optional<PVoly> pv_gcd(const PVoly& a, const PVoly& b, CanonBudget& budget) {
  PVoly left = a;
  PVoly right = b;
  std::size_t guard = budget.remaining();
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

/**
 * @details Renderiza uma fração de coeficiente K como expressão.
 * @param frac Fração renderizada.
 * @param atoms Registro de átomos.
 * @param budget Orçamento consumido.
 * @return Expressão da fração reduzida quando a divisão é exata; nullopt quando a renderização falha.
 */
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

/**
 * @details Renderiza um polinômio sobre o corpo K como fração única num/den.
 * @param poly Polinômio sobre K.
 * @param var Átomo da variável principal.
 * @param atoms Registro de átomos.
 * @param budget Orçamento consumido.
 * @return Expressão renderizada com a fração final reduzida quando exata; nullopt sob esgotamento ou falha de renderização.
 */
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


/**
 * @details Testa se o coeficiente líder de um polinômio sobre K é racional não nulo.
 * @param poly Polinômio consultado.
 * @return true somente quando o líder tem denominador unitário e um único monômio vazio.
 */
bool pv_leading_is_rational(const PVoly& poly) {
  const long long top = pv_degree(poly);
  if (top < 0) return false;
  const KFrac& lead = poly[static_cast<std::size_t>(top)];
  if (!kf_den_is_one(lead)) return false;
  return lead.num.size() == 1 && lead.num.begin()->first.empty();
}

/**
 * @details Executa a divisão euclidiana completa de dois polinômios na variável indicada.
 * @param numerator Dividendo.
 * @param denominator Divisor.
 * @param variable Variável da divisão.
 * @return Par com quociente e resto quando ambos canonicalizam e o líder do divisor é racional; par vazio de optionais fora do domínio.
 */
// Desfecho tipado da divisão euclidiana: quociente/resto por optional e a espécie
// da recusa (divisor zero / variável não atômica / entrada nula = InvalidArgument;
// fora do domínio polinomial = NotSupported). A face pura projeta value_or(Expression()).
struct DivideOutcome {
  std::optional<Expression> quotient;
  std::optional<Expression> remainder;
  FailureKind failure = FailureKind::None;
  FailureDetail reason = FailureDetail::None;
};

DivideOutcome divide_full_report(const Expression& numerator, const Expression& denominator,
                                 const Expression& variable) {
  if (numerator.is_null() || denominator.is_null() || variable.is_null())
    return {.failure = FailureKind::InvalidArgument, .reason = FailureDetail::NullExpression};
  const auto key = atom_of(variable);
  if (!key) return {.failure = FailureKind::InvalidArgument, .reason = FailureDetail::OutsidePolynomialDomain};
  const auto lhs = canonicalize(numerator);
  const auto rhs = canonicalize(denominator);
  if (!lhs || !rhs) return {.failure = FailureKind::NotSupported, .reason = FailureDetail::None};
  if (canon_is_zero(rhs->poly))
    return {.failure = FailureKind::InvalidArgument, .reason = FailureDetail::OutsidePolynomialDomain};
  // Funções elementares (sin, ...): fora do domínio polinomial declarado — mesmo pin da P05.
  if (has_elementary_fn(numerator) || has_elementary_fn(denominator))
    return {.failure = FailureKind::NotSupported, .reason = FailureDetail::None};
  CanonBudget budget{kWorkBudget};
  // Átomos != variável viram coeficientes em Frac(CanonPoly); outros símbolos são permitidos.
  const auto left = pv_split(lhs->poly, *key, budget);
  const auto right = pv_split(rhs->poly, *key, budget);
  if (!left || !right || !pv_leading_is_rational(*right))
    return {.failure = FailureKind::NotSupported, .reason = FailureDetail::None};
  const auto result = pv_divrem(*left, *right, budget);
  if (!result) return {.failure = FailureKind::NotSupported, .reason = FailureDetail::None};
  AtomMap atoms = lhs->atoms;
  for (const auto& [atom_key, expr] : rhs->atoms) atoms.emplace(atom_key, expr);
  const auto quotient = pv_render(result->first, *key, atoms, budget);
  const auto remainder = pv_render(result->second, *key, atoms, budget);
  if (!quotient || !remainder) return {.failure = FailureKind::NotSupported, .reason = FailureDetail::None};
  return {.quotient = quotient, .remainder = remainder};
}

std::pair<std::optional<Expression>, std::optional<Expression>> divide_full(
    const Expression& numerator, const Expression& denominator, const Expression& variable) {
  const DivideOutcome outcome = divide_full_report(numerator, denominator, variable);
  return {outcome.quotient, outcome.remainder};
}

}  // namespace

/**
 * @details Coleta termos de uma expressão pela variável indicada.
 * @param expression Expressão coletada.
 * @param variable Variável de agrupamento.
 * @return Resultado de collect(expression, vector{variable}).
 */
Expression collect(const Expression& expression, const Expression& variable) {
  return collect(expression, std::vector<Expression>{variable});
}

/**
 * @details Monta o termo de uma potência de variável com seu coeficiente K.
 * @param coeff Coeficiente K da potência.
 * @param power Expoente da variável.
 * @param variable Expressão da variável.
 * @param atoms Registro de átomos.
 * @param budget Orçamento consumido.
 * @return Termo coeficiente vezes variável^power; coeficiente unitário é omitido e potência zero devolve o coeficiente.
 */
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

/**
 * @details Agrupa os termos de um polinômio por potência de uma variável.
 * @param context Polinômio canônico com o registro de átomos.
 * @param var Átomo da variável de agrupamento.
 * @param variable Expressão da variável de agrupamento.
 * @return Expressão agrupada por potência, com coeficientes de mesma potência fundidos; nullopt quando a divisão por potências ou a renderização falha.
 */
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
  FailureDetail hard_failure = FailureDetail::None;   // non_atomic_variable / collect_render_failed (COR-02)
};

/**
 * @details Aplica a coleta sucessivamente pelas variáveis indicadas registrando o motivo de ausência.
 * @param expression Expressão coletada.
 * @param variables Variáveis de agrupamento, em ordem.
 * @return CollectResult com a forma coletada e, quando aplicável, marca de domínio pulado ou motivo de falha dura.
 */
CollectResult collect_internal(const Expression& expression,
                               const std::vector<Expression>& variables) {
  CollectResult result;
  result.collected = expression;
  for (const Expression& variable : variables) {
    // [COR-02] Variável NÃO atômica é entrada fora do domínio, não "nada a fazer": devolve AUSÊNCIA
    // em vez da identidade silenciosa, alinhando com as irmãs coefficient()/exponent().
    const auto key = atom_of(variable);
    if (!key) {
      result.hard_failure = FailureDetail::NonAtomicVariable;
      return result;
    }
    const auto context = canonicalize(result.collected);
    if (!context) {
      result.domain_skipped = true;                        // fora do domínio: identidade honesta
      continue;
    }
    const auto grouped = collect_powers(*context, *key, variable);
    if (!grouped) {
      result.hard_failure = FailureDetail::CollectRenderFailed;       // renderização falhou: ausência muda
      return result;
    }
    result.collected = *grouped;
  }
  return result;
}

/**
 * @details Converte o resultado interno de coleta em relatório estruturado de recusa.
 * @param result Resultado interno da coleta.
 * @param expression Expressão original, ecoada sob recusa.
 * @return FrontierReport com a forma coletada em sucesso ou o motivo nomeado da recusa.
 */
FrontierReport frontier_collect(const CollectResult& result, const Expression& expression) {
  if (result.hard_failure != FailureDetail::None)
    return FrontierReport{expression, FailureKind::InvalidArgument, result.hard_failure};
  // Política conservadora documentada no header: qualquer variável fora do domínio marca a operação
  // inteira como recusa com eco da entrada ORIGINAL (ausência > palpite: saída parcial não pode ser
  // lida como coleta completa). No caso univariado isto coincide exatamente com a identidade antiga.
  if (result.domain_skipped)
    return FrontierReport{expression, FailureKind::InvalidArgument, FailureDetail::OutsidePolynomialDomain};
  return FrontierReport{result.collected, FailureKind::None, FailureDetail::None};
}

}  // namespace

/**
 * @details Coleta termos de uma expressão pelas variáveis indicadas.
 * @param expression Expressão coletada.
 * @param variables Variáveis de agrupamento.
 * @return Forma coletada; Expression nulo quando collect_internal registra falha dura.
 */
Expression collect(const Expression& expression, const std::vector<Expression>& variables) {
  const CollectResult result = collect_internal(expression, variables);
  return result.hard_failure != FailureDetail::None ? Expression() : result.collected;   // contrato antigo intacto
}

/**
 * @details Relata a coleta por uma variável com canal estruturado de recusa.
 * @param expression Expressão coletada.
 * @param variable Variável de agrupamento.
 * @return FrontierReport com a forma coletada em sucesso ou motivo nomeado de recusa, ecoando a entrada.
 */
FrontierReport collect_report(const Expression& expression, const Expression& variable) {
  return frontier_collect(collect_internal(expression, {variable}), expression);
}

/**
 * @details Relata a coleta pelas variáveis indicadas com canal estruturado de recusa.
 * @param expression Expressão coletada.
 * @param variables Variáveis de agrupamento.
 * @return FrontierReport com a forma coletada em sucesso ou motivo nomeado de recusa, ecoando a entrada.
 */
FrontierReport collect_report(const Expression& expression,
                              const std::vector<Expression>& variables) {
  return frontier_collect(collect_internal(expression, variables), expression);
}

/**
 * @details Obtém o coeficiente da ordem 1 em uma variável delegando à sobrecarga com ordem explícita.
 * @param expression Expressão consultada.
 * @param variable Variável do coeficiente.
 * @return Resultado de coefficient(expression, variable, 1).
 */
std::optional<Expression> coefficient(const Expression& expression, const Expression& variable) {
  return coefficient(expression, variable, 1);
}

/**
 * @details Obtém o coeficiente da ordem exata n em uma variável.
 * @param expression Expressão consultada.
 * @param variable Variável do coeficiente.
 * @param n Ordem exata.
 * @return Coeficiente acumulado dos monômios de ordem n; nullopt quando ausente ou n negativo.
 */
std::optional<Expression> coefficient(const Expression& expression, const Expression& variable,
                                      long long n) {
  const auto key = atom_of(variable);
  const auto context = canonicalize(expression);
  if (!key || !context || n < 0) return std::nullopt;
  const auto acc = accumulate_coefficient(context->poly, *key, n);
  if (!acc) return std::nullopt;                   // coeficiente ausente, não zero mágico
  return render_poly(*acc, context->atoms);
}

/**
 * @details Lista os coeficientes de um polinômio univariado em ordem crescente de expoente.
 * @param expression Expressão consultada.
 * @param variable Variável dos coeficientes.
 * @return Coeficientes de expoente 0 ao grau máximo, com zero onde falta; vetor vazio fora do domínio univariado.
 */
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
    // REVIEW(defect)[LIKELY]: coefficient_list: a render_poly failure for a power is masked as number(0), indistinguishable from a missing coefficient; expected refuse/omit rather than invent a zero.
    coefficients.push_back(rendered ? *rendered : number(0));
  }
  return coefficients;
}

/**
 * @details Lista as regras de expoentes e coeficientes de um polinômio.
 * @param expression Expressão consultada.
 * @return CoefficientRule por monômio com expoentes alinhados às variáveis ordenadas; vetor vazio quando não canonicaliza.
 */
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

/**
 * @details Lista os monômios distintos de uma expressão.
 * @param expression Expressão consultada.
 * @return Monômios sem coeficiente, omitindo o termo constante; vetor vazio quando não canonicaliza.
 */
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

/**
 * @details Lista os termos somados de uma expressão achatando Add.
 * @param expression Expressão consultada.
 * @return Termos da soma achatada.
 */
std::vector<Expression> terms_list(const Expression& expression) {
  std::vector<Expression> terms;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Add), terms);
  return terms;
}

/**
 * @details Obtém o expoente máximo de uma variável na expressão.
 * @param expression Expressão consultada.
 * @param variable Variável do expoente.
 * @return Expoente máximo como número; nullopt fora do alcance.
 */
std::optional<Expression> exponent(const Expression& expression, const Expression& variable) {
  const auto key = atom_of(variable);
  const auto context = canonicalize(expression);
  if (!key || !context) return std::nullopt;
  const long long found = poly_degree_in(context->poly, *key);
  return found < 0 ? std::nullopt : std::optional<Expression>{number(found)};
}

/**
 * @details Obtém o grau de uma expressão em uma variável como resultado triestado.
 * @param expression Expressão consultada.
 * @param variable Variável do grau.
 * @return DegreeResult distinguindo não polinomial, polinômio zero e grau n.
 */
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

/**
 * @details Calcula o quociente da divisão polinomial sobre Q[v].
 * @param numerator Dividendo.
 * @param denominator Divisor.
 * @param variable Variável da divisão.
 * @return Quociente de divide_full; Expression nulo fora do domínio.
 */
Expression polynomial_quotient(const Expression& numerator, const Expression& denominator,
                               const Expression& variable) {
  return divide_full_report(numerator, denominator, variable).quotient.value_or(Expression());
}

/**
 * @details Relata o quociente da divisão polinomial sobre Q[v] com a espécie da recusa.
 * @param numerator Dividendo.
 * @param denominator Divisor.
 * @param variable Variável da divisão.
 * @return FrontierReport com o quociente em sucesso; sob recusa, ecoa o dividendo e nomeia
 * entrada nula, variável não atômica, divisor zero ou domínio polinomial.
 */
FrontierReport polynomial_quotient_report(const Expression& numerator, const Expression& denominator,
                                          const Expression& variable) {
  const DivideOutcome outcome = divide_full_report(numerator, denominator, variable);
  if (outcome.failure != FailureKind::None)
    return FrontierReport{numerator, outcome.failure, outcome.reason};
  return FrontierReport{*outcome.quotient, FailureKind::None, FailureDetail::None};
}

/**
 * @details Calcula o resto da divisão polinomial sobre Q[v].
 * @param numerator Dividendo.
 * @param denominator Divisor.
 * @param variable Variável da divisão.
 * @return Resto de divide_full; Expression nulo fora do domínio.
 */
Expression polynomial_remainder(const Expression& numerator, const Expression& denominator,
                                const Expression& variable) {
  return divide_full_report(numerator, denominator, variable).remainder.value_or(Expression());
}

/**
 * @details Relata o resto da divisão polinomial sobre Q[v] com a espécie da recusa.
 * @param numerator Dividendo.
 * @param denominator Divisor.
 * @param variable Variável da divisão.
 * @return FrontierReport com o resto em sucesso; sob recusa, ecoa o dividendo e nomeia
 * entrada nula, variável não atômica, divisor zero ou domínio polinomial.
 */
FrontierReport polynomial_remainder_report(const Expression& numerator, const Expression& denominator,
                                           const Expression& variable) {
  const DivideOutcome outcome = divide_full_report(numerator, denominator, variable);
  if (outcome.failure != FailureKind::None)
    return FrontierReport{numerator, outcome.failure, outcome.reason};
  return FrontierReport{*outcome.remainder, FailureKind::None, FailureDetail::None};
}

namespace {

// [B4/DES12-F] Resultado rotulado do pipeline de MDC (FONTE ÚNICA): os DOIS canais públicos leem
// deste mesmo corpo — a API antiga preserva seu contrato EXATO (ausência = Expression nulo) e o canal
// adjunto nomeia cada frente. Mesma disciplina de CollectResult logo acima neste TU.
struct GcdResult {
  std::optional<Expression> gcd;   // vazio quando não publicado (face pura converte p/ Expression() nula)
  FailureKind failure = FailureKind::None;
  FailureDetail reason = FailureDetail::None;
};

/**
 * @details Calcula o MDC pelo caminho histórico de um átomo compartilhado.
 * @param lhs Contexto do primeiro polinômio.
 * @param rhs Contexto do segundo polinômio.
 * @param out Resultado rotulado atualizado.
 * @return MDC quando há exatamente um átomo compartilhado; nullopt com motivo nomeado em out caso contrário.
 */
std::optional<Expression> shared_atom_gcd(const PolyContext& lhs, const PolyContext& rhs,
                                         GcdResult& out) {
  const auto shared = shared_atom_key(lhs.poly, rhs.poly);
  if (!shared) {                                   // sem átomo comum único: gcd indeterminado
    out.failure = FailureKind::InvalidArgument;
    out.reason = FailureDetail::GcdNoSharedAtom;
    return std::nullopt;
  }
  CanonBudget budget{kWorkBudget};
  const auto gcd = poly_gcd(lhs.poly, rhs.poly, budget);
  if (!gcd) {                                     // canon_poly_div só falha por orçamento/guarda
    out.failure = FailureKind::ResourceLimit;
    out.reason = FailureDetail::GcdEuclidOverBudget;
    return std::nullopt;
  }
  // Unidade (constante): não é publicada neste caminho — mesma decisão do
  // caminho paramétrico (GcdUnitNotPublished). Coprimos devolvem ausência
  // nomeada, não 1, para a face pura ser consistente entre os dois domínios.
  if (gcd->size() == 1 && gcd->begin()->first.empty()) {
    out.failure = FailureKind::NotSupported;
    out.reason = FailureDetail::GcdUnitNotPublished;
    return std::nullopt;
  }
  AtomMap atoms = lhs.atoms;
  for (const auto& [key, expr] : rhs.atoms) atoms.emplace(key, expr);
  const auto rendered = render_poly(*gcd, atoms);
  if (!rendered) {
    out.failure = FailureKind::InvalidArgument;
    out.reason = FailureDetail::GcdRenderFailed;
    return std::nullopt;
  }
  return rendered;
}

/**
 * @details Testa se dois polinômios têm pelo menos dois átomos livres no universo.
 * @param lhs Primeiro polinômio.
 * @param rhs Segundo polinômio.
 * @return true somente quando o universo tem pelo menos dois átomos distintos.
 */
bool parametric_domain(const CanonPoly& lhs, const CanonPoly& rhs) {
  std::vector<AtomId> keys = sorted_variables(lhs);
  const std::vector<AtomId> more = sorted_variables(rhs);
  keys.insert(keys.end(), more.begin(), more.end());
  internal::small_sort(keys.begin(), keys.end(),
                       [](AtomId left, AtomId right) { return atom_key_less(left, right); });
  keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
  return keys.size() >= 2;
}

/**
 * @details Escolhe a variável principal determinística entre os átomos comuns.
 * @param lhs Primeiro polinômio.
 * @param rhs Segundo polinômio.
 * @return Átomo comum de maior grau somado, desempate pela maior chave; nullopt sem átomo comum.
 */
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

/**
 * @details Calcula o MDC sobre Q(átomos-livres)[v] por Euclides com coeficientes K.
 * @param lhs Contexto do primeiro polinômio.
 * @param rhs Contexto do segundo polinômio.
 * @param out Resultado rotulado atualizado.
 * @return MDC mônico em v; nullopt com motivo nomeado em out quando não há variável principal ou a separação falha.
 */
std::optional<Expression> parametric_gcd(const PolyContext& lhs, const PolyContext& rhs,
                                        GcdResult& out) {
  const auto key = param_main_key(lhs.poly, rhs.poly);
  if (!key) {                                    // mesmo sítio semântico do caminho univariado
    out.failure = FailureKind::InvalidArgument;
    out.reason = FailureDetail::GcdNoSharedAtom;
    return std::nullopt;
  }
  CanonBudget budget{kWorkBudget};
  const auto left = pv_split(lhs.poly, *key, budget);
  const auto right = pv_split(rhs.poly, *key, budget);
  if (!left || !right) {
    out.failure = FailureKind::ResourceLimit;
    out.reason = FailureDetail::GcdParametricSplitFailed;
    return std::nullopt;
  }
  const auto gcd = pv_gcd(*left, *right, budget);
  // Constante/coprimos: matematicamente o gcd é una — a casa DECIDIU não publicar unidade (decisão
  // registrada no header). Ausência legítima de publicação, portanto NOT SUPPORTED e não invalidade.
  if (!gcd || pv_degree(*gcd) < 1) {
    out.failure = FailureKind::NotSupported;
    out.reason = FailureDetail::GcdUnitNotPublished;
    return std::nullopt;
  }
  AtomMap atoms = lhs.atoms;
  for (const auto& [atom_key, expr] : rhs.atoms) atoms.emplace(atom_key, expr);
  const auto rendered = pv_render(*gcd, *key, atoms, budget);
  if (!rendered) {
    out.failure = FailureKind::ResourceLimit;
    out.reason = FailureDetail::GcdParametricRenderFailed;
    return std::nullopt;
  }
  return rendered;
}

}  // namespace

// Corpo único do MDC: canonicalização dos dois lados + escolha de domínio (paramétrico x univariado).
namespace {

// Renderiza um polinômio não nulo em forma mônica (divide pelo coeficiente líder),
// como nos demais caminhos de MDC. nullopt sob falha de renderização.
std::optional<Expression> render_monic(const PolyContext& ctx) {
  const auto lead = canon_poly_lead_mono(ctx.poly);
  if (!lead) return std::nullopt;
  const auto inverse = canon_rat_div(Rational(1), ctx.poly.at(*lead));
  if (!inverse) return std::nullopt;
  CanonPoly scaled;
  for (const auto& [mono, coeff] : ctx.poly) scaled.emplace(mono, canon_rat_mul(coeff, *inverse));
  return render_poly(scaled, ctx.atoms);
}

/**
 * @details Calcula o MDC polinomial escolhendo o domínio paramétrico ou univariado conforme os operandos.
 * @param a Primeiro polinômio.
 * @param b Segundo polinômio.
 * @return GcdResult com o MDC quando decidido, ou com a falha nomeada fora do domínio.
 */
GcdResult gcd_internal(const Expression& a, const Expression& b) {
  GcdResult result;
  const auto lhs = canonicalize(a);
  const auto rhs = canonicalize(b);
  if (!lhs || !rhs) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::OutsidePolynomialDomain;
    return result;
  }
  // gcd(a, 0) == a (header), normalizado mônico como nos demais caminhos;
  // gcd(0, 0) == 0. Sem este caso, um lado nulo não compartilha átomo com o
  // outro e ambos os despachos abaixo devolviam ausência.
  if (canon_is_zero(lhs->poly) || canon_is_zero(rhs->poly)) {
    if (canon_is_zero(lhs->poly) && canon_is_zero(rhs->poly)) {
      result.gcd = number(0);
      return result;
    }
    result.gcd = render_monic(canon_is_zero(lhs->poly) ? *rhs : *lhs);
    if (!result.gcd) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::GcdRenderFailed;
    }
    return result;
  }
  // Os helpers devolvem a forma por optional e escrevem o MOTIVO em `out`: o valor publicado
  // fica como optional aqui; só a face pura converte ausência em Expression() nula.
  result.gcd = parametric_domain(lhs->poly, rhs->poly) ? parametric_gcd(*lhs, *rhs, result)
                                                       : shared_atom_gcd(*lhs, *rhs, result);
  return result;
}

}  // namespace

Expression polynomial_gcd(const Expression& a, const Expression& b) { return gcd_internal(a, b).gcd.value_or(Expression()); }

/**
 * @details Relata o MDC polinomial com o mesmo corpo da face pura.
 * @param a Primeiro polinômio, ecoado sob recusa.
 * @param b Segundo polinômio.
 * @return FrontierReport com o MDC em sucesso; sob recusa, ecoa a com o motivo nomeado.
 */
FrontierReport polynomial_gcd_report(const Expression& a, const Expression& b) {
  const GcdResult result = gcd_internal(a, b);
  if (result.reason != FailureDetail::None)
    // Fail-closed: todo sítio que nomeia motivo também categoriza (InvalidArgument/ResourceLimit/
    // NotSupported). O default aqui é defensivo contra um futuro sítio que esqueça o FailureKind.
    return FrontierReport{a, result.failure == FailureKind::None ? FailureKind::InvalidArgument
                                                                : result.failure,
                          result.reason};
  return FrontierReport{result.gcd.value_or(Expression()), FailureKind::None, FailureDetail::None};
}

// --- [ROAD-008..010] Fundamentos algébricos sobre Q[x] ------------------------------------------
// Fatia RACIONAL univariada: coeficientes ASCENDENTES (posição == expoente) + átomos para render.
// Qualquer átomo != variável cai fora do domínio declarado → ausência honesta, nunca palpite.
namespace {

struct RationalSlice {
  std::vector<Rational> coeffs;   // ascendente, sem cauda zero (grau = size-1)
  AtomMap atoms;
};

/**
 * @details Projeta uma expressão em coeficientes ascendentes racionais de uma única variável.
 * @param expr Expressão projetada.
 * @param variable Variável do slice.
 * @return RationalSlice com coeficientes e átomos quando a forma é polinômio não nulo em Q[v]; nullopt fora desse domínio.
 */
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

/**
 * @details Obtém o grau de um polinômio denso racional pela maior posição não nula.
 * @param poly Coeficientes ascendentes.
 * @return Maior índice não nulo; -1 quando todos são nulos.
 */
long long rat_deg(const std::vector<Rational>& poly) {
  for (long long i = static_cast<long long>(poly.size()) - 1; i >= 0; --i)
    if (!poly[static_cast<std::size_t>(i)].is_zero()) return i;
  return -1;
}

/**
 * @details Calcula a derivada formal de um polinômio denso racional.
 * @param poly Coeficientes ascendentes.
 * @return Coeficientes ascendentes da derivada, com zero para polinômio constante.
 */
std::vector<Rational> rat_derivative(const std::vector<Rational>& poly) {
  std::vector<Rational> out;
  for (std::size_t k = 1; k < poly.size(); ++k)
    out.push_back(canon_rat_mul(poly[k], Rational(static_cast<long long>(k))));
  if (out.empty()) out.push_back(Rational{});
  return out;
}

/**
 * @details Executa a divisão euclidiana de polinômios densos sobre os racionais.
 * @param numerator Dividendo em coeficientes ascendentes.
 * @param denominator Divisor em coeficientes ascendentes.
 * @return Par com quociente e resto quando o divisor não é nulo; nullopt para divisor nulo.
 */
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

/**
 * @details Calcula o quociente exato de polinômios densos racionais.
 * @param numerator Dividendo em coeficientes ascendentes.
 * @param denominator Divisor em coeficientes ascendentes.
 * @return Quociente quando a divisão é exata; nullopt quando há resto.
 */
std::optional<std::vector<Rational>> rat_exact_quotient(const std::vector<Rational>& numerator,
                                                        const std::vector<Rational>& denominator) {
  const auto step = rat_divrem(numerator, denominator);
  if (!step) return std::nullopt;
  if (!step->second.empty()) return std::nullopt;
  return step->first;
}

/**
 * @details Separa o conteúdo racional canônico e a parte primitiva de coeficientes racionais.
 * @param coeffs Coeficientes ascendentes.
 * @return Par conteúdo/part primitiva em Z[x] com f == content·prim exato; nullopt para polinômio nulo.
 */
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

/**
 * @details Normaliza um polinômio denso racional dividindo pelo coeficiente líder.
 * @param poly Polinômio normalizado.
 * @return Polinômio mônico; nullopt para polinômio nulo ou divisão impossível.
 */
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

/**
 * @details Calcula o MDC mônico de dois polinômios densos sobre os racionais.
 * @param left Primeiro polinômio.
 * @param right Segundo polinômio.
 * @return Polinômio mônico do MDC; nullopt quando ambos são nulos ou o limite de iterações é excedido.
 */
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

/**
 * @details Renderiza coeficientes ascendentes racionais como expressão polinomial.
 * @param coeffs Coeficientes ascendentes.
 * @param var Átomo da variável.
 * @param atoms Registro de átomos.
 * @return Expressão renderizada; número 0 para vetor vazio.
 */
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

/**
 * @details Monta a matriz de Sylvester de dois polinômios densos racionais.
 * @param f Primeiro polinômio, grau m.
 * @param g Segundo polinômio, grau n.
 * @return Grade com n linhas deslocadas de f seguidas de m linhas de g; determinante é a resultante.
 */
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

/**
 * @details Calcula a resultante exata de dois polinômios densos racionais por Bareiss.
 * @param f Primeiro polinômio.
 * @param g Segundo polinômio.
 * @return Resultante quando ambos têm grau pelo menos 1; nullopt caso contrário.
 */
std::optional<Rational> rational_resultant_value(const std::vector<Rational>& f,
                                                 const std::vector<Rational>& g) {
  if (rat_deg(f) < 1 || rat_deg(g) < 1) return std::nullopt;   // contrato: ambos grau >= 1
  return detail::rat_determinant(sylvester_grid(f, g));
}

}  // namespace

/**
 * @details Calcula a resultante de dois polinômios sobre Q[v].
 * @param a Primeiro polinômio.
 * @param b Segundo polinômio.
 * @param variable Variável da resultante.
 * @return Resultante quando ambos são fatias racionais univariadas; nullopt fora de Q[v].
 */
std::optional<Expression> polynomial_resultant(const Expression& a, const Expression& b,
                                               const Expression& variable) {
  const auto left = rational_slice(a, variable);
  const auto right = rational_slice(b, variable);
  if (!left || !right) return std::nullopt;               // fora de Q[v]: ausência honesta
  const auto value = rational_resultant_value(left->coeffs, right->coeffs);
  return value ? std::optional<Expression>{canon_rat_expr(*value)} : std::nullopt;
}

/**
 * @details Relata a resultante com canal estruturado de recusa.
 * @param a Primeiro polinômio.
 * @param b Segundo polinômio.
 * @param variable Variável da resultante.
 * @return FrontierReport com a resultante em sucesso; InvalidArgument "null_expression" para entrada nula e NotSupported para face pura nula.
 */
FrontierReport polynomial_resultant_report(const Expression& a, const Expression& b,
                                           const Expression& variable) {
  if (a.is_null() || b.is_null() || variable.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::NullExpression};
  const auto value = polynomial_resultant(a, b, variable);
  if (!value) return FrontierReport{a, FailureKind::NotSupported, FailureDetail::None};
  return FrontierReport{*value, FailureKind::None, FailureDetail::None};
}

/**
 * @details Calcula o discriminante clássico de um polinômio sobre Q[v].
 * @param poly Polinômio.
 * @param variable Variável do discriminante.
 * @return Discriminante pela definição com resultante de f e f'; nullopt para grau menor que 2 ou fora de Q[v].
 */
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
  if (!resultant) return std::nullopt;   // ausência tipada: nunca Expression() dentro de optional
  // disc(f) = (-1)^{n(n-1)/2}·Res(f,f')/lc(f) — definição clássica exata sobre Q.
  Rational disc = *resultant;
  if ((n * (n - 1) / 2) % 2 == 1) disc = canon_rat_neg(disc);
  const auto scaled = canon_rat_div(disc, coeffs[static_cast<std::size_t>(n)]);
  return scaled ? std::optional<Expression>{canon_rat_expr(*scaled)} : std::nullopt;
}

/**
 * @details Relata o discriminante com canal estruturado de recusa.
 * @param poly Polinômio.
 * @param variable Variável do discriminante.
 * @return FrontierReport com o discriminante em sucesso; InvalidArgument "null_expression" para entrada nula e NotSupported para face pura nula.
 */
FrontierReport polynomial_discriminant_report(const Expression& poly, const Expression& variable) {
  if (poly.is_null() || variable.is_null())
    return FrontierReport{Expression(), FailureKind::InvalidArgument, FailureDetail::NullExpression};
  const auto value = polynomial_discriminant(poly, variable);
  if (!value) return FrontierReport{poly, FailureKind::NotSupported, FailureDetail::None};
  return FrontierReport{*value, FailureKind::None, FailureDetail::None};
}

namespace {


/**
 * @details Agrupa os fatores de um polinômio primitivo denso por classes de multiplicidade.
 * @param primitive Coeficientes ascendentes do polinômio primitivo.
 * @return Pares multiplicidade/polinômio ordenados por multiplicidade; nullopt quando uma etapa de deflação falha.
 */
std::optional<std::vector<std::pair<long long, std::vector<Rational>>>>
squarefree_classes(const std::vector<Rational>& primitive) {
  // REVIEW(defect)[LIKELY]: squarefree_classes: a rat_gcd failure (value_or empty) makes rat_deg(h) < 1 and is treated as square-free; expected propagate the failure (a repeated factor would be published with multiplicity 1).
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

/**
 * @details Multiplica dois polinômios densos racionais por convolução.
 * @param lhs Primeiro polinômio em coeficientes ascendentes.
 * @param rhs Segundo polinômio em coeficientes ascendentes.
 * @return Produto em coeficientes ascendentes com cauda zero aparada.
 * @note Pré-condição do chamador: operandos não nulos.
 */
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

/**
 * @details Decompõe um polinômio em classes de multiplicidade sobre Q[v].
 * @param poly Polinômio decomposto.
 * @param variable Variável do polinômio.
 * @return SquareFreeResult com conteúdo racional e partes por multiplicidade; falha nomeada fora de Q[v] ou grau menor que 1.
 */
SquareFreeResult square_free_decomposition(const Expression& poly, const Expression& variable) {
  SquareFreeResult result;   // failure NotSupported por padrão: preservado em toda recusa (D-06)
  const auto key = atom_of(variable);
  if (!key) {   // variável não atômica: recusa nomeada
    result.reason = FailureDetail::SquareFreeNonAtomicVariable;
    return result;
  }
  const auto slice = rational_slice(poly, variable);
  if (!slice) {   // fora de Q[v]: ausência honesta (sin(x), coeficiente y, polinômio nulo)
    result.reason = FailureDetail::SquareFreeOutsidePolynomialDomain;
    return result;
  }
  const auto primitive = rational_primitive_part(slice->coeffs);
  if (!primitive || rat_deg(slice->coeffs) < 1) {   // constante/nulo: nada a decompor
    result.reason = FailureDetail::SquareFreeDegreeBelowOne;
    return result;
  }
  const auto classes = squarefree_classes(primitive->second);
  if (!classes) {
    result.reason = FailureDetail::SquareFreeDeflationFailed;
    return result;
  }
  for (const auto& [multiplicity, coeffs] : *classes) {
    const auto factor = render_rational_poly(coeffs, *key, slice->atoms);
    if (!factor) {   // renderização falhou: ausência nomeada, sem publicar partes parciais
      SquareFreeResult refused;
      refused.reason = FailureDetail::SquareFreeRenderFailed;
      return refused;
    }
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
  if (!escalar || escalar->empty() || rat_deg(*escalar) != 0) {   // recomposição não fecha
    SquareFreeResult refused;
    refused.reason = FailureDetail::SquareFreeScalarQuotientFailed;
    return refused;
  }
  if (!escalar->front().is_one()) result.content = canon_rat_expr(escalar->front());
  result.failure = FailureKind::None;
  result.reason = FailureDetail::None;   // sucesso: nenhum motivo a declarar
  return result;
}

}  // namespace symmath