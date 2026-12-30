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
#include "internal/poly_canon.hpp"   // canon_rat_neg/add (aritmética canônica única)
#include "internal/sqrt_detail.hpp"  // detail::exact_sqrt (raiz exata única)
#include "solver/ode_common.hpp"   // collect_ids/fresh_constants (versões únicas)
#include "solver/ode_special.hpp"

#include <algorithm>
#include <climits>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "internal/canon_flat_map.hpp"   // [MAP-VECTOR] contêiner da casa (vector ordenado de pairs)
#include "internal/nonzero_canon.hpp"    // [CANON-NONZERO] forma canônica do sujeito nonzero(...)

#include "symmath/algebra/structural.hpp"      // substitute (reducao por recorrencia de D_nu)
#include "symmath/algebra/expand.hpp"          // segunda chance da prova de zero (distributiva)
#include "symmath/algebra/simplify.hpp"        // full_simplify: oráculo primário de zero
#include "symmath/core/symbol.hpp"              // is_symbol: portão ν simbólico (símbolo livre)
#include "symmath/calculus/differentiate.hpp"  // fallback dos nós nativos em special_derivative
#include "symmath/core/constants.hpp"         // imaginary_unit: argumento I*x da 2a solucao de D_nu
#include "symmath/core/format.hpp"              // format: chaves de monômio na prova por átomo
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

/**
 * @details Mapeia uma família de função especial para seu índice na tabela de regras de derivada.
 * @param kind família de função especial
 * @return índice na tabela, ou −1 para famílias sem regra de derivada registrada.
 */
int rule_index_of(SpecialFunction kind) {
  switch (kind) {
    case SpecialFunction::BesselJ: return 0;
    case SpecialFunction::BesselY: return 1;
    case SpecialFunction::ModifiedBesselI: return 2;
    case SpecialFunction::ModifiedBesselK: return 3;

    case SpecialFunction::None:

    case SpecialFunction::AiryAi:

    case SpecialFunction::AiryBi:
    default: return -1;
  }
}

/**
 * @details Devolve o token do nó de função de Airy da família dada, Ai ou Bi.
 * @param kind família Ai ou Bi
 * @return token do nó; vazio para qualquer outra família.
 */
std::string_view airy_token(SpecialFunction kind) {
  switch (kind) {
    case SpecialFunction::AiryAi: return "AiryAi";
    case SpecialFunction::AiryBi: return "AiryBi";

    case SpecialFunction::None:

    case SpecialFunction::BesselJ:

    case SpecialFunction::BesselY:

    case SpecialFunction::ModifiedBesselI:

    case SpecialFunction::ModifiedBesselK:
    default: return std::string_view();
  }
}



/**
 * @details Devolve o token do nó derivado (prime) de Airy da família dada, AiPrime ou BiPrime.
 * @param kind família Ai ou Bi
 * @return token do nó derivado; vazio para qualquer outra família.
 */
std::string_view airy_prime_token(SpecialFunction kind) {
  switch (kind) {
    case SpecialFunction::AiryAi: return "AiryAiPrime";
    case SpecialFunction::AiryBi: return "AiryBiPrime";

    case SpecialFunction::None:

    case SpecialFunction::BesselJ:

    case SpecialFunction::BesselY:

    case SpecialFunction::ModifiedBesselI:

    case SpecialFunction::ModifiedBesselK:
    default: return std::string_view();
  }
}

/**
 * @details Identifica um nó de Airy por índice: 0 para Ai, 1 para Bi, 2 para Ai' e 3 para Bi', exigindo aridade 1.
 * @param node nó a identificar
 * @return índice do nó de Airy, ou −1 quando não é nó de Airy.
 */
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

/**
 * @details Traduz um índice de nó de Airy de base (0 ou 1) para sua família Ai ou Bi.
 * @param index índice de base do nó
 * @return família Ai ou Bi; None para qualquer outro índice.
 */
SpecialFunction airy_base_kind(int index) {
  if (index == 0) return SpecialFunction::AiryAi;
  if (index == 1) return SpecialFunction::AiryBi;
  return SpecialFunction::None;
}

/**
 * @details Traduz um índice da tabela de regras para sua família de função especial de Bessel.
 * @param index índice na tabela
 * @return família J, Y, I ou K; None fora de [0, 3].
 */
SpecialFunction kind_at(int index) {
  switch (index) {
    case 0: return SpecialFunction::BesselJ;
    case 1: return SpecialFunction::BesselY;
    case 2: return SpecialFunction::ModifiedBesselI;
    case 3: return SpecialFunction::ModifiedBesselK;
    default: return SpecialFunction::None;
  }
}

/**
 * @details Devolve o token da família na tabela de regras pelo seu índice.
 * @param index índice na tabela
 * @return token da família; vazio fora de [0, 3].
 */
std::string_view family_token(int index) {
  if (index < 0 || index > 3) return std::string_view();
  return RULE_TABLE[index].token;
}

/**
 * @details Indica se uma expressão é um átomo de função especial da família dada, com aridade 2.
 * @param expression expressão a testar
 * @param index família a verificar
 * @return true somente quando é átomo daquela família.
 */
bool is_atom_of(const Expression& expression, int index) {
  if (!is_custom_function(expression) || ast_arg_count(expression) != 2) return false;
  return family_token(index) == custom_function_name(expression).text();
}

/**
 * @details Identifica a família de um átomo de função especial registrado.
 * @param expression expressão a identificar
 * @return índice da família, ou −1 quando não é átomo registrado.
 */
int atom_family_index(const Expression& expression) {
  for (int index = 0; index < 4; ++index)
    if (is_atom_of(expression, index)) return index;
  return -1;
}

// Tetos defensivos: |offset| além disto é entrada degenerada, não física; orçamento do auditor.
constexpr long long ORDER_OFFSET_CAP = 48;
constexpr unsigned AUDIT_BUDGET = 8192;
constexpr unsigned LAURENT_BUDGET = 512;

/**
 * @details Calcula a raiz quadrada racional exata de um valor positivo, tratando zero como não quadrado nesta classe.
 * @param value racional positivo a extrair a raiz
 * @return raiz exata; nullopt para zero ou valor não quadrado perfeito.
 */
std::optional<Rational> rational_square_root(const Rational& value) {
  if (value.is_zero()) return std::nullopt;
  return detail::exact_sqrt(value);
}

/**
 * @details Divide dois racionais via canon_rat_div (dono único da divisão
 * racional — L-RAT): nullopt quando o denominador é zero, preservando o
 * canal de falha em vez de montar Rational com denominador zero.
 * @param left numerador
 * @param right denominador
 * @return quociente exato left/right; nullopt se right == 0.
 */
std::optional<Rational> rational_quotient(const Rational& left, const Rational& right) {
  return canon_rat_div(left, right);
}

/**
 * @details Desloca um expoente por um inteiro, usando aritmética racional exata quando o expoente é racional.
 * @param exponent expoente a deslocar
 * @param delta deslocamento inteiro
 * @return expoente deslocado.
 */
Expression shifted_exponent(const Expression& exponent, long long delta) {
  if (const auto value = exponent.try_rational())
    return rational((
        canon_rat_add(*value, Rational(delta))).numerator(), (
        canon_rat_add(*value, Rational(delta))).denominator());
  return full_simplify(make_add({exponent, number(delta)}));
}

// ===== Derivação com regra de derivada do descritor =====

/**
 * @details Aplica a regra de derivada do descritor a um átomo de função especial, com regra da cadeia no argumento e deslocamento da ordem em −1.
 * @param atom átomo Z_ν(u) a derivar
 * @param index família do átomo
 * @param variable variável de diferenciação
 * @return derivada do átomo; nullopt quando a derivada interna do argumento não fecha.
 */
std::optional<Expression> atom_chain_rule(const Expression& atom, int index,
                                          const Expression& variable) {
  const SpecialRule& rule = RULE_TABLE[index];
  const Expression order = ast_arg_at(atom, 0);
  const Expression argument = ast_arg_at(atom, 1);
  const auto inner_derivative = special_derivative(argument, variable);
  if (!inner_derivative) return std::nullopt;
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
  if (auto unit = inner_derivative->try_rational(); unit && unit->is_one()) return rule_value;
  return make_mul({*inner_derivative, rule_value});
}

/**
 * @details Indica se uma derivada é provadamente nula, isto é, racional zero.
 * @param derived derivada a testar
 * @return true somente para racional zero.
 */
bool derivative_is_zero(const Expression& derived) {
  const auto value = derived.try_rational();
  return value && value->is_zero();
}

// [L-QUANTICO — fatia contida] Parabólicas cilíndricas D_ν (Weber), SEPARADAS de RULE_TABLE:
// a regra de Bessel (s1·Z_{ν−1} + s2·(ν/x)·Z_ν) não expressa a regra de D_ν. Convenção
// DLMF (argumento real): D_ν satisfaz y''+(ν+½−z²/4)y=0, D_0(z)=e^(−z²/4),
// D_1(z)=z·e^(−z²/4), recorrência D_{ν+1}=z·D_ν−ν·D_{ν−1}. Derivação na janela
// própria {D_ν, D_{ν+1}}: D'_ν(z) = (z/2)·D_ν(z) − D_{ν+1}(z) — o sinal/fator ½ é
// fixado pelas âncoras D_0/D_1 (ver pins em tests/quantico_1d_test.cpp), não por
// ambiguidade de convenção. Casamento/publicação vivem em
// solve_parabolic_cylindrical_layer (mais abaixo); match_parametric/
// residual_audit_proven continuam Bessel-only, de propósito.
bool is_parabolic_cylindrical_atom(const Expression& expression) {
  if (!is_custom_function(expression) || ast_arg_count(expression) != 2) return false;
  return custom_function_name(expression).text() == "ParabolicCylindrical";
}

std::optional<Expression> parabolic_cylindrical_chain_rule(const Expression& atom,
                                                           const Expression& variable) {
  const Expression order = ast_arg_at(atom, 0);
  const Expression argument = ast_arg_at(atom, 1);
  const auto inner_derivative = special_derivative(argument, variable);
  if (!inner_derivative) return std::nullopt;
  // shifted_exponent normaliza ordem racional (0+1 -> 1, não add(0,1) como átomo distinto).
  const Expression shifted = special_function(SpecialFunction::ParabolicCylindrical,
                                              shifted_exponent(order, 1), argument);
  const Expression rule_value = make_add({
      make_mul({rational(1, 2), argument, atom}),
      make_mul({number(-1), shifted})});
  if (auto unit = inner_derivative->try_rational(); unit && unit->is_one()) return rule_value;
  return make_mul({*inner_derivative, rule_value});
}

/**
 * @details Aplica a regra do produto n-ária a uma lista de fatores, omitindo termos cuja própria derivada é provadamente nula.
 * @param factors fatores do produto
 * @param variable variável de diferenciação
 * @return derivada do produto; nullopt quando algum fator não tem derivada.
 */
std::optional<Expression> product_rule(const std::vector<Expression>& factors,
                                       const Expression& variable) {
  std::vector<Expression> terms;
  for (std::size_t i = 0; i < factors.size(); ++i) {
    const auto own = special_derivative(factors[i], variable);
    if (!own) return std::nullopt;
    if (derivative_is_zero(*own)) continue;   // fᵢ constante: termo nulo não contamina a árvore
    std::vector<Expression> product;
    for (std::size_t j = 0; j < factors.size(); ++j)
      if (j != i) product.push_back(factors[j]);
    product.push_back(*own);
    terms.push_back(make_mul(product));
  }
  return terms.empty() ? number(0) : make_add(terms);
}

/**
 * @details Aplica a regra da potência geral (b^e)' = e·b^(e−1)·b' + b^e·ln(b)·e' com poda de termos de derivada provadamente nula.
 * @param base base da potência
 * @param exponent expoente
 * @param variable variável de diferenciação
 * @return derivada da potência; nullopt quando nem base nem expoente têm derivada.
 */
std::optional<Expression> power_rule(const Expression& base, const Expression& exponent,
                                     const Expression& variable) {
  const auto base_derivative = special_derivative(base, variable);
  const auto exponent_derivative = special_derivative(exponent, variable);
  if (!base_derivative && !exponent_derivative) return std::nullopt;
  std::vector<Expression> terms;
  if (base_derivative && !derivative_is_zero(*base_derivative))
    terms.push_back(make_mul({exponent, pow(base, shifted_exponent(exponent, -1)),
                              *base_derivative}));
  if (exponent_derivative && !derivative_is_zero(*exponent_derivative))
    terms.push_back(make_mul({pow(base, exponent), log(base), *exponent_derivative}));
  return terms.empty() ? number(0) : make_add(terms);
}

/**
 * @details Deriva um nó de função aplicando as regras declaradas de Airy ou de Bessel ao átomo registrado, e delegando demais formas ao differentiate da casa.
 * @param expression nó de função a derivar
 * @param variable variável de diferenciação
 * @return derivada; nullopt quando nenhuma regra se aplica.
 */
std::optional<Expression> fn_derivative(const Expression& expression,
                                        const Expression& variable) {
  // quântico-1d (ITEM-2a): regras Airy declaradas (cadeia no argumento; unidade podada como na
  // regra de Bessel — d/dx Ai(u) com u'=1 não carrega mul(1,·)).
  const int airy = airy_node_index(expression);
  if (airy >= 0) {
    /* NORMALIZAÇÃO DA CADEIA: o argumento −x chega como mul(-1,x) e a derivada interna sai como
     * add(mul(-1,1)) não-colapsado (medido: y''+xy recusava com árvores cheias de ruído). O termo
     * é canonicalizado por full_simplify — identidade PROVADA pela casa; nulo ⇒ mantém cru
     * (conservador). Nenhuma matemática nova: só spelling limpo para o auditório. */
    const Expression argument = ast_arg_at(expression, 0);
    auto inner_derivative = special_derivative(argument, variable);
    if (!inner_derivative) return std::nullopt;
    const Expression inner_cleaned = full_simplify(*inner_derivative);
    if (!inner_cleaned.is_null()) inner_derivative = inner_cleaned;
    const bool unit_inner = [&] {
      const auto value = inner_derivative->try_rational();
      return value && value->is_one();
    }();
    if (airy <= 1) {
      // d/dt Ai(t) = AiP(t)  (declaração do PRIMEIRO passo de D²Ai = t·Ai)
      const Expression derived = custom_function(
          Identifier(airy_prime_token(airy_base_kind(airy)), Identifier::Origin::User), {argument});
      const Expression rule_value = unit_inner ? derived : make_mul({*inner_derivative, derived});
      const Expression cleaned = full_simplify(rule_value);
      return cleaned.is_null() ? rule_value : cleaned;
    }
    // d/dt AiP(t) = u·Ai(u)·u'  (SEGUNDO passo: composto com o primeiro declara D²Ai = t·Ai)
    const Expression base = custom_function(
        Identifier(airy_token(airy_base_kind(airy - 2)), Identifier::Origin::User), {argument});
    const Expression identity_term = make_mul({argument, base});
    const Expression rule_value = unit_inner ? identity_term
                                             : make_mul({*inner_derivative, identity_term});
    const Expression cleaned = full_simplify(rule_value);
    return cleaned.is_null() ? rule_value : cleaned;
  }
  if (is_parabolic_cylindrical_atom(expression))
    return parabolic_cylindrical_chain_rule(expression, variable);
  const int index = atom_family_index(expression);
  if (index >= 0) return atom_chain_rule(expression, index, variable);
  const Expression fallback = differentiate(expression, variable);
  return fallback.is_null() ? std::nullopt : std::optional<Expression>{fallback};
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

/**
 * @details Multiplica dois long long detectando estouro, sem wrap-around.
 * @param left primeiro fator
 * @param right segundo fator
 * @return produto; nullopt quando estoura o intervalo de long long.
 */
std::optional<long long> checked_long_product(long long left, long long right) {
  if (left == 0 || right == 0) return 0;
  if (left > 0) {
    if (right > LLONG_MAX / left || right < LLONG_MIN / left) return std::nullopt;
  } else {
    if (left < LLONG_MIN / right || left > LLONG_MAX / right) return std::nullopt;
  }
  return left * right;
}

/**
 * @details Soma dois long long detectando estouro, sem wrap-around.
 * @param left somando
 * @param right somando
 * @return soma; nullopt quando estoura o intervalo de long long.
 */
std::optional<long long> checked_long_sum(long long left, long long right) {
  if (right > 0 && left > LLONG_MAX - right) return std::nullopt;
  if (right < 0 && left < LLONG_MIN - right) return std::nullopt;
  return left + right;
}

// Resultado de reconhecimento de potência inteira da variável: o expoente
// reconhecido e o orçamento restante após esta (sub)chamada, devolvidos por
// valor em vez de parâmetros de saída.
struct IntegerXPowerResult {
  bool ok = false;
  long long power = 0;
  unsigned budget = 0;
};

// Resultado da leitura de um monômio Laurent: coeficiente e expoente
// acumulados e orçamento restante, devolvidos por valor.
struct MonomialAccumulation {
  bool ok = false;
  Expression coefficient{number(1)};
  long long exponent = 0;
  unsigned budget = 0;
};

/**
 * @details Reconhece uma expressão como variável elevada a um expoente inteiro, através de cadeias de potências e produtos triviais.
 * @param expression expressão a reconhecer
 * @param variable variável da potência
 * @param budget orçamento de recursão (devolvido restante no resultado)
 * @return expoente reconhecido e orçamento restante; ok falso fora de potência inteira.
 */
IntegerXPowerResult integer_x_power(const Expression& expression, const Expression& variable,
                                    unsigned budget) {
  if (--budget == 0) return IntegerXPowerResult{false, 0, budget};
  if (expr_equal(expression, variable)) return IntegerXPowerResult{true, 1, budget};
  if (expression.type() == identity_of(AlgebraicNodeType::Pow)) {
    const auto step = ast_arg_at(expression, 1).try_rational();
    if (!step || step->denominator() != Integer{1}) return IntegerXPowerResult{false, 0, budget};
    if (!step->numerator().fits_long_long()) return IntegerXPowerResult{false, 0, budget};
    const IntegerXPowerResult base =
        integer_x_power(ast_arg_at(expression, 0), variable, budget);
    if (!base.ok) return IntegerXPowerResult{false, 0, base.budget};
    const auto product =
        checked_long_product(base.power, step->numerator().to_long_long());
    if (!product) return IntegerXPowerResult{false, 0, base.budget};
    return IntegerXPowerResult{true, *product, base.budget};
  }
  if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    long long sum = 0;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression part = ast_arg_at(expression, ast_arg_i);
      if (auto value = part.try_rational()) {
        if (*value != Rational{1}) return IntegerXPowerResult{false, 0, budget};
        continue;
      }
      const IntegerXPowerResult part_result = integer_x_power(part, variable, budget);
      budget = part_result.budget;
      if (!part_result.ok) return IntegerXPowerResult{false, 0, budget};
      const auto next_sum = checked_long_sum(sum, part_result.power);
      if (!next_sum) return IntegerXPowerResult{false, 0, budget};
      sum = *next_sum;
    }
    return IntegerXPowerResult{true, sum, budget};
  }
  return IntegerXPowerResult{false, 0, budget};
}

/**
 * @details Lê um fator único de um monômio Laurent: racionais dobram o coeficiente, potências inteiras da variável somam expoente e demais nós são átomos opacos do coeficiente.
 * @param factor fator a ler
 * @param variable variável da potência
 * @param coefficient coeficiente acumulado inicial
 * @param exponent expoente acumulado inicial
 * @param budget orçamento de recursão (devolvido restante no resultado)
 * @return coeficiente/expoente acumulados e orçamento restante; ok falso fora do padrão de monômio.
 */
MonomialAccumulation monomial_mul_factor(const Expression& factor, const Expression& variable,
                                         const Expression& coefficient, long long exponent,
                                         unsigned budget) {
  if (--budget == 0) return MonomialAccumulation{false, coefficient, exponent, budget};
  if (auto value = factor.try_rational()) {
    return MonomialAccumulation{
        true, make_mul({coefficient, rational((*value).numerator(), (*value).denominator())}),
        exponent, budget};
  }
  const IntegerXPowerResult chain = integer_x_power(factor, variable, budget);
  if (chain.ok) {
    return MonomialAccumulation{true, coefficient, exponent + chain.power, chain.budget};
  }
  budget = chain.budget;
  if (factor.type() == identity_of(AlgebraicNodeType::Mul)) {
    Expression coeff = coefficient;
    long long exp = exponent;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(factor); ++ast_arg_i) {
      const Expression sub_factor = ast_arg_at(factor, ast_arg_i);
      const MonomialAccumulation sub = monomial_mul_factor(sub_factor, variable, coeff, exp, budget);
      coeff = sub.coefficient;
      exp = sub.exponent;
      budget = sub.budget;
      if (!sub.ok) return MonomialAccumulation{false, coeff, exp, budget};
    }
    return MonomialAccumulation{true, coeff, exp, budget};
  }
  return MonomialAccumulation{true, make_mul({coefficient, factor}), exponent, budget};
}

/**
 * @details Lê uma expressão como monômio Laurent, fator a fator, acumulando coeficiente e expoente.
 * @param expression expressão a ler
 * @param variable variável da potência
 * @param budget orçamento de recursão (devolvido restante no resultado)
 * @return coeficiente/expoente acumulados (partindo de 1 e 0) e orçamento restante; ok falso quando algum fator não é monômio.
 */
MonomialAccumulation monomial_mul_of(const Expression& expression, const Expression& variable,
                                     unsigned budget) {
  if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    MonomialAccumulation accumulation{true, number(1), 0, budget};
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression factor = ast_arg_at(expression, ast_arg_i);
      accumulation =
          monomial_mul_factor(factor, variable, accumulation.coefficient, accumulation.exponent,
                              accumulation.budget);
      if (!accumulation.ok) return accumulation;
    }
    return accumulation;
  }
  return monomial_mul_factor(expression, variable, number(1), 0, budget);
}

/**
 * @details Indica se um coeficiente é provadamente nulo, isto é, simplifica para racional zero.
 * @param coefficient coeficiente a testar
 * @return true somente para zero provado; átomos simbólicos nunca são descartados.
 */
bool coefficient_is_provably_zero(const Expression& coefficient) {
  const auto value = full_simplify(coefficient).try_rational();
  return value && value->is_zero();
}

/**
 * @details Lê uma expressão como série de Laurent em x, somando coeficientes do mesmo expoente e descartando coeficientes provadamente nulos.
 * @param expression expressão a ler
 * @param variable variável da série
 * @return mapa expoente→coeficiente quando a leitura fecha; ok falso caso contrário.
 */
LaurentParse laurent_add_of(const Expression& expression, const Expression& variable) {
  LaurentParse parsed;
  unsigned budget = LAURENT_BUDGET;
  if (expression.type() == identity_of(AlgebraicNodeType::Add)) {
    LaurentMap accumulator;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression term = ast_arg_at(expression, ast_arg_i);
      const LaurentParse part = laurent_add_of(term, variable);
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
  const MonomialAccumulation monomial = monomial_mul_of(expression, variable, budget);
  if (!monomial.ok) return LaurentParse();
  if (!coefficient_is_provably_zero(monomial.coefficient))
    parsed.terms[monomial.exponent] = monomial.coefficient;
  parsed.ok = true;
  return parsed;
}

/**
 * @details Escala um mapa de Laurent multiplicando por um fator e deslocando todos os expoentes, descartando coeficientes provadamente nulos.
 * @param source mapa de Laurent a escalar
 * @param factor fator multiplicativo
 * @param shift deslocamento de expoente
 * @return mapa escalado.
 */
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

/**
 * @details Monta o argumento b·x^c de uma função especial, sempre com a variável presente.
 * @param variable variável do argumento
 * @param multiplier multiplicador racional b
 * @param power expoente racional c
 * @return argumento b·x^c; variável pura quando b e c são 1.
 */
Expression build_argument(const Expression& variable, const Rational& multiplier,
                          const Rational& power) {
  if (multiplier == Rational{1} && power == Rational{1}) return variable;
  std::vector<Expression> parts;
  if (!(multiplier == Rational{1})) parts.push_back(rational((multiplier).numerator(), (multiplier).denominator()));
  if (power == Rational{1}) parts.push_back(variable);
  else parts.push_back(pow(variable, rational((power).numerator(), (power).denominator())));
  return make_mul(parts);
}

/**
 * @details Lê um coeficiente de Laurent como racional exato, recusando átomos simbólicos.
 * @param coefficient coeficiente a ler
 * @return valor racional; nullopt para coeficiente não racional.
 */
std::optional<Rational> rational_coefficient(const Expression& coefficient) {
  if (auto value = coefficient.try_rational()) return value;
  return full_simplify(coefficient).try_rational();
}

/**
 * @details Extrai o único termo quadrático de Q fora de x^(−2), de onde se propõe a identidade paramétrica.
 * @param q_map mapa de Laurent de Q
 * @return par (expoente, coeficiente) do termo quadrático; nullopt quando há mais de um ou nenhum.
 */
std::optional<std::pair<long long, Expression>> square_term_of(const LaurentMap& q_map) {
  std::optional<std::pair<long long, Expression>> square;
  for (const auto& entry : q_map) {
    if (entry.first == -2) continue;             // termo de δ vive em x^{-2}
    if (square) return std::nullopt;             // suporte ⊆ {2c−2, −2}: um só quadrático
    square = std::make_pair(entry.first, entry.second);
  }
  return square;
}

/**
 * @details Propõe um casamento paramétrico para a equação de Bessel a partir de P = α/x e do termo quadrático de Q, derivando peso, potência e multiplicador em aritmética racional exata.
 * @param p_map mapa de Laurent de P
 * @param q_map mapa de Laurent de Q
 * @return proposta de casamento quando P e Q se encaixam na forma; ok falso caso contrário.
 */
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
  const auto weight = rational_quotient(canon_rat_add(Rational{1}, canon_rat_neg(alpha)),
                                        Rational{2});
  if (!weight) return proposal;   // denominador 2 != 0: defensivo, nunca montar Rational inválido
  proposal.weight = *weight;
  const auto square = square_term_of(q_map);
  if (!square) return proposal;                 // Q sem quadrático: fora da classe
  const auto square_value = rational_coefficient(square->second);
  if (!square_value || square_value->is_zero()) return proposal;
  const auto root = rational_square_root(
      square_value->is_negative() ? canon_rat_neg(*square_value) : *square_value);
  if (!root) return proposal;                        // |g| não é quadrado perfeito em Q
  proposal.first = square_value->is_negative() ? 2 : 0;   // pares {I,K}={2,3}, {J,Y}={0,1}
  proposal.power = Rational(square->first + 2, 2);        // c = (2c−2+2)/2 — UMA divisão
  const auto multiplier = rational_quotient(*root, proposal.power);
  if (!multiplier) return proposal;   // power == 0: canal de falha preservado (ok=false)
  proposal.multiplier = *multiplier;
  proposal.ok = true;
  return proposal;
}

}  // namespace

const char* special_function_name(SpecialFunction kind) {
  if (kind == SpecialFunction::ParabolicCylindrical) return "ParabolicCylindrical";
  // quântico-1d (ITEM-2a): nomes Airy fora da tabela de Bessel (ARIDADE 1, sem ordem).
  const auto airy = airy_token(kind);
  if (!airy.empty()) return airy.data();
  const int index = rule_index_of(kind);
  static const char* names[] = {"none", "BesselJ", "BesselY", "ModifiedBesselI", "ModifiedBesselK"};
  return names[index + 1];
}
// ===== Superfície pública (adições EDO-008 em ode_exact.hpp) =====

Expression special_function(SpecialFunction kind, const Expression& order,
                            const Expression& argument) {
  return try_special_function(kind, order, argument).value_or(Expression());
}

std::optional<Expression> try_special_function(SpecialFunction kind, const Expression& order,
                                               const Expression& argument) {
  if (kind == SpecialFunction::ParabolicCylindrical) {
    if (order.is_null() || argument.is_null()) return std::nullopt;
    return custom_function(Identifier{"ParabolicCylindrical", Identifier::Origin::User},
                           {order, argument});
  }
  const int index = rule_index_of(kind);
  if (index < 0 || order.is_null() || argument.is_null()) return std::nullopt;
  const Identifier name{family_token(index), Identifier::Origin::User};
  return custom_function(name, {order, argument});
}

// quântico-1d (ITEM-2a): fábrica AIRY de aridade 1 — SOMENTE AiryAi/AiryBi; demais kinds e
// argumento nulo devolvem Expressão nula (ausência tipada, nunca palpite).
Expression airy_function(SpecialFunction kind, const Expression& argument) {
  return try_airy_function(kind, argument).value_or(Expression());
}

std::optional<Expression> try_airy_function(SpecialFunction kind, const Expression& argument) {
  const auto token = airy_token(kind);
  if (token.empty() || argument.is_null()) return std::nullopt;
  return custom_function(Identifier(token, Identifier::Origin::User), {argument});
}

bool is_special_function(const Expression& expression) {
  return atom_family_index(expression) >= 0 || is_parabolic_cylindrical_atom(expression);
}

SpecialFunction special_function_kind(const Expression& expression) {
  if (is_parabolic_cylindrical_atom(expression)) return SpecialFunction::ParabolicCylindrical;
  return kind_at(atom_family_index(expression));
}

std::optional<Expression> special_derivative(const Expression& expression,
                                             const Expression& variable) {
  if (expression.is_null() || variable.is_null()) return std::nullopt;
  switch (expression.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational: return number(0);
        case NumericNodeType::Approximate: return std::nullopt;  // ausência tipada
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Constant: return number(0);
        case AtomicNodeType::Symbol: {
          const auto identity = expression.try_symbol_identity();
          const auto target = variable.try_symbol_identity();
          return (identity && target && *identity == *target) ? number(1) : number(0);
        }
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add: {
          std::vector<Expression> terms;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
            const Expression term = ast_arg_at(expression, ast_arg_i);
            const auto derived = special_derivative(term, variable);
            if (!derived) return std::nullopt;
            terms.push_back(*derived);
          }
          return make_add(terms);
        }
        case AlgebraicNodeType::Mul: return product_rule(expression.args(), variable);
        case AlgebraicNodeType::Pow:
          return power_rule(ast_arg_at(expression, 0), ast_arg_at(expression, 1), variable);
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn: return fn_derivative(expression, variable);
        case FunctionalNodeType::Lambda: return std::nullopt;  // ausência tipada
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
  }
  return std::nullopt;  // demais tipos: ausência tipada (nunca retornar valor indeterminado)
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

// Resultado de distribuição: os termos produzidos por esta (sub)chamada e o
// contexto de orçamento atualizado, devolvidos por valor.
struct DistributeResult {
  std::vector<Expression> terms;
  DistributeCtx ctx;
};

/**
 * @details Distribui recursivamente produtos sobre somas com teto determinístico de orçamento, para auditoria de resíduos com átomos personalizados.
 * @param expression expressão a distribuir
 * @param ctx contexto com orçamento e flag de sucesso (devolvido atualizado no resultado)
 * @return termos distribuídos e contexto atualizado.
 */
DistributeResult distribute_sum(const Expression& expression, DistributeCtx ctx) {
  if (!ctx.ok) return DistributeResult{{}, ctx};
  if (expression.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> terms;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression term = ast_arg_at(expression, ast_arg_i);
      DistributeResult sub = distribute_sum(term, ctx);
      ctx = sub.ctx;
      terms.insert(terms.end(), sub.terms.begin(), sub.terms.end());
    }
    return DistributeResult{std::move(terms), ctx};
  }
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) {
    return DistributeResult{{expression}, ctx};
  }
  std::vector<std::vector<Expression>> factor_terms;
  bool single_term_each = true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
    const Expression factor = ast_arg_at(expression, ast_arg_i);
    DistributeResult expanded = distribute_sum(factor, ctx);
    ctx = expanded.ctx;
    if (expanded.terms.size() != 1) single_term_each = false;
    factor_terms.push_back(std::move(expanded.terms));
  }
  if (single_term_each) {
    return DistributeResult{{expression}, ctx};   // produto sem somas visíveis: o coletor fatia os fatores
  }
  std::vector<Expression> partial{number(1)};
  for (const auto& factor : factor_terms) {
    std::vector<Expression> merged;
    for (const Expression& prefix : partial)
      for (const Expression& choice : factor) {
        merged.push_back(make_mul({prefix, choice}));
        if (++ctx.spent > AUDIT_BUDGET) { ctx.ok = false; return DistributeResult{{}, ctx}; }
      }
    partial.swap(merged);
  }
  return DistributeResult{std::move(partial), ctx};
}

struct AuditState {
  Expression parameter;
  Assumptions domain;   // hipótese x>0 da família publicada: entra na prova de coeficientes
  flat_ordered_map<AtomKey, std::vector<Expression>, AtomKeyLess> buckets;   // [MAP-VECTOR]
  std::vector<Expression> strays;   // partes sem átomo especial: também precisam ser ZERO
  unsigned budget = AUDIT_BUDGET;
  bool ok = true;
};

/**
 * @details Calcula o offset inteiro de uma ordem relativa ao parâmetro, isto é, k tal que order = param + k.
 * @param order ordem a comparar
 * @param parameter parâmetro de referência
 * @return offset inteiro dentro do teto; nullopt para diferença não inteira ou fora do teto.
 */
std::optional<long long> order_offset(const Expression& order, const Expression& parameter) {
  const Expression delta = full_simplify(make_add({order, -parameter}));
  const auto value = delta.try_rational();
  if (!value || value->denominator() != Integer{1}) return std::nullopt;
  if (!value->numerator().fits_long_long()) return std::nullopt;
  const long long offset = value->numerator().to_long_long();
  if (offset < -ORDER_OFFSET_CAP || offset > ORDER_OFFSET_CAP) return std::nullopt;
  return offset;
}

/**
 * @details Calcula o coeficiente da recorrência em nível m: c(m) = 2·(param + m)/u.
 * @param level nível m da recorrência
 * @param parameter parâmetro da família
 * @param argument argumento u da função especial
 * @return coeficiente da recorrência.
 */
Expression recurrence_coefficient(long long level, const Expression& parameter,
                                  const Expression& argument) {
  return make_mul({number(2), full_simplify(make_add({parameter, number(level)})),
                   pow(argument, number(-1))});
}

// Resultado do colapso de ordem: os termos na janela e o orçamento restante.
struct ReduceOrderResult {
  std::vector<std::pair<long long, Expression>> terms;
  unsigned budget = 0;
};

/**
 * @details Colapsa uma função especial de ordem param + k na janela {param, param + 1} pela recorrência da família, subindo ou descendo com sinais conforme a família.
 * @param offset offset k da ordem
 * @param parameter parâmetro da família
 * @param argument argumento da função especial
 * @param index família
 * @param depth profundidade restante
 * @param budget orçamento restante (devolvido no resultado)
 * @return colapso na janela com coeficientes e orçamento restante; termos vazios quando a profundidade ou o orçamento esgota.
 */
ReduceOrderResult reduce_order(long long offset, const Expression& parameter,
                               const Expression& argument, int index, unsigned depth,
                               unsigned budget) {
  if (offset >= 0 && offset <= 1) return ReduceOrderResult{{{offset, number(1)}}, budget};
  if (depth == 0 || --budget == 0) return ReduceOrderResult{{}, budget};
  const SpecialRule& rule = RULE_TABLE[index];
  const bool ascending = offset < 0;
  const long long anchor = ascending ? offset + 1 : offset - 1;
  const long long free_offset = ascending ? offset + 2 : offset - 2;
  Expression coefficient = recurrence_coefficient(anchor, parameter, argument);
  const bool negate = rule.difference && (ascending ? rule.rec_sign < 0 : rule.rec_sign > 0);
  if (negate) coefficient = make_mul({number(-1), coefficient});
  const Expression free_sign = number(rule.difference ? 1 : -1);
  ReduceOrderResult reduced;
  for (const auto& step : std::vector<std::pair<long long, Expression>>{
           {anchor, coefficient}, {free_offset, free_sign}}) {
    ReduceOrderResult sub =
        reduce_order(step.first, parameter, argument, index, depth - 1, budget);
    budget = sub.budget;
    for (auto& term : sub.terms)
      reduced.terms.push_back({term.first, make_mul({term.second, step.second})});
  }
  reduced.budget = budget;
  return reduced;
}

/**
 * @details Achatamento recursivo de produtos em uma lista de fatores, podando a unidade racional.
 * @param expression expressão a achatar
 * @return fatores achatados.
 */
std::vector<Expression> flatten_mul_factors(const Expression& expression) {
  if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression factor = ast_arg_at(expression, ast_arg_i);
      std::vector<Expression> sub = flatten_mul_factors(factor);
      factors.insert(factors.end(), sub.begin(), sub.end());
    }
    return factors;
  }
  if (auto value = expression.try_rational()) {
    if (value->is_one()) return {};   // unidade podada: coeficientes menores, prova mais fácil
  }
  return {expression};
}

// Resultado da classificação de fatores achatados: fatores opacos e átomos registrados.
struct SplitTermFactors {
  std::vector<Expression> plain;
  std::vector<std::pair<int, Expression>> atoms;
};

/**
 * @details Classifica os fatores achatados de um termo entre átomos de função especial registrados e fatores opacos.
 * @param factors fatores achatados
 * @return fatores opacos e átomos registrados.
 */
SplitTermFactors split_term_factors(const std::vector<Expression>& factors) {
  SplitTermFactors split;
  for (const Expression& factor : factors) {
    const int index = atom_family_index(factor);
    if (index >= 0) split.atoms.push_back({index, factor});
    else split.plain.push_back(factor);
  }
  return split;
}

/**
 * @details Audita um termo de resíduo separando átomos de função especial, colapsando-os na janela de ordem e depositando coeficientes nos baldes; termos sem átomo vão para strays.
 * @param term termo de resíduo a auditar
 * @param state estado do auditorio
 */
void audit_term(const Expression& term, AuditState& state) {
  const std::vector<Expression> factors = flatten_mul_factors(term);
  const SplitTermFactors split = split_term_factors(factors);
  const std::vector<Expression>& plain = split.plain;
  const std::vector<std::pair<int, Expression>>& atoms = split.atoms;
  if (atoms.empty()) {
    state.strays.push_back(term);
    return;
  }
  const Expression plain_product = plain.empty() ? number(1) : make_mul(plain);
// REVIEW(defect)[uncertain]: term with two special atoms deposits the same plain_product into each atom's bucket, double-counting it; expected audit only single-atom terms or handle products of atoms.
  for (const auto& atom_entry : atoms) {
    const int index = atom_entry.first;
    const Expression& atom = atom_entry.second;
    const auto offset = order_offset(ast_arg_at(atom, 0), state.parameter);
    if (!offset) {
      state.ok = false; return;
    }
    ReduceOrderResult collapsed =
        reduce_order(*offset, state.parameter, ast_arg_at(atom, 1), index, 64, state.budget);
    state.budget = collapsed.budget;
    if (collapsed.terms.empty()) {
      state.ok = false; return;
    }
    for (const auto& term_at_window : collapsed.terms)
      state.buckets[AtomKey{index, ast_arg_at(atom, 1), term_at_window.first}]
          .push_back(make_mul({term_at_window.second, plain_product}));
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

/**
 * @details Prova que um coeficiente é zero por simplificação, expansão e rodadas sob domínio, sem declarar nulidade por palpite.
 * @param coefficient coeficiente a provar zero
 * @param domain domínio de hipóteses
 * @return true somente quando alguma rodada prova zero.
 */
bool proof_zero(const Expression& coefficient, const Assumptions& domain) {
  const Expression simplified = full_simplify(coefficient);
  if (expr_equal(simplified, number(0))) return true;
  // Segunda rodada sobre o SIMPLIFICADO (expand(simplified), não expand(coefficient) como em
  // residual_zero_basic — força de prova deliberadamente distinta; não fundir sem goldens).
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

/**
 * @details Verifica o auditorio de resíduo exigindo que cada balde somado e cada stray provem zero.
 * @param state estado do auditorio
 * @return true somente quando todos os baldes e strays provam zero.
 */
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

/**
 * @details Prova o resíduo de uma família de Bessel na equação original derivando pela regra do descritor, expandindo e colapsando na janela de ordem.
 * @param family família a provar
 * @param spec especificação com coeficientes originais
 * @param variable variável independente
 * @return true somente quando o auditorio prova o resíduo zero.
 */
bool residual_audit_proven(const Expression& family, const OdeSpec& spec,
                           const Expression& variable) {
  AuditState state;
  state.parameter = spec.parameter;
  state.domain = Assumptions().with(greater(variable, number(0)));
  const auto first = special_derivative(family, variable);
  if (!first) return false;
  const auto second = special_derivative(*first, variable);
  if (!second) return false;
  std::vector<Expression> residual_terms;
  residual_terms.push_back(make_mul({spec.coeffs[0], family}));
  residual_terms.push_back(make_mul({spec.coeffs[1], *first}));
  residual_terms.push_back(make_mul({spec.coeffs[2], *second}));
  const DistributeResult distributed = distribute_sum(make_add(residual_terms), DistributeCtx{});
  if (!distributed.ctx.ok) {
    return false;
  }
  const std::vector<Expression>& terms = distributed.terms;
  for (const Expression& term : terms) audit_term(term, state);
  return audit_proven(state);
}

// ===== Constantes frescas C#k (mesmo gerador da casa; escopo livre de colisões) =====

// collect_special_ids: versão única collect_ids() em solver/ode_common.hpp.

/**
 * @details Indica se um nó menciona a identidade-símbolo alvo em qualquer profundidade.
 * @param node árvore a inspecionar
 * @param target identidade-símbolo alvo
 * @return true somente quando há menção à identidade em qualquer profundidade.
 */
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

// special_constants: versão única fresh_constants() em solver/ode_common.hpp.

}  // namespace

// ===== Orquestração da classe SpecialODE =====

/**
 * @details Valida estruturalmente a entrada da classe de funções especiais: ordem 2 homogênea com três coeficientes e parâmetro presente.
 * @param spec especificação a validar
 * @return None quando válida; InvalidArgument para ordem, coeficientes ou parâmetro errado; NotSupported para não homogênea.
 */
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

/**
 * @details Calcula a derivada n-ésima de uma família pela regra do descritor, propagando ausência como expressão nula.
 * @param family família a derivar
 * @param variable variável de diferenciação
 * @param order ordem da derivada
 * @return derivada de ordem order; nula quando alguma derivada falha.
 */
std::optional<Expression> nth_special_power(const Expression& family, const Expression& variable,
                            long long order) {
  Expression current = family;
  for (long long k = 0; k < order; ++k) {
    const auto next = special_derivative(current, variable);
    if (!next) return std::nullopt;   // ausência tipada, propagada como nullopt
    current = *next;
  }
  return current;
}

/**
 * @details Indica se uma árvore contém algum átomo de Airy em profundidade.
 * @param node árvore a inspecionar
 * @return true somente quando há nó de Airy em qualquer profundidade.
 */
bool contains_airy_node(const Expression& node) {
  if (!node) return false;
  if (airy_node_index(node) >= 0) return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression argument = ast_arg_at(node, ast_arg_i);
    if (contains_airy_node(argument)) return true;
  }
  return false;
}

/**
 * @details Dobra uma cadeia aninhada de potências pow(pow(b, e₁), e₂) em pow(b, e₁·e₂), com expoentes racionais exatos.
 * @param factor fator de potência a dobrar
 * @return potência achatada; fator intacto quando não é cadeia de potências de expoentes racionais.
 */
Expression flatten_nested_power(const Expression& factor) {
  if (factor.type() != identity_of(AlgebraicNodeType::Pow)) return factor;
  const Expression base = ast_arg_at(factor, 0);
  if (base.type() != identity_of(AlgebraicNodeType::Pow)) return factor;
  const auto inner_exponent = ast_arg_at(base, 1).try_rational();
  const auto outer_exponent = ast_arg_at(factor, 1).try_rational();
  if (!inner_exponent || !outer_exponent) return factor;
  const Integer numerator = inner_exponent->numerator() * outer_exponent->numerator();
  const Integer denominator = inner_exponent->denominator() * outer_exponent->denominator();
  return make_pow(ast_arg_at(base, 0), rational(numerator, denominator));
}

// Resultado da dobra de potências: expressão dobrada e orçamento restante.
struct FoldPowerResult {
  Expression value;
  unsigned budget = 0;
};

/**
 * @details Dobra potências aninhadas e fatores de mesma base com expoentes racionais fracionários em somas/produtos, com orçamento determinístico que devolve o original ao estourar.
 * @param expression expressão a dobrar
 * @param budget orçamento de recursão (devolvido restante no resultado)
 * @return expressão com potências fundidas e orçamento restante.
 */
FoldPowerResult fold_power_expression(const Expression& expression, unsigned budget) {
  if (--budget == 0) return FoldPowerResult{expression, budget};
  if (expression.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> terms;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const Expression term = ast_arg_at(expression, ast_arg_i);
      FoldPowerResult sub = fold_power_expression(term, budget);
      budget = sub.budget;
      terms.push_back(std::move(sub.value));
    }
    return FoldPowerResult{make_add(terms), budget};
  }
  if (expression.type() != identity_of(AlgebraicNodeType::Mul))
    return FoldPowerResult{flatten_nested_power(expression), budget};
  std::vector<Expression> factors = flatten_mul_factors(expression);   // achata Muls aninhados e poda a unidade
  for (Expression& factor : factors) factor = flatten_nested_power(factor);
  // Grupos de mesma base com ≥2 membros de expoente racional; só mexe se algum expoente é
  // FRACIONÁRIO (grupos puramente inteiros ficam intactos: forma vigente não muda).
  std::vector<bool> consumed(factors.size(), false);
  std::vector<Expression> kept;
  for (std::size_t i = 0; i < factors.size(); ++i) {
    if (consumed[i]) continue;
    if (factors[i].type() != identity_of(AlgebraicNodeType::Pow)) { kept.push_back(factors[i]); continue; }
    const auto exponent_i = ast_arg_at(factors[i], 1).try_rational();
    if (!exponent_i) { kept.push_back(factors[i]); continue; }
    const Expression base = ast_arg_at(factors[i], 0);
    Rational sum = *exponent_i;
    bool fractional = exponent_i->denominator() != Integer{1};
    std::size_t members = 1;
    for (std::size_t j = i + 1; j < factors.size(); ++j) {
      if (consumed[j] || factors[j].type() != identity_of(AlgebraicNodeType::Pow)) continue;
      if (!expr_equal(base, ast_arg_at(factors[j], 0))) continue;
      const auto exponent_j = ast_arg_at(factors[j], 1).try_rational();
      if (!exponent_j) continue;
      sum = canon_rat_add(sum, *exponent_j);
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
      kept.push_back(make_pow(base, rational((sum).numerator(), (sum).denominator())));
    }
  }
  return FoldPowerResult{kept.empty() ? number(1) : make_mul(kept), budget};
}

/**
 * @details Prova o resíduo de uma família de Airy na equação original derivando pela regra declarada, distribuindo com redistribuição prévia e agrupando por átomo de Airy.
 * @param family família a provar
 * @param spec especificação com coeficientes originais
 * @param variable variável independente
 * @return true somente quando todos os baldes e strays provam zero.
 */
bool airy_residual_proven(const Expression& family, const OdeSpec& spec,
                          const Expression& variable) {
  const auto first = special_derivative(family, variable);
  if (!first) return false;
  const auto second = special_derivative(*first, variable);
  if (!second) return false;
  // Resíduo da equação ORIGINAL: Σ coeffs[k]·y^(k). Coeficientes PROVADAMENTE nulos são podados
  // na construção (medido em y''+xy: o termo mul(0,y') vazava como stray com átomos internos e
  // travava o auditório; poda é identidade do anel, não decisão nova).
  std::vector<Expression> residual_terms;
  for (std::size_t k = 0; k < spec.coeffs.size(); ++k) {
    if (coefficient_is_provably_zero(spec.coeffs[k])) continue;
    const auto derived = nth_special_power(family, variable, static_cast<long long>(k));
    if (!derived) return false;
    residual_terms.push_back(make_mul({spec.coeffs[k], *derived}));
  }
  /* EXPANSÃO DISTRIBUTIVA PRÉVIA (identidade pura do anel): o distribute_sum local deixa somas
   * aninhadas dentro de Mul como fatores opacos (medido em y''+xy: o termo d²[Ai(−x)] chegava
   * embrulhado e o balde via coeficiente incompleto). expand da casa achata tudo; o laço abaixo
   * recusa honestamente qualquer átomo que ainda sobreviver dentro de fator opaco. */
  const Expression expanded = expand(make_add(residual_terms));
  DistributeResult distributed =
      distribute_sum(expanded.is_null() ? make_add(residual_terms) : expanded, DistributeCtx{});
  if (!distributed.ctx.ok) return false;
  std::vector<Expression> terms = std::move(distributed.terms);
  /* SEGUNDA PASSADA DISTRIBUTIVA (passo 4): distribute_sum preserva o produto INTACTO quando
   * cada fator expande para UM termo — mas um fator ADD de termo único (add(mul(...)))
   * sobrevive como nó opaco com átomo Airy dentro (medido: d²[Ai(−k^(1/3)x)] chega embrulhado
   * mesmo após o expand da casa). Redistribuir os termos coletados é axioma do anel (sem nova
   * matemática): add(t) ≡ t é descascado e qualquer MUDANÇA DE FORMA de fator conta como soma
   * visível (o contador de tamanho sozinho não detecta o add unitário). Estouro ⇒ ausência. */
  {
    std::function<DistributeResult(const Expression&, DistributeCtx)> redistribute;
    redistribute = [&](const Expression& expression, DistributeCtx ctx) -> DistributeResult {
      if (!ctx.ok) return DistributeResult{{}, ctx};
      if (expression.type() == identity_of(AlgebraicNodeType::Add)) {
        if (ast_arg_count(expression) == 1u)   // add(t) ≡ t
          return redistribute(ast_arg_at(expression, 0), ctx);
        std::vector<Expression> terms;
        for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
          DistributeResult sub = redistribute(ast_arg_at(expression, ast_arg_i), ctx);
          ctx = sub.ctx;
          terms.insert(terms.end(), sub.terms.begin(), sub.terms.end());
        }
        return DistributeResult{std::move(terms), ctx};
      }
      if (expression.type() != identity_of(AlgebraicNodeType::Mul))
        return DistributeResult{{expression}, ctx};
      std::vector<std::vector<Expression>> factor_terms;
      bool single_term_each = true;
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
        const Expression factor = ast_arg_at(expression, ast_arg_i);
        DistributeResult expanded = redistribute(factor, ctx);
        ctx = expanded.ctx;
        if (expanded.terms.size() != 1u || !expr_equal(expanded.terms[0], factor))
          single_term_each = false;
        factor_terms.push_back(std::move(expanded.terms));
        if (!ctx.ok) return DistributeResult{{}, ctx};
      }
      if (single_term_each) return DistributeResult{{expression}, ctx};
      std::vector<Expression> partial{number(1)};
      for (const auto& factor : factor_terms) {
        std::vector<Expression> merged;
        for (const Expression& prefix : partial)
          for (const Expression& choice : factor) {
            merged.push_back(make_mul({prefix, choice}));
            if (++ctx.spent > AUDIT_BUDGET) { ctx.ok = false; return DistributeResult{{}, ctx}; }
          }
        partial.swap(merged);
      }
      return DistributeResult{std::move(partial), ctx};
    };
    std::vector<Expression> redistributed;
    DistributeCtx ctx2;
    for (const Expression& term : terms) {
      DistributeResult sub = redistribute(term, ctx2);
      ctx2 = sub.ctx;
      redistributed.insert(redistributed.end(), sub.terms.begin(), sub.terms.end());
    }
    if (!ctx2.ok) return false;
    terms.swap(redistributed);
  }
  flat_ordered_map<AiryBucketKey, std::vector<Expression>, AiryBucketKeyLess> buckets;   // [MAP-VECTOR]
  std::vector<Expression> strays;
  for (const Expression& term : terms) {
    const std::vector<Expression> factors = flatten_mul_factors(term);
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
    return proof_zero(fold_power_expression(coefficient, LAURENT_BUDGET).value, Assumptions());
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

// Resultado de monização: P = p₁/p₂ e Q = q₀/p₂ como Laurent escalado.
struct MonicSystemResult {
  bool ok = false;
  LaurentMap p_map;
  LaurentMap q_map;
};

/**
 * @details Moniza um sistema de segunda ordem exigindo líder único da forma r·x^m e devolvendo P = p₁/p₂ e Q = q₀/p₂ como Laurent escalado.
 * @param spec especificação com coeficientes
 * @param variable variável independente
 * @return P e Q escalados; ok falso quando os três coeficientes não são Laurent ou o líder não é um único monômio não nulo.
 */
MonicSystemResult monic_system(const OdeSpec& spec, const Expression& variable) {
  const LaurentParse leading = laurent_add_of(spec.coeffs[2], variable);
  const LaurentParse first_order = laurent_add_of(spec.coeffs[1], variable);
  const LaurentParse zeroth_order = laurent_add_of(spec.coeffs[0], variable);
  if (!leading.ok || !first_order.ok || !zeroth_order.ok) return MonicSystemResult{};
  if (leading.terms.size() != 1) return MonicSystemResult{};
  const auto entry = leading.terms.begin();
  const auto lead_value = rational_coefficient(entry->second);
  if (!lead_value || lead_value->is_zero()) return MonicSystemResult{};
  const auto inverse = rational_quotient(Rational{1}, *lead_value);
  if (!inverse) return MonicSystemResult{};   // lead_value != 0 garantido acima: defensivo
  const Expression factor = *inverse == Rational{1}
                                ? number(1)
                                : rational(inverse->numerator(), inverse->denominator());
  MonicSystemResult result;
  result.p_map = laurent_scaled(first_order.terms, factor, -entry->first);
  result.q_map = laurent_scaled(zeroth_order.terms, factor, -entry->first);
  result.ok = true;
  return result;
}

// ===== L-QUANTICO: casamento paramétrico de D_nu (ligado a solve_special_ode) =====
// Padrão de coeficientes (Laurent em x, sistema monizado): P vazio (sem termo y') e
// Q com suporte exatamente {0, 2}, Q = A - B·x^2. O sinal de B e o ponto: o
// padrão de Bessel usa |coeficiente| positivo (x^{2c-2} com b^2 positivo) — um
// coeficiente de x^2 positivo (B <= 0) aqui seria a família MODIFICADA,
// recusada por esta camada. B = 1/4 é a forma padrão (constante = nu + 1/2).
// Para B != 1/4, com u = (4B)^{1/4}·x (d^2/dx^2 = sqrt(4B)·d^2/du^2), a
// equação vira d^2y/du^2 + (nu + 1/2 - u^2/4)·y = 0 com nu = A/sqrt(4B) - 1/2
// — a escala sqrt(4B) na derivada SEGUNDA, não na variável, é o que faz o
// termo u^2 fechar em 1/4 (com u = sqrt(4B)·x o coeficiente seria 1/(16B),
// não 1/4). B é racional (B > 0); A é qualquer expressão independente de x
// (constante de Q em Laurent). Com A e sqrt(4B) racionais, nu é racional
// (prova por recorrência em alpha racional); caso contrário nu fica
// SIMBÓLICO/IRRACIONAL — nu = A/sqrt(4B) - 1/2 mantido como expressão
// (ex.: A símbolo, A construído de um símbolo nu, ou A racional com
// sqrt(4B) irracional) e a escala é (4B)^{1/4} exata (racional,
// pow(sqrt(4B), 1/2) ou pow(4B, 1/4) — nenhuma raiz aproximada). A prova
// por resíduo nesse ramo vive na sobrecarga simbólica de
// parabolic_cylindrical_term_proven (recorrência/regra em alpha simbólico).
// Publicação em solve_parabolic_cylindrical_layer (abaixo): só a
// conferência do padrão e a extração de nu/escala vivem aqui.
ParabolicCylindricalMatch match_parabolic_cylindrical_ode(const OdeSpec& spec) {
  ParabolicCylindricalMatch result;
  result.variable = spec.variable ? spec.variable : symbol("x");
  if (!spec.qx.is_null() || spec.coeffs.size() != 3) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  // Líder exatamente 1 (não apenas monizável): um líder r != 1 escalarizará Q e
  // o padrão -1/4 deixará de ser o padrão canônico de D_nu.
  const LaurentParse leading = laurent_add_of(spec.coeffs[2], result.variable);
  if (!leading.ok || leading.terms.size() != 1 || leading.terms.begin()->first != 0) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  const auto lead_value = rational_coefficient(leading.terms.begin()->second);
  if (!lead_value || *lead_value != Rational{1}) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  const MonicSystemResult monic = monic_system(spec, result.variable);
  if (!monic.ok) {
    result.failure = FailureKind::NotSupported;   // coeficientes fora de Laurent em x
    return result;
  }
  const LaurentMap& p_map = monic.p_map;
  const LaurentMap& q_map = monic.q_map;
  if (!p_map.empty()) {
    result.failure = FailureKind::NotSupported;   // termo y' presente: fora de y''+Q(x)y=0
    return result;
  }
  if (q_map.size() != 2 || q_map.count(0) == 0 || q_map.count(2) == 0) {
    result.failure = FailureKind::NotSupported;   // suporte de Q diferente de {0, 2}
    return result;
  }
  const auto quadratic = rational_coefficient(q_map.at(2));
  if (!quadratic || !quadratic->is_negative()) {
    // Coeficiente de x^2 nao racional ou >= 0 (B <= 0): sinal oposto ao de
    // Bessel (+1/4 seria a familia modificada) — recusado por esta camada.
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const Rational b_value = canon_rat_neg(*quadratic);   // B > 0 (racional)
  const Rational four_b = canon_rat_mul(Rational{4}, b_value);
  if (b_value == Rational(1, 4)) {
    // Forma padrão: nu = termo constante de Q menos 1/2, canonicalizado por
    // full_simplify (aceita nu simbólico aqui; a publicação exige inteiro >= 0).
    result.scale = number(1);
    result.scaled = false;
    const Expression constant_cleaned = full_simplify(q_map.at(0));
    const Expression nu_raw =
        make_add({constant_cleaned.is_null() ? q_map.at(0) : constant_cleaned, rational(-1, 2)});
    const Expression nu_cleaned = full_simplify(nu_raw);
    result.nu = nu_cleaned.is_null() ? nu_raw : nu_cleaned;
  } else {
    // Forma escalada. Ramo racional (A e sqrt(4B) racionais): nu racional,
    // spelling histórico preservado. Ramo simbólico/irracional: A qualquer
    // expressão independente de x e sqrt(4B) irracional também casam — nu
    // fica como expressão A/sqrt(4B) - 1/2 (canonicalizada por full_simplify,
    // de modo que uma constante construída de um símbolo nu, ex. 2*nu+1 em
    // B=1, extrai de volta exatamente o símbolo nu). A escala é (4B)^{1/4}:
    // racional quando sqrt(4B) também é quadrado perfeito, senão
    // pow(sqrt(4B), 1/2) quando sqrt(4B) é racional, senão pow(4B, 1/4) —
    // nenhuma raiz aproximada. B simbólico segue recusado (coeficiente de
    // x^2 deve ser racional): a escala (4B)^{1/4} com B livre não é
    // decidível por esta camada.
    const auto a_value = rational_coefficient(q_map.at(0));
    const auto scale_squared = detail::exact_sqrt(four_b);   // sqrt(4B) racional, se for
    if (a_value && scale_squared) {
      const auto a_over_scale_squared = rational_quotient(*a_value, *scale_squared);
      if (!a_over_scale_squared) {
        result.failure = FailureKind::NotSupported;   // sqrt(4B) != 0 (B > 0): defensivo
        return result;
      }
      result.nu = canon_rat_expr(canon_rat_sub(*a_over_scale_squared, Rational(1, 2)));
      if (const auto root = detail::exact_sqrt(*scale_squared)) {
        result.scale = canon_rat_expr(*root);
      } else {
        result.scale = pow(canon_rat_expr(*scale_squared), rational(1, 2));
      }
      result.scaled = true;
    } else {
      // A dependente de x não é constante de Q (Laurent já separou potências
      // de x; qualquer menção residual à variável é forma fora da classe).
      if (mentions_identity(q_map.at(0), result.variable)) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
      const Expression scale_squared_expr =
          scale_squared ? canon_rat_expr(*scale_squared)
                        : pow(canon_rat_expr(four_b), rational(1, 2));
      const Expression a_cleaned = full_simplify(q_map.at(0));
      const Expression nu_raw = make_add({
          make_mul({a_cleaned.is_null() ? q_map.at(0) : a_cleaned,
                    pow(scale_squared_expr, number(-1))}),
          rational(-1, 2)});
      const Expression nu_cleaned = full_simplify(nu_raw);
      result.nu = nu_cleaned.is_null() ? nu_raw : nu_cleaned;
      if (scale_squared) {
        if (const auto root = detail::exact_sqrt(*scale_squared)) {
          result.scale = canon_rat_expr(*root);
        } else {
          result.scale = pow(canon_rat_expr(*scale_squared), rational(1, 2));
        }
      } else {
        result.scale = pow(canon_rat_expr(four_b), rational(1, 4));
      }
      result.scaled = true;
    }
  }
  if (!spec.parameter.is_null() && !equivalent(expand(result.nu), expand(spec.parameter))) {
    result.failure = FailureKind::NotSupported;   // parâmetro declarado conflita com o extraído
    return result;
  }
  result.matched = true;
  return result;
}

// Recorrência de ordem de D_nu (DLMF): D_{k+1}(z) = z·D_k(z) - k·D_{k-1}(z).
// Instanciada em k = nu+1 para eliminar D_{nu+2} do resíduo de segunda derivada.
Expression parabolic_cylindrical_step(long long nu, const Expression& variable) {
  const Expression d_nu =
      special_function(SpecialFunction::ParabolicCylindrical, number(nu), variable);
  const Expression d_nu1 =
      special_function(SpecialFunction::ParabolicCylindrical, number(nu + 1), variable);
  return make_add({make_mul({variable, d_nu1}), make_mul({number(-(nu + 1)), d_nu})});
}

// Recorrência em alpha SIMBÓLICO (Expression livre de x, ex. símbolo nu):
// D_{alpha+2}(z) = z*D_{alpha+1}(z) - (alpha+1)*D_alpha(z). Os deslocamentos
// usam shifted_exponent (o MESMO helper da regra de derivação), de modo que
// o átomo D_{alpha+2} produzido pela derivação dupla e o alvo desta redução
// têm spelling idêntico — requisito do substitute. Para alpha racional o
// chamador usa parabolic_cylindrical_step_at (Rational), sem tocar o caminho
// existente.
Expression parabolic_cylindrical_step_at_expr(const Expression& alpha,
                                              const Expression& argument) {
  const Expression alpha_plus1 = shifted_exponent(alpha, 1);
  const Expression d_alpha =
      special_function(SpecialFunction::ParabolicCylindrical, alpha, argument);
  const Expression d_alpha1 = special_function(SpecialFunction::ParabolicCylindrical,
                                               alpha_plus1, argument);
  return make_add({make_mul({argument, d_alpha1}),
                   make_mul({make_mul({number(-1), alpha_plus1}), d_alpha})});
}

// alpha+2 como DOIS deslocamentos de +1 (espelha a derivação dupla, que
// aplica shifted_exponent duas vezes), não um deslocamento direto de +2.
Expression parabolic_cylindrical_alpha_plus2(const Expression& alpha) {
  return shifted_exponent(shifted_exponent(alpha, 1), 1);
}

// Segunda ordem para nu simbólico: -nu-1 (o D_{-nu-1}(I*x) da segunda
// solução). Canonicalizado por full_simplify (spelling único); o chamador
// passa a expressão VERBATIM à prova, de modo que átomo publicado e átomo
// provado coincidem.
Expression parabolic_cylindrical_second_alpha(const Expression& alpha) {
  const Expression raw = make_add({make_mul({number(-1), alpha}), number(-1)});
  const Expression cleaned = full_simplify(raw);
  return cleaned.is_null() ? raw : cleaned;
}

ParabolicCylindricalVerification verify_parabolic_cylindrical_equation(
    const Expression& nu, const Expression& variable) {
  ParabolicCylindricalVerification result;
  if (variable.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  if (is_symbol(nu)) {
    // ν simbólico (símbolo livre): a regra de derivação e a recorrência
    // valem com ν mantido simbólico — prova o termo D_ν(x) na equação
    // canônica y'' + (ν + 1/2 - x^2/4)y = 0, reduzindo D_{ν+2} pela
    // recorrência em alpha simbólico acima. Sinal de ν é indecidível aqui:
    // nenhuma condição é imposta (o caminho racional decide ν < 0).
    const Expression atom =
        special_function(SpecialFunction::ParabolicCylindrical, nu, variable);
    const auto first = special_derivative(atom, variable);
    if (!first) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const auto second = special_derivative(*first, variable);
    if (!second) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression coefficient =
        make_add({make_add({nu, rational(1, 2)}),
                  make_mul({rational(-1, 4), pow(variable, number(2))})});
    const Expression residual = make_add({*second, make_mul({coefficient, atom})});
    const Expression d_nu2 = special_function(
        SpecialFunction::ParabolicCylindrical, parabolic_cylindrical_alpha_plus2(nu),
        variable);
    const Expression reduced = substitute(
        residual, std::vector<Replacement>{{d_nu2, parabolic_cylindrical_step_at_expr(nu, variable)}});
    result.residual = reduced;
    if (reduced.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    result.verified = equivalent(expand(reduced), number(0)) ||
                      expr_equal(full_simplify(reduced), number(0));
    if (!result.verified) result.failure = FailureKind::NotSupported;
    return result;
  }
  const auto nu_value = nu.try_rational();
  if (!nu_value || nu_value->denominator() != Integer{1} ||
      !nu_value->numerator().fits_long_long()) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  const long long nu_int = nu_value->numerator().to_long_long();
  if (nu_int < 0) {
    result.failure = FailureKind::InvalidArgument;   // fatia contida: nu >= 0 concreto
    return result;
  }
  const Expression atom =
      special_function(SpecialFunction::ParabolicCylindrical, number(nu_int), variable);
  const auto first = special_derivative(atom, variable);
  if (!first) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const auto second = special_derivative(*first, variable);
  if (!second) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const Expression coefficient =
      make_add({make_add({number(nu_int), rational(1, 2)}),
                make_mul({rational(-1, 4), pow(variable, number(2))})});
  const Expression residual = make_add({*second, make_mul({coefficient, atom})});
  // Reduz D_{nu+2} pela recorrência (único átomo acima da janela {D_nu, D_{nu+1}}).
  const Expression d_nu2 =
      special_function(SpecialFunction::ParabolicCylindrical, number(nu_int + 2), variable);
  const Expression reduced =
      substitute(residual, std::vector<Replacement>{{d_nu2, parabolic_cylindrical_step(nu_int, variable)}});
  result.residual = reduced;
  if (reduced.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  result.verified = equivalent(expand(reduced), number(0));
  if (!result.verified) result.failure = FailureKind::NotSupported;
  return result;
}

// ===== L-QUANTICO: camada de publicação de D_nu em SpecialODE =====
// Recorrência em alpha racional qualquer (possivelmente negativo):
// D_{alpha+2}(z) = z*D_{alpha+1}(z) - (alpha+1)*D_alpha(z), instanciada em
// k = alpha+1. Usada para reduzir o único átomo acima da janela {D_alpha,
// D_{alpha+1}} no resíduo de D_alpha(z) com z = x, (4B)^{1/4}*x ou I*(4B)^{1/4}*x.
Expression parabolic_cylindrical_step_at(const Rational& alpha, const Expression& argument) {
  const Rational alpha_plus1 = canon_rat_add(alpha, Rational{1});
  const Expression d_alpha =
      special_function(SpecialFunction::ParabolicCylindrical, canon_rat_expr(alpha), argument);
  const Expression d_alpha1 = special_function(SpecialFunction::ParabolicCylindrical,
                                                canon_rat_expr(alpha_plus1), argument);
  return make_add({make_mul({argument, d_alpha1}),
                   make_mul({canon_rat_expr(canon_rat_neg(alpha_plus1)), d_alpha})});
}

// Argumento escalado de um termo: x ou I*x quando a escala é 1 (forma padrão,
// spelling histórico preservado); (4B)^{1/4}*x ou I*(4B)^{1/4}*x na forma escalada.
// Usado tanto na prova quanto na família publicada, para que as duas casem.
Expression parabolic_cylindrical_argument(const Expression& variable, const Expression& scale,
                                          bool use_i) {
  const auto scale_value = scale.is_null() ? std::nullopt : scale.try_rational();
  if (scale.is_null() || (scale_value && scale_value->is_one()))
    return use_i ? make_mul({imaginary_unit(), variable}) : variable;
  return use_i ? make_mul({imaginary_unit(), scale, variable})
               : make_mul({scale, variable});
}

// ===== Prova por átomo em monômios de expoentes racionais (só alpha simbólico) =====
// full_simplify NÃO dobra c·r^{1/2} com r^{3/2} (medido: o resíduo escalado
// simbólico fica em pow(2,3/2)·D_{alpha+1}·x - 2·pow(2,1/2)·D_{alpha+1}·x,
// que é zero mas não fecha por full_simplify/expand — o caminho racional
// fecha antes, em full_simplify(reduced), por outra via). Esta prova
// SEGUNDA-CHANCE coleta o resíduo expandido por átomo D_alpha/D_{alpha+1}
// e prova cada coeficiente zero como soma de MONÔMIOS no reticulado de
// expoentes racionais: um racional vira expoentes sobre primos (fatoração
// exata em trial division, teto fits_long_long — coeficientes do resíduo
// são pequenos), pow(base racional, e) vira expoentes primos·e, pow(base
// simbólica, e) e átomos viram expoentes sobre o formato do base/átomo,
// e I^2 é reduzido a -1. Monômios com o mesmo vetor de expoentes somam
// sinais; zero em todos os baldes ⇔ resíduo provado zero (unicidade da
// fatoração em Q). Qualquer forma fora do modelo (expoente não-racional,
// soma dentro de fator, base negativa em Pow, termo sem/ com >1 átomo)
// RECUSA — nunca palpite. DEC-13: 0^0 não é dobrado (base 0 em Pow recusa).
std::optional<std::map<long long, long long>> factor_prime_exponents(long long value) {
  if (value < 1) return std::nullopt;
  std::map<long long, long long> exponents;
  long long n = value;
  for (long long p = 2; p <= n / p; ++p) {
    if (n % p != 0) continue;
    long long count = 0;
    while (n % p == 0) { n /= p; ++count; }
    exponents[p] += count;
  }
  if (n > 1) exponents[n] += 1;
  return exponents;
}

std::map<long long, Rational> add_prime_exponent(std::map<long long, Rational> primes,
                                                 long long prime, Rational delta) {
  const Rational next = primes.count(prime) ? canon_rat_add(primes[prime], delta) : delta;
  if (next.is_zero()) primes.erase(prime);
  else primes[prime] = next;
  return primes;
}

std::map<long long, Rational> add_rational_prime_factors(std::map<long long, Rational> primes,
                                                          const Rational& value) {
  // value != 0 (chamador trata 0 como termo nulo e extrai o sinal antes).
  // Numerador entra com expoente +, denominador com - (fatorações separadas).
  const Integer numerator = value.numerator().is_negative() ? value.numerator().abs() : value.numerator();
  const Integer denominator = value.denominator();
  if (!numerator.fits_long_long() || !denominator.fits_long_long()) return primes;
  const auto num_counts = factor_prime_exponents(numerator.to_long_long());
  if (!num_counts) return primes;
  const auto den_counts = factor_prime_exponents(denominator.to_long_long());
  if (!den_counts) return primes;
  for (const auto& entry : *num_counts)
    primes = add_prime_exponent(primes, entry.first, Rational(entry.second, 1));
  for (const auto& entry : *den_counts)
    primes = add_prime_exponent(primes, entry.first, Rational(-entry.second, 1));
  return primes;
}

// Resultado da divisão de uma soma: termos achatados e orçamento restante.
struct SplitAddTermsResult {
  std::vector<Expression> terms;
  unsigned budget = 0;
};

SplitAddTermsResult split_add_terms(const Expression& expression, unsigned budget) {
  if (--budget == 0) return SplitAddTermsResult{{}, budget};
  if (expression.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> terms;
    for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
      SplitAddTermsResult sub = split_add_terms(ast_arg_at(expression, i), budget);
      budget = sub.budget;
      terms.insert(terms.end(), sub.terms.begin(), sub.terms.end());
    }
    return SplitAddTermsResult{std::move(terms), budget};
  }
  return SplitAddTermsResult{{expression}, budget};
}

// Analisa UM termo expandido: exatamente um átomo ParabolicCylindrical,
// resto monômio. Devolve a chave canônica (balde do átomo + vetor de
// expoentes FRACIONÁRIOS) e o coeficiente racional (parte inteira dos
// expoentes primos, ex.: 2·2^{1/2} vira coeficiente 2 com expoente
// fracionário 1/2 — sem essa separação, -2·2^{1/2} repetido como dois
// termos -2^{1/2} não cancelaria com +2^{3/2}); nullopt para fora do
// modelo (termo nulo é sinalizado por is_zero).
struct MonomialParse {
  bool is_zero = false;
  std::string key;
  Rational coefficient{1, 1};
};

Rational prime_power_rational(long long prime, long long power) {
  Rational result(1, 1);
  const Rational base(prime, 1);
  for (long long i = 0; i < (power >= 0 ? power : -power); ++i)
    result = canon_rat_mul(result, base);
  if (power >= 0) return result;
  const auto inverse = canon_rat_div(Rational(1, 1), result);
  return inverse ? *inverse : Rational(1, 1);   // result != 0 (prime >= 2): defensivo
}

std::optional<MonomialParse> parse_residual_monomial(const Expression& term) {
  const std::vector<Expression> factors = flatten_mul_factors(term);
  std::map<long long, Rational> primes;
  std::map<std::string, Rational> atoms;
  long long sign = 1;
  std::string atom_bucket;
  int atom_count = 0;
  for (const Expression& factor : factors) {
    if (is_custom_function(factor) && ast_arg_count(factor) == 2 &&
        custom_function_name(factor).text() == "ParabolicCylindrical") {
      ++atom_count;
      atom_bucket = format(ast_arg_at(factor, 0)) + "|" + format(ast_arg_at(factor, 1));
      continue;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Add))
      return std::nullopt;   // soma dentro de fator: fora do modelo monômio
    if (const auto value = factor.try_rational()) {
      if (value->is_zero()) return MonomialParse{true, {}, Rational{1, 1}};
      if (value->is_one()) continue;
      if (value->is_negative()) sign = -sign;
      primes = add_rational_prime_factors(primes, *value);
      continue;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow)) {
      const Expression base = ast_arg_at(factor, 0);
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (!exponent) return std::nullopt;   // expoente não-racional: fora do modelo
      if (const auto base_value = base.try_rational()) {
        if (base_value->is_zero()) return std::nullopt;   // DEC-13: 0^e não dobra
        if (base_value->is_negative()) {
          if (exponent->denominator() != Integer{1}) return std::nullopt;
          if (exponent->numerator().to_long_long() % 2 != 0) sign = -sign;
          const Rational abs_base = canon_rat_neg(*base_value);
          // reentra como base positiva com o mesmo expoente:
          if (!abs_base.numerator().fits_long_long() || !abs_base.denominator().fits_long_long())
            return std::nullopt;
          const auto num_c = factor_prime_exponents(abs_base.numerator().to_long_long());
          if (!num_c) return std::nullopt;
          const auto den_c = factor_prime_exponents(abs_base.denominator().to_long_long());
          if (!den_c) return std::nullopt;
          for (const auto& e : *num_c)
            primes = add_prime_exponent(primes, e.first,
                                        canon_rat_mul(Rational(e.second, 1), *exponent));
          for (const auto& e : *den_c)
            primes = add_prime_exponent(primes, e.first,
                                        canon_rat_mul(Rational(-e.second, 1), *exponent));
          continue;
        }
        if (!base_value->numerator().fits_long_long() || !base_value->denominator().fits_long_long())
          return std::nullopt;
        const auto num_c = factor_prime_exponents(base_value->numerator().to_long_long());
        if (!num_c) return std::nullopt;
        const auto den_c = factor_prime_exponents(base_value->denominator().to_long_long());
        if (!den_c) return std::nullopt;
        for (const auto& e : *num_c)
          primes = add_prime_exponent(primes, e.first,
                                      canon_rat_mul(Rational(e.second, 1), *exponent));
        for (const auto& e : *den_c)
          primes = add_prime_exponent(primes, e.first,
                                      canon_rat_mul(Rational(-e.second, 1), *exponent));
      } else {
        const std::string base_key = format(base);
        const Rational next = atoms.count(base_key) ? canon_rat_add(atoms[base_key], *exponent)
                                                    : *exponent;
        if (next.is_zero()) atoms.erase(base_key);
        else atoms[base_key] = next;
      }
      continue;
    }
    if (expr_equal(factor, imaginary_unit())) {
      const Rational next = atoms.count("I") ? canon_rat_add(atoms["I"], Rational(1, 1)) : Rational(1, 1);
      atoms["I"] = next;
      continue;
    }
    const std::string atom_key = format(factor);
    const Rational next = atoms.count(atom_key) ? canon_rat_add(atoms[atom_key], Rational(1, 1))
                                                : Rational(1, 1);
    atoms[atom_key] = next;
  }
  if (atom_count != 1) return std::nullopt;   // stray ou produto de átomos: fora do modelo
  // I^2 = -1: expoente inteiro de I reduz mod 2 (sinal se par e != 0).
  if (const auto it = atoms.find("I"); it != atoms.end() && it->second.denominator() == Integer{1}) {
    const long long power = it->second.numerator().to_long_long();
    if (power % 2 == 0) {
      if ((power / 2) % 2 != 0) sign = -sign;
      atoms.erase(it);
    } else {
      it->second = Rational(1, 1);
    }
  }
  // Separa cada expoente primo em parte inteira (vai para o coeficiente
  // racional) + parte fracionária em [0,1) (vai para a chave). Assim
  // 2^{3/2} e 2·2^{1/2} têm a MESMA chave e coeficientes +2 e -2.
  Rational coefficient(sign >= 0 ? Rational(1, 1) : Rational(-1, 1));
  std::map<long long, Rational> fractional_primes;
  for (const auto& entry : primes) {
    if (!entry.second.numerator().fits_long_long() || !entry.second.denominator().fits_long_long())
      return std::nullopt;
    const long long num = entry.second.numerator().to_long_long();
    const long long den = entry.second.denominator().to_long_long();
    if (den <= 0) return std::nullopt;
    const long long whole = num >= 0 ? num / den : -((-num + den - 1) / den);   // floor
    const Rational fractional = canon_rat_sub(entry.second, Rational(whole, 1));
    if (!fractional.is_zero()) fractional_primes[entry.first] = fractional;
    coefficient = canon_rat_mul(coefficient, prime_power_rational(entry.first, whole));
  }
  std::string key = atom_bucket;
  for (const auto& entry : fractional_primes)
    key += "#" + std::to_string(entry.first) + "^" + format(canon_rat_expr(entry.second));
  for (const auto& entry : atoms)
    key += "@" + entry.first + "^" + format(canon_rat_expr(entry.second));
  return MonomialParse{false, key, coefficient};
}

// Quarta chance (só chamada após expand/full_simplify/full_simplify(expand)
// falharem): prova o resíduo reduzido por coleta de monômios por átomo.
bool parabolic_cylindrical_monomial_proven(const Expression& reduced) {
  const Expression expanded = expand(reduced);
  if (expanded.is_null()) return false;
  const SplitAddTermsResult split = split_add_terms(expanded, LAURENT_BUDGET);
  if (split.terms.empty() || split.budget == 0) return false;
  const std::vector<Expression>& terms = split.terms;
  std::map<std::string, Rational> totals;
  for (const Expression& term : terms) {
    const auto parsed = parse_residual_monomial(term);
    if (!parsed) return false;   // termo fora do modelo monômio: sem prova
    if (parsed->is_zero) continue;
    totals[parsed->key] = totals.count(parsed->key) ? canon_rat_add(totals[parsed->key], parsed->coefficient)
                                                   : parsed->coefficient;
  }
  if (totals.empty()) return true;   // resíduo era só termos nulos
  for (const auto& entry : totals)
    if (!entry.second.is_zero()) return false;
  return true;
}

// Prova de resíduo de UM termo D_alpha(z), z = escala*x (use_i=false) ou
// z = I*escala*x, contra a EDO ORIGINAL da spec (coeffs[0..2], não só a forma
// canônica): deriva duas vezes pela regra declarada (regra da cadeia na
// escala constante), reduz D_{alpha+2}(z) pela recorrência acima e exige zero
// provado (expand, depois full_simplify como segunda chance — mesma
// disciplina de proof_zero, sem nova verdade). Reúsa a mesma maquinaria de
// D_nu da forma padrão; só alpha/escala são racionais gerais.
bool parabolic_cylindrical_term_proven(const OdeSpec& spec, const Expression& variable,
                                       const Rational& alpha, bool use_i,
                                       const Expression& scale) {
  if (spec.coeffs.size() != 3u) return false;
  const Expression argument = parabolic_cylindrical_argument(variable, scale, use_i);
  const Expression atom =
      special_function(SpecialFunction::ParabolicCylindrical, canon_rat_expr(alpha), argument);
  const auto first = special_derivative(atom, variable);
  if (!first) return false;
  const auto second = special_derivative(*first, variable);
  if (!second) return false;
  const Expression residual = make_add({make_mul({spec.coeffs[0], atom}),
                                        make_mul({spec.coeffs[1], *first}),
                                        make_mul({spec.coeffs[2], *second})});
  const Expression d_alpha2 = special_function(
      SpecialFunction::ParabolicCylindrical, canon_rat_expr(canon_rat_add(alpha, Rational{2})),
      argument);
  const Expression reduced = substitute(
      residual, std::vector<Replacement>{{d_alpha2, parabolic_cylindrical_step_at(alpha, argument)}});
  if (reduced.is_null()) return false;
  if (equivalent(expand(reduced), number(0))) return true;
  if (expr_equal(full_simplify(reduced), number(0))) return true;
  const Expression expanded = expand(reduced);
  return !expanded.is_null() && expr_equal(full_simplify(expanded), number(0));
}

// Sobrecarga simbólica de parabolic_cylindrical_term_proven: alpha é uma
// Expression mantida VERBATIM (símbolo livre ν, ou -ν-1 da segunda ordem).
// Alpha racional delega ao caminho racional acima; alpha não-racional usa
// special_derivative duas vezes e reduz D_{alpha+2} pela recorrência em
// alpha simbólico (shifted_exponent), com os mesmos três testes de zero
// (expand / full_simplify / full_simplify(expand)). Sem nova verdade: a
// recorrência e a regra de derivação valem para alpha simbólico, e a prova
// exige o mesmo resíduo provadamente zero na EDO original.
bool parabolic_cylindrical_term_proven(const OdeSpec& spec, const Expression& variable,
                                       const Expression& alpha, bool use_i,
                                       const Expression& scale) {
  if (const auto rational_alpha = alpha.try_rational())
    return parabolic_cylindrical_term_proven(spec, variable, *rational_alpha, use_i, scale);
  if (spec.coeffs.size() != 3u) return false;
  const Expression argument = parabolic_cylindrical_argument(variable, scale, use_i);
  const Expression atom =
      special_function(SpecialFunction::ParabolicCylindrical, alpha, argument);
  const auto first = special_derivative(atom, variable);
  if (!first) return false;
  const auto second = special_derivative(*first, variable);
  if (!second) return false;
  const Expression residual = make_add({make_mul({spec.coeffs[0], atom}),
                                        make_mul({spec.coeffs[1], *first}),
                                        make_mul({spec.coeffs[2], *second})});
  const Expression d_alpha2 = special_function(
      SpecialFunction::ParabolicCylindrical, parabolic_cylindrical_alpha_plus2(alpha), argument);
  const Expression reduced = substitute(
      residual, std::vector<Replacement>{{d_alpha2, parabolic_cylindrical_step_at_expr(alpha, argument)}});
  if (reduced.is_null()) return false;
  if (equivalent(expand(reduced), number(0))) return true;
  if (expr_equal(full_simplify(reduced), number(0))) return true;
  const Expression expanded = expand(reduced);
  if (!expanded.is_null() && expr_equal(full_simplify(expanded), number(0))) return true;
  // Quarta chance, só simbólico/escalado: coleta por átomo em monômios de
  // expoentes racionais (full_simplify não dobra c·r^{1/2} com r^{3/2}).
  // Sem prova aqui também ⇒ ResourceLimit no chamador, nunca palpite.
  return parabolic_cylindrical_monomial_proven(reduced);
}

/**
 * @details Publica C1*D_nu(escala*x) + C2*D_{-nu-1}(I*escala*x) para
 * y''+(A-B*x^2)y=0, com escala = (4B)^{1/4} e nu = A/sqrt(4B) - 1/2, provando cada
 * termo por resíduo zero na EDO original. Forma padrão (B=1/4, escala 1):
 * nu inteiro >= 0, como na fatia anterior. Forma escalada (B != 1/4): nu
 * racional >= 0, OU nu simbólico/irracional mantido como expressão
 * A/sqrt(4B) - 1/2 (A independente de x; sqrt(4B) irracional também
 * casa). Forma padrão com nu um SÍMBOLO LIVRE: publica
 * D_nu(x) + D_{-nu-1}(I*x) mantendo nu simbólico, provando cada termo pela
 * sobrecarga simbólica de parabolic_cylindrical_term_proven (recorrência e
 * regra de derivação em alpha simbólico). Na forma escalada simbólica/
 * irracional publica-se D_nu((4B)^{1/4}*x) + D_{-nu-1}(I*(4B)^{1/4}*x)
 * pela MESMA sobrecarga (nu e -nu-1 verbatim, escala constante em x).
 * Sem parâmetro, nu é extraído de A e B; com parâmetro, ele deve
 * coincidir com o extraído (casamento).
 * @param spec especificação com coeffs, opcionalmente parameter (= nu) e variable
 * @return família verificada e flag indicando se o padrão casou; InvalidArgument
 * quando o padrão casa mas nu está fora da fatia (negativo decidível, ou
 * fracionário na forma padrão, ou não-racional não-simbólico na forma
 * padrão — ex. sqrt(2)), ResourceLimit quando casou mas a prova do
 * resíduo falhou (incl. forma escalada simbólica/irracional sem prova).
 */
std::pair<SymbolicOdeResult, bool> solve_parabolic_cylindrical_layer(const OdeSpec& spec) {
  SymbolicOdeResult result;
  const ParabolicCylindricalMatch match =
      ::symmath::special::match_parabolic_cylindrical_ode(spec);
  if (!match.matched) return std::make_pair(result, false);
  const Expression variable = match.variable;
  const Expression scale = match.scale.is_null() ? number(1) : match.scale;
  const auto nu_value = match.nu.try_rational();
  if (!nu_value) {
    // ν não-racional: na forma padrão, só SÍMBOLO LIVRE (ν não-racional
    // não-simbólico, ex. sqrt(2), segue recusa nomeada). Na forma
    // ESCALADA, ν simbólico/IRracional (expressão A/sqrt(4B) - 1/2,
    // independente de x) é publicado mantendo ν verbatim — a prova é a
    // mesma sobrecarga simbólica de parabolic_cylindrical_term_proven;
    // sem prova, ResourceLimit, nunca palpite. B simbólico já recusou
    // no casamento (coeficiente de x^2 racional).
    if (((!match.scaled && is_symbol(match.nu)) || match.scaled) &&
        !mentions_identity(match.nu, variable)) {
      const Expression second_alpha = parabolic_cylindrical_second_alpha(match.nu);
      const Expression first_atom = special_function(
          SpecialFunction::ParabolicCylindrical, match.nu,
          parabolic_cylindrical_argument(variable, scale, false));
      const Expression second_atom = special_function(
          SpecialFunction::ParabolicCylindrical, second_alpha,
          parabolic_cylindrical_argument(variable, scale, true));
      if (!parabolic_cylindrical_term_proven(spec, variable, match.nu, false, scale) ||
          !parabolic_cylindrical_term_proven(spec, variable, second_alpha, true, scale)) {
        result.failure = FailureKind::ResourceLimit;   // padrão casou, prova não fechou: nada publicado
        return std::make_pair(result, true);
      }
      const auto constants =
          fresh_constants({spec.coeffs[0], spec.coeffs[1], spec.coeffs[2], match.nu}, 2);
      result.family = make_add({make_mul({constants[0].second, first_atom}),
                                make_mul({constants[1].second, second_atom})});
      for (const auto& constant : constants) result.constants.push_back(constant.first);
      result.residual_verified = true;
      result.status = SolveStatus::Generic;   // independência da base não provada por máquina
      return std::make_pair(result, true);
    }
    result.failure = FailureKind::InvalidArgument;   // nu não-racional não-simbólico / forma escalada
    return std::make_pair(result, true);
  }
  if (match.scaled) {
    if (nu_value->is_negative()) {
      result.failure = FailureKind::InvalidArgument;   // nu >= 0 na fatia escalada
      return std::make_pair(result, true);
    }
  } else if (nu_value->denominator() != Integer{1} ||
             !nu_value->numerator().fits_long_long() || nu_value->numerator().is_negative()) {
    result.failure = FailureKind::InvalidArgument;   // forma padrão: nu inteiro >= 0 concreto
    return std::make_pair(result, true);
  }
  const Rational second_alpha =
      canon_rat_neg(canon_rat_add(*nu_value, Rational{1}));   // -nu-1
  const Expression first_atom = special_function(
      SpecialFunction::ParabolicCylindrical, canon_rat_expr(*nu_value),
      parabolic_cylindrical_argument(variable, scale, false));
  const Expression second_atom = special_function(
      SpecialFunction::ParabolicCylindrical, canon_rat_expr(second_alpha),
      parabolic_cylindrical_argument(variable, scale, true));
  if (!parabolic_cylindrical_term_proven(spec, variable, *nu_value, false, scale) ||
      !parabolic_cylindrical_term_proven(spec, variable, second_alpha, true, scale)) {
    result.failure = FailureKind::ResourceLimit;   // padrão casou, prova não fechou: nada publicado
    return std::make_pair(result, true);
  }
  const auto constants =
      fresh_constants({spec.coeffs[0], spec.coeffs[1], spec.coeffs[2], match.nu}, 2);
  result.family = make_add({make_mul({constants[0].second, first_atom}),
                            make_mul({constants[1].second, second_atom})});
  for (const auto& constant : constants) result.constants.push_back(constant.first);
  result.residual_verified = true;
  result.status = SolveStatus::Generic;   // independência da base não provada por máquina
  return std::make_pair(result, true);
}

/**
 * @details Monta o fator de peso x^a de uma família, omitindo-o quando o peso é zero.
 * @param variable variável do peso
 * @param weight peso racional a
 * @return fator x^a; nulo quando a é zero.
 */
Expression weight_factor(const Expression& variable, const Rational& weight) {
  if (weight.is_zero()) return Expression();
  return pow(variable, rational((weight).numerator(), (weight).denominator()));
}

// Resultado da montagem de família: família e identificadores das constantes frescas.
struct AssembledFamily {
  Expression family;
  std::vector<Identifier> names;
};

/**
 * @details Monta a família x^a·{C₁·Z_ν(u) + C₂·Z₂_ν(u)} com constantes frescas publicadas em ordem determinística.
 * @param proposal proposta de casamento paramétrico
 * @param spec especificação com coeficientes e parâmetro
 * @param variable variável independente
 * @return família montada e identificadores das constantes.
 */
AssembledFamily assemble_family(const MatchProposal& proposal, const OdeSpec& spec,
                                 const Expression& variable) {
  const Expression weight = weight_factor(variable, proposal.weight);
  const auto constants = fresh_constants({spec.coeffs[0], spec.coeffs[1], spec.coeffs[2],
                                            spec.parameter},
                                           2);
  auto basis_term = [&](int index) {
    const Expression atom =
        special_function(kind_at(index), spec.parameter, proposal.argument);
    return weight.is_null() ? atom : make_mul({weight, atom});
  };
  std::vector<Expression> family_terms;
  family_terms.push_back(make_mul({constants[0].second, basis_term(proposal.first)}));
  family_terms.push_back(make_mul({constants[1].second, basis_term(proposal.first + 1)}));
  return AssembledFamily{make_add(family_terms),
                         {constants[0].first, constants[1].first}};
}

/**
 * @details Resolve a camada de Airy sem parâmetro, incluindo a escala paramétrica y'' + K·x·y = 0 com argumento −K^(1/3)·x e condição nonzero(K), somente com o resíduo provado.
 * @param spec especificação de segunda ordem homogênea
 * @return família verificada e flag indicando se a forma casou; ResourceLimit quando a forma casou mas a prova falhou.
 */
std::pair<SymbolicOdeResult, bool> solve_airy_layer(const OdeSpec& spec) {
  SymbolicOdeResult result;
  const Expression variable = spec.variable ? spec.variable : symbol("x");
  if (!spec.qx.is_null() || spec.coeffs.size() != 3u)
    return std::make_pair(result, false);                                   // forma fora ⇒ chamador mantém contrato antigo
  const MonicSystemResult monic = monic_system(spec, variable);
  if (!monic.ok) return std::make_pair(result, false);
  const LaurentMap& p_map = monic.p_map;
  const LaurentMap& q_map = monic.q_map;
  if (!p_map.empty() || q_map.size() != 1u || !q_map.count(1))
    return std::make_pair(result, false);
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
    if (coefficient_is_provably_zero(slope_expr)) return std::make_pair(result, false);
    // Limpeza de spelling do leitor Laurent: a monização carrega cascas de unidade (medido:
    // mul(1,mul(1,k))) — identidades do anel, não matemática nova; canonicalização pura.
    const Expression cleaned = full_simplify(slope_expr);
    slope_used = cleaned.is_null() ? slope_expr : cleaned;
    // Classe exige K independente de x: a cadeia do resíduo deriva potências de K como constantes.
    if (mentions_identity(slope_used, variable)) return std::make_pair(result, false);
    // λ = −K^(1/3): qualquer raiz de λ³=−K resolve a EDO; a casa escolhe a raiz PRINCIPAL e a
    // documentação fixa a escolha (condicionante (c)) — nenhuma ambiguidade silenciosa.
    // Canonicaliza o argumento na construção: quando K é cubo perfeito racional, a dobra de
    // potência exata (A2) vira o argumento literal (ex.: −(−8)^(1/3)·x → 2x) — a MESMA forma
    // que special_derivative produz, sem a qual o auditório de resíduo não casa os átomos.
    argument = full_simplify(make_mul(
        {number(-1), pow(slope_used, rational((Rational(1, 3)).numerator(), (Rational(1, 3)).denominator())), variable}));
  }
  const auto constants = fresh_constants(spec.coeffs, 2);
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
    return std::make_pair(result, true);   // forma casou; só a prova do resíduo falhou
  }
  result.residual_verified = true;
  result.status = SolveStatus::Generic;   // independência da base é teorema clássico não-provado máquina
  return std::make_pair(result, true);
}

SymbolicOdeResult solve_special_ode(const OdeSpec& spec) {
  SymbolicOdeResult result;
  /* quântico-1d (ITEM-2a): entrada SEM parâmetro tenta primeiro a camada AIRY (única família
   * de aridade 1). Fora da forma Airy o contrato anterior é preservado byte a byte:
   * InvalidArgument por ausência de parâmetro — nenhuma capacidade existente muda de comportamento. */
  if (spec.parameter.is_null()) {
    const auto [airy, shape_matched] = solve_airy_layer(spec);
    if (shape_matched || !airy.family.is_null()) return airy;
    /* L-QUANTICO: sem parâmetro, o casamento de D_nu extrai nu do termo constante
     * (nu + 1/2). Padrão casado com nu inteiro >= 0 ou ν símbolo livre publica a
     * família provada; nu fracionário/negativo ou não-racional não-simbólico
     * segue InvalidArgument (contrato anterior preservado). */
    const auto [parabolic, parabolic_matched] = solve_parabolic_cylindrical_layer(spec);
    if (parabolic_matched) return parabolic;
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  /* L-QUANTICO: com parâmetro, o padrão de D_nu tem precedência sobre o casamento
   * de Bessel (sinal -1/4, incompatível com o padrão paramétrico de Bessel). */
  {
    const auto [parabolic, parabolic_matched] = solve_parabolic_cylindrical_layer(spec);
    if (parabolic_matched) return parabolic;
  }
  const FailureKind gate = special_input_failure(spec);
  if (gate != FailureKind::None) { result.failure = gate; return result; }
  const Expression variable = spec.variable ? spec.variable : symbol("x");
  const MonicSystemResult monic = monic_system(spec, variable);
  if (!monic.ok) {
    result.failure = FailureKind::NotSupported;   // coeficientes fora de Laurent em x
    return result;
  }
  MatchProposal proposal = match_parametric(monic.p_map, monic.q_map);
  if (!proposal.ok) {
    result.failure = FailureKind::NotSupported;   // forma fora da classe (camada 3: AUSÊNCIA)
    return result;
  }
  proposal.argument = build_argument(variable, proposal.multiplier, proposal.power);
  const AssembledFamily assembled = assemble_family(proposal, spec, variable);
  result.family = assembled.family;
  result.constants = assembled.names;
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

// Portas publicas (symmath::): delegam para a camada interna special:: acima, que
// tem acesso aos helpers Laurent/monic_system; nenhuma logica duplicada aqui.
ParabolicCylindricalMatch match_parabolic_cylindrical_ode(const OdeSpec& spec) {
  return special::match_parabolic_cylindrical_ode(spec);
}

ParabolicCylindricalVerification verify_parabolic_cylindrical_equation(
    const Expression& nu, const Expression& variable) {
  return special::verify_parabolic_cylindrical_equation(nu, variable);
}

std::optional<double> parabolic_cylindrical_value(long long nu, double x) {
  if (nu < 0 || !std::isfinite(x) || std::fabs(x) > 10.0) return std::nullopt;
  const double envelope = std::exp(-x * x / 4.0);
  if (nu == 0) return envelope;
  double previous = envelope;   // D_0
  double current = x * envelope;   // D_1
  for (long long k = 1; k < nu; ++k) {
    const double next = x * current - static_cast<double>(k) * previous;
    previous = current;
    current = next;
    if (!std::isfinite(current)) return std::nullopt;
  }
  return current;
}

}  // namespace symmath
