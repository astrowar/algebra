// simplify_detail.cpp — ver simplify_detail.hpp. Constrói SEMPRE sobre internal/poly_canon:
// nenhuma segunda verdade canônica vive aqui (requisito do revisor da fase 3).
#include "internal/ast_args.hpp"
#include <climits>
#include "algebra/simplify_detail.hpp"

#include "internal/small_sort.hpp"  // [ROM-05]
#include <algorithm>

namespace symmath {
namespace algebra_detail {
// Declaracoes locais (uso so neste TU; removidas do header de detalhe).
bool mono_mentions(const MonoKey& mono, AtomId atom);
long long degree_in(const MonoKey& mono, AtomId atom);   // -1 quando ausente
std::optional<RatFn> rf_add(const RatFn& left, const RatFn& right, CanonBudget& budget);
std::optional<RatFn> rf_mul(const RatFn& left, const RatFn& right, CanonBudget& budget);
std::optional<RatFn> rf_reciprocal(const RatFn& fn, CanonBudget& budget);   // exige num != 0
std::optional<RatFn> rf_pow(const RatFn& fn, long long exponent, CanonBudget& budget);
bool rf_den_is_one(const RatFn& fn);


namespace {

/**
 * @details Constrói o polinômio canônico constante 1.
 * @return CanonPoly com o único monômio vazio de coeficiente 1.
 */
CanonPoly poly_one() {
  CanonPoly poly;
  poly.emplace(MonoKey{}, Rational(1));
  return poly;
}

/**
 * @details Coleta recursivamente os átomos de uma expressão dentro do orçamento.
 * @param expr Expressão percorrida.
 * @param budget Orçamento consumido pelo percurso.
 * @return Mapa átomo para expressão de origem; símbolos, constantes e funções são registrados quando o orçamento permite.
 */
AtomMap walk_atoms(const Expression& expr, CanonBudget& budget) {
  AtomMap atoms;
  if (expr.is_null() || !canon_budget_spend(budget, 1)) return atoms;
  if (expr.type() == identity_of(AtomicNodeType::Symbol) || expr.type() == identity_of(AtomicNodeType::Constant) ||
      expr.type() == identity_of(FunctionalNodeType::Fn)) {
    // Ponte string preservada (canon_atom_key, contrato solver/linalg); o registro
    // CanonAtoms é keyed por AtomId (A.9/L-STRINGS P1) — mesmo conteúdo => mesmo id.
    const auto key = canon_atom_key(expr, budget);
    if (key) atoms.emplace(atom_intern(*key), expr);
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    // Mescla mantendo a primeira ocorrência por chave (o mapa ordenado recusa duplicatas).
    for (const auto& entry : walk_atoms(ast_arg_at(expr, i), budget)) atoms.insert(entry);
  }
  return atoms;
}

/**
 * @details Eleva um racional a um expoente inteiro não negativo multiplicando dentro do orçamento.
 * @param value Racional elevado.
 * @param exponent Expoente inteiro.
 * @param budget Orçamento consumido por multiplicação.
 * @return Potência quando o orçamento é suficiente; nullopt sob esgotamento.
 */
std::optional<Rational> pow_rational(const Rational& value, long long exponent,
                                     CanonBudget& budget) {
  Rational acc(1);
  for (long long i = 0; i < exponent; ++i) {
    if (!canon_budget_spend(budget, 1)) return std::nullopt;
    acc = canon_rat_mul(acc, value);
  }
  return acc;
}

/// Dobra uma lista de partes convertidas a `RatFn` com `combine` (rf_add/rf_mul):
/// converte cada parte e combina no acumulador; qualquer conversão ou combinação
/// que falhe (incluindo esgotamento de orçamento) devolve nullopt. Sem identidade
/// neutra no acumulador: a primeira parte vira o acumulador sem combinar.
template <typename Combine>
std::optional<RatFn> fold_rat_fn(const std::vector<Expression>& parts,
                                 const Assumptions& assumptions, CanonBudget& budget,
                                 Combine combine) {
  std::optional<RatFn> acc;
  for (const Expression& part : parts) {
    const auto converted = rf_from_expr(part, assumptions, budget);
    if (!converted) return std::nullopt;
    acc = acc ? combine(*acc, *converted, budget) : converted;
    if (!acc) return std::nullopt;
  }
  return acc;
}

/**
 * @details Converte e soma termos como razão de polinômios canônicos.
 * @param terms Termos somados.
 * @param assumptions Hipóteses da conversão.
 * @param budget Orçamento consumido.
 * @return RatFn soma quando todos os termos convertem; nullopt caso contrário.
 * @note Delega a fold_rat_fn com rf_add (único dono do laço de conversão/dobra).
 */
std::optional<RatFn> add_terms(const std::vector<Expression>& terms,
                               const Assumptions& assumptions, CanonBudget& budget) {
  return fold_rat_fn(terms, assumptions, budget, rf_add);
}

/**
 * @details Converte e multiplica fatores como razão de polinômios canônicos.
 * @param factors Fatores multiplicados.
 * @param assumptions Hipóteses da conversão.
 * @param budget Orçamento consumido.
 * @return RatFn produto quando todos os fatores convertem; nullopt caso contrário.
 * @note Delega a fold_rat_fn com rf_mul (único dono do laço de conversão/dobra).
 */
std::optional<RatFn> mul_factors(const std::vector<Expression>& factors,
                                 const Assumptions& assumptions, CanonBudget& budget) {
  return fold_rat_fn(factors, assumptions, budget, rf_mul);
}

// Achatamento associativo (Add/Mul) vive UMA vez em poly_canon::canon_flatten — ver .hpp.

/**
 * @details Obtém a magnitude de um expoente inteiro negativo de um nó Pow de dois argumentos.
 * @param expr Nó consultado.
 * @return Valor positivo −expoente quando o expoente é inteiro negativo; nullopt caso contrário.
 */
std::optional<long long> negative_integer_rational_exponent(const Expression& expr) {
  if (ast_arg_count(expr) != 2 || ast_arg_at(expr, 1).type() != identity_of(NumericNodeType::Rational))
    return std::nullopt;
  const Rational exponent = ast_arg_at(expr, 1).rational_value();
  if (!exponent.is_integer() || exponent.sign() >= 0) return std::nullopt;
  // Expoente gigante fora de long long não é suportado: ausência honesta, nunca trap.
  if (!exponent.numerator().fits_long_long() || exponent.numerator().to_long_long() == LLONG_MIN)
    return std::nullopt;   // -LLONG_MIN é UB em long long
  return -exponent.numerator().to_long_long();
}

/**
 * @details Testa se uma expressão é uma potência com expoente inteiro negativo.
 * @param expr Expressão consultada.
 * @return true somente para Pow de dois argumentos com expoente inteiro negativo.
 */
bool is_negative_integer_power(const Expression& expr) {
  return expr.type() == identity_of(AlgebraicNodeType::Pow) && negative_integer_rational_exponent(expr).has_value();
}

}  // namespace

/**
 * @details Converte um polinômio canônico em expressão usando o registro de átomos.
 * @param poly Polinômio canônico renderizado.
 * @param atoms Registro de átomos.
 * @return Expressão renderizada; nullopt quando algum átomo não está no registro.
 */
std::optional<Expression> render_poly(const CanonPoly& poly, const AtomMap& atoms) {
  // Renderização única e determinística: poly_canon::canon_render com ordem por grau.
  return canon_render(poly, atoms, CanonRenderOrder::DegreeDesc);
}

/**
 * @details Testa se um monômio menciona um átomo.
 * @param mono Monômio consultado.
 * @param atom Átomo pesquisado.
 * @return true se algum fator do monômio usa o átomo.
 */
bool mono_mentions(const MonoKey& mono, AtomId atom) {
  for (const auto& entry : mono)
    // [POLÍTICA-STRINGS docs/politica_strings.md] comparação por ID internado — sem texto transitório.
    if (entry.first == atom) return true;
  return false;
}

/**
 * @details Obtém o expoente de um átomo em um monômio.
 * @param mono Monômio consultado.
 * @param atom Átomo cuja ocorrência é medida.
 * @return Expoente do átomo; -1 quando ausente.
 */
long long degree_in(const MonoKey& mono, AtomId atom) {
  for (const auto& entry : mono)
    if (entry.first == atom) return entry.second;   // id direto (forma canônica R1)
  return -1;
}

/**
 * @details Coleta os átomos expressionalmente presentes na árvore.
 * @param expr Árvore inspecionada.
 * @param budget Orçamento consumido.
 * @return Registro de átomos com suas chaves canônicas; nullopt quando o orçamento esgota.
 */
std::optional<AtomMap> collect_atoms(const Expression& expr, CanonBudget& budget) {
  if (expr.is_null()) return std::nullopt;
  const AtomMap atoms = walk_atoms(expr, budget);
  if (atoms.empty()) return std::nullopt;
  return atoms;
}


/**
 * @details Testa se um polinômio é univariado em um átomo.
 * @param poly Polinômio consultado.
 * @param atom Átomo da variável.
 * @return true somente quando todo monômio usa no máximo esse átomo.
 */
bool poly_univariate_in(const CanonPoly& poly, AtomId atom) {
  for (const auto& [mono, coeff] : poly)
    for (const auto& [key, exp] : mono)
      if (key != atom) return false;   // [POLÍTICA-STRINGS] id direto
  return true;
}

/**
 * @details Testa se um polinômio menciona um átomo.
 * @param poly Polinômio consultado.
 * @param atom Átomo pesquisado.
 * @return true se algum monômio menciona o átomo.
 */
bool poly_mentions(const CanonPoly& poly, AtomId atom) {
  for (const auto& [mono, coeff] : poly)
    if (mono_mentions(mono, atom)) return true;
  return false;
}

/**
 * @details Obtém o grau máximo de um átomo em um polinômio.
 * @param poly Polinômio consultado.
 * @param atom Átomo cuja ocorrência é medida.
 * @return Grau máximo do átomo; -1 quando ausente.
 */
long long poly_degree_in(const CanonPoly& poly, AtomId atom) {
  long long best = -1;
  for (const auto& [mono, coeff] : poly)
    best = std::max(best, degree_in(mono, atom));
  return best;
}

/**
 * @details Avalia um polinômio univariado exatamente em um racional.
 * @param poly Polinômio univariado.
 * @param atom Átomo da variável.
 * @param value Ponto de avaliação.
 * @param budget Orçamento consumido.
 * @return Valor exato; nullopt para monômio não univariado ou orçamento esgotado.
 */
std::optional<Rational> poly_eval_at(const CanonPoly& poly, AtomId atom,
                                     const Rational& value, CanonBudget& budget) {
  if (!poly_univariate_in(poly, atom)) return std::nullopt;
  Rational acc;
  for (const auto& [mono, coeff] : poly) {
    const auto powered = pow_rational(value, degree_in(mono, atom), budget);
    if (!powered) return std::nullopt;
    acc = canon_rat_add(acc, canon_rat_mul(coeff, *powered));
  }
  return acc;
}

// --- Razão de polinômios -------------------------------------------------------

namespace {


/**
 * @details Normaliza um polinômio escalando-o para forma mônica.
 * @param poly Polinômio normalizado.
 * @return Polinômio mônico; zero permanece zero.
 */
CanonPoly monic_scale(const CanonPoly& poly) {
  const auto lead = canon_poly_lead_mono(poly);
  if (!lead) return poly;
  const auto inverse = canon_rat_div(Rational(1), poly.at(*lead));
  if (!inverse) return poly;
  CanonPoly scaled;
  for (const auto& [mono, coeff] : poly) scaled.emplace(mono, canon_rat_mul(coeff, *inverse));
  return scaled;
}

/**
 * @details Lista os átomos distintos de um polinômio canônico.
 * @param poly Polinômio consultado.
 * @return AtomIds únicos ordenados por atom_key_less.
 */
std::vector<AtomId> atom_keys_of(const CanonPoly& poly) { return sorted_atom_keys(poly); }

/**
 * @details Lista os átomos presentes tanto no numerador quanto no denominador de uma razão.
 * @param fn Razão consultada.
 * @return Átomos comuns, em ordem léxica de chave.
 */
std::vector<AtomId> shared_atoms(const RatFn& fn) {
  const std::vector<AtomId> den_keys = atom_keys_of(fn.den);
  std::vector<AtomId> result;
  for (const AtomId key : atom_keys_of(fn.num))
    if (std::find(den_keys.begin(), den_keys.end(), key) != den_keys.end()) result.push_back(key);
  return result;
}

}  // namespace

/**
 * @details Converte uma expressão em razão de polinômios canônicos.
 * @param expr Expressão convertida.
 * @param assumptions Hipóteses usadas na conversão.
 * @param budget Orçamento consumido.
 * @return Razão de polinômios; nullopt fora do domínio racional suportado.
 */
std::optional<RatFn> rf_from_expr(const Expression& expr, const Assumptions& assumptions,
                                  CanonBudget& budget) {
  if (expr.is_null()) return std::nullopt;
  const auto canonical = canon_polynomial(expr, assumptions, budget);
  if (canonical) return RatFn{*canonical, poly_one()};
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational:
          return std::nullopt;   // forma fora do domínio racional: ausência honesta
          break;
        case NumericNodeType::Approximate:
          return std::nullopt;   // forma fora do domínio racional: ausência honesta
          break;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add: {
          std::vector<Expression> terms;
          canon_flatten(expr, identity_of(AlgebraicNodeType::Add), terms);
          return add_terms(terms, assumptions, budget);
        }
        case AlgebraicNodeType::Mul: {
          std::vector<Expression> factors;
          canon_flatten(expr, identity_of(AlgebraicNodeType::Mul), factors);
          return mul_factors(factors, assumptions, budget);
        }
        case AlgebraicNodeType::Pow: {
          const auto negative = negative_integer_rational_exponent(expr);
          if (!negative) return std::nullopt;
          const auto base = rf_from_expr(ast_arg_at(expr, 0), assumptions, budget);
          if (!base) return std::nullopt;
          const auto flipped = rf_reciprocal(*base, budget);
          return flipped ? rf_pow(*flipped, *negative, budget) : std::nullopt;
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expr.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expr.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expr.type().subtype)) {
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
      switch (static_cast<LinearAlgebraNodeType>(expr.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expr.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:
      switch (static_cast<QuantumNodeType>(expr.type().subtype)) {
        case QuantumNodeType::Commutator:
        case QuantumNodeType::AntiCommutator:
        case QuantumNodeType::Adjoint:
        case QuantumNodeType::TensorProduct:
        case QuantumNodeType::Count: break;
      }
      break;
    case NodeFamily::Count: break;
  }
  return std::nullopt;  // demais identidades fora do domínio racional  return std::nullopt;  // demais identidades fora do domínio racional
}

/**
 * @details Soma duas razões de polinômios canônicos.
 * @param left Somando da esquerda.
 * @param right Somando da direita.
 * @param budget Orçamento consumido.
 * @return Razão da soma; nullopt quando o orçamento esgota.
 */
std::optional<RatFn> rf_add(const RatFn& left, const RatFn& right, CanonBudget& budget) {
  const auto nd = canon_poly_mul(left.num, right.den, budget);
  const auto md = canon_poly_mul(right.num, left.den, budget);
  const auto dd = canon_poly_mul(left.den, right.den, budget);
  if (!nd || !md || !dd) return std::nullopt;
  return RatFn{canon_poly_add(*nd, *md), *dd};
}

/**
 * @details Multiplica duas razões de polinômios canônicos.
 * @param left Fator da esquerda.
 * @param right Fator da direita.
 * @param budget Orçamento consumido.
 * @return Razão do produto; nullopt quando o orçamento esgota.
 */
std::optional<RatFn> rf_mul(const RatFn& left, const RatFn& right, CanonBudget& budget) {
  const auto nn = canon_poly_mul(left.num, right.num, budget);
  const auto dd = canon_poly_mul(left.den, right.den, budget);
  if (!nn || !dd) return std::nullopt;
  return RatFn{*nn, *dd};
}

/**
 * @details Inverte uma razão de polinômios trocando numerador e denominador.
 * @param fn Razão invertida.
 * @param budget Orçamento consumido.
 * @return Razão recíproca; nullopt quando o denominador é zero.
 */
std::optional<RatFn> rf_reciprocal(const RatFn& fn, CanonBudget& budget) {
  if (canon_is_zero(fn.num) || !canon_budget_spend(budget, 1)) return std::nullopt;
  return RatFn{fn.den, fn.num};
}

/**
 * @details Eleva uma razão de polinômios a expoente inteiro.
 * @param fn Razão elevada.
 * @param exponent Expoente inteiro.
 * @param budget Orçamento consumido.
 * @return Razão elevada; nullopt quando o orçamento esgota ou a base é zero com expoente negativo.
 */
std::optional<RatFn> rf_pow(const RatFn& fn, long long exponent, CanonBudget& budget) {
  RatFn acc{poly_one(), poly_one()};
  RatFn base = fn;
  // REVIEW(contract)[LIKELY]: rf_pow with a negative exponent -> rem becomes ~2^64 and the loop effectively does not terminate; expected reciprocal handling or nullopt (only positive magnitudes currently reach it from rf_from_expr).
  unsigned long long rem = static_cast<unsigned long long>(exponent);
  while (rem > 0) {
    if (!canon_budget_spend(budget, 1)) return std::nullopt;
    if ((rem & 1ULL) != 0) {
      const auto next = rf_mul(acc, base, budget);
      if (!next) return std::nullopt;
      acc = *next;
    }
    rem >>= 1;
    if (rem == 0) break;
    const auto squared = rf_mul(base, base, budget);
    if (!squared) return std::nullopt;
    base = *squared;
  }
  return acc;
}

/**
 * @details Testa se o denominador de uma razão é o polinômio unitário.
 * @param fn Razão consultada.
 * @return true somente quando o denominador é o monômio vazio de coeficiente 1.
 */
bool rf_den_is_one(const RatFn& fn) {
  return fn.den.size() == 1 && fn.den.begin()->first.empty() && fn.den.begin()->second.is_one();
}

/**
 * @details Calcula o gcd mônico de dois polinômios univariados do mesmo átomo por Euclides.
 * @param a Polinômio da esquerda.
 * @param b Polinômio da direita.
 * @param budget Orçamento consumido.
 * @return Gcd mônico; nullopt quando ambos são zero, o orçamento esgota ou um passo falha.
 */
std::optional<CanonPoly> poly_gcd(const CanonPoly& a, const CanonPoly& b, CanonBudget& budget) {
  if (canon_is_zero(a) && canon_is_zero(b)) return std::nullopt;
  if (canon_is_zero(a)) return monic_scale(b);
  if (canon_is_zero(b)) return monic_scale(a);
  CanonPoly x = a;
  CanonPoly y = b;
  std::size_t guard = budget.remaining();
  while (!canon_is_zero(y) && guard-- > 0) {
    const auto step = canon_poly_div(x, y, budget);
    if (!step) return std::nullopt;
    x = y;
    y = step->second;
  }
  // REVIEW(defect)[LIKELY]: poly_gcd: the loop exits on guard-- == 0 before the remainder reaches zero and returns monic_scale(x) as if it were the gcd; expected nullopt on budget exhaustion (header promises nullopt).
  return monic_scale(x);
}

/**
 * @details Cancela fatores comuns entre numerador e denominador de uma razão.
 * @param fn Razão reduzida.
 * @param budget Orçamento consumido.
 * @return Razão com monômio comum e conteúdo constante comum cancelados; nullopt quando a redução falha.
 */
std::optional<RatFn> rf_reduce(const RatFn& fn, CanonBudget& budget) {
  // Cancelamento monominal comum (qualquer número de átomos): pi*e/(pi*e) -> 1, x*y+x / x -> y+1.
  // Antes só o caso univariado de UM átomo compartilhado reduzia (medido: (pi/e)*(e/pi)
  // publicava e*pi*(e*pi)^(-1) em vez de 1).
  const MonoKey common = mono_common_factor(poly_monomial_content(fn.num), poly_monomial_content(fn.den));
  RatFn reduced = fn;
  if (!common.empty()) {
    reduced.num = poly_div_by_monomial(fn.num, common);
    reduced.den = poly_div_by_monomial(fn.den, common);
  }
  // Conteúdo constante comum: 6/(6*e) -> 1/e (sem isto, a forma ficava 6*(6*e)^(-1)).
  const Rational const_common = rational_gcd(poly_constant_content(reduced.num),
                                             poly_constant_content(reduced.den));
  if (!const_common.is_zero() && !const_common.is_one()) {
    reduced.num = poly_div_by_constant(reduced.num, const_common);
    reduced.den = poly_div_by_constant(reduced.den, const_common);
  }
  const auto shared = shared_atoms(reduced);
  if (shared.size() != 1) return reduced;
  const AtomId atom = shared.front();
  if (!poly_univariate_in(reduced.num, atom) || !poly_univariate_in(reduced.den, atom))
    return reduced;
  const auto gcd = poly_gcd(reduced.num, reduced.den, budget);
  if (!gcd || poly_degree_in(*gcd, atom) <= 0) return reduced;
  const auto num_step = canon_poly_div(reduced.num, *gcd, budget);
  const auto den_step = canon_poly_div(reduced.den, *gcd, budget);
  if (!num_step || !den_step) return reduced;
  if (!num_step->second.empty() || !den_step->second.empty()) return reduced;   // divisão não exata
  return RatFn{num_step->first, den_step->first};
}

/**
 * @details Converte uma razão de polinômios em expressão.
 * @param fn Razão convertida.
 * @param atoms Registro de átomos.
 * @return Expressão renderizada; nullopt quando um átomo não está no registro.
 */
std::optional<Expression> rf_to_expr(const RatFn& fn, const AtomMap& atoms) {
  if (canon_is_zero(fn.num)) return number(0);
  const auto numerator = render_poly(fn.num, atoms);
  const auto denominator = render_poly(fn.den, atoms);
  if (!numerator || !denominator) return std::nullopt;
  if (rf_den_is_one(fn)) return numerator;
  if (const auto den_rat = denominator->try_rational(); den_rat && !den_rat->is_zero())
    return make_mul({*numerator, canon_rat_expr(Rational(den_rat->denominator(), den_rat->numerator()))});
  return make_mul({*numerator, make_pow(*denominator, number(-1))});
}

// --- Domínio ------------------------------------------------------------------------

namespace {

/**
 * @details Coleta recursivamente as bases de potências com expoente inteiro negativo sem duplicar.
 * @param expr Expressão percorrida.
 * @return Bases de denominador em pré-ordem; cada base distinta aparece uma vez.
 */
std::vector<Expression> walk_denominators(const Expression& expr) {
  std::vector<Expression> out;
  if (expr.is_null()) return out;
  if (is_negative_integer_power(expr)) {
    const Expression base = ast_arg_at(expr, 0);
    if (std::find(out.begin(), out.end(), base) == out.end()) out.push_back(base);
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    for (const Expression& child_base : walk_denominators(ast_arg_at(expr, i))) {
      if (std::find(out.begin(), out.end(), child_base) == out.end()) out.push_back(child_base);
    }
  }
  return out;
}

}  // namespace

/**
 * @details Coleta os denominadores estruturais de uma expressão em pré-ordem com deduplicação.
 * @param expr Árvore percorrida.
 * @param out Destino dos denominadores coletados.
 * @return Nenhum valor; bases de Pow com expoente inteiro negativo são acrescentadas sem duplicatas.
 */
void collect_denominators(const Expression& expr, std::vector<Expression>& out) {
  for (const Expression& base : walk_denominators(expr))
    if (std::find(out.begin(), out.end(), base) == out.end()) out.push_back(base);
}

/**
 * @details Extrai a forma linear de um polinômio canônico em um átomo.
 * @param poly Polinômio canônico consultado.
 * @param atom Átomo da variável.
 * @param variable Expressão da variável.
 * @return LinearForm c*v + d com slope não nulo; nullopt para monômio não linear ou slope zero.
 */
std::optional<LinearForm> as_linear(const CanonPoly& poly, AtomId atom,
                                    const Expression& variable) {
  Rational slope;
  Rational intercept;
  bool has_slope = false;
  for (const auto& [mono, coeff] : poly) {
    if (mono.empty()) {
      intercept = coeff;
      continue;
    }
    if (mono.size() != 1 || mono[0].first != atom ||
        mono[0].second != 1u) return std::nullopt;   // [POLÍTICA-STRINGS] id direto
    slope = coeff;
    has_slope = true;
  }
  if (!has_slope || slope.is_zero()) return std::nullopt;
  return LinearForm{variable, slope, intercept};
}

/**
 * @details Obtém a raiz de uma forma linear.
 * @param form Forma linear consultada.
 * @return Raiz exata -intercept/slope; zero defensivo quando slope é zero.
 */
Rational linear_root(const LinearForm& form) {
  // as_linear garante slope != 0; a ausência defensiva vira zero (nunca trap).
  return canon_rat_div(canon_rat_neg(form.intercept), form.slope).value_or(Rational());
}

}  // namespace algebra_detail
}  // namespace symmath
