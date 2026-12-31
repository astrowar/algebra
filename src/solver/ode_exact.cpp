// Resolucao SIMBOLICA de EDOs (EDO-006) — ver include/symmath/solver/ode_exact.hpp.
//
// Escopo IMPLEMENTADO nesta fase (EDO-006.1): DirectIntegrate, y^(n) = f(x), por n primitivas
// sucessivas do oraculo `integrate` (ConstantPolicy::None: cada nivel traz sua propria constante
// fresca do kernel polinomial, nunca o simbolo global "C"). Demais classes devolvem ausencia
// NotSupported honesta ate suas fases.
//
// VERIFICACAO OBRIGATORIA (contrato da casa): a familia publicada é diferenciada `order` vezes e
// o residuo da EDO vai a full_simplify; so publica com igualdade ESTRUTURAL a zero. Nao-provado
// vira ausencia ResourceLimit — jamais palpite. Status fica em Generic (SOLV-002: completude
// so com prova de cobertura; o kernel "diferenca de duas soluções eh polinômio de grau < n" eh
// matematico mas nao maquina-provado aqui).
#include "calculus/integ_radical.hpp"   /* provador da família de radicais */
#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"    /* [REUSE] canon_rat_* — aritmética canônica ÚNICA */
#include "internal/rat_detail.hpp"    /* literal_rational_of: expoentes dobráveis do adapter */
#include "solver/solve_detail.hpp"    /* solver_detail::univariate_coeffs (DensePoly) */
#include "internal/sqrt_detail.hpp"   /* [REUSE] detail::exact_sqrt — raiz exata compartilhada */
#include "numeric/num_detail.hpp"      /* [REUSE] num_detail::exact_power — potência racional inteira ÚNICA */
#include "internal/nonzero_canon.hpp"  /* [CANON-NONZERO] forma canônica do sujeito nonzero(...) */
#include "solver/ode_common.hpp"       // nth_derivative/integrable_step (versões únicas)
#include "symmath/solver/ode_exact.hpp"
#include <chrono>
#include "symmath/solver/ode_families.hpp"  // dispatch de Bernoulli/homogênea/exata detectadas

#include <algorithm>
#include <utility>
#include <vector>

#include "symmath/algebra/complex.hpp"          // complex_conjugate/real_part (bases reais)
#include "symmath/algebra/trigonometric.hpp"    // trig_reduce: camada trig do cascade de prova
#include "symmath/algebra/expand.hpp"           // expand: apresentação canônica do polinômio de Hermite
#include "symmath/algebra/rational.hpp"         // together: forma racional de gy (condição de divisão)
#include "symmath/algebra/simplify.hpp"        // full_simplify: canonico antes de provar zero
#include "symmath/calculus/differentiate.hpp"  // value_of(differentiate(e, x, ordem))
#include "symmath/calculus/integrate.hpp"      // oraculo de primitivas
#include "symmath/linalg/solve.hpp"            // coefficient_arrays + linear_solve (sistema das constantes)
#include "symmath/core/equivalence.hpp"        // structural_less (chaves) + equivalent (prova-de-resíduo, SHC-109)
#include "symmath/core/identifier_generator.hpp"

#include "solver/ode_special.hpp"              // EDO-008: cascate de funções especiais definidas por EDO

#include "symmath/core/format.hpp"
#include "internal/small_sort.hpp"

namespace symmath {

namespace {

// collect_ids/fresh_constants: versões únicas em solver/ode_common.hpp.

// ===== Combinador local de termos semelhantes (prova de resíduo) =====
// Normalização polinomial LOCAL e conservadora: expande produtos sobre somas (axiomas do anel),
// trata qualquer outra folha como átomo OPACO e acumula coeficientes racionais EXATOS via
// Integer (corpo — nunca aproximação). Duas identidades extras, ambas exatas na semântica da
// casa: exp(a)·exp(b) soma argumentos (sem ambiguidade de ramo) e pow(base racional positiva,
// expoente racional) acumula/soma expoentes. Orçamento determinístico: estourado ⇒ false
// (ausência tipada), jamás palpite. Full_simplify continua sendo a PRIMEIRA tentativa; isto é a
// segunda camada porque ele deixa inertes casos como 2·(½p)−p ou (−√2)²−2 (medido na fase .4).
struct AtomOrder {
  bool operator()(const Expression& left, const Expression& right) const {
    return structural_less(left, right);
  }
};

struct FactorKeyOrder {
  bool operator()(const std::vector<Expression>& left,
                  const std::vector<Expression>& right) const {
    for (std::size_t i = 0; i < std::min(left.size(), right.size()); ++i)
      if (left[i] != right[i]) return structural_less(left[i], right[i]);
    return left.size() < right.size();
  }
};

using ExponentMap = flat_ordered_map<std::vector<Expression>, Rational, FactorKeyOrder>;   // [MAP-VECTOR]

/**
 * @details Ordena lexicograficamente dois mapas de expoentes, comparando primeiro as chaves e depois os expoentes.
 * @param left primeiro mapa de expoentes
 * @param right segundo mapa de expoentes
 * @return true somente quando left precede right na ordem total.
 */
bool exponent_map_less(const ExponentMap& left, const ExponentMap& right) {
  FactorKeyOrder key_order;
  auto it_left = left.begin();
  auto it_right = right.begin();
  while (it_left != left.end() && it_right != right.end()) {
    if (!key_order(it_left->first, it_right->first)) return false;
    if (key_order(it_right->first, it_left->first)) return true;
    if (it_left->second < it_right->second) return true;
    if (it_right->second < it_left->second) return false;
    ++it_left;
    ++it_right;
  }
  return it_left == left.end() && it_right != right.end();
}

struct FactorKey {
  std::vector<Expression> plain;   // fatores-átomo fora de exp/racional/pow racional
  ExponentMap exps;                // contribuições canônicas dos argumentos de exp
  ExponentMap powers;              // [EDO-010] expoentes INTEIROS por base arbitrária: b^m·b^n=b^{m+n}
  ExponentMap radicals;            // potências racionais de bases racionais positivas
  /**
   * @details Ordena chaves de fator por ordem lexicográfica sobre as partes planas, de expoentes, de potências e de radicais.
   * @param other chave a comparar
   * @return true somente quando esta chave precede other.
   */
  bool operator<(const FactorKey& other) const {
    FactorKeyOrder order;
    if (order(plain, other.plain)) return true;
    if (order(other.plain, plain)) return false;
    if (exponent_map_less(exps, other.exps)) return true;
    if (exponent_map_less(other.exps, exps)) return false;
    if (exponent_map_less(powers, other.powers)) return true;      // [EDO-010] chaves distintas
    if (exponent_map_less(other.powers, powers)) return false;     // por expoente-inteiro ≠
    return exponent_map_less(radicals, other.radicals);            // precisam ser ORDER-distintas
  }
};

/**
 * @details Multiplica dois racionais por aritmética canônica, como fachada fina sobre a aritmética única da casa.
 * @param left fator
 * @param right fator
 * @return produto exato left · right.
 */
Rational rational_product(const Rational& left, const Rational& right) {
  return canon_rat_mul(left, right);
}

/**
 * @details Soma dois racionais por aritmética canônica, como fachada fina sobre a aritmética única da casa.
 * @param left somando
 * @param right somando
 * @return soma exata left + right.
 */
Rational rational_sum(const Rational& left, const Rational& right) {
  return canon_rat_add(left, right);
}

/**
 * @details Achata somas recursivamente em uma lista de termos, tratando nós que não são soma como um único termo.
 * @param expression expressão a achatar
 * @return lista de termos achatados, em ordem.
 */
std::vector<Expression> flatten_algebraic_add(const Expression& expression) {
  std::vector<Expression> terms;
  if (expression.type() == identity_of(AlgebraicNodeType::Add)) {
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const std::vector<Expression> flattened = flatten_algebraic_add(ast_arg_at(expression, ast_arg_i));
      terms.insert(terms.end(), flattened.begin(), flattened.end());
    }
    return terms;
  }
  terms.push_back(expression);
  return terms;
}

/**
 * @details Achata produtos recursivamente em uma lista de fatores, tratando nós que não são produto como um único fator.
 * @param expression expressão a achatar
 * @return lista de fatores achatados, em ordem.
 */
std::vector<Expression> flatten_algebraic_mul(const Expression& expression) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const std::vector<Expression> flattened = flatten_algebraic_mul(ast_arg_at(expression, ast_arg_i));
      factors.insert(factors.end(), flattened.begin(), flattened.end());
    }
    return factors;
  }
  factors.push_back(expression);
  return factors;
}

ExponentMap accumulate_exponent(const Expression& argument, const ExponentMap& exponents);

// Monômio parcial: coeficiente racional × chave (átomos + exponenciais + radicais).
struct Monomial {
  Rational coefficient{1};
  std::vector<Expression> plain;
  ExponentMap exps;
  ExponentMap powers;   // [EDO-010] expoentes inteiros por base (símbolos conta como base^1)
  ExponentMap radicals;
};

/**
 * @details Funde um mapa de expoentes em outro somando expoentes por chave e removendo chaves cujo expoente resultante é zero.
 * @param target mapa base
 * @param addition mapa a fundir
 * @return cópia de target com addition fundido.
 */
ExponentMap merge_exponent_maps(const ExponentMap& target, const ExponentMap& addition) {
  ExponentMap merged = target;
  for (const auto& entry : addition) {
    const Rational sum = rational_sum(merged.count(entry.first) ? merged[entry.first]
                                                                : Rational{0},
                                      entry.second);
    if (sum.is_zero()) merged.erase(entry.first);   // expoente nulo SOME do monômio
    else merged[entry.first] = sum;
  }
  return merged;
}

/**
 * @details Remove do mapa de expoentes as entradas cujo expoente é zero, para manter a consistência das chaves de monômios.
 * @param exponents mapa a podar
 * @return cópia de exponents sem entradas de expoente zero.
 */
ExponentMap prune_zero_exponents(const ExponentMap& exponents) {
  ExponentMap pruned = exponents;
  std::vector<std::vector<Expression>> dead;
  for (const auto& entry : pruned)
    if (entry.second.is_zero()) dead.push_back(entry.first);
  for (const auto& key : dead) pruned.erase(key);
  return pruned;
}

// Resultado de factorize_rational_power: em falha (matched == false) coefficient
// e radicals devolvem os valores de entrada intactos, como antes.
struct RationalPowerFactorization {
  bool matched = false;
  Rational coefficient{1};
  ExponentMap radicals;
};

/**
 * @details Fatora uma potência de base racional positiva e expoente racional: expoente inteiro dobra no coeficiente; expoente fracionário acumula nos radicais.
 * @param term nó de potência a fatorar
 * @param coefficient coeficiente acumulado de entrada
 * @param radicals mapa de radicais de entrada
 * @return fatoração com matched somente quando a potência se encaixa no padrão de base racional positiva.
 */
RationalPowerFactorization factorize_rational_power(const Expression& term,
                                                    const Rational& coefficient,
                                                    const ExponentMap& radicals) {
  RationalPowerFactorization result;
  result.coefficient = coefficient;
  result.radicals = radicals;
  const auto base = ast_arg_at(term, 0).try_rational();
  const auto exponent = ast_arg_at(term, 1).try_rational();
  if (!base || !exponent) return result;
  if (exponent->denominator() == Integer{1}) {
// REVIEW(defect)[likely]: integer exponent > LLONG_MAX -> to_long_long traps before exact_power's own bound; expected fits_long_long check and unmatched return.
    const auto powered = num_detail::exact_power(*base, exponent->numerator().to_long_long());
    if (!powered) return result;
    result.coefficient = rational_product(coefficient, *powered);
    result.matched = true;
    return result;
  }
  if (base->is_negative() || base->is_zero()) return result;   // ramo: só base positiva
  const std::vector<Expression> key{ast_arg_at(term, 0)};
  result.radicals[key] = rational_sum(result.radicals[key], *exponent);
  result.matched = true;
  return result;
}

/**
 * @details Fatora um fator de um monômio — produtos recursivos, racionais, exponenciais, potências racionais e potências de expoente inteiro sobre bases arbitrárias — acumulando-os em coeficientes, expoentes, potências e radicais, com orçamento de profundidade.
 * @param factor fator a fatorar
 * @param monomial monômio a acumular
 * @param budget orçamento de recursão restante
 */
void factorize_factor(const Expression& factor, Monomial& monomial, unsigned& budget) {
  if (--budget == 0) return;   // estouro: resto fica inerte e a prova falha honestamente
  if (factor.type() == identity_of(AlgebraicNodeType::Mul)) {
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(factor); ++ast_arg_i) {
      const Expression inner = ast_arg_at(factor, ast_arg_i);
      factorize_factor(inner, monomial, budget);
    }
    return;
  }
  if (auto value = factor.try_rational()) {
    monomial.coefficient = rational_product(monomial.coefficient, *value);
    return;
  }
  if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp) {
    monomial.exps = accumulate_exponent(ast_arg_at(factor, 0), monomial.exps);
    return;
  }
  if (factor.type() == identity_of(AlgebraicNodeType::Pow)) {
    const RationalPowerFactorization factored =
        factorize_rational_power(factor, monomial.coefficient, monomial.radicals);
    if (factored.matched) {
      monomial.coefficient = factored.coefficient;
      monomial.radicals = factored.radicals;
      return;
    }
  }
  /* [EDO-010/POWERS] Expoente INTEIRO sobre base ARBITRÁRIA: b^m·b^n = b^{m+n} é identadamente
   * verdade para inteiros m,n (produto iterado; negativo incluído, base≠0 — condição que o domínio
   * da EDO já carrega). Sem isto x²·x^(−3) e x^(−1) ficavam átominos DISTINTOS e resíduos como
   * os de Cauchy-Euler (raízes distintas: C₂/x) não fechavam a prova — medido na missão EDO-010.
   * ADITIVO na prova: só amplia a capacidade de canonicalizar; publicação continua gateada pelo
   * residuo zero. */
  if (factor.type() == identity_of(AlgebraicNodeType::Pow)) {
    const auto power = ast_arg_at(factor, 1).try_rational();
    if (power && power->denominator() == Integer{1}) {
      /* Torre de potências INTEIRAS dobra na mesma chave de base (medido: full_simplify deixava
       * 4x·(x²)⁻¹ spelling não-aplacado; sem o fold, pow(pow(x,2),−1) e pow(x,k) teriam chaves
       * DISTINTAS e o resíduo da rota linear Riccati/LFO não fechava).
       * (b^m)^n = b^{mn} para inteiros é identidade exata (produto iterado). */
      Expression base = ast_arg_at(factor, 0);
      Rational merged_exponent = *power;
      while (base.type() == identity_of(AlgebraicNodeType::Pow)) {
        const auto inner_power = ast_arg_at(base, 1).try_rational();
        if (!inner_power || inner_power->denominator() != Integer{1}) break;
        merged_exponent = rational_product(merged_exponent, *inner_power);
        base = ast_arg_at(base, 0);
      }
      const std::vector<Expression> key{base};
      const Rational merged = rational_sum(monomial.powers.count(key) ? monomial.powers[key]
                                                                      : Rational{0},
                                           merged_exponent);
      if (merged.is_zero()) monomial.powers.erase(key);   // expoente nulo some do monômio
      else monomial.powers[key] = merged;
      return;
    }
  }
  /* Símbolo puro entra como base^1: alinha "x" com pow(x,k) no MESMO acumulador (senão
   * x·x^(−1)≠1 e D(x)=1·x vazaria como átomo distinto de x¹). */
  if (factor.try_symbol_identity()) {
    monomial.powers[{factor}] = rational_sum(monomial.powers.count({factor})
                                                 ? monomial.powers[{factor}]
                                                 : Rational{0},
                                             Rational{1});
    return;
  }
  monomial.plain.push_back(factor);
}

/**
 * @details Expande uma expressão distributivamente em monômios, abrindo produtos sobre todas as somas aninhadas e fundindo coeficientes e expoentes.
 * @param expression expressão a expandir
 * @param out lista de saída que recebe os monômios
 * @param budget orçamento de expansão
 * @return false quando o orçamento ou o teto de expansão de 512 monômios é estourado.
 */
bool expand_monomials(const Expression& expression, std::vector<Monomial>& out,
                      unsigned& budget) {
  if (expression.type() == identity_of(AlgebraicNodeType::Add)) {
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression term = ast_arg_at(expression, ast_arg_i);
      if (!expand_monomials(term, out, budget)) return false;
    }
    return true;
  }
  if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Monomial> partial{Monomial{}};
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression factor = ast_arg_at(expression, ast_arg_i);
      std::vector<Monomial> factor_terms;
      if (!expand_monomials(factor, factor_terms, budget)) return false;
      std::vector<Monomial> merged;
      for (const Monomial& left : partial)
        for (const Monomial& right : factor_terms) {
          Monomial product;
          product.coefficient = rational_product(left.coefficient, right.coefficient);
          product.plain = left.plain;
          for (const Expression& atom : right.plain) product.plain.push_back(atom);
          internal::small_sort(product.plain.begin(), product.plain.end(), AtomOrder{});
          product.exps = merge_exponent_maps(left.exps, right.exps);
          product.powers = merge_exponent_maps(left.powers, right.powers);
          product.radicals = merge_exponent_maps(left.radicals, right.radicals);
          merged.push_back(product);
        }
      partial.swap(merged);
      if (partial.size() > 512u) return false;   // teto determinístico de expansão
    }
    for (Monomial& monomial : partial) out.push_back(monomial);
    return true;
  }
  Monomial monomial;
  factorize_factor(expression, monomial, budget);
  out.push_back(monomial);
  return true;
}

/**
 * @details Dobra expoentes inteiros sobreviventes nos radicais de um monômio em fatores racionais do seu coeficiente.
 * @param monomial monômio a dobrar
 * @return cópia de monomial com radicais integrais dobrados no coeficiente.
 */
Monomial fold_integral_radicals(const Monomial& monomial) {
  Monomial folded = monomial;
  std::vector<std::vector<Expression>> integral_keys;
  for (const auto& entry : folded.radicals) {
    if (entry.second.denominator() != Integer{1}) continue;
    const auto base = entry.first.front().try_rational();
    if (!base) continue;
    const auto powered = num_detail::exact_power(*base, entry.second.numerator().to_long_long());
    if (!powered) continue;
    folded.coefficient = rational_product(folded.coefficient, *powered);
    integral_keys.push_back(entry.first);
  }
  for (const auto& key : integral_keys) folded.radicals.erase(key);
  return folded;
}

/**
 * @details Acumula um termo do argumento de uma exponencial em um mapa de expoentes expandido distributivamente, deixando somas dentro do expoente opacas.
 * @param argument argumento da exponencial
 * @param exponents mapa de expoentes de entrada
 * @return cópia de exponents com o termo acumulado.
 */
ExponentMap accumulate_exponent(const Expression& argument, const ExponentMap& exponents) {
  ExponentMap accumulated = exponents;
  std::vector<Monomial> terms;
  unsigned budget = 256;
  if (!expand_monomials(argument, terms, budget)) {
    accumulated[{argument}] = rational_sum(accumulated[{argument}], Rational{1});
    return accumulated;
  }
  for (const Monomial& monomial : terms) {
    if (!monomial.plain.empty() || !monomial.exps.empty() || !monomial.powers.empty() ||
        !monomial.radicals.empty()) {
      FactorKey key;
      key.plain = monomial.plain;
      key.exps = monomial.exps;
      key.powers = monomial.powers;
      key.radicals = monomial.radicals;
      accumulated[key.plain] = rational_sum(accumulated[key.plain], monomial.coefficient);
      continue;
    }
    accumulated[std::vector<Expression>{}] =
        rational_sum(accumulated[std::vector<Expression>{}], monomial.coefficient);
  }
  return accumulated;
}

/**
 * @details Verifica se todos os coeficientes combinados de um resíduo se cancelam após expansão de monômios e normalização de expoentes.
 * @param residual resíduo a testar
 * @return true somente quando todo coeficiente combinado é zero; false quando a expansão estoura o orçamento.
 */
bool combined_coefficients_vanish(const Expression& residual) {
  std::vector<Monomial> monomials;
  unsigned budget = 4096;
  if (!expand_monomials(residual, monomials, budget)) return false;
  flat_ordered_map<FactorKey, Rational> accumulated;   // [MAP-VECTOR]
  for (Monomial& monomial : monomials) {
    monomial = fold_integral_radicals(monomial);
    monomial.exps = prune_zero_exponents(monomial.exps);
    monomial.powers = prune_zero_exponents(monomial.powers);
    monomial.radicals = prune_zero_exponents(monomial.radicals);
    const FactorKey key{monomial.plain, monomial.exps, monomial.powers, monomial.radicals};
    accumulated[key] = rational_sum(accumulated[key], monomial.coefficient);
  }
  for (const auto& entry : accumulated)
    if (!entry.second.is_zero()) return false;
  return true;
}

/**
 * @details Indica se um expoente é um inteiro cujo valor absoluto não excede o limite dado.
 * @param exponent expressão a testar
 * @param limit limite de magnitude
 * @return true somente para expoente inteiro dentro do limite.
 */
bool small_integer_exponent(const Expression& exponent, long long limit) {
  const auto value = exponent.try_rational();
  if (!value || value->denominator() != Integer{1}) return false;
  const auto magnitude = value->numerator().is_negative() ? -value->numerator()
                                                          : value->numerator();
  return magnitude <= Integer(limit);
}

/**
 * @details Extrai o valor de um expoente já validado como racional inteiro.
 * @param exponent expoente racional inteiro
 * @return valor inteiro do expoente.
 */
long long integer_exponent_value(const Expression& exponent) {
  return exponent.try_rational()->numerator().to_long_long();
}

/**
 * @details Dobra uma torre de potências sobre base racional positiva multiplicando os expoentes internos e externos.
 * @param base potência interna
 * @param exponent expoente externo
 * @return potência com expoente multiplicado; nullopt para base não positiva, zero ou expoentes não racionais.
 */
std::optional<Expression> fold_power_tower(const Expression& base, const Expression& exponent) {
  if (base.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  const auto inner_base = ast_arg_at(base, 0).try_rational();
  const auto inner_exponent = ast_arg_at(base, 1).try_rational();
  const auto outer_exponent = exponent.try_rational();
  // [BUG-SQRT2] inner_exponent tambem precisa de guarda: expoente nao-racional (ex.
  // sqrt(2) no residuo de y''+sqrt(2)y=0) deixava o optional desengajado e o deref abaixo
  // assertava (host debug) ou lia memoria indefinida (NDEBUG). nullopt aqui e a ausencia
  // honesta: a torre nao folda e a rota generica segue.
  if (!inner_base || !inner_exponent || !outer_exponent) return std::nullopt;
  if (inner_base->is_zero() || inner_base->is_negative()) return std::nullopt;
  const Rational merged = rational_product(*inner_exponent, *outer_exponent);
  return make_pow(ast_arg_at(base, 0), rational((merged).numerator(), (merged).denominator()));
}

/**
 * @details Distribui uma potência de expoente inteiro pequeno sobre um produto, elevando cada fator e dobrando o coeficiente racional.
 * @param base produto a elevar
 * @param exponent expoente inteiro pequeno
 * @return produto das potências dos fatores; nullopt fora do padrão de produto e expoente inteiro até 64.
 */
std::optional<Expression> distribute_integer_mul_power(const Expression& base,
                                                  const Expression& exponent) {
  if (base.type() != identity_of(AlgebraicNodeType::Mul) || !small_integer_exponent(exponent, 64))
    return std::nullopt;
  const long long power = integer_exponent_value(exponent);
  Rational coefficient{1};
  std::vector<Expression> factors;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(base); ++ast_arg_i) {
    const Expression factor = ast_arg_at(base, ast_arg_i);
    if (auto value = factor.try_rational()) coefficient = rational_product(coefficient, *value);
    else factors.push_back(factor);
  }
  const auto powered = num_detail::exact_power(coefficient, power);
  if (!powered) return std::nullopt;
  std::vector<Expression> terms;
  if (!powered->is_one() && !powered->is_zero())
    terms.push_back(rational((*powered).numerator(), (*powered).denominator()));
  const Expression unit_exponent = rational((Rational(power, 1)).numerator(), (Rational(power, 1)).denominator());
  for (const Expression& factor : factors) terms.push_back(make_pow(factor, unit_exponent));
  if (terms.empty()) return number(1);
  if (terms.size() == 1) return terms[0];
  return make_mul(terms);
}

/**
 * @details Divide uma potência de expoente racional positivo n/d (n > d) em base^k · base^(r/d),
 * com k = ⌊n/d⌋ e r = n mod d — identidade formal do monóide de potências, segura para base
 * racional positiva ou átomo (Symbol/Constant/Fn). Sem isto, resíduos como 3^(3/2) − 3·3^(1/2)
 * não cancelam (medido: multiplicidade de raiz complexa cúbica falhava na prova).
 * @return produto dividido, ou nullopt quando a forma não se aplica.
 */
std::optional<Expression> split_positive_rational_power(const Expression& base,
                                                        const Expression& exponent) {
  const auto exp = exponent.try_rational();
  if (!exp || exp->is_zero() || exp->is_negative()) return std::nullopt;
  if (!exp->numerator().fits_long_long() || !exp->denominator().fits_long_long())
    return std::nullopt;
  const long long n = exp->numerator().to_long_long();
  const long long d = exp->denominator().to_long_long();
  if (d <= 1 || n <= d) return std::nullopt;   // inteiro ou já fracionário reduzido
  const bool base_ok =
      (base.type() == identity_of(NumericNodeType::Rational) &&
       !base.rational_value().is_zero() && !base.rational_value().is_negative()) ||
      base.type() == identity_of(AtomicNodeType::Symbol) ||
      base.type() == identity_of(AtomicNodeType::Constant) ||
      base.type() == identity_of(FunctionalNodeType::Fn);
  if (!base_ok) return std::nullopt;
  return make_mul({make_pow(base, canon_rat_expr(Rational{n / d, 1})),
                   make_pow(base, canon_rat_expr(Rational{n % d, d}))});
}

/**
 * @details Normaliza potências recursivamente em somas, produtos, potências e funções, dobrando torres sobre base racional positiva, distribuindo potências inteiras pequenas e simplificando expoentes 0 e 1.
 * @param expression expressão a normalizar
 * @return expressão com potências normalizadas; demais nós voltam intactos.
 */
Expression normalize_powers(const Expression& expression) {
  if (expression.is_null()) return expression;
  switch (expression.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul: {
          std::vector<Expression> arguments;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
            const Expression argument = ast_arg_at(expression, ast_arg_i);
            arguments.push_back(normalize_powers(argument));
          }
          return Expression(rebuild_node(expression, arguments, "normalize_powers"));
        }
        case AlgebraicNodeType::Pow: {
          const Expression base = normalize_powers(ast_arg_at(expression, 0));
          const Expression exponent = normalize_powers(ast_arg_at(expression, 1));
          const auto exponent_value = exponent.try_rational();
          if (exponent_value && exponent_value->is_one()) return base;          // n¹ = n
          if (exponent_value && exponent_value->is_zero()) {                    // n⁰ = 1 (n ≠ 0;
            const auto base_value = base.try_rational();                        // 0⁰ fica intacto:
            if (base_value && !base_value->is_zero()) return number(1);         // DEC-09/EQU-002
          }
          if (auto split = split_positive_rational_power(base, exponent))
            return normalize_powers(*split);
          if (auto folded = fold_power_tower(base, exponent))
            return normalize_powers(*folded);
          if (auto distributed = distribute_integer_mul_power(base, exponent))
            return normalize_powers(*distributed);
          return rebuild(identity_of(AlgebraicNodeType::Pow), {base, exponent});
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn: {
          std::vector<Expression> arguments;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
            const Expression argument = ast_arg_at(expression, ast_arg_i);
            arguments.push_back(normalize_powers(argument));
          }
          return Expression(rebuild_node(expression, arguments, "normalize_powers"));
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate: return expression;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
    case NodeFamily::Evaluation:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
  }
  return expression;  // demais nós voltam intactos
}

/**
 * @details Verifica se um candidato a resíduo é identicamente zero por simplificação completa ou por cancelamento de coeficientes combinados.
 * @param candidate candidato a resíduo
 * @return true somente quando alguma camada prova zero.
 */
bool residual_candidate_zero(const Expression& candidate) {
  // [PERF] Gate rápido (mesmo critério de residual_is_zero): polinômio vazio
  // prova zero sem full_simplify; não-vazio/nullopt cai no caminho completo.
  {
    symmath::CanonBudget budget{4096};
    const auto poly = canon_polynomial(candidate, Assumptions{}, budget);
    if (poly && poly->empty()) return true;
  }
  if (expr_equal(full_simplify(candidate), number(0))) return true;
  return combined_coefficients_vanish(candidate);
}

/**
 * @details Consulta o oráculo de equivalência da casa sobre um resíduo já simplificado, com fallback para o provador de formas radicais.
 * @param simplified_residual resíduo já simplificado
 * @return true somente sob prova de equivalência a zero.
 */
bool residual_oracle_zero(const Expression& simplified_residual) {
  if (equivalent(simplified_residual, number(0))) return true;
  /* [EDO-2A/RADICAL] Resíduo com RADICAL: o par conjugado de segunda ordem deixa cos/sin de argumento
   * √k, e a canonização comum não fecha pow(√k)² = k. O provador da família de radicais do módulo
   * calculus prova exatamente isso em Q(átomos)[S]/(S^q−b) — medido antes desta linha: y''+2y=0 recusava
   * por.resource-limit quando a construção já existia. Reusar o provador evita uma segunda verdade sobre
   * radiciação; ele devolve false honesto fora do domínio (bases distintas, q>6, orçamento). */
  symmath::CanonBudget budget{4096};
  return symmath::calc_integ::radical_forms_equal(simplified_residual, number(0), symbol("x"), budget);
}

/**
 * @details Prova que um resíduo é identicamente zero, tentando simplificação, normalização de potências, cancelamento de coeficientes, expansão complexa e, por fim, o oráculo de equivalência.
 * @param residual resíduo a provar
 * @return true somente quando alguma camada prova zero; false para entrada nula.
 */
bool residual_is_zero(const Expression& residual) {
  if (residual.is_null()) return false;
  // [PERF] Gate rápido: resíduo polynomializável e polinômio vazio é zero
  // identicamente (átomos opacos como sin/cos/exp entram como símbolos —
  // coeficiente zero em cada monômio é prova exata). Não-vazio/nullopt cai
  // no caminho completo abaixo, sem mudar o resultado.
  {
    symmath::CanonBudget budget{4096};
    const auto poly = canon_polynomial(residual, Assumptions{}, budget);
    if (poly && poly->empty()) return true;
  }
  // Camada trig do cascade (mesmo padrão de complex_expand/radical abaixo):
  // reduzir identidades trig antes do full_simplify completo; se a forma
  // reduzida for zero, prova fecha sem a máquina inteira. A forma reduzida
  // segue para o resto do cascade (nunca pior: trig_reduce é identidade
  // fora de sin/cos/tan e compostas).
  const Expression trig_reduced = trig_reduce(residual);
  if (!trig_reduced.is_null() && expr_equal(trig_reduced, number(0))) return true;
  const Expression simplified =
      !trig_reduced.is_null() && !expr_equal(trig_reduced, residual)
          ? full_simplify(trig_reduced)
          : full_simplify(residual);
  if (expr_equal(simplified, number(0))) return true;
  const Expression normalized = normalize_powers(simplified);
  // [PERF] Sem repetição: normalize_powers idêntico à forma já simplificada
  // dispensa o segundo full_simplify — só o cheque de coeficientes (barato).
  if (expr_equal(normalized, simplified) ? combined_coefficients_vanish(normalized)
                                         : residual_candidate_zero(normalized))
    return true;
  if (combined_coefficients_vanish(residual)) return true;
  const Expression expanded = complex_expand(simplified);
  // complex_expand devolve NULO em truncamento (orçamento/profundidade): chamar
  // full_simplify(nulo) aborta por type() sobre Expression nula (medido no resíduo
  // da família com raízes de Cardano, onde a expansão trunca).
  if (!expanded.is_null() && !expr_equal(expanded, simplified)) {
    if (residual_candidate_zero(full_simplify(expanded))) return true;
    const Expression expanded_normalized = normalize_powers(expanded);
    if (!expr_equal(expanded_normalized, expanded) &&
        residual_candidate_zero(expanded_normalized))
      return true;
  }
  return residual_oracle_zero(simplified);
}

// nth_derivative/integrable_step: versões únicas em solver/ode_common.hpp.

/**
 * @details Indica se uma árvore contém alguma função custom declarada.
 * @param e árvore a inspecionar
 * @return true somente quando há nó de função custom em qualquer profundidade.
 */
bool ode_contains_custom_function(const Expression& e) {
  if (e.is_null()) return false;
  if (is_custom_function(e)) return true;
  for (std::size_t i = 0; i < ast_arg_count(e); ++i)
    if (ode_contains_custom_function(ast_arg_at(e, i))) return true;
  return false;
}

/**
 * @details Indica se uma árvore contém algum nó de integral indefinida não avaliada.
 * @param e árvore a inspecionar
 * @return true somente quando há integral indefinida em qualquer profundidade.
 */
bool ode_contains_indefinite_integral(const Expression& e) {
  if (e.is_null()) return false;
  switch (e.type().family) {
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(e.type().subtype)) {
        case CalculusNodeType::Integral:
          if (ast_arg_count(e) == 2) return true;
          break;
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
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
  for (std::size_t i = 0; i < ast_arg_count(e); ++i)
    if (ode_contains_indefinite_integral(ast_arg_at(e, i))) return true;
  return false;
}

/**
 * @details Preserva uma primitiva não avaliada como integral indefinida quando o integrando contém função declarada desconhecida, extraindo fatores racionais fora da integral.
 * @param integrand integrando a preservar
 * @param variable variável de integração
 * @return expressão de integral indefinida; nullopt quando o integrando não contém função declarada desconhecida.
 */
std::optional<Expression> ode_unevaluated_mul_primitive(const Expression& integrand,
                                                    const Expression& variable) {
  if (!ode_contains_custom_function(integrand)) return std::nullopt;
  /* Fator racional fora da integral: intg(-f, x) -> -intg(f, x), intg(2*f, x)
   * -> 2*intg(f, x) — a família sai em exp(intg(f(x), x)), não exp(-intg(-f, x)). */
  if (integrand.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    for (std::size_t i = 0; i < ast_arg_count(integrand); ++i)
      if (ast_arg_at(integrand, i).type() == identity_of(AlgebraicNodeType::Mul)) {
        for (std::size_t j = 0; j < ast_arg_count(ast_arg_at(integrand, i)); ++j)
          factors.push_back(ast_arg_at(ast_arg_at(integrand, i), j));
      } else {
        factors.push_back(ast_arg_at(integrand, i));
      }
    Rational coeff{1};
    std::vector<Expression> rest;
    for (const Expression& f : factors) {
      if (const auto rat = f.try_rational()) {
        coeff = Rational{coeff.numerator() * rat->numerator(),
                         coeff.denominator() * rat->denominator()};
      } else {
        rest.push_back(f);
      }
    }
    if (!rest.empty()) {
      const Expression core = rest.size() == 1u ? rest.front() : make_mul(rest);
      if (coeff.is_one()) return integral_term(core, variable);
      return make_mul({rational((coeff).numerator(), (coeff).denominator()),
                       integral_term(core, variable)});
    }
  }
  return integral_term(integrand, variable);
}

/**
 * @details Resolve y^(n) = f(x) por n primitivas sucessivas, com fallback de integral indefinida para integrandos com função declarada desconhecida, acrescentando o kernel polinomial de grau menor que n com constantes frescas e provando o resíduo.
 * @param spec especificação com f(x) e ordem
 * @param variable variável independente
 * @return família verificada quando as primitivas e a prova fecham; ausência espelhando o oráculo ou ResourceLimit quando a prova não fecha.
 */
SymbolicOdeResult solve_direct_integrate(const OdeSpec& spec, const Expression& variable) {
  SymbolicOdeResult result;
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  Expression current = spec.fx;
  for (long long level = 0; level < spec.order; ++level) {
    if (ode_contains_indefinite_integral(current)) {
      /* intg já não avaliado (nível anterior caiu no fallback): envolver
       * iterativamente em vez de realimentar intg ao integrador. */
      current = integral_term(current, variable);
      continue;
    }
    IntegrationResult step = integrate(current, variable, Assumptions{}, options);
    if (!integrable_step(step)) {
      if (const auto prim = ode_unevaluated_mul_primitive(current, variable)) {
        current = *prim;  /* intg(f(x),x) não avaliado: prova por FTC no resíduo abaixo */
        continue;
      }
      // Ausencia nomeada espelhando o oraculo (ex.: e^{x^2} -> not-supported).
      result.failure = step.failure != FailureKind::None ? step.failure : FailureKind::NotSupported;
      return result;
    }
    result.conditions = conjunction(result.conditions, step.conditions);
    current = step.value;
  }
  auto constants = fresh_constants({spec.fx}, static_cast<unsigned long long>(spec.order));
  std::vector<Expression> terms{current};
  for (std::size_t k = 0; k < constants.size(); ++k)
    terms.push_back(k == 0 ? constants[k].second
                           : mul({constants[k].second, pow(variable, static_cast<long long>(k))}));
  result.family = make_add(terms);
  for (auto& constant : constants) result.constants.push_back(constant.first);
  Expression residual = nth_derivative(result.family, variable, spec.order) - spec.fx;
  if (!residual_is_zero(residual)) {
    result.family = Expression();
    result.constants.clear();   // família não publicada: constantes não viajam
    result.failure = FailureKind::ResourceLimit;   // "nao provei" — nunca palpite publicado
    return result;
  }
  result.residual_verified = true;
  result.origin = ProofOrigin::VerificationBySubstitution;   // [SPRINT-2/F1] resíduo exato substituído na regra fecha VerificationBySubstitution
  result.status = SolveStatus::Generic;            // conservador: cobertura nao provada maquina
  return result;
}

/**
 * @details Coleta as constantes singulares de uma equação separável: zeros racionais provados de g(y) por solve completo e conferidos por substituição.
 * @param gy fator-y da separação
 * @param unknown dependente
 * @return constantes singulares racionais verificadas; vazio quando não há conjunto de zeros provado.
 */
std::vector<Expression> singular_constants(const Expression& gy, const Expression& unknown) {
  std::vector<Expression> singular;
  const SolutionSet zeros = solve({cond_equal(gy, number(0))}, {unknown});
  if (zeros.status != SolveStatus::Complete || is_failure(zeros.failure)) return singular;
  for (const auto& solution : zeros.solutions) {
    if (solution.size() != 1 || !expr_equal(solution[0].from, unknown)) continue;
    if (!solution[0].to.try_rational()) continue;   // só constantes racionais publicáveis
    bool known = false;
    for (const Expression& seen : singular)
      known |= expr_equal(seen, solution[0].to);
    if (known) continue;
    if (expr_equal(full_simplify(substitute(gy, {solution[0]})), number(0)))
      singular.push_back(solution[0].to);
  }
  return singular;
}

// Resultado de separable_primitives: as duas primitivas e o desfecho, sem
// escrita através de parâmetros. Em falha, g_integral/f_integral levam os
// resultados do oráculo (como antes), para o chamador espelhar a falha.
struct SeparablePrimitives {
  IntegrationResult g_integral;
  IntegrationResult f_integral;
  bool success = false;
  bool ok() const { return success; }
};

/**
 * @details Calcula as primitivas dos dois lados da separação y' = f(x)·g(y), com fallback de integral indefinida para fatores com função declarada desconhecida.
 * @param spec especificação com f(x) e g(y)
 * @param unknown_symbol dependente
 * @param variable variável independente
 * @return primitivas dos dois lados; ok() somente quando ambos os lados fecham em forma fechada ou como integral indefinida preservada.
 */
SeparablePrimitives separable_primitives(const OdeSpec& spec, const Expression& unknown_symbol,
                                         const Expression& variable) {
  SeparablePrimitives result;
  IntegrationResult& g_integral = result.g_integral;
  IntegrationResult& f_integral = result.f_integral;
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  g_integral = integrate(number(1) / spec.gy, unknown_symbol, Assumptions{}, options);
  bool g_fallback = false;
  if (!integrable_step(g_integral)) {
    /* gy expandido (ex.: y - 1/y, do classificador) nao racionaliza em integrate;
     * a forma racionalizada y/(y^2-1) fecha. Retry so no caminho de falha —
     * a prova de solve_separable continua contra o gy original. together()
     * racionaliza as duas formas (y ∓ 1/y); full_simplify so a negativa. */
    for (const Expression& rationalized : {together(number(1) / spec.gy),
                                          full_simplify(number(1) / spec.gy)}) {
      if (rationalized.is_null() || expr_equal(rationalized, number(1) / spec.gy)) continue;
      const IntegrationResult retry = integrate(rationalized, unknown_symbol, Assumptions{}, options);
      if (integrable_step(retry)) { g_integral = retry; break; }
    }
  }
  if (!integrable_step(g_integral)) {
    /* [INDEF-INTEGRAL] gy com função declarada desconhecida: G(y) = intg(1/gy, y)
     * não avaliado (prova dG/dy == 1/gy por FTC em solve_separable). */
    if (const auto prim = ode_unevaluated_mul_primitive(number(1) / spec.gy, unknown_symbol)) {
      g_integral.value = *prim;
      g_integral.failure = FailureKind::None;
      g_fallback = true;
    }
  }
  f_integral = integrate(spec.fx, variable, Assumptions{}, options);
  bool f_fallback = false;
  if (!integrable_step(f_integral)) {
    /* Mesmo retry racionalizado para fx (forma expandida que integrate nao fecha). */
    for (const Expression& rationalized : {together(spec.fx), full_simplify(spec.fx)}) {
      if (rationalized.is_null() || expr_equal(rationalized, spec.fx)) continue;
      const IntegrationResult retry = integrate(rationalized, variable, Assumptions{}, options);
      if (integrable_step(retry)) { f_integral = retry; break; }
    }
  }
  if (!integrable_step(f_integral)) {
    /* [INDEF-INTEGRAL] fx com função declarada desconhecida: F(x) = intg(fx, x). */
    if (const auto prim = ode_unevaluated_mul_primitive(spec.fx, variable)) {
      f_integral.value = *prim;
      f_integral.failure = FailureKind::None;
      f_fallback = true;
    }
  }
  result.success = (integrable_step(g_integral) || g_fallback) &&
                   (integrable_step(f_integral) || f_fallback);
  return result;
}

/**
 * @details Resolve uma EDO separável y' = f(x)·g(y) publicando a relação implícita G(y) = F(x) + C somente quando as derivadas das primitivas voltam exatamente a 1/g e f, e incluindo as constantes singulares verificadas.
 * @param spec especificação com f(x) e g(y)
 * @param variable variável independente
 * @return relação implícita verificada; InvalidArgument para fator ausente, ausência espelhando o oráculo ou ResourceLimit quando a prova não fecha.
 */
SymbolicOdeResult solve_separable(const OdeSpec& spec, const Expression& variable) {
  SymbolicOdeResult result;
  const Expression unknown_symbol = spec.unknown ? spec.unknown : symbol("y");
  if (spec.fx.is_null() || spec.gy.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  const SeparablePrimitives primitives = separable_primitives(spec, unknown_symbol, variable);
  if (!primitives.ok()) {
    result.failure = primitives.g_integral.failure != FailureKind::None
                         ? primitives.g_integral.failure
                         : primitives.f_integral.failure;
    return result;
  }
  const IntegrationResult& g_integral = primitives.g_integral;
  const IntegrationResult& f_integral = primitives.f_integral;
  // Prova da equivalência: derivadas das primitivas voltam EXATAMENTE a 1/g e f.
  const Expression g_check = differentiate(g_integral.value, unknown_symbol) - number(1) / spec.gy;
  const Expression f_check = differentiate(f_integral.value, variable) - spec.fx;
  if (!residual_is_zero(g_check) || !residual_is_zero(f_check)) {
    result.failure = FailureKind::ResourceLimit;   // sem prova, sem publicação
    return result;
  }
  auto constants = fresh_constants({spec.fx, spec.gy}, 1);
  result.family = cond_equal(g_integral.value, make_add({f_integral.value, constants[0].second}));
  result.implicit_form = true;
  result.constants.push_back(constants[0].first);
  result.singular = singular_constants(spec.gy, unknown_symbol);
  // Condição de divisão sobre a forma racional de gy (together): o
  // pretty-printer decompõe nonzero((y^2-1)/y) em y != 1, y != -1, y != 0;
  // sobre a forma expandida (y - 1/y) ele só imprimiria nonzero(y - y^(-1)).
  result.conditions = conjunction(g_integral.conditions, f_integral.conditions)
                          .with(detail::nonzero_canonical(together(spec.gy)));
  result.residual_verified = true;
  result.origin = ProofOrigin::VerificationBySubstitution;   // [SPRINT-2/F1] resíduo exato substituído na regra fecha VerificationBySubstitution
  result.status = SolveStatus::Generic;   // divisão perde ramos: completude NUNCA alegada
  return result;
}

/**
 * @details Prova o resíduo da EDO linear de primeira ordem sobre uma família publicada, exigindo y' + p·y − q identicamente zero.
 * @param family família a provar
 * @param spec especificação com p(x) e q(x)
 * @param variable variável independente
 * @return true somente quando o resíduo fecha.
 */
bool linear_residual_proven(const Expression& family, const OdeSpec& spec,
                            const Expression& variable) {
  const Expression resid = differentiate(family, variable) + spec.px * family - spec.qx;
  return residual_is_zero(resid);
}

/**
 * @details Desdobra uma exponencial de uma soma de termos logarítmicos de expoente inteiro em um produto de potências, para candidatos de primitiva do fator integrante.
 * @param exp_node nó exponencial a desdobrar
 * @return produto desdobrado; nullopt quando não há log de expoente inteiro.
 */
std::optional<Expression> unfold_single_exp(const Expression& exp_node) {
  if (exp_node.type() != identity_of(FunctionalNodeType::Fn) || exp_node.fn_kind() != FnKind::Exp ||
      ast_arg_count(exp_node) != 1)
    return std::nullopt;
  /* Coleta RECURSIVA dos fatores do termo: Mul aninhado (medido: I=∫(−1/x) saía como
   * mul(−1,mul(−1,log x)) e o achatamento de UM nível deixava o log invisível → recusa). */
  struct CollectedTerm {
    Rational coefficient{1};
    std::vector<Expression> factors;
  };
  struct Collector {
    static CollectedTerm run(const Expression& piece) {
      CollectedTerm collected;
      if (piece.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(piece); ++ast_arg_i) {
          const Expression inner = ast_arg_at(piece, ast_arg_i);
          CollectedTerm part = run(inner);
          collected.coefficient = canon_rat_mul(collected.coefficient, part.coefficient);
          collected.factors.insert(collected.factors.end(), part.factors.begin(),
                                   part.factors.end());
        }
        return collected;
      }
      if (auto value = piece.try_rational()) {
        collected.coefficient = canon_rat_mul(collected.coefficient, *value);
        return collected;
      }
      collected.factors.push_back(piece);
      return collected;
    }
  };
  const std::vector<Expression> terms = flatten_algebraic_add(ast_arg_at(exp_node, 0));
  bool saw_log = false;
  std::vector<Expression> factors;
  for (const Expression& term : terms) {
    const CollectedTerm collected = Collector::run(term);
    const std::vector<Expression>& term_factors = collected.factors;
    const Rational& term_coefficient = collected.coefficient;
    if (term_factors.empty()) return std::nullopt;   // parcela racional pura: conservador, fora
    for (const Expression& factor : term_factors) {
      const bool is_log = factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Log &&
                          ast_arg_count(factor) == 1;
      if (!is_log) continue;                         // exige ≥1 log por parcela (prova visual)
      saw_log = true;
      // Expoente INTEIRO apenas: fração sobre base possivelmente negativa teria ambiguidade.
      if (term_coefficient.denominator() != Integer{1}) return std::nullopt;
      // log(|base|): desdobrar para base^c (não |base|^c) — candidato de
      // apresentação sob PROVA de resíduo (linear_residual_proven), como o
      // antigo log(base) da primitiva; |base|^c não fecha na rota afim.
      Expression log_base = ast_arg_at(factor, 0);
      if (log_base.type() == identity_of(FunctionalNodeType::Fn) && log_base.fn_kind() == FnKind::Abs &&
          ast_arg_count(log_base) == 1)
        log_base = ast_arg_at(log_base, 0);
      factors.push_back(make_pow(log_base,
                                 rational((term_coefficient).numerator(), (term_coefficient).denominator())));
    }
    /* O coeficiente racional da parcela É o expoente aplicado aos fatores (exp(c·u₁ᵃu₂ᵇ)=u₁^{ca}u₂^{cb});
     * nada adicional a foldar. Parcela puramente racional já devolveu nullopt acima. */
  }
  if (!saw_log) return std::nullopt;                 // sem log nenhum: nada a desdobrar
  return make_mul(factors);
}

/**
 * @details Aplica recursivamente o desdobramento de exponenciais de logaritmos a todos os nós exponenciais de uma árvore.
 * @param expression árvore a reescrever
 * @return árvore com exponenciais desdobradas; entrada intacta quando nada casa.
 */
Expression unfold_exp_of_logs(const Expression& expression) {
  if (expression.is_null()) return expression;
  switch (expression.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul: {
          std::vector<Expression> arguments;
          bool changed = false;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
            const Expression argument = ast_arg_at(expression, ast_arg_i);
            const Expression rewritten = unfold_exp_of_logs(argument);
            changed |= !expr_equal(rewritten, argument);
            arguments.push_back(rewritten);
          }
          if (!changed) return expression;
          return rebuild(expression.type(), arguments);
        }
        case AlgebraicNodeType::Pow: {
          const Expression base = unfold_exp_of_logs(ast_arg_at(expression, 0));
          const Expression exponent = unfold_exp_of_logs(ast_arg_at(expression, 1));
          if (expr_equal(base, ast_arg_at(expression, 0)) &&
              expr_equal(exponent, ast_arg_at(expression, 1)))
            return expression;
          return rebuild(identity_of(AlgebraicNodeType::Pow), {base, exponent});
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn: {
          if (expression.fn_kind() == FnKind::Exp && ast_arg_count(expression) == 1) {
            if (auto unfolded = unfold_single_exp(expression)) return *unfolded;
            const Expression argument = unfold_exp_of_logs(ast_arg_at(expression, 0));
            if (expr_equal(argument, ast_arg_at(expression, 0))) return expression;
            return make_fn(FnKind::Exp, {argument});
          }
          std::vector<Expression> arguments;
          bool changed = false;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
            const Expression argument = ast_arg_at(expression, ast_arg_i);
            const Expression rewritten = unfold_exp_of_logs(argument);
            changed |= !expr_equal(rewritten, argument);
            arguments.push_back(rewritten);
          }
          return changed ? Expression(rebuild_node(expression, arguments, "unfold_exp_of_logs")) : expression;
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate: return expression;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
    case NodeFamily::Evaluation:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
  }
  return expression;  // demais nós voltam intactos
}

// Resultado de integrating_primitives: as duas primitivas e o desfecho.
// Em falha, i_integral/j_integral levam os resultados do oráculo (como
// antes), para o chamador espelhar a falha.
struct IntegratingPrimitives {
  IntegrationResult i_integral;
  IntegrationResult j_integral;
  bool success = false;
  bool ok() const { return success; }
};

/**
 * @details Calcula as primitivas do fator integrante I = ∫p e J = ∫q·e^I, tentando o integrando desdobrado de logaritmos e com fallback de integral indefinida.
 * @param spec especificação com p(x) e q(x)
 * @param variable variável independente
 * @return primitivas do fator integrante; ok() somente quando ambas fecham; falha quando algum lado não fecha sem fallback.
 */
IntegratingPrimitives integrating_primitives(const OdeSpec& spec, const Expression& variable) {
  IntegratingPrimitives result;
  IntegrationResult& i_integral = result.i_integral;
  IntegrationResult& j_integral = result.j_integral;
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  i_integral = integrate(spec.px, variable, Assumptions{}, options);
  bool i_fallback = false;
  if (!integrable_step(i_integral)) {
    /* [INDEF-INTEGRAL] p com função declarada desconhecida: I = intg(p, x) não
     * avaliado (prova dI/dx == p por FTC em solve_first_order_linear). */
    if (const auto prim = ode_unevaluated_mul_primitive(spec.px, variable)) {
      i_integral.value = *prim;
      i_integral.failure = FailureKind::None;
      i_fallback = true;
    } else {
      return result;   // i sem forma fechada nem fallback: j_integral segue default, como antes
    }
  }
  const Expression raw_integrand = make_mul({exp(i_integral.value), spec.qx});
  if (!i_fallback) {
    std::vector<Expression> candidates{raw_integrand};
    const Expression unfolded = unfold_exp_of_logs(raw_integrand);
    if (!expr_equal(unfolded, raw_integrand)) candidates.push_back(unfolded);
    for (const Expression& candidate : candidates) {
      j_integral = integrate(candidate, variable, Assumptions{}, options);
      if (integrable_step(j_integral)) {
        result.success = true;
        return result;
      }
    }
  }
  /* [INDEF-INTEGRAL] J sem forma fechada (px/qx com função declarada): preservar
   * J = intg(q·e^I, x) não avaliado — a prova de resíduo fecha por FTC. */
  if (const auto prim = ode_unevaluated_mul_primitive(raw_integrand, variable)) {
    j_integral.value = *prim;
    j_integral.failure = FailureKind::None;
    result.success = true;
    return result;
  }
  return result;
}

/**
 * @details Resolve y' + p(x)·y = q(x) pelo fator integrante μ = e^(∫p), publicando y = e^(−I)·(C + ∫q·e^I) somente com a prova de resíduo sobre a forma crua ou desdobrada.
 * @param spec especificação com p(x) e q(x)
 * @param variable variável independente
 * @return família verificada quando as primitivas e a prova fecham; InvalidArgument para coeficiente ausente ou ResourceLimit quando a prova não fecha.
 */
SymbolicOdeResult solve_first_order_linear(const OdeSpec& spec, const Expression& variable) {
  SymbolicOdeResult result;
  if (spec.px.is_null() || spec.qx.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  const IntegratingPrimitives primitives = integrating_primitives(spec, variable);
  if (!primitives.ok()) {
    const IntegrationResult& i_integral = primitives.i_integral;
    const IntegrationResult& j_integral = primitives.j_integral;
    result.failure = i_integral.resolved() ? j_integral.failure : i_integral.failure;
    if (result.failure == FailureKind::None) result.failure = FailureKind::NotSupported;
    return result;
  }
  const IntegrationResult& i_integral = primitives.i_integral;
  const IntegrationResult& j_integral = primitives.j_integral;
  if (!(residual_is_zero(differentiate(i_integral.value, variable) - spec.px))) {
    result.failure = FailureKind::ResourceLimit;
    return result;
  }
  auto constants = fresh_constants({spec.px, spec.qx}, 1);
  result.family = make_mul({exp(-i_integral.value),
                            make_add({constants[0].second, j_integral.value})});
  result.constants.push_back(constants[0].first);
  /* [EDO-010/LFO/PRESENTAÇÃO] Cadena de provas na ordem certa (medido: RIC03 e LFO05 recusavam
   * porque a apresentação DESDOBRADA só era tentada DEPOIS da prova crua já reprovada — ordem
   * invertida). A forma crua é tentada primeiro (comportamento pré-EDO-010 byte-idêntico nos casos
   * que já publicavam); se NÃO fecha, a forma desdobrada exp(Σ c·log u)→Π u^c é provada como
   * SEGUNDA chance antes da recusa. Nenhuma forma publica sem residuo zero próprio. */
  const Expression presented = unfold_exp_of_logs(result.family);
  const bool presented_distinct = !expr_equal(presented, result.family);
  if (!linear_residual_proven(result.family, spec, variable)) {
    if (presented_distinct && linear_residual_proven(presented, spec, variable)) {
      result.family = presented;   // mesma matemática, spelling que o oráculo canonicaliza
    } else {
      result.family = Expression();
      result.constants.clear();   // família não publicada: constantes não viajam
      result.failure = FailureKind::ResourceLimit;   // sem prova, sem publicação
      return result;
    }
  } else if (presented_distinct && linear_residual_proven(presented, spec, variable)) {
    result.family = presented;   // limpeza cosmética sob prova já fechada
  }
  result.conditions = conjunction(i_integral.conditions, j_integral.conditions);
  result.residual_verified = true;
  result.origin = ProofOrigin::VerificationBySubstitution;   // [SPRINT-2/F1] resíduo exato substituído na regra fecha VerificationBySubstitution
  result.status = SolveStatus::Generic;
  return result;
}

/**
 * @details Determina a multiplicidade de uma raiz de um polinômio provando-a por substituição sucessiva nas derivadas, até o teto dado.
 * @param polynomial polinômio característico
 * @param symbol_r símbolo da raiz
 * @param root raiz candidata
 * @param cap teto de multiplicidade
 * @return multiplicidade provada; zero quando a raiz não satisfaz o polinômio.
 */
/**
 * @details Coeficientes depressados (p, q, shift) de um cúbico a3·r³+a2·r²+a1·r+a0 via
 * univariate_coeffs; nullopt quando não é cúbico de grau exato 3.
 */
std::optional<std::array<Rational, 3>> depressed_cubic_of(const Expression& polynomial,
                                                          const Expression& var) {
  // full_simplify antes: característica traz pow(var,0) no termo constante, que
  // univariate_coeffs rejeita; simplify(r^0) -> 1 fecha a forma.
  const auto coeffs = solver_detail::univariate_coeffs(full_simplify(polynomial), var, Assumptions{});
  if (!coeffs) { return std::nullopt; }
  if (coeffs->size() != 4 || coeffs->at(3).is_zero()) return std::nullopt;
  const Rational& a3 = coeffs->at(3);
  const Rational& a2 = coeffs->at(2);
  const Rational& a1 = coeffs->at(1);
  const Rational& a0 = coeffs->at(0);
  const auto shift = canon_rat_div(a2, canon_rat_mul(a3, Rational{3}));
  if (!shift) return std::nullopt;
  const auto a1_a3 = canon_rat_div(a1, a3);
  const auto a2sq_term = canon_rat_div(canon_rat_mul(a2, a2),
                                       canon_rat_mul(canon_rat_mul(a3, a3), Rational{3}));
  const auto q1 = canon_rat_div(canon_rat_mul(Rational{2}, canon_rat_mul(a2, canon_rat_mul(a2, a2))),
                                canon_rat_mul(canon_rat_mul(canon_rat_mul(a3, a3), a3), Rational{27}));
  const auto q2 = canon_rat_div(canon_rat_mul(a1, a2),
                                canon_rat_mul(canon_rat_mul(a3, a3), Rational{3}));
  const auto a0_a3 = canon_rat_div(a0, a3);
  if (!a1_a3 || !a2sq_term || !q1 || !q2 || !a0_a3) return std::nullopt;
  const Rational p = canon_rat_sub(*a1_a3, *a2sq_term);
  const Rational q = canon_rat_add(canon_rat_add(*q1, canon_rat_neg(*q2)), *a0_a3);
  return std::array<Rational, 3>{p, q, *shift};
}

/**
 * @details Percorre a árvore coletando subexpressões pow(r, 1/3) distintas (expoente via
 * literal_rational_of); retorna false se o orçamento estourar.
 */
bool collect_cube_pow_roots(const Expression& expr, std::vector<Expression>& out, unsigned& budget) {
  if (--budget == 0) return false;
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    if (const auto e = detail::literal_rational_of(ast_arg_at(expr, 1)))
      if (*e == Rational{1, 3} && std::find(out.begin(), out.end(), expr) == out.end())
        out.push_back(expr);
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (!collect_cube_pow_roots(ast_arg_at(expr, i), out, budget)) return false;
  return true;
}

/**
 * @details Verifica uma raiz de Cardano (uma real ou par conjugado) contra o cúbico:
 * extrai os dois termos de raiz cúbica u, v da raiz, exige A+B = -q e A·B = -p³/27
 * (identidades sobre os radicandos, provadas por full_simplify) e casa a raiz com uma
 * das três formas canônicas (u+v-shift; -(u+v)/2-shift ± i·√3/2·(u-v)) por full_simplify.
 * Sound porque as identidades implicam uv = -p/3 e u³+v³ = -q — as relações de Cardano.
 */
bool cardano_root_verified(const Expression& polynomial, const Expression& var,
                           const Expression& root) {
  const auto t0 = std::chrono::steady_clock::now();
  auto elapsed = [&]() {
    return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - t0).count();
  };
  const auto depressed = depressed_cubic_of(polynomial, var);
  if (!depressed) return false;
  const Rational& p = depressed->at(0);
  const Rational& q = depressed->at(1);
  const Rational& shift = depressed->at(2);
  std::vector<Expression> cubes;
  unsigned budget = 512;
  if (!collect_cube_pow_roots(root, cubes, budget) || cubes.size() != 2) return false;
  const Expression A = ast_arg_at(cubes[0], 0);
  const Expression B = ast_arg_at(cubes[1], 0);
  if (!expr_equal(full_simplify(make_add({A, B, canon_rat_expr(q)})), number(0))) return false;
  const Rational p3 = canon_rat_mul(p, canon_rat_mul(p, p));
  const auto p3_27 = canon_rat_div(p3, Rational{27});
  if (!p3_27 || !expr_equal(full_simplify(make_add({make_mul({A, B}), canon_rat_expr(*p3_27)})), number(0)))
    return false;
  const Expression u = cubes[0];
  const Expression v = cubes[1];
  const Expression real_form = make_add({make_add({u, v}), canon_rat_expr(canon_rat_neg(shift))});
  if (root == real_form) return true;
  if (!is_complex_number(root) &&
      expr_equal(full_simplify(root - real_form), number(0)))
    return true;
  if (is_complex_number(root) && ast_arg_count(root) == 2) {
    const Expression re = ast_arg_at(root, 0);
    const Expression im = ast_arg_at(root, 1);
    const Expression re_form = make_add({make_mul({canon_rat_expr(Rational{-1, 2}), make_add({u, v})}),
                                         canon_rat_expr(canon_rat_neg(shift))});
    if (re == re_form) {
      for (const Expression& first : {u, v}) {
        const Expression& second = (first == u) ? v : u;
        const Expression im_form =
            make_mul({canon_rat_expr(Rational{1, 2}), sqrt(number(3)), first - second});
        if (im == im_form || im == -im_form) return true;
        if (expr_equal(full_simplify(im - im_form), number(0))) return true;
      }
    }
    if (expr_equal(full_simplify(re - re_form), number(0))) {
      for (const Expression& first : {u, v}) {
        const Expression& second = (first == u) ? v : u;
        const Expression im_form =
            make_mul({canon_rat_expr(Rational{1, 2}), sqrt(number(3)), first - second});
        if (expr_equal(full_simplify(im - im_form), number(0))) return true;
      }
    }
  }
  return false;
}

long long root_multiplicity(const Expression& polynomial, const Expression& symbol_r,
                            const Expression& root, long long cap) {
  // Nó Complex é opaco a full_simplify/complex_expand: converter para re + im·I antes de
  // substituir, para que as potências expandam e a prova de resíduo feche (medido: raiz
  // complexa cúbica (-1+√3·I)/2 falhava a multiplicidade com o nó intacto).
  Expression probe = root;
  if (is_complex_number(root) && ast_arg_count(root) == 2) {
    const Expression re = ast_arg_at(root, 0);
    const Expression im = ast_arg_at(root, 1);
    probe = make_add({re, make_mul({im, imaginary_unit()})});
  }
  // Raízes de Cardano (∛-formas) não fecham por substituição simples: o provador
  // dedicado verifica as identidades de construção (A+B=-q, A·B=-p³/27). Δ<0 ⇒ raízes
  // distintas: multiplicidade exata 1, sem precisar provar o derivado (que é lento
  // com cubos e sempre falha).
  if (cardano_root_verified(polynomial, symbol_r, root)) return 1;
  long long multiplicity = 0;
  Expression current = polynomial;
  while (multiplicity < cap) {
    if (!residual_is_zero(substitute(current, {{symbol_r, probe}}))) break;
    ++multiplicity;
    current = differentiate(current, symbol_r);
  }
  return multiplicity;
}

/**
 * @details Lê um coeficiente como racional exato a partir de sua forma, admitindo formas não colapsadas como produtos por −1.
 * @param expression coeficiente a ler
 * @return valor racional, ou nullopt quando não é racional.
 */
std::optional<Rational> rational_coefficient(const Expression& expression) {
  if (auto value = expression.try_rational()) return value;
  return full_simplify(expression).try_rational();
}

/**
 * @details Valida os coeficientes de uma EDO de coeficientes constantes: ordem consistente com o número de coeficientes, líder não nulo e todos racionais.
 * @param spec especificação a validar
 * @return true somente quando coeficientes e ordem são consistentes.
 */
bool rational_coefficients_valid(const OdeSpec& spec) {
  if (spec.order < 1 || spec.coeffs.size() < 2) return false;
  if (static_cast<long long>(spec.coeffs.size()) - 1 != spec.order) return false;
  const auto leading = rational_coefficient(spec.coeffs.back());   // líder multiplica y^(n)
  if (!leading || leading->is_zero()) return false;
  for (const Expression& coefficient : spec.coeffs)
    if (!rational_coefficient(coefficient)) return false;
  return true;
}

/**
 * @details Multiplica um coeficiente pela variável sem produzir numeral supérfluo quando o coeficiente é 1.
 * @param coefficient coeficiente
 * @param variable variável
 * @return variável intacta quando o coeficiente é 1; produto caso contrário.
 */
Expression scaled_variable(const Expression& coefficient, const Expression& variable) {
  const auto value = coefficient.try_rational();
  if (value && value->is_one()) return variable;
  return mul({coefficient, variable});
}

/**
 * @details Constrói a cadeia de uma raiz real ρ de multiplicidade m: x^j·e^(ρx) para j < m.
 * @param root raiz real
 * @param multiplicity multiplicidade
 * @param variable variável independente
 * @return cadeia construída, em ordem.
 */
std::vector<Expression> push_real_chain(const Expression& root,
                                        long long multiplicity, const Expression& variable) {
  std::vector<Expression> basis;
  const Expression exponential = exp(scaled_variable(root, variable));
  for (long long power = 0; power < multiplicity; ++power)
    basis.push_back(power == 0 ? exponential
                               : mul({pow(variable, power), exponential}));
  return basis;
}

/**
 * @details Constrói o par complexo a ± bi de multiplicidade m: x^j·e^(ax)·cos(bx) e ·sin(bx), omitindo a exponencial quando a é zero.
 * @param real_part parte real a
 * @param imag_part parte imaginária b
 * @param multiplicity multiplicidade
 * @param variable variável independente
 * @return par construído, em ordem.
 */
std::vector<Expression> push_pair_chain(const Expression& real_part,
                                        const Expression& imag_part, long long multiplicity,
                                        const Expression& variable) {
  std::vector<Expression> basis;
  auto rational_a = real_part.try_rational();
  const bool skip_exponential = rational_a && rational_a->is_zero();
  const Expression exponential = exp(scaled_variable(real_part, variable));
  for (long long power = 0; power < multiplicity; ++power) {
    const Expression polynomial_part =
        power == 0 ? Expression() : pow(variable, power);
    for (FnKind kind : {FnKind::Cos, FnKind::Sin}) {
      Expression term = make_fn(kind, {scaled_variable(imag_part, variable)});
      if (polynomial_part) term = mul({polynomial_part, term});
      if (!skip_exponential) term = mul({exponential, term});
      basis.push_back(term);
    }
  }
  return basis;
}

// ===== [EDO-2A] Segunda ordem homogênea: construção DIRETA pela fórmula quadrática ==========
// Motivo medido na tela do dono: y''+2y=0 e y''+(2/5)y=0 devolviam ResourceLimit, porque o caminho
// genérico pede raízes RACIONAIS da característica (resolve_characteristic_roots chama solve() no
// polinômio). Tratar √Δ irracional como FALHA é indevido: a base é
//   Δ<0 :  C1·cos(βx) + C2·sin(βx)          com α=−b/(2a), β=√(−Δ)/(2a)
//   Δ>0 :  C1·e^{r1 x} + C2·e^{r2 x}        com r=(−b±√Δ)/(2a) mantidos SIMBÓLICOS
// A PROVA continua a única desta casa: Σ p_k·y^(k) sobre a família tem de canonicalizar em zero
// (constant_coeffs_residual_proven). Sem prova, nada é publicado — a ausência nomeada permanece. */

/* [REUSE/exact_sqrt] A cópia local (laço sqrt-int64+ajuste, limitada a fits_long_long) duplicava
 * internal/sqrt_detail.hpp — mesma matemática, uma única verdade; a unidade compartilhada ainda usa
 * Newton sobre Integer ARBITRÁRIO (sem teto de int64 no caminho). Ver cardano_detail (D6-move). */

/**
 * @details Constrói diretamente a base de uma EDO homogênea de segunda ordem com coeficientes racionais quando o discriminante é irracional ou negativo, usando um único radical para β ou para as raízes simbólicas.
 * @param spec especificação de segunda ordem homogênea
 * @param variable variável independente
 * @return base de dois membros; nullopt quando o discriminante é racional quadrado ou a forma está fora da fatia.
 */
std::optional<std::vector<Expression>> second_order_direct_basis(const OdeSpec& spec,
                                                                 const Expression& variable) {
  if (spec.coeffs.size() != 3u) return std::nullopt;      /* esta fatia é segunda ordem */
  if (!spec.qx.is_null()) {
    const auto q = spec.qx.try_rational();
    if (!q || !q->is_zero()) return std::nullopt;         /* homogênea apenas */
  }
  const auto a = spec.coeffs[2].try_rational();    /* coeficiente de y'' */
  const auto b = spec.coeffs[1].try_rational();
  const auto c = spec.coeffs[0].try_rational();
  if (!a || !b || !c || a->is_zero()) return std::nullopt;  /* coeficientes não racionais ou a=0 */

  /* Δ = b² − 4ac em aritmética racional exata (sem ponto flutuante em lugar nenhum). */
  const Rational four{4};
  const Rational disc = rational_sum(rational_product(*b, *b),
                                     rational_product(rational_product(four, *a),
                                                      canon_rat_neg(*c)));
  /* Δ ≥ 0 com √Δ racional: o caminho genérico já publica raízes racionais — deixar lá. */
  if (!disc.is_negative() && detail::exact_sqrt(disc)) return std::nullopt;

  /* [EDO-2A/DEN] Medido com SYM_DIAG: esta linha construía (den·2)/num onde 1/(2a) é den/(num·2):
   * para a=1 devolvia 2 em vez de 1/2 — beta (e √Δ/(2a)) saía escalado por 4, beta² por 16, e o
   * resíduo do par conjugado NUNCA fechava (o traço mostrava -16·pow(√k)²). Casos de raiz racional
   * publicavam mesmo assim via caminho genérico, mascarando o defeito na tentativa direta.
   * [REUSE/canon] Montado pela aritmética canônica (canon_rat_div) — não à mão: era exatamente
   * a montagem manual que produziu o bug EDO-2A/DEN. */
  const std::optional<Rational> inv_2a_opt = canon_rat_div(Rational{1}, rational_product(Rational{2}, *a));
  if (!inv_2a_opt) return std::nullopt;   /* 2a == 0 já está排除ado acima; defensivo, nunca palpite */
  const Rational inv_2a = *inv_2a_opt;
  const Expression alpha = rational((rational_product(canon_rat_neg(*b), inv_2a)).numerator(), (rational_product(canon_rat_neg(*b), inv_2a)).denominator());

  /* [EDO-2A/FORMA] Medido: beta e shift saíam como √Δ·(1/2a) — dois fatores que a apresentação não
   * canoniza (y''+4y publicava cos(16^1/2 · 1/2 · x) onde a rota genérica dizia cos(2x)). O mesmo
   * número cabe num radical só: √Δ/(2a) = √(Δ/(2a²)) para a>0; trocar o sinal de β não altera a base
   * (cos é par, sin vira −sin, C livre absorve). Quando Δ/(2a²) tem raiz RACIONAL o caminho genérico
   * publica limpo — devolver false mantém aquilo intacto. */
  const Rational four_a_squared = rational_product(rational_product(four, *a), *a);   /* 4a² */
  const auto inv_4a_opt = canon_rat_div(Rational{1}, four_a_squared);
  if (!inv_4a_opt) return std::nullopt;   /* quatro·a² ≠ 0 garantido (a≠0); defensivo */
  const Rational disc_over_4a_squared = rational_product(disc, *inv_4a_opt);
  /* Magnitude do radicando de β/shift: |Δ|/(2a)². Checar o lado ERRADO deixava y''+4y=0 publicar
   * cos(pow(4,1/2)·x) em vez de cair no genérico limpo (medido antes desta linha). */
  const Rational radicand = disc.is_negative() ? canon_rat_neg(disc_over_4a_squared)
                                               : disc_over_4a_squared;
  if (detail::exact_sqrt(radicand)) return std::nullopt;

  if (disc.is_negative()) {
    /* Δ < 0: par conjugado → cos/sin de β = √(−Δ/(2a)²); exponencial só quando α ≠ 0. */
    const Expression beta = make_pow(rational((canon_rat_neg(disc_over_4a_squared)).numerator(), (canon_rat_neg(disc_over_4a_squared)).denominator()),
                                     rational(1, 2));
    const Expression angle = scaled_variable(beta, variable);
    Expression cos_term = make_fn(FnKind::Cos, {angle});
    Expression sin_term = make_fn(FnKind::Sin, {angle});
    const auto alpha_value = alpha.try_rational();
    if (!(alpha_value && alpha_value->is_zero())) {
      const Expression envelope = exp(scaled_variable(alpha, variable));
      cos_term = mul({envelope, cos_term});
      sin_term = mul({envelope, sin_term});
    }
    std::vector<Expression> basis{cos_term, sin_term};
    return basis;
  }

  /* Δ > 0 irracional: duas exponenciais com raízes simbólicas (−b ± √Δ/(2a)) num radical só. */
  const Expression shift_base = make_pow(rational((disc_over_4a_squared).numerator(), (disc_over_4a_squared).denominator()), rational(1, 2));
  const Rational minus_b_over_2a_value = rational_product(canon_rat_neg(*b), inv_2a);
  const Expression shift = scaled_variable(shift_base, variable);
  /* [EDO-2A/PODA] b=0 deixa −b/(2a)=0 no expoente: parcela nula numa soma — identidade removível,
   * mas sem poda ela vazava como add(0, …) na família publicada (medido em y''−2y=0). */
  const auto mb_value = minus_b_over_2a_value;
  std::vector<Expression> pos_terms, neg_terms;
  if (!(mb_value.is_zero())) {
    const Expression constant_term = rational((minus_b_over_2a_value).numerator(), (minus_b_over_2a_value).denominator());
    pos_terms.push_back(constant_term);
    neg_terms.push_back(constant_term);
  }
  pos_terms.push_back(shift);
  neg_terms.push_back(make_mul({number(-1), shift}));
  std::vector<Expression> basis{exp(make_add(pos_terms)), exp(make_add(neg_terms))};
  return basis;
}

/**
 * @details Classifica as raízes completas da equação característica em cadeias reais e pares conjugados provados, recusando raízes complexas órfãs ou estrutura incompleta.
 * @param polynomial polinômio característico
 * @param roots raízes devolvidas por solve completo
 * @param symbol_r símbolo da raiz
 * @param degree grau do polinômio
 * @param variable variável independente
 * @return base construída; nullopt quando todas as raízes não são classificadas em cadeias completas.
 */
std::optional<std::vector<Expression>> characteristic_basis(const Expression& polynomial,
                                                            const SolutionSet& roots,
                                                            const Expression& symbol_r,
                                                            long long degree,
                                                            const Expression& variable) {
  std::vector<Expression> basis;
  std::vector<bool> consumed(roots.solutions.size(), false);
  std::vector<Expression> processed_roots;   // raízes distintas já com cadeia na base
  for (std::size_t i = 0; i < roots.solutions.size(); ++i) {
    if (consumed[i]) continue;                 // parceiros já procesçados no par
    if (roots.solutions[i].size() != 1) return std::nullopt;
    const Expression root = roots.solutions[i][0].to;
    // solve() devolve uma entrada por ocorrência (raiz múltipla racional
    // aparece repetida, ex.: 0 duas vezes em r^2(r-1)(r^2+4)). A
    // multiplicidade é calculada uma vez por raiz distinta — pular a
    // ocorrência duplicada evita duplicar a cadeia e estourar o grau.
    bool duplicate = false;
    for (const Expression& seen : processed_roots)
      if (expr_equal(root, seen)) { duplicate = true; break; }
    if (duplicate) { consumed[i] = true; continue; }
    const long long multiplicity = root_multiplicity(polynomial, symbol_r, root, degree + 1);
    if (multiplicity == 0) return std::nullopt;   // raiz não verificada ⇒ nada publicado
    consumed[i] = true;
    if (!is_complex_number(root)) {
      const std::vector<Expression> chain = push_real_chain(root, multiplicity, variable);
      basis.insert(basis.end(), chain.begin(), chain.end());
      processed_roots.push_back(root);
      continue;
    }
    bool paired = false;
    for (std::size_t j = i + 1; j < roots.solutions.size(); ++j) {
      if (consumed[j]) continue;
      // Parceiro = mesmo real e imaginário oposto PROVADO (conj() canônico nem sempre volta a Complex).
      const Expression candidate = roots.solutions[j][0].to;
      const auto re_c = complex_real_part(candidate);
      const auto im_c = complex_imaginary_part(candidate);
      const auto re_r = complex_real_part(root);
      const auto im_r = complex_imaginary_part(root);
      const bool conjugates =
          is_complex_number(candidate) && re_c && re_r && im_c && im_r &&
          expr_equal(full_simplify(*re_c), full_simplify(*re_r)) &&
          residual_is_zero(full_simplify(*im_c + *im_r));
      if (conjugates) {
        consumed[j] = true;
        paired = true;
        const std::vector<Expression> chain = push_pair_chain(*re_r, *im_r, multiplicity, variable);
        basis.insert(basis.end(), chain.begin(), chain.end());
        processed_roots.push_back(root);
        processed_roots.push_back(candidate);
        break;
      }
    }
    if (!paired) return std::nullopt;   // raiz complexa órfã: coeficientes reais não justificam par
  }
  return basis;
}

// Resultado de resolve_characteristic_roots: o conjunto de raízes do solve e
// o desfecho. Em falha, roots leva o resultado do solve, para o chamador
// espelhar roots.failure.
struct CharacteristicRoots {
  SolutionSet roots;
  bool success = false;
  bool ok() const { return success; }
};

/**
 * @details Resolve as raízes da equação característica por solve, aceitando apenas conjunto completo e sem falha.
 * @param characteristic equação característica
 * @param symbol_r símbolo da raiz
 * @return raízes resolvidas; ok() somente quando o conjunto é completo e sem falha.
 */
CharacteristicRoots resolve_characteristic_roots(const Expression& characteristic,
                                                 const Expression& symbol_r) {
  CharacteristicRoots result;
  // Auto (não o default RootObjects): tenta formas fechadas (Cardano/Ferrari) antes da
  // enumeração formal rootof — sem isto, cúbicas com par conjugado caíam em rootof e a base
  // homogênea recusava por estrutura de raízes não provada.
  SolveOptions options;
  options.closed_form = ClosedFormPolicy::Auto;
  result.roots = solve({cond_equal(characteristic, number(0))}, {symbol_r}, Assumptions{}, options);
  result.success = result.roots.status == SolveStatus::Complete && !is_failure(result.roots.failure);
  return result;
}

// Família montada por assemble_constant_family: a família geral e os
// identificadores das constantes, em ordem determinística.
struct ConstantFamily {
  Expression family;
  std::vector<Identifier> names;
};

/**
 * @details Monta a família geral Σ C#k·base_k com constantes frescas publicadas em ordem determinística.
 * @param spec especificação com os coeficientes
 * @param basis base de soluções
 * @return família geral montada, com os identificadores das constantes.
 */
ConstantFamily assemble_constant_family(const OdeSpec& spec,
                                        const std::vector<Expression>& basis) {
  ConstantFamily assembled;
  auto constants = fresh_constants(spec.coeffs, static_cast<unsigned long long>(basis.size()));
  std::vector<Expression> terms;
  for (std::size_t k = 0; k < basis.size(); ++k) {
    terms.push_back(mul({constants[k].second, basis[k]}));
    assembled.names.push_back(constants[k].first);
  }
  assembled.family = make_add(terms);
  return assembled;
}

/**
 * @details Prova a família de coeficientes constantes homogêneos exigindo Σ p_k·y^(k) identicamente zero sobre ela.
 * @param spec especificação com coeficientes
 * @param family família a provar
 * @param variable variável independente
 * @return true somente quando o resíduo fecha.
 */
/**
 * @details Monta o polinômio característico P(r) = Σ p_k·r^k a partir dos coeficientes da especificação.
 */
Expression characteristic_polynomial(const OdeSpec& spec, const Expression& symbol_r);

/**
 * @details Reduz um resíduo no anel de Cardano Q(u, v, √3, I) com u³=A, v³=B e uv=-p/3:
 * expande o resíduo, classifica cada fator (u/v por expoente de ∛, I e √3 por paridade,
 * demais em chave transcendente), reduz expoentes (u³→A, v³→B, uv→-p/3) e exige que
 * todo coeficiente agrupado zere por full_simplify. Prova o resíduo da família cuja
 * base usa raízes de Cardano (u, v em expoentes de exp/cos/sin).
 * @param residual resíduo Σ p_k·y^(k) já montado (não expandido).
 * @param A radicando de u (∛A).
 * @param B radicando de v (∛B).
 * @param p coeficiente p da cúbica depressada.
 * @return true somente quando a redução fecha em zero.
 */
bool cardano_residual_is_zero(const Expression& residual, const Expression& A,
                              const Expression& B, const Rational& p) {
  const Expression expanded = expand(residual);
  if (expanded.is_null()) return false;
  const Expression u_atom = make_pow(A, canon_rat_expr(Rational{1, 3}));
  const Expression v_atom = make_pow(B, canon_rat_expr(Rational{1, 3}));
  const Expression imag = imaginary_unit();
  // Coleta termos achatados do Add expandido.
  const std::vector<Expression> terms = flatten_algebraic_add(expanded);
  struct Reduced {
    long long u_exp = 0, v_exp = 0;
    Expression other;   // chave transcendente (exp/cos/sin e demais átomos)
  };
  // chave -> soma de coeficientes (expressões em Q(√69, √3))
  std::vector<std::pair<std::tuple<long long, long long, Expression>, Expression>> groups;
  for (const Expression& term : terms) {
    const std::vector<Expression> factors = flatten_algebraic_mul(term);
    Expression coeff = number(1);
    long long u_exp = 0, v_exp = 0, i_exp = 0;
    std::vector<Expression> others;
    // Radicais racionais (base, contagem de fatores base^(1/2)): expand()
    // produz pow(3,3/2), pow(69,1/2), pow(3,1/2)*pow(69,1/2) etc. — o caso
    // especial só para √3 deixava essas formas em chaves distintas e os
    // grupos que deveriam somar zero ficavam separados (medido: cúbica
    // r^3-2r^2+r-1, 24 grupos não-zero). Normalizar TODOS os radicais
    // racionais para base^(inteiro) * base^(1/2) une as chaves.
    std::map<Rational, long long> radical_counts;
    auto coeff_times_rat_pow = [&](Expression coeff, const Rational& base, long long k) {
      if (base.is_zero()) return coeff;
      Rational value{1};
      for (long long t = 0; t < k; ++t) value = canon_rat_mul(value, base);
      for (long long t = 0; t < -k; ++t) {
        const auto divided = canon_rat_div(value, base);
        if (!divided) return coeff;
        value = *divided;
      }
      return make_mul({coeff, canon_rat_expr(value)});
    };
    for (const Expression& f : factors) {
      if (f == u_atom) { ++u_exp; continue; }
      if (f == v_atom) { ++v_exp; continue; }
      if (f == imag) { ++i_exp; continue; }
      if (f == A) { coeff = make_mul({coeff, A}); continue; }
      if (f == B) { coeff = make_mul({coeff, B}); continue; }
      if (f.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(f) == 2) {
        const auto e = detail::literal_rational_of(ast_arg_at(f, 1));
        if (e && (ast_arg_at(f, 0) == A || ast_arg_at(f, 0) == B)) {
          // pow(A, k/3) / pow(B, k/3) com k>=3: expand() colapsa u^3->A
          // direto (ou produz pow(A,4/3) etc.). Decompor k = 3*m + r:
          // A^m vai para o coeficiente, r (0..2) para u_exp/v_exp.
          const auto three_e = canon_rat_mul(*e, Rational{3, 1});
          if (three_e.denominator() == Integer{1}) {
            const long long k = static_cast<long long>(three_e.numerator().to_long_long());
            const long long m = k >= 0 ? k / 3 : -((-k + 2) / 3);
            const long long r = k - 3 * m;
            const Expression& base_expr = (ast_arg_at(f, 0) == A) ? A : B;
            for (long long t = 0; t < m; ++t) coeff = make_mul({coeff, base_expr});
            for (long long t = 0; t < -m; ++t) coeff = make_mul({coeff, make_pow(base_expr, canon_rat_expr(Rational{-1, 1}))});
            if (ast_arg_at(f, 0) == A) u_exp += r; else v_exp += r;
            continue;
          }
        }
        if (e && *e == Rational{2, 3} && ast_arg_at(f, 0) == A) { u_exp += 2; continue; }
        if (e && *e == Rational{2, 3} && ast_arg_at(f, 0) == B) { v_exp += 2; continue; }
        if (e && e->numerator().fits_long_long() && e->denominator().fits_long_long()) {
          if (const auto base_rat = ast_arg_at(f, 0).try_rational()) {
            // exp = inteiro + fração em [0,1) (denominador > 0 por normalização)
            const long long num = e->numerator().to_long_long();
            const long long den = e->denominator().to_long_long();
            const long long int_part = num >= 0 ? num / den : -((-num + den - 1) / den);
            const Rational frac = canon_rat_sub(*e, Rational{int_part, 1});
            if (frac.is_zero()) { coeff = coeff_times_rat_pow(coeff, *base_rat, int_part); continue; }
            if (frac == Rational{1, 2}) {
              coeff = coeff_times_rat_pow(coeff, *base_rat, int_part);
              // Decompõe base = quadrado * livre-de-quadrado: √207 -> 3·√23.
              // Sem isso, pow(207,1/2) e pow(3,1/2)*pow(23,1/2) ficam em
              // chaves distintas e os grupos não cancelam.
              Rational square_part{1}, squarefree_part{1};
              if (base_rat->numerator().fits_long_long() && base_rat->denominator().fits_long_long()) {
                auto split_int = [](long long value) -> std::pair<long long, long long> {
                  long long square = 1, free_part = 1;
                  for (long long p = 2; p * p <= value; ++p) {
                    int exp = 0;
                    while (value % p == 0) { value /= p; ++exp; }
                    for (int t = 0; t < exp / 2; ++t) square *= p;
                    if (exp % 2) free_part *= p;
                  }
                  if (value > 1) free_part *= value;
                  return {square, free_part};
                };
                const auto [sq_n, free_n] = split_int(base_rat->numerator().to_long_long());
                const auto [sq_d, free_d] = split_int(base_rat->denominator().to_long_long());
                square_part = Rational{sq_n, sq_d};
                squarefree_part = Rational{free_n, free_d};
              } else {
                squarefree_part = *base_rat;
              }
              if (!square_part.is_one()) coeff = coeff_times_rat_pow(coeff, square_part, 1);
              if (!squarefree_part.is_one()) ++radical_counts[squarefree_part];
              else coeff = coeff_times_rat_pow(coeff, Rational{1}, 0);  // base era quadrado puro: nada sobra
              continue;
            }
          }
        }
      }
      if (const auto rat = f.try_rational()) { coeff = make_mul({coeff, canon_rat_expr(*rat)}); continue; }
      others.push_back(f);
    }
    if (i_exp % 2 == 1) others.push_back(imag);
    // I² = -1: cada par de I dobra um fator (-1)^(pares) no coeficiente.
    if (i_exp / 2 != 0)
      coeff = make_mul({coeff, canon_rat_expr(Rational{static_cast<long long>(i_exp / 2) % 2 == 0 ? 1 : -1, 1})});
    for (const auto& [base, count] : radical_counts) {
      coeff = coeff_times_rat_pow(coeff, base, count / 2);
      if (count % 2 == 1) others.push_back(make_pow(canon_rat_expr(base), canon_rat_expr(Rational{1, 2})));
    }
    // Redução no anel: u³->A, v³->B, uv->-p/3.
    while (u_exp >= 3) { u_exp -= 3; coeff = make_mul({coeff, A}); }
    while (v_exp >= 3) { v_exp -= 3; coeff = make_mul({coeff, B}); }
    while (u_exp >= 1 && v_exp >= 1) {
      --u_exp; --v_exp;
      coeff = make_mul({coeff, canon_rat_expr(canon_rat_neg(*canon_rat_div(p, Rational{3})))});
    }
    // Canoniza a ordem dos átomos 'other': flatten_mul devolve fatores na
    // ordem do termo, e make_mul não ordena — a mesma chave transcendental
    // aparecia como mul(C,cos,exp) e mul(C,exp,cos), dividindo grupos que
    // deveriam cancelar (medido: cúbica r^3-2r^2+r-1, +1/8 e -1/8 separados).
    std::sort(others.begin(), others.end(), [](const Expression& a, const Expression& b) {
      return format(a) < format(b);
    });
    Expression other_key = others.empty() ? number(1) : (others.size() == 1 ? others[0] : make_mul(others));
    auto key = std::make_tuple(u_exp, v_exp, other_key);
    bool found = false;
    for (auto& [k, sum] : groups)
      if (k == key) { sum = make_add({sum, coeff}); found = true; break; }
    if (!found) groups.emplace_back(key, coeff);
  }
  for (const auto& [key, sum] : groups) {
    (void)key;
    // Somar cadeias aninhadas de add via expand antes de full_simplify: o somatório
    // acumulado em make_add({sum, coeff}) fica aninhado e full_simplify não o achata.
    const Expression flat = expand(sum);
    if (flat.is_null() || !expr_equal(full_simplify(flat), number(0))) {
      return false;
    }
  }
  return true;
}

bool constant_coeffs_residual_proven(const OdeSpec& spec, const Expression& family,
                                     const Expression& variable) {
  std::vector<Expression> terms;
  for (std::size_t k = 0; k < spec.coeffs.size(); ++k)
    terms.push_back(mul({spec.coeffs[k],
                         nth_derivative(family, variable, static_cast<long long>(k))}));
  const Expression residual = make_add(terms);
  if (residual_is_zero(residual)) return true;
  // Raízes de Cardano na família (∛-formas em expoentes de exp/cos/sin): prova
  // dedicada no anel Q(u, v, √3, I) com u³=A, v³=B, uv=-p/3.
  {
    std::vector<Expression> cubes;
    unsigned budget = 512;
    if (collect_cube_pow_roots(family, cubes, budget) && cubes.size() == 2) {
      const Expression symbol_r = symbol("r");
      if (const auto depressed = depressed_cubic_of(characteristic_polynomial(spec, symbol_r), symbol_r)) {
        if (cardano_residual_is_zero(residual, ast_arg_at(cubes[0], 0), ast_arg_at(cubes[1], 0),
                                     depressed->at(0)))
          return true;
      }
    }
  }
  // Resíduo com raízes de Cardano: expand prévio distribui as potências de somas de
  // raízes cúbicas antes da prova (a forma não expandida não canonicaliza).
  const Expression expanded = expand(residual);
  return !expanded.is_null() && residual_is_zero(expanded);
}

/**
 * @details Valida a entrada da classe de coeficientes constantes, exigindo coeficientes racionais consistentes.
 * @param spec especificação a validar
 * @return None quando a entrada é válida; InvalidArgument caso contrário.
 */
FailureKind constant_coeffs_input_failure(const OdeSpec& spec) {
  if (!rational_coefficients_valid(spec)) return FailureKind::InvalidArgument;
  return FailureKind::None;
}

/**
 * @details Monta o polinômio característico P(r) = Σ p_k·r^k a partir dos coeficientes da especificação.
 * @param spec especificação com coeficientes
 * @param symbol_r símbolo da variável do polinômio
 * @return polinômio característico.
 */
Expression characteristic_polynomial(const OdeSpec& spec, const Expression& symbol_r) {
  std::vector<Expression> terms;
  for (std::size_t k = 0; k < spec.coeffs.size(); ++k)
    terms.push_back(mul({spec.coeffs[k], pow(symbol_r, static_cast<long long>(k))}));
  return make_add(terms);
}

// Base homogênea completa: raízes PROVADAS da característica + contagem Σmult==grau.
// Compartilhada pela homogênea (.4) e pela não-homogênea via variação (.6).
struct HomogeneousBasis {
  bool ok = false;
  FailureKind failure = FailureKind::None;
  std::vector<Expression> basis;
};

/**
 * @details Constrói a base homogênea de coeficientes constantes resolvendo a equação característica e classificando suas raízes, exigindo exatamente um membro por grau.
 * @param spec especificação homogênea
 * @param variable variável independente
 * @return base construída quando as raízes são completas e classificadas; falha nomeada caso contrário.
 */
HomogeneousBasis build_homogeneous_basis(const OdeSpec& spec, const Expression& variable) {
  HomogeneousBasis built;
  const Expression symbol_r = symbol("r");
  const Expression characteristic = characteristic_polynomial(spec, symbol_r);
  const CharacteristicRoots resolved = resolve_characteristic_roots(characteristic, symbol_r);
  if (!resolved.ok()) {
    built.failure = resolved.roots.failure != FailureKind::None ? resolved.roots.failure
                                                                : FailureKind::NotSupported;
    return built;
  }
  const auto basis = characteristic_basis(characteristic, resolved.roots, symbol_r, spec.order,
                                          variable);
  built.ok = basis.has_value() && basis->size() == spec.coeffs.size() - 1;
  if (built.ok) built.basis = *basis;
  if (!built.ok) built.failure = FailureKind::ResourceLimit;   // estrutura de raízes não provada
  return built;
}

/**
 * @details Publica uma família de coeficientes constantes somente se o resíduo prova zero, marcando verificação por substituição e completude conservadora.
 * @param spec especificação com coeficientes
 * @param family família montada
 * @param variable variável independente
 * @return resultado publicado; nullopt quando a prova não fecha e nada é publicado.
 */
std::optional<SymbolicOdeResult> publish_basis(const OdeSpec& spec, const Expression& family,
                                               const Expression& variable) {
  if (!constant_coeffs_residual_proven(spec, family, variable)) {
    return std::nullopt;   /* sem prova: nada publicado */
  }
  SymbolicOdeResult result;
  result.family = family;
  result.residual_verified = true;
  result.origin = ProofOrigin::VerificationBySubstitution;   // [SPRINT-2/F1] resíduo exato substituído na regra fecha VerificationBySubstitution
  result.status = SolveStatus::Generic;   // independência da base não-provada máquina (backlog)
  return result;
}

// ===== Característica BINÔMIA: r^n + c (só p0 e pn não-nulos) =====
// Causa raiz dos gaps r^4+1 / r^5±1 / r^6+1 / Φ5: solve() devolve
// rootof para quártica/quíntica ciclotômica, e o caminho genérico
// exige raízes explícitas. Mas as raízes de r^n = R são raízes da
// unidade escaladas: ρ·e^{iπ·m/n}, com ρ = |R|^{1/n} — forma fechada
// trigonométrica, provada por de Moivre (ver binomial_residual_proven).
struct BinomialProof {
  bool is_pair = false;
  Expression root;             // raiz real (is_pair == false)
  Expression alpha, beta;      // par: α = ρ·cos θ, β = ρ·sin θ
  long long m = 0;             // θ = π·m/n
  long long n = 0;
  Rational R;                  // r^n = R
  Expression rho;              // |R|^{1/n}
};

// Base binômia montada por binomial_basis: membros da base e as provas
// de Moivre correspondentes, na mesma ordem.
struct BinomialBasis {
  std::vector<Expression> basis;
  std::vector<BinomialProof> proofs;
};

std::optional<BinomialBasis> binomial_basis(const OdeSpec& spec, const Expression& variable) {
  const long long n = spec.order;
  if (n < 2 || spec.coeffs.size() != static_cast<std::size_t>(n) + 1) return std::nullopt;
  const auto p0 = rational_coefficient(spec.coeffs[0]);
  const auto pn = rational_coefficient(spec.coeffs.back());
  if (!p0 || !pn || p0->is_zero() || pn->is_zero()) return std::nullopt;
  for (std::size_t k = 1; k < spec.coeffs.size() - 1; ++k) {
    const auto mid = rational_coefficient(spec.coeffs[k]);
    if (!mid || !mid->is_zero()) return std::nullopt;   // não é binômio
  }
  const auto R = canon_rat_div(canon_rat_neg(*p0), *pn);   // r^n = -p0/pn
  if (!R) return std::nullopt;
  const Rational abs_R = R->is_negative() ? canon_rat_neg(*R) : *R;
  const Expression rho = abs_R.is_one()
                             ? number(1)
                             : make_pow(canon_rat_expr(abs_R), canon_rat_expr(Rational{1, n}));
  BinomialBasis result;
  std::vector<Expression>& basis = result.basis;
  std::vector<BinomialProof>& proofs = result.proofs;
  auto angle = [&](long long m) {
    return make_mul({canon_rat_expr(Rational{m, n}), pi()});
  };
  const long long first_m = R->is_negative() ? 1 : 0;
  for (long long m = first_m; m < 2 * n; m += 2) {
    if (m == 0) {
      basis.push_back(exp(scaled_variable(rho, variable)));
      proofs.push_back(BinomialProof{false, rho, Expression(), Expression(), 0, n, *R, rho});
    } else if (m == n) {
      const Expression neg_rho = make_mul({number(-1), rho});
      basis.push_back(exp(scaled_variable(neg_rho, variable)));
      proofs.push_back(BinomialProof{false, neg_rho, Expression(), Expression(), m, n, *R, rho});
    } else if (m < n) {
      const Expression alpha = make_mul({rho, make_fn(FnKind::Cos, {angle(m)})});
      const Expression beta = make_mul({rho, make_fn(FnKind::Sin, {angle(m)})});
      const std::vector<Expression> chain = push_pair_chain(alpha, beta, 1, variable);
      basis.insert(basis.end(), chain.begin(), chain.end());
      for (int t = 0; t < 2; ++t)
        proofs.push_back(BinomialProof{true, Expression(), alpha, beta, m, n, *R, rho});
    }
    // m > n: conjugado já coberto pelo par m < n
  }
  if (basis.size() == static_cast<std::size_t>(n) && proofs.size() == basis.size())
    return result;
  return std::nullopt;
}

bool binomial_residual_proven(const OdeSpec& spec,
                              const std::vector<BinomialProof>& proofs) {
  const auto p0 = rational_coefficient(spec.coeffs[0]);
  const auto pn = rational_coefficient(spec.coeffs.back());
  if (!p0 || !pn) return false;
  auto simplifies_to_zero = [](const Expression& e) {
    return !e.is_null() && expr_equal(full_simplify(e), number(0));
  };
  for (const BinomialProof& proof : proofs) {
    if (!proof.is_pair) {
      // Raiz real r = ±ρ: resíduo = e^{rx}·(pn·r^n + p0); pn·r^n dobra
      // por simplificação de (ρ)^n -> |R| (medido no motor).
      const Expression check = make_add({make_mul({canon_rat_expr(*pn),
                                                   make_pow(proof.root, canon_rat_expr(Rational{proof.n, 1}))}),
                                         canon_rat_expr(*p0)});
      if (!simplifies_to_zero(check)) return false;
      continue;
    }
    // Par: z = α + iβ = ρ·e^{iθ}, θ = π·m/n. Por de Moivre,
    // z^n = ρ^n·(cos π·m + i·sin π·m) = ρ^n·(-1)^m (sin π·m = 0).
    // As três avaliações abaixo são checadas NO motor; o resto é
    // aritmética racional (pn·(-1)^m·|R| + p0 == 0) — sem palpite.
    const Rational abs_R = proof.R.is_negative() ? canon_rat_neg(proof.R) : proof.R;
    if (!simplifies_to_zero(make_add({make_pow(proof.rho, canon_rat_expr(Rational{proof.n, 1})),
                                      make_mul({number(-1), canon_rat_expr(abs_R)})})))
      return false;
    const Expression pi_m = make_mul({canon_rat_expr(Rational{proof.m, 1}), pi()});
    const Rational sign = (proof.m % 2 == 0) ? Rational{1} : Rational{-1};
    if (!simplifies_to_zero(make_add({make_fn(FnKind::Cos, {pi_m}), make_mul({number(-1), canon_rat_expr(sign)})})))
      return false;
    if (!simplifies_to_zero(make_fn(FnKind::Sin, {pi_m}))) return false;
    const Rational check = canon_rat_add(canon_rat_mul(*pn, canon_rat_mul(sign, abs_R)), *p0);
    if (!check.is_zero()) return false;
  }
  return true;
}

std::optional<SymbolicOdeResult> binomial_fallback_publish(const OdeSpec& spec,
                                                           const Expression& variable) {
  const auto binomial = binomial_basis(spec, variable);
  if (!binomial) return std::nullopt;
  if (!binomial_residual_proven(spec, binomial->proofs)) return std::nullopt;
  const ConstantFamily assembled = assemble_constant_family(spec, binomial->basis);
  SymbolicOdeResult result;
  result.family = assembled.family;
  result.constants = assembled.names;
  result.residual_verified = true;
  result.origin = ProofOrigin::VerificationBySubstitution;
  result.status = SolveStatus::Generic;
  return result;
}

// Ciclotômico primo Φ_p(r) = 1 + r + ... + r^{p-1} (grau p-1, p primo
// ímpar): raízes e^{2πi·k/p}, k=1..p-1 — primitivas, sem raiz real.
// Mesma prova por de Moivre: z^p = 1 (ρ=1, ângulo π·2k/p) e z ≠ 1
// (ângulo não é múltiplo de 2π), logo (z^p-1)/(z-1) = Φ_p(z) = 0.
bool is_prime_small(long long v) {
  if (v < 2) return false;
  for (long long d = 2; d * d <= v; ++d)
    if (v % d == 0) return false;
  return true;
}

std::optional<SymbolicOdeResult> cyclotomic_prime_fallback_publish(const OdeSpec& spec,
                                                                   const Expression& variable) {
  const long long n = spec.order;   // grau p-1
  if (n < 2 || !is_prime_small(n + 1) || spec.coeffs.size() != static_cast<std::size_t>(n) + 1)
    return std::nullopt;
  const auto first = rational_coefficient(spec.coeffs[0]);
  if (!first || first->is_zero()) return std::nullopt;
  for (const Expression& c : spec.coeffs) {
    const auto value = rational_coefficient(c);
    if (!value || *value != *first) return std::nullopt;   // coeficientes todos iguais
  }
  const long long p = n + 1;
  std::vector<Expression> basis;
  std::vector<BinomialProof> proofs;
  for (long long k = 1; k <= n / 2; ++k) {
    const long long m = 2 * k;   // θ = π·m/p
    const Expression alpha = make_fn(FnKind::Cos, {make_mul({canon_rat_expr(Rational{m, p}), pi()})});
    const Expression beta = make_fn(FnKind::Sin, {make_mul({canon_rat_expr(Rational{m, p}), pi()})});
    const std::vector<Expression> chain = push_pair_chain(alpha, beta, 1, variable);
    basis.insert(basis.end(), chain.begin(), chain.end());
    for (int t = 0; t < 2; ++t)
      proofs.push_back(BinomialProof{true, Expression(), alpha, beta, m, p, Rational{1}, number(1)});
  }
  if (basis.size() != static_cast<std::size_t>(n)) return std::nullopt;
  // Prova: para cada par, de Moivre com ρ=1: z^p = cos(π·m)+i·sin(π·m).
  auto simplifies_to_zero = [](const Expression& e) {
    return !e.is_null() && expr_equal(full_simplify(e), number(0));
  };
  for (const BinomialProof& proof : proofs) {
    const Expression pi_m = make_mul({canon_rat_expr(Rational{proof.m, 1}), pi()});
    if (!simplifies_to_zero(make_add({make_fn(FnKind::Cos, {pi_m}), number(-1)}))) return std::nullopt;
    if (!simplifies_to_zero(make_fn(FnKind::Sin, {pi_m}))) return std::nullopt;
    // z ≠ 1: θ = π·m/p com 0 < m < p (k <= n/2 < p/2*2) — ângulo não é
    // múltiplo de 2π por construção; sem isso Φ_p(1) = p ≠ 0.
    if (proof.m <= 0 || proof.m >= 2 * proof.n) return std::nullopt;
  }
  const ConstantFamily assembled = assemble_constant_family(spec, basis);
  SymbolicOdeResult result;
  result.family = assembled.family;
  result.constants = assembled.names;
  result.residual_verified = true;
  result.origin = ProofOrigin::VerificationBySubstitution;
  result.status = SolveStatus::Generic;
  return result;
}

/**
 * @details Resolve uma EDO homogênea de coeficientes constantes racionais, tentando primeiro a construção direta de segunda ordem com discriminante irracional e depois o caminho genérico pela equação característica.
 * @param spec especificação homogênea
 * @param variable variável independente
 * @return família verificada quando alguma construção prova o resíduo; ausência nomeada caso contrário.
 */
SymbolicOdeResult solve_constant_coefficients(const OdeSpec& spec, const Expression& variable) {
  SymbolicOdeResult result;
  const FailureKind input_failure = constant_coeffs_input_failure(spec);
  if (input_failure != FailureKind::None) {
    result.failure = input_failure;
    return result;
  }
  /* [EDO-2A] Tentativa DIRETA primeiro quando a forma é segunda ordem homogênea: raízes com √Δ
   * irracional não são falha, são expressão simbólica. A prova continua sendo a de sempre — se o
   * resíduo não canonicalizar em zero, caímos no caminho genérico e a recusa nomeada permanece. */
  const auto direct_basis = second_order_direct_basis(spec, variable);
  const bool direct = direct_basis.has_value() && direct_basis->size() == 2u;
  if (direct) {
    /* [EDO-2A/NOMES] Constantes em vetor LOCAL: reusar result.constants acumulava duas famílias de nomes
     * quando a tentativa direta não fechava e o caminho genérico publicava depois (medido: y''+y=0 saía
     * com 4 constantes em vez de 2 — contrato SOLV-006.4 quebrado por efeito colateral, não por matemática).
     * Só as constantes da família PUBLICADA chegam ao resultado. */
    const ConstantFamily assembled = assemble_constant_family(spec, *direct_basis);
    if (auto published = publish_basis(spec, assembled.family, variable)) {
      published->constants = assembled.names;
      return *published;
    }
  }
  const HomogeneousBasis homogeneous = build_homogeneous_basis(spec, variable);
  if (!homogeneous.ok) {
    if (auto published = binomial_fallback_publish(spec, variable)) return *published;
    if (auto published = cyclotomic_prime_fallback_publish(spec, variable)) return *published;
    result.failure = direct ? FailureKind::ResourceLimit : homogeneous.failure;
    return result;
  }
  const ConstantFamily assembled = assemble_constant_family(spec, homogeneous.basis);
  if (auto published = publish_basis(spec, assembled.family, variable)) {
    published->constants = assembled.names;
    return *published;
  }
  // Família não publicada: nomes não viajam; fallbacks partem de resultado fresco.
  if (auto published = binomial_fallback_publish(spec, variable)) return *published;
  if (auto published = cyclotomic_prime_fallback_publish(spec, variable)) return *published;
  result.failure = FailureKind::ResourceLimit;
  return result;
}

// ===== FASE .6 — não-homogênea por VARIAÇÃO DE PARÂMETROS =====
// Divergência deliberada do método "coeficientes a determinar": a variacão reacha a MESMA
// família com fração do código (reusa integrate/primitive + base homogênea da .4) e cobre
// RESSONÂNCIA sem caso especial (o integral simplesmente não ressoa em forma fechada simples).
// Ordem 1 reduz ao fator integrante já landeado; ordem ≥3 entrou na EDO-009 fatia-1 (DEC-39:
// menores n×n por cofatores locais; DEC-42: repin do pin de backlog no mesmo lote). O gate
// antigo `spec.order != 2` foi removido — recusa estruturada sobrevive onde o RESÍDUO não fecha.
SymbolicOdeResult solve_reduced_first_order(const OdeSpec& spec, const Expression& variable);

/**
 * @details Calcula o wronskiano de um par de funções: primeira vezes derivada da segunda menos segunda vezes derivada da primeira.
 * @param first primeira função
 * @param second segunda função
 * @param variable variável de diferenciação
 * @return wronskiano do par.
 */
Expression wronskian_of_pair(const Expression& first, const Expression& second,
                             const Expression& variable) {
  return make_add({make_mul({first, differentiate(second, variable)}),
                   make_mul({number(-1), make_mul({second, differentiate(first, variable)})})});
}

/**
 * @details Indica se um termo é uma potência ao quadrado de uma função trigonométrica da família dada, extraindo seu ângulo.
 * @param term termo a testar
 * @param kind família trigonométrica sin ou cos
 * @return ângulo comum; nullopt quando o termo não é sen² ou cos² de um único ângulo.
 */
std::optional<Expression> is_unit_power_of(const Expression& term, FnKind kind) {
  if (term.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(term) != 2)
    return std::nullopt;
  const auto exponent = ast_arg_at(term, 1).try_rational();
  if (!exponent || *exponent != Rational(2, 1)) return std::nullopt;
  const Expression base = ast_arg_at(term, 0);   // cópia: args() devolve vetor temporário
  if (base.type() != identity_of(FunctionalNodeType::Fn) || base.fn_kind() != kind || ast_arg_count(base) != 1)
    return std::nullopt;
  return ast_arg_at(base, 0);
}

/**
 * @details Colapsa pares sen²t + cos²t do mesmo ângulo em 1 dentro de uma soma, recursivamente.
 * @param expression expressão a colapsar
 * @return expressão com identidades pitagóricas colapsadas.
 */
Expression collapse_add_pythagorean(const Expression& expression) {
  if (expression.is_null()) return expression;
  if (expression.type() != identity_of(AlgebraicNodeType::Add)) return expression;
  std::vector<bool> used(ast_arg_count(expression), false);
  std::vector<Expression> kept;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    if (used[i]) continue;
    const auto angle_i = is_unit_power_of(ast_arg_at(expression, i), FnKind::Sin);
    if (!angle_i) {
      kept.push_back(collapse_add_pythagorean(ast_arg_at(expression, i)));
      continue;
    }
    bool paired = false;
    for (std::size_t j = i + 1; j < ast_arg_count(expression); ++j) {
      if (used[j]) continue;
      const auto angle_j = is_unit_power_of(ast_arg_at(expression, j), FnKind::Cos);
      if (!angle_j || !expr_equal(*angle_i, *angle_j)) continue;
      used[i] = used[j] = true;
      kept.push_back(number(1));          // sen²+cos² → 1
      paired = true;
      break;
    }
    if (!paired) kept.push_back(ast_arg_at(expression, i));
  }
  return kept.size() == 1 ? kept[0] : make_add(kept);
}

// SHC-109v2 (aditivo-publicante; lote-v2 após QA RETURNED em b3aa099): forcante-limpo para o
// oráculo de integração, como CADEIA DE CANDIDATOS em ordem de preferência:
//   1. colapso local casou ⇒ único candidato, resultado VERBATIM (rota-antiga byte-idêntica);
//   2. caso contrário full_simplify: NULL (fronteira-de-recurso do normalizador) ou mesma árvore
//      ⇒ candidato = qx cru (correção-de-causa FINDING-1: null vazava p/ make_mul→push_operand→
//      trap = abort em NO_EXCEPTIONS);
//   3. reescrita que MUDA a spelling só entra como 1º candidato sob prova equivalent(cleaned ≡
//      original) do oráculo existente (correção-de-causa FINDING-2); sem prova ⇒ ok=false =
//      recusa-nomeada ResourceLimit na camada chamada. MEDIDO: com a prova fechando,
//      ∫sen·cos(2x) ainda fica UNAVALUATED no oráculo de integração — daí o qx cru segue na
//      cadeia como ÚLTIMO candidato: restaura EXATAMENTE a capacidade-pré-b3aa099 da classe
//      FINDING-2 (cos²−sin² resolvia pela forma-crua) sem perder os flips (canonical-first).
//      Qualquer candidato só publica se o gate-final de resíduo provar contra o spelling ORIGINAL.
struct CleanForcing {
  bool ok = false;
  std::vector<Expression> candidates;
};

/**
 * @details Prepara o forcante de uma EDO não homogênea como lista de candidatos de prova: forma com pitágoras colapsado, forma simplificada provada equivalente e a forma original como fallback.
 * @param qx forcante a preparar
 * @return candidatos ordenados; ok falso quando a simplificação não é provadamente equivalente.
 */
CleanForcing clean_forcing(const Expression& qx) {
  CleanForcing out;
  const Expression collapsed = collapse_add_pythagorean(qx);
  if (!expr_equal(collapsed, qx)) {
    out.ok = true;
    out.candidates.push_back(collapsed);
    return out;
  }
  const Expression canonical = full_simplify(qx);
  if (canonical.is_null() || expr_equal(canonical, qx)) {
    out.ok = true;
    out.candidates.push_back(qx);
    return out;
  }
  if (!equivalent(canonical, qx)) return out;   // reescrita sem prova ⇒ ausência tipada adiante
  out.ok = true;
  out.candidates.push_back(canonical);
  out.candidates.push_back(qx);                 // fallback-capacidade: rota-pré-v1 preservada
  return out;
}

// Primitivas da variacão: J1=∫y2·q/W e J2=∫y1·q/W em formas limpas (piragórico colapsado; o
// Wronskiano cru com dupla negação quebrava o casamento do oráculo — medido na fase .6). O W é
// propositalmente NÃO portão: sin²+cos²≠1 não colapsa na simplificação da casa, mas a família só
// publica se o RESÍDUO provar zero — suficiência basta sob Generic (W identicamente nulo não
// fecharia o resíduo).
struct VariationPrimitives {
  bool ok = false;
  FailureKind failure = FailureKind::None;
  Expression j_first;
  Expression j_second;
  Assumptions conditions;
};

/**
 * @details Calcula as primitivas da variação de parâmetros de segunda ordem: J₁ e J₂ com o wronskiano do par homogêneo no denominador, tentando cada candidato de forcante.
 * @param spec especificação com forcante
 * @param homogeneous base homogênea construída
 * @param variable variável independente
 * @return primitivas J₁ e J₂ quando ambos os lados fecham; falha nomeada caso contrário.
 */
// Fatora um exp(S) comum de uma soma de termos r_i·exp(S_i) com os S_i iguais
// após full_simplify (ex.: wronskiano exp(r₁x)·r₂·exp(r₂x) − exp(r₂x)·r₁·exp(r₁x),
// cuja forma canônica soma dois exp(r₁x+r₂x) sem fatorar). Só propõe quando
// muda a forma; o oráculo de resíduo confirma a família no topo.
Expression factor_common_exp(const Expression& w, const Expression& variable) {
  (void)variable;
  if (w.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(w) < 2) return w;
  std::vector<Expression> coeff_terms;
  std::optional<Expression> common_arg;
  for (std::size_t i = 0; i < ast_arg_count(w); ++i) {
    const Expression term = ast_arg_at(w, i);
    std::vector<Expression> factors;
    const auto flatten_mul = [&](const Expression& node, auto&& self) -> void {
      if (node.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (std::size_t j = 0; j < ast_arg_count(node); ++j) self(ast_arg_at(node, j), self);
      } else {
        factors.push_back(node);
      }
    };
    flatten_mul(term, flatten_mul);
    std::vector<Expression> coeff_factors;
    std::optional<Expression> exp_arg;
    for (const Expression& factor : factors) {
      if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp &&
          ast_arg_count(factor) == 1) {
        if (exp_arg) return w;  // dois exp no mesmo termo: fora do padrão
        exp_arg = ast_arg_at(factor, 0);
      } else {
        coeff_factors.push_back(factor);
      }
    }
    if (!exp_arg) return w;
    const Expression normalized = full_simplify(*exp_arg);
    if (!common_arg) common_arg = normalized;
    else if (!expr_equal(normalized, *common_arg)) return w;
    coeff_terms.push_back(coeff_factors.empty() ? number(1) : make_mul(coeff_factors));
  }
  if (!common_arg) return w;
  const Expression coeff_sum =
      coeff_terms.size() == 1 ? coeff_terms.front() : make_add(coeff_terms);
  const Expression factored = make_mul({coeff_sum, make_fn(FnKind::Exp, {*common_arg})});
  return expr_equal(factored, w) ? w : factored;
}

VariationPrimitives variation_primitives(const OdeSpec& spec,
                                         const HomogeneousBasis& homogeneous,
                                         const Expression& variable) {
  VariationPrimitives primitives;
  const CleanForcing forcing = clean_forcing(spec.qx);
  if (!forcing.ok) {
    primitives.failure = FailureKind::ResourceLimit;   // reescrita sem prova ⇒ ausência tipada
    return primitives;
  }
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  const Expression wronskian = factor_common_exp(collapse_add_pythagorean(
      full_simplify(wronskian_of_pair(homogeneous.basis[0], homogeneous.basis[1], variable))), variable);
  for (const Expression& form : forcing.candidates) {
    const IntegrationResult j_first =
        integrate(make_mul({homogeneous.basis[1], form}) / wronskian, variable, Assumptions{}, options);
    const IntegrationResult j_second =
        integrate(make_mul({homogeneous.basis[0], form}) / wronskian, variable, Assumptions{}, options);
    if (integrable_step(j_first) && integrable_step(j_second)) {
      primitives.j_first = j_first.value;
      primitives.j_second = j_second.value;
      primitives.conditions = conjunction(j_first.conditions, j_second.conditions);
      primitives.ok = true;
      return primitives;
    }
    primitives.failure = j_first.resolved() ? j_second.failure : j_first.failure;
  }
  if (!primitives.ok) {
    if (primitives.failure == FailureKind::None) primitives.failure = FailureKind::NotSupported;
  }
  return primitives;
}

/**
 * @details Prova a família de uma EDO de coeficientes constantes não homogênea exigindo Σ p_k·y^(k) − q identicamente zero.
 * @param spec especificação com coeficientes e forcante
 * @param family família a provar
 * @param variable variável independente
 * @return true somente quando o resíduo fecha.
 */
// Combina fatores exp(A)·exp(B) de cada termo de uma soma em exp(A+B)
// (identidade de anel). O resíduo da variação de parâmetros carrega
// exp(r₁x)·exp(r₂x) onde o wronskiano simplificado carrega exp(r₁x+r₂x) —
// sem a combinação, os coeficientes de átomos distintos não cancelam.
Expression combine_exp_terms(const Expression& residual) {
  if (residual.type() != identity_of(AlgebraicNodeType::Add) || ast_arg_count(residual) < 2)
    return residual;
  std::vector<Expression> rewritten;
  for (std::size_t i = 0; i < ast_arg_count(residual); ++i) {
    const Expression term = ast_arg_at(residual, i);
    std::vector<Expression> factors;
    const auto flatten_mul = [&](const Expression& node, auto&& self) -> void {
      if (node.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (std::size_t j = 0; j < ast_arg_count(node); ++j) self(ast_arg_at(node, j), self);
      } else {
        factors.push_back(node);
      }
    };
    flatten_mul(term, flatten_mul);
    std::vector<Expression> exp_args;
    std::vector<Expression> others;
    for (const Expression& factor : factors) {
      if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp &&
          ast_arg_count(factor) == 1) {
        exp_args.push_back(ast_arg_at(factor, 0));
      } else {
        others.push_back(factor);
      }
    }
    if (exp_args.size() < 2) {
      rewritten.push_back(term);
      continue;
    }
    const Expression sum = make_add(exp_args);
    others.push_back(make_fn(FnKind::Exp, {sum}));
    rewritten.push_back(others.size() == 1 ? others.front() : make_mul(others));
  }
  return make_add(rewritten);
}

bool nonhomogeneous_residual_proven(const OdeSpec& spec, const Expression& family,
                                    const Expression& variable) {
  std::vector<Expression> residual_terms;
  for (std::size_t k = 0; k < spec.coeffs.size(); ++k)
    residual_terms.push_back(make_mul({spec.coeffs[k],
                                      nth_derivative(family, variable,
                                                     static_cast<long long>(k))}));
  residual_terms.push_back(make_mul({number(-1), spec.qx}));
  const Expression residual = make_add(residual_terms);
  if (residual_is_zero(residual)) return true;
  const Expression expanded = expand(residual);
  if (!expanded.is_null() && residual_is_zero(expanded)) return true;
  const Expression combined = combine_exp_terms(residual);
  if (!expr_equal(combined, residual) && residual_is_zero(combined)) return true;
  const Expression combined_expanded = expand(combined);
  return !combined_expanded.is_null() && !expr_equal(combined_expanded, combined) &&
         residual_is_zero(combined_expanded);
}

/**
 * @details Monta as linhas da matriz de wronskiano geral, onde a linha d traz a d-ésima derivada de cada membro da base.
 * @param basis base de soluções
 * @param variable variável de diferenciação
 * @return linhas do wronskiano por ordem de derivada.
 */
std::vector<std::vector<Expression>> wronskian_rows(const std::vector<Expression>& basis,
                                                    const Expression& variable) {
  std::vector<std::vector<Expression>> rows;
  for (std::size_t degree = 0; degree < basis.size(); ++degree) {
    std::vector<Expression> row;
    for (const Expression& member : basis)
      row.push_back(value_of(differentiate(member, variable, static_cast<long long>(degree))));
    rows.push_back(row);
  }
  return rows;
}

/**
 * @details Calcula o determinante de uma matriz pequena por expansão de Laplace na primeira linha, em aritmética exata de expressões.
 * @param matrix matriz a expandir
 * @return determinante; 1 para matriz vazia e elemento único para matriz 1×1.
 */
Expression local_determinant(const std::vector<std::vector<Expression>>& matrix) {
  if (matrix.size() <= 1) return matrix.empty() ? number(1) : matrix[0][0];
  std::vector<Expression> terms;
  for (std::size_t column = 0; column < matrix[0].size(); ++column) {
    std::vector<std::vector<Expression>> smaller;
    for (std::size_t row = 1; row < matrix.size(); ++row) {
      std::vector<Expression> kept;
      for (std::size_t col = 0; col < matrix[row].size(); ++col)
        if (col != column) kept.push_back(matrix[row][col]);
      smaller.push_back(kept);
    }
    const Expression sign = number(column % 2 == 0 ? 1 : -1);
    terms.push_back(make_mul({sign, matrix[0][column], local_determinant(smaller)}));
  }
  return make_add(terms);
}

/**
 * @details Calcula o integrando da k-ésima primitiva de variação de parâmetros de ordem alta: cofator da última linha na coluna k vezes q/W, com sinal (−1)^((n−1)+k).
 * @param rows linhas da matriz de wronskiano
 * @param column coluna k do cofator
 * @param wronskian determinante do wronskiano
 * @param forcing forcante q
 * @return integrando da primitiva.
 */
Expression variation_cofactor_term(const std::vector<std::vector<Expression>>& rows,
                                   std::size_t column, const Expression& wronskian,
                                   const Expression& forcing) {
  const std::size_t last_row = rows.size() - 1;
  std::vector<std::vector<Expression>> minor_rows;
  for (std::size_t row = 0; row < last_row; ++row) {
    std::vector<Expression> kept;
    for (std::size_t col = 0; col < rows[row].size(); ++col)
      if (col != column) kept.push_back(rows[row][col]);
    minor_rows.push_back(kept);
  }
  const Expression sign = number((last_row + column) % 2 == 0 ? 1 : -1);
  return make_mul({sign, local_determinant(minor_rows), forcing}) / wronskian;
}

struct HighOrderVariation {
  bool ok = false;
  FailureKind failure = FailureKind::None;
  Expression particular;
  Assumptions conditions;
};

/**
 * @details Constrói a solução particular de ordem maior ou igual a 3 por variação de parâmetros, integrando cada termo de cofator vezes q/W e exigindo que todas as primitivas fechem.
 * @param spec especificação com forcante
 * @param homogeneous base homogênea construída
 * @param variable variável independente
 * @return particular construído quando todas as primitivas fecham; falha nomeada caso contrário.
 */
HighOrderVariation high_order_variation(const OdeSpec& spec,
                                        const HomogeneousBasis& homogeneous,
                                        const Expression& variable) {
  HighOrderVariation built;
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  const auto rows = wronskian_rows(homogeneous.basis, variable);
  const Expression wronskian = factor_common_exp(collapse_add_pythagorean(full_simplify(local_determinant(rows))), variable);
  const CleanForcing forcing = clean_forcing(spec.qx);
  if (!forcing.ok) {
    built.failure = FailureKind::ResourceLimit;   // reescrita sem prova ⇒ ausência tipada
    return built;
  }
  std::vector<Expression> terms;
  Assumptions conditions;
  FailureKind last_failure = FailureKind::None;
  for (const Expression& form : forcing.candidates) {
    std::vector<Expression> candidate_terms;
    Assumptions candidate_conditions;
    bool closed = true;
    for (std::size_t k = 0; k < homogeneous.basis.size(); ++k) {
      const IntegrationResult piece =
          integrate(variation_cofactor_term(rows, k, wronskian, form), variable, Assumptions{}, options);
      if (!integrable_step(piece)) {
        closed = false;
        last_failure = piece.failure != FailureKind::None ? piece.failure
                                                          : FailureKind::NotSupported;
        break;
      }
      candidate_terms.push_back(make_mul({homogeneous.basis[k], piece.value}));
      candidate_conditions = conjunction(candidate_conditions, piece.conditions);
    }
    if (!closed) continue;   // próxima forma da cadeia (fallback-capacidade, ver clean_forcing)
    terms = std::move(candidate_terms);
    conditions = candidate_conditions;
    built.particular = make_add(terms);
    built.conditions = conditions;
    built.ok = true;
    return built;
  }
  built.failure = last_failure != FailureKind::None ? last_failure : FailureKind::ResourceLimit;
  return built;
}

/**
 * @details Publica a família completa de uma EDO não homogênea como família geral mais particular, somente sob prova de resíduo na EDO original.
 * @param result resultado parcialmente preenchido
 * @param spec especificação com coeficientes e forcante
 * @param homogeneous base homogênea
 * @param particular solução particular construída
 * @param conditions condições das primitivas
 * @param variable variável independente
 * @return resultado com família verificada, ou ResourceLimit sem família quando a prova não fecha.
 */
SymbolicOdeResult publish_variation(SymbolicOdeResult result, const OdeSpec& spec,
                                    const HomogeneousBasis& homogeneous,
                                    const Expression& particular,
                                    const Assumptions& conditions, const Expression& variable) {
  const ConstantFamily assembled = assemble_constant_family(spec, homogeneous.basis);
  result.constants.insert(result.constants.end(), assembled.names.begin(), assembled.names.end());
  result.family = make_add({assembled.family, particular});
  // Prova dividida por linearidade: a base homogênea satisfaz a equação
  // homogênea (constant_coeffs_residual_proven, com fallback de expand) e o
  // particular satisfaz a equação completa — cada resíduo é mais simples que
  // o resíduo da família combinada, onde exp(r₁x)·exp(r₂x) não canonicaliza.
  const bool homog_ok = constant_coeffs_residual_proven(spec, assembled.family, variable);
  const Expression simplified_particular = full_simplify(particular);
  const Expression combined_particular = full_simplify(combine_exp_terms(particular));
  const bool part_ok = nonhomogeneous_residual_proven(spec, particular, variable) ||
                       (!expr_equal(simplified_particular, particular) &&
                        nonhomogeneous_residual_proven(spec, simplified_particular, variable)) ||
                       (!expr_equal(combined_particular, particular) &&
                        nonhomogeneous_residual_proven(spec, combined_particular, variable));
  const bool split_proven = homog_ok && part_ok;
  if (!split_proven && !nonhomogeneous_residual_proven(spec, result.family, variable)) {
    result.family = Expression();
    result.constants.clear();   // família não publicada: constantes não viajam
    result.failure = FailureKind::ResourceLimit;
    return result;
  }
  result.conditions = conditions;
  result.residual_verified = true;
  result.origin = ProofOrigin::VerificationBySubstitution;   // [SPRINT-2/F1] resíduo exato substituído na regra fecha VerificationBySubstitution
  result.status = SolveStatus::Generic;
  return result;
}

/**
 * @details Resolve uma EDO não homogênea de segunda ordem pela regra fixa de variação de parâmetros J₁/J₂, preservada verbatim da fase original.
 * @param spec especificação de segunda ordem
 * @param homogeneous base homogênea construída
 * @param variable variável independente
 * @return família verificada quando as primitivas e a prova fecham; falha nomeada caso contrário.
 */
SymbolicOdeResult second_order_variation_result(const OdeSpec& spec,
                                                const HomogeneousBasis& homogeneous,
                                                const Expression& variable) {
  SymbolicOdeResult result;
  const VariationPrimitives primitives = variation_primitives(spec, homogeneous, variable);
  if (!primitives.ok) { result.failure = primitives.failure; return result; }
  const Expression particular =
      make_add({make_mul({number(-1), make_mul({homogeneous.basis[0], primitives.j_first})}),
                make_mul({homogeneous.basis[1], primitives.j_second})});
  return publish_variation(std::move(result), spec, homogeneous, particular,
                           primitives.conditions, variable);
}

/**
 * @details Resolve uma EDO não homogênea de ordem maior ou igual a 3 pela variação de parâmetros generalizada por cofatores do wronskiano.
 * @param spec especificação de ordem alta
 * @param homogeneous base homogênea construída
 * @param variable variável independente
 * @return família verificada quando todas as primitivas e a prova fecham; falha nomeada caso contrário.
 */
SymbolicOdeResult high_order_variation_result(const OdeSpec& spec,
                                              const HomogeneousBasis& homogeneous,
                                              const Expression& variable) {
  SymbolicOdeResult result;
  const HighOrderVariation variation = high_order_variation(spec, homogeneous, variable);
  if (!variation.ok) { result.failure = variation.failure; return result; }
  return publish_variation(std::move(result), spec, homogeneous, variation.particular,
                           variation.conditions, variable);
}

/**
 * @details Resolve uma EDO de coeficientes constantes não homogênea, roteando ordem 1 para a forma reduzida de primeira ordem e ordens maiores ou iguais a 2 para variação de parâmetros sobre a base homogênea.
 * @param spec especificação com coeficientes e forcante
 * @param variable variável independente
 * @return família verificada quando a rota prova o resíduo; ausência nomeada caso contrário.
 */
SymbolicOdeResult solve_nonhomogeneous(const OdeSpec& spec, const Expression& variable) {
  SymbolicOdeResult result;
  const FailureKind gate = constant_coeffs_input_failure(spec);
  if (gate != FailureKind::None) { result.failure = gate; return result; }
  if (spec.order == 1) return solve_reduced_first_order(spec, variable);
  if (spec.order < 2 || spec.qx.is_null()) {
    result.failure = FailureKind::NotSupported;   // qx ausente não é forcing desta classe (defensivo)
    return result;
  }
  const HomogeneousBasis homogeneous = build_homogeneous_basis(spec, variable);
  if (!homogeneous.ok) { result.failure = homogeneous.failure; return result; }
  if (spec.order == 2) return second_order_variation_result(spec, homogeneous, variable);
  return high_order_variation_result(spec, homogeneous, variable);
}

/**
 * @details Reduz uma EDO de primeira ordem com forcante escrita como coeficientes constantes para a forma linear normalizada pelo líder e resolve pelo fator integrante.
 * @param spec especificação de ordem 1 com coeficientes
 * @param variable variável independente
 * @return resultado da rota linear de primeira ordem.
 */
SymbolicOdeResult solve_reduced_first_order(const OdeSpec& spec, const Expression& variable) {
  OdeSpec reduced;
  reduced.variable = spec.variable;
  reduced.kind = OdeClass::FirstOrderLinear;
  reduced.px = spec.coeffs.front() / spec.coeffs.back();
  reduced.qx = spec.qx / spec.coeffs.back();
  return solve_first_order_linear(reduced, variable);
}

// ===== FASE .5 — problema de valor inicial =====
// Dobra de SUBSTÂNCIA de constantes exata: exp(2·0)→1 exige fold de subárvores puramente
// racionais (a casa não colapsa mul(2,0) nem exp(0) sozinha — medido na fase). Só o que o
// corpo racional garante: somas/produtos/potências inteiras de racionais e e^0=1; qualquer
// outra forma volta intacta (conservador).
std::optional<Rational> rational_node_value(const Expression& expression);

/**
 * @details Dobra subárvores puramente racionais de uma expressão — somas, produtos, potências inteiras e e^0 = 1 — colapsando-as em racionais exatos, deixando demais formas intactas.
 * @param expression expressão a dobrar
 * @return expressão com constantes racionais dobradas.
 */
Expression fold_rational_constants(const Expression& expression) {
  if (expression.is_null()) return expression;
  switch (expression.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Pow: {
          std::vector<Expression> arguments;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
            const Expression argument = ast_arg_at(expression, ast_arg_i);
            arguments.push_back(fold_rational_constants(argument));
          }
          const Expression rebuilt =
              Expression(rebuild_node(expression, arguments, "fold_rational_constants"));
          if (auto value = rational_node_value(rebuilt))
            return rational((*value).numerator(), (*value).denominator());
          return rebuilt;
        }
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn: {
          if (expression.fn_kind() == FnKind::Exp && ast_arg_count(expression) != 0) {
            const Expression rebuilt =
                make_fn(FnKind::Exp, {fold_rational_constants(ast_arg_at(expression, 0))});
            if (auto value = rational_node_value(rebuilt))
              return rational((*value).numerator(), (*value).denominator());
            return rebuilt;
          }
          return expression;   // demais funções: intactas (conservador)
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate: return expression;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
    case NodeFamily::Evaluation:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
  }
  return expression;
}

/**
 * @details Avalia uma expressão composta só de somas, produtos, potências inteiras e e^0 como racional exato, recursivamente.
 * @param expression expressão a avaliar
 * @return valor racional; nullopt quando qualquer parte não é puramente racional.
 */
std::optional<Rational> rational_node_value(const Expression& expression) {
  if (auto value = expression.try_rational()) return value;
  if (expression.type() == identity_of(AlgebraicNodeType::Add) || expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    Rational accumulator{expression.type() == identity_of(AlgebraicNodeType::Add) ? 0 : 1};
    bool complete = true;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression argument = ast_arg_at(expression, ast_arg_i);
      const auto part = rational_node_value(argument);
      if (!part) { complete = false; break; }
      accumulator = expression.type() == identity_of(AlgebraicNodeType::Add)
                        ? rational_sum(accumulator, *part)
                        : rational_product(accumulator, *part);
    }
    if (complete) return accumulator;
    return std::nullopt;
  }
  if (expression.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expression) == 2) {
    const auto base = rational_node_value(ast_arg_at(expression, 0));
    const auto exponent = ast_arg_at(expression, 1).try_rational();
    if (base && exponent && exponent->denominator() == Integer{1})
      return num_detail::exact_power(*base, exponent->numerator().to_long_long());
    return std::nullopt;
  }
  if (expression.type() == identity_of(FunctionalNodeType::Fn) && expression.fn_kind() == FnKind::Exp) {
    const auto argument = rational_node_value(ast_arg_at(expression, 0));
    if (argument && argument->is_zero()) return Rational{1};   // e^0 = 1 — sempre válido
    return std::nullopt;
  }
  return std::nullopt;
}

// ===== EDO-010 — FAMÍLIAS-ALVO DO CATÁLOGO (CauchyEuler / Clairaut / Riccati / Autonomous) =====

// Mesma arquitetura do núcleo: família só com RESIDUO PROVADO por substituição na EDO original;
// toda outra saída é ausência tipada. Referências Mathematica no corpus evidence/ode_oracle/
// (casos CE*/CLA*/RIC*/AUT* + confirmacões do irmão em conf_cases.txt). Matriz documentada
// em docs/odo_familias.md.

/**
 * @details Monta o polinômio indicial F(r) = Σ a_k·(r)_k de uma equação de Cauchy-Euler, com fatores decrescentes r(r−1)…(r−k+1).
 * @param spec especificação com coeficientes
 * @param symbol_r símbolo da variável do polinômio indicial
 * @return polinômio indicial.
 */
Expression euler_indicial_from_coeffs(const std::vector<Expression>& coeffs,
                                      const Expression& symbol_r) {
  std::vector<Expression> terms;
  for (std::size_t k = 0; k < coeffs.size(); ++k) {
    Expression factor = coeffs[k];
    if (k >= 1) factor = make_mul({factor, symbol_r});                    // primeiro fator: r
    for (long long t = 1; t < static_cast<long long>(k); ++t)
      factor = make_mul({factor, symbol_r - rational(t, 1)});            // (r−t), t=1..k−1
    terms.push_back(factor);
  }
  return make_add(terms);
}

/**
 * @details Potência de envelope U^r na forma real em U ≠ 0: expoente racional inteiro usa U^r (polinômio/racional, sem ramo); expoente não-inteiro usa |U|^r (definido real nos dois lados de U=0).
 * @param base base U
 * @param exponent expoente r (racional ou expressão de raiz)
 * @return U^r ou |U|^r conforme o expoente.
 */
Expression euler_power_term(const Expression& base, const Expression& exponent) {
  if (const auto rat = exponent.try_rational(); rat && rat->is_integer())
    return make_pow(base, exponent);
  return make_pow(make_fn(FnKind::Abs, {base}), exponent);
}

Expression euler_log_abs(const Expression& base) {
  return make_fn(FnKind::Log, {make_fn(FnKind::Abs, {base})});
}

/**
 * @details Constrói a cadeia de uma raiz real ρ de multiplicidade m para Cauchy-Euler: U^ρ·(log|U|)^j para j < m.
 * @param root raiz real
 * @param multiplicity multiplicidade
 * @param base base U (x, ou α·x+β)
 * @return cadeia construída, em ordem.
 */
std::vector<Expression> push_euler_real_chain(const Expression& root,
                                              long long multiplicity, const Expression& base) {
  std::vector<Expression> basis;
  const Expression power_term = euler_power_term(base, root);
  const Expression log_base = euler_log_abs(base);
  for (long long j = 0; j < multiplicity; ++j)
    basis.push_back(j == 0 ? power_term : make_mul({power_term, pow(log_base, j)}));
  return basis;
}

/**
 * @details Constrói o par complexo α ± βi de multiplicidade m para Cauchy-Euler: x^α·cos(β ln x) e ·sin(β ln x), vezes (ln x)^j, omitindo o envelope quando α é zero.
 * @param real_part parte real α
 * @param imag_part parte imaginária β
 * @param multiplicity multiplicidade
 * @param base base U (x, ou α·x+β)
 * @return par construído, em ordem.
 */
std::vector<Expression> push_euler_pair_chain(const Expression& real_part,
                                              const Expression& imag_part, long long multiplicity,
                                              const Expression& base) {
  std::vector<Expression> basis;
  auto alpha_value = real_part.try_rational();
  const bool skip_envelope = alpha_value && alpha_value->is_zero();   // U⁰≡1: envelope omitido
  const Expression envelope =
      skip_envelope ? Expression() : euler_power_term(base, real_part);
  const Expression log_base = euler_log_abs(base);
  const Expression angle = scaled_variable(imag_part, log_base);       // β·ln|U|
  for (long long j = 0; j < multiplicity; ++j) {
    const Expression log_power = j == 0 ? Expression() : pow(log_base, j);
    for (FnKind kind : {FnKind::Cos, FnKind::Sin}) {
      Expression term = make_fn(kind, {angle});
      if (log_power) term = make_mul({log_power, term});
      if (envelope) term = make_mul({envelope, term});
      basis.push_back(term);
    }
  }
  return basis;
}

/**
 * @details Classifica as raízes completas do polinômio indicial em cadeias de Cauchy-Euler, consumindo pares conjugados provados e aceitando multiplicidade 1 por contagem quando o solve completo listou exatamente grau raízes distintas.
 * @param polynomial polinômio indicial
 * @param roots raízes devolvidas por solve completo
 * @param symbol_r símbolo da raiz
 * @param degree grau do polinômio
 * @param base base U
 * @return base construída; nullopt quando todas as raízes não são classificadas em cadeias completas.
 */
std::optional<std::vector<Expression>> euler_characteristic_basis(const Expression& polynomial,
                                                                  const SolutionSet& roots,
                                                                  const Expression& symbol_r,
                                                                  long long degree,
                                                                  const Expression& base) {
  std::vector<Expression> basis;
  std::vector<bool> consumed(roots.solutions.size(), false);
  for (std::size_t i = 0; i < roots.solutions.size(); ++i) {
    if (consumed[i]) continue;
    if (roots.solutions[i].size() != 1) return std::nullopt;
    const Expression root = roots.solutions[i][0].to;
    long long multiplicity = root_multiplicity(polynomial, symbol_r, root, degree + 1);
    /* [EDO-010/MULT] Fallback por CONTAGEM: quando a substituição não canonicaliza o resíduo
     * (medido em raízes COMPLEXAS com radical — (i√5/2)² exige dobra que o normalizador atual
     * não faz), aceitamos multiplicidade 1 SOMENTE se o solve() COMPLETE listou exatamente
     * `degree` raízes distintas — argumento cardinal do próprio contrato de completude da casa
     * (polinômio de grau n tem no máximo n raízes; n distintas listadas ⇒ todas simples). */
// REVIEW(defect)[likely]: fallback checks only count, not distinctness; duplicate roots (double root) get multiplicity 1 twice, publishing a dependent basis; expected distinct-root check.
    if (multiplicity == 0 &&
        static_cast<long long>(roots.solutions.size()) == degree)
      multiplicity = 1;
    if (multiplicity == 0) return std::nullopt;
    consumed[i] = true;
    if (!is_complex_number(root)) {
      const std::vector<Expression> chain = push_euler_real_chain(root, multiplicity, base);
      basis.insert(basis.end(), chain.begin(), chain.end());
      continue;
    }
    bool paired = false;
    for (std::size_t j = i + 1; j < roots.solutions.size(); ++j) {
      if (consumed[j]) continue;
      const Expression candidate = roots.solutions[j][0].to;
      const auto re_c = complex_real_part(candidate);
      const auto im_c = complex_imaginary_part(candidate);
      const auto re_r = complex_real_part(root);
      const auto im_r = complex_imaginary_part(root);
      const bool conjugates =
          is_complex_number(candidate) && re_c && re_r && im_c && im_r &&
          expr_equal(full_simplify(*re_c), full_simplify(*re_r)) &&
          residual_is_zero(full_simplify(*im_c + *im_r));
      if (conjugates) {
        consumed[j] = true;
        paired = true;
        const std::vector<Expression> chain = push_euler_pair_chain(*re_r, *im_r, multiplicity, base);
        basis.insert(basis.end(), chain.begin(), chain.end());
        break;
      }
    }
    if (!paired) return std::nullopt;
  }
  return basis;
}

// ===== Cauchy-Euler NÃO-homogênea com forcante POLINOMIAL =====
// Substituição U = e^t (t = ln|U|, U ≠ 0): U^k·D_x^k vira α^k·(D_t)_k
// (fatorial decrescente), logo o operador de Euler vira o operador de
// coeficientes constantes F(D_t) com F(r) = Σ b_k·(r)_k (indicial efetiva
// b_k = a_k·α^k). Um monômio forcante c_m·U^m vira c_m·e^{m·t} em t. Por
// coeficientes a determinar em t: se m tem multiplicidade s como raiz de F,
// a tentativa A·e^{m·t}·t^s dá F(D_t)·(tentativa) = A·F^{(s)}(m)·e^{m·t}
// (expansão de F em torno de m: só o termo D^s sobrevive a t^s), donde
// A = c_m / F^{(s)}(m). De volta a U: e^{m·t} = |U|^m (U^m se m inteiro)
// e t = log|U|. Forçantes fora de polinômios racionais (exp,
// trig, 1/x, expoente não-inteiro...) ficam FORA desta fatia: nullopt ⇒
// NotSupported no chamador; a publicação continua gateada pelo resíduo na
// EDO original (mesma disciplina da rota de coeficientes constantes).
std::optional<std::vector<Rational>> euler_indicial_dense_from_rats(
    const std::vector<Rational>& rats) {
  std::vector<Rational> poly;
  for (std::size_t k = 0; k < rats.size(); ++k) {
    const Rational& ak = rats[k];
    std::vector<Rational> falling{Rational{1}};   // (r)_k = r·(r−1)···(r−k+1)
    for (long long j = 0; j < static_cast<long long>(k); ++j) {
      std::vector<Rational> next(falling.size() + 1, Rational{0});
      for (std::size_t i = 0; i < falling.size(); ++i) {
        next[i] = canon_rat_add(next[i], canon_rat_mul(falling[i], canon_rat_neg(Rational{j, 1})));
        next[i + 1] = canon_rat_add(next[i + 1], falling[i]);
      }
      falling.swap(next);
    }
    if (poly.size() < falling.size()) poly.resize(falling.size(), Rational{0});
    for (std::size_t i = 0; i < falling.size(); ++i)
      poly[i] = canon_rat_add(poly[i], canon_rat_mul(ak, falling[i]));
  }
  return poly;
}

std::vector<Rational> euler_dense_derivative(std::vector<Rational> poly) {
  if (poly.size() <= 1) return std::vector<Rational>{Rational{0}};
  std::vector<Rational> out;
  for (std::size_t j = 1; j < poly.size(); ++j)
    out.push_back(canon_rat_mul(poly[j], Rational{static_cast<long long>(j), 1}));
  return out;
}

struct EulerBaseInfo {
  Expression base;          // U: variável, ou α·variable+β quando euler_base está setado
  Rational alpha{1};        // dU/dx
  Rational beta{0};
};

std::optional<EulerBaseInfo> parse_euler_base(const OdeSpec& spec, const Expression& variable) {
  EulerBaseInfo info;
  if (spec.euler_base.is_null()) {
    info.base = variable;
    info.alpha = Rational{1};
    info.beta = Rational{0};
    return info;
  }
  const auto coeffs = solver_detail::univariate_coeffs(full_simplify(spec.euler_base), variable,
                                                       Assumptions{}, 64);
  if (!coeffs || coeffs->size() != 2u) return std::nullopt;  // base deve ser afim de grau 1
  info.beta = (*coeffs)[0];
  info.alpha = (*coeffs)[1];
  if (info.alpha.is_zero()) return std::nullopt;
  info.base = spec.euler_base;
  return info;
}

/* Coeficientes efetivos em U: U^k·D_x^k = α^k·U^k·D_U^k, logo b_k = a_k·α^k. */
std::optional<std::vector<Rational>> euler_effective_coeffs(const OdeSpec& spec,
                                                            const EulerBaseInfo& base_info) {
  std::vector<Rational> rats;
  Rational alpha_pow{1};
  for (const Expression& coeff : spec.coeffs) {
    const auto ak = rational_coefficient(coeff);
    if (!ak) return std::nullopt;
    rats.push_back(canon_rat_mul(*ak, alpha_pow));
    alpha_pow = canon_rat_mul(alpha_pow, base_info.alpha);
  }
  return rats;
}

/* Forçante lida como polinômio em x → polinômio em U, com x = (U−β)/α,
 * por multiplicação iterada por (−β/α + U/α) em aritmética racional exata. */
std::vector<Rational> euler_forcing_in_base(const std::vector<Rational>& in_x,
                                            const EulerBaseInfo& base_info) {
  const auto inv_alpha = canon_rat_div(Rational{1}, base_info.alpha);
  if (!inv_alpha) return {};
  const auto shift = canon_rat_mul(canon_rat_neg(base_info.beta), *inv_alpha);
  std::vector<Rational> result;
  std::vector<Rational> current{Rational{1}};  // x^0, em U
  for (std::size_t m = 0; m < in_x.size(); ++m) {
    if (m >= result.size()) result.resize(m + 1, Rational{0});
    for (std::size_t j = 0; j < current.size() && j < result.size(); ++j)
      result[j] = canon_rat_add(result[j], canon_rat_mul(in_x[m], current[j]));
    if (m + 1 >= in_x.size()) break;
    std::vector<Rational> next(current.size() + 1, Rational{0});
    for (std::size_t j = 0; j < current.size(); ++j) {
      next[j] = canon_rat_add(next[j], canon_rat_mul(current[j], shift));
      next[j + 1] = canon_rat_add(next[j + 1], canon_rat_mul(current[j], *inv_alpha));
    }
    current.swap(next);
  }
  return result;
}

/**
 * @details Constrói a solução particular de uma EDO de Cauchy-Euler com forcante polinomial por coeficientes a determinar após U = e^t (t = ln|U|), com potência de log|U| na ressonância (m raiz da indicial efetiva).
 * @param spec especificação com coeficientes racionais a_k e forcante qx (polinômio em variable)
 * @param variable variável independente
 * @param base_info base U e α,β; particular sai em U (U^m · log|U|^s)
 * @return solução particular em U; nullopt quando qx não é polinômio racional em variable (grau ≤ 64) ou a aritmética não fecha.
 */
std::optional<Expression> euler_polynomial_particular(const OdeSpec& spec,
                                                      const Expression& variable,
                                                      const EulerBaseInfo& base_info) {
  if (spec.qx.is_null()) return std::nullopt;
  const auto forcing_x = solver_detail::univariate_coeffs(spec.qx, variable, Assumptions{}, 64);
  if (!forcing_x) return std::nullopt;   // fora de polinômios: recusa nomeada no chamador
  const auto effective = euler_effective_coeffs(spec, base_info);
  if (!effective) return std::nullopt;
  const auto indicial = euler_indicial_dense_from_rats(*effective);
  if (!indicial) return std::nullopt;
  const std::vector<Rational> forcing = euler_forcing_in_base(*forcing_x, base_info);
  const Expression log_base = euler_log_abs(base_info.base);
  std::vector<Expression> terms;
  for (std::size_t m = 0; m < forcing.size(); ++m) {
    const Rational& cm = forcing[m];
    if (cm.is_zero()) continue;
    std::vector<Rational> current = *indicial;
    Rational deriv_value{0};
    long long log_power = 0;
    bool found = false;
    for (long long s = 0; s <= spec.order; ++s) {   // F^{(ordem)} é constante ≠ 0 (líder ≠ 0)
      const Rational value = densepoly::horner(current, Rational{static_cast<long long>(m), 1});
      if (!value.is_zero()) { deriv_value = value; log_power = s; found = true; break; }
      current = euler_dense_derivative(current);
    }
    if (!found) return std::nullopt;
    const auto coefficient = canon_rat_div(cm, deriv_value);
    if (!coefficient) return std::nullopt;
    Expression term = m == 0 ? number(1) : make_pow(base_info.base, number(static_cast<long long>(m)));
    if (log_power > 0) term = mul({term, pow(log_base, log_power)});
    if (!coefficient->is_one()) term = make_mul({canon_rat_expr(*coefficient), term});
    terms.push_back(term);
  }
  if (terms.empty()) return number(0);
  if (terms.size() == 1) return terms.front();
  return make_add(terms);
}

/* Remove Abs(v) → v recursivamente (prova de resíduo de segunda camada,
 * só para envelopes |U|^r com r não-inteiro: d/dx |U|^r via sign(U) não
 * fecha na segunda derivada genérica, mas U^k·D_x^k atua em |U|^r e em U^r
 * pelo MESMO fatorial decrescente (U·D_x |U|^r = α·r·|U|^r, pois
 * sign(U)/|U| = 1/U) — a forma sem Abs é o representante do cálculo em
 * U>0 e o cálculo em |U| é o mesmo com |U| no lugar de U). */
Expression euler_strip_abs(const Expression& expression) {
  if (expression.is_null()) return expression;
  if (expression.type() == identity_of(FunctionalNodeType::Fn) &&
      expression.fn_kind() == FnKind::Abs && ast_arg_count(expression) == 1u)
    return euler_strip_abs(ast_arg_at(expression, 0));
  if (ast_arg_count(expression) == 0) return expression;
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    Expression child = euler_strip_abs(ast_arg_at(expression, i));
    changed = changed || !expr_equal(child, ast_arg_at(expression, i));
    children.push_back(child);
  }
  if (!changed) return expression;
  const NodePtr rebuilt = rebuild_node(expression, children, "euler_strip_abs");
  return Expression(rebuilt);
}

bool euler_residual_proven(const OdeSpec& spec, const Expression& base,
                           const Expression& family, const Expression& variable,
                           bool homogeneous) {
  auto try_prove = [&](const Expression& candidate) {
    std::vector<Expression> residual_terms;
    for (std::size_t k = 0; k < spec.coeffs.size(); ++k) {
      const Expression derivative =
          nth_derivative(candidate, variable, static_cast<long long>(k));
      if (derivative.is_null()) return false;  // |U|^r: derivada genérica ausente
      residual_terms.push_back(make_mul({spec.coeffs[k],
          make_mul({pow(base, static_cast<long long>(k)), derivative})}));
    }
    if (!homogeneous) residual_terms.push_back(make_mul({number(-1), spec.qx}));
    return residual_is_zero(make_add(residual_terms));
  };
  if (try_prove(family)) return true;
  const Expression stripped = euler_strip_abs(family);
  return !expr_equal(stripped, family) && try_prove(stripped);
}

/**
 * @details Resolve uma equação de Cauchy-Euler Σ a_k·U^k·y^(k) = q(x) (U=x, ou U=α·x+β deslocada), com q polinomial (ou homogênea), pela equação indicial efetiva mais particular por coeficientes a determinar após U = e^t (t = ln|U|), publicando somente com o resíduo provado.
 * @param spec especificação com coeficientes racionais a_k e forcante qx (nulo ou polinomial em variable)
 * @param variable variável independente
 * @return família verificada com domínio U ≠ 0 (nonzero(U)); NotSupported para forcante não polinomial ou ausência nomeada caso contrário.
 */
SymbolicOdeResult solve_cauchy_euler(const OdeSpec& spec, const Expression& variable) {
  SymbolicOdeResult result;
  // Reuso do validador dos coeficientes racionais do núcleo (líder ≠ 0, grau consistente).
  const FailureKind input_failure = constant_coeffs_input_failure(spec);
  if (input_failure != FailureKind::None) { result.failure = input_failure; return result; }
  const auto base_info_opt = parse_euler_base(spec, variable);
  if (!base_info_opt) {
    result.failure = FailureKind::InvalidArgument;  // euler_base não-afim / α=0
    return result;
  }
  const EulerBaseInfo& base_info = *base_info_opt;
  const auto effective = euler_effective_coeffs(spec, base_info);
  if (!effective) { result.failure = FailureKind::InvalidArgument; return result; }
  const bool homogeneous = spec.qx.is_null() ||
      (spec.qx.try_rational().has_value() && spec.qx.try_rational()->is_zero());
  Expression particular;
  if (!homogeneous) {
    const auto built = euler_polynomial_particular(spec, variable, base_info);
    if (!built) {
      result.failure = FailureKind::NotSupported;   // forcante fora da fatia polinomial
      return result;
    }
    particular = *built;
    if (const auto zero = particular.try_rational(); zero && zero->is_zero())
      particular = Expression();   // forcante nulo-de-fato: homogênea, sem termo particular
  }
  std::vector<Expression> effective_exprs;
  for (const Rational& b : *effective) effective_exprs.push_back(canon_rat_expr(b));
  const Expression symbol_r = symbol("r");
  const Expression indicial = euler_indicial_from_coeffs(effective_exprs, symbol_r);
  const CharacteristicRoots resolved = resolve_characteristic_roots(indicial, symbol_r);
  if (!resolved.ok()) {
    result.failure = resolved.roots.failure != FailureKind::None ? resolved.roots.failure
                                                                 : FailureKind::NotSupported;
    return result;
  }
  const auto basis = euler_characteristic_basis(indicial, resolved.roots, symbol_r, spec.order,
                                                base_info.base);
  if (!basis || basis->size() != spec.coeffs.size() - 1u) {
    result.failure = FailureKind::ResourceLimit;   // estrutura de raízes não provada
    return result;
  }
  const ConstantFamily assembled = assemble_constant_family(spec, *basis);
  result.constants.insert(result.constants.end(), assembled.names.begin(), assembled.names.end());
  result.family = assembled.family;
  if (!particular.is_null()) result.family = make_add({result.family, particular});
  // Prova final: Σ a_k·U^k·D^k(família) − qx tem de canonicalizar em zero
  // (qx ausente/nulo-de-fato: o termo é omitido, como na rota homogênea).
  if (!euler_residual_proven(spec, base_info.base, result.family, variable, homogeneous)) {
    result.family = Expression();
    result.constants.clear();   // família não publicada: constantes não viajam
    result.failure = FailureKind::ResourceLimit;
    return result;
  }
  result.conditions = Assumptions{}.with(detail::nonzero_canonical(base_info.base));  // U≠0: ramo de log|U|/pow
  result.residual_verified = true;
  result.origin = ProofOrigin::VerificationBySubstitution;   // [SPRINT-2/F1] resíduo exato substituído na regra fecha VerificationBySubstitution
  result.status = SolveStatus::Generic;
  return result;
}

/**
 * @details Resolve uma equação de Clairaut y = x·p + f(p) publicando a família geral y = C·x + f(C), cuja prova de resíduo fecha estruturalmente para qualquer f.
 * @param spec especificação com f(p) em fx
 * @param variable variável independente
 * @return família geral verificada; InvalidArgument quando f está ausente ou ResourceLimit quando a prova não fecha.
 */
SymbolicOdeResult solve_clairaut(const OdeSpec& spec, const Expression& variable) {
  SymbolicOdeResult result;
  if (spec.fx.is_null()) { result.failure = FailureKind::InvalidArgument; return result; }
  const Expression slope_symbol = symbol("p");
  auto constants = fresh_constants({spec.fx}, 1);
  const Expression c = constants[0].second;
  result.family = make_add({make_mul({c, variable}), substitute(spec.fx, {{slope_symbol, c}})});
  result.constants.push_back(constants[0].first);
  const Expression slope = differentiate(result.family, variable);
  const Expression residual = make_add({result.family,
      make_mul({number(-1), make_mul({variable, slope})}),
      make_mul({number(-1), substitute(spec.fx, {{slope_symbol, slope}})})});
  if (!residual_is_zero(residual)) {
    result.family = Expression();
    result.constants.clear();   // família não publicada: constantes não viajam
    result.failure = FailureKind::ResourceLimit;
    return result;
  }
  result.status = SolveStatus::Generic;
  result.residual_verified = true;
  result.origin = ProofOrigin::VerificationBySubstitution;   // [SPRINT-2/F1] resíduo exato substituído na regra fecha VerificationBySubstitution
  return result;
}

/**
 * @details Resolve uma equação de Riccati y' = q₀ + q₁·y + q₂·y² auditando uma solução particular dada, reduzindo por z = y − yp e w = 1/z para a rota linear, com delegações para casos degenerados linear e separável.
 * @param spec especificação com q₀, q₁, q₂ e solução particular
 * @param variable variável independente
 * @return família verificada somente com particular provado e resíduo final; NotSupported sem particular ou ResourceLimit quando a prova não fecha.
 */
SymbolicOdeResult solve_riccati(const OdeSpec& spec, const Expression& variable) {
  SymbolicOdeResult result;
  if (spec.coeffs.size() != 3u) { result.failure = FailureKind::InvalidArgument; return result; }
  const Expression& q0 = spec.coeffs[0];
  const Expression& q1 = spec.coeffs[1];
  const Expression& q2 = spec.coeffs[2];

  // --- DEGENERADAS (append-only): delegação para rotas JÁ publicadas ---------------------------------
  // Coeficiente quadrático anula: y' = q0 + q1·y É primeira-ordem-linear. A spec do dono (R3)
  // pede preferir a rota Linear — classificação múltipla é legal e a prova não se repete.
  if (residual_is_zero(q2)) {
    OdeSpec reduced;
    reduced.variable = spec.variable;
    reduced.unknown = spec.unknown;
    reduced.kind = OdeClass::FirstOrderLinear;
    const Expression px_raw = make_mul({number(-1), q1});
    const Expression px_clean = full_simplify(px_raw);
    reduced.px = px_clean.is_null() ? px_raw : px_clean;
    const Expression qx_clean = full_simplify(q0);
    reduced.qx = qx_clean.is_null() ? q0 : qx_clean;
    return solve_first_order_linear(reduced, variable);
  }
  // Coeficiente linear anula (q2 ≠ 0) SEM particular declarada: y' = q0 + q2·y² É SEPARÁVEL —
  // o caso-resolvível extra natural de Riccati sem yp (família PSY07 y'=a+b·y²). Precedência
  // deliberada: quando há HINT particular declarado (verificado ou não), a rota canônica da própria
  // Riccati mantém precedência — a delegação só antecede a RECUSA genérica, nunca uma redução já
  // provável (medido: RIC03 {-1,0,2/x²} com yp=x precisa cair no caminho clássico).
  if (spec.particular.is_null() && residual_is_zero(q1)) {
    const Expression dep = spec.unknown ? spec.unknown : symbol("y");
    OdeSpec separated;
    separated.variable = spec.variable;
    separated.unknown = dep;
    separated.kind = OdeClass::Separable;
    separated.fx = number(1);
    const Expression gy_raw = make_add({q0, make_mul({q2, make_mul({dep, dep})})});
    const Expression gy_clean = full_simplify(gy_raw);
    separated.gy = gy_clean.is_null() ? gy_raw : gy_clean;
    return solve_separable(separated, variable);
  }

  if (spec.particular.is_null()) {
    result.failure = FailureKind::NotSupported;   // Riccati genérico vai a Bessel/Airy: fora da classe
    return result;
  }
  const Expression& yp = spec.particular;
  auto riccati_residual_of = [&](const Expression& candidate) {
    return make_add({differentiate(candidate, variable),
                     make_mul({number(-1),
                               make_add({q0,
                                         make_add({make_mul({q1, candidate}),
                                                   make_mul({q2, make_mul({candidate, candidate})})})})})});
  };
  if (!residual_is_zero(riccati_residual_of(yp))) {
    result.failure = FailureKind::ResourceLimit;   // "yp não provei": ausência honesta
    return result;
  }
  OdeSpec reduced;
  reduced.variable = spec.variable;
  reduced.kind = OdeClass::FirstOrderLinear;
  /* Componentes CANONIZADOS antes de entregar ao núcleo: px/qx crus saíam com spelling não-aplacado
   * (add(0,...), mul(-1,1)) e o oráculo de primitivas recusava o que era polinômio óbvio (medido:
   * EXTRAX1 px=add(−2x,2·(1·x)) devolvia NotSupported). full_simplify é identidade PROVADA pela
   * casa; nulo ⇒ volta a forma crua (nunca inventar árvore). */
  const Expression px_raw = make_add({q1, make_mul({number(2), make_mul({q2, yp})})});
  const Expression qx_raw = make_mul({number(-1), q2});
  const Expression px_clean = full_simplify(px_raw);
  const Expression qx_clean = full_simplify(qx_raw);
  reduced.px = px_clean.is_null() ? px_raw : px_clean;
  reduced.qx = qx_clean.is_null() ? qx_raw : qx_clean;
  const SymbolicOdeResult w_result = solve_first_order_linear(reduced, variable);
  if (w_result.failure != FailureKind::None || w_result.family.is_null()) {
    result.failure = w_result.failure != FailureKind::None ? w_result.failure
                                                           : FailureKind::NotSupported;
    return result;
  }
  result.family = make_add({yp, number(1) / w_result.family});
  result.constants = w_result.constants;
  if (!residual_is_zero(riccati_residual_of(result.family))) {
    result.family = Expression();
    result.constants.clear();   // família não publicada: constantes não viajam
    result.failure = FailureKind::ResourceLimit;   // apresentação aninhada que não canonicaliza
    return result;
  }
  result.conditions = w_result.conditions;
  /* Apresentação CANÔNICA com prova própria: limpa spellings como e^{−0}·(C−x) herdados da redução
   * (medido em EXTRAX1). Só entra se o residuo provar zero de novo na forma nova. */
  const Expression simplified = full_simplify(result.family);
  if (!simplified.is_null() && !expr_equal(simplified, result.family) &&
      residual_is_zero(riccati_residual_of(simplified)))
    result.family = simplified;
  /* Dobra e^0=1 / produtos r colapsados (mesma dobra exata da fase IVP, reutilizada): medido em
   * EXTRAX1, e^{−∫0} sobrevivia dentro do pow negativo. Gate: residuo de novo ZERO. */
  const Expression folded = fold_rational_constants(result.family);
  if (!expr_equal(folded, result.family) && residual_is_zero(riccati_residual_of(folded)))
    result.family = folded;
  result.residual_verified = true;
  result.origin = ProofOrigin::VerificationBySubstitution;   // [SPRINT-2/F1] resíduo exato substituído na regra fecha VerificationBySubstitution
  result.status = SolveStatus::Generic;
  return result;
}

/**
 * @details Resolve uma EDO autônoma y' = g(y) roteando para a classe separável com fator-x unitário, sem matemática nova além das primitivas do núcleo.
 * @param spec especificação com g(y)
 * @param variable variável independente
 * @return resultado da rota separável; InvalidArgument quando g está ausente.
 */
SymbolicOdeResult solve_autonomous(const OdeSpec& spec, const Expression& variable) {
  SymbolicOdeResult result;
  if (spec.gy.is_null()) { result.failure = FailureKind::InvalidArgument; return result; }
  OdeSpec separated;
  separated.variable = spec.variable;
  separated.unknown = spec.unknown;
  separated.kind = OdeClass::Separable;
  separated.fx = number(1);
  separated.gy = spec.gy;
  return solve_separable(separated, variable);
}

/**
 * @details Detecta automaticamente a classe de uma especificação não especificada, reconhecendo apenas a forma inequívoca de lado direito puro em x.
 * @param spec especificação a detectar
 * @return DirectIntegrate somente quando fx está presente e todos os demais campos estão vazios; Unspecified caso contrário.
 */
OdeClass detect_class(const OdeSpec& spec) {
  if (!spec.fx.is_null() && spec.gy.is_null() && spec.px.is_null() && spec.qx.is_null() &&
      spec.coeffs.empty())
    return OdeClass::DirectIntegrate;
  return OdeClass::Unspecified;
}

// ===== quântico-1d (ITEM 1) — COEFICIENTE PARAMÉTRICO SIMBÓLICO na rota de coeficientes =====
// y''+c·y=0 homogênea de segunda ordem com c SIMBÓLICO constante em x (parâmetro livre: k²,
// sin(k), 2k+1, qV−E...). Raízes da característica r²=−c em FORMA PARAMÉTRICA:
//   c = m²·u²   →  C₁·cos(m·u·x) + C₂·sin(m·u·x)     (condição nonzero(u))
//   c = −m²·u²  →  C₁·e^{m·u·x} + C₂·e^{−m·u·x}      (condição nonzero(u))
//   caso geral  →  C₁·cos(√c·x) + C₂·sin(√c·x)       (condição nonzero(c))
// Cada proposta só publica se o RESÍDUO da equação ORIGINAL prova zero (mesmo portão da classe
// raiz); recusa permanece tipada. A independência das duas soluções exige u≠0 / c≠0 — condição
// append-only via Assumptions (medido: k=0 colapsaria a base para um único membro).
// Numeric/Extended fica FORA desta rota por construção (ilhas aproximadas não são parâmetros
// simbólicos livres; a characterization pin de tests/numeric_injection_test.cpp permanece verde).

/**
 * @details Coleta recursivamente os fatores de um produto por achatamento associativo.
 * @param node nó a achatar
 * @return lista de fatores achatados, em ordem.
 */
std::vector<Expression> collect_mul_factors(const Expression& node) {
  if (node.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
      const std::vector<Expression> flattened = collect_mul_factors(ast_arg_at(node, ast_arg_i));
      factors.insert(factors.end(), flattened.begin(), flattened.end());
    }
    return factors;
  }
  return {node};
}

/**
 * @details Indica se uma árvore contém ilhas do mundo aproximado estendido (nós Numeric ou Extended).
 * @param node árvore a inspecionar
 * @return true somente quando há nó Numeric ou Extended em qualquer profundidade.
 */
bool contains_approximated_node(const Expression& node) {
  if (!node) return false;
  if (node.type() == identity_of(NumericNodeType::Approximate) || node.type() == identity_of(NumericNodeType::Extended)) return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression argument = ast_arg_at(node, ast_arg_i);
    if (contains_approximated_node(argument)) return true;
  }
  return false;
}

// Leitura ESTRUTURAL de quadrado simbólico: P = g·u² com g racional e u symbolizado, livre de x
// e de ilhas aproximadas. Qualquer outro fator ⇒ leitura negativa honesta (o caso-geral √P segue).
struct SymbolicSquareReadout {
  bool ok = false;
  Rational coefficient{1};
  Expression base;
};

/**
 * @details Lê um coeficiente monizado simbólico como quadrado u² vezes um fator racional, exigindo que u contenha símbolo, seja constante na variável independente e não contenha ilhas aproximadas.
 * @param monic_coefficient coeficiente monizado a ler
 * @param variable variável independente
 * @return leitura com base e fator racional quando a forma quadrada fecha; ok falso caso contrário.
 */
SymbolicSquareReadout read_symbolic_pow_square(const Expression& monic_coefficient,
                                           const Expression& variable) {
  SymbolicSquareReadout out;
  const std::vector<Expression> factors = collect_mul_factors(monic_coefficient);
  bool has_squared = false;
  Rational coefficient{1};
  for (const Expression& factor : factors) {
    if (auto value = factor.try_rational()) {
      coefficient = canon_rat_mul(coefficient, *value);
      continue;
    }
    if (!has_squared && factor.type() == identity_of(AlgebraicNodeType::Pow)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && *exponent == Rational(2, 1)) {
        has_squared = true;
        out.base = ast_arg_at(factor, 0);
        continue;
      }
    }
    return out;   // fator não-racional além de u²: fora desta leitura
  }
  if (!has_squared || contains_approximated_node(out.base)) return out;
  // u precisa conter ao menos um símbolo (pureza paramétrica) e ser CONSTANTE em x — a mesma
  // justificativa por derivação usada na detecção Cauchy-Euler da borda: derivada identicamente
  // nula ⇔ função constante no domínio conectado.
  struct Scanner {
    static bool run(const Expression& node) {
      if (!node) return false;
      if (node.try_symbol_identity()) return true;
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
        const Expression argument = ast_arg_at(node, ast_arg_i);
        if (run(argument)) return true;
      }
      return false;
    }
  };
  const bool has_symbol = Scanner::run(out.base);
  if (!has_symbol) return out;
  if (!residual_is_zero(differentiate(out.base, variable))) return out;
  out.coefficient = coefficient;
  out.ok = true;
  return out;
}

/**
 * @details Dobra potências de mesma base estrutural b^p·b^q em b^(p+q) dentro de produtos, como candidato extra de prova nas rotas paramétricas.
 * @param node árvore a dobrar
 * @return árvore com potências de mesma base combinadas.
 */
Expression fold_same_base_powers(const Expression& node) {
  if (node.is_null()) return node;
  switch (node.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(node.type().subtype)) {
        case AlgebraicNodeType::Add: {
          std::vector<Expression> arguments;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
            const Expression argument = ast_arg_at(node, ast_arg_i);
            arguments.push_back(fold_same_base_powers(argument));
          }
          return rebuild(identity_of(AlgebraicNodeType::Add), arguments);
        }
        case AlgebraicNodeType::Mul: {
          const std::vector<Expression> factors = collect_mul_factors(node);
          Rational coefficient{1};
          ExponentMap powers;                       // chave {base}: expoente acumulado
          std::vector<Expression> others;
          for (const Expression& factor : factors) {
            if (auto value = factor.try_rational()) {
              coefficient = canon_rat_mul(coefficient, *value);
              continue;
            }
            if (factor.type() == identity_of(AlgebraicNodeType::Pow)) {
              const auto exponent = ast_arg_at(factor, 1).try_rational();
              if (exponent) {
                const std::vector<Expression> key{ast_arg_at(factor, 0)};
                powers[key] = rational_sum(powers.count(key) ? powers[key] : Rational{0}, *exponent);
                powers = prune_zero_exponents(powers);
                continue;
              }
            }
            others.push_back(factor);
          }
          std::vector<Expression> terms;
          if (coefficient.is_zero()) {
            if (!others.empty()) return number(0);
            return rational((Rational{0}).numerator(), (Rational{0}).denominator());
          }
          if (!(coefficient.is_one() && others.size() == 1 && powers.empty()))
            terms.push_back(rational((coefficient).numerator(), (coefficient).denominator()));
          for (const auto& entry : powers)
            terms.push_back(make_pow(entry.first.front(), rational((entry.second).numerator(), (entry.second).denominator())));
          terms.insert(terms.end(), others.begin(), others.end());
          if (terms.empty()) return number(1);
          if (terms.size() == 1) return terms[0];
          return make_mul(terms);
        }
        case AlgebraicNodeType::Pow:
          return rebuild(identity_of(AlgebraicNodeType::Pow),
                         {fold_same_base_powers(ast_arg_at(node, 0)),
                          fold_same_base_powers(ast_arg_at(node, 1))});
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(node.type().subtype)) {
        case FunctionalNodeType::Fn: {
          if (node.fn_kind() == FnKind::None) return node;   // custom: identidade intocada (conservador)
          std::vector<Expression> arguments;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
            const Expression argument = ast_arg_at(node, ast_arg_i);
            arguments.push_back(fold_same_base_powers(argument));
          }
          return make_fn(node.fn_kind(), arguments);
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(node.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate: return node;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
    case NodeFamily::Evaluation:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
  }
  return node;  // demais tipos: intactos (nunca retornar valor indeterminado)
}

/**
 * @details Prova o resíduo da rota paramétrica primeiro pelo portão padrão de coeficientes constantes e, como segunda chance, com potências de mesma base dobradas.
 * @param spec especificação com coeficientes
 * @param family família a provar
 * @param variable variável independente
 * @return true somente quando alguma forma prova o resíduo.
 */
bool parametric_residual_proven(const OdeSpec& spec, const Expression& family,
                                const Expression& variable) {
  if (constant_coeffs_residual_proven(spec, family, variable)) return true;
  return constant_coeffs_residual_proven(spec, fold_same_base_powers(family), variable);
}

/**
 * @details Resolve uma EDO homogênea de segunda ordem y'' + c·y = 0 com c simbólico constante em x, publicando base trigonométrica ou exponencial conforme c seja quadrado simbólico positivo, quadrado simbólico negativo ou caso geral √c, somente sob prova de resíduo.
 * @param spec especificação de segunda ordem homogênea
 * @param variable variável independente
 * @return família verificada com condição nonzero do parâmetro; ausência nomeada quando nenhuma forma prova o resíduo.
 */
SymbolicOdeResult solve_parametric_coefficients(const OdeSpec& spec, const Expression& variable) {
  SymbolicOdeResult result;
  if (spec.coeffs.size() != 3u || !spec.qx.is_null()) {
    result.failure = FailureKind::NotSupported;   // fatia HOMOGÊNEA de segunda ordem
    return result;
  }
  const auto leading = rational_coefficient(spec.coeffs[2]);
  const auto middle = rational_coefficient(spec.coeffs[1]);
  if (!leading || leading->is_zero() || !middle || !middle->is_zero()) {
    result.failure = FailureKind::InvalidArgument;   // entrada fora do domínio da classe
    return result;
  }
  const Expression& free_coefficient = spec.coeffs[0];
  if (contains_approximated_node(free_coefficient)) {
    result.failure = FailureKind::NotSupported;   // mundo aproximado fora da rota paramétrica
    return result;
  }
  // Constância em x PROVADA por derivação (derivada identicamente nula ⇔ constante no domínio).
  if (!residual_is_zero(differentiate(free_coefficient, variable))) {
    result.failure = FailureKind::InvalidArgument;   // coeficiente depende de x: não é parâmetro
    return result;
  }
  /* Candidatos de spelling do coeficiente MONIZADO c/a: líder unitário usa c direto (a divisão
   * por 1 sobreviveria como pow(1,-1) não-colapsado — ruído sintático, medido); nos demais casos
   * o cru e o simplificado (full_simplify é identidade PROVADA pela casa; ambas descrevem o mesmo
   * objeto-matemático e a publicação continua auditada pelo resíduo contra os coeficientes
   * ORIGINAIS). */
  std::vector<Expression> spellings;
  const auto add_spelling = [&](const Expression& candidate) {
    for (const Expression& seen : spellings)
      if (expr_equal(seen, candidate)) return;
    spellings.push_back(candidate);
  };
  if (*leading == Rational{1}) add_spelling(free_coefficient);
  else add_spelling(make_mul({free_coefficient, make_pow(spec.coeffs[2], number(-1))}));
  const Expression simplified = full_simplify(spellings.front());
  if (!simplified.is_null()) add_spelling(simplified);
  /* ORDEM DAS REGRAS: primeiro quadrado simbólico em TODOS os spellings (formas limpas), só depois
   * o caso-geral √c — inverter publicava o radical aninhado mesmo havendo quadrado perfeito
   * à vista (medido em y''+k²y com líder unitário). */
  for (const Expression& monic : spellings) {
    // Regra 1/2 — quadrado simbólico: c = g·u². g>0 quadrado PERFECTO em Q ⇒ base trig
    // cos/sin(m·u·x); g<0 ⇒ exponencial e^{±m·u·x}. m=√|g| exato (aritmética Integer, sem palpite).
    const SymbolicSquareReadout square = read_symbolic_pow_square(monic, variable);
    if (square.ok) {
      const auto root = detail::exact_sqrt(square.coefficient.is_negative()
                                               ? canon_rat_neg(square.coefficient)
                                               : square.coefficient);
      if (root && !root->is_zero()) {
        const bool negative = square.coefficient.is_negative();
        const Expression scale = *root == Rational{1}
                                     ? square.base
                                     : make_mul({rational((*root).numerator(), (*root).denominator()), square.base});
        const Expression angle = scaled_variable(scale, variable);
        std::vector<Expression> basis;
        if (!negative) {
          basis.push_back(make_fn(FnKind::Cos, {angle}));
          basis.push_back(make_fn(FnKind::Sin, {angle}));
        } else {
          basis.push_back(exp(angle));
          basis.push_back(exp(make_mul({number(-1), angle})));
        }
        const ConstantFamily assembled = assemble_constant_family(spec, basis);
        SymbolicOdeResult candidate;
        candidate.family = assembled.family;
        // Independência da base exige u≠0 (Wronskiano ∝ u / ∓2u): condição append-only.
        candidate.conditions = Assumptions{}.with(detail::nonzero_canonical(square.base));
        if (parametric_residual_proven(spec, candidate.family, variable)) {
          candidate.constants = assembled.names;
          candidate.residual_verified = true;
          candidate.origin = ProofOrigin::VerificationBySubstitution;   // [SPRINT-2/F1] resíduo exato substituído na regra fecha VerificationBySubstitution
          candidate.status = SolveStatus::Generic;   // mesma completude conservadora da classe raiz
          return candidate;
        }
        // sem prova: nada publicado — candidate é local descartado, segue a cadeia.
      }
    }
  }
  for (const Expression& monic : spellings) {
    // Regra 3 — caso geral paramétrico: w=√c (radicando é o próprio coeficiente monizado:
    // y=cos(w·x) ⇒ y''=−w²·y). Vale algébricamente para TODO c≠0 (ramo complexo incluído: a
    // identidade é formal na casa). Independência exige c≠0 ⇒ nonzero(c) append-only.
    const Expression radical_root = make_pow(monic, rational(1, 2));
    const Expression angle = scaled_variable(radical_root, variable);
    std::vector<Expression> basis{make_fn(FnKind::Cos, {angle}),
                                  make_fn(FnKind::Sin, {angle})};
    const ConstantFamily assembled = assemble_constant_family(spec, basis);
    SymbolicOdeResult candidate;
    candidate.family = assembled.family;
    candidate.conditions = Assumptions{}.with(detail::nonzero_canonical(monic));
    if (parametric_residual_proven(spec, candidate.family, variable)) {
      candidate.constants = assembled.names;
      candidate.residual_verified = true;
      candidate.origin = ProofOrigin::VerificationBySubstitution;   // [SPRINT-2/F1] resíduo exato substituído na regra fecha VerificationBySubstitution
      candidate.status = SolveStatus::Generic;
      return candidate;
    }
  }
  result.failure = FailureKind::ResourceLimit;   // nenhuma forma provada — ausência tipada
  return result;
}

// ===== quântico-1d (ITEM 2b) — HERMITE/AUTOVALOR DO OSCILADOR QUÂNTICO 1D =====================
// ψ''+(2E−x²)ψ=0 com E=n+½ tem solução Hₙ(x)·e^(−x²/2). Detecção da forma: o coeficiente
// monizado de y tem de ser IDENTICAMENTE (2n+1)−x² (a igualdade é PROVADA por canonicalização
// da diferença a zero — não basta casamento pontual). A família publicada é UM membro da
// subfamília quantizada (autovalor de nível n), via RECORTÊNCIA DE HERMITE em aritmética exacta:
//   H₀=1, H₁=2x, H_{k+1}=2x·H_k − 2k·H_{k−1}.
// A segunda solução linearmente independente NÃO é polinomial (série não-elementar): sua ausência
// é honesta — a classe hermite-eigenfunction rotula que o objeto publicado é o autoestados,
// nunca o espaço-solução completo. Fora da forma (E fora de ℤ+½ ou n acima do teto):
// recusa nomeada, jamais publicação semblante.
constexpr long long HERMITE_EIGEN_N_MAX = 64;   // teto determinístico do grau publicado

/**
 * @details Calcula o polinômio de Hermite H_n pela recorrência H_{k+1} = 2x·H_k − 2k·H_{k−1} em aritmética exata e o expande para apresentação canônica.
 * @param order grau n do polinômio; zero devolve 1
 * @param variable variável do polinômio
 * @return polinômio de Hermite expandido.
 */
Expression hermite_polynomial(long long order, const Expression& variable) {
  Expression result;
  if (order <= 0) result = number(1);                // H₀ = 1
  else {
    Expression previous = number(1);                        // H₀
    Expression current = make_mul({number(2), variable});   // H₁ = 2x
    for (long long k = 1; k < order; ++k) {
      // H_{k+1} = 2x·H_k − 2k·H_{k−1}: coeficientes INTEIROS exatos (Integer da casa).
      const Expression next = make_add({make_mul({number(2), variable, current}),
                                        make_mul({number(-2 * k), previous})});
      previous = current;
      current = next;
    }
    result = current;
  }
  /* Apresentação CANÔNICA sob prova própria: a recorrência monta árvores aninhadas (H₃ saía
   * add(mul(2,x,...),...) não-aplacado); expand é distributividade pura do anel e o portão final
   * continua sendo o resíduo zero contra a equação ORIGINAL — apresentação nunca publica sozinha. */
  const Expression expanded = expand(result);
  return expanded.is_null() ? result : expanded;
}

/**
 * @details Publica o membro autovalorado de Hermite H_n(x)·e^(−x²/2) para y'' + ((2n+1) − x²)·y = 0, provando a forma monizada identicamente e o resíduo, como subfamília quantizada rotulada pela classe.
 * @param spec especificação de segunda ordem homogênea
 * @param variable variável independente
 * @return membro autovalorado verificado; NotSupported para forma fora da classe Hermite ou ordem acima do teto.
 */
SymbolicOdeResult solve_hermite_eigenfunction(const OdeSpec& spec, const Expression& variable) {
  SymbolicOdeResult result;
  if (spec.coeffs.size() != 3u || !spec.qx.is_null()) {
    result.failure = FailureKind::NotSupported;   // fatia HOMOGÊNEA de segunda ordem
    return result;
  }
  if (spec.order != 2) {
    result.failure = FailureKind::InvalidArgument;   // 3 coeffs (y, y', y'') são de segunda ordem
    return result;
  }
  const auto leading = rational_coefficient(spec.coeffs[2]);
  const auto middle = rational_coefficient(spec.coeffs[1]);
  if (!leading || leading->is_zero() || !middle || !middle->is_zero()) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  const Expression direct =
      *leading == Rational{1}
          ? spec.coeffs[0]
          : make_mul({spec.coeffs[0], make_pow(spec.coeffs[2], number(-1))});
  std::vector<Expression> spellings{direct};
  const Expression simplified = full_simplify(direct);
  if (!simplified.is_null() && !expr_equal(simplified, direct)) spellings.push_back(simplified);
  for (const Expression& monic : spellings) {
    // Extrai o termo constante avaliando em x=0 (ponto neutro; só PROPOSTA — a identidade é provada
    // abaixo por canonicalização da diferença, que vale para todo x, não só no ponto).
    const Expression at_zero = full_simplify(substitute(monic, {{variable, number(0)}}));
    const auto constant_term = at_zero.try_rational();
    if (!constant_term) continue;
    // n = (A−1)/2 inteiro ∈ [0, teto]: E = n+½ tem de ser EXATO em Q (sem mundo aproximado).
    const auto half_offset = canon_rat_div(canon_rat_add(*constant_term, Rational(-1)), Rational(2));
    if (!half_offset || half_offset->denominator() != Integer{1}) continue;
    const auto order_value = half_offset->numerator();
    if (!order_value.fits_long_long()) continue;
    const long long order_n = order_value.to_long_long();
    if (order_n < 0 || order_n > HERMITE_EIGEN_N_MAX) continue;
    // PROVA DA FORMA: monic ≡ (2n+1)−x² identicamente (diferença canonicaliza a zero).
    const Expression target = make_add({number(2 * order_n + 1),
                                        make_mul({number(-1), make_pow(variable, number(2))})});
    const Expression difference = make_add({monic, make_mul({number(-1), target})});
    if (!residual_is_zero(difference)) continue;
    // Autoestados: ψ = H_n(x)·e^(−x²/2); família = C#1·ψ (um membro quantizado, rotulado pela classe).
    const Expression envelope = exp(make_mul({rational(-1, 2), make_pow(variable, number(2))}));
    const Expression eigenfunction = make_mul({hermite_polynomial(order_n, variable), envelope});
    const ConstantFamily assembled = assemble_constant_family(spec, {eigenfunction});
    SymbolicOdeResult candidate;
    candidate.family = assembled.family;
    if (parametric_residual_proven(spec, candidate.family, variable)) {
      candidate.constants = assembled.names;
      candidate.residual_verified = true;
      candidate.origin = ProofOrigin::VerificationBySubstitution;   // [SPRINT-2/F1] resíduo exato substituído na regra fecha VerificationBySubstitution
      candidate.status = SolveStatus::Generic;   // NÃO há completude: é subfamília autovaloração
      return candidate;
    }
  }
  result.failure = FailureKind::NotSupported;   // forma fora da classe Hermite (recusa nomeada)
  return result;
}

}  // namespace

// [PRED-SIMPL] Ponto ÚNICO de publicação de Conditions do dsolve: simplifica
// (nonzero(abs(x)) -> nonzero(x), dedup, etc.) sem jamais reescrever uma
// conjunção contraditória em vazio — unsatisfiable preserva o original.
SymbolicOdeResult publish_conditions(SymbolicOdeResult result) {
  const SimplifiedConditions simplified = simplify_conditions(result.conditions);
  if (!simplified.unsatisfiable) result.conditions = simplified.conditions;
  return result;
}
SymbolicIvResult publish_conditions(SymbolicIvResult result) {
  const SimplifiedConditions simplified = simplify_conditions(result.conditions);
  if (!simplified.unsatisfiable) result.conditions = simplified.conditions;
  return result;
}

SymbolicOdeResult ode_solve_exact_impl(const OdeSpec& spec) {
  SymbolicOdeResult result;
  const Expression variable = spec.variable ? spec.variable : symbol("x");
  OdeClass kind = spec.kind == OdeClass::Unspecified ? detect_class(spec) : spec.kind;
  if (kind == OdeClass::DirectIntegrate) {
    if (spec.order < 1 || spec.fx.is_null()) {
      result.failure = FailureKind::InvalidArgument;
      return result;
    }
    return solve_direct_integrate(spec, variable);
  }
  if (kind == OdeClass::Separable) return solve_separable(spec, variable);
  if (kind == OdeClass::FirstOrderLinear) return solve_first_order_linear(spec, variable);
  if (kind == OdeClass::SpecialODE) return special::solve_special_ode(spec);
  if (kind == OdeClass::CauchyEuler) return solve_cauchy_euler(spec, variable);
  if (kind == OdeClass::Clairaut) return solve_clairaut(spec, variable);
  if (kind == OdeClass::Riccati) return solve_riccati(spec, variable);
  if (kind == OdeClass::Autonomous) return solve_autonomous(spec, variable);
  if (kind == OdeClass::Lagrange || kind == OdeClass::OrderReduction ||
      kind == OdeClass::GreenFunction) {
    // [EDO-010] RECUSA NOMEADA: classes do catálogo sem face publicada (Lagrange é paramétrica,
    // OrderReduction exige a subst. p(y), GreenFunction exige kernel/Delta — limites documentados
    // em docs/odo_familias.md). Ausência identificável pelo nome estável da classe, nunca fallback.
    result.failure = FailureKind::NotSupported;
    return result;
  }
  if (kind == OdeClass::Bernoulli) {
    if (spec.px.is_null() || spec.qx.is_null() || spec.bernoulli_exponent.is_null()) {
      result.failure = FailureKind::InvalidArgument;
      return result;
    }
    OdeBernoulliSpec bs;
    bs.px = spec.px;
    bs.qx = spec.qx;
    bs.exponent = spec.bernoulli_exponent;
    bs.variable = spec.variable;
    bs.dependent = spec.unknown;
    return ode_solve_bernoulli(bs);
  }
  if (kind == OdeClass::HomogeneousFirstOrder) {
    if (spec.homogeneous_ratio.is_null()) {
      result.failure = FailureKind::InvalidArgument;
      return result;
    }
    OdeHomogeneousSpec hs;
    hs.ratio_function = spec.homogeneous_ratio;
    hs.variable = spec.variable;
    hs.dependent = spec.unknown;
    return ode_solve_homogeneous(hs);
  }
  if (kind == OdeClass::ExactDifferential) {
    if (spec.exact_mx.is_null() || spec.exact_nx.is_null()) {
      result.failure = FailureKind::InvalidArgument;
      return result;
    }
    OdeExactSpec es;
    es.mx = spec.exact_mx;
    es.nx = spec.exact_nx;
    es.x_variable = spec.variable;
    es.y_variable = spec.unknown;
    return ode_solve_exact_differential(es);
  }
  if (kind == OdeClass::ConstantCoefficients)
    return spec.qx.is_null() ? solve_constant_coefficients(spec, variable)
                             : solve_nonhomogeneous(spec, variable);
  if (kind == OdeClass::ParametricCoefficients)
    return solve_parametric_coefficients(spec, variable);   // quântico-1d ITEM 1
  if (kind == OdeClass::HermiteEigenfunction)
    return solve_hermite_eigenfunction(spec, variable);    // quântico-1d ITEM 2b
  result.failure = FailureKind::NotSupported;   // classe da fase .6 ainda nao landeada
  return result;
}

/**
 * @details Monta as equações de um sistema de condições iniciais: D^ordem(família)(ponto) − valor = 0, com as constantes da família como incógnitas.
 * @param general família geral verificada
 * @param conditions condições iniciais
 * @param variable variável independente
 * @return equações do sistema; nullopt quando alguma condição tem ordem negativa ou ponto ou valor nulo.
 */
std::optional<std::vector<Expression>> initial_value_equations(const SymbolicOdeResult& general,
                                                               const std::vector<OdeInitialValue>& conditions,
                                                               const Expression& variable) {
  std::vector<Expression> equations;
  for (const OdeInitialValue& condition : conditions) {
    if (condition.order < 0 || condition.point.is_null() || condition.value.is_null())
      return std::nullopt;
    const Expression derived = nth_derivative(general.family, variable, condition.order);
    const Expression evaluated = substitute(derived, {{variable, condition.point}});
    const Expression folded = fold_rational_constants(full_simplify(evaluated));
    equations.push_back(cond_equal(full_simplify(folded), condition.value));
  }
  return equations;
}

/**
 * @details Resolve um problema de valor inicial fixando as constantes da família geral por um sistema linear exato ampliado, distinguindo solução determinada, inconsistência provada e busca parcial.
 * @param spec especificação da EDO
 * @param conditions condições iniciais
 * @return solução determinada quando o sistema tem solução única exata; inconsistência provada ou ausência nomeada nos canais próprios.
 */
SymbolicIvResult solve_initial_value_problem(const OdeSpec& spec,
                                             const std::vector<OdeInitialValue>& conditions) {
  SymbolicIvResult result;
  if (spec.kind == OdeClass::SpecialODE) {
    // EDO-008: fixar constantes exige AVALIAR Z(ν,ponto); avaliação numérica é opt-in desligada
    // (decisão do dono). CI em ponto singular regular (x=0) cai aqui: AUSÊNCIA, nunca valor.
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const Expression variable = spec.variable ? spec.variable : symbol("x");
  const SymbolicOdeResult general = ode_solve_exact(spec);
  result.general = general.family;
  result.conditions = general.conditions;
  if (!general.residual_verified || general.family.is_null()) {
    result.failure = general.failure != FailureKind::None ? general.failure
                                                          : FailureKind::NotSupported;
    return result;
  }
  if (conditions.empty()) {
    result.failure = FailureKind::InvalidArgument;   // IVP sem condições não é IVP
    return result;
  }
  const auto equations_opt = initial_value_equations(general, conditions, variable);
  if (!equations_opt) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  const std::vector<Expression>& equations = *equations_opt;
  std::vector<Expression> unknowns;
  for (const Identifier& constant : general.constants) unknowns.push_back(symbol(constant));
  const LinearSystem system = coefficient_arrays(equations, unknowns);
  if (system.failure != FailureKind::None) {
    result.failure = system.failure;                 // coeficientes fora de Q ⇒ recusa nomeada
    return result;
  }
  // Sistema AMPLIADO [A|b] via RREF exato: cobre sobredeterminado e subdeterminado com um
  // único mecanismo (linear_solve exige quadrada por contrato — BUG-12/DEC-14).
  std::vector<std::vector<Expression>> augmented_rows;
  for (long long row = 0; row < system.a.rows(); ++row) {
    std::vector<Expression> augmented_line(system.a.rows_data()[static_cast<std::size_t>(row)]);
    augmented_line.push_back(system.b[static_cast<std::size_t>(row)]);
    augmented_rows.push_back(augmented_line);
  }
  const RowReduceResult reduced = row_reduce(value_of(Matrix::from_rows(augmented_rows)));
  if (reduced.failure != FailureKind::None) {
    result.failure = reduced.failure;
    return result;
  }
  const long long columns = reduced.rref.cols();
  for (long long row = 0; row < reduced.rref.rows(); ++row) {   // 0 = inconsistent?
    bool coefficients_zero = true;
    for (long long column = 1; column < columns; ++column)
      if (!expr_equal(value_of(reduced.rref.at(row + 1, column)), number(0))) coefficients_zero = false;
    if (coefficients_zero && !expr_equal(value_of(reduced.rref.at(row + 1, columns)), number(0))) {
      result.inconsistent = true;                // FATO PROVADO: 0 = nonzero em RREF exata
      return result;
    }
  }
  if (static_cast<long long>(reduced.pivot_columns.size()) != static_cast<long long>(unknowns.size()))
    return result;                              // subdeterminado: `general` preservado, nada fingido
  std::vector<Replacement> replacements;
  for (std::size_t index = 0; index < reduced.pivot_columns.size(); ++index) {
    const long long column = reduced.pivot_columns[index] - 1;   // pivôs são 1-based (Index da casa)
    if (column < 0 || column >= static_cast<long long>(unknowns.size())) continue;
    replacements.push_back({unknowns[static_cast<std::size_t>(column)],
                            value_of(reduced.rref.at(static_cast<long long>(index) + 1, columns))});
  }
  result.solution = substitute(general.family, replacements);
  result.determined = true;
  return result;
}

SymbolicIvResult ode_solve_ivp_impl(const OdeSpec& spec,
                               const std::vector<OdeInitialValue>& conditions) {
  return publish_conditions(solve_initial_value_problem(spec, conditions));
}

SymbolicOdeResult ode_solve_exact(const OdeSpec& spec) {
  return publish_conditions(ode_solve_exact_impl(spec));
}

SymbolicIvResult ode_solve_ivp(const OdeSpec& spec,
                               const std::vector<OdeInitialValue>& conditions) {
  return ode_solve_ivp_impl(spec, conditions);
}

// ===== fix_constants (post-hoc) =====
namespace {

bool fix_digits_only(const std::string_view text) {
  if (text.empty()) return false;
  for (const char c : text)
    if (c < '0' || c > '9') return false;
  return true;
}

// Constante arbitrária da casa: Symbol gerado `C#k` (ode_solve_exact) ou
// Symbol/nó `constant` digitado `C<k>` (apresentação do REPL / constant("C1")).
bool fix_is_constant_atom(const Expression& e) {
  if (e.is_null() ||
      (e.type() != identity_of(AtomicNodeType::Symbol) &&
       e.type() != identity_of(AtomicNodeType::Constant)))
    return false;
  const auto id = e.try_symbol_identity();
  if (!id || id->empty()) return false;
  const std::string_view text = std::string_view(id->data(), id->length());
  if (text.size() > 2u && text.substr(0, 2) == "C#") return fix_digits_only(text.substr(2));
  if (text.size() > 1u && text[0] == 'C') return fix_digits_only(text.substr(1));
  return false;
}

std::vector<Expression> fix_collect_constants(const Expression& e) {
  std::vector<Expression> found;
  if (e.is_null()) return found;
  if (fix_is_constant_atom(e)) {
    found.push_back(e);
    return found;
  }
  for (const Expression& child : e.args()) {
    for (const Expression& constant : fix_collect_constants(child)) {
      bool known = false;
      for (const Expression& seen : found)
        if (seen == constant) { known = true; break; }
      if (!known) found.push_back(constant);
    }
  }
  return found;
}

bool fix_is_unknown(const Expression& e, const std::vector<Expression>& unknowns) {
  for (const Expression& u : unknowns)
    if (e == u) return true;
  return false;
}

bool fix_contains_unknown(const Expression& e, const std::vector<Expression>& unknowns) {
  if (e.is_null()) return false;
  if (fix_is_unknown(e, unknowns)) return true;
  for (const Expression& child : e.args())
    if (fix_contains_unknown(child, unknowns)) return true;
  return false;
}

// Linearidade EXATA nas constantes: grau <= 1, coeficientes livres delas.
// Add distribui; Mul admite no máximo um fator que as contém (e esse fator
// linear — (C1+C2)*x é linear, C1*C2 e C1^2 não são); Pow só com expoente
// racional 1 sobre a base; qualquer função (sin(C1), exp(C1)) ou nó
// estrutural com constante é dependência não-linear — nunca um palpite.
bool fix_is_linear_in_unknowns(const Expression& e,
                               const std::vector<Expression>& unknowns) {
  if (e.is_null()) return false;
  if (fix_is_unknown(e, unknowns)) return true;
  if (!fix_contains_unknown(e, unknowns)) return true;
  if (is_kind(e.type(), AlgebraicNodeType::Add)) {
    for (const Expression& child : e.args())
      if (!fix_is_linear_in_unknowns(child, unknowns)) return false;
    return true;
  }
  if (is_kind(e.type(), AlgebraicNodeType::Mul)) {
    const std::vector<Expression> parts = e.args();  /* cópia própria: índice, não ponteiro */
    unsigned containing = 0;
    std::size_t containing_index = 0;
    for (std::size_t k = 0; k < parts.size(); ++k) {
      if (fix_contains_unknown(parts[k], unknowns)) {
        ++containing;
        containing_index = k;
      }
    }
    return containing <= 1u &&
           (containing == 0u || fix_is_linear_in_unknowns(parts[containing_index], unknowns));
  }
  if (is_kind(e.type(), AlgebraicNodeType::Pow)) {
    const std::vector<Expression> parts = e.args();
    if (parts.size() != 2u) return false;
    if (fix_contains_unknown(parts[1], unknowns)) return false;
    if (fix_contains_unknown(parts[0], unknowns)) {
      const auto exp = parts[1].try_rational();
      return exp && exp->is_integer() && *exp == Rational{1} &&
             fix_is_linear_in_unknowns(parts[0], unknowns);
    }
    return true;
  }
  return false;  // Fn / Derivative / List / Relation / demais: constante dentro => não-linear
}

// DEC-13: Pow(0, 0) literal (base e expoente racionais zero) — recusado em toda parte.
bool fix_contains_zero_pow_zero(const Expression& e) {
  if (e.is_null()) return false;
  if (is_kind(e.type(), AlgebraicNodeType::Pow)) {
    const std::vector<Expression> parts = e.args();
    if (parts.size() == 2u) {
      const auto base = parts[0].try_rational();
      const auto exp = parts[1].try_rational();
      if (base && exp && base->is_zero() && exp->is_zero()) return true;
    }
  }
  for (const Expression& child : e.args())
    if (fix_contains_zero_pow_zero(child)) return true;
  return false;
}

bool fix_contains_constant_atom(const Expression& e) {
  if (e.is_null()) return false;
  if (fix_is_constant_atom(e)) return true;
  for (const Expression& child : e.args())
    if (fix_contains_constant_atom(child)) return true;
  return false;
}

// Resultado de fix_initial_value_equations: as equações montadas e, em
// falha, o motivo tipado de recusa (refusal) e a falha espelhada.
struct FixInitialValueEquations {
  std::vector<Expression> equations;
  FixConstantsRefusal refusal = FixConstantsRefusal::None;
  FailureKind failure = FailureKind::None;
  bool success = false;
  bool ok() const { return success; }
};

// Equações D^ordem(família)(ponto) − valor = 0, espelho de
// initial_value_equations sobre a família já calculada (sem OdeSpec).
FixInitialValueEquations fix_initial_value_equations(const Expression& family,
                                                     const std::vector<OdeInitialValue>& conditions,
                                                     const Expression& variable,
                                                     const std::vector<Expression>& unknowns) {
  FixInitialValueEquations result;
  for (const OdeInitialValue& condition : conditions) {
    if (condition.order < 0 || condition.point.is_null() || condition.value.is_null()) {
      result.failure = FailureKind::InvalidArgument;
      result.refusal = FixConstantsRefusal::None;
      return result;
    }
    const Expression derived = nth_derivative(family, variable, condition.order);
    if (derived.is_null()) {
      result.failure = FailureKind::NotSupported;
      result.refusal = FixConstantsRefusal::DerivativeAbsent;
      return result;
    }
    const Expression evaluated = substitute(derived, {{variable, condition.point}});
    if (evaluated.is_null()) {
      result.failure = FailureKind::NotSupported;
      result.refusal = FixConstantsRefusal::EvaluationAbsent;
      return result;
    }
    const Expression folded = fold_rational_constants(full_simplify(evaluated));
    if (folded.is_null()) {
      result.failure = FailureKind::NotSupported;
      result.refusal = FixConstantsRefusal::EvaluationAbsent;
      return result;
    }
    if (fix_contains_zero_pow_zero(folded)) {
      result.failure = FailureKind::NotSupported;
      result.refusal = FixConstantsRefusal::ZeroPowZero;   // DEC-13: nunca dobrar 0^0
      return result;
    }
    if (!unknowns.empty() && !fix_is_linear_in_unknowns(folded, unknowns)) {
      result.failure = FailureKind::NotSupported;
      result.refusal = FixConstantsRefusal::NonlinearConstant;   // ex. C1^2 / C1*C2 / sin(C1): recusa, não chute
      return result;
    }
    const Expression simplified = full_simplify(folded);
    result.equations.push_back(cond_equal(simplified.is_null() ? folded : simplified, condition.value));
  }
  result.success = true;
  return result;
}

}  // namespace

const char* fix_constants_refusal_name(FixConstantsRefusal refusal) {
  switch (refusal) {
    case FixConstantsRefusal::None: return nullptr;  // sem recusa: `reason` segue nullptr
    case FixConstantsRefusal::ConditionContainsConstant: return "condition_contains_constant";
    case FixConstantsRefusal::DerivativeAbsent: return "derivative_absent";
    case FixConstantsRefusal::EvaluationAbsent: return "evaluation_absent";
    case FixConstantsRefusal::ZeroPowZero: return "zero_pow_zero";
    case FixConstantsRefusal::NonlinearConstant: return "nonlinear_constant";
    case FixConstantsRefusal::ConditionUndecided: return "condition_undecided";
    case FixConstantsRefusal::NonRationalCoefficient: return "non_rational_coefficient";
    case FixConstantsRefusal::SubstitutionAbsent: return "substitution_absent";
  }
  return "?";
}

FixConstantsResult fix_constants(const Expression& general_solution,
                                  const Expression& variable,
                                  const std::vector<OdeInitialValue>& conditions) {
  FixConstantsResult result;
  result.general = general_solution;
  // Fonte única tipada: `reason` é projeção de `refusal` (E-02).
  auto refuse = [&](FailureKind f, FixConstantsRefusal refusal) -> FixConstantsResult {
    result.failure = f;
    result.refusal = refusal;
    switch (refusal) {
      case FixConstantsRefusal::None: result.reason = FailureDetail::None; break;
      case FixConstantsRefusal::ConditionContainsConstant:
        result.reason = FailureDetail::ConditionContainsConstant; break;
      case FixConstantsRefusal::DerivativeAbsent:
        result.reason = FailureDetail::DerivativeAbsent; break;
      case FixConstantsRefusal::EvaluationAbsent:
        result.reason = FailureDetail::EvaluationAbsent; break;
      case FixConstantsRefusal::ZeroPowZero: result.reason = FailureDetail::ZeroPowZero; break;
      case FixConstantsRefusal::NonlinearConstant:
        result.reason = FailureDetail::NonlinearConstant; break;
      case FixConstantsRefusal::ConditionUndecided:
        result.reason = FailureDetail::ConditionUndecided; break;
      case FixConstantsRefusal::NonRationalCoefficient:
        result.reason = FailureDetail::NonRationalCoefficient; break;
      case FixConstantsRefusal::SubstitutionAbsent:
        result.reason = FailureDetail::SubstitutionAbsent; break;
    }
    return result;
  };
  if (general_solution.is_null() || variable.is_null() ||
      variable.type() != identity_of(AtomicNodeType::Symbol))
    return refuse(FailureKind::InvalidArgument, FixConstantsRefusal::None);
  if (conditions.empty()) return refuse(FailureKind::InvalidArgument, FixConstantsRefusal::None);
  for (const OdeInitialValue& condition : conditions) {
    if (condition.order < 0 || condition.point.is_null() || condition.value.is_null())
      return refuse(FailureKind::InvalidArgument, FixConstantsRefusal::None);
    if (fix_contains_constant_atom(condition.point) ||
        fix_contains_constant_atom(condition.value))
      return refuse(FailureKind::InvalidArgument, FixConstantsRefusal::ConditionContainsConstant);
  }
  const std::vector<Expression> raw_unknowns = fix_collect_constants(general_solution);
  // Nó `constant("C<k>")` -> Symbol do mesmo identificador, para que o
  // extrator linear (coefficient_arrays, Symbols-only) veja as incógnitas;
  // `general` publicado segue a entrada recebida, intacta.
  Expression family = general_solution;
  bool any_constant_node = false;
  for (const Expression& u : raw_unknowns)
    if (u.type() == identity_of(AtomicNodeType::Constant)) any_constant_node = true;
  if (any_constant_node) {
    std::vector<Replacement> mapping;
    for (const Expression& u : raw_unknowns)
      if (u.type() == identity_of(AtomicNodeType::Constant)) {
        const auto id = u.try_symbol_identity();
        if (id) mapping.push_back({u, symbol(*id)});
      }
    const Expression normalized = substitute(general_solution, mapping);
    if (!normalized.is_null()) family = normalized;
  }
  const std::vector<Expression> unknowns = fix_collect_constants(family);
  result.constants.reserve(unknowns.size());
  for (const Expression& u : unknowns) {
    const auto id = u.try_symbol_identity();
    if (id) result.constants.push_back(*id);
  }
  // Pré-cheque sobre a forma simplificada: dependência não-linear mascarada
  // pelo ponto de avaliação (ex. C1^2 * x em x=0) segue recusa nomeada.
  {
    const Expression simplified = full_simplify(family);
    if (!simplified.is_null()) {
      if (fix_contains_zero_pow_zero(simplified))
        return refuse(FailureKind::NotSupported, FixConstantsRefusal::ZeroPowZero);
      if (!unknowns.empty() && !fix_is_linear_in_unknowns(simplified, unknowns))
        return refuse(FailureKind::NotSupported, FixConstantsRefusal::NonlinearConstant);
    }
  }
  const FixInitialValueEquations equations_result =
      fix_initial_value_equations(family, conditions, variable, unknowns);
  if (!equations_result.ok())
    return refuse(equations_result.failure, equations_result.refusal);
  const std::vector<Expression>& equations = equations_result.equations;
  if (unknowns.empty()) {
    // Sem constantes livres: as condições decidem a família como está (provado em Q).
    bool any_proved_false = false;
    bool undecided = false;
    for (const Expression& equation : equations) {
      const std::vector<Expression> sides = equation.args();
      if (sides.size() != 2u) { undecided = true; continue; }
      const Expression diff = full_simplify(make_add({sides[0], make_mul({number(-1), sides[1]})}));
      const auto rat = diff.is_null() ? std::nullopt : diff.try_rational();
      if (rat && rat->is_zero()) continue;
      if (rat) { any_proved_false = true; continue; }
      undecided = true;
    }
    if (any_proved_false) {
      result.verdict = FixConstantsVerdict::Inconsistent;
      return result;
    }
    if (undecided) return refuse(FailureKind::NotSupported, FixConstantsRefusal::ConditionUndecided);
    result.solution = family;
    result.verdict = FixConstantsVerdict::Determined;
    return result;
  }
  const LinearSystem system = coefficient_arrays(equations, unknowns);
  if (system.failure != FailureKind::None)
    return refuse(system.failure, FixConstantsRefusal::NonRationalCoefficient);
  // Sistema AMPLIADO [A|b] via RREF exata (mesmo mecanismo de ode_solve_ivp:
  // cobre sobredeterminado e subdeterminado sem quadratura fingida).
  std::vector<std::vector<Expression>> augmented_rows;
  for (long long row = 0; row < system.a.rows(); ++row) {
    std::vector<Expression> augmented_line(system.a.rows_data()[static_cast<std::size_t>(row)]);
    augmented_line.push_back(system.b[static_cast<std::size_t>(row)]);
    augmented_rows.push_back(augmented_line);
  }
  const RowReduceResult reduced = row_reduce(value_of(Matrix::from_rows(augmented_rows)));
  if (reduced.failure != FailureKind::None) return refuse(reduced.failure, FixConstantsRefusal::None);
  const long long columns = reduced.rref.cols();
  for (long long row = 0; row < reduced.rref.rows(); ++row) {
    bool coefficients_zero = true;
    for (long long column = 1; column < columns; ++column)
      if (!expr_equal(value_of(reduced.rref.at(row + 1, column)), number(0))) coefficients_zero = false;
    if (coefficients_zero && !expr_equal(value_of(reduced.rref.at(row + 1, columns)), number(0))) {
      result.verdict = FixConstantsVerdict::Inconsistent;   // FATO PROVADO: 0 = não-zero na RREF
      result.remaining_constants = result.constants;
      return result;
    }
  }
  if (static_cast<long long>(reduced.pivot_columns.size()) != static_cast<long long>(unknowns.size())) {
    std::vector<char> is_pivot(unknowns.size(), 0);
    for (const long long column : reduced.pivot_columns)
      if (column - 1 >= 0 && column - 1 < static_cast<long long>(unknowns.size()))
        is_pivot[static_cast<std::size_t>(column - 1)] = 1;
    for (std::size_t k = 0; k < unknowns.size(); ++k)
      if (!is_pivot[k]) {
        const auto id = unknowns[k].try_symbol_identity();
        if (id) result.remaining_constants.push_back(*id);
      }
    result.verdict = FixConstantsVerdict::Underdetermined;   // `general` íntegro, nada fingido
    return result;
  }
  std::vector<Replacement> replacements;
  for (std::size_t index = 0; index < reduced.pivot_columns.size(); ++index) {
    const long long column = reduced.pivot_columns[index] - 1;   // pivôs são 1-based
    if (column < 0 || column >= static_cast<long long>(unknowns.size())) continue;
    replacements.push_back({unknowns[static_cast<std::size_t>(column)],
                            value_of(reduced.rref.at(static_cast<long long>(index) + 1, columns))});
  }
  result.solution = substitute(family, replacements);
  if (result.solution.is_null()) return refuse(FailureKind::NotSupported, FixConstantsRefusal::SubstitutionAbsent);
  result.verdict = FixConstantsVerdict::Determined;
  return result;
}

}  // namespace symmath
