// arith_fold.cpp — núcleo de DOBRA EXATA (aritmética básica), relocado de
// src/calculus/calc_detail.cpp para o módulo de aritmética (src/algebra/). Mesmo
// namespace (calc_detail) e assinaturas: os consumidores em calculus incluem
// calc_detail.hpp, que reexporta este header. Dobra numérica: proibida — só formas
// exatas (racionais, potências inteiras exatas, pontos notáveis); o que não reduz
// exatamente permanece como estrutura.
#include "algebra/arith_fold.hpp"

#include "internal/ast_args.hpp"
#include "internal/binders.hpp"
#include "internal/notable_angles.hpp"
#include "internal/node_build.hpp"
#include "internal/rat_detail.hpp"   // detail::literal_rational_of (dono único, R1/SC-41)
#include "internal/poly_canon.hpp"
#include "internal/special_values.hpp"   // pi_scaled (versão única)
#include "numeric/num_detail.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/equivalence.hpp"   /* [LAMBERT] equivalent p/ u == v a menos de forma */
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/core/trap.hpp"

#include <algorithm>
#include <map>
#include <vector>

namespace symmath {
namespace calc_detail {

namespace {

/**
 * @details Substitui recursivamente um símbolo por uma forma em toda a árvore.
 * @param expr Expressão percorrida.
 * @param var Símbolo substituído.
 * @param replacement Forma substituta.
 * @return Expressão com as ocorrências do símbolo substituídas; entrada preservada quando nada muda.
 */
Expression subst_node(const Expression& expr, const Expression& var, const Expression& replacement) {
  if (expr.is_null()) return expr;
  if (expr.type() == identity_of(AtomicNodeType::Symbol)) {
    const bool hit = var.type() == identity_of(AtomicNodeType::Symbol) &&
                     expr.symbol_identity() == var.symbol_identity();
    return hit ? replacement : expr;
  }
  if (is_kind(expr.type(), FunctionalNodeType::Lambda) && ast_arg_count(expr) > 0 &&
      var.type() == identity_of(AtomicNodeType::Symbol)) {
    // Variável ligada por parâmetro: ocorrências no corpo são ligadas, não
    // substituíveis (e os parâmetros ficam intactos) — capture evitada.
    for (std::size_t i = 0; i + 1 < ast_arg_count(expr); ++i)
      if (ast_arg_at(expr, i).type() == identity_of(AtomicNodeType::Symbol) &&
          ast_arg_at(expr, i).symbol_identity() == var.symbol_identity())
        return expr;
  }
  // Hold/Inactive não avaliam; RootOf é átomo opaco (dummy ligada).
  if (is_any_of(expr.type(), EvaluationNodeType::Hold, EvaluationNodeType::Inactive) ||
      is_kind(expr.type(), AlgebraicNodeType::RootOf))
    return expr;
  // Binders de cálculo: ligante nunca substituído; corpo protegido, limites/
  // ponto/ordem livres. Sem renomeação alfa aqui (substituição pontual var→
  // forma): se a forma contém o ligante livremente, o corpo fica intacto
  // (conservador — mesmo comportamento do ramo Lambda).
  BinderInfo binder_info;
  if (calculus_binder(expr, binder_info) && var.type() == identity_of(AtomicNodeType::Symbol)) {
    if (binder_info.binder.symbol_identity() == var.symbol_identity()) {
      if (binder_info.shape == BinderShape::SumProduct) {
        const Expression new_lo = subst_node(ast_arg_at(ast_arg_at(expr, 1), 1), var, replacement);
        const Expression new_hi = subst_node(ast_arg_at(ast_arg_at(expr, 1), 2), var, replacement);
        if (new_lo == ast_arg_at(ast_arg_at(expr, 1), 1) &&
            new_hi == ast_arg_at(ast_arg_at(expr, 1), 2))
          return expr;
        return Expression(rebuild_node(expr,
                                       {ast_arg_at(expr, 0), list({binder_info.binder, new_lo, new_hi})},
                                       "calc_subst"));
      }
      std::vector<Expression> rebuilt{ast_arg_at(expr, 0), binder_info.binder};
      bool changed = false;
      for (const std::size_t slot : binder_free_slots(binder_info)) {
        if (slot >= ast_arg_count(expr)) continue;
        const Expression sub = subst_node(ast_arg_at(expr, slot), var, replacement);
        changed = changed || sub != ast_arg_at(expr, slot);
        rebuilt.push_back(sub);
      }
      return changed ? Expression(rebuild_node(expr, rebuilt, "calc_subst")) : expr;
    }
    // Ligante distinto: corpo e livres substituem normalmente (ligante intacto).
    std::vector<Expression> rebuilt;
    bool changed = false;
    if (binder_info.shape == BinderShape::SumProduct) {
      const Expression new_body = subst_node(ast_arg_at(expr, 0), var, replacement);
      const Expression new_lo = subst_node(ast_arg_at(ast_arg_at(expr, 1), 1), var, replacement);
      const Expression new_hi = subst_node(ast_arg_at(ast_arg_at(expr, 1), 2), var, replacement);
      changed = new_body != ast_arg_at(expr, 0) || new_lo != ast_arg_at(ast_arg_at(expr, 1), 1) ||
                new_hi != ast_arg_at(ast_arg_at(expr, 1), 2);
      if (!changed) return expr;
      return Expression(rebuild_node(expr, {new_body, list({binder_info.binder, new_lo, new_hi})},
                                     "calc_subst"));
    }
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const Expression sub = i == 1 ? ast_arg_at(expr, 1) : subst_node(ast_arg_at(expr, i), var, replacement);
      changed = changed || sub != ast_arg_at(expr, i);
      rebuilt.push_back(sub);
    }
    return changed ? Expression(rebuild_node(expr, rebuilt, "calc_subst")) : expr;
  }
  std::vector<Expression> children;
  bool changed = false;
  const std::size_t arg_count = ast_arg_count(expr);
  for (std::size_t i = 0; i < arg_count; ++i) {
    const Expression arg = ast_arg_at(expr, i);
    const Expression folded = subst_node(arg, var, replacement);
    changed = changed || folded != arg;
    children.push_back(folded);
  }
  return changed ? Expression(rebuild_node(expr, children, "calc_subst")) : expr;
}

// [INT-04] Fusão de termos semelhantes na dobra aditiva — FRONTEIRA EXATA:
//   * RACIONAIS fundem exatamente no coeficiente constante (como antes);
//   * termos POLYNOMIAL-LIKE (canonicalizáveis por internal/poly_canon, grau definido e SEM
//     nó resíduo O(...) em qualquer profundidade) participam da fusão por monômio canônico,
//     emitidos na ordem de primeira aparição: x+x -> 2x, x²+x² -> 2x², 2x+3x -> 5x,
//     x+(x+1) -> 2x+1 (o achatamento traz o +1 para fora do parêntese); cancelamento total
//     faz o termo sumir (x + (-x) -> 0);
//   * FRONTEIRA ASSINTÓTICA (§INT-PAR, docs/trace_design.md §4): termos que
//     contêm um nó O(...) (FnKind::BigO) NUNCA são fundidos — seguem a deduplicação estrutural
//     pura de sempre, preservando a absorção O(x²)+O(x²) = O(x²) sobre a qual series e
//     truncate_to_order dependem. Formas não-canonicalizáveis (expoente fraco etc.) também
//     caem no caminho antigo de deduplicação estrutural — ausência honesta, nunca palpite.
struct LikeFold {
  CanonBudget budget{512};
  CanonAtoms atoms;                        // chave-átomo -> Expression original (renderiza o grupo)
  flat_ordered_map<std::vector<MonoKey>, CanonPoly> groups;   // assinatura -> coeficientes acumulados ([MAP-VECTOR])
};

struct FoldPiece {
  bool mergeable = false;
  bool absorbed = false;                 // [INT-03] termo legacy é resíduo O(...) (absorção)
  std::vector<MonoKey> sig;                // conjunto de monômios canônicos do grupo
  Expression legacy;                       // forma legacy SEM o coeficiente racional (absorb: íntegra)
  Rational coeff{1};                       // coeficiente racional acumulado do legacy
};

/**
 * @details Acrescenta um termo legado à lista de peças de dobra.
 * @param pieces Peças acumuladas, atualizadas.
 * @param folded Termo já dobrado.
 * @param absorb true para resíduos O(...), com absorção; false para formas não polinomiais.
 * @return Nenhum valor; termos não absorventes fundem por resto igual com coeficiente racional acumulado.
 */
void push_legacy_term(std::vector<FoldPiece>& pieces, const Expression& folded,
                      bool absorb) {
  // Legacy NÃO-absorvente: extrai o coeficiente racional de um Mul (fold_product já
  // funde os racionais num só fator) e funde por igualdade do RESTO — √2 + (−1)·√2
  // cancela a zero, ½q⁻¹ + ½q⁻¹ vira q⁻¹. Antes só cópias IDÊNTICAS acumulavam.
  Rational coeff{1};
  Expression rest = folded;
  if (!absorb && folded.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> flat, rest_factors;
    canon_flatten(folded, identity_of(AlgebraicNodeType::Mul), flat);
    for (const Expression& factor : flat) {
      if (const auto rat = factor.try_rational()) coeff = canon_rat_mul(coeff, *rat);
      else rest_factors.push_back(factor);
    }
    if (!rest_factors.empty())
      rest = rest_factors.size() == 1 ? rest_factors.front() : make_mul(rest_factors);
  }
  for (auto& piece : pieces)
    if (!piece.mergeable && piece.absorbed == absorb && expr_equal(piece.legacy, rest)) {
      if (!absorb) piece.coeff = canon_rat_add(piece.coeff, coeff);   // absorção: primeiro vence
      return;
    }
  FoldPiece piece;
  piece.legacy = rest;
  piece.absorbed = absorb;
  piece.coeff = coeff;
  pieces.push_back(piece);
}

/**
 * @details Roteia um termo dobrado para grupo canônico ou caminho legado.
 * @param folded Termo já dobrado.
 * @param pieces Peças acumuladas, atualizadas.
 * @param fold Estado de dobra com orçamento e átomos.
 * @return Nenhum valor; polinômios identicamente nulos desaparecem.
 */
void route_fold_term(const Expression& folded, std::vector<FoldPiece>& pieces, LikeFold& fold) {
  if (contains_residual(folded)) { push_legacy_term(pieces, folded, true); return; }
  const auto poly = canon_polynomial(folded, Assumptions{}, fold.budget, &fold.atoms);
  if (!poly) { push_legacy_term(pieces, folded, false); return; }  // forma fora do domínio: soma
  if (canon_is_zero(*poly)) return;                          // provadamente zero: some
  FoldPiece piece;
  piece.mergeable = true;
  for (const auto& entry : *poly) piece.sig.push_back(entry.first);
  CanonPoly& acc = fold.groups[piece.sig];
  acc = canon_poly_add(acc, *poly);
  pieces.push_back(piece);
}

/**
 * @details Renderiza um grupo canônico acumulado como expressão concreta.
 * @param fold Estado de dobra com grupos e átomos.
 * @param sig Assinatura do grupo.
 * @return Expressão renderizada; nullopt quando o grupo é ausente ou anulou por completo.
 */
std::optional<Expression> render_like_group(const LikeFold& fold, const std::vector<MonoKey>& sig) {
  const auto found = fold.groups.find(sig);
  if (found == fold.groups.end() || canon_is_zero(found->second)) return std::nullopt;
  return canon_render(found->second, fold.atoms, CanonRenderOrder::DegreeDesc);
}

/**
 * @details Monta a soma final a partir de peças dobradas na posição de primeira aparição.
 * @param pieces Peças dobradas.
 * @param fold Estado de dobra com grupos e átomos.
 * @return Soma montada com grupos fundidos e termos legados preservando deduplicação estrutural.
 */
std::vector<Expression> assemble_fold(const std::vector<FoldPiece>& pieces, const LikeFold& fold) {
  std::vector<Expression> rest;
  std::vector<std::vector<MonoKey>> emitted;
  for (const auto& piece : pieces) {
    if (!piece.mergeable) {
      if (piece.absorbed) { rest.push_back(piece.legacy); continue; }   // O(...): primeiro exemplar
      if (piece.coeff.is_zero()) continue;   // cancelamento exato: √2 + (−1)·√2 some
      if (piece.coeff.is_one())
        rest.push_back(piece.legacy);
      else
        rest.push_back(fold_exact(make_mul({canon_rat_expr(piece.coeff), piece.legacy})));
      continue;
    }
    bool already_emitted = false;
    for (const auto& seen : emitted) already_emitted = already_emitted || seen == piece.sig;
    if (already_emitted) continue;
    emitted.push_back(piece.sig);
    if (const auto group = render_like_group(fold, piece.sig)) rest.push_back(*group);
  }
  return rest;
}

/**
 * @details Normaliza um fator como nó exponencial de identidade e^t.
 * @param factor Fator consultado.
 * @return Nó Exp original ou Pow(e^t, k) convertido a e^(k·t); nullopt fora dessas formas.
 */
std::optional<Expression> exponential_node_of(const Expression& factor) {
  if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp &&
      ast_arg_count(factor) == 1)
    return factor;
  if (factor.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(factor) != 2) return std::nullopt;
  const auto base = ast_arg_at(factor, 0);
  if (base.type() != identity_of(FunctionalNodeType::Fn) || base.fn_kind() != FnKind::Exp || ast_arg_count(base) != 1)
    return std::nullopt;
  const auto power = ast_arg_at(factor, 1).try_rational();
  if (!power) return std::nullopt;
  return make_fn(FnKind::Exp,
                 {fold_exact(make_mul({canon_rat_expr(*power), ast_arg_at(base, 0)}))});
}

/**
 * @details Obtém a view da identidade canônica de um nó exponencial.
 * @param node Nó consultado.
 * @return Identidade textual do nó Fn; view vazia para não-Fn.
 */
std::string_view exp_identity_of(const Expression& node) {
  const Expression base = node.type() == identity_of(AlgebraicNodeType::Pow) ? ast_arg_at(node, 0) : node;
  /* [NODE-UNION] identity pertence apenas a nós Fn; fora dele não há membro ativo para ler. */
  if (base.type() != identity_of(FunctionalNodeType::Fn)) return std::string_view();
  return base.node()->fn_payload_ref().identity.text();
}

/**
 * @details Soma dois expoentes de exponenciais cancelando soma canonicamente nula.
 * @param left_arg Primeiro expoente.
 * @param right_arg Segundo expoente.
 * @return Soma dobrada, ou número 0 quando canonicamente nula.
 */
Expression merge_exponent(const Expression& left_arg, const Expression& right_arg) {
  const Expression sum = fold_exact(make_add({left_arg, right_arg}));
  CanonBudget budget{512};
  if (const auto poly = canon_polynomial(sum, Assumptions{}, budget))
    if (canon_is_zero(*poly)) return number(0);
  return sum;
}

/**
 * @details Testa se um nó é Exp com argumento indexável.
 * @param e Nó consultado.
 * @return true somente para Fn Exp com ao menos um argumento.
 */
bool exp_anchor_alive(const Expression& e) {
  return e.type() == identity_of(FunctionalNodeType::Fn) && e.fn_kind() == FnKind::Exp && ast_arg_count(e) != 0;
}

/**
 * @details Funde fatores exponenciais da mesma identidade somando seus expoentes.
 * @param rest Fatores restantes do produto.
 * @return Lista com exponenciais fundidos por identidade, preservando os demais fatores.
 */
std::vector<Expression> merge_exp_factors(const std::vector<Expression>& rest) {   // [CONSTREF] só lê
  std::vector<bool> consumed(rest.size(), false);
  std::vector<Expression> out;
  bool changed = false;
  for (std::size_t i = 0; i < rest.size(); ++i) {
    if (consumed[i]) continue;   // já fundido no âncora anterior
    auto first = exponential_node_of(rest[i]);
    if (!first) {
      out.push_back(rest[i]);
      continue;
    }
    Expression merged = *first;
    for (std::size_t j = i + 1; j < rest.size(); ++j) {
      // Âncora morta (fusões zeraram expoente e fold dobrou exp(0)→1): parar de consumir;
      // fatores restantes re-ancoram no nível externo e fundem entre si.
      if (!exp_anchor_alive(merged)) break;
      auto other = exponential_node_of(rest[j]);
      if (!other || consumed[j] || exp_identity_of(*other) != exp_identity_of(*first))
        continue;
      // refold imediato: exp(0) dobra a 1 via ponto notavel (merge roda APOS o fold recursivo).
      merged = fold_exact(make_fn(FnKind::Exp, {merge_exponent(ast_arg_at(merged, 0), ast_arg_at(*other, 0))}));
      consumed[j] = true;
      changed = true;
    }
    if (!expr_equal(merged, rest[i])) changed = true;
    out.push_back(merged);
  }
  return changed ? out : rest;
}

/**
 * @details Calcula potência exata de base racional com expoente inteiro ou racional.
 * @param base Base racional.
 * @param exponent Expoente.
 * @return Valor exato quando provado; nullopt quando o expoente excede long long ou não há valor exato.
 */
std::optional<Expression> exact_power(const Rational& base, const Rational& exponent) {
  if (!exponent.numerator().fits_long_long()) return std::nullopt;
  const auto value =
      exponent.denominator() == Integer{1}
          ? num_detail::exact_power(base, exponent.numerator().to_long_long())
          : num_detail::exact_rational_power(base, exponent);
  if (!value) return std::nullopt;
  return canon_rat_expr(*value);
}

/**
 * @details Obtém o valor racional exato de uma função em ponto notável.
 * @param kind Função avaliada.
 * @param arg Argumento racional.
 * @return Valor racional exato quando há ponto notável; nullopt caso contrário.
 */
std::optional<Expression> notable_fn_value(FnKind kind, const Expression& arg) {
  const auto point = arg.try_rational();
  if (!point) return std::nullopt;
  const auto value = num_detail::fn_notable_value(kind, *point);
  if (!value) return std::nullopt;
  return canon_rat_expr(*value);
}

/**
 * @details Lê o coeficiente de um ângulo na forma c·π.
 * @param arg Ângulo lido estruturalmente.
 * @return Coeficiente racional c de c·π; nullopt sem átomo pi ou com folha fora do padrão.
 */
std::optional<Rational> pi_angle(const Expression& arg) {
  Rational factor(1);
  bool saw_pi = false;
  std::vector<Expression> parts;
  canon_flatten(arg, identity_of(AlgebraicNodeType::Mul), parts);
  if (parts.empty()) parts.push_back(arg);
  for (const Expression& part : parts) {
    const auto literal = part.try_rational();
    if (literal) factor = canon_rat_mul(factor, *literal);
    else if (is_constant_named(part, "pi")) saw_pi = true;
    else return std::nullopt;                        // símbolo livre ou outra folha: fora do domínio
  }
  if (!saw_pi || factor.is_zero()) return std::nullopt;
  return factor;
}

/**
 * @details Reduz um ângulo racional a resíduo no intervalo de um período.
 * @param angle Ângulo racional.
 * @param period Período.
 * @return Resíduo em [0, período); nullopt para numerador fora de long long ou denominador acima de 4096.
 */
std::optional<Rational> angle_residue(const Rational& angle, long long period) {
  const Integer& denominator = angle.denominator();
  if (!angle.numerator().fits_long_long() || denominator > Integer(4096)) return std::nullopt;
  const long long scale = denominator.to_long_long() * period;
  long long rem = angle.numerator().to_long_long() % scale;
  if (rem < 0) rem += scale;
  return Rational(Integer(rem), denominator);
}

/**
 * @details Obtém o valor exato de uma função trigonométrica em um múltiplo de pi.
 * @param kind Função trigonométrica avaliada.
 * @param arg Ângulo na forma de múltiplo de pi.
 * @return Valor exato quando o ângulo reduz a uma marca conhecida; nullopt fora das marcas ou polos.
 */
std::optional<Expression> trig_pi_value(FnKind kind, const Expression& arg) {
  const auto angle = pi_angle(arg);
  if (!angle) return std::nullopt;
  const auto residue = angle_residue(*angle, kind == FnKind::Tan ? 1 : 2);
  if (!residue) return std::nullopt;                          // expoente gigante: ausência honrada
  return internal::pi_special_at(kind, *residue);             // marcas/valores: dona única
}

// pi_scaled: versão única em internal/special_values.hpp.

/**
 * @details Obtém o valor exato de uma função trigonométrica inversa em ramo principal.
 * @param kind Função inversa avaliada.
 * @param arg Argumento consultado.
 * @return Valor exato na tabela de linhas; nullopt fora das linhas conhecidas.
 */
std::optional<Expression> inverse_trig_value(FnKind kind, const Expression& arg) {
  if (const auto raw = internal::inverse_raw_row(kind, arg))
    return pi_scaled(raw->first, raw->second);                // arccos(-1)=π, arccos(-1/2)=2π/3
  bool flip = false;
  Expression magnitude = arg;
  if (kind != FnKind::ArcCos && arg.type() == identity_of(NumericNodeType::Rational)) {
    const Rational value = arg.rational_value();
    if (value.is_negative()) {
      flip = true;
      magnitude = canon_rat_expr(Rational(value.numerator().abs(), value.denominator()));
    }
  }
  const auto row = internal::inverse_mag_row(kind, magnitude);
  if (!row) return std::nullopt;
  return pi_scaled(flip ? -row->first : row->first, row->second);
}

/**
 * @details Aplica identidades locais fora de zero para log, exp, arctan e valores notáveis.
 * @param kind Função avaliada.
 * @param children Argumentos da função.
 * @return Valor dobrado quando uma identidade local se aplica; nullopt caso contrário.
 */
std::optional<Expression> local_identity_fold(FnKind kind, const std::vector<Expression>& children) {
  if (children.size() != 1) return std::nullopt;
  if (kind == FnKind::Log && children.front().type() == identity_of(AtomicNodeType::Constant) &&
      children.front().symbol_identity().text() == "e")
    return number(1);
  if (kind == FnKind::Exp && children.front().try_rational() &&
      children.front().try_rational()->is_one())
    return euler();
  if (kind == FnKind::ArcTan)
    if (const auto point = children.front().try_rational()) {
      if (point->is_one()) return make_mul({rational(1, 4), pi()});
      if (point->is_negative() && point->denominator() == Integer{1} &&
          point->numerator() == Integer{-1})
        return make_mul({rational(-1, 4), pi()});
    }
  if (const auto value = trig_pi_value(kind, children.front())) return value;    // [SER-NOTABLE]
  if (const auto value = inverse_trig_value(kind, children.front())) return value;  // [SER-NOTABLE]
  if (const auto value = lambert_self_identity(kind, children)) return *value;
  return std::nullopt;
}

/**
 * @details Dobra exatamente um nó de função após dobrar seus filhos.
 * @param expr Nó de função a dobrar.
 * @return Valor exato quando um ponto notável ou identidade local se aplica; caso contrário, o nó com os filhos dobrados.
 */
Expression fold_fn(const Expression& expr) {
  std::vector<Expression> children;
  const std::size_t arg_count = ast_arg_count(expr);
  for (std::size_t i = 0; i < arg_count; ++i) children.push_back(fold_exact(ast_arg_at(expr, i)));
  // Argumento estendido (±∞): delega à tabela ÚNICA extended_fn_value (mesma de
  // extended_value_rule/simplify — antes esta cópia local omitia Abs/Sinh/Cosh).
  if (children.size() == 1 && is_extended(children.front())) {
    if (const auto value = extended_fn_value(expr.fn_kind(), extended_kind_of(children.front())))
      return *value;
  }
  // Punto notável dispensa comparação com o original: cos(x) substituído por cos(0) já chega
  // dobrável — a regra é sobre o VALOR do argumento, não sobre ter mudado nesta passada.
  if (children.size() == 1)
    if (const auto value = notable_fn_value(expr.fn_kind(), children.front())) return *value;
  if (const auto identity = local_identity_fold(expr.fn_kind(), children)) return *identity;
  bool changed = false;
  for (std::size_t i = 0; i < children.size(); ++i) changed = changed || children[i] != ast_arg_at(expr, i);
  return changed ? Expression(rebuild_node(expr, children, "calc_subst")) : expr;
}

}  // namespace

/**
 * @details Aplica a identidade W(u·e^u) = u quando a faixa do ramo é decidível.
 * @param kind LambertW ou LambertWm1.
 * @param children Argumento da função.
 * @return u quando padrão e faixa são decididos; nullopt fora do padrão ou faixa indecidível.
 */
std::optional<Expression> lambert_self_identity(FnKind kind,
                                                const std::vector<Expression>& children) {
  if ((kind != FnKind::LambertW && kind != FnKind::LambertWm1) || children.size() != 1)
    return std::nullopt;
  const Expression& arg = children.front();
  // u = 1: o argumento chega como constante e (exp(1) colapsa antes da dobra).
  if (arg.type() == identity_of(AtomicNodeType::Constant) && arg.symbol_identity().text() == "e")
    return kind == FnKind::LambertW ? std::optional<Expression>{number(1)} : std::nullopt;
    // W_0(e)=1; W_−1(e) não existe (domínio [−1/e, 0)).
  // Ponto de ramificação compartilhado: W_0(−1/e) = W_−1(−1/e) = −1
  // (as duas formas de −1/e: −exp(−1) e −e^(−1)).
  if (equivalent(arg, number(-1) * make_fn(FnKind::Exp, {number(-1)})) ||
      equivalent(arg, number(-1) * make_pow(euler(), number(-1))))
    return std::optional<Expression>{number(-1)};
  if (arg.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(arg, identity_of(AlgebraicNodeType::Mul), factors);
  Expression v;
  bool have_exp = false;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Exp &&
        ast_arg_count(factor) == 1) {
      if (have_exp) return std::nullopt;   // mais de um exp: não é u·e^u
      v = ast_arg_at(factor, 0);
      have_exp = true;
    } else {
      rest.push_back(factor);
    }
  }
  if (!have_exp || rest.empty()) return std::nullopt;
  const Expression u = rest.size() == 1 ? rest.front() : fold_exact(make_mul(rest));
  if (!equivalent(u, v)) return std::nullopt;
  if (const auto literal = u.try_rational()) {
    if (kind == FnKind::LambertW && *literal >= Rational(-1)) return u;
    if (kind == FnKind::LambertWm1 && *literal <= Rational(-1)) return u;
    return std::nullopt;
  }
  if (const auto sign = finite_real_sign(make_add({u, number(1)}))) {
    if (kind == FnKind::LambertW && *sign >= 0) return u;
    if (kind == FnKind::LambertWm1 && *sign <= 0) return u;
  }
  return std::nullopt;
}

/**
 * @details Dobra exatamente a soma de uma lista de termos.
 * @param terms Termos somados.
 * @return Soma dobrada exata, preservando termos não exatos e infinito estendido quando aplicável.
 */
Expression fold_sum(const std::vector<Expression>& terms) {   // [CONSTREF] só lê os termos
  // Dobra cada termo UMA vez; a decisão de infinito (±∞ + só finitos reais) é o bloco
  // ÚNICO extended_sum_value (mesmo de candidate_impl) — antes esta lógica vivia duplicada.
  std::vector<Expression> folded_terms;
  folded_terms.reserve(terms.size());
  for (const Expression& term : terms) folded_terms.push_back(fold_exact(term));
  if (const auto infinity = extended_sum_value(folded_terms)) return *infinity;
  Rational sum;
  std::vector<FoldPiece> pieces;
  LikeFold fold;
  for (const Expression& folded : folded_terms) {
    if (const auto literal = folded.try_rational()) {
      sum = canon_rat_add(sum, *literal);
      continue;
    }
    route_fold_term(folded, pieces, fold);
  }
  std::vector<Expression> rest = assemble_fold(pieces, fold);
  if (!sum.is_zero()) rest.insert(rest.begin(), canon_rat_expr(sum));
  if (rest.empty()) return number(0);
  return rest.size() == 1 ? rest.front() : make_add(rest);
}

/**
 * @details Dobra exatamente o produto de uma lista de fatores.
 * @param factors Fatores multiplicados.
 * @return Produto dobrado exato, preservando fatores não exatos e infinito estendido quando aplicável.
 */
Expression fold_product(const std::vector<Expression>& factors) {   // [CONSTREF] só lê os fatores
  // Dobra cada fator UMA vez; a decisão de infinito (c · (±∞)^k) é o bloco ÚNICO
  // extended_product_value (mesmo de candidate_impl) — antes esta lógica vivia duplicada.
  std::vector<Expression> folded_factors;
  folded_factors.reserve(factors.size());
  for (const Expression& factor : factors) folded_factors.push_back(fold_exact(factor));
  if (const auto infinity = extended_product_value(folded_factors)) return *infinity;
  Rational product(1);
  std::vector<Expression> rest;
  bool has_infinity = false;
  for (const Expression& folded : folded_factors) has_infinity = has_infinity || is_extended(folded);
  for (const Expression& folded : folded_factors) {
    if (const auto literal = folded.try_rational()) {
      // 0·∞ é indeterminado: só zera quando não há fator estendido (mesma disciplina
      // de extended_product_value; antes fold_exact devolvia 0 onde simplify deixava).
      if (literal->is_zero() && !has_infinity) return number(0);
      product = canon_rat_mul(product, *literal);
      continue;
    }
    rest.push_back(folded);
  }
  rest = merge_same_base_powers(rest);
  rest = merge_exp_factors(rest);
  // Racional NÃO funde com Pow de base racional da mesma base aqui (2·2^(1/2) fica
  // 2^(1/2)*2, 2^(-1) fica Pow) — a absorção vive em expand/combine_powers
  // ([FOLD-RAT-POW]), onde o oráculo de confirmação também roda; duplicá-la aqui
  // só degradava a forma de intg(√2·x) para 2^(-1/2)·x².
  if (!product.is_one()) rest.insert(rest.begin(), canon_rat_expr(product));
  if (rest.empty()) return number(1);
  return rest.size() == 1 ? rest.front() : make_mul(rest);
}

/**
 * @details Dobra recursivamente potências de base racional com expoente racional exato.
 * @param expr Expressão percorrida.
 * @return Expressão com potências perfeitas provadas dobradas; potências não perfeitas permanecem.
 */
Expression fold_rational_powers(const Expression& expr) {
  if (expr.is_null() || ast_arg_count(expr) == 0) return expr;
  std::vector<Expression> children;
  children.reserve(ast_arg_count(expr));
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression child = ast_arg_at(expr, i);
    const Expression folded = fold_rational_powers(child);
    if (!folded.is_null() && folded != child) changed = true;
    children.push_back(folded.is_null() ? child : folded);
  }
  Expression rebuilt = changed ? Expression(rebuild_node(expr, children, "fold_rational_powers"))
                               : expr;
  if (rebuilt.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(rebuilt) != 2) return rebuilt;
  const auto base = detail::literal_rational_of(ast_arg_at(rebuilt, 0));
  const auto power = detail::literal_rational_of(ast_arg_at(rebuilt, 1));
  if (!base || !power) return rebuilt;
  if (base->is_zero() && power->is_zero()) return rebuilt;   // 0^0: política DEC-09 (indeterminado)
  if (power->is_integer() && !power->numerator().fits_long_long()) return rebuilt;
  const std::optional<Rational> value = power->is_integer()
      ? num_detail::exact_power(*base, power->numerator().to_long_long())
      : num_detail::exact_rational_power(*base, *power);
  return value ? canon_rat_expr(*value) : rebuilt;
}

/**
 * @details Dobra exatamente um nó de potência quando seu valor é exato.
 * @param expr Nó de potência a dobrar.
 * @return Valor dobrado ou nó preservado quando não exato; 0^0 permanece intacto.
 */
Expression fold_pow(const Expression& expr) {
  if (ast_arg_count(expr) != 2) return expr;
  const Expression base = fold_exact(ast_arg_at(expr, 0));
  const Expression exponent = fold_exact(ast_arg_at(expr, 1));
  const auto power = exponent.try_rational();
  if (power && power->is_zero()) {
    // 0^0 fica intacto (política DEC-09 de poly_canon/rules): só bases não-nulas dobram.
    if (const auto lb = base.try_rational(); lb && lb->is_zero()) return make_pow(base, exponent);
    return number(1);
  }
  if (power && power->is_one()) return base;
  // Base estendida: delega à tabela ÚNICA extended_pow_value (mesma de power_candidate).
  if (power && is_extended(base)) {
    if (const auto value = extended_pow_value(extended_kind_of(base), *power)) return *value;
    return make_pow(base, exponent);
  }
  const auto literal_base = base.try_rational();
  // 0^a = 0 para a finito real provavelmente positivo (ex.: 0^pi -> 0); a<0 fica intacto
  // (divisão por zero, como o caso racional em exact_power). finite_real_sign é a prova.
  if (literal_base && literal_base->is_zero() && !power) {
    if (const auto sign = is_finite_real_term(exponent) ? finite_real_sign(exponent) : std::nullopt)
      if (*sign > 0) return number(0);
  }
  if (power && literal_base)
    if (const auto folded = exact_power(*literal_base, *power)) return *folded;
  // Torre (b^e)^m com m INTEIRO: m-fold produto ⇒ b^(e·m), sem crossing de ramo (a
  // identidade vale para potencia principal por ser produto iterado). Fecha (√2)² → 2
  // e (x^(1/2))² → x em fold_exact — o post-pass combine_powers de expand ja fazia
  // isto so no caminho expand/simplify.
  if (power && power->is_integer() && base.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(base) == 2) {
    const Expression combined = fold_exact(make_mul({ast_arg_at(base, 1), exponent}));
    if (!combined.is_null())
      return fold_exact(make_pow(ast_arg_at(base, 0), combined));
  }
  return make_pow(base, exponent);
}

// Lei de expoentes a^m·a^n = a^{m+n}: INCONDICIONAL para potências principais (mesmo log:
// e^{mL}·e^{nL} = e^{(m+n)L}, sem crossing de ramo dentro do MESMO produto). Funde potências
// de base estruturalmente igual com expoente GERAL (simbólico/complexo incluídos — medido:
// x^(I+1)·x^(-1) e x^a·x^b ficavam sem dobrar, o que recusava intg(x^I·x^(2I),x) e deixava
// simplify/expand sem dobrar): x^{1/2}·x^{-1} → x^{-1/2}; (1+x)·(1+x)^{1/2} → (1+x)^{3/2};
// x^I·x^(2I) → x^(3I) — dá ao oráculo uma forma única nos dois lados.
// Fator como par (base, expoente): nó Pow usa seu expoente; QUALQUER outro fator é a base
// elevada a 1 — assim x·x⁻¹ funde (x⁰ desaparece do produto) sem exigir que o símbolo chegue
// already-wrapped em Pow. Bases distintas permanecem grupos singletons (inócuos). Soma de
// expoentes que não dobra (fold_exact nulo) mantém os fatores separados (nunca chute).
struct BasePower {
  Expression base;
  Expression exponent;
};

/**
 * @details Representa um fator como par base-expoente, tratando fator nu como expoente 1.
 * @param factor Fator representado.
 * @return Par com a base e o expoente; Pow de dois argumentos usa seus próprios base e expoente.
 */
BasePower as_powered_factor(const Expression& factor) {
  if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2)
    return BasePower{ast_arg_at(factor, 0), ast_arg_at(factor, 1)};
  return BasePower{factor, number(1)};
}

/**
 * @details Funde potências da mesma base somando expoentes segundo a regra indicada.
 * @param factors Fatores do produto.
 * @param sum_exponents Regra de soma de expoentes.
 * @param preserve_mul_base Se true, preserva Pow de base Mul sem fusão.
 * @param absorb_unitary_fractions Se true, absorve 1/n e -1/n em grupo Pow de base n.
 * @param fold_result Se true, dobra cada fator final com fold_exact.
 * @return Lista de fatores fundidos quando há fusão; nullopt quando nada funde.
 */
std::optional<std::vector<Expression>> merge_power_factors(
    const std::vector<Expression>& factors,
    const std::function<std::optional<Expression>(const Expression&, const Expression&)>& sum_exponents,
    bool preserve_mul_base, bool absorb_unitary_fractions, bool fold_result) {
  std::vector<Expression> bases;
  std::vector<Expression> exponents;
  std::vector<bool> group_from_pow;   // guarda: fator nu só funde em grupo criado por Pow
  std::vector<Expression> preserved;
  bool merged_any = false;
  for (const Expression& factor : factors) {
    Expression base;
    Expression exponent;
    bool is_pow = false;
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      if (preserve_mul_base && ast_arg_at(factor, 0).type() == identity_of(AlgebraicNodeType::Mul)) {
        preserved.push_back(factor);   // base Mul: preservado sem fusão (guarda do ODE)
        continue;
      }
      base = ast_arg_at(factor, 0);
      exponent = ast_arg_at(factor, 1);
      is_pow = true;
    } else {
      if (preserve_mul_base) {
        bool has_pow_group = false;
        for (std::size_t s = 0; s < bases.size(); ++s)
          if (group_from_pow[s] && expr_equal(bases[s], factor)) has_pow_group = true;
        if (!has_pow_group) {
          preserved.push_back(factor);
          continue;
        }
      }
      base = factor;
      exponent = number(1);
    }
    std::size_t slot = 0;
    while (slot < bases.size() && !expr_equal(bases[slot], base)) ++slot;
    if (slot == bases.size()) {
      bases.push_back(base);
      exponents.push_back(exponent);
      group_from_pow.push_back(is_pow);
    } else {
      const auto merged = sum_exponents(exponents[slot], exponent);
      if (!merged) {
        preserved.push_back(make_pow(base, exponent));
        continue;
      }
      exponents[slot] = *merged;
      merged_any = true;
    }
  }
  if (absorb_unitary_fractions) {
    for (std::size_t pi = 0; pi < preserved.size();) {
      const auto rat = preserved[pi].try_rational();
      if (!rat || rat->numerator().abs() != Integer{1}) { ++pi; continue; }
      const Expression reciprocal_base =
          canon_rat_expr(rat->is_negative() ? -rat->denominator() : rat->denominator());
      std::size_t slot = 0;
      while (slot < bases.size() && !expr_equal(bases[slot], reciprocal_base)) ++slot;
      if (slot == bases.size()) { ++pi; continue; }
      const auto merged = sum_exponents(exponents[slot], number(-1));
      if (!merged) { ++pi; continue; }
      exponents[slot] = *merged;
      merged_any = true;
      preserved.erase(preserved.begin() + static_cast<std::ptrdiff_t>(pi));
    }
  }
  if (!merged_any) return std::nullopt;   // sem fusão: forma original preservada
  std::vector<Expression> result = preserved;
  for (std::size_t i = 0; i < bases.size(); ++i) {
    if (expr_equal(exponents[i], number(0))) continue;   // b^0 = 1: sai do produto
    result.push_back(expr_equal(exponents[i], number(1)) ? bases[i]
                                                         : make_pow(bases[i], exponents[i]));
  }
  if (fold_result) {
    for (Expression& factor : result) {
      const Expression folded = fold_exact(factor);
      if (!folded.is_null()) factor = folded;
    }
  }
  if (result.empty()) return std::vector<Expression>{number(1)};
  return result;
}

/**
 * @details Funde potências da mesma base sem as guardas de expand.
 * @param factors Fatores do produto.
 * @return Fatores fundidos com fold_exact; entrada preservada quando nada funde.
 */
std::vector<Expression> merge_same_base_powers(const std::vector<Expression>& factors) {
  const auto merged = merge_power_factors(
      factors,
      [](const Expression& a, const Expression& b) -> std::optional<Expression> {
        const Expression merged = fold_exact(make_add({a, b}));
        return merged.is_null() ? std::nullopt : std::optional<Expression>(merged);
      },
      /*preserve_mul_base=*/false, /*absorb_unitary_fractions=*/false, /*fold_result=*/true);
  return merged.value_or(factors);
}


/**
 * @details Testa se um símbolo não aparece livre em uma expressão.
 * @param expr Expressão varrida.
 * @param var Símbolo pesquisado.
 * @return true quando var não aparece livre.
 */
bool free_of(const Expression& expr, const Expression& var) {
  // Negação de mentions_symbol(): var não-símbolo nunca casa (symbol_identity() vazio),
  // exatamente como a guarda var_is_symbol da versão anterior.
  return !mentions_symbol(expr, var);
}


/**
 * @details Substitui puramente estruturalmente um símbolo por uma forma em uma expressão.
 * @param expr Expressão substituída.
 * @param var Símbolo substituído.
 * @param replacement Forma substituta.
 * @return Expressão com as ocorrências do símbolo substituídas.
 */
Expression subst_var(const Expression& expr, const Expression& var, const Expression& replacement) {
  return subst_node(expr, var, replacement);
}

/**
 * @details Normaliza recursivamente os filhos de Add, Mul e Pow aplicando uma regra ao próprio nó.
 * @param root Raiz normalizada.
 * @param self_rule Regra aplicada ao próprio nó reconstruído.
 * @return Árvore normalizada; raiz preservada fora de Add, Mul e Pow.
 */
Expression normalize_container(const Expression& root, ContainerSelfRule self_rule) {
  if (root.is_null()) return root;
  const auto type = root.type();
  if (type != identity_of(AlgebraicNodeType::Add) && type != identity_of(AlgebraicNodeType::Mul) && type != identity_of(AlgebraicNodeType::Pow)) return root;
  std::vector<Expression> rebuilt;
  bool changed = false;
  const std::size_t arg_count = ast_arg_count(root);
  for (std::size_t i = 0; i < arg_count; ++i) {
    const Expression arg = ast_arg_at(root, i);
    const Expression child = normalize_container(arg, self_rule);
    changed = changed || !expr_equal(child, arg);
    rebuilt.push_back(child);
  }
  // Tentativa no PRÓPRIO nó reconstruído roda MESMO sem filhos alterados (lição da Unidade 2)
  // e vale para TODO contêiner (piragráficas/peel/produto-soma são regras POR NÓ de qualquer
  // tipo; cada uma guarda seu próprio formato internamente).
  Expression reconstructed = root;
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (type.family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(type.subtype)) {
        case AlgebraicNodeType::Add: reconstructed = make_add(rebuilt); break;
        case AlgebraicNodeType::Mul: reconstructed = make_mul(rebuilt); break;
        case AlgebraicNodeType::Pow:
          reconstructed = make_pow(rebuilt[0], rebuilt[1]);
          break;
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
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
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(type.subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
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
  // fora de Add/Mul/Pow: sem reconstrucao (root inalterado)
  if (const auto hit = self_rule(reconstructed)) return *hit;
  if (!changed) return root;
  return reconstructed;
}

/**
 * @details Obtém o expoente racional de um nó Pow.
 * @param factor Fator consultado.
 * @return Expoente quando Pow de dois argumentos com expoente racional; nullopt caso contrário.
 */
std::optional<Rational> rational_exponent_of(const Expression& factor) {
  if (factor.type() != identity_of(AlgebraicNodeType::Pow)) return std::nullopt;
  if (ast_arg_count(factor) != 2) return std::nullopt;
  return ast_arg_at(factor, 1).try_rational();
}

/**
 * @details Dobra exatamente uma árvore já avaliada sem aproximar.
 * @param expr Árvore dobrada.
 * @return Forma exata dobrada; partes não exatas permanecem inalteradas.
 */
Expression fold_exact(const Expression& expr) {
  if (expr.is_null()) return expr;
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expr.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expr.type().subtype)) {
        case AlgebraicNodeType::Add: {
          std::vector<Expression> flat;
          canon_flatten(expr, identity_of(AlgebraicNodeType::Add), flat);
          return fold_sum(flat);
        }
        case AlgebraicNodeType::Mul: {
          std::vector<Expression> flat;
          canon_flatten(expr, identity_of(AlgebraicNodeType::Mul), flat);
          return fold_product(flat);
        }
        case AlgebraicNodeType::Pow: return fold_pow(expr);
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expr.type().subtype)) {
        case FunctionalNodeType::Fn: return fold_fn(expr);
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expr.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
          return expr;   // folhas e formas fora da aritmética: intactas (ausência honesta)
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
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
  return expr;  // demais identidades intactas
}

/**
 * @details Avalia exatamente uma expressão em um ponto substituindo e dobrando.
 * @param expr Expressão avaliada.
 * @param var Variável substituída.
 * @param point Valor de avaliação.
 * @return Melhor esforço exato de fold_exact(subst_var(expr, var, point)).
 */
Expression eval_at(const Expression& expr, const Expression& var, const Expression& point) {
  return fold_exact(subst_var(expr, var, point));
}

/**
 * @details Multiplica um corpo por um coeficiente exato dobrando números em um único nó Mul.
 * @param coeff Multiplicador exato.
 * @param body Corpo multiplicado.
 * @return Produto dobrado; rejeita operandos nulos.
 */
Expression scale_by(const Expression& coeff, const Expression& body) {
  if (coeff.is_null() || body.is_null()) reject("calc_detail: escala com operando nulo");
  if (body.type() == identity_of(NumericNodeType::Rational))
    return canon_rat_expr(canon_rat_mul(coeff.rational_value(), body.rational_value()));
  return fold_exact(make_mul({coeff, body}));
}

}  // namespace calc_detail
}  // namespace symmath
