// integ_trigpow.cpp — normalizador de base de potências (UNIDADE 5). Ver o header para o contrato.
// Regras MECÂNICAS citadas na tabela G&R: piragráficas 2.511/2.512 (sen/cos) e 2.414 família
// (sinh/cosh); peel de expoente ímpar é a lei de expoentes a^k = a·a^{k−1}. Nada de forma
// específica casada: qualquer potência de base coberta passa pelas mesmas duas regras.
#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "integ_trigpow.hpp"

#include "calc_detail.hpp"

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/polynomial.hpp"

#include <vector>

namespace symmath {
namespace calc_integ {

namespace {

constexpr long long kTwo = 2;

/**
 * @details Piragráfica em nós Pow: cos²t → 1 − sin²t; cosh²t → 1 + sinh²t (ambas incondicionais).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note GÊMEO CONSCIENTE: src/internal/trig_identities.cpp também reescreve cos²→1−sin² no motor geral,
 * mas LÁ sinh/cosh são reescritos via exp ANTES de qualquer piragráfica — nesta camada de prova
 * de integração as quatro bases precisam coexistir simultâneas, por isso a regra reexiste (decisão
 * registrada na revisão da Unidade 5; fundir exigiria unificar os dois pipelines de rewrite).
 * Reescritas de QUADRADO-RECÍPROCO das duas famílias trig/hiperbólica (mantêm
 * pythagorean_node sob o teto de linhas): as regras são derivadas da piragórica já
 * presente ÷ quadrado da base — nada de lookup.
 * tanh²t = sinh²/cosh² = (cosh²−1)/cosh² = 1 − cosh(t)^{−2}      [DEC-06=B]
 * tan²t  = sen²/cos²  = (1−cos²)/cos²  = cos(t)^{−2} − 1          [INT-01/SR-61 · G&R 2.527-3]
 * Só expoente LITERAL 2 sobre Fn(Tanh|Tan): as recorrências U5 (Sin/Cos/Sinh/Cosh) não são
 * tocadas — rama aditiva sem interferência nas provas existentes (ctest integral do lote).
 */
std::optional<Expression> squared_reciprocal_of(FnKind kind, const Expression& angle) {
  if (kind == FnKind::Tanh)
    return make_add({number(1),
                     make_mul({number(-1),
                              make_pow(make_fn(FnKind::Cosh, {angle}), number(-kTwo))})});
  if (kind == FnKind::Tan)
    return make_add({make_pow(make_fn(FnKind::Cos, {angle}), number(-kTwo)), number(-1)});
  return std::nullopt;
}

/**
 * @details Reescreve um nó de quadrado cos²/sinh² (ou tan²/tanh²) para a base piragráfica em sin/sinh ou recíproca correspondente.
 * @param node nó Pow candidato.
 * @return Expressão reescrita, ou nullopt quando o nó não é quadrado de base coberta.
 */
std::optional<Expression> pythagorean_node(const Expression& node) {
  if (node.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  if (ast_arg_count(node) != 2 || ast_arg_at(node, 0).type() != identity_of(FunctionalNodeType::Fn) ||
      ast_arg_count(ast_arg_at(node, 0)) != 1)
    return std::nullopt;
  const Expression base = ast_arg_at(node, 0);
  const auto exponent = ast_arg_at(node, 1).try_rational();
  if (!exponent || *exponent != Rational(kTwo)) return std::nullopt;
  const Expression angle = ast_arg_at(base, 0);
  const auto kind = base.fn_kind();
  if (kind == FnKind::Cos) {
    const Expression partner =
        make_pow(make_fn(FnKind::Sin, {angle}), number(kTwo));
    return make_add({number(1), make_mul({number(-1), partner})});
  }
  if (kind == FnKind::Cosh) {
    const Expression partner =
        make_pow(make_fn(FnKind::Sinh, {angle}), number(kTwo));
    return make_add({number(1), partner});
  }
  // [DEC-06=B + INT-01/SR-61] quadrados-recíprocos tanh²/tan²: ver squared_reciprocal_of acima
  // (gemelas da piragórica Cos/Cosh ÷ quadrado da base; recíproco como açúcar Pow).
  if (const auto hit = squared_reciprocal_of(kind, angle)) return hit;
  return std::nullopt;   // sin²/sen² já estão na base-alvo: sem reescrita
}

/**
 * @details [BUG-INT/campanha grupo 4] ESPELHO da piragráfica: sen²t → 1 − cos²t e sinh²t → cosh²t − 1.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note A piragráfica original reescreve cos² (base-alvo par sin/cos); identidades cuja prova domina-se
 * em COS (d/dx das recorrências U5 de ∫cosⁿ, G&R 2.512) emperravam porque cos·cos³ dobra em
 * cos⁴ e só cos² reescreve. Tentativa ADITIVA em power_basis_equal (ordem A/B preservada; o
 * espelho é TENTADO A MAIS): nada do que provava antes para de provar — abre apenas identidades
 * antes não prováveis. MEDIDO antes (evidence/bugint/g4_dbg3): primitiva U5 de cos^4 confirmava 0.
 */
std::optional<Expression> mirrored_pythagorean_node(const Expression& node) {
  if (node.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  if (ast_arg_count(node) != 2 || ast_arg_at(node, 0).type() != identity_of(FunctionalNodeType::Fn) ||
      ast_arg_count(ast_arg_at(node, 0)) != 1)
    return std::nullopt;
  const Expression base = ast_arg_at(node, 0);
  const auto exponent = ast_arg_at(node, 1).try_rational();
  if (!exponent || *exponent != Rational(kTwo)) return std::nullopt;
  const Expression angle = ast_arg_at(base, 0);
  const auto kind = base.fn_kind();
  if (kind == FnKind::Sin)
    return make_add({number(1),
                     make_mul({number(-1),
                              make_pow(make_fn(FnKind::Cos, {angle}), number(kTwo))})});
  if (kind == FnKind::Sinh)
    return make_add({make_pow(make_fn(FnKind::Cosh, {angle}), number(kTwo)), number(-1)});
  return std::nullopt;
}

/**
 * @details Peel de expoente ÍMPAR k ≥ 3 nas quatro bases cobertas: f^k → f·f^{k−1} (lei de expoentes; expõe o fator par à piragráfica recursivamente — base para as primitivas de potências ímpares, G&R 2.511-3/2.512-3 e 2.414 ímpares).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> odd_peel_node(const Expression& node) {
  if (node.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  if (ast_arg_count(node) != 2 || ast_arg_at(node, 0).type() != identity_of(FunctionalNodeType::Fn) ||
      ast_arg_count(ast_arg_at(node, 0)) != 1)
    return std::nullopt;
  const Expression base = ast_arg_at(node, 0);
  const auto exponent = ast_arg_at(node, 1).try_rational();
  const auto kind = base.fn_kind();
  const bool peelable = kind == FnKind::Sin || kind == FnKind::Cos ||
                        kind == FnKind::Sinh || kind == FnKind::Cosh;
  if (!peelable || !exponent || !exponent->is_integer()) return std::nullopt;
  const auto& power = exponent->numerator();
  if (!power.fits_long_long()) return std::nullopt;
  const long long value = power.to_long_long();
  if (value < 3 || value % 2 == 0) return std::nullopt;
  return make_mul({base, make_pow(base, number(value - 1))});
}

/**
 * @details Metade mecânica (factor comum das fórmulas de produto-soma).
 * @return Expression produzido pela operação.
 */
Expression scale_half(const Expression& expr) {
  return calc_detail::fold_exact(make_mul({rational(1, 2), expr}));
}

/**
 * @details Símbolo livre do argumento (variável para o collect que funde termos como 2x+x → 3x).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> free_symbol_of(const Expression& node) {
  if (node.is_null()) return std::nullopt;
  if (node.type() == identity_of(AtomicNodeType::Symbol) || node.type() == identity_of(AtomicNodeType::Constant)) return node;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression arg = ast_arg_at(node, ast_arg_i);
    if (const auto found = free_symbol_of(arg)) return found;
  }
  return std::nullopt;
}

/**
 * @details Normalização de ANEL do ângulo: soma algébrica de monômios lineares (collect sobre a variável encontrada); sem variável ou não-polinomial → retorna o próprio (íntegro).
 * @return Expression produzido pela operação.
 */
Expression ring_angle(const Expression& angle) {
  const auto variable = free_symbol_of(angle);
  if (!variable) return angle;
  return calc_detail::fold_exact(collect(angle, *variable));
}

struct ProductFnData {
  Rational coeff;
  std::vector<Expression> angles;
  std::vector<FnKind> kinds;
};

/**
 * @details Coleta os três dados do nó (coeficiente racional + DOIS fatores trig single-arg).
 * @return Dados coletados quando o nó é um produto de exatamente dois fatores trig single-arg
 *         com coeficiente não-nulo; std::nullopt caso contrário.
 */
std::optional<ProductFnData> product_fn_data(const Expression& node) {
  ProductFnData data{Rational{1}, {}, {}};
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression factor = ast_arg_at(node, ast_arg_i);
    const auto literal = factor.try_rational();
    if (literal) { data.coeff = canon_rat_mul(data.coeff, *literal); continue; }
    const bool trig = factor.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(factor) == 1 &&
                      (factor.fn_kind() == FnKind::Sin || factor.fn_kind() == FnKind::Cos);
    if (!trig) return std::nullopt;
    data.angles.push_back(ast_arg_at(factor, 0));
    data.kinds.push_back(factor.fn_kind());
  }
  if (data.angles.size() != 2 || data.coeff.is_zero()) return std::nullopt;
  return data;
}

/**
 * @details Ramos de produto-soma por PAR de espécies (mesmas/cruzadas); G&R 1.3xx, tabela completa.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> pair_by_kinds(const std::vector<FnKind>& kinds,
                                        const Expression& sum_arg,
                                        const Expression& diff_arg) {
  if ((kinds[0] == FnKind::Cos && kinds[1] == FnKind::Cos) ||
      (kinds[0] == FnKind::Sin && kinds[1] == FnKind::Sin)) {
    const int sign_second = kinds[0] == FnKind::Sin ? -1 : 1;
    const Expression pair = calc_detail::fold_exact(
        make_add({make_fn(FnKind::Cos, {diff_arg}),
                  make_mul({number(sign_second), make_fn(FnKind::Cos, {sum_arg})})}));
    return scale_half(pair);
  }
  // REVIEW(defect)[CONFIRMED]: cos(x)*sin(y) -> 1/2[cos(x+y)-cos(x-y)] (= -sin x sin y); expected 1/2[sin(x+y)-sin(x-y)].
  // Cross kinds must use FnKind::Sin (not kinds[0]) for both sum and difference terms.
  const int flip = kinds[0] == FnKind::Cos ? -1 : 1;
  const Expression pair = calc_detail::fold_exact(
      make_add({make_fn(kinds[0], {sum_arg}),
                make_mul({number(flip), make_fn(kinds[0], {diff_arg})})}));
  return scale_half(pair);
}

/**
 * @details Produto-soma (adição de argumentos, INCONDICIONAL): sen u·cos v → ½[sen(u+v)+sen(u−v)] etc.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Argumentos passam por normalização de anel (collect): ângulos 2x e x produzem 3x e x.
 */
std::optional<Expression> product_to_sum_mul_node(const Expression& node) {
  if (node.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const auto data = product_fn_data(node);
  if (!data) return std::nullopt;
  const Expression sum_arg =
      ring_angle(calc_detail::fold_exact(make_add({data->angles[0], data->angles[1]})));
  const Expression negated = calc_detail::fold_exact(
      make_mul({number(-1), data->angles[1]}));
  const Expression diff_arg =
      ring_angle(calc_detail::fold_exact(make_add({data->angles[0], negated})));
  return pair_by_kinds(data->kinds, sum_arg, diff_arg);
}

}  // namespace

/**
 * @details REGRA do nó: piragráfica → peel → produto-soma; resultado RENORMALIZADO (o peel expõe um pow par que a piragráfica ainda pode reduzir).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Varredura post-order em normalize_container.
 */
std::optional<Expression> basis_self_rule(const Expression& node) {
  if (const auto hit = pythagorean_node(node)) return power_basis_normalize(*hit);
  if (const auto peeled = odd_peel_node(node)) return power_basis_normalize(*peeled);
  if (const auto summed = product_to_sum_mul_node(node)) return power_basis_normalize(*summed);
  return std::nullopt;
}

/**
 * @details [BUG-INT grupo 4] Variante ESPELHO da regra do nó: piragráfica espelhada (sen²/sinh²) no lugar da original — NUNCA as duas na mesma varredura (oscilam: cos²↔sen²).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Peel e produto-soma são neutros quanto à base e permanecem. Tentativa aditiva: só roda quando a base original falhou.
 */
std::optional<Expression> mirrored_basis_self_rule(const Expression& node) {
  if (const auto hit = mirrored_pythagorean_node(node))
    return calc_detail::normalize_container(*hit, mirrored_basis_self_rule);
  if (const auto peeled = odd_peel_node(node))
    return calc_detail::normalize_container(*peeled, mirrored_basis_self_rule);
  if (const auto summed = product_to_sum_mul_node(node))
    return calc_detail::normalize_container(*summed, mirrored_basis_self_rule);
  return std::nullopt;
}

/**
 * @details Normaliza potências de sen/cos/sinh/cosh usando a piragráfica espelhada (sen² → 1 − cos², sinh² → cosh² − 1).
 * @param node expressão a normalizar.
 * @return Expressão na base espelhada.
 */
Expression mirrored_power_basis_normalize(const Expression& node) {
  return calc_detail::normalize_container(node, mirrored_basis_self_rule);
}

/**
 * @details [7d] Conversão DEFICIONAL hiperbólica (definições puras, incondicionais sob log principal): sinh u=(e^u−e^{−u})/2, cosh u=(e^u+e^{−u})/2.
 * @return Expression produzido pela operação.
 * @note Roda nos DOIS lados de toda comparação (mesma base de átomos ⇖ álgebra RatZ fecha racionais hiperbólicos tipo cosh−sinh = e^{−x}).
 */
Expression hyperbolic_definition_fn_node(const Expression& node) {
  const bool hyperbolic = node.type() == identity_of(FunctionalNodeType::Fn) &&
                          (node.fn_kind() == FnKind::Sinh || node.fn_kind() == FnKind::Cosh) &&
                          ast_arg_count(node) == 1;
  if (!hyperbolic) return node;
  const Expression angle = ast_arg_at(node, 0);
  const Expression positive = make_fn(FnKind::Exp, {angle});
  const Expression inverse_pair =
      make_fn(FnKind::Exp, {calc_detail::fold_exact(make_mul({number(-1), angle}))});
  const Expression second = node.fn_kind() == FnKind::Sinh
                                ? calc_detail::fold_exact(make_mul({number(-1), inverse_pair}))
                                : inverse_pair;
  const Expression sum = calc_detail::fold_exact(make_add({positive, second}));
  return calc_detail::fold_exact(make_mul({rational(1, 2), sum}));
}

// Varredura post-order com FOLD nas reconstruções ( denominadores colapsam: cosh−sinh → e^{−x}).
Expression hyperbolic_definition_pass(const Expression& node) {
  if (node.is_null()) return node;
  const auto type = node.type();
  if (type != identity_of(AlgebraicNodeType::Add) && type != identity_of(AlgebraicNodeType::Mul) && type != identity_of(AlgebraicNodeType::Pow) &&
      type != identity_of(FunctionalNodeType::Fn))
    return node;
  std::vector<Expression> rebuilt;
  bool changed = false;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression arg = ast_arg_at(node, ast_arg_i);
    const auto child = hyperbolic_definition_pass(arg);
    changed = changed || !expr_equal(child, arg);
    rebuilt.push_back(child);
  }
  Expression out = node;
  if (changed) {
    // FOLD+EXPAND nas reconstruções: o colapso de denominadores (cosh−sinh → e^{−x}) exige
    // DISTRIBUTIVIDADE antes da fusão de monômios exponenciais compartilhados.
    
      
    // Switch por família -> subtipo, cobrindo todos os itens de cada família;
    // fora de Add/Mul/Pow/Fn: sem reconstrucao (node inalterado).
    switch (type.family) {
      case NodeFamily::Algebraic:
        switch (static_cast<AlgebraicNodeType>(type.subtype)) {
          case AlgebraicNodeType::Add:
            out = calc_detail::fold_exact(expand(make_add(rebuilt)));
            break;
          case AlgebraicNodeType::Mul:
            out = calc_detail::fold_exact(expand(make_mul(rebuilt)));
            break;
          case AlgebraicNodeType::Pow:
            out = calc_detail::fold_exact(make_pow(rebuilt[0], rebuilt[1]));
            break;
          case AlgebraicNodeType::RootOf:
          case AlgebraicNodeType::Count: break;
        }
        break;
      case NodeFamily::Functional:
        switch (static_cast<FunctionalNodeType>(type.subtype)) {
          case FunctionalNodeType::Fn:
            out = calc_detail::fold_exact(make_fn(node.fn_kind(), rebuilt));
            break;
          case FunctionalNodeType::Lambda:
          case FunctionalNodeType::Apply:
          case FunctionalNodeType::Count: break;
        }
        break;
      case NodeFamily::Numeric:
        switch (static_cast<NumericNodeType>(type.subtype)) {
          case NumericNodeType::Rational:
          case NumericNodeType::Approximate:
          case NumericNodeType::Complex:
          case NumericNodeType::Extended:
          case NumericNodeType::SpecialFunction:  // reservado
          case NumericNodeType::Count: break;
        }
        break;
      case NodeFamily::Atomic:
        switch (static_cast<AtomicNodeType>(type.subtype)) {
          case AtomicNodeType::Symbol:
          case AtomicNodeType::Constant:
          case AtomicNodeType::Count: break;
        }
        break;
      case NodeFamily::Evaluation:
        switch (static_cast<EvaluationNodeType>(type.subtype)) {
          case EvaluationNodeType::Hold:
          case EvaluationNodeType::Inactive:
          case EvaluationNodeType::Count: break;
        }
        break;
      case NodeFamily::Structural:
        switch (static_cast<StructuralNodeType>(type.subtype)) {
          case StructuralNodeType::List:
          case StructuralNodeType::Piecewise:
          case StructuralNodeType::Count: break;
        }
        break;
      case NodeFamily::Calculus:
        switch (static_cast<CalculusNodeType>(type.subtype)) {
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
        switch (static_cast<LinearAlgebraNodeType>(type.subtype)) {
          case LinearAlgebraNodeType::Matrix:
          case LinearAlgebraNodeType::Tensor:  // reservado
          case LinearAlgebraNodeType::Count: break;
        }
        break;
      case NodeFamily::Logic:
        switch (static_cast<LogicNodeType>(type.subtype)) {
          case LogicNodeType::Boolean:
          case LogicNodeType::Relation:
          case LogicNodeType::LogicalOp:
          case LogicNodeType::Count: break;
        }
        break;
      case NodeFamily::Quantum:  // família inteira reservada
      case NodeFamily::Count: break;
    }
  }
  return hyperbolic_definition_fn_node(out);
}


/**
 * @details Normaliza potências de sen/cos/sinh/cosh na base piragráfica pura, sem conversão definicional hiperbólica.
 * @param node expressão a normalizar.
 * @return Expressão normalizada por piragráfica, peel de expoente ímpar e produto-soma.
 */
Expression power_basis_normalize(const Expression& node) {
  // Base PURA: piragáfica/peel/produto-soma SEM conversão definicional (preserva a prova
  // piragáfica das potências U5, cujos átomos sinh/cosh precisam coexistir).
  return calc_detail::normalize_container(node, basis_self_rule);
}

namespace {

// --- [KF-2] Lei de expoentes e^a · e^b = e^(a+b), prova-side ----------------------------------
// A camada de monômios (poly_canon) trata exp(x) e exp(-x) como átomos INDEPENDENTES:
// o produto cruzado de canon_rat_functions_equal recria e^x·e^(-x) e e^x·e^x, que a
// fusão de fold_exact (só sobre produtos já presentes) nunca vê. A representação que
// SOBREVIVE ao produto cruzado é a POTÊNCIA DE UMA BASE EXPONENCIAL ÚNICA: quando todos
// os argumentos exp são múltiplos INTEIROS de um mesmo template t (ex.: x, -x, 2x),
// reescrever exp(c·t) -> exp(t)^c faz o expoente virar expoente de monômio —
// exp(t)·exp(t)^(-1) -> exp(t)^0 = 1 e exp(t)·exp(t) -> exp(t)^2 pela aritmética
// inteira já existente de rat_of_pow, sem tocar a camada compartilhada nem a forma
// pública (só a comparação do oráculo). Argumentos fora de uma família linear comum
// (ex.: exp(x) e exp(y)) devolvem a entrada intacta: ausência honesta, nunca palpite.
// Vale incondicionalmente: exp é função exponencial (exp(a+b)=exp(a)·exp(b) em todo C).

struct RationalCoeffDecomposition {
  Rational coeff;
  Expression rest;
};

/**
 * @details Decompõe um argumento em coeficiente racional × resto não-racional (produto achatado).
 * @return Coeficiente racional e resto não-racional da decomposição.
 */
RationalCoeffDecomposition decompose_rational_coeff(const Expression& expr) {
  if (const auto literal = expr.try_rational()) {
    return {*literal, number(1)};
  }
  std::vector<Expression> factors;
  canon_flatten(expr, identity_of(AlgebraicNodeType::Mul), factors);
  Rational coeff{Rational{1}};
  std::vector<Expression> rest_factors;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational())
      coeff = canon_rat_mul(coeff, *literal);
    else
      rest_factors.push_back(factor);
  }
  Expression rest;
  if (rest_factors.empty())
    rest = number(1);
  else if (rest_factors.size() == 1)
    rest = rest_factors.front();
  else
    rest = make_mul(rest_factors);
  return {coeff, rest};
}

/**
 * @details Lê arg como múltiplo racional c de template (mesmo resto não-racional, template não-literal).
 * @return Coeficiente inteiro c quando arg é múltiplo de templ; std::nullopt caso contrário.
 */
std::optional<Rational> rational_multiple_of(const Expression& templ, const Expression& arg) {
  if (templ.try_rational()) return std::nullopt;   // template constante: resto vazio não ancora família
  const auto template_parts = decompose_rational_coeff(templ);
  const auto arg_parts = decompose_rational_coeff(arg);
  if (!expr_equal(template_parts.rest, arg_parts.rest) || template_parts.coeff.is_zero())
    return std::nullopt;
  const auto ratio = canon_rat_div(arg_parts.coeff, template_parts.coeff);
  // Só coeficientes INTEIROS: exp(c·t) -> exp(t)^c com c fracionário cruzaria cortes
  // de ramo do log principal (ln(exp(t)) != t em C); inteiros são produto iterado.
  if (!ratio || !ratio->is_integer()) return std::nullopt;
  return ratio;
}

/**
 * @details Coleta os argumentos de todos os nós Fn(Exp,·) da expressão (pré-ordem).
 * @return Argumentos coletados, na mesma ordem da varredura pré-ordem original.
 */
std::vector<Expression> collect_exp_args(const Expression& node) {
  std::vector<Expression> out;
  if (node.is_null()) return out;
  if (node.type() == identity_of(FunctionalNodeType::Fn) && node.fn_kind() == FnKind::Exp &&
      ast_arg_count(node) == 1)
    out.push_back(ast_arg_at(node, 0));
  for (std::size_t i = 0; i < ast_arg_count(node); ++i) {
    const std::vector<Expression> child_args = collect_exp_args(ast_arg_at(node, i));
    out.insert(out.end(), child_args.begin(), child_args.end());
  }
  return out;
}

/**
 * @details Reescreve exp(c·t) -> exp(t)^c (e Pow(exp(u),k) -> exp(k·u) antes da mesma regra).
 */
Expression exp_power_basis_rewrite(const Expression& node, const Expression& templ) {
  if (node.is_null()) return node;
  // Pow(exp(u), k racional): converte para exp(k·u) e aplica a regra de template.
  if (node.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(node) == 2) {
    const Expression base = ast_arg_at(node, 0);
    if (base.type() == identity_of(FunctionalNodeType::Fn) && base.fn_kind() == FnKind::Exp &&
        ast_arg_count(base) == 1) {
      if (const auto power = ast_arg_at(node, 1).try_rational(); power && power->is_integer()) {
        const Expression scaled = calc_detail::fold_exact(make_mul(
            {canon_rat_expr(*power), ast_arg_at(base, 0)}));
        return exp_power_basis_rewrite(make_fn(FnKind::Exp, {scaled}), templ);
      }
    }
  }
  if (node.type() == identity_of(FunctionalNodeType::Fn) && node.fn_kind() == FnKind::Exp &&
      ast_arg_count(node) == 1) {
    const Expression arg = exp_power_basis_rewrite(ast_arg_at(node, 0), templ);
    if (const auto coeff = rational_multiple_of(templ, arg)) {
      if (coeff->is_zero()) return number(1);   // exp(0) = 1
      if (coeff->is_one()) return make_fn(FnKind::Exp, {templ});
      return make_pow(make_fn(FnKind::Exp, {templ}), canon_rat_expr(*coeff));
    }
    return calc_detail::fold_exact(make_fn(FnKind::Exp, {arg}));
  }
  std::vector<Expression> children;
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(node); ++i) {
    Expression child = exp_power_basis_rewrite(ast_arg_at(node, i), templ);
    changed = changed || !expr_equal(child, ast_arg_at(node, i));
    children.push_back(child);
  }
  return changed ? Expression(rebuild_node(node, children, "exp_power_basis")) : node;
}

/**
 * @details Normaliza exp(c·t) -> exp(t)^c quando TODOS os argumentos exp são múltiplos racionais de um template comum.
 */
Expression exp_power_basis_normalize(const Expression& node) {
  const std::vector<Expression> args = collect_exp_args(node);
  if (args.size() < 2) return node;
  for (const Expression& candidate : args) {
    bool all_multiples = true;
    for (const Expression& arg : args) {
      if (!rational_multiple_of(candidate, arg)) {
        all_multiples = false;
        break;
      }
    }
    if (all_multiples) return exp_power_basis_rewrite(node, candidate);
  }
  return node;   // sem família linear comum: ausência honesta
}

}  // namespace

/**
 * @details Compara dois lados após normalização de base de potência e expansão, incluindo igualdade de funções racionais canônicas.
 * @param left lado esquerdo.
 * @param right lado direito.
 * @param budget orçamento de canonização.
 * @return True somente quando a igualdade é provada após normalização.
 */
bool basis_forms_equal(const Expression& left, const Expression& right, CanonBudget& budget) {
  const Expression lhs = calc_detail::fold_exact(expand(power_basis_normalize(left)));
  const Expression rhs = calc_detail::fold_exact(expand(power_basis_normalize(right)));
  if (expr_equal(lhs, rhs)) return true;
  return canon_rat_functions_equal(lhs, rhs, Assumptions{}, budget);
}

// Duas TENTATIVAS de base (ausência honesta nas duas): A) base piragáfica pura — preserva a
// prova das potências U5 (átomos sinh/cosh coexistem na relação piragáfica); B) com conversão
// definicional hiperbólica nos dois lados — álgebra RatZ fecha racionais tipo cosh−sinh.
bool power_basis_equal(const Expression& left, const Expression& right, CanonBudget& budget) {
  if (basis_forms_equal(left, right, budget)) return true;
  /* [BUG-INT grupo 4] Tentativa C (espelho): provas dominadas por COS/SIN como base-alvo —
   * d/dx das recorrências U5 de ∫cosⁿ produz cos⁴/cos⁵ que a piragráfica direta não reduzia.
   * Aditiva: nada do que provava nas tentativas A/B para de provar (ordem preservada). */
  {
    const Expression mir_left =
        calc_detail::fold_exact(expand(mirrored_power_basis_normalize(left)));
    const Expression mir_right =
        calc_detail::fold_exact(expand(mirrored_power_basis_normalize(right)));
    if (expr_equal(mir_left, mir_right)) return true;
    if (canon_rat_functions_equal(mir_left, mir_right, Assumptions{}, budget)) return true;
  }
  const Expression def_left = hyperbolic_definition_pass(left);
  const Expression def_right = hyperbolic_definition_pass(right);
  if (expr_equal(def_left, left) && expr_equal(def_right, right)) return false;
  if (basis_forms_equal(def_left, def_right, budget)) return true;
  /* [KF-2] Tentativa D (lei de expoentes): exp(c·t) -> exp(t)^c nos dois lados
   * definicionais, para que e^t·e^(-t)=1 sobreviva ao produto cruzado (ex.:
   * d/dx(2·arctan(e^x)) = 2e^x/(1+e^{2x}) ≡ 2/(e^x+e^{-x}) = 1/cosh(x)). Aditiva:
   * só roda quando A/C/B falharam e a reescrita muda algo. Comparação DIRETA por
   * canon_rat_functions_equal: basis_forms_equal (fold_exact+expand) reverte
   * pow(exp(t),-1) -> exp(-t) (fusao de fold_product) e desfaz a lei — medido. */
  const Expression exp_left = exp_power_basis_normalize(def_left);
  const Expression exp_right = exp_power_basis_normalize(def_right);
  if (!expr_equal(exp_left, def_left) || !expr_equal(exp_right, def_right)) {
    if (expr_equal(exp_left, exp_right)) return true;
    CanonBudget exp_budget{4096};
    return canon_rat_functions_equal(exp_left, exp_right, Assumptions{}, exp_budget);
  }
  return false;
}

}  // namespace calc_integ
}  // namespace symmath
