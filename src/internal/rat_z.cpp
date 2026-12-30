// rat_z.cpp — ver rat_z.hpp.
#include "internal/rat_z.hpp"

#include "internal/ast_args.hpp"

namespace symmath {

// A MÁQUINA POLINOMIAL é a de poly_canon (MonoKey/CanonPoly + canon_poly_add/sub/mul): esta
// unidade só acrescenta o esquema de CHAVES próprio (átomos opacos com ordem preservada).

/**
 * @details Constrói a fração canônica 1/1 sobre CanonPoly.
 * @return PolyZ com um único termo constante 1.
 */
PolyZ poly_one() { return PolyZ{{MonoKey{}, Rational(1)}}; }

/**
 * @details Escala um polinômio denso de CanonPoly por um racional, descartando coeficientes que zeram.
 * @return Polinômio escalado, sem termos de coeficiente zero.
 */
PolyZ poly_scale(const PolyZ& poly, const Rational& factor) {
  PolyZ scaled;
  for (const auto& entry : poly) {
    const Rational value = canon_rat_mul(entry.second, factor);
    if (!value.is_zero()) scaled.emplace(entry.first, value);
  }
  return scaled;
}

// Fração canônica: denominador NUNCA vazio (invariante: sempre um PolyZ válido).
// [CONS-01] DONO ÚNICO das operações num/den de funções racionais é internal/poly_canon
// (CanonRatForm + canon_rat_form_*). RatZ NÃO migra por decisão registrada: seu esquema de
// chaves preserva a ORDEM dos operandos sob política EQ-23 própria (fogem-de-fusão: as chaves de
// folha diferem de poly_canon — S:text sem @origin, literais Q:n/d — e fundir os domínios
// mudaria QUAL expressões casam na prova, ou seja, semântica observável). Compartilha apenas a
// máquina polinomial CanonPoly; a aritmética local ratz_mul/ratz_add permanece aqui.
std::optional<RatZ> rat_of(const Expression& expr, CanonBudget& budget);

/**
 * @details Multiplica duas frações canônicas, multiplicando numeradores e denominadores.
 * @return Produto, ou std::nullopt quando o orçamento se esgota em alguma multiplicação.
 */
std::optional<RatZ> ratz_mul(const RatZ& left, const RatZ& right, CanonBudget& budget) {
  RatZ result;
  const auto numerator = canon_poly_mul(left.numerator, right.numerator, budget);
  if (!numerator) return std::nullopt;
  const auto denominator = canon_poly_mul(left.denominator, right.denominator, budget);
  if (!denominator) return std::nullopt;
  result.numerator = *numerator;
  result.denominator = *denominator;
  return result;
}

/**
 * @details Soma duas frações canônicas por produto cruzado.
 * @return Soma, ou std::nullopt quando o orçamento se esgota em alguma multiplicação.
 */
std::optional<RatZ> ratz_add(const RatZ& left, const RatZ& right, CanonBudget& budget) {
  RatZ result;
  const auto lhs = canon_poly_mul(left.numerator, right.denominator, budget);
  if (!lhs) return std::nullopt;
  const auto rhs = canon_poly_mul(right.numerator, left.denominator, budget);
  if (!rhs) return std::nullopt;
  result.numerator = canon_poly_add(*lhs, *rhs);
  const auto denominator = canon_poly_mul(left.denominator, right.denominator, budget);
  if (!denominator) return std::nullopt;
  result.denominator = *denominator;
  return result;
}

std::optional<std::string> atom_key_of(const Expression& expr, CanonBudget& budget);

/**
 * @details Constrói a chave-átomo injetiva de um nó Add ou Mul, preservando a ordem dos operandos.
 * @return Chave prefixada por A: (soma) ou M: (produto), ou std::nullopt fora de Add/Mul ou quando um operando não tem chave.
 */
std::optional<std::string> composite_atom_key(const Expression& expr, CanonBudget& budget) {
  if (expr.type() != identity_of(AlgebraicNodeType::Add) && expr.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  std::vector<std::string> parts;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const auto part = atom_key_of(ast_arg_at(expr, i), budget);
    if (!part) return std::nullopt;
    parts.push_back(*part);
  }
  std::string key = expr.type() == identity_of(AlgebraicNodeType::Add) ? "A:" : "M:";
  for (const auto& part : parts) key += "|" + part;
  return key;
}

/**
 * @details Constrói a chave-átomo injetiva de um nó Fn, com kind, identidade e chaves dos argumentos.
 * @return Chave prefixada por F<kind>, ou std::nullopt quando o nó não é Fn ou um argumento não tem chave.
 */
std::optional<std::string> fn_atom_key(const Expression& expr, CanonBudget& budget) {
  if (expr.type() != identity_of(FunctionalNodeType::Fn)) return std::nullopt;
  std::string key = "F" + std::to_string(static_cast<int>(expr.fn_kind()));
  key += ":" + std::string(expr.node()->fn_payload_ref().identity.text());
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const auto part = atom_key_of(ast_arg_at(expr, i), budget);
    if (!part) return std::nullopt;
    key += "|" + *part;
  }
  return key;
}

/**
 * @details Constrói a chave-átomo injetiva de uma folha (racional, símbolo, constante) ou delega a Fn.
 * @return Chave prefixada por Q:/S:/K:, ou std::nullopt para racionais fora de long long ou folhas sem chave.
 */
std::optional<std::string> leaf_atom_key(const Expression& expr, CanonBudget& budget) {
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational: {  // literais dentro de argumentos compostos (ex.: e^(−x))
          const auto value = expr.rational_value();
          if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long())
            return std::nullopt;
          return "Q:" + std::to_string(value.numerator().to_long_long()) + "/" +
                 std::to_string(value.denominator().to_long_long());
        }
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Symbol:
          return std::string("S:") + std::string(expr.symbol_identity().text());
        case AtomicNodeType::Constant:
          return std::string("K:") + std::string(expr.symbol_identity().text());
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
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
        case LinearAlgebraNodeType::Tensor:  // reservado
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
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return std::nullopt;  // qualquer outra espécie não é folha com chave
                           // (Fn/Add/Mul/Pow entram por fn/composite/pow_atom_key)
}

/**
 * @details Constrói a chave-átomo injetiva de um nó Pow a partir das chaves da base e do expoente.
 * @return Chave no formato P:<base>^<expoente>, ou std::nullopt fora de Pow ou quando base/expoente não têm chave.
 */
std::optional<std::string> pow_atom_key(const Expression& expr, CanonBudget& budget) {
  if (expr.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  if (ast_arg_count(expr) != 2) return std::nullopt;
  const auto base = atom_key_of(ast_arg_at(expr, 0), budget);
  const auto exponent = atom_key_of(ast_arg_at(expr, 1), budget);
  if (!base || !exponent) return std::nullopt;
  return "P:" + *base + "^" + *exponent;
}

/**
 * @details Devolve a chave-átomo injetiva de uma expressão, tentando folha, compósito e potência.
 * @return Chave-átomo da expressão, ou std::nullopt quando o orçamento se esgota ou a forma não tem chave.
 */
std::optional<std::string> atom_key_of(const Expression& expr, CanonBudget& budget) {
  if (!canon_budget_spend(budget, 1)) return std::nullopt;
  if (auto key = leaf_atom_key(expr, budget)) return key;
  if (auto key = fn_atom_key(expr, budget)) return key;
  if (auto key = composite_atom_key(expr, budget)) return key;
  return pow_atom_key(expr, budget);
}

constexpr long long kMaxIntegerPower = 4096;   // teto determinístico além do budget

/**
 * @details Eleva uma base à potência de um expoente inteiro, invertendo numerador e denominador para expoentes negativos.
 * @param exponent Expoente inteiro, limitado a ±4096.
 * @return Potência como fração canônica, ou std::nullopt quando a base não é normalizável, o expoente excede o teto ou o orçamento se esgota.
 */
std::optional<RatZ> integer_power(const Expression& base, long long exponent,
                                  CanonBudget& budget) {
  const auto fraction = rat_of(base, budget);
  if (!fraction) return std::nullopt;
  if (exponent > kMaxIntegerPower || exponent < -kMaxIntegerPower) return std::nullopt;
  // REVIEW(defect)[confirmed]: integer_power(0, 0) -> 1/1 e integer_power(0, -1) -> fracao com denominador vazio; expected nullopt (0^0 e 0^negativo sao DEC-13, trig_id_equal(0^0, 1) devolve true).
  RatZ accumulator{poly_one(), poly_one()};
  for (long long step = 0; step < (exponent < 0 ? -exponent : exponent); ++step) {
    if (!canon_budget_spend(budget, 1)) return std::nullopt;
    const RatZ& factor = exponent < 0
                            ? RatZ{fraction->denominator, fraction->numerator}
                            : *fraction;
    const auto product = ratz_mul(accumulator, factor, budget);
    if (!product) return std::nullopt;
    accumulator = *product;
  }
  return accumulator;
}

/**
 * @details Constrói um átomo opaco para a potência Pot(u, p/q) como fração canônica de um único monômio.
 * @return Fração canônica do átomo, ou std::nullopt quando a base não tem chave ou o expoente não cabe em long long.
 */
std::optional<RatZ> power_atom_key(const Expression& base, const Rational& exponent,
                                   CanonBudget& budget) {
  const auto base_key = atom_key_of(base, budget);
  if (!base_key || !exponent.numerator().fits_long_long()
      || !exponent.denominator().fits_long_long())
    return std::nullopt;
  const std::string key = "P:" + *base_key + "^" +
                          std::to_string(exponent.numerator().to_long_long()) + "/" +
                          std::to_string(exponent.denominator().to_long_long());
  return RatZ{PolyZ{{MonoZ{{atom_intern(key), 1u}}, Rational(1)}}, poly_one()};   // [ALLOC-R1] chave internada
}

/**
 * @details Normaliza um nó Pow como fração canônica, fundindo torres de potências com expoente inteiro externo.
 * @return Fração canônica, ou std::nullopt quando o expoente não é inteiro cabível, a torre não se funde ou a forma fica fora do domínio.
 */
std::optional<RatZ> pow_rule(const Expression& expr, CanonBudget& budget) {
  if (ast_arg_count(expr) != 2) return std::nullopt;
  const auto exponent = ast_arg_at(expr, 1).try_rational();
  if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long()) {
    // Leitura da torre vem do dono ÚNICO: poly_canon::canon_tower_read ({base, produto exato}).
    // Soundness continua aqui: fundir só com expoente EXTERNO inteiro (ramo do log principal).
    if (const auto tower = canon_tower_read(expr, *exponent)) {
      const Rational merged = tower->second;
      if (merged.is_integer() && merged.numerator().fits_long_long())
        return integer_power(tower->first, merged.numerator().to_long_long(), budget);
      if (const auto atom = power_atom_key(tower->first, merged, budget)) return atom;
      // expoente fora do domínio: segue para o caminho opaco abaixo (ausência honesta).
    } else if (const auto folded =
                   integer_power(ast_arg_at(expr, 0), exponent->numerator().to_long_long(), budget))
      return folded;
  }
  // Expoente não-inteiro: átomo opaco com chave estrutural própria (sqrt(2)^x != 2^(x/2)
  // sem hipóteses — ausência honesta, nunca palpite).
  const auto base_key = atom_key_of(ast_arg_at(expr, 0), budget);
  if (!base_key || !exponent || !exponent->numerator().fits_long_long()
      || !exponent->denominator().fits_long_long())
    return std::nullopt;
  const std::string key = "P:" + *base_key + "^" +
                          std::to_string(exponent->numerator().to_long_long()) + "/" +
                          std::to_string(exponent->denominator().to_long_long());
  return RatZ{PolyZ{{MonoZ{{atom_intern(key), 1u}}, Rational(1)}}, poly_one()};   // [ALLOC-R1] chave internada
}

/**
 * @details Dobra os operandos de um Add ou Mul normalizando cada um como fração canônica.
 * @param multiply Verdadeiro para produto (Mul); falso para soma (Add).
 * @return Fração canônica dobrada, ou std::nullopt quando há nenhum operando ou algum operando não é normalizável.
 */
std::optional<RatZ> fold_operands(bool multiply, const Expression& expr, CanonBudget& budget) {
  if (ast_arg_count(expr) == 0) return std::nullopt;   // Add()/Mul() sem operandos: fora do domínio
  std::optional<RatZ> accumulator = rat_of(ast_arg_at(expr, 0), budget);
  if (!accumulator) return std::nullopt;
  for (std::size_t index = 1; index < ast_arg_count(expr); ++index) {
    const auto part = rat_of(ast_arg_at(expr, index), budget);
    if (!part) return std::nullopt;
    accumulator = multiply ? ratz_mul(*accumulator, *part, budget)
                           : ratz_add(*accumulator, *part, budget);
    if (!accumulator) return std::nullopt;
  }
  return accumulator;
}

/**
 * @details Normaliza uma expressão pós-rewrite como fração canônica RatZ sobre CanonPoly.
 * @return Fração canônica, ou std::nullopt para formas fora do domínio (Numeric, Extended, Lambda, Apply, Hold, List, Derivative, Piecewise, Complex, RootOf e demais).
 */
std::optional<RatZ> rat_of(const Expression& expr, CanonBudget& budget) {
  if (expr.is_null() || !canon_budget_spend(budget, 1)) return std::nullopt;
  if (const auto literal = expr.try_rational())
    return RatZ{poly_scale(poly_one(), *literal), poly_one()};
  // Átomo STRUCTURAL: folha indecomponível. Add/Mul/Pow NÃO são átomos aqui — eles seguem a
  // normalização algébrica; a chave profunda existe só para ARGUMENTOS dentro de Fn.
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expr.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant: {
          const auto key = atom_key_of(expr, budget);
          if (!key) return std::nullopt;
          return RatZ{PolyZ{{MonoZ{{atom_intern(*key), 1u}}, Rational(1)}},
                      poly_one()};   // [ALLOC-R1] chave internada
        }
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn: {
          const auto key = atom_key_of(expr, budget);
          if (!key) return std::nullopt;
          return RatZ{PolyZ{{MonoZ{{atom_intern(*key), 1u}}, Rational(1)}},
                      poly_one()};   // [ALLOC-R1] chave internada
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add: return fold_operands(false, expr, budget);
        case AlgebraicNodeType::Mul: return fold_operands(true, expr, budget);
        case AlgebraicNodeType::Pow: return pow_rule(expr, budget);
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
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
        case LinearAlgebraNodeType::Tensor:  // reservado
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
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return std::nullopt;
}

// Soma canônica de expoentes e fusão de exponenciais: e^u·e^v = e^(u+v) vale em todo C,

/**
 * @details Testa se duas frações canônicas representam o mesmo valor, por produto cruzado.
 * @return Verdadeiro quando num(lhs)·den(rhs) − num(rhs)·den(lhs) é identicamente zero; falso quando o orçamento se esgota.
 */
bool rational_difference_zero(const RatZ& lhs, const RatZ& rhs, CanonBudget& budget) {
  const auto cross_left = canon_poly_mul(lhs.numerator, rhs.denominator, budget);
  const auto cross_right = canon_poly_mul(rhs.numerator, lhs.denominator, budget);
  if (!cross_left || !cross_right) return false;
  return canon_is_zero(canon_poly_sub(*cross_left, *cross_right));
}

}  // namespace symmath
