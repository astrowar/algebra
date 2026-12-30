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
#include <utility>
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

// Acumulador de dobra aditiva: peças na posição de primeira aparição mais o
// estado canônico (orçamento move-only, átomos e grupos). Passado e devolvido
// por valor (move) — nunca por referência não-const.
struct FoldState {
  std::vector<FoldPiece> pieces;
  LikeFold fold;
};

/**
 * @details Acrescenta um termo legado à lista de peças de dobra.
 * @param pieces Peças acumuladas (movidas para dentro e devolvidas atualizadas).
 * @param folded Termo já dobrado.
 * @param absorb true para resíduos O(...), com absorção; false para formas não polinomiais.
 * @return Peças atualizadas; termos não absorventes fundem por resto igual com coeficiente racional acumulado.
 */
std::vector<FoldPiece> push_legacy_mul_term(std::vector<FoldPiece> pieces,
                                          const Expression& folded, bool absorb) {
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
      return pieces;
    }
  FoldPiece piece;
  piece.legacy = rest;
  piece.absorbed = absorb;
  piece.coeff = coeff;
  pieces.push_back(piece);
  return pieces;
}

/**
 * @details Roteia um termo dobrado para grupo canônico ou caminho legado.
 * @param folded Termo já dobrado.
 * @param state Acumulador de dobra (movido para dentro e devolvido atualizado).
 * @return Acumulador atualizado; polinômios identicamente nulos desaparecem.
 */
FoldState route_fold_term(const Expression& folded, FoldState state) {
  if (contains_residual(folded)) {
    FoldState next;
    next.pieces = push_legacy_mul_term(std::move(state.pieces), folded, true);
    next.fold = std::move(state.fold);
    return next;
  }
  const auto poly = canon_polynomial(folded, Assumptions{}, state.fold.budget, &state.fold.atoms);
  if (!poly) {  // forma fora do domínio: soma
    FoldState next;
    next.pieces = push_legacy_mul_term(std::move(state.pieces), folded, false);
    next.fold = std::move(state.fold);
    return next;
  }
  if (canon_is_zero(*poly)) return state;                          // provadamente zero: some
  FoldPiece piece;
  piece.mergeable = true;
  for (const auto& entry : *poly) piece.sig.push_back(entry.first);
  CanonPoly& acc = state.fold.groups[piece.sig];
  acc = canon_poly_add(acc, *poly);
  state.pieces.push_back(piece);
  return state;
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
bool fn_exp_anchor_alive(const Expression& e) {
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
      if (!fn_exp_anchor_alive(merged)) break;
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
std::optional<Rational> pi_mul_angle(const Expression& arg) {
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
  const auto angle = pi_mul_angle(arg);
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
std::optional<Expression> inverse_trig_rational_value(FnKind kind, const Expression& arg) {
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
  if (const auto value = inverse_trig_rational_value(kind, children.front())) return value;  // [SER-NOTABLE]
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
  FoldState state;
  for (const Expression& folded : folded_terms) {
    if (const auto literal = folded.try_rational()) {
      sum = canon_rat_add(sum, *literal);
      continue;
    }
    FoldState next = route_fold_term(folded, std::move(state));
    state = std::move(next);
  }
  std::vector<Expression> rest = assemble_fold(state.pieces, state.fold);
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

namespace {

// --- sqrt(e^2) -> Abs(e) (simplify fold path, first preset transform) -------
// Scope (bounded, mirrors fold_rational_powers guards): outer exponent exactly
// 1/2, inner exponent exactly 2, read via literal_rational_of (REPL division
// form mul(1, 2^(-1)) included). DEC-13: any Pow(0,0) inside e refuses the
// fold. e with an even-root (even denominator) top power is left: that case
// is already handled by the tower folds. Abs is real-only: (a) provably real
// e -> Abs(e); (b) Gaussian-rational literal e -> principal-branch +-e by
// Re(e) sign (Re<0 flips); (c) symbolic complex e (contains I) -> no fold.
// Closed real e with a decidable sign (rational + at most two square roots)
// resolves directly to e / -e / 0 instead of Abs(e).

std::optional<Rational> rational_of_expr(const Expression& expr) {
  if (const auto value = expr.try_rational()) return value;
  return detail::literal_rational_of(expr);
}

bool contains_zero_zero(const Expression& expr) {
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto base = rational_of_expr(ast_arg_at(expr, 0));
    const auto exponent = rational_of_expr(ast_arg_at(expr, 1));
    if (base && exponent && base->is_zero() && exponent->is_zero()) return true;
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (contains_zero_zero(ast_arg_at(expr, i))) return true;
  return false;
}

bool is_even_root_top(const Expression& expr) {
  if (expr.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(expr) != 2)
    return false;
  const auto exponent = rational_of_expr(ast_arg_at(expr, 1));
  return exponent && !exponent->is_zero() && (exponent->denominator() % Integer{2}).is_zero();
}

bool is_provably_real_expr(const Expression& expr) {
  if (expr.is_null()) return false;
  if (expr.try_rational()) return true;
  if (expr.type() == identity_of(AtomicNodeType::Constant))
    return is_constant_named(expr, "pi") || is_constant_named(expr, "e");
  if (expr.type() == identity_of(AtomicNodeType::Symbol)) return true;
  if (expr.type() == identity_of(AlgebraicNodeType::Add) ||
      expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
      if (!is_provably_real_expr(ast_arg_at(expr, i))) return false;
    return true;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto exponent = rational_of_expr(ast_arg_at(expr, 1));
    if (!exponent) return false;
    if (exponent->is_integer()) return is_provably_real_expr(ast_arg_at(expr, 0));
    if (exponent->sign() > 0) return is_finite_real_term(ast_arg_at(expr, 0));
    return false;
  }
  return false;
}

struct GaussPair {
  Rational re;
  Rational im;
};

std::optional<GaussPair> gauss_of_depth(const Expression& expr, int depth) {
  if (depth > 8) return std::nullopt;
  if (const auto value = expr.try_rational()) return GaussPair{*value, Rational{}};
  if (is_constant_named(expr, "I")) return GaussPair{Rational{}, Rational{1}};
  if (expr.type() == identity_of(NumericNodeType::Complex) && ast_arg_count(expr) == 2) {
    const auto left = gauss_of_depth(ast_arg_at(expr, 0), depth + 1);
    const auto right = gauss_of_depth(ast_arg_at(expr, 1), depth + 1);
    if (!left || !right) return std::nullopt;
    // Complex(left, right) = left + right*I
    return GaussPair{canon_rat_sub(left->re, right->im), canon_rat_add(left->im, right->re)};
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    GaussPair acc{Rational{}, Rational{}};
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = gauss_of_depth(ast_arg_at(expr, i), depth + 1);
      if (!part) return std::nullopt;
      acc.re = canon_rat_add(acc.re, part->re);
      acc.im = canon_rat_add(acc.im, part->im);
    }
    return acc;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    GaussPair acc{Rational{1}, Rational{}};
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = gauss_of_depth(ast_arg_at(expr, i), depth + 1);
      if (!part) return std::nullopt;
      acc = GaussPair{canon_rat_sub(canon_rat_mul(acc.re, part->re), canon_rat_mul(acc.im, part->im)),
                      canon_rat_add(canon_rat_mul(acc.re, part->im), canon_rat_mul(acc.im, part->re))};
    }
    return acc;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto exponent = rational_of_expr(ast_arg_at(expr, 1));
    if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
      return std::nullopt;
    const long long k = exponent->numerator().to_long_long();
    if (k < -16 || k > 16) return std::nullopt;
    const auto base = gauss_of_depth(ast_arg_at(expr, 0), depth + 1);
    if (!base) return std::nullopt;
    if (k == 0) {
      if (base->re.is_zero() && base->im.is_zero()) return std::nullopt;   // 0^0 (DEC-13)
      return GaussPair{Rational{1}, Rational{}};
    }
    GaussPair result{Rational{1}, Rational{}};
    const long long count = k < 0 ? -k : k;
    for (long long i = 0; i < count; ++i) {
      result = GaussPair{canon_rat_sub(canon_rat_mul(result.re, base->re),
                                        canon_rat_mul(result.im, base->im)),
                         canon_rat_add(canon_rat_mul(result.re, base->im),
                                       canon_rat_mul(result.im, base->re))};
    }
    if (k >= 0) return result;
    const Rational norm = canon_rat_add(canon_rat_mul(result.re, result.re),
                                        canon_rat_mul(result.im, result.im));
    if (norm.is_zero()) return std::nullopt;
    const auto inv = canon_rat_div(Rational{1}, norm);
    if (!inv) return std::nullopt;
    return GaussPair{canon_rat_mul(canon_rat_mul(*inv, result.re), Rational{1}),
                     canon_rat_mul(canon_rat_neg(*inv), result.im)};
  }
  return std::nullopt;
}

Expression make_gaussian(const Rational& re, const Rational& im) {
  if (im.is_zero()) return canon_rat_expr(re);
  if (re.is_zero() && im == Rational{1}) return imaginary_unit();
  if (re.is_zero() && im == Rational{-1}) return make_mul({number(-1), imaginary_unit()});
  return complex_number(canon_rat_expr(re), canon_rat_expr(im));
}

// {square_part, kernel} com n == square_part^2 * kernel, kernel livre de quadrados;
// nullopt fora do domínio (n <= 0 ou n > 1e8).
std::optional<std::pair<long long, long long>> squarefree_decomp_integer_ll(long long n) {
  if (n <= 0 || n > 100'000'000LL) return std::nullopt;
  long long square_part = 1;
  long long kernel = 1;
  long long rest = n;
  for (long long d = 2; d * d <= rest; ++d) {
    int exponent = 0;
    while (rest % d == 0) { rest /= d; ++exponent; }
    if (exponent % 2 != 0) kernel *= d;
    for (int i = 0; i < exponent / 2; ++i) square_part *= d;
  }
  if (rest > 1) kernel *= rest;
  return std::pair<long long, long long>{square_part, kernel};
}

// {square_part, kernel} com value == square_part^2 * kernel; nullopt fora do domínio.
std::optional<std::pair<Rational, Rational>> squarefree_decomp_rational(const Rational& value) {
  if (value.sign() <= 0 || !value.numerator().fits_long_long() ||
      !value.denominator().fits_long_long())
    return std::nullopt;
  const auto numerator = squarefree_decomp_integer_ll(value.numerator().to_long_long());
  const auto denominator = squarefree_decomp_integer_ll(value.denominator().to_long_long());
  if (!numerator || !denominator) return std::nullopt;
  return std::pair<Rational, Rational>{Rational(numerator->first, denominator->first),
                                       Rational(numerator->second, denominator->second)};
}

std::optional<Rational> rational_pow_ll(const Rational& base, long long exponent) {
  if (exponent < 0 || exponent > 64) return std::nullopt;
  Rational acc{1};
  for (long long i = 0; i < exponent; ++i) acc = canon_rat_mul(acc, base);
  return acc;
}

// One radical term as coeff * sqrt(d) (d == 1 means plain rational coeff).
struct RadicalCoeff {
  Rational coeff;
  Rational d;
};

std::optional<RadicalCoeff> parse_radical_pow(const Expression& factor) {
  if (factor.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(factor) != 2)
    return std::nullopt;
  const auto base = ast_arg_at(factor, 0).try_rational();
  const auto exponent = rational_of_expr(ast_arg_at(factor, 1));
  if (!base || !exponent) return std::nullopt;
  if (exponent->is_integer()) {
    if (!exponent->numerator().fits_long_long()) return std::nullopt;
    const auto value = rational_pow_ll(*base, exponent->numerator().to_long_long());
    if (!value) return std::nullopt;
    return RadicalCoeff{*value, Rational{1}};
  }
  if (exponent->denominator() != Integer{2} || !exponent->numerator().fits_long_long())
    return std::nullopt;
  const long long m = exponent->numerator().to_long_long();
  if (m < 0 || m > 128 || base->sign() <= 0) return std::nullopt;
  const auto decomp = squarefree_decomp_rational(*base);
  if (!decomp) return std::nullopt;
  const Rational s = decomp->first;
  const Rational kernel = decomp->second;
  const auto power_part = rational_pow_ll(*base, m / 2);
  if (!power_part) return std::nullopt;
  return RadicalCoeff{(m % 2 != 0) ? canon_rat_mul(*power_part, s) : *power_part,
                      (m % 2 != 0) ? kernel : Rational{1}};
}

std::optional<RadicalCoeff> parse_radical_term(const Expression& term) {
  if (const auto value = term.try_rational()) return RadicalCoeff{*value, Rational{1}};
  if (term.type() == identity_of(AlgebraicNodeType::Pow)) return parse_radical_pow(term);
  if (term.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  Rational coeff{Rational{1}};
  Rational d{Rational{1}};
  bool saw_radical = false;
  for (const Expression& factor : factors) {
    if (const auto value = factor.try_rational()) {
      coeff = canon_rat_mul(coeff, *value);
      continue;
    }
    const auto parsed = parse_radical_pow(factor);
    if (!parsed) return std::nullopt;
    if (parsed->d != Rational{1}) {
      if (saw_radical) return std::nullopt;
      saw_radical = true;
      d = parsed->d;
    }
    coeff = canon_rat_mul(coeff, parsed->coeff);
  }
  return RadicalCoeff{coeff, d};
}

// Sign of a closed real sum of rationals and square roots (at most two
// distinct radical terms, or one radical plus a rational constant).
std::optional<int> closed_radical_sign(const Expression& expr) {
  std::vector<Expression> terms;
  if (expr.type() == identity_of(AlgebraicNodeType::Add))
    canon_flatten(expr, identity_of(AlgebraicNodeType::Add), terms);
  else
    terms.push_back(expr);
  std::vector<std::pair<Rational, Rational>> collected;  // (d, coeff)
  for (const Expression& term : terms) {
    const auto parsed = parse_radical_term(term);
    if (!parsed) return std::nullopt;
    const Rational coeff = parsed->coeff;
    const Rational d = parsed->d;
    bool merged = false;
    for (auto& entry : collected)
      if (entry.first == d) { entry.second = canon_rat_add(entry.second, coeff); merged = true; break; }
    if (!merged) collected.push_back({d, coeff});
  }
  for (const auto& entry : collected)
    if (entry.second.is_zero()) return std::nullopt;  // cancellation beyond the bounded shape
  if (collected.size() == 1) return collected.front().second.sign();
  if (collected.size() != 2) return std::nullopt;
  const Rational d1 = collected[0].first, q1 = collected[0].second;
  const Rational d2 = collected[1].first, q2 = collected[1].second;
  if (q1.sign() == q2.sign() || q1.sign() == 0 || q2.sign() == 0)
    return q1.sign() != 0 ? q1.sign() : q2.sign();
  // Opposite signs: compare q1^2*d1 against q2^2*d2 (radicals are >= 0).
  const Rational left = canon_rat_mul(canon_rat_mul(q1, q1), d1);
  const Rational right = canon_rat_mul(canon_rat_mul(q2, q2), d2);
  if (left == right) return 0;
  return left > right ? q1.sign() : q2.sign();
}

std::optional<Expression> sqrt_of_square_fold(const Expression& rebuilt) {
  if (rebuilt.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(rebuilt) != 2)
    return std::nullopt;
  const Expression inner = ast_arg_at(rebuilt, 0);
  if (inner.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(inner) != 2)
    return std::nullopt;
  const auto outer_exp = rational_of_expr(ast_arg_at(rebuilt, 1));
  const auto inner_exp = rational_of_expr(ast_arg_at(inner, 1));
  if (!outer_exp || *outer_exp != Rational(1, 2)) return std::nullopt;
  if (!inner_exp || *inner_exp != Rational{2}) return std::nullopt;
  const Expression e = ast_arg_at(inner, 0);
  if (e.is_null() || contains_zero_zero(e) || is_even_root_top(e)) return std::nullopt;
  if (const auto gauss = gauss_of_depth(e, 0)) {
    // Principal branch: sqrt(z^2) = z sse Re(z) > 0, ou Re(z) == 0 && Im(z) >= 0.
    // Re == 0 && Im < 0 (ex.: -i) também vira -z: sqrt((-i)^2) = sqrt(-1) = +i.
    if (gauss->re.is_negative() || (gauss->re.is_zero() && gauss->im.is_negative()))
      return make_gaussian(canon_rat_neg(gauss->re), canon_rat_neg(gauss->im));
    return make_gaussian(gauss->re, gauss->im);
  }
  if (!is_provably_real_expr(e)) return std::nullopt;
  if (!has_free_symbol(e) && !has_fn_node(e)) {
    if (const auto sign = closed_radical_sign(e)) {
      if (*sign == 0) return number(0);
      if (*sign > 0) return e;
      return fold_exact(make_mul({number(-1), e}));
    }
  }
  return abs(e);
}

// Principal square root of a Gaussian-rational literal: z = a + b*I with
// a >= 0 (a == 0 => b >= 0), from a^2 = (s + re)/2, b^2 = (s - re)/2 and
// s = sqrt(re^2 + im^2) exact in Q. Only fires when all three roots are
// rational; the candidate is verified by squaring before publication.
std::optional<Expression> gaussian_sqrt_fold(const Expression& rebuilt) {
  if (rebuilt.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(rebuilt) != 2)
    return std::nullopt;
  const auto exponent = rational_of_expr(ast_arg_at(rebuilt, 1));
  if (!exponent || *exponent != Rational(1, 2)) return std::nullopt;
  const auto base = gauss_of_depth(ast_arg_at(rebuilt, 0), 0);
  if (!base) return std::nullopt;
  if (base->re.is_zero() && base->im.is_zero()) return number(0);
  const Rational norm = canon_rat_add(canon_rat_mul(base->re, base->re),
                                      canon_rat_mul(base->im, base->im));
  const auto s = detail::rational_nth_root(norm, 2, 512);
  if (!s) return std::nullopt;
  const auto half = [&](const Rational& value) { return canon_rat_div(value, Rational{2}); };
  const auto a2 = half(canon_rat_add(*s, base->re));
  const auto b2 = half(canon_rat_sub(*s, base->re));
  if (!a2 || !b2 || a2->sign() < 0 || b2->sign() < 0) return std::nullopt;
  const auto a = detail::rational_nth_root(*a2, 2, 512);
  const auto b_abs = detail::rational_nth_root(*b2, 2, 512);
  if (!a || !b_abs) return std::nullopt;
  Rational b;
  if (!a->is_zero()) {
    const auto denom = canon_rat_mul(Rational{2}, *a);
    const auto candidate = canon_rat_div(base->im, denom);
    if (!candidate) return std::nullopt;
    b = *candidate;
  } else {
    if (!base->im.is_zero()) return std::nullopt;
    b = *b_abs;   // principal: Im >= 0 when Re == 0
  }
  // Verify by squaring (guards sign/branch errors before publication).
  if (canon_rat_sub(canon_rat_mul(*a, *a), canon_rat_mul(b, b)) != base->re) return std::nullopt;
  if (canon_rat_mul(Rational{2}, canon_rat_mul(*a, b)) != base->im) return std::nullopt;
  return make_gaussian(*a, b);
}

}  // namespace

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
  if (const auto sqrt_square = sqrt_of_square_fold(rebuilt)) return *sqrt_square;
  if (const auto gauss_sqrt = gaussian_sqrt_fold(rebuilt)) return *gauss_sqrt;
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
    // Inclui Complex(0,0)^0: gauss_of_depth enxerga o Complex, try_rational não.
    if (const auto lb = base.try_rational(); lb && lb->is_zero()) return make_pow(base, exponent);
    if (const auto g = gauss_of_depth(base, 0); g && g->re.is_zero() && g->im.is_zero())
      return make_pow(base, exponent);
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
  // REVIEW(contract)[LIKELY]: scale_by(x, 2) -> coeff.rational_value() returns 0 for a non-rational coeff, so the result is 0 instead of 2*x; expected a try_rational guard and the fold_exact path (all current callers pass a rational coeff).
  if (body.type() == identity_of(NumericNodeType::Rational))
    return canon_rat_expr(canon_rat_mul(coeff.rational_value(), body.rational_value()));
  return fold_exact(make_mul({coeff, body}));
}

}  // namespace calc_detail
}  // namespace symmath
