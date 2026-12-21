// integ_trigpow.cpp — normalizador de base de potências (UNIDADE 5). Ver o header para o contrato.
// Regras MECÂNICAS citadas na tabela G&R: piragráficas 2.511/2.512 (sen/cos) e 2.414 família
// (sinh/cosh); peel de expoente ímpar é a lei de expoentes a^k = a·a^{k−1}. Nada de forma
// específica casada: qualquer potência de base coberta passa pelas mesmas duas regras.
#include "internal/ast_args.hpp"
#include "integ_trigpow.hpp"

#include "calc_detail.hpp"

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/polynomial.hpp"

#include <vector>

namespace symmath {
namespace calc_integ {

namespace {

constexpr long long kTwo = 2;

// Piragráfica em nós Pow: cos²t → 1 − sin²t; cosh²t → 1 + sinh²t (ambas incondicionais).
// GÊMEO CONSCIENTE: src/internal/trig_identities.cpp também reescreve cos²→1−sin² no motor geral,
// mas LÁ sinh/cosh são reescritos via exp ANTES de qualquer piragráfica — nesta camada de prova
// de integração as quatro bases precisam coexistir simultâneas, por isso a regra reexiste (decisão
// registrada na revisão da Unidade 5; fundir exigiria unificar os dois pipelines de rewrite).
// Reescritas de QUADRADO-RECÍPROCO das duas famílias trig/hiperbólica (mantêm
// pythagorean_node sob o teto de linhas): as regras são derivadas da piragórica já
// presente ÷ quadrado da base — nada de lookup.
//   tanh²t = sinh²/cosh² = (cosh²−1)/cosh² = 1 − cosh(t)^{−2}      [DEC-06=B]
//   tan²t  = sen²/cos²  = (1−cos²)/cos²  = cos(t)^{−2} − 1          [INT-01/SR-61 · G&R 2.527-3]
// Só expoente LITERAL 2 sobre Fn(Tanh|Tan): as recorrências U5 (Sin/Cos/Sinh/Cosh) não são
// tocadas — rama aditiva sem interferência nas provas existentes (ctest integral do lote).
std::optional<Expression> squared_reciprocal_of(FnKind kind, const Expression& angle) {
  if (kind == FnKind::Tanh)
    return make_add({number(1),
                     make_mul({number(-1),
                              make_pow(make_fn(FnKind::Cosh, {angle}), number(-kTwo))})});
  if (kind == FnKind::Tan)
    return make_add({make_pow(make_fn(FnKind::Cos, {angle}), number(-kTwo)), number(-1)});
  return std::nullopt;
}

std::optional<Expression> pythagorean_node(const Expression& node) {
  if (node.type() != NodeType::Pow) return std::nullopt;
  if (ast_arg_count(node) != 2 || ast_arg_at(node, 0).type() != NodeType::Fn ||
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

/* [BUG-INT/campanha grupo 4] ESPELHO da piragráfica: sen²t → 1 − cos²t e sinh²t → cosh²t − 1.
 * A piragráfica original reescreve cos² (base-alvo par sin/cos); identidades cuja prova domina-se
 * em COS (d/dx das recorrências U5 de ∫cosⁿ, G&R 2.512) emperravam porque cos·cos³ dobra em
 * cos⁴ e só cos² reescreve. Tentativa ADITIVA em power_basis_equal (ordem A/B preservada; o
 * espelho é TENTADO A MAIS): nada do que provava antes para de provar — abre apenas identidades
 * antes não prováveis. MEDIDO antes (evidence/bugint/g4_dbg3): primitiva U5 de cos^4 confirmava 0. */
std::optional<Expression> mirrored_pythagorean_node(const Expression& node) {
  if (node.type() != NodeType::Pow) return std::nullopt;
  if (ast_arg_count(node) != 2 || ast_arg_at(node, 0).type() != NodeType::Fn ||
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

// Peel de expoente ÍMPAR k ≥ 3 nas quatro bases cobertas: f^k → f·f^{k−1} (lei de expoentes;
// expõe o fator par à piragráfica recursivamente — base para as primitivas de potências
// ímpares, G&R 2.511-3/2.512-3 e 2.414 ímpares).
std::optional<Expression> odd_peel_node(const Expression& node) {
  if (node.type() != NodeType::Pow) return std::nullopt;
  if (ast_arg_count(node) != 2 || ast_arg_at(node, 0).type() != NodeType::Fn ||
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

// Metade mecânica (factor comum das fórmulas de produto-soma).
Expression scale_half(const Expression& expr) {
  return calc_detail::fold_exact(make_mul({rational(1, 2), expr}));
}

// Símbolo livre do argumento (variável para o collect que funde termos como 2x+x → 3x).
std::optional<Expression> free_symbol_of(const Expression& node) {
  if (node.is_null()) return std::nullopt;
  if (node.type() == NodeType::Symbol || node.type() == NodeType::Constant) return node;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression arg = ast_arg_at(node, ast_arg_i);
    if (const auto found = free_symbol_of(arg)) return found;
  }
  return std::nullopt;
}

// Normalização de ANEL do ângulo: soma algébrica de monômios lineares (collect sobre a
// variável encontrada); sem variável ou não-polinomial → retorna o próprio (íntegro).
Expression ring_angle(const Expression& angle) {
  const auto variable = free_symbol_of(angle);
  if (!variable) return angle;
  return calc_detail::fold_exact(collect(angle, *variable));
}

// Coleta os três dados do nó (coeficiente racional + DOIS fatores trig single-arg).
bool product_data(const Expression& node, Rational& coeff, std::vector<Expression>& angles,
                  std::vector<FnKind>& kinds) {
  coeff = Rational{1};
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
    const Expression factor = ast_arg_at(node, ast_arg_i);
    const auto literal = factor.try_rational();
    if (literal) { coeff = canon_rat_mul(coeff, *literal); continue; }
    const bool trig = factor.type() == NodeType::Fn && ast_arg_count(factor) == 1 &&
                      (factor.fn_kind() == FnKind::Sin || factor.fn_kind() == FnKind::Cos);
    if (!trig) return false;
    angles.push_back(ast_arg_at(factor, 0));
    kinds.push_back(factor.fn_kind());
  }
  return angles.size() == 2 && !coeff.is_zero();
}

// Ramos de produto-soma por PAR de espécies (mesmas/cruzadas); G&R 1.3xx, tabela completa.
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
  const int flip = kinds[0] == FnKind::Cos ? -1 : 1;
  const Expression pair = calc_detail::fold_exact(
      make_add({make_fn(kinds[0], {sum_arg}),
                make_mul({number(flip), make_fn(kinds[0], {diff_arg})})}));
  return scale_half(pair);
}

// Produto-soma (adição de argumentos, INCONDICIONAL): sen u·cos v → ½[sen(u+v)+sen(u−v)] etc.
// Argumentos passam por normalização de anel (collect): ângulos 2x e x produzem 3x e x.
std::optional<Expression> product_to_sum_node(const Expression& node) {
  if (node.type() != NodeType::Mul) return std::nullopt;
  Rational coeff{1};
  std::vector<Expression> angles;
  std::vector<FnKind> kinds;
  if (!product_data(node, coeff, angles, kinds)) return std::nullopt;
  const Expression sum_arg = ring_angle(calc_detail::fold_exact(make_add({angles[0], angles[1]})));
  const Expression negated = calc_detail::fold_exact(
      make_mul({number(-1), angles[1]}));
  const Expression diff_arg = ring_angle(calc_detail::fold_exact(make_add({angles[0], negated})));
  return pair_by_kinds(kinds, sum_arg, diff_arg);
}

}  // namespace

// REGRA do nó: piragráfica → peel → produto-soma; resultado RENORMALIZADO (o peel expõe um pow
// par que a piragráfica ainda pode reduzir). Varredura post-order em normalize_container.
std::optional<Expression> basis_self_rule(const Expression& node) {
  if (const auto hit = pythagorean_node(node)) return power_basis_normalize(*hit);
  if (const auto peeled = odd_peel_node(node)) return power_basis_normalize(*peeled);
  if (const auto summed = product_to_sum_node(node)) return power_basis_normalize(*summed);
  return std::nullopt;
}

/* [BUG-INT grupo 4] Variante ESPELHO da regra do nó: piragráfica espelhada (sen²/sinh²) no lugar
 * da original — NUNCA as duas na mesma varredura (oscilam: cos²↔sen²). Peel e produto-soma são
 * neutros quanto à base e permanecem. Tentativa aditiva: só roda quando a base original falhou. */
std::optional<Expression> mirrored_basis_self_rule(const Expression& node) {
  if (const auto hit = mirrored_pythagorean_node(node))
    return calc_detail::normalize_container(*hit, mirrored_basis_self_rule);
  if (const auto peeled = odd_peel_node(node))
    return calc_detail::normalize_container(*peeled, mirrored_basis_self_rule);
  if (const auto summed = product_to_sum_node(node))
    return calc_detail::normalize_container(*summed, mirrored_basis_self_rule);
  return std::nullopt;
}

Expression mirrored_power_basis_normalize(const Expression& node) {
  return calc_detail::normalize_container(node, mirrored_basis_self_rule);
}

// [7d] Conversão DEFICIONAL hiperbólica (definições puras, incondicionais sob log principal):
// sinh u=(e^u−e^{−u})/2, cosh u=(e^u+e^{−u})/2. Roda nos DOIS lados de toda comparação
// (mesma base de átomos ⇖ álgebra RatZ fecha racionais hiperbólicos tipo cosh−sinh = e^{−x}).
Expression hyperbolic_definition_node(const Expression& node) {
  const bool hyperbolic = node.type() == NodeType::Fn &&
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
  if (type != NodeType::Add && type != NodeType::Mul && type != NodeType::Pow &&
      type != NodeType::Fn)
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
    if (type == NodeType::Add) out = calc_detail::fold_exact(expand(make_add(rebuilt)));
    else if (type == NodeType::Mul) out = calc_detail::fold_exact(expand(make_mul(rebuilt)));
    else if (type == NodeType::Pow)
      out = calc_detail::fold_exact(make_pow(rebuilt[0], rebuilt[1]));
    else out = calc_detail::fold_exact(make_fn(node.fn_kind(), rebuilt));
  }
  return hyperbolic_definition_node(out);
}


Expression power_basis_normalize(const Expression& node) {
  // Base PURA: piragáfica/peel/produto-soma SEM conversão definicional (preserva a prova
  // piragáfica das potências U5, cujos átomos sinh/cosh precisam coexistir).
  return calc_detail::normalize_container(node, basis_self_rule);
}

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
  return basis_forms_equal(def_left, def_right, budget);
}

}  // namespace calc_integ
}  // namespace symmath
