// arith_fold.cpp — núcleo de DOBRA EXATA (aritmética básica), relocado de
// src/calculus/calc_detail.cpp para o módulo de aritmética (src/algebra/). Mesmo
// namespace (calc_detail) e assinaturas: os consumidores em calculus incluem
// calc_detail.hpp, que reexporta este header. Dobra numérica: proibida — só formas
// exatas (racionais, potências inteiras exatas, pontos notáveis); o que não reduz
// exatamente permanece como estrutura.
#include "algebra/arith_fold.hpp"

#include "internal/ast_args.hpp"
#include "internal/notable_angles.hpp"
#include "internal/node_build.hpp"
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

Expression subst_node(const Expression& expr, const Expression& var, const Expression& replacement) {
  if (expr.is_null()) return expr;
  if (expr.type() == NodeType::Symbol) {
    const bool hit = var.type() == NodeType::Symbol &&
                     expr.symbol_identity() == var.symbol_identity();
    return hit ? replacement : expr;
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
//   * FRONTEIRA ASSINTÓTICA (docs/TODO.md §INT-PAR, docs/trace_design.md §4): termos que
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

// Nó resíduo O(...) em qualquer profundidade: marca o termo como NÃO-fundível (assíntota).
// Deduplicação/contagem estrutural antiga (ordem de aparição preservada — determinismo sem
// hash próprio). DUAS categorias com SEMÂNTICA MATEMATICAMENTE DISTINTA:
//   * absorb=true (resíduos O(...)): ABSORÇÃO DE SÉRIE — O(x²)+O(x²)=O(x²); primeiro exemplar
//     vence, multiplicidade ignorada (contrato INT-04/truncate_to_order, intocado);
//   * absorb=false (formas fora do domínio polinomial, ex. expoente negativo/fracionário):
//     BUG DE SONORIDADE corrigido em INT-03 — termos structuralmente IGUAIS em uma soma SÃO
//     aditivos: ½q⁻¹+½q⁻¹ = q⁻¹ e √x+√x = 2√x. A dedup pura descartava operandos presentes
//     (saída FALSA) e tornava impossível qualquer prova por derivação de integrandos com
//     expoente ≤ −2 (o oráculo recebia dado errado antes de qualquer perna).
void push_legacy_term(std::vector<FoldPiece>& pieces, const Expression& folded,
                      bool absorb) {
  // Legacy NÃO-absorvente: extrai o coeficiente racional de um Mul (fold_product já
  // funde os racionais num só fator) e funde por igualdade do RESTO — √2 + (−1)·√2
  // cancela a zero, ½q⁻¹ + ½q⁻¹ vira q⁻¹. Antes só cópias IDÊNTICAS acumulavam.
  Rational coeff{1};
  Expression rest = folded;
  if (!absorb && folded.type() == NodeType::Mul) {
    std::vector<Expression> flat, rest_factors;
    canon_flatten(folded, NodeType::Mul, flat);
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

// Roteia um termo já dobrado: polynomial-like sem resíduo entra no grupo canônico da sua
// assinatura; o resto segue o caminho antigo. Polinômio identicamente nulo desaparece (é 0).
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

// Grupo canônico acumulado como expressão concreta (render determinística da camada compartilhada).
// Nulo <=> grupo anulou por completo (ou átomo não registrado — impossível: cada membro registrou
// os seus átomos durante canon_polynomial; defensively mantém-se a ausência em vez de palpite).
std::optional<Expression> render_like_group(const LikeFold& fold, const std::vector<MonoKey>& sig) {
  const auto found = fold.groups.find(sig);
  if (found == fold.groups.end() || canon_is_zero(found->second)) return std::nullopt;
  return canon_render(found->second, fold.atoms, CanonRenderOrder::DegreeDesc);
}

// Monte a soma final: grupos fundidos saem na posição de primeira aparição; termos legados mantêm
// a deduplicação estrutural antiga entre si (e contra o que já foi emitido — conservador).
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

// Nó exponencial normalizado do fator: e^t como está; Pow(e^t, k racional) → e^{k·t}
// ((e^z)^k = e^{kz} incondicional sob log principal — e^z nunca cruza o corte).
std::optional<Expression> exponential_node_of(const Expression& factor) {
  if (factor.type() == NodeType::Fn && factor.fn_kind() == FnKind::Exp &&
      ast_arg_count(factor) == 1)
    return factor;
  if (factor.type() != NodeType::Pow || ast_arg_count(factor) != 2) return std::nullopt;
  const auto base = ast_arg_at(factor, 0);
  if (base.type() != NodeType::Fn || base.fn_kind() != FnKind::Exp || ast_arg_count(base) != 1)
    return std::nullopt;
  const auto power = ast_arg_at(factor, 1).try_rational();
  if (!power) return std::nullopt;
  return make_fn(FnKind::Exp,
                 {fold_exact(make_mul({canon_rat_expr(*power), ast_arg_at(base, 0)}))});
}

// [POLÍTICA-STRINGS docs/politica_strings.md] devolve a VIEW da identidade canônica do nó —
// sem cópia transitória: comparação é byte-a-byte idêntica à das strings históricas.
std::string_view exp_identity_of(const Expression& node) {
  const Expression base = node.type() == NodeType::Pow ? ast_arg_at(node, 0) : node;
  /* [NODE-UNION] identity pertence apenas a nós Fn; fora dele não há membro ativo para ler. */
  if (base.type() != NodeType::Fn) return std::string_view();
  return base.node()->fn_payload.identity.text();
}

// Fusão e^a·e^b = e^{a+b} entre fatores do MESMO produto (incondicional sob log principal);
// expoente zero dobra via ponto notável (exp 0 = 1) no fold posterior. Destrava formas
// definicionais hiperbólicas: sinh/(cosh−sinh) vira (e^{2x}−1)/2 na cadeia de linhas.
// Soma de expoentes com canonicalizacao de ZERO: exp(add(-x, x)) vira exp(0) (que dobra a 1),
// eliminando o fator -- necessario para formas tipo (e^x - e^{-x}) * e^{x} colaterarem.
Expression merge_exponent(const Expression& left_arg, const Expression& right_arg) {
  const Expression sum = fold_exact(make_add({left_arg, right_arg}));
  CanonBudget budget{512};
  if (const auto poly = canon_polynomial(sum, Assumptions{}, budget))
    if (canon_is_zero(*poly)) return number(0);
  return sum;
}

// Âncora viva para fusão: nó Exp com argumento indexável em [0]. A dobra anterior pode ter
// colapsado o âncora a escalar (exp(0)=1 dobra via ponto notável) — aí args()[0] é OOB.
bool exp_anchor_alive(const Expression& e) {
  return e.type() == NodeType::Fn && e.fn_kind() == FnKind::Exp && ast_arg_count(e) != 0;
}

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

// Potência exata de base racional: expoente INTEIRO usa num_detail::exact_power (sinal
// preservado por Integer::pow — flip de sinal LOCAL seria flip duplo, BUG histórico); expoente
// RACIONAL usa exact_rational_power (raiz n-ésima exata + auto-conferência), o que faz dobrar
// potências como 4^(−1/2)=1/2 e destrava série/integrais em pontos onde a avaliação era exata.
std::optional<Expression> exact_power(const Rational& base, const Rational& exponent) {
  if (!exponent.numerator().fits_long_long()) return std::nullopt;
  const auto value =
      exponent.denominator() == Integer{1}
          ? num_detail::exact_power(base, exponent.numerator().to_long_long())
          : num_detail::exact_rational_power(base, exponent);
  if (!value) return std::nullopt;
  return canon_rat_expr(*value);
}

// Pontos notáveis com valor RACIONAL exato: TABELA ÚNICA vive em numeric/num_detail
// (fn_notable_value); este adapter só converte Rational -> Expression. arccos(0) = pi/2 é constante
// (não racional) e fica de fora — honestidade.
std::optional<Expression> notable_fn_value(FnKind kind, const Expression& arg) {
  const auto point = arg.try_rational();
  if (!point) return std::nullopt;
  const auto value = num_detail::fn_notable_value(kind, *point);
  if (!value) return std::nullopt;
  return canon_rat_expr(*value);
}

// --- [SER-NOTABLE] valores exatos fora-de-zero no lado CALCULUS -----------------------------
// [GAP-AX/SHC-088] Camada DELEGANTE da tabela TRG-03: os DADOS (marcas de quartos e valores
// inteiros) vivem dona-única em internal/notable_angles.cpp; aqui fica apenas o LEITOR do ângulo
// (ângulo = c·π lido estruturalmente como Mul{c∈ℚ, átomo pi()}; resíduo mod período com guarda
// própria de recursos). Antes havia um espelho literal das marcas neste arquivo — fundido no dono.
// Polos (tan ≡ ½ mod 1) e k fora dos marcas são AUSÊNCIA honesta — nunca infinito fabricado.
std::optional<Rational> pi_angle(const Expression& arg) {
  Rational factor(1);
  bool saw_pi = false;
  std::vector<Expression> parts;
  canon_flatten(arg, NodeType::Mul, parts);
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

// Resíduo em [0, período): (n mod d·P)/d mantendo denominador d (Rational normaliza na fábrica).
std::optional<Rational> angle_residue(const Rational& angle, long long period) {
  const Integer& denominator = angle.denominator();
  if (!angle.numerator().fits_long_long() || denominator > Integer(4096)) return std::nullopt;
  const long long scale = denominator.to_long_long() * period;
  long long rem = angle.numerator().to_long_long() % scale;
  if (rem < 0) rem += scale;
  return Rational(Integer(rem), denominator);
}

std::optional<Expression> trig_pi_value(FnKind kind, const Expression& arg) {
  const auto angle = pi_angle(arg);
  if (!angle) return std::nullopt;
  const auto residue = angle_residue(*angle, kind == FnKind::Tan ? 1 : 2);
  if (!residue) return std::nullopt;                          // expoente gigante: ausência honrada
  return internal::pi_special_at(kind, *residue);             // marcas/valores: dona única
}

// pi_scaled: versão única em internal/special_values.hpp.

// Linhas das inversas no RAMO PRINCIPAL: os DADOS (pares magnitude→múltiplo-de-π, incluindo as
// linhas cruas de arccos negativo) vivem dona-única em internal/notable_angles.cpp
// ([GAP-AX/SHC-088]); aqui fica só a política de ramo — negativos por FLIP DE SINAL nas funções
// ÍMPARES (arcsin/arctan); arccos NÃO é ímpar — suas linhas negativas são explícitas na tabela.
// Formas negativas sobre radicais seguem AUSENTES até consumidor real pedir (prioridade nº1 = tamanho).
std::optional<Expression> inverse_trig_value(FnKind kind, const Expression& arg) {
  if (const auto raw = internal::inverse_raw_row(kind, arg))
    return pi_scaled(raw->first, raw->second);                // arccos(-1)=π, arccos(-1/2)=2π/3
  bool flip = false;
  Expression magnitude = arg;
  if (kind != FnKind::ArcCos && arg.type() == NodeType::Rational) {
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

// Identidades LOCAIS fora-de-zero (lote FASE-B): as três regras que o núcleo já podia provar e
// não dobrava — log(e)=1 (borda em `euler()`), arctan(±1)=±π/4 (ramo principal sem ambiguidade;
// fecha ∫₀¹dx/(x²+1)=π/4) e e¹=e (colapso de constantes em centro≠0, [TRG-03d]). A TABELA de
// pontos notáveis RACIONAIS continua sendo dona única em num_detail::fn_notable_value; os demais
// valores notáveis fora-de-zero ([SER-NOTABLE]: sin/cos/tan em c·π e inversas em pontos padrão)
// têm dona-única em internal/notable_angles.cpp ([GAP-AX/SHC-088]) — quem foge delas segue
// AUSENTE (polos, sextos, cos(1)…).
std::optional<Expression> local_identity_fold(FnKind kind, const std::vector<Expression>& children) {
  if (children.size() != 1) return std::nullopt;
  if (kind == FnKind::Log && children.front().type() == NodeType::Constant &&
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

// [LAMBERT] W(u·e^u) = u só na faixa do ramo: W_0 exige u ≥ −1; W_−1 exige u ≤ −1.
// Padrão AMPLIO: o argumento é um produto com exatamente UM fator exp(v) e os demais
// fatores formam u (dobrado); u == v é decidido por equivalent() (não por igualdade
// estrutural — 4·(a+1) e 4a+4 casam). Guarda de faixa: u racional literal decide por
// aritmética exata; caso contrário, finite_real_sign(u+1) decide quando a forma o
// permite (produto/potência de literais). Indecidível (ex.: u = −e/(e+1)) => fora.
std::optional<Expression> lambert_self_identity(FnKind kind,
                                                const std::vector<Expression>& children) {
  if ((kind != FnKind::LambertW && kind != FnKind::LambertWm1) || children.size() != 1)
    return std::nullopt;
  const Expression& arg = children.front();
  // u = 1: o argumento chega como constante e (exp(1) colapsa antes da dobra).
  if (arg.type() == NodeType::Constant && arg.symbol_identity().text() == "e")
    return kind == FnKind::LambertW ? std::optional<Expression>{number(1)} : std::nullopt;
    // W_0(e)=1; W_−1(e) não existe (domínio [−1/e, 0)).
  // Ponto de ramificação compartilhado: W_0(−1/e) = W_−1(−1/e) = −1
  // (as duas formas de −1/e: −exp(−1) e −e^(−1)).
  if (equivalent(arg, number(-1) * make_fn(FnKind::Exp, {number(-1)})) ||
      equivalent(arg, number(-1) * make_pow(euler(), number(-1))))
    return std::optional<Expression>{number(-1)};
  if (arg.type() != NodeType::Mul) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(arg, NodeType::Mul, factors);
  Expression v;
  bool have_exp = false;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    if (factor.type() == NodeType::Fn && factor.fn_kind() == FnKind::Exp &&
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

// Racional literal de uma forma FECHADA em aritmética racional pura (Rational, Add/Mul de
// literais, Pow de inteiro por inteiro): lê a forma do parser sem tocar símbolos/constantes.
// Usada só para reconhecer expoente/base literais em fold_rational_powers.
std::optional<Rational> literal_rational_of(const Expression& expr) {
  if (const auto value = expr.try_rational()) return value;
  if (expr.type() == NodeType::Add || expr.type() == NodeType::Mul) {
    Rational acc{expr.type() == NodeType::Add ? 1 : 0};
    bool first = true;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = literal_rational_of(ast_arg_at(expr, i));
      if (!part) return std::nullopt;
      acc = first ? *part
                  : expr.type() == NodeType::Add ? canon_rat_add(acc, *part)
                                                 : canon_rat_mul(acc, *part);
      first = false;
    }
    return acc;
  }
  if (expr.type() == NodeType::Pow && ast_arg_count(expr) == 2) {
    const auto base = literal_rational_of(ast_arg_at(expr, 0));
    const auto power = literal_rational_of(ast_arg_at(expr, 1));
    if (!base || !power || !power->is_integer() ||
        !power->numerator().fits_long_long())
      return std::nullopt;
    return num_detail::exact_power(*base, power->numerator().to_long_long());
  }
  return std::nullopt;
}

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
  if (rebuilt.type() != NodeType::Pow || ast_arg_count(rebuilt) != 2) return rebuilt;
  const auto base = literal_rational_of(ast_arg_at(rebuilt, 0));
  const auto power = literal_rational_of(ast_arg_at(rebuilt, 1));
  if (!base || !power) return rebuilt;
  if (base->is_zero() && power->is_zero()) return rebuilt;   // 0^0: política DEC-09 (indeterminado)
  if (power->is_integer() && !power->numerator().fits_long_long()) return rebuilt;
  const std::optional<Rational> value = power->is_integer()
      ? num_detail::exact_power(*base, power->numerator().to_long_long())
      : num_detail::exact_rational_power(*base, *power);
  return value ? canon_rat_expr(*value) : rebuilt;
}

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
  if (power && power->is_integer() && base.type() == NodeType::Pow && ast_arg_count(base) == 2) {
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

BasePower as_powered_factor(const Expression& factor) {
  if (factor.type() == NodeType::Pow && ast_arg_count(factor) == 2)
    return BasePower{ast_arg_at(factor, 0), ast_arg_at(factor, 1)};
  return BasePower{factor, number(1)};
}

std::vector<Expression> merge_same_base_powers(const std::vector<Expression>& factors) {
  std::vector<Expression> out;
  std::vector<bool> consumed(factors.size(), false);
  bool merged_any = false;
  for (std::size_t i = 0; i < factors.size(); ++i) {
    if (consumed[i]) continue;
    const BasePower mine = as_powered_factor(factors[i]);
    Expression sum = mine.exponent;
    for (std::size_t j = i + 1; j < factors.size(); ++j) {
      if (consumed[j]) continue;
      const BasePower other = as_powered_factor(factors[j]);
      if (!expr_equal(other.base, mine.base)) continue;
      const Expression merged = fold_exact(make_add({sum, other.exponent}));
      if (merged.is_null()) continue;   // soma de expoentes não dobra: fatores separados
      sum = merged;
      consumed[j] = true;
      merged_any = true;
    }
    if (expr_equal(sum, number(0))) continue;   // b^0 = 1: fator sai do produto
    // Dobra o fator fundido: pow(2, 1/2+1/2) → pow(2, 1) → 2 (antes ficava pow(2,1)).
    const Expression merged_factor = fold_exact(make_pow(mine.base, sum));
    out.push_back(merged_factor.is_null() ? make_pow(mine.base, sum) : merged_factor);
  }
  return merged_any ? out : factors;
}


bool free_of(const Expression& expr, const Expression& var) {
  // Negação de mentions_symbol(): var não-símbolo nunca casa (symbol_identity() vazio),
  // exatamente como a guarda var_is_symbol da versão anterior.
  return !mentions_symbol(expr, var);
}


Expression subst_var(const Expression& expr, const Expression& var, const Expression& replacement) {
  return subst_node(expr, var, replacement);
}

Expression normalize_container(const Expression& root, ContainerSelfRule self_rule) {
  if (root.is_null()) return root;
  const auto type = root.type();
  if (type != NodeType::Add && type != NodeType::Mul && type != NodeType::Pow) return root;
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
  if (type == NodeType::Add) reconstructed = make_add(rebuilt);
  else if (type == NodeType::Mul) reconstructed = make_mul(rebuilt);
  else reconstructed = make_pow(rebuilt[0], rebuilt[1]);
  if (const auto hit = self_rule(reconstructed)) return *hit;
  if (!changed) return root;
  return reconstructed;
}

std::optional<Rational> rational_exponent_of(const Expression& factor) {
  if (factor.type() != NodeType::Pow) return std::nullopt;
  if (ast_arg_count(factor) != 2) return std::nullopt;
  return ast_arg_at(factor, 1).try_rational();
}

Expression fold_exact(const Expression& expr) {
  if (expr.is_null()) return expr;
  switch (expr.type()) {
    case NodeType::Add: {
      std::vector<Expression> flat;
      canon_flatten(expr, NodeType::Add, flat);
      return fold_sum(flat);
    }
    case NodeType::Mul: {
      std::vector<Expression> flat;
      canon_flatten(expr, NodeType::Mul, flat);
      return fold_product(flat);
    }
    case NodeType::Pow: return fold_pow(expr);
    case NodeType::Fn: return fold_fn(expr);
    default: return expr;   // folhas e formas fora da aritmética: intactas (ausência honesta)
  }
}

Expression eval_at(const Expression& expr, const Expression& var, const Expression& point) {
  return fold_exact(subst_var(expr, var, point));
}

Expression scale_by(const Expression& coeff, const Expression& body) {
  if (coeff.is_null() || body.is_null()) reject("calc_detail: escala com operando nulo");
  if (body.type() == NodeType::Rational)
    return canon_rat_expr(canon_rat_mul(coeff.rational_value(), body.rational_value()));
  return fold_exact(make_mul({coeff, body}));
}

}  // namespace calc_detail
}  // namespace symmath
