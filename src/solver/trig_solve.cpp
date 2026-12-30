// trig_solve.cpp — F2 sub-lotes B+C+D (docs/solver_engine_prep_f2.md §3 linhas 1–8): famílias
// trig n∈ℤ sob domínio Real (gate feito no chamador): mono-termo sin/cos/tan(x)=c, argumento
// afim sin/cos/tan(a·x+b)=c com a,b concretos E famílias de ZEROS c=0 com argumento simólico-
// linear (sub-lote D, linha 'casos-gatilho') + fold harmônico de PARES de ZEROS com coeficientes
// CONCRETOS A·sin(θ)+B·cos(θ)=0 (DEC-47 GAP-AA-α, seção própria abaixo). Zero double no caminho
// simbólico: todo decisore é aritmética Rational exata via canon_rat_*. Determinismo C1:
// gerador principal primeiro (ramo principal do inverso), companheiro/de-escala depois; ordem
// canônica fixada nos pin de forma dos testes. Stack (diretriz size_ledger §8 @7c424ce, citada
// conforme prep F2 §4): a única recursão é a travessia da AST e a leitura do argumento afim
// (profundidade = árvore, sem acumulação por nível do solver); nenhuma função recursora além
// disso — o teto defensivo global CORE-DEPTH (eb3c0cc) já cobre as famílias trig.
#include "internal/ast_args.hpp"
#include "solver/trig_solve.hpp"

#include <vector>

#include "internal/poly_canon.hpp"   // canon_flatten/canon_rat_* — mesma base do matcher DEC-04=B
#include "internal/trace.hpp"
#include "internal/nonzero_canon.hpp"   // [CANON-NONZERO] forma canônica do sujeito nonzero(...)
#include "symmath/algebra/simplify.hpp"   // dobra de sinal exata da forma simbólica de c
#include "symmath/algebra/expand.hpp"     // [G1] distribuição pública p/ retry do menos-unário não dobrado
#include "symmath/core/constants.hpp"     // pi() opaco + is_constant_named (folhas permitidas em b)

namespace symmath {
namespace solver_detail {
namespace {

// Travessia rasa da AST (size_ledger §8 @7c424ce): sem pilha acumulada por frames de solve.
// references_unknown: versão única mentions() em internal/ast_args.hpp.

/**
 * @details Indica se um valor é um racional no intervalo unitário fechado [−1, 1].
 * @param value valor a testar
 * @return true somente para racional entre −1 e 1 inclusive.
 */
bool rational_within_unit(const Expression& value) {
  const auto fraction = value.try_rational();
  if (!fraction) return false;
  return *fraction <= Rational{1} && Rational{-1} <= *fraction;
}

/**
 * @details Lê um termo como racional exato, seja como literal direto seja como produto puramente racional.
 * @param term termo a ler
 * @return valor racional, ou nullopt quando há fator não racional.
 */
std::optional<Rational> rational_of_mul_term(const Expression& term) {
  if (term.try_rational()) return *term.try_rational();
  if (term.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  Rational factor{1};
  bool any_child = false;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(term); ++ast_arg_i) {
    const auto piece = ast_arg_at(term, ast_arg_i).try_rational();
    if (!piece) return std::nullopt;
    factor = canon_rat_mul(factor, *piece);
    any_child = true;
  }
  if (!any_child) return std::nullopt;
  return factor;
}

struct TrigTermCoefficient { Rational coefficient; Expression argument; };

/**
 * @details Lê o coeficiente racional de um termo trigonométrico de uma família dada, extraindo o argumento da função única presente.
 * @param term termo a ler
 * @param kind família trigonométrica esperada
 * @return coeficiente racional e argumento da função; nullopt quando não há exatamente uma função da família ou o coeficiente é zero.
 */
std::optional<TrigTermCoefficient> trig_term_coefficient(const Expression& term, FnKind kind) {
  if (term.type() == identity_of(FunctionalNodeType::Fn) && term.fn_kind() == kind && ast_arg_count(term) == 1) {
    return TrigTermCoefficient{Rational{1}, ast_arg_at(term, 0)};
  }
  if (term.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  // A diferença crua aninha mul(-1, mul(2, fn(u))) — achatar o Mul antes de ler os fatores.
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  Rational coefficient{1};
  Expression argument;
  bool fn_seen = false;
  for (const Expression& child : factors) {
    if (child.type() == identity_of(FunctionalNodeType::Fn) && child.fn_kind() == kind && ast_arg_count(child) == 1 &&
        !fn_seen) {
      fn_seen = true;
      argument = ast_arg_at(child, 0);
      continue;
    }
    if (const auto literal = rational_of_mul_term(child)) {
      coefficient = canon_rat_mul(coefficient, *literal);
      continue;
    }
    return std::nullopt;   // filho não-racional fora do Fn: forma não-reconhecida
  }
  if (!fn_seen || coefficient.is_zero()) return std::nullopt;
  return TrigTermCoefficient{coefficient, argument};
}

struct SplitTrigDifference {
  std::vector<Expression> rest;
  Expression argument;
  Rational coefficient{1};
};

/**
 * @details Separa a diferença normalizada em um termo trigonométrico e o restante livre da incógnita, registrando argumento e coeficiente.
 * @param difference diferença normalizada
 * @param kind família trigonométrica
 * @param unknown incógnita da dobra
 * @param linear_argument se o argumento pode ser afim, não apenas a incógnita nua
 * @return termos restantes livres da incógnita, argumento e coeficiente somente quando um termo trigonométrico é encontrado e nenhum termo restante menciona a incógnita; nullopt caso contrário.
 */
std::optional<SplitTrigDifference> split_trig_difference(const Expression& difference, FnKind kind,
                                                         const Expression& unknown,
                                                         bool linear_argument) {
  std::vector<Expression> terms;
  canon_flatten(difference, identity_of(AlgebraicNodeType::Add), terms);
  SplitTrigDifference split;
  bool fn_seen = false;
  for (const Expression& term : terms) {
    if (!fn_seen && (linear_argument ||
                     (term.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_at(term, 0) == unknown))) {
      if (const auto parsed = trig_term_coefficient(term, kind)) {
        fn_seen = true;
        split.argument = parsed->argument;
        split.coefficient = parsed->coefficient;
        continue;
      }
    }
    if (mentions(term, unknown)) return std::nullopt;   // forma não-reconhecida
    split.rest.push_back(term);
  }
  return fn_seen ? std::optional<SplitTrigDifference>(split) : std::nullopt;
}

/**
 * @details Calcula o lado direito c = −(soma dos termos restantes) quando todos são racionais, acumulando em aritmética racional exata.
 * @param rest termos restantes livres da incógnita
 * @return racional c; nullopt quando algum termo não é racional.
 */
std::optional<Expression> literal_rhs(const std::vector<Expression>& rest) {
  Rational total{0};
  for (const Expression& term : rest) {
    const auto fraction = rational_of_mul_term(term);
    if (!fraction) return std::nullopt;
    total = canon_rat_add(total, *fraction);
  }
  return canon_rat_expr(canon_rat_neg(total));
}

/**
 * @details Calcula o lado direito simbólico c = −Σ dos termos restantes, trocando o sinal por simplificação exata.
 * @param rest termos restantes
 * @return expressão c.
 */
Expression symbolic_rhs(const std::vector<Expression>& rest) {
  Expression total;
  for (const Expression& term : rest) total = total.is_null() ? term : total + term;
  return simplify(total.is_null() ? number(0) : number(0) - total);
}

/**
 * @details Reúne os dados publicados por uma família — termos restantes, valor e offset afim opcional — como base do cheque de frescor do parâmetro.
 * @param rest termos restantes da diferença
 * @param value valor do lado direito
 * @param offset offset afim opcional
 * @return lista de dados publicados.
 */
std::vector<Expression> published_data(const std::vector<Expression>& rest,
                                       const Expression& value,
                                       const std::optional<Expression>& offset) {
  std::vector<Expression> data{rest.begin(), rest.end()};
  data.push_back(value);
  if (offset) data.push_back(*offset);
  return data;
}

/**
 * @details Escolhe um parâmetro fresco k, ou n como fallback, para a família, evitando a própria incógnita e símbolos já presentes nos dados publicados.
 * @param unknown incógnita da família
 * @param data dados publicados a evitar
 * @return parâmetro fresco; nullopt quando k e n estão ambos capturados.
 */
std::optional<Expression> family_parameter(const Expression& unknown,
                                           const std::vector<Expression>& data) {
  for (const char* name : {"k", "n"}) {
    const Expression candidate = symbol(name);
    if (candidate == unknown) continue;
    bool clash = false;
    for (const Expression& item : data)
      if (!item.is_null() && mentions(item, candidate)) { clash = true; break; }
    if (!clash) return candidate;
  }
  return std::nullopt;
}

/**
 * @details Publica uma família trigonométrica com geradores e condição de integralidade do parâmetro, marcando completude quando o valor é racional concreto e ramo limitado caso contrário.
 * @param difference diferença normalizada
 * @param value valor do lado direito
 * @param param parâmetro fresco
 * @param generators geradores da família
 * @param stage etapa de tracing
 * @param complete_note nota de tracing para completude
 * @param branch_note nota de tracing para ramo limitado
 * @return conjunto de soluções com status Complete ou BranchLimited conforme o valor.
 */
SolutionSet gated_rational_family(const Expression& difference, const Expression& value,
                         const Expression& param,
                         std::vector<std::vector<Replacement>> generators, const char* stage,
                         const char* complete_note, const char* branch_note) {
  // Os parâmetros diagnósticos só o canal de tracing consome (evapora quando SYMMATH_TRACE off).
  (void)difference; (void)stage; (void)complete_note; (void)branch_note;
  SolutionSet result;
  result.solutions = std::move(generators);
  result.conditions = Assumptions{}.with(integer(param));
  result.status = value.type() == identity_of(NumericNodeType::Rational) ? SolveStatus::Complete
                                                     : SolveStatus::BranchLimited;
  TRACE_STEP(stage, difference, Expression(),
             result.status == SolveStatus::Complete ? complete_note : branch_note);
  return result;
}

/**
 * @details Refuta estruturalmente, em aritmética racional exata, valores |c| > 1 nas dobras acotadas sin e cos, publicando ausência provada.
 * @param literal valor racional do lado direito
 * @param difference diferença normalizada
 * @param stage etapa de tracing
 * @return conjunto vazio completo quando |c| > 1 é provado; nullopt quando o valor não é literal ou está dentro de [−1, 1].
 * @note tan não passa por aqui: é sobrejetiva em ℝ.
 */
std::optional<SolutionSet> proved_out_of_range(const std::optional<Expression>& literal,
                                               const Expression& difference,
                                               const char* stage) {
  (void)difference; (void)stage;   // só o canal de tracing consome (evapora quando trace off)
  if (!literal || rational_within_unit(*literal)) return std::nullopt;
  SolutionSet proved_empty;   // refutado estruturalmente: Complete+vazio legítimo
  proved_empty.status = SolveStatus::Complete;   // default do struct é Unknown: declarar a prova
  TRACE_STEP(stage, difference, Expression(),
             "F2-B/C: |c|>1 refutado estruturalmente sob Real => Complete+empty legitimo");
  return proved_empty;
}

/**
 * @details Indica se uma folha é admitida no termo constante b de um argumento afim: racionais, π e potências de base concreta.
 * @param node folha a testar
 * @return true para racionais, π e potências de base racional ou π; false para símbolos e demais folhas.
 */
bool constant_leaf_allowed(const Expression& node) {
  if (node.type() == identity_of(NumericNodeType::Rational) || is_constant_named(node, "pi")) return true;
  if (node.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(node) == 2 &&
      (ast_arg_at(node, 0).type() == identity_of(NumericNodeType::Rational) || is_constant_named(ast_arg_at(node, 0), "pi")))
    return true;   // base concreta; expoente pode ser símbolo (SHC-052: alcance real declarado)
  if (node.type() == identity_of(AlgebraicNodeType::Add) || node.type() == identity_of(AlgebraicNodeType::Mul)) {
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i) {
      if (!constant_leaf_allowed(ast_arg_at(node, ast_arg_i))) return false;
    }
  }
  if (node.type() == identity_of(AlgebraicNodeType::Add) || node.type() == identity_of(AlgebraicNodeType::Mul)) return true;
  return false;   // símbolos/Numeric/etc: fora da dobra concreta (sub-lote D)
}

/**
 * @details Lê um termo linear q·x com coeficiente racional, exigindo exatamente uma ocorrência da incógnita.
 * @param term termo linear a ler
 * @param unknown incógnita
 * @return coeficiente q; nullopt para zero ou mais de uma ocorrência, expoente diferente de 1 ou coeficiente não racional.
 */
std::optional<Rational> linear_mul_coefficient(const Expression& term, const Expression& unknown) {
  if (term == unknown) return Rational{1};
  if (term.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  Rational factor{1};
  int atom_seen = 0;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(term); ++ast_arg_i) {
    const Expression child = ast_arg_at(term, ast_arg_i);
    if (child == unknown) { ++atom_seen; continue; }
    const auto fraction = child.try_rational();
    if (!fraction) return std::nullopt;
    factor = canon_rat_mul(factor, *fraction);
  }
  if (atom_seen != 1) return std::nullopt;   // 0: sem átomo; ≥2: não-linear (SHC-050)
  return std::optional<Rational>(factor);
}

struct AffineArgument { Rational coefficient; Expression offset; };

/**
 * @details Lê um argumento como afim a·x + b, acumulando o coeficiente em aritmética racional exata e o offset em ordem canônica.
 * @param argument argumento a ler
 * @param unknown incógnita
 * @return forma afim com coeficiente não nulo; nullopt quando há símbolo no coeficiente ou no offset.
 */
std::optional<AffineArgument> read_add_affine(const Expression& argument,
                                          const Expression& unknown) {
  std::vector<Expression> parts;
  canon_flatten(argument, identity_of(AlgebraicNodeType::Add), parts);
  AffineArgument affine{};
  bool slope_seen = false;
  for (const Expression& part : parts) {
    if (!mentions(part, unknown)) {
      if (!constant_leaf_allowed(part)) return std::nullopt;   // b símbolo: sub-lote D
      affine.offset = affine.offset.is_null() ? part : affine.offset + part;
      continue;
    }
    const auto slope = linear_mul_coefficient(part, unknown);
    if (!slope) return std::nullopt;   // a símbolo/expoente: sub-lote D
    affine.coefficient = slope_seen ? canon_rat_add(affine.coefficient, *slope) : *slope;
    slope_seen = true;
  }
  if (!slope_seen || affine.coefficient.is_zero()) return std::nullopt;
  return affine;
}

/**
 * @details Lê um argumento afim após dobrar o menos-unário por expansão, para formas como −(x+1) que a leitura estrutural crua não reconhece.
 * @param argument argumento a ler
 * @param unknown incógnita
 * @return forma afim da expansão, ou nullopt quando ela também não fecha.
 */
std::optional<AffineArgument> read_affine_folded(const Expression& argument,
                                                const Expression& unknown) {
  return read_add_affine(expand_all(argument), unknown);
}

/**
 * @details Monta os ângulos-base por família — arcsin e π − arcsin, arccos e −arccos, ou o gerador único arctan — com deslocamento de período, colapsando o par em um único ângulo quando |c| = 1.
 * @param kind família trigonométrica
 * @param value valor do lado direito
 * @param shift deslocamento de período
 * @return ângulos-base em ordem determinística.
 */
std::vector<Expression> base_angles(FnKind kind, const Expression& value,
                                    const Expression& shift) {
  // [SHC-051] Borda |c|=1 em Q exato: os dois ângulos-base caem na MESMA classe resíduo mod
  // período (sin ±1: π−arcsin(±1)≡arcsin(±1); cos ±1: −θ≡θ só em θ∈{0,π}) ⇒ o par seria
  // redundância somatória. Dispara SÓ em Rational ±1 literal; simbólico permanece em par.
  const auto ratio = value.try_rational();
  const bool unit_boundary = ratio && (*ratio == Rational{1} || *ratio == Rational{-1});
  if (kind == FnKind::Sin) {
    const Expression arc = arcsin(value);
    if (unit_boundary) return {arc + shift};
    return {arc + shift, pi() - arc + shift};
  }
  if (kind == FnKind::Cos) {
    const Expression arc = arccos(value);
    if (unit_boundary) return {arc + shift};
    return {arc + shift, -arc + shift};
  }
  return {arctan(value) + shift};
}

constexpr const char* k_complete_note =
    "F2-B/C: c racional concreto dentro do range da familia => Complete com geradores "
    "publicados + integer(k)";
constexpr const char* k_branch_note =
    "F2-B/C: c sem prova de range (simbolo/numeric-opaco) => familia publicada mas "
    "BranchLimited (decisao dura DEC-S1=A: nunca Complete sem prova de completude)";

/**
 * @details Devolve a etapa de tracing canônica da família trigonométrica da família dada.
 * @param kind família trigonométrica
 * @return identificador de etapa para sin, cos ou tan.
 */
const char* family_stage(FnKind kind) {
  switch (kind) {
    case FnKind::Sin: return "solve/sin_family";
    case FnKind::Cos: return "solve/cos_family";

    case FnKind::None:

    case FnKind::Tan:

    case FnKind::ArcSin:

    case FnKind::ArcCos:

    case FnKind::ArcTan:

    case FnKind::Sinh:

    case FnKind::Cosh:

    case FnKind::Tanh:

    case FnKind::Exp:

    case FnKind::Log:

    case FnKind::Gamma:

    case FnKind::Abs:

    case FnKind::Erf:

    case FnKind::Floor:

    case FnKind::Sign:

    case FnKind::BigO:

    case FnKind::Binomial:

    case FnKind::HarmonicNumber:

    case FnKind::Zeta:

    case FnKind::PolyGamma:

    case FnKind::Beta:

    case FnKind::Si:

    case FnKind::Ei:

    case FnKind::LambertW:

    case FnKind::LambertWm1:

    case FnKind::ZetaDeriv:
    default: return "solve/tan_family";
  }
}

/**
 * @details Publica a família de soluções de uma dobra trigonométrica mono-termo ou de argumento afim, decidindo completude ou ramo limitado conforme o valor ser racional concreto ou simbólico.
 * @param difference diferença normalizada
 * @param unknown incógnita
 * @param kind família trigonométrica
 * @param affine_argument se o argumento pode ser afim
 * @param stage etapa de tracing
 * @return família de soluções quando a dobra é reconhecida; nullopt fora dela.
 */
std::optional<SolutionSet> trig_family_folder(const Expression& difference,
                                              const Expression& unknown, FnKind kind,
                                              bool affine_argument, const char* stage) {
  const auto split = split_trig_difference(difference, kind, unknown, affine_argument);
  if (!split) return std::nullopt;
  const std::vector<Expression>& rest = split->rest;
  const Expression& argument = split->argument;
  const Rational& coefficient = split->coefficient;
  std::optional<AffineArgument> affine;
  std::optional<Rational> inverse;
  if (affine_argument) {
    affine = read_add_affine(argument, unknown);   // a/b símbolo => sub-lote D
    if (!affine) affine = read_affine_folded(argument, unknown);   // [G1]: retry c/ sinal dobrado via expand_all
    if (!affine) return std::nullopt;
    inverse = canon_rat_div(Rational{1}, affine->coefficient);   // a≠0 estrutural
    if (!inverse) return std::nullopt;
  }
  // Coeficiente do termo trig: c·fn(u) + Σrest = 0 ⟺ fn(u) = (−Σrest)/c. Coeficiente 1
  // segue o caminho byte-idêntico; c≠1 divide o alvo (literal em Q exato; simbólico via
  // simplify — mesmo canal do symbolic_rhs). O cheque |c|>1 julga o valor DIVIDIDO.
  std::optional<Expression> value;
  if (const auto literal = literal_rhs(rest)) {
    const auto fraction = literal->try_rational();   // literal_rhs emite só Rational
    if (!fraction) return std::nullopt;
    if (coefficient.is_one()) {
      value = *literal;
    } else if (const auto divided = canon_rat_div(*fraction, coefficient)) {
      value = canon_rat_expr(*divided);
    } else {
      return std::nullopt;
    }
  } else {
    value = symbolic_rhs(rest);
    if (!coefficient.is_one())
      value = simplify(make_mul({*value, canon_rat_expr(*canon_rat_div(Rational{1}, coefficient))}));
  }
  if (kind != FnKind::Tan)   // tan é sobrejetiva em ℝ: não há caso |c|>1
    if (const auto value_literal = value->try_rational(); value_literal)
      if (const auto empty =
              proved_out_of_range(std::optional<Expression>{canon_rat_expr(*value_literal)},
                                  difference, stage))
        return empty;
  const Expression& value_ref = *value;
  // BUG-13: parâmetro FRESCO — sem captura da incógnita nem de símbolos dos dados publicados;
  // offset concreta entra no cheque de colisão na dobra afim.
  const auto param = family_parameter(
      unknown, published_data(rest, value_ref,
                              affine ? std::optional<Expression>{affine->offset} : std::nullopt));
  if (!param) return std::nullopt;   // ambos capturados: ausência honesta, jamais fabricar
  // Período é da FAMÍLIA, não da dobra: π para tan (período pinado prep §3 linha 6),
  // 2π para sin/cos — mesma escolha declarada nas duas dobras fundidas aqui.
  const Expression shift = kind == FnKind::Tan ? pi() * *param : number(2) * pi() * *param;
  const std::optional<Expression> scale =
      affine ? std::optional<Expression>{canon_rat_expr(*inverse)} : std::nullopt;
  std::vector<std::vector<Replacement>> generators;
  for (const Expression& angle : base_angles(kind, value_ref, shift)) {
    if (!affine) {
      generators.push_back({Replacement{unknown, angle}});
      continue;
    }
    // b ausente (offset nulo) NÃO entra na construção — push_operand rejeita operando nulo
    // (regra da casa); sem b o ramo é apenas a escala do ângulo-base.
    const Expression shifted = affine->offset.is_null() ? angle : angle - affine->offset;
    generators.push_back({Replacement{unknown, shifted * *scale}});
  }
  return gated_rational_family(difference, value_ref, *param, std::move(generators), stage,
                      k_complete_note, k_branch_note);
}

// ==================== DEC-47 GAP-AA-α: fold harmônico de ZEROS (coeficientes CONCRETOS) =======
// PROVA DE COMPLETUDE REGISTRADA PELA ARBITRAGEM (DEC-47 item 2 — comentário-de-cabeçalho
// OBRIGATÓRIO, padrão k_zeros_complete_note): para QUALQUER solução real θ de
// A·sin(θ)+B·cos(θ)=0 com A∈Q concreto A≠0: se cosθ=0 então sinθ=±1 e o lado esquerdo vale
// ±A≠0 — contradição com a equação (=0). Logo cosθ≠0 é FORÇADO e a divisão por cosθ é
// LEGÍTIMA: A·tanθ+B=0 ⇔ tanθ=−B/A ∈ Q-exato (A≠0 estrutural na leitura). Recíproco imediato:
// todo θ com tanθ=−B/A satisfaz a equação multiplicando por cosθ≠0. A rede de tan é
// π-periódica e os zeros são π-periódicos (sin(θ+π)=−sinθ e cos(θ+π)=−cosθ invertem ambos os
// sinais ⇒ mesmo zero), logo o quadrante é IRRELEVANTE para c=0 e arctan basta — arctan nunca
// toca o polo π/2+πm ((−π/2,π/2) aberto, mesmo argumento do mono em base_angles/:229–235).
// Divisões por A e por a são estruturais em Q (A≠0 e a≠0 exigidos na leitura; canon_rat_div).
// Status Complete JUSTIFICADO por esta prova — BranchLimited aqui seria sub-claim indevido.
constexpr const char* k_harmonic_complete_note =
    "DEC-47 GAP-AA-alpha: cos(theta)=0 forcado por A concreto !=0 => divisao por cos legitima; "
    "tan(theta)=-B/A em Q-exato; rede de tan pi-periodica == zeros pi-periodicos (quadrante "
    "irrelevante p/ c=0); arctan nunca toca polo => Complete provado (sem bound |c|<=1: c=0)";

struct HarmonicTerm { FnKind kind; Rational coefficient; Expression argument; };

/**
 * @details Lê um termo como coeficiente racional vezes um único átomo trigonométrico de argumento simples.
 * @param term termo a ler
 * @return família, argumento e coeficiente; nullopt para produto de dois átomos ou fator não racional.
 */
std::optional<HarmonicTerm> harmonic_term_of(const Expression& term) {
  HarmonicTerm out{};
  bool fn_seen = false;
  Rational factor{1};
  if (term.type() == identity_of(FunctionalNodeType::Fn)) {
    if (ast_arg_count(term) != 1) return std::nullopt;
    out.kind = term.fn_kind();
    out.argument = ast_arg_at(term, 0);
    fn_seen = true;
  } else {
    if (term.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(term); ++ast_arg_i) {
      const Expression child = ast_arg_at(term, ast_arg_i);
      if (child.type() == identity_of(FunctionalNodeType::Fn)) {
        if (fn_seen || ast_arg_count(child) != 1) return std::nullopt;   // produto: fora
        out.kind = child.fn_kind();
        out.argument = ast_arg_at(child, 0);
        fn_seen = true;
        continue;
      }
      const auto piece = child.try_rational();
      if (!piece) return std::nullopt;
      factor = canon_rat_mul(factor, *piece);
    }
  }
  if (!fn_seen) return std::nullopt;
  out.coefficient = factor;
  return std::optional<HarmonicTerm>(out);
}

struct HarmonicPair { Rational sine{0}; Rational cosine{0}; Expression argument; };
struct HarmonicRead { HarmonicPair pair; std::vector<Expression> rest; };

/**
 * @details Classifica uma diferença como par harmônico sin/cos do mesmo argumento, somando coeficientes por família em aritmética racional exata.
 * @param difference diferença a classificar
 * @return par harmônico com coeficientes não nulos, ou nullopt para argumentos diferentes, par incompleto ou coeficiente zero.
 */
std::optional<HarmonicRead> read_add_harmonic(const Expression& difference) {
  std::vector<Expression> terms;
  canon_flatten(difference, identity_of(AlgebraicNodeType::Add), terms);
  HarmonicRead read{};
  int seen_sin = 0;
  int seen_cos = 0;
  for (const Expression& term : terms) {
    const auto piece = harmonic_term_of(term);
    if (!piece || (piece->kind != FnKind::Sin && piece->kind != FnKind::Cos)) {
      read.rest.push_back(term);
      continue;
    }
    if (seen_sin + seen_cos > 0 && piece->argument != read.pair.argument)
      return std::nullopt;   // frequência mista: fora da dobra α
    read.pair.argument = piece->argument;
    if (piece->kind == FnKind::Sin) {
      read.pair.sine = seen_sin ? canon_rat_add(read.pair.sine, piece->coefficient)
                                : piece->coefficient;
      ++seen_sin;
    } else {
      read.pair.cosine = seen_cos ? canon_rat_add(read.pair.cosine, piece->coefficient)
                                  : piece->coefficient;
      ++seen_cos;
    }
  }
  if (!seen_sin || !seen_cos) return std::nullopt;   // par genuíno exigido
  if (read.pair.sine.is_zero() || read.pair.cosine.is_zero())
    return std::nullopt;   // degenerado: recusa nomeada (prova exige A≠0; B=0 fora da dobra α)
  return std::optional<HarmonicRead>(read);
}

/**
 * @details Monta o numerador do gerador harmônico: arctan(−B/A) + π·param − b, omitindo b quando nulo.
 * @param param parâmetro inteiro da família
 * @param pair par harmônico com coeficientes A e B
 * @param affine forma afim do argumento
 * @return numerador do gerador; nulo quando a razão não fecha.
 */
std::optional<Expression> harmonic_numerator(const Expression& param, const HarmonicPair& pair,
                              const AffineArgument& affine) {
  const auto ratio = canon_rat_div(canon_rat_neg(pair.cosine), pair.sine);   // −B/A em Q exato
  if (!ratio) return std::nullopt;   // inalcançável após o gate ≠0; ausência > palpite
  Expression numerator = arctan(canon_rat_expr(*ratio)) + pi() * param;
  return affine.offset.is_null() ? std::optional<Expression>{numerator}
                                 : numerator - affine.offset;
}

/**
 * @details Publica a família completa de zeros de um par harmônico A·sin(a·x+b) + B·cos(a·x+b) = 0, com escala 1/a em aritmética racional exata.
 * @param difference diferença a resolver
 * @param unknown incógnita
 * @return família completa com condição de integralidade quando o par harmônico e o argumento afim são reconhecidos; nullopt caso contrário.
 */
std::optional<SolutionSet> trig_harmonic_zeros_folder(const Expression& difference,
                                                      const Expression& unknown) {
  const auto read = read_add_harmonic(difference);
  if (!read) return std::nullopt;                        // não é par harmônico concreto
  // [HARM-UN] Retry ÚNICO com sinal dobrado via expand_all — MESMA machinery já publicada em
  // trig_affine_folder ([G1]); dispara só quando a leitura crua recusa ⇒ aceitos hoje seguem o
  // caminho byte-idêntico (drift-zero por construção). O menos-unário NÃO altera a prova acima:
  // tan(θ)=−B/A e a rede (base+πk−b)/a são invariantes sob a↦−a (a≠0 estrutural); a paridade
  // sin(−t)=−sin t / cos(−t)=cos t apenas reposiciona sinais lidos — mesma rede em Q exato.
  auto affine = read_add_affine(read->pair.argument, unknown);
  if (!affine) affine = read_affine_folded(read->pair.argument, unknown);   // [HARM-UN] menos-unário não dobrado
  if (!affine) return std::nullopt;                      // a/b símbolo ou não-linear: SLD-07 intacto
  const auto literal = literal_rhs(read->rest);
  const auto rhs = literal ? literal->try_rational() : std::nullopt;
  if (!rhs || !rhs->is_zero()) return std::nullopt;      // c≠0 (fatia β vetada) ou rest simbólico
  // Frescor BUG-13 estendido (design §3-AA-α): A, B e offset entram no cheque de colisão.
  std::vector<Expression> data{read->rest.begin(), read->rest.end()};
  data.push_back(canon_rat_expr(read->pair.sine));
  data.push_back(canon_rat_expr(read->pair.cosine));
  if (!affine->offset.is_null()) data.push_back(affine->offset);
  const auto param = family_parameter(unknown, data);
  if (!param) return std::nullopt;                       // binder capturado: ausência honesta
  const auto generator_opt = harmonic_numerator(*param, read->pair, *affine);
  if (!generator_opt) return std::nullopt;
  Expression generator = *generator_opt;
  if (!affine->coefficient.is_one()) {                   // escala por 1/a ∈ Q exato (a≠0)
    const auto inverse = canon_rat_div(Rational{1}, affine->coefficient);
    if (!inverse) return std::nullopt;
    generator = generator * canon_rat_expr(*inverse);
  }
  SolutionSet result;
  result.solutions.push_back({Replacement{unknown, generator}});
  result.conditions = Assumptions{}.with(integer(*param));
  result.status = SolveStatus::Complete;   // completude PROVADA no comentário-de-cabeçalho acima
  TRACE_STEP("solve/harmonic_zeros_family", difference, Expression(), k_harmonic_complete_note);
  return result;
}

// ==================== Sub-lote D (prep F2 §3 linha 'casos-gatilho'): família de ZEROS ==========
// com argumento simólico-linear sin/cos(a·u+b)=0 onde a,b podem ser SÍMBOLOS livres.

/**
 * @details Lê um termo linear estrutural aceitando coeficiente simbólico, exigindo exatamente uma ocorrência da incógnita e fator livre dela.
 * @param term termo linear a ler
 * @param unknown incógnita
 * @return coeficiente simbólico; nullopt para expoente, múltiplas referências ou coeficiente que menciona a incógnita.
 */
std::optional<Expression> symbolic_slope_mul_of(const Expression& term, const Expression& unknown) {
  if (term == unknown) return number(1);
  if (term.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  Expression factor;
  int atom_seen = 0;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(term); ++ast_arg_i) {
    const Expression child = ast_arg_at(term, ast_arg_i);
    if (child == unknown) { ++atom_seen; continue; }
    factor = factor.is_null() ? child : factor * child;
  }
  if (atom_seen != 1 || factor.is_null()) return std::nullopt;
  return factor;
}

struct SymbolicLinear { Expression slope; Expression offset; };

/**
 * @details Lê um argumento como slope·u + offset com slope possivelmente simbólico, exigindo exatamente um termo que menciona a incógnita.
 * @param argument argumento a ler
 * @param unknown incógnita
 * @return forma linear simbólica; nullopt quando a incógnita aparece em mais de um termo ou não aparece.
 */
std::optional<SymbolicLinear> read_symbolic_add_linear(const Expression& argument,
                                                   const Expression& unknown) {
  std::vector<Expression> parts;
  canon_flatten(argument, identity_of(AlgebraicNodeType::Add), parts);
  SymbolicLinear slot{};
  int slope_terms = 0;
  for (const Expression& part : parts) {
    if (!mentions(part, unknown)) {
      slot.offset = slot.offset.is_null() ? part : slot.offset + part;
      continue;
    }
    const auto slope = symbolic_slope_mul_of(part, unknown);
    if (++slope_terms > 1 || !slope || mentions(*slope, unknown)) return std::nullopt;
    slot.slope = *slope;
  }
  return slope_terms == 1 ? std::optional<SymbolicLinear>(slot) : std::nullopt;
}

/**
 * @details Escolhe um parâmetro inteiro fresco k, ou n como fallback, sem captura de binder por slope ou offset.
 * @param unknown incógnita da família
 * @param linear forma linear simbólica
 * @return parâmetro fresco; nullopt quando k e n estão ambos capturados.
 */
std::optional<Expression> fresh_parameter(const Expression& unknown,
                                          const SymbolicLinear& linear) {
  for (const char* name : {"k", "n"}) {
    const Expression candidate = symbol(name);
    if (candidate == unknown) continue;
    if (mentions(linear.slope, candidate)) continue;
    if (!linear.offset.is_null() && mentions(linear.offset, candidate)) continue;
    return candidate;
  }
  return std::nullopt;
}

// mentions_symbol (sem alvo): versão única has_free_symbol() em internal/ast_args.hpp.

/**
 * @details Indica se um nó é uma potência de expoente racional negativo.
 * @param node nó a testar
 * @return true somente para potência de expoente racional negativo.
 */
bool negative_power_of(const Expression& node) {
  if (node.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(node) != 2) return false;
  const auto exponent = ast_arg_at(node, 1).try_rational();
  return exponent && exponent->is_negative();
}

/**
 * @details Acrescenta um item a uma lista somente quando ele ainda não está presente, preservando a ordem de primeira aparição.
 * @param found lista de base (por valor)
 * @param item item a acrescentar
 * @return lista com o item acrescentado, ou a lista original quando ele já está presente.
 */
std::vector<Expression> push_unique(std::vector<Expression> found, const Expression& item) {
  for (const Expression& seen : found) {
    if (seen == item) return found;
  }
  found.push_back(item);
  return found;
}

/**
 * @details Coleta os fatores multiplicativos de uma expressão para publicação de condições nonzero, ignorando racionais puros e potências negativas, que têm tratamento próprio.
 * @param node expressão a percorrer
 * @return fatores coletados, sem duplicatas, em ordem de primeira aparição.
 */
std::vector<Expression> collect_mul_factors(const Expression& node) {
  if (node.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> collected;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i)
      for (const Expression& factor : collect_mul_factors(ast_arg_at(node, ast_arg_i)))
        collected = push_unique(std::move(collected), factor);
    return collected;
  }
  if (node.try_rational() || negative_power_of(node)) return {};   // potências negativas: abaixo
  return {node};
}

/**
 * @details Coleta as bases de potências negativas que contêm símbolo livre, para publicação de condições nonzero.
 * @param node expressão a percorrer
 * @return bases coletadas, sem duplicatas, em ordem de primeira aparição.
 */
std::vector<Expression> collect_negative_power_bases(const Expression& node) {
  if (negative_power_of(node) && has_free_symbol(ast_arg_at(node, 0))) {
    return {ast_arg_at(node, 0)};
  }
  std::vector<Expression> collected;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(node); ++ast_arg_i)
    for (const Expression& base : collect_negative_power_bases(ast_arg_at(node, ast_arg_i)))
      collected = push_unique(std::move(collected), base);
  return collected;
}

/**
 * @details Monta as condições da família de zeros simbólicos em ordem declarada: integralidade do parâmetro, depois nonzero dos fatores e denominadores simbólicos da slope e do offset, na forma canônica dos zeros.
 * @param param parâmetro inteiro da família
 * @param linear forma linear simbólica
 * @return hipóteses da família.
 */
Assumptions zeros_conditions(const Expression& param, const SymbolicLinear& linear) {
  Assumptions conditions = Assumptions{}.with(integer(param));
  std::vector<Expression> divisors = collect_mul_factors(linear.slope);
  for (const Expression& divisor : collect_negative_power_bases(linear.slope))
    divisors = push_unique(std::move(divisors), divisor);
  if (!linear.offset.is_null())
    for (const Expression& divisor : collect_negative_power_bases(linear.offset))
      divisors = push_unique(std::move(divisors), divisor);
  for (const Expression& divisor : divisors)
    conditions = conditions.with(detail::nonzero_canonical(divisor));
  return conditions;
}

/**
 * @details Monta o gerador da rede de zeros de período π — π/2 + π·param − b para cos e π·param − b para sin — omitindo b quando nulo.
 * @param kind família trigonométrica
 * @param param parâmetro inteiro da família
 * @param linear forma linear simbólica
 * @return numerador do gerador de zeros.
 */
Expression zeros_numerator(FnKind kind, const Expression& param, const SymbolicLinear& linear) {
  Expression numerator =
      kind == FnKind::Cos ? pi() / number(2) + pi() * param : pi() * param;
  return linear.offset.is_null() ? numerator : numerator - linear.offset;
}

// COMPLETUDE PUBLICADA (mesmo rigor exigido das dobras B/C): para c=0 NÃO há checagem |c|≤1 —
// 0 está SEMPRE no alcance das dobras acotadas; a completude da rede {base+π·k/a} para os zeros
// de sin/cos é prova ESTRUTURAL análoga à sobrejetividade de tan aceita no ciclo C (todo zero
// de sin/cos é da forma base+π·m com m∈ℤ — caracterização padrão dos zeros). A divisão por a é
// válida sob nonzero(a) PUBLICADO como condition, cobrindo o caso degenerado a=0 (contrato
// F1-2/DEC-09=A: Complete ⇔ condição publicada cobre o degenerado). Sem lookup de forma
// famosa (anti-SOLV-003): tudo sai da machinery genérica de split+leitura linear.
constexpr const char* k_zeros_complete_note =
    "F2-D familia de ceros: c=0 dispensa bound |c|<=1 (0 sempre em alcance); rede de zeros "
    "base+pi*k completa para sin/cos (analogia estrutural da sobrejetividade de tan, ciclo C); "
    "divisao valida sob nonzero publicado => degenerado coberto (DEC-09=A)";

/**
 * @details Publica a rede completa de zeros de sin ou cos de argumento linear simbólico a·u + b = 0, com condições explícitas de nonzero dos divisores que surgem.
 * @param difference diferença a resolver
 * @param unknown incógnita
 * @param kind família trigonométrica sin ou cos
 * @return família completa de zeros quando a dobra é reconhecida e o lado direito é zero; nullopt caso contrário.
 */
std::optional<SolutionSet> trig_zeros_folder(const Expression& difference,
                                             const Expression& unknown, FnKind kind) {
  const auto split = split_trig_difference(difference, kind, unknown, true);
  if (!split) return std::nullopt;
  const std::vector<Expression>& rest = split->rest;   // ceros: c·fn(u)=0 ⟺ fn(u)=0 (c≠0 garantido pelo split)
  const Expression& argument = split->argument;
  const Rational& coefficient = split->coefficient;
  // Escopo D é só ceros: o ADD canônico PRESERVA o termo 0 (CONS-01), então a checagem é
  // "rhs literal vale zero em Q exato" (não rest.empty()); c≠0 ou não-decidido ⇒ recusa.
  const auto literal = literal_rhs(rest);
  const auto rhs = literal ? literal->try_rational() : std::nullopt;
  if (!rhs || !rhs->is_zero()) return std::nullopt;   // c≠0 ou não-decidido em Q: recusa
  const auto linear = read_symbolic_add_linear(argument, unknown);
  if (!linear) return std::nullopt;
  const auto param = fresh_parameter(unknown, *linear);
  if (!param) return std::nullopt;   // binder capturado: ausência honesta, jamais fabricar
  SolutionSet result;
  result.solutions.push_back(
      {Replacement{unknown, zeros_numerator(kind, *param, *linear) / linear->slope}});
  result.conditions = zeros_conditions(*param, *linear);
  result.status = SolveStatus::Complete;   // completude publicada no comentário acima + trace
  TRACE_STEP("solve/zeros_family", difference, Expression(), k_zeros_complete_note);
  return result;
}

// ==================== Familia linear simbolica com alvo arbitrario (peeling aninhado) ========
// Generalizacao do trig_zeros_folder (mesma leitura linear simbolica + condicoes nonzero
// de zeros_conditions) para alvo v != 0: fn(slope*x+offset) = v. Os angulos-base sao os
// mesmos de base_angles (arcsin/arccos/arctan + periodo da familia); completude segue a
// regra DEC-S1=A ja aplicada em gated_rational_family: v racional => Complete, v simbolico =>
// BranchLimited (ramo do inverso nao provado). |v| > 1 racional em sin/cos => vazio provado.
std::optional<Expression> fresh_parameter_avoiding(const Expression& unknown,
                                                   const SymbolicLinear& linear,
                                                   const std::vector<Expression>& avoid) {
  for (const char* name : {"k", "n"}) {
    const Expression candidate = symbol(name);
    if (candidate == unknown) continue;
    if (mentions(linear.slope, candidate)) continue;
    if (!linear.offset.is_null() && mentions(linear.offset, candidate)) continue;
    bool clash = false;
    for (const Expression& item : avoid)
      if (!item.is_null() && mentions(item, candidate)) { clash = true; break; }
    if (!clash) return candidate;
  }
  return std::nullopt;
}

std::optional<SolutionSet> trig_linear_family_folder(const Expression& difference,
                                                     const Expression& unknown, FnKind kind,
                                                     const std::vector<Expression>& extra_params) {
  const auto split = split_trig_difference(difference, kind, unknown, true);
  if (!split) return std::nullopt;
  const std::vector<Expression>& rest = split->rest;
  const Expression& argument = split->argument;
  const Rational& coefficient = split->coefficient;
  std::optional<Expression> value;
  if (const auto literal = literal_rhs(rest)) {
    const auto fraction = literal->try_rational();
    if (!fraction) return std::nullopt;
    if (coefficient.is_one()) {
      value = *literal;
    } else if (const auto divided = canon_rat_div(*fraction, coefficient)) {
      value = canon_rat_expr(*divided);
    } else {
      return std::nullopt;
    }
  } else {
    value = symbolic_rhs(rest);
    if (!coefficient.is_one())
      value = simplify(make_mul({*value, canon_rat_expr(*canon_rat_div(Rational{1}, coefficient))}));
  }
  if (kind != FnKind::Tan)
    if (const auto value_literal = value->try_rational(); value_literal)
      if (const auto empty = proved_out_of_range(
              std::optional<Expression>{canon_rat_expr(*value_literal)}, difference,
              "solve/linear_family"))
        return empty;
  const auto linear = read_symbolic_add_linear(argument, unknown);
  if (!linear) return std::nullopt;
  const auto param = fresh_parameter_avoiding(unknown, *linear, extra_params);
  if (!param) return std::nullopt;   // binder capturado: ausencia honesta, jamais fabricar
  const Expression shift = kind == FnKind::Tan ? pi() * *param : number(2) * pi() * *param;
  std::vector<Expression> angles;
// REVIEW(defect)[likely]: value = +/-1 -> both Sin (and Cos below) angles coincide mod 2*pi, duplicating the family; expected unit-boundary collapse as in base_angles.
  if (kind == FnKind::Sin) {
    const Expression arc = arcsin(*value);
    angles = {arc + shift, pi() - arc + shift};
  } else if (kind == FnKind::Cos) {
    const Expression arc = arccos(*value);
    angles = {arc + shift, -arc + shift};
  } else {
    angles = {arctan(*value) + shift};
  }
  SolutionSet result;
  for (const Expression& angle : angles) {
    const Expression shifted = linear->offset.is_null() ? angle : angle - linear->offset;
    result.solutions.push_back({Replacement{unknown, shifted / linear->slope}});
  }
  result.conditions = zeros_conditions(*param, *linear);
  // Parametros inteiros externos (ex.: o k do alvo pi*k do peeling aninhado) tambem sao
  // obrigacoes da familia: publicar so o parametro da rede deixaria k livre de tipo.
  for (const Expression& extra : extra_params)
    if (!result.conditions.has_integer(extra)) result.conditions = result.conditions.with(integer(extra));
  result.status = value->try_rational().has_value() ? SolveStatus::Complete
                                                    : SolveStatus::BranchLimited;
  TRACE_STEP("solve/linear_family", difference, Expression(),
             result.status == SolveStatus::Complete ? k_complete_note : k_branch_note);
  return result;
}

// ==================== Trig aninhado de zeros: outer(fn(x)) = 0 ================================
// PROVA (dominios): outer(u)=0 com u=sin/cos(theta) — sin(u)=0 e tan(u)=0 dao u=pi*k
// (k inteiro); cos(u)=0 da u=pi/2+pi*k. Sob REAL, |u|<=1 (sin/cos acotados): pi*|k|>1 p/
// |k|>=1 e |pi/2+pi*k|>=pi/2>1 sempre, logo sin/tan aninhados reduzem ao unico ramo k=0,
// ou seja inner(theta)=0 (trig_zeros_folder, Complete provado), e cos aninhado nao tem
// solucao alguma (Complete+vazio provado). Sob COMPLEX (padrao do adaptador) sin/cos sao
// nao-acotados: os alvos pi*k e pi/2+pi*k ficam TODOS em jogo, e o peeling geral publica
// a familia de dois parametros via trig_linear_family_folder com BranchLimited (ramo do
// inverso nao provado — mesma regra DEC-S1=A de gated_rational_family). Nunca se reduz sob Complex
// usando a cota real: seria um Complete fabricado.
std::optional<SolutionSet> trig_nested_zero_folder(const Expression& difference,
                                                   const Expression& unknown,
                                                   SolveDomain domain) {
  for (const FnKind outer : {FnKind::Sin, FnKind::Cos, FnKind::Tan}) {
    const auto split = split_trig_difference(difference, outer, unknown, true);
    if (!split) continue;
    const std::vector<Expression>& rest = split->rest;
    const Expression& argument = split->argument;
    const Rational& coefficient = split->coefficient;
    const auto literal = literal_rhs(rest);
    const auto rhs = literal ? literal->try_rational() : std::nullopt;
    if (!rhs || !rhs->is_zero()) continue;   // escopo: so outer(...) = 0 (c!=0 fica fora)
    if (argument.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(argument) != 1)
      continue;
    const FnKind inner_kind = argument.fn_kind();
    if (inner_kind != FnKind::Sin && inner_kind != FnKind::Cos) continue;
    const Expression inner_argument = ast_arg_at(argument, 0);
    if (!mentions(inner_argument, unknown)) continue;
    const auto linear = read_symbolic_add_linear(inner_argument, unknown);
    if (!linear) continue;   // theta nao-linear: fora (Boundary SLD-07)
    if (domain == SolveDomain::Real) {
      if (outer == FnKind::Cos) {
        SolutionSet proved_empty;
        proved_empty.status = SolveStatus::Complete;   // prova de vaziez no cabecalho acima
        TRACE_STEP("solve/nested_zero_family", difference, Expression(),
                   "NESTED-REAL: cos(sin/cos(theta))=0 exige u=pi/2+pi*k com |u|>=pi/2>1, "
                   "incompativel com |sin/cos|<=1 => Complete+vazio provado");
        return proved_empty;
      }
      return trig_zeros_folder(make_fn(inner_kind, {inner_argument}), unknown, inner_kind);
    }
    const auto outer_param = fresh_parameter(unknown, *linear);
    if (!outer_param) continue;   // binder capturado: ausencia honesta
    const Expression target =
        outer == FnKind::Cos ? pi() / number(2) + pi() * *outer_param : pi() * *outer_param;
    return trig_linear_family_folder(make_fn(inner_kind, {inner_argument}) - target, unknown,
                                     inner_kind, {*outer_param});
  }
  return std::nullopt;
}

}  // namespace

// Boundary SLD-07 (ausência nomeada pinada em tests sld07_trig_composition_absence_pinned):
// argumento NÃO-linear (ex.: tan((x−a)²+b), mesmo com literais) permanece FORA das dobras —
// publicar geradores exige rede k-radicals com provas de ramo/polo (design B2, decisão de
// dono escalada). O NotSupported honesto que sobra é o desfecho CONTRATO desta unidade,
// nunca uma lacuna a fechar silenciosamente.
// [C-G03] Zeros com argumento potência par: sin/tan(x^n)=0 => x^n = k*pi;
// cos(x^n)=0 => x^n = pi/2 + k*pi, n par >= 2, sob dominio Real apenas.
// Geradores ±(alvo)^(1/n) com k inteiro >= 0 (k > -1). Sob Complex a raiz
// principal real não cobre as raízes complexas: ausência honesta.
std::optional<SolutionSet> trig_power_zero_folder(const Expression& difference,
                                                  const Expression& unknown, SolveDomain domain) {
  if (domain != SolveDomain::Real) return std::nullopt;
  for (const FnKind kind : {FnKind::Sin, FnKind::Tan, FnKind::Cos}) {
    const auto split = split_trig_difference(difference, kind, unknown, true);
    if (!split) continue;
    const std::vector<Expression>& rest = split->rest;
    const Expression& argument = split->argument;
    const Rational& coefficient = split->coefficient;
    if (!coefficient.is_one()) continue;
    const auto literal = literal_rhs(rest);
    if (!literal || !literal->try_rational().value().is_zero()) continue;
    if (argument.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(argument) != 2)
      continue;
    if (ast_arg_at(argument, 0) != unknown) continue;
    const auto exponent = ast_arg_at(argument, 1).try_rational();
    if (!exponent || exponent->denominator() != Integer{1} || exponent->numerator() < Integer{2} ||
        (exponent->numerator() % Integer{2}) != Integer{0})
      continue;
    const auto param = family_parameter(unknown, {});
    if (!param) continue;
    const Expression target =
        kind == FnKind::Cos ? pi() / number(2) + pi() * *param : pi() * *param;
    const Expression root = make_pow(target, rational(Integer{1}, exponent->numerator()));
    SolutionSet result;
    result.solutions.push_back({Replacement{unknown, root}});
    result.solutions.push_back({Replacement{unknown, make_mul({number(-1), root})}});
    result.conditions = Assumptions{}.with(integer(*param)).with(greater(*param, number(-1)));
    result.status = SolveStatus::Complete;
    TRACE_STEP("solve/power_zero_family", difference, Expression(),
               "C-G03: fn(x^n)=0 sob Real => ±(alvo)^(1/n), k inteiro >= 0");
    return result;
  }
  return std::nullopt;
}

std::optional<SolutionSet> trig_family_solution(const Expression& difference,
                                               const Expression& unknown, SolveDomain domain) {
  // Ordem canônica do despacho: dobras mono-termo (argumento NUA) primeiro — são o caso mais
  // específico — depois o argumento afim (que também casa a=1,b=0, mas sempre perde p/ o mono)
  // e por último as famílias de ZEROS simólico-lineares (sub-lote D: só atingidas quando o
  // afim concreto recusa, pois a/b simbólicos exigem nonzero publicado).
  if (const auto solved = trig_family_folder(difference, unknown, FnKind::Sin, false, family_stage(FnKind::Sin))) return solved;
  if (const auto solved = trig_family_folder(difference, unknown, FnKind::Cos, false, family_stage(FnKind::Cos))) return solved;
  if (const auto solved = trig_family_folder(difference, unknown, FnKind::Tan, false, family_stage(FnKind::Tan))) return solved;
  if (const auto solved = trig_family_folder(difference, unknown, FnKind::Sin, true, "solve/affine_family")) return solved;
  if (const auto solved = trig_family_folder(difference, unknown, FnKind::Cos, true, "solve/affine_family")) return solved;
  if (const auto solved = trig_family_folder(difference, unknown, FnKind::Tan, true, "solve/affine_family")) return solved;   // GAP-AB/SHC-054
  // Fold harmônico de ZEROS (DEC-47 GAP-AA-α): formas DISJUNTAS das dobras acima e das de zeros
  // abaixo — split_trig_difference exige UM único nó Fn por diferença, enquanto o par harmônico
  // exige DOIS kinds (sin E cos) sobre um argumento comum; a ordem é irrelevante matematicamente,
  // mantida após o afim por legibilidade (caso mais específico antes dos famílias simbólicos).
  if (const auto solved = trig_harmonic_zeros_folder(difference, unknown)) return solved;
  if (const auto solved = trig_power_zero_folder(difference, unknown, domain)) return solved;
  if (const auto solved = trig_zeros_folder(difference, unknown, FnKind::Sin)) return solved;
  if (const auto solved = trig_zeros_folder(difference, unknown, FnKind::Cos)) return solved;
  // Trig aninhado de zeros outer(sin/cos(theta))=0: peeling do ramo k=0 sob Real (cota
  // |sin/cos|<=1) ou peeling geral em dois parametros sob Complex (BranchLimited).
  return trig_nested_zero_folder(difference, unknown, domain);
}

}  // namespace solver_detail
}  // namespace symmath