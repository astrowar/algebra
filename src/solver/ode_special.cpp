// EDO-008 — funções especiais DEFINIDAS pela própria EDO: descritor (dado constante), casamento
// em camadas e verificador de resíduo. Ver ode_special.hpp para a arquitetura.
//
// O VERIFICADOR (contrato da casa, herdado do núcleo EDO-006): a família proposta é derivada com
// a REGRA DE DERIVADA do descritor (regra da cadeia no argumento) e o resíduo da equação ORIGINAL
// é normalizado pela RECORRÊNCIA de ordem (todo Z_{ν+k} colapsa na janela {Z_ν, Z_{ν+1}}); só
// publica com coeficientes PROVADAMENTE nulos (full_simplify/expand ⇒ igualdade estrutural a 0).
// Sem prova ⇒ ausência tipada (ResourceLimit = "não provei"; NotSupported = forma fora da classe).
//
// CASAMENTO EM CAMADAS (lição CPL-08/09): camada 1 = forma Laurent canônica direta; camada 2 =
// transformações paramétricas DENTRO da classe — a família geral
//   y'' + ((1−2a)/x)·y' + [(b·c)²·x^{2c−2} + (a²−c²ν²)/x²]·y = 0
//   ⇒ y = x^a·{C₁Z_ν(b·x^c) + C₂Z2_ν(b·x^c)}
// cobre escala (b), mudança de variável (c) e peso (a) numa única dedução algébrica exata; a
// consistência de TODOS os parâmetros (inclusive δ=a²−c²ν²) é AUDITADA pelo resíduo, não suposta
// pelo casamento. Camada 3 (fallback): AUSÊNCIA honesta — sem forma conhecida nada é fabricado.
//
// A família publicada é SEMPRE {Z_ν, segunda-kind}: nunca {J_ν, J_{−ν}}, que colapsa para base
// linearmente dependente quando ν∈ℤ (pegadinha S2 documentada no TODO EDO-008).
//
// DETERMINISMO C1: tabela de regras é dado POD constexpr; zero avaliação numérica (opt-in
// desligada por decisão do dono — F10); sem estado global mutável; funções puras.
#include "internal/ast_args.hpp"
#include "solver/ode_special.hpp"

#include <algorithm>
#include <climits>
#include <functional>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include "internal/canon_flat_map.hpp"   // [MAP-VECTOR] contêiner da casa (vector ordenado de pairs)
#include "internal/nonzero_canon.hpp"    // [CANON-NONZERO] forma canônica do sujeito nonzero(...)

#include "symmath/algebra/expand.hpp"          // segunda chance da prova de zero (distributiva)
#include "symmath/algebra/simplify.hpp"        // full_simplify: oráculo primário de zero
#include "symmath/calculus/differentiate.hpp"  // fallback dos nós nativos em special_derivative
#include "symmath/core/equivalence.hpp"        // structural_less: ordem total p/ chaves
#include "symmath/core/identifier_generator.hpp"

namespace symmath {

namespace {

// ===== Descritor: DADO CONSTANTE por família (centenas de bytes, não kilobytes) =====
// Sinais da regra de derivada  d/dx Z_ν(x) = s₁·Z_{ν−1}(x) + s₂·(ν/x)·Z_ν(x), o TIPO da
// recorrência de ordem usada pelo normalizador e seu sinal rs:
//   soma       (J,Y): Z_{k−1} + Z_{k+1} = (+2k/x)·Z_k          (rs irrelevante)
//   diferença  (I,K): Z_{k−1} − Z_{k+1} = rs·(2k/x)·Z_k,  rs(I)=+1, rs(K)=−1.
// Os sinais de K foram FIXADOS POR EVIDÊNCIA mpmath dps30 (identidades (A)/(B)/(C) em z=1):
//   K'_ν = −(K_{ν−1}+K_{ν+1})/2 = −K_{ν−1} − (ν/x)K_ν  e  K_{ν+1} = K_{ν−1} + (2ν/x)K_ν.
struct SpecialRule {
  const char* token;
  short first_sign;   // s₁ (coeficiente de Z_{ν−1})
  short second_sign;  // s₂ (coeficiente de (ν/x)·Z_ν)
  bool difference;    // tipo da recorrência
  short rec_sign;     // rs da recorrência de diferença (+1 I, −1 K)
};

constexpr SpecialRule RULE_TABLE[] = {
    {"BesselJ", 1, -1, false, 1},        // J'_ν  =  J_{ν−1} − (ν/x)J_ν
    {"BesselY", 1, -1, false, 1},        // Y'_ν  =  Y_{ν−1} − (ν/x)Y_ν
    {"ModifiedBesselI", 1, -1, true, 1}, // I'_ν  =  I_{ν−1} − (ν/x)I_ν
    {"ModifiedBesselK", -1, -1, true, -1},  // K'_ν = −K_{ν−1} − (ν/x)K_ν
};

int rule_index_of(SpecialFunction kind) {
  switch (kind) {
    case SpecialFunction::BesselJ: return 0;
    case SpecialFunction::BesselY: return 1;
    case SpecialFunction::ModifiedBesselI: return 2;
    case SpecialFunction::ModifiedBesselK: return 3;
    default: return -1;
  }
}

// ===== quântico-1d (ITEM-2a): tokens AIRY (ARIDADE 1, sem ordem) ===========================
// DADO CONSTANTE da família: os nós são AiryAi(u)/AiryBi(u) e os derivados declarados
// AiryAiPrime(u)/AiryBiPrime(u). A regra de derivação é a DECLARAÇÃO ESTRUTURAL da identidade
// das funções Airy (mesma filosofia de EDO-008 — a função especial É definida pela própria EDO):
//   d/dt Ai(t)       = AiP(t)
//   d/dt AiP(t)      = t·Ai(t)        // composição: D²Ai(t) = t·Ai(t)
// idênticas para Bi. Nenhuma valor numérico existe ou é publicado aqui (sem face de avaliação:
// ausência honesta — lei da casa). Os tokens Prime vivem SÓ dentro do verificador: a família
// publicada carrega apenas o par base.
std::string_view airy_token(SpecialFunction kind) {
  switch (kind) {
    case SpecialFunction::AiryAi: return "AiryAi";
    case SpecialFunction::AiryBi: return "AiryBi";
    default: return std::string_view();
  }
}

std::string_view airy_prime_token(SpecialFunction kind) {
  switch (kind) {
    case SpecialFunction::AiryAi: return "AiryAiPrime";
    case SpecialFunction::AiryBi: return "AiryBiPrime";
    default: return std::string_view();
  }
}

// Índice do nó Airy: 0=Ai, 1=Bi, 2=Ai', 3=Bi'; −1 se não é nó Airy (aridade 1 obrigatória).
int airy_node_index(const Expression& node) {
  if (!is_custom_function(node) || ast_arg_count(node) != 1) return -1;
  // Local nomeado: Identifier temporario morre ao fim da expressao (string_view dangling,
  // stack-use-after-scope medido sob ASan em math_calculus).
  const Identifier identity = custom_function_name(node);
  const std::string_view name = identity.text();
  if (name == "AiryAi") return 0;
  if (name == "AiryBi") return 1;
  if (name == "AiryAiPrime") return 2;
  if (name == "AiryBiPrime") return 3;
  return -1;
}

SpecialFunction airy_base_kind(int index) {
  if (index == 0) return SpecialFunction::AiryAi;
  if (index == 1) return SpecialFunction::AiryBi;
  return SpecialFunction::None;
}

SpecialFunction kind_at(int index) {
  switch (index) {
    case 0: return SpecialFunction::BesselJ;
    case 1: return SpecialFunction::BesselY;
    case 2: return SpecialFunction::ModifiedBesselI;
    case 3: return SpecialFunction::ModifiedBesselK;
    default: return SpecialFunction::None;
  }
}

std::string_view family_token(int index) {
  if (index < 0 || index > 3) return std::string_view();
  return RULE_TABLE[index].token;
}

bool is_atom_of(const Expression& expression, int index) {
  if (!is_custom_function(expression) || ast_arg_count(expression) != 2) return false;
  return family_token(index) == custom_function_name(expression).text();
}

int atom_family_index(const Expression& expression) {
  for (int index = 0; index < 4; ++index)
    if (is_atom_of(expression, index)) return index;
  return -1;
}

// Tetos defensivos: |offset| além disto é entrada degenerada, não física; orçamento do auditor.
constexpr long long ORDER_OFFSET_CAP = 48;
constexpr unsigned AUDIT_BUDGET = 8192;
constexpr unsigned LAURENT_BUDGET = 512;

// Raiz racional EXATA de g>0 (quadrado perfeito em Q): aproxima em double e VERIFICA ao quadrado
// em aritmética Integer exata; qualquer hesitação ⇒ fracasso honesto (nunca palpite).
std::optional<Integer> integer_square_root(const Integer& value) {
  if (!value.fits_long_long()) return std::nullopt;
  const long long magnitude = value.to_long_long();
  if (magnitude < 0) return std::nullopt;
  long long candidate = static_cast<long long>(static_cast<double>(magnitude) + 0.5);
  while (candidate > 0 && candidate * candidate > magnitude) --candidate;
  while ((candidate + 1) * (candidate + 1) <= magnitude) ++candidate;
  if (candidate * candidate != magnitude) return std::nullopt;
  return Integer(candidate);
}

std::optional<Rational> rational_square_root(const Rational& value) {
  if (value.is_zero() || value.is_negative()) return std::nullopt;
  const auto root_numerator = integer_square_root(value.numerator());
  const auto root_denominator = integer_square_root(value.denominator());
  if (!root_numerator || !root_denominator) return std::nullopt;
  return Rational(*root_numerator, *root_denominator);
}

Rational rational_negate(const Rational& value) {
  return Rational(-value.numerator(), value.denominator());
}

Rational rational_quotient(const Rational& left, const Rational& right) {
  return Rational(left.numerator() * right.denominator(),
                  left.denominator() * right.numerator());
}

Rational rational_plus(const Rational& left, const Rational& right) {
  const Integer cross = left.numerator() * right.denominator() +
                        right.numerator() * left.denominator();
  return Rational(cross, left.denominator() * right.denominator());
}

Expression number_of_rational(const Rational& value) {
  return rational(value.numerator(), value.denominator());
}

// Expoente deslocado por inteiro com aritmética EXATA quando o expoente é racional — evita
// lixo sintático tipo add(-1,-1) que o simplificador da casa NÃO dobra (medido na fase EDO-008).
// [BUG-21] A soma era (p+d)/q — ERRADA para expoente fracionário: shifted(1/2,−1) virava 0/2=0
// ( Nó x^0 contaminava toda a árvore do resíduo de y''+x²y=0). Correto: p+d·q sobre q.
Expression shifted_exponent(const Expression& exponent, long long delta) {
  if (const auto value = exponent.try_rational())
    return number_of_rational(
        rational_plus(*value, Rational(delta)));
  return full_simplify(make_add({exponent, number(delta)}));
}

// ===== Derivação com regra de derivada do descritor =====

// d/dx Z_ν(u) = u'·[s₁·Z_{ν−1}(u) + s₂·(ν/u)·Z_ν(u)] — regra da cadeia sobre o argumento.
Expression atom_chain_rule(const Expression& atom, int index, const Expression& variable) {
  const SpecialRule& rule = RULE_TABLE[index];
  const Expression order = ast_arg_at(atom, 0);
  const Expression argument = ast_arg_at(atom, 1);
  const Expression inner_derivative = special_derivative(argument, variable);
  if (inner_derivative.is_null()) return Expression();
  const Expression shifted =
      special_function(kind_at(index), make_add({order, number(-1)}), argument);
  std::vector<Expression> ratio_factors;
  if (rule.second_sign != 1) ratio_factors.push_back(number(rule.second_sign));
  ratio_factors.insert(ratio_factors.end(), {order, pow(argument, number(-1)), atom});
  std::vector<Expression> rule_terms;
  if (rule.first_sign != 1) rule_terms.push_back(make_mul({number(rule.first_sign), shifted}));
  else rule_terms.push_back(shifted);
  rule_terms.push_back(make_mul(ratio_factors));
  const Expression rule_value = make_add(rule_terms);
  // Coeficiente unitário podado na cadeia: d/dx Z(u) com u'=1 não carrega mul(1,·).
  if (auto unit = inner_derivative.try_rational(); unit && unit->is_one()) return rule_value;
  return make_mul({inner_derivative, rule_value});
}

// Derivada PROVADAMENTE nula (racional zero): permite podar termos do produto/potência.
bool derivative_is_zero(const Expression& derived) {
  const auto value = derived.try_rational();
  return value && value->is_zero();
}

// Regra do produto n-ária: (f₁…f_n)' = Σᵢ fᵢ'·Πⱼ≠ᵢ fⱼ. Qualquer filho sem derivada ⇒ ausência.
Expression product_rule(const std::vector<Expression>& factors, const Expression& variable) {
  std::vector<Expression> terms;
  for (std::size_t i = 0; i < factors.size(); ++i) {
    const Expression own = special_derivative(factors[i], variable);
    if (own.is_null()) return Expression();
    if (derivative_is_zero(own)) continue;   // fᵢ constante: termo nulo não contamina a árvore
    std::vector<Expression> product;
    for (std::size_t j = 0; j < factors.size(); ++j)
      if (j != i) product.push_back(factors[j]);
    product.push_back(own);
    terms.push_back(make_mul(product));
  }
  return terms.empty() ? number(0) : make_add(terms);
}

// Regra da potência geral: (b^e)' = e·b^{e−1}·b' + b^e·ln(b)·e'; ambos sem derivada ⇒ ausência.
Expression power_rule(const Expression& base, const Expression& exponent,
                      const Expression& variable) {
  const Expression base_derivative = special_derivative(base, variable);
  const Expression exponent_derivative = special_derivative(exponent, variable);
  if (base_derivative.is_null() && exponent_derivative.is_null()) return Expression();
  std::vector<Expression> terms;
  if (!base_derivative.is_null() && !derivative_is_zero(base_derivative))
    terms.push_back(make_mul({exponent, pow(base, shifted_exponent(exponent, -1)),
                              base_derivative}));
  if (!exponent_derivative.is_null() && !derivative_is_zero(exponent_derivative))
    terms.push_back(make_mul({pow(base, exponent), log(base), exponent_derivative}));
  return terms.empty() ? number(0) : make_add(terms);
}

// Nó Fn: átomos registrados usam a regra do descritor; demais formas delegam ao differentiate da
// casa (que devolve ausência honesta para o que não conhece — inclusive specials aninhadas).
Expression fn_derivative(const Expression& expression, const Expression& variable) {
  // quântico-1d (ITEM-2a): regras Airy declaradas (cadeia no argumento; unidade podada como na
  // regra de Bessel — d/dx Ai(u) com u'=1 não carrega mul(1,·)).
  const int airy = airy_node_index(expression);
  if (airy >= 0) {
    /* NORMALIZAÇÃO DA CADEIA: o argumento −x chega como mul(-1,x) e a derivada interna sai como
     * add(mul(-1,1)) não-colapsado (medido: y''+xy recusava com árvores cheias de ruído). O termo
     * é canonicalizado por full_simplify — identidade PROVADA pela casa; nulo ⇒ mantém cru
     * (conservador). Nenhuma matemática nova: só spelling limpo para o auditório. */
    const Expression argument = ast_arg_at(expression, 0);
    Expression inner_derivative = special_derivative(argument, variable);
    if (inner_derivative.is_null()) return Expression();
    const Expression inner_cleaned = full_simplify(inner_derivative);
    if (!inner_cleaned.is_null()) inner_derivative = inner_cleaned;
    const bool unit_inner = [&] {
      const auto value = inner_derivative.try_rational();
      return value && value->is_one();
    }();
    if (airy <= 1) {
      // d/dt Ai(t) = AiP(t)  (declaração do PRIMEIRO passo de D²Ai = t·Ai)
      const Expression derived = custom_function(
          Identifier(airy_prime_token(airy_base_kind(airy)), Identifier::Origin::User), {argument});
      const Expression rule_value = unit_inner ? derived : make_mul({inner_derivative, derived});
      const Expression cleaned = full_simplify(rule_value);
      return cleaned.is_null() ? rule_value : cleaned;
    }
    // d/dt AiP(t) = u·Ai(u)·u'  (SEGUNDO passo: composto com o primeiro declara D²Ai = t·Ai)
    const Expression base = custom_function(
        Identifier(airy_token(airy_base_kind(airy - 2)), Identifier::Origin::User), {argument});
    const Expression identity_term = make_mul({argument, base});
    const Expression rule_value = unit_inner ? identity_term
                                             : make_mul({inner_derivative, identity_term});
    const Expression cleaned = full_simplify(rule_value);
    return cleaned.is_null() ? rule_value : cleaned;
  }
  const int index = atom_family_index(expression);
  if (index >= 0) return atom_chain_rule(expression, index, variable);
  return differentiate(expression, variable);
}

// ===== Casamento: leitura Laurent dos coeficientes c_k(x) =====
// Suporta SOMENTE Laurent em x (potências inteiras, coeficientes racionais exatos); qualquer
// outra forma faz o casamento DECLINAR (camada 3: ausência — nunca forçar forma semblante).
// CANONICALIZAÇÃO PRÉ-LEITURA (GAP-AL/SHC-064): potências INTEIRAS aninhadas/triviais
// (pow(pow(x,2),-1), pow(x*1,-2)) denotam o MESMO objeto-matemático de pow(x,e); a leitura
// normaliza a forma antes de parsear. Compostos inteiros valem em R\{0} SEM hipótese extra;
// racional ≠ 1 na base ou expoente fracionário ⇒ ausência honesta (nunca muda o significado).

using LaurentMap = flat_ordered_map<long long, Expression>;   // [MAP-VECTOR] ordem crescente de expoente idêntica

struct LaurentParse {
  bool ok = false;
  LaurentMap terms;
};

// Multiplicação/soma long long SEM wrap-around: estouro ⇒ ausência honesta, jamais rolagem.
bool checked_long_product(long long left, long long right, long long& out) {
  if (left == 0 || right == 0) { out = 0; return true; }
  if (left > 0) {
    if (right > LLONG_MAX / left || right < LLONG_MIN / left) return false;
  } else {
    if (left < LLONG_MIN / right || left > LLONG_MAX / right) return false;
  }
  out = left * right;
  return true;
}

bool checked_long_sum(long long left, long long right, long long& out) {
  if (right > 0 && left > LLONG_MAX - right) return false;
  if (right < 0 && left < LLONG_MIN - right) return false;
  out = left + right;
  return true;
}

// expression == variable^n com n INTEIRO, através de cadeias de potências e produtos triviais:
// x, pow(x,−2), pow(pow(x,2),−1) (=x^(2·−1)), pow(x*1,−2), mul interno x*x (=x²).
// Expoente fracionário ou racional ≠ 1 dentro da base ⇒ false (ausência: fora do som inteiro).
bool integer_x_power(const Expression& expression, const Expression& variable,
                     long long& power, unsigned& budget) {
  if (--budget == 0) return false;
  if (expr_equal(expression, variable)) { power = 1; return true; }
  if (expression.type() == NodeType::Pow) {
    const auto step = ast_arg_at(expression, 1).try_rational();
    if (!step || step->denominator() != Integer{1}) return false;
    if (!step->numerator().fits_long_long()) return false;
    long long base_power = 0;
    if (!integer_x_power(ast_arg_at(expression, 0), variable, base_power, budget)) return false;
    return checked_long_product(base_power, step->numerator().to_long_long(), power);
  }
  if (expression.type() == NodeType::Mul) {
    long long sum = 0;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression part = ast_arg_at(expression, ast_arg_i);
      if (auto value = part.try_rational()) {
        if (*value != Rational{1}) return false;   // racional ≠ 1 na base: não é potência de x
        continue;
      }
      long long part_power = 0;
      if (!integer_x_power(part, variable, part_power, budget)) return false;
      if (!checked_long_sum(sum, part_power, sum)) return false;
    }
    power = sum;
    return true;
  }
  return false;
}

// Fator único: racional dobra o coeficiente; potências INTEIRAS de x (diretas OU canonicamente
// aninhadas) somam expoente; muls aninhados achatam (mul(1,...) folda no coeficiente); demais
// nós (ν, ν², ...) são ÁTOMOS OPACOS que multiplicam o coeficiente — Laurent genuíno em x com
// coeficientes em Q(atomos). Estruturas fora disso (sombras dentro de produto) ⇒ falha honesta.
bool monomial_factor(const Expression& factor, const Expression& variable, Expression& coefficient,
                     long long& exponent, unsigned& budget) {
  if (--budget == 0) return false;
  if (auto value = factor.try_rational()) {
    coefficient = make_mul({coefficient, number_of_rational(*value)});
    return true;
  }
  long long chain_power = 0;
  if (integer_x_power(factor, variable, chain_power, budget)) {
    exponent += chain_power;
    return true;
  }
  if (factor.type() == NodeType::Mul) {
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(factor); ++ast_arg_i) {
      const Expression sub_factor = ast_arg_at(factor, ast_arg_i);
      if (!monomial_factor(sub_factor, variable, coefficient, exponent, budget)) return false;
    }
    return true;
  }
  coefficient = make_mul({coefficient, factor});   // átomo opaco do coeficiente
  return true;
}

bool monomial_of(const Expression& expression, const Expression& variable, Expression& coefficient,
                 long long& exponent, unsigned& budget) {
  if (expression.type() == NodeType::Mul) {
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression factor = ast_arg_at(expression, ast_arg_i);
      if (!monomial_factor(factor, variable, coefficient, exponent, budget)) return false;
    }
    return true;
  }
  return monomial_factor(expression, variable, coefficient, exponent, budget);
}

// Coeficiente nulo de forma PROVADA (racional zero após simplificação): não contamina o suporte.
// Átomo simbólico nunca é descartado — conservador, jamais inventa nulidade.
bool coefficient_is_provably_zero(const Expression& coefficient) {
  const auto value = full_simplify(coefficient).try_rational();
  return value && value->is_zero();
}

LaurentParse laurent_of(const Expression& expression, const Expression& variable) {
  LaurentParse parsed;
  unsigned budget = LAURENT_BUDGET;
  if (expression.type() == NodeType::Add) {
    LaurentMap accumulator;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression term = ast_arg_at(expression, ast_arg_i);
      const LaurentParse part = laurent_of(term, variable);
      if (!part.ok) return LaurentParse();
      for (const auto& entry : part.terms) {
        const auto slot = accumulator.find(entry.first);
        // Coeficientes do MESMO expoente se SOMAM (axiomas do anel): canonicalização pré-
        // Laurent nunca descarta termo (add(c·x^e, d·x^e) = (c+d)·x^e).
        if (slot == accumulator.end()) {
          accumulator.emplace(entry.first, entry.second);
        } else {
          slot->second = make_add({slot->second, entry.second});
        }
      }
    }
    parsed.ok = true;
    parsed.terms = accumulator;
    return parsed;
  }
  Expression coefficient{number(1)};
  long long exponent = 0;
  if (!monomial_of(expression, variable, coefficient, exponent, budget)) return LaurentParse();
  if (!coefficient_is_provably_zero(coefficient)) parsed.terms[exponent] = coefficient;
  parsed.ok = true;
  return parsed;
}

// Multiplica por x^{shift}/lead: moniza a equação dividindo pelos coeficientes (válida onde
// c₂≠0 — o resíduo final é provado sobre os coeficientes ORIGINAIS, então isso é só proposta).
LaurentMap laurent_scaled(const LaurentMap& source, const Expression& factor, long long shift) {
  LaurentMap scaled;
  for (const auto& entry : source)
    if (!coefficient_is_provably_zero(entry.second))
      scaled[entry.first + shift] = make_mul({factor, entry.second});
  return scaled;
}

// ===== Casamento em camadas 1+2: proposta paramétrica (peso a, multiplicador b, mudança c) =====

struct MatchProposal {
  bool ok = false;
  int first = -1;             // índice na RULE_TABLE (par contíguo: primeiro e segundo=+1)
  Rational weight{1};         // expoente a de x^a
  Rational multiplier{1};     // b do argumento b·x^c
  Rational power{1};          // expoente c
  Expression argument;        // u = b·x^c construída (preenchida pelo chamador)
};

// Argumento b·x^c COM A VARIÁVEL sempre presente: b=c=1 ⇒ x puro; b≠1, c=1 ⇒ b·x (não só b!).
Expression build_argument(const Expression& variable, const Rational& multiplier,
                          const Rational& power) {
  if (multiplier == Rational{1} && power == Rational{1}) return variable;
  std::vector<Expression> parts;
  if (!(multiplier == Rational{1})) parts.push_back(number_of_rational(multiplier));
  if (power == Rational{1}) parts.push_back(variable);
  else parts.push_back(pow(variable, number_of_rational(power)));
  return make_mul(parts);
}

// Valor RACIONAL de um coeficiente Laurent (Q puro exigido pela forma; átomos ⇒ recusa honesta).
std::optional<Rational> rational_coefficient(const Expression& coefficient) {
  if (auto value = coefficient.try_rational()) return value;
  return full_simplify(coefficient).try_rational();
}

// Lê P=p₁/p₂ e Q=q₀/p₂ (já monizados) e propõe (a,b,c,família) da identidade algébrica
//   P = (1−2a)/x,   Q = ±(bc)²·x^{2c−2} + (a²−c²ν²)/x².
// A CONSISTÊNCIA de δ=a²−c²ν² NÃO é checada aqui: pertence ao resíduo (provar ou ausentar).
// Termo quadrático de Q (expoente do x^{2c−2} + coeficiente): único fora de x^{-2}, ou nada.
std::optional<std::pair<long long, Expression>> square_term_of(const LaurentMap& q_map) {
  std::optional<std::pair<long long, Expression>> square;
  for (const auto& entry : q_map) {
    if (entry.first == -2) continue;             // termo de δ vive em x^{-2}
    if (square) return std::nullopt;             // suporte ⊆ {2c−2, −2}: um só quadrático
    square = std::make_pair(entry.first, entry.second);
  }
  return square;
}

MatchProposal match_parametric(const LaurentMap& p_map, const LaurentMap& q_map) {
  MatchProposal proposal;
  // P = α/x com α racional; P VAZIO é legítimo (α=0 ⇒ peso a=1/2, camada x^a).
  Rational alpha{0};
  if (!p_map.empty()) {
    if (p_map.size() != 1 || p_map.count(-1) == 0) return proposal;   // exige P = α/x exato
    const auto alpha_value = rational_coefficient(p_map.at(-1));
    if (!alpha_value) return proposal;
    alpha = *alpha_value;
  }
  proposal.weight = rational_quotient(rational_plus(Rational{1}, rational_negate(alpha)),
                                      Rational{2});
  const auto square = square_term_of(q_map);
  if (!square) return proposal;                 // Q sem quadrático: fora da classe
  const auto square_value = rational_coefficient(square->second);
  if (!square_value || square_value->is_zero()) return proposal;
  const auto root = rational_square_root(
      square_value->is_negative() ? rational_negate(*square_value) : *square_value);
  if (!root) return proposal;                        // |g| não é quadrado perfeito em Q
  proposal.first = square_value->is_negative() ? 2 : 0;   // pares {I,K}={2,3}, {J,Y}={0,1}
  proposal.power = Rational(square->first + 2, 2);        // c = (2c−2+2)/2 — UMA divisão
  proposal.multiplier = rational_quotient(*root, proposal.power);
  proposal.ok = true;
  return proposal;
}

}  // namespace

// ===== Superfície pública (adições EDO-008 em ode_exact.hpp) =====

const char* special_function_name(SpecialFunction kind) {
  // quântico-1d (ITEM-2a): nomes Airy fora da tabela de Bessel (ARIDADE 1, sem ordem).
  const auto airy = airy_token(kind);
  if (!airy.empty()) return airy.data();
  const int index = rule_index_of(kind);
  static const char* names[] = {"none", "BesselJ", "BesselY", "ModifiedBesselI", "ModifiedBesselK"};
  return names[index + 1];
}

Expression special_function(SpecialFunction kind, const Expression& order,
                            const Expression& argument) {
  const int index = rule_index_of(kind);
  if (index < 0 || order.is_null() || argument.is_null()) return Expression();
  const Identifier name{family_token(index), Identifier::Origin::User};
  return custom_function(name, {order, argument});
}

// quântico-1d (ITEM-2a): fábrica AIRY de aridade 1 — SOMENTE AiryAi/AiryBi; demais kinds e
// argumento nulo devolvem Expressão nula (ausência tipada, nunca palpite).
Expression airy_function(SpecialFunction kind, const Expression& argument) {
  const auto token = airy_token(kind);
  if (token.empty() || argument.is_null()) return Expression();
  return custom_function(Identifier(token, Identifier::Origin::User), {argument});
}

bool is_special_function(const Expression& expression) {
  return atom_family_index(expression) >= 0;
}

SpecialFunction special_function_kind(const Expression& expression) {
  return kind_at(atom_family_index(expression));
}

Expression special_derivative(const Expression& expression, const Expression& variable) {
  if (expression.is_null() || variable.is_null()) return Expression();
  switch (expression.type()) {
    case NodeType::Rational:
    case NodeType::Constant:
      return number(0);
    case NodeType::Symbol: {
      const auto identity = expression.try_symbol_identity();
      const auto target = variable.try_symbol_identity();
      return (identity && target && *identity == *target) ? number(1) : number(0);
    }
    case NodeType::Add: {
      std::vector<Expression> terms;
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
        const Expression term = ast_arg_at(expression, ast_arg_i);
        const Expression derived = special_derivative(term, variable);
        if (derived.is_null()) return Expression();
        terms.push_back(derived);
      }
      return make_add(terms);
    }
    case NodeType::Mul:
      return product_rule(expression.args(), variable);
    case NodeType::Pow:
      return power_rule(ast_arg_at(expression, 0), ast_arg_at(expression, 1), variable);
    case NodeType::Fn:
      return fn_derivative(expression, variable);
    default:
      return Expression();   // Lambda/Derivative/...: ausência tipada
  }
}

namespace special {
namespace {

// ===== Verificador de resíduo: normalização de ordens + coleta + prova de coeficientes =====

struct AtomKey {
  int rule;
  Expression argument;
  long long offset;
};

struct AtomKeyLess {
  bool operator()(const AtomKey& left, const AtomKey& right) const {
    if (left.rule != right.rule) return left.rule < right.rule;
    if (left.offset != right.offset) return left.offset < right.offset;
    return structural_less(left.argument, right.argument);
  }
};

struct DistributeCtx {
  unsigned spent = 0;
  bool ok = true;
};

// Distribuição recursiva sobre somas (axiomas do anel): o expand da casa trata átomos
// personalizados como OPACOS (medido na fase EDO-008), então o auditor carrega a própria
// expansão com teto determinístico — estouro ⇒ ok=false (ausência tipada, jamais palpite).
void distribute_sum(const Expression& expression, std::vector<Expression>& terms,
                    DistributeCtx& ctx) {
  if (!ctx.ok) return;
  if (expression.type() == NodeType::Add) {
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression term = ast_arg_at(expression, ast_arg_i);
      distribute_sum(term, terms, ctx);
    }
    return;
  }
  if (expression.type() != NodeType::Mul) {
    terms.push_back(expression);
    return;
  }
  std::vector<std::vector<Expression>> factor_terms;
  bool single_term_each = true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
    const Expression factor = ast_arg_at(expression, ast_arg_i);
    std::vector<Expression> expanded;
    distribute_sum(factor, expanded, ctx);
    if (expanded.size() != 1) single_term_each = false;
    factor_terms.push_back(expanded);
  }
  if (single_term_each) {
    terms.push_back(expression);   // produto sem somas visíveis: o coletor fatia os fatores
    return;
  }
  std::vector<Expression> partial{number(1)};
  for (const auto& factor : factor_terms) {
    std::vector<Expression> merged;
    for (const Expression& prefix : partial)
      for (const Expression& choice : factor) {
        merged.push_back(make_mul({prefix, choice}));
        if (++ctx.spent > AUDIT_BUDGET) { ctx.ok = false; return; }
      }
    partial.swap(merged);
  }
  for (const Expression& product : partial) terms.push_back(product);
}

struct AuditState {
  Expression parameter;
  Assumptions domain;   // hipótese x>0 da família publicada: entra na prova de coeficientes
  flat_ordered_map<AtomKey, std::vector<Expression>, AtomKeyLess> buckets;   // [MAP-VECTOR]
  std::vector<Expression> strays;   // partes sem átomo especial: também precisam ser ZERO
  unsigned budget = AUDIT_BUDGET;
  bool ok = true;
};

// Offset inteiro k de `order` relativo ao parâmetro (order = param + k); fora ⇒ falha honesta.
std::optional<long long> order_offset(const Expression& order, const Expression& parameter) {
  const Expression delta = full_simplify(make_add({order, -parameter}));
  const auto value = delta.try_rational();
  if (!value || value->denominator() != Integer{1}) return std::nullopt;
  if (!value->numerator().fits_long_long()) return std::nullopt;
  const long long offset = value->numerator().to_long_long();
  if (offset < -ORDER_OFFSET_CAP || offset > ORDER_OFFSET_CAP) return std::nullopt;
  return offset;
}

// Coeficiente da recorrência em nível m: c(m) = 2·(param+m)/u — (param+m) passa pelo
// full_simplify local para não entrarem add(nu,0)/add(nu,-1) não-colapsados nos baldes.
Expression recurrence_coefficient(long long level, const Expression& parameter,
                                  const Expression& argument) {
  return make_mul({number(2), full_simplify(make_add({parameter, number(level)})),
                   pow(argument, number(-1))});
}

// Colapso de Z_{param+k} na janela {Z_param, Z_{param+1}} via a recorrência da família.
// Com âncora m (nível da recorrência) e subindo (k<0) ou descendo (k≥2), as formas se unificam:
//   soma (J,Y):      sobe Z_k = c·Z_{k+1} − Z_{k+2};  desce Z_k = c·Z_{k−1} − Z_{k−2}
//   diferença (I,K): sobe Z_k = rs·c·Z_{k+1} + Z_{k+2};  desce Z_k = Z_{k−2} − rs·c·Z_{k−1}
// Cada linha é a recorrência Z_{m−1}±Z_{m+1}=rs·c(m)·Z_m resolvida para Z_k (álgebra exata).
std::vector<std::pair<long long, Expression>> reduce_order(
    long long offset, const Expression& parameter, const Expression& argument, int index,
    unsigned depth, unsigned& budget) {
  if (offset >= 0 && offset <= 1) return {{offset, number(1)}};
  if (depth == 0 || --budget == 0) return {};
  const SpecialRule& rule = RULE_TABLE[index];
  const bool ascending = offset < 0;
  const long long anchor = ascending ? offset + 1 : offset - 1;
  const long long free_offset = ascending ? offset + 2 : offset - 2;
  Expression coefficient = recurrence_coefficient(anchor, parameter, argument);
  const bool negate = rule.difference && (ascending ? rule.rec_sign < 0 : rule.rec_sign > 0);
  if (negate) coefficient = make_mul({number(-1), coefficient});
  const Expression free_sign = number(rule.difference ? 1 : -1);
  std::vector<std::pair<long long, Expression>> reduced;
  for (const auto& step : std::vector<std::pair<long long, Expression>>{
           {anchor, coefficient}, {free_offset, free_sign}}) {
    for (auto& term :
         reduce_order(step.first, parameter, argument, index, depth - 1, budget))
      reduced.push_back({term.first, make_mul({term.second, step.second})});
  }
  return reduced;
}

void push_bucket(AuditState& state, int index, const Expression& argument, long long offset,
                 const Expression& coefficient) {
  AtomKey key{index, argument, offset};
  state.buckets[key].push_back(coefficient);
}

// Um termo do resíduo: separa fatores opacos (constantes C#, pesos x^a, potências restantes)
// dos átomos Z; cada átomo colapsa na janela e seu coeficiente entra no balde correspondente.
// Achatamento RECURSIVO de Mul: a casa aninha produtos em vez de achatar — sem isto os átomos
// ficariam opacos dentro de fatores Mul e o coletor veria apenas "strays" (medido na fase).
void flatten_mul_factors(const Expression& expression, std::vector<Expression>& factors) {
  if (expression.type() == NodeType::Mul) {
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression factor = ast_arg_at(expression, ast_arg_i);
      flatten_mul_factors(factor, factors);
    }
    return;
  }
  if (auto value = expression.try_rational()) {
    if (value->is_one()) return;   // unidade podada: coeficientes menores, prova mais fácil
  }
  factors.push_back(expression);
}

// Classifica os fatores achatados de um termo: átomos Z registrados vs fatores opacos.
void split_term_factors(const std::vector<Expression>& factors,
                        std::vector<Expression>& plain,
                        std::vector<std::pair<int, Expression>>& atoms) {
  for (const Expression& factor : factors) {
    const int index = atom_family_index(factor);
    if (index >= 0) atoms.push_back({index, factor});
    else plain.push_back(factor);
  }
}

void audit_term(const Expression& term, AuditState& state) {
  std::vector<Expression> factors;
  flatten_mul_factors(term, factors);
  std::vector<Expression> plain;
  std::vector<std::pair<int, Expression>> atoms;
  split_term_factors(factors, plain, atoms);
  if (atoms.empty()) {
    state.strays.push_back(term);
    return;
  }
  const Expression plain_product = plain.empty() ? number(1) : make_mul(plain);
  for (const auto& atom_entry : atoms) {
    const int index = atom_entry.first;
    const Expression& atom = atom_entry.second;
    const auto offset = order_offset(ast_arg_at(atom, 0), state.parameter);
    if (!offset) {
      state.ok = false; return;
    }
    auto collapsed =
        reduce_order(*offset, state.parameter, ast_arg_at(atom, 1), index, 64, state.budget);
    if (collapsed.empty()) {
      state.ok = false; return;
    }
    for (const auto& term_at_window : collapsed)
      push_bucket(state, index, ast_arg_at(atom, 1), term_at_window.first,
                  make_mul({term_at_window.second, plain_product}));
  }
}

// Prova de zero de um coeficiente coletado: full_simplify puro; expand como segunda chance
// (distributividade sobre produtos mistos); depois o MESMO par sob a hipótese de domínio x>0 —
// identidades com ramo (expoentes fracionários) só valem lá. [BUG-23] Composições profundas de
// peso×mudança fracionária NÃO fecham numa única passagem (medição: balde do resíduo de y''+xy=0
// exige uma segunda rodada simplify↔expand sob o domínio): ponto-fixo ACOTADO de até 3 rodadas
// dobradas. Sound: só aceita igualdade ESTRUTURAL a 0 e cada round reusa exclusivamente as
// candidatas existentes (sem nova verdade canônica); controles negativos (δ incoêrente, ν
// simbólico) seguem não-fechando em qualquer rodada.
constexpr int PROOF_ZERO_EXTRA_ROUNDS = 3;

bool proof_zero(const Expression& coefficient, const Assumptions& domain) {
  const Expression simplified = full_simplify(coefficient);
  if (expr_equal(simplified, number(0))) return true;
  if (expr_equal(full_simplify(expand(simplified)), number(0))) return true;
  Expression assumed = full_simplify(coefficient, domain);
  for (int round = 0; round <= PROOF_ZERO_EXTRA_ROUNDS && !assumed.is_null(); ++round) {
    if (expr_equal(assumed, number(0))) return true;
    assumed = full_simplify(expand(assumed), domain);
    if (expr_equal(assumed, number(0))) return true;
    assumed = full_simplify(assumed, domain);
  }
  return false;
}

bool audit_proven(const AuditState& state) {
  if (!state.ok) return false;
  for (const auto& entry : state.buckets) {
    Expression total = entry.second[0];
    for (std::size_t i = 1; i < entry.second.size(); ++i)
      total = make_add({total, entry.second[i]});
    if (!proof_zero(total, state.domain)) {
      return false;
    }
  }
  for (const Expression& stray : state.strays)
    if (!proof_zero(stray, state.domain)) {
      return false;
    }
  return true;
}

// Resíduo da equação ORIGINAL (coeficientes não monizados) sobre a família publicada:
// y' e y'' pela regra do descritor; EXPANDIDO (produtos abertos sobre somas — o coletor
// trabalha em forma distribuída) e então colapsado na janela e provado zero.
bool residual_audit_proven(const Expression& family, const OdeSpec& spec,
                           const Expression& variable) {
  AuditState state;
  state.parameter = spec.parameter;
  state.domain = Assumptions().with(greater(variable, number(0)));
  const Expression first = special_derivative(family, variable);
  const Expression second = special_derivative(first, variable);
  if (first.is_null() || second.is_null()) {
    return false;
  }
  std::vector<Expression> residual_terms;
  residual_terms.push_back(make_mul({spec.coeffs[0], family}));
  residual_terms.push_back(make_mul({spec.coeffs[1], first}));
  residual_terms.push_back(make_mul({spec.coeffs[2], second}));
  DistributeCtx ctx;
  std::vector<Expression> terms;
  distribute_sum(make_add(residual_terms), terms, ctx);
  if (!ctx.ok) {
    return false;
  }
  for (const Expression& term : terms) audit_term(term, state);
  return audit_proven(state);
}

// ===== Constantes frescas C#k (mesmo gerador da casa; escopo livre de colisões) =====

void collect_special_ids(const Expression& expression, std::vector<Identifier>& out) {
  if (!expression) return;
  if (auto identity = expression.try_symbol_identity()) {
    if (std::find(out.begin(), out.end(), *identity) == out.end()) out.push_back(*identity);
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
    const Expression argument = ast_arg_at(expression, ast_arg_i);
    collect_special_ids(argument, out);
  }
}

// O nó menciona a identidade-símbolo alvo em qualquer profundidade? Guard da classe paramétrica:
// K dependente de x está FORA (a cadeia do resíduo deriva potências de K como constantes).
bool mentions_identity(const Expression& node, const Expression& target) {
  if (!node || !target) return false;
  const auto own = node.try_symbol_identity();
  const auto wanted = target.try_symbol_identity();
  if (own && wanted && *own == *wanted) return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression argument = ast_arg_at(node, ast_arg_i);
    if (mentions_identity(argument, target)) return true;
  }
  return false;
}

std::vector<std::pair<Identifier, Expression>> special_constants(
    const std::vector<Expression>& scope, unsigned long long count) {
  std::vector<Identifier> taken;
  for (const Expression& item : scope) collect_special_ids(item, taken);
  IdentifierGenerator generator(Identifier("C", Identifier::Origin::Generated), 1);
  std::vector<std::pair<Identifier, Expression>> constants;
  for (unsigned long long i = 0; i < count; ++i) {
    Identifier candidate = generator.generate();
    while (std::find(taken.begin(), taken.end(), candidate) != taken.end()) {
      generator = generator.advance();
      candidate = generator.generate();
    }
    taken.push_back(candidate);
    constants.emplace_back(candidate, symbol(candidate));
  }
  return constants;
}

}  // namespace

// ===== Orquestração da classe SpecialODE =====

// Validação estrutural da entrada: ordem 2 homogênea com 3 coeficientes e PARÂMETRO presente.
FailureKind special_input_failure(const OdeSpec& spec) {
  if (!spec.parameter) return FailureKind::InvalidArgument;
  if (!spec.qx.is_null()) return FailureKind::NotSupported;   // não-homogênea: fora deste lote
  if (spec.coeffs.size() != 3) return FailureKind::InvalidArgument;
  return FailureKind::None;
}

// ===== quântico-1d (ITEM-2a) — camada AIRY da classe SpecialODE =============================
// Formas casadas (Laurent já lido por monic_system):
//   y'' − x·y = 0  ⇒  C₁·AiryAi(x) + C₂·AiryBi(x)
//   y'' + x·y = 0  ⇒  C₁·AiryAi(−x) + C₂·AiryBi(−x)
// PROVA: o resíduo da equação ORIGINAL é derivado com as regras DECLARADAS do descritor Airy
// (composição D²Ai(u)=u·Ai(u)) e auditado por baldes estruturais: cada termo contribui com seu
// coeficiente no balde do átomo Airy correspondente; só publica se TODOS os baldes canonicalizam
// a zero (proof_zero — mesma disciplina do auditor de Bessel). Sem prova ⇒ ResourceLimit.
struct AiryBucketKey {
  int node;
  Expression argument;
};

struct AiryBucketKeyLess {
  bool operator()(const AiryBucketKey& left, const AiryBucketKey& right) const {
    if (left.node != right.node) return left.node < right.node;
    return structural_less(left.argument, right.argument);
  }
};

// Derivada n-ésima pela regra do descritor (nula ⇒ ausência tipada propagada).
Expression nth_special_power(const Expression& family, const Expression& variable,
                            long long order) {
  Expression current = family;
  for (long long k = 0; k < order; ++k) {
    current = special_derivative(current, variable);
    if (current.is_null()) return current;
  }
  return current;
}

// Contém átomo Airy em profundidade (factores opacos com átomos dentro vazam do auditório —
// melhor RECUSA honesta do que.bucket errado).
bool contains_airy_node(const Expression& node) {
  if (!node) return false;
  if (airy_node_index(node) >= 0) return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression argument = ast_arg_at(node, ast_arg_i);
    if (contains_airy_node(argument)) return true;
  }
  return false;
}

// ===== Dobra de cadeia de potências no auditório (roadmap passo 4 — escala paramétrica) =====
// REWRITES (identidades de potências da MESMA família que o simplify da casa já publica sem
// hipótese — medido em probe desta missão: pow(pow(k,1/3),3) canonicaliza para k):
//   R1: pow(pow(b,e₁),e₂) ⇒ pow(b, e₁·e₂)  com expoentes racionais EXATOS (aritmética Integer);
//   R2: fatores com MESMA base e ao menos um expoente fracionário fundem somando expoentes
//       (k^(1/3)·k^(2/3) ⇒ k); soma 0 ⇒ unidade podada; soma 1 ⇒ base.
// Por que existe: o simplify da casa NÃO funde potências separadas por átomo opaco em soma
// (medido: emperra em mul(-1,k^(1/3),k^(2/3),AiryAi(..),x)); sem a dobra o balde do resíduo de
// y''+k·x·y=0 não fecha e a publicação morre em ResourceLimit honesto — capacidade real,
// portão intacto. CONSERVADOR: expoente não-racional ou orçamento estourado ⇒ monômio preservado
// íntegro; a prova final continua sendo proof_zero (igualdade estrutural a zero).
Expression flatten_nested_power(const Expression& factor) {
  if (factor.type() != NodeType::Pow) return factor;
  const Expression base = ast_arg_at(factor, 0);
  if (base.type() != NodeType::Pow) return factor;
  const auto inner_exponent = ast_arg_at(base, 1).try_rational();
  const auto outer_exponent = ast_arg_at(factor, 1).try_rational();
  if (!inner_exponent || !outer_exponent) return factor;
  const Integer numerator = inner_exponent->numerator() * outer_exponent->numerator();
  const Integer denominator = inner_exponent->denominator() * outer_exponent->denominator();
  return make_pow(ast_arg_at(base, 0), rational(numerator, denominator));
}

// Dobra R1+R2 sobre somas/produtos; demais nós passam inteiros. Budget determinístico: estouro
// devolve o original (ausência de capacidade de prova ≠ palpite — lei da casa).
Expression fold_power_expression(const Expression& expression, unsigned& budget) {
  if (--budget == 0) return expression;
  if (expression.type() == NodeType::Add) {
    std::vector<Expression> terms;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression term = ast_arg_at(expression, ast_arg_i);
      terms.push_back(fold_power_expression(term, budget));
    }
    return make_add(terms);
  }
  if (expression.type() != NodeType::Mul)
    return flatten_nested_power(expression);
  std::vector<Expression> factors;
  flatten_mul_factors(expression, factors);   // achata Muls aninhados e poda a unidade
  for (Expression& factor : factors) factor = flatten_nested_power(factor);
  // Grupos de mesma base com ≥2 membros de expoente racional; só mexe se algum expoente é
  // FRACIONÁRIO (grupos puramente inteiros ficam intactos: forma vigente não muda).
  std::vector<bool> consumed(factors.size(), false);
  std::vector<Expression> kept;
  for (std::size_t i = 0; i < factors.size(); ++i) {
    if (consumed[i]) continue;
    if (factors[i].type() != NodeType::Pow) { kept.push_back(factors[i]); continue; }
    const auto exponent_i = ast_arg_at(factors[i], 1).try_rational();
    if (!exponent_i) { kept.push_back(factors[i]); continue; }
    const Expression base = ast_arg_at(factors[i], 0);
    Rational sum = *exponent_i;
    bool fractional = exponent_i->denominator() != Integer{1};
    std::size_t members = 1;
    for (std::size_t j = i + 1; j < factors.size(); ++j) {
      if (consumed[j] || factors[j].type() != NodeType::Pow) continue;
      if (!expr_equal(base, ast_arg_at(factors[j], 0))) continue;
      const auto exponent_j = ast_arg_at(factors[j], 1).try_rational();
      if (!exponent_j) continue;
      sum = rational_plus(sum, *exponent_j);
      fractional = fractional || exponent_j->denominator() != Integer{1};
      consumed[j] = true;
      ++members;
    }
    if (members < 2 || !fractional) {
      kept.push_back(factors[i]);
      continue;
    }
    if (sum.is_zero()) continue;   // expoentes cancejam: fator unitário podado
    if (sum == Rational{1}) {
      kept.push_back(base);
    } else {
      kept.push_back(make_pow(base, number_of_rational(sum)));
    }
  }
  return kept.empty() ? number(1) : make_mul(kept);
}

bool airy_residual_proven(const Expression& family, const OdeSpec& spec,
                          const Expression& variable) {
  const Expression first = special_derivative(family, variable);
  const Expression second = special_derivative(first, variable);
  if (first.is_null() || second.is_null()) return false;
  // Resíduo da equação ORIGINAL: Σ coeffs[k]·y^(k). Coeficientes PROVADAMENTE nulos são podados
  // na construção (medido em y''+xy: o termo mul(0,y') vazava como stray com átomos internos e
  // travava o auditório; poda é identidade do anel, não decisão nova).
  std::vector<Expression> residual_terms;
  for (std::size_t k = 0; k < spec.coeffs.size(); ++k) {
    if (coefficient_is_provably_zero(spec.coeffs[k])) continue;
    const Expression derived = nth_special_power(family, variable, static_cast<long long>(k));
    if (derived.is_null()) return false;
    residual_terms.push_back(make_mul({spec.coeffs[k], derived}));
  }
  DistributeCtx ctx;
  std::vector<Expression> terms;
  /* EXPANSÃO DISTRIBUTIVA PRÉVIA (identidade pura do anel): o distribute_sum local deixa somas
   * aninhadas dentro de Mul como fatores opacos (medido em y''+xy: o termo d²[Ai(−x)] chegava
   * embrulhado e o balde via coeficiente incompleto). expand da casa achata tudo; o laço abaixo
   * recusa honestamente qualquer átomo que ainda sobreviver dentro de fator opaco. */
  const Expression expanded = expand(make_add(residual_terms));
  distribute_sum(expanded.is_null() ? make_add(residual_terms) : expanded, terms, ctx);
  if (!ctx.ok) return false;
  /* SEGUNDA PASSADA DISTRIBUTIVA (passo 4): distribute_sum preserva o produto INTACTO quando
   * cada fator expande para UM termo — mas um fator ADD de termo único (add(mul(...)))
   * sobrevive como nó opaco com átomo Airy dentro (medido: d²[Ai(−k^(1/3)x)] chega embrulhado
   * mesmo após o expand da casa). Redistribuir os termos coletados é axioma do anel (sem nova
   * matemática): add(t) ≡ t é descascado e qualquer MUDANÇA DE FORMA de fator conta como soma
   * visível (o contador de tamanho sozinho não detecta o add unitário). Estouro ⇒ ausência. */
  {
    std::function<void(const Expression&, std::vector<Expression>&, DistributeCtx&)> redistribute;
    redistribute = [&](const Expression& expression, std::vector<Expression>& terms,
                       DistributeCtx& ctx) {
      if (!ctx.ok) return;
      if (expression.type() == NodeType::Add) {
        if (ast_arg_count(expression) == 1u) { redistribute(ast_arg_at(expression, 0), terms, ctx); return; }   // add(t) ≡ t
        for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i)
          redistribute(ast_arg_at(expression, ast_arg_i), terms, ctx);
        return;
      }
      if (expression.type() != NodeType::Mul) { terms.push_back(expression); return; }
      std::vector<std::vector<Expression>> factor_terms;
      bool single_term_each = true;
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
        const Expression factor = ast_arg_at(expression, ast_arg_i);
        std::vector<Expression> expanded;
        redistribute(factor, expanded, ctx);
        if (expanded.size() != 1u || !expr_equal(expanded[0], factor))
          single_term_each = false;
        factor_terms.push_back(std::move(expanded));
        if (!ctx.ok) return;
      }
      if (single_term_each) { terms.push_back(expression); return; }
      std::vector<Expression> partial{number(1)};
      for (const auto& factor : factor_terms) {
        std::vector<Expression> merged;
        for (const Expression& prefix : partial)
          for (const Expression& choice : factor) {
            merged.push_back(make_mul({prefix, choice}));
            if (++ctx.spent > AUDIT_BUDGET) { ctx.ok = false; return; }
          }
        partial.swap(merged);
      }
      for (const Expression& product : partial) terms.push_back(product);
    };
    std::vector<Expression> redistributed;
    DistributeCtx ctx2;
    for (const Expression& term : terms) redistribute(term, redistributed, ctx2);
    if (!ctx2.ok) return false;
    terms.swap(redistributed);
  }
  flat_ordered_map<AiryBucketKey, std::vector<Expression>, AiryBucketKeyLess> buckets;   // [MAP-VECTOR]
  std::vector<Expression> strays;
  for (const Expression& term : terms) {
    std::vector<Expression> factors;
    flatten_mul_factors(term, factors);
    std::vector<Expression> plain;
    std::vector<std::pair<int, Expression>> atoms;
    for (const Expression& factor : factors) {
      const int node = airy_node_index(factor);
      if (node >= 0) atoms.push_back({node, factor});
      else if (contains_airy_node(factor)) return false;   // átomo sob estrutura opaca: ausência
      else plain.push_back(factor);
    }
    if (atoms.empty()) {
      strays.push_back(term);   // parte sem átomo Airy também precisa ser ZERO
      continue;
    }
    const Expression plain_product = plain.empty() ? number(1) : make_mul(plain);
    for (const auto& atom : atoms)
      buckets[AiryBucketKey{atom.first, ast_arg_at(atom.second, 0)}].push_back(plain_product);
  }
  /* Prova de zero do balde: primeiro o portão VIGENTE (proof_zero puro — comportamento histórico
   * intacto); segunda chance com a dobra de cadeia de potências (passo 4): necessária quando o
   * coeficiente carrega potências fracionárias de parâmetro simbólico separadas por átomos
   * opacos. A dobra só ADICIONA capacidade de prova; nenhuma prova existente depende dela. */
  auto coefficient_is_zero = [](const Expression& coefficient) {
    if (proof_zero(coefficient, Assumptions())) return true;
    unsigned budget = LAURENT_BUDGET;
    return proof_zero(fold_power_expression(coefficient, budget), Assumptions());
  };
  for (const auto& entry : buckets) {
    Expression total = entry.second[0];
    for (std::size_t i = 1; i < entry.second.size(); ++i)
      total = make_add({total, entry.second[i]});
    if (!coefficient_is_zero(total)) return false;
  }
  for (const Expression& stray : strays)
    if (!coefficient_is_zero(stray)) return false;
  
  return true;
}

// Moniza: exige c₂ = r·x^m (r≠0) e devolve P=p₁/p₂, Q=q₀/p₂ como Laurent escalado.
// (Só proposta: o resíduo final é provado sobre os coeficientes ORIGINAIS.)
bool monic_system(const OdeSpec& spec, const Expression& variable, LaurentMap& p_map,
                  LaurentMap& q_map) {
  const LaurentParse leading = laurent_of(spec.coeffs[2], variable);
  const LaurentParse first_order = laurent_of(spec.coeffs[1], variable);
  const LaurentParse zeroth_order = laurent_of(spec.coeffs[0], variable);
  if (!leading.ok || !first_order.ok || !zeroth_order.ok) return false;
  if (leading.terms.size() != 1) return false;
  const auto entry = leading.terms.begin();
  const auto lead_value = rational_coefficient(entry->second);
  if (!lead_value || lead_value->is_zero()) return false;
  const Expression factor = rational_quotient(Rational{1}, *lead_value) == Rational{1}
                                ? number(1)
                                : number_of_rational(rational_quotient(Rational{1}, *lead_value));
  p_map = laurent_scaled(first_order.terms, factor, -entry->first);
  q_map = laurent_scaled(zeroth_order.terms, factor, -entry->first);
  return true;
}

// Fator de peso x^a (a=0 ⇒ sem fator; a racional arbitrário mantém-se exato).
Expression weight_factor(const Expression& variable, const Rational& weight) {
  if (weight.is_zero()) return Expression();
  return pow(variable, number_of_rational(weight));
}

// Família x^a·{C₁Z_ν(u) + C₂Z2_ν(u)} com constantes frescas publicadas em ordem determinística.
Expression assemble_family(const MatchProposal& proposal, const OdeSpec& spec,
                           const Expression& variable, std::vector<Identifier>& names) {
  const Expression weight = weight_factor(variable, proposal.weight);
  const auto constants = special_constants({spec.coeffs[0], spec.coeffs[1], spec.coeffs[2],
                                            spec.parameter},
                                           2);
  names.push_back(constants[0].first);
  names.push_back(constants[1].first);
  auto basis_term = [&](int index) {
    const Expression atom =
        special_function(kind_at(index), spec.parameter, proposal.argument);
    return weight.is_null() ? atom : make_mul({weight, atom});
  };
  std::vector<Expression> family_terms;
  family_terms.push_back(make_mul({constants[0].second, basis_term(proposal.first)}));
  family_terms.push_back(make_mul({constants[1].second, basis_term(proposal.first + 1)}));
  return make_add(family_terms);
}

// Camada AIRY sem PARÂMETRO (aridade 1). devolve shape_matched para o chamador decidir entre
// publicar/recusa-airy e o contrato anterior (InvalidArgument fora da forma).
// ROADMAP PASSO 4 (escala paramétrica aprovada pelo dono): além das formas literais ±x, aceita
//   y'' + K·x·y = 0  ⇒  y = C₁·AiryAi(−K^(1/3)·x) + C₂·AiryBi(−K^(1/3)·x)   com K simbólico.
// Os três condicionantes amarrados na arbitragem:
//   (a) nonzero(K) publicado append-only em conditions (a base colapsaria se K=0);
//   (b) K PROVADAMENTE nulo nunca entra aqui — o degenerado pertence ao CAS separado y''=0;
//   (c) ramos da potência fracionária preservados honestamente: pow(K,1/3) permanece como nó
//       EXATO da raiz canônica (principal), jamais avaliado nem promovido (docs/quantico_1d.md).
SymbolicOdeResult solve_airy_layer(const OdeSpec& spec, bool* shape_matched) {
  *shape_matched = false;
  SymbolicOdeResult result;
  const Expression variable = spec.variable ? spec.variable : symbol("x");
  LaurentMap p_map;
  LaurentMap q_map;
  if (!spec.qx.is_null() || spec.coeffs.size() != 3u || !monic_system(spec, variable, p_map, q_map))
    return result;                                   // forma fora ⇒ chamador mantém contrato antigo
  if (!p_map.empty() || q_map.size() != 1u || !q_map.count(1)) return result;
  const Expression slope_expr = q_map.at(1);         // Q = K·x lido por Laurent (K ∈ Q(átomos))
  const auto slope = rational_coefficient(slope_expr);
  const bool literal_unit =
      slope.has_value() && (*slope == Rational{1} || *slope == Rational{-1, 1});
  Expression argument;
  Expression slope_used;   // K limpo para a condição nonzero(...) da rota paramétrica
  if (literal_unit) {
    /* s=−1 (y''−xy=0): argumento x. s=+1 (y''+xy=0): argumento −x — as soluções de y''+xy=0 são
     * Ai(−x)/Bi(−x) (cadeia: D²[Ai(−x)] = −x·Ai(−x) ✓, provado abaixo pelo verificador). */
    argument = slope->is_negative() ? variable : make_mul({number(-1), variable});
  } else {
    // Condicionante (b): o degenerado NUNCA é engolido pela rota paramétrica — ausência honesta.
    if (coefficient_is_provably_zero(slope_expr)) return result;
    // Limpeza de spelling do leitor Laurent: a monização carrega cascas de unidade (medido:
    // mul(1,mul(1,k))) — identidades do anel, não matemática nova; canonicalização pura.
    const Expression cleaned = full_simplify(slope_expr);
    slope_used = cleaned.is_null() ? slope_expr : cleaned;
    // Classe exige K independente de x: a cadeia do resíduo deriva potências de K como constantes.
    if (mentions_identity(slope_used, variable)) return result;
    // λ = −K^(1/3): qualquer raiz de λ³=−K resolve a EDO; a casa escolhe a raiz PRINCIPAL e a
    // documentação fixa a escolha (condicionante (c)) — nenhuma ambiguidade silenciosa.
    argument = make_mul(
        {number(-1), pow(slope_used, number_of_rational(Rational(1, 3))), variable});
  }
  *shape_matched = true;
  const auto constants = special_constants(spec.coeffs, 2);
  std::vector<Expression> terms{
      make_mul({constants[0].second, airy_function(SpecialFunction::AiryAi, argument)}),
      make_mul({constants[1].second, airy_function(SpecialFunction::AiryBi, argument)})};
  result.family = make_add(terms);
  for (const auto& constant : constants) result.constants.push_back(constant.first);
  if (!literal_unit)
    result.conditions = Assumptions().with(detail::nonzero_canonical(slope_used));   // condicionante (a): append-only
  if (!airy_residual_proven(result.family, spec, variable)) {
    result.family = Expression();                    // sem prova: nada publicado
    result.constants.clear();
    result.conditions = Assumptions();
    result.failure = FailureKind::ResourceLimit;
    return result;
  }
  result.residual_verified = true;
  result.status = SolveStatus::Generic;   // independência da base é teorema clássico não-provado máquina
  return result;
}

SymbolicOdeResult solve_special_ode(const OdeSpec& spec) {
  SymbolicOdeResult result;
  /* quântico-1d (ITEM-2a): entrada SEM parâmetro tenta primeiro a camada AIRY (única família
   * de aridade 1). Fora da forma Airy o contrato anterior é preservado byte a byte:
   * InvalidArgument por ausência de parâmetro — nenhuma capacidade existente muda de comportamento. */
  if (spec.parameter.is_null()) {
    bool shape_matched = false;
    const SymbolicOdeResult airy = solve_airy_layer(spec, &shape_matched);
    if (shape_matched || !airy.family.is_null()) return airy;
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  const FailureKind gate = special_input_failure(spec);
  if (gate != FailureKind::None) { result.failure = gate; return result; }
  const Expression variable = spec.variable ? spec.variable : symbol("x");
  LaurentMap p_map;
  LaurentMap q_map;
  if (!monic_system(spec, variable, p_map, q_map)) {
    result.failure = FailureKind::NotSupported;   // coeficientes fora de Laurent em x
    return result;
  }
  MatchProposal proposal = match_parametric(p_map, q_map);
  if (!proposal.ok) {
    result.failure = FailureKind::NotSupported;   // forma fora da classe (camada 3: AUSÊNCIA)
    return result;
  }
  proposal.argument = build_argument(variable, proposal.multiplier, proposal.power);
  result.family = assemble_family(proposal, spec, variable, result.constants);
  result.conditions = Assumptions().with(greater(variable, number(0)));
  if (!residual_audit_proven(result.family, spec, variable)) {
    result.family = Expression();
    result.conditions = Assumptions();
    result.constants.clear();
    result.failure = FailureKind::ResourceLimit;   // proposta não provada ⇒ ausente, nunca palpite
    return result;
  }
  result.residual_verified = true;
  result.status = SolveStatus::Generic;   // independência da base é teorema clássico não-provado máquina
  return result;
}

}  // namespace special

}  // namespace symmath
