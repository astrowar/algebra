// trig_solve.cpp — F2 sub-lotes B+C (docs/solver_engine_prep_f2.md §3 linhas 1–7): famílias
// trig n∈ℤ sob domínio Real (gate feito no chamador): mono-termo sin/cos/tan(x)=c e argumento
// afim sin/cos(a·x+b)=c com a,b concretos. Zero double no caminho simbólico: todo decisore é
// aritmética Rational exata via canon_rat_*. Determinismo C1: gerador principal primeiro
// (ramo principal do inverso), companheiro/de-escala depois; ordem canônica fixada nos pin de
// forma dos testes. Stack (diretriz size_ledger §8 @7c424ce, citada conforme prep F2 §4): a
// única recursão é a travessia da AST e a leitura do argumento afim (profundidade = árvore, sem
// acumulação por nível do solver); nenhuma função recursora além disso — o teto defensivo
// global CORE-DEPTH (eb3c0cc) já cobre as famílias trig.
#include "solver/trig_solve.hpp"

#include <vector>

#include "internal/poly_canon.hpp"   // canon_flatten/canon_rat_* — mesma base do matcher DEC-04=B
#include "internal/trace.hpp"
#include "symmath/algebra/simplify.hpp"   // dobra de sinal exata da forma simbólica de c
#include "symmath/core/constants.hpp"     // pi() opaco + is_constant_named (folhas permitidas em b)

namespace symmath {
namespace solver_detail {
namespace {

// Travessia rasa da AST (size_ledger §8 @7c424ce): sem pilha acumulada por frames de solve.
bool references_unknown(const Expression& node, const Expression& unknown) {
  if (node == unknown) return true;
  for (const Expression& child : node.args())
    if (references_unknown(child, unknown)) return true;
  return false;
}

// Divide a diferença normalizada em f(arg) + termos restantes livres de x. linear_argument
// falso exige arg == INCÓGNITA NUA (dobra mono-termo do sub-lote B); verdadeiro registra o
// argumento para o leitor afim do sub-lote C. False fora da dobra: o chamador cai no fluxo
// DEC-04=B intacto (ausência honesta > palpite).
bool split_trig_difference(const Expression& difference, FnKind kind,
                           const Expression& unknown, bool linear_argument,
                           std::vector<Expression>& rest, Expression& argument) {
  std::vector<Expression> terms;
  canon_flatten(difference, NodeType::Add, terms);
  bool fn_seen = false;
  for (const Expression& term : terms) {
    const bool shape = term.type() == NodeType::Fn && term.fn_kind() == kind &&
                       term.args().size() == 1;
    if (!fn_seen && shape && (linear_argument || term.args()[0] == unknown)) {
      fn_seen = true;
      argument = term.args()[0];
      continue;
    }
    if (references_unknown(term, unknown)) return false;   // forma não-reconhecida
    rest.push_back(term);
  }
  return fn_seen;
}

// |c| ≤ 1 como PROVA estrutural: só nó Rational concreto decide (Q exato, sem double).
// Numeric-opaco/símbolo devolvem false ⇒ tratamos como c sem bound (BranchLimited populado).
bool rational_within_unit(const Expression& value) {
  const auto fraction = value.try_rational();
  if (!fraction) return false;
  return *fraction <= Rational{1} && Rational{-1} <= *fraction;
}

// Leitura de um termo como Rational exato: literal direto OU produto puramente racional
// (o canônico emite −literals como mul(-1, q) sem dobrar o sinal no nó — CONS-01/poly_canon
// dobra só em coeficientes polinomiais; aqui acumulamos via canon_rat_mul).
std::optional<Rational> rational_of_term(const Expression& term) {
  if (term.try_rational()) return *term.try_rational();
  if (term.type() != NodeType::Mul) return std::nullopt;
  Rational factor{1};
  bool any_child = false;
  for (const Expression& child : term.args()) {
    const auto piece = child.try_rational();
    if (!piece) return std::nullopt;
    factor = canon_rat_mul(factor, *piece);
    any_child = true;
  }
  if (!any_child) return std::nullopt;
  return factor;
}

// c = -(soma dos termos restantes). O ADD canônico NÃO colapsa aritmética de constantes, por
// isso acumulamos em Q exato via canon_rat_* quando TODOS os restantes são racionais;
// senão nullopt e o chamador publica a forma simbólica (BranchLimited — decisão dura).
std::optional<Expression> literal_rhs(const std::vector<Expression>& rest) {
  Rational total{0};
  for (const Expression& term : rest) {
    const auto fraction = rational_of_term(term);
    if (!fraction) return std::nullopt;
    total = canon_rat_add(total, *fraction);
  }
  return canon_rat_expr(canon_rat_neg(total));
}

// Soma simbólica dos restantes com sinal trocado (c = −Σ): o ADD canônico não dobra sinais
// (CONS-01), então a troca de sinal passa pela camada pública simplify() — aritmética exata,
// determinística. Caso não-racional ⇒ BranchLimited populado na sequência.
Expression symbolic_rhs(const std::vector<Expression>& rest) {
  Expression total;
  for (const Expression& term : rest) total = total.is_null() ? term : total + term;
  return simplify(total.is_null() ? number(0) : number(0) - total);
}

// Porteiro DEC-S1=A compartilhado pelas dobras B+C: c RACIONAL concreto ⇒ Complete (a prova
// de completude é a publicação dos geradores ±/período sob bound provado em Q exato); caso
// contrário BranchLimited POPULADO + condition integer(k). Sem enum novo: o status carrega a
// informação (prep F2 §3, condição dura do usuário).
SolutionSet gated_family(const Expression& difference, const Expression& value,
                         std::vector<std::vector<Replacement>> generators, const char* stage,
                         const char* complete_note, const char* branch_note) {
  // Os parâmetros diagnósticos só o canal de tracing consome (evapora quando SYMMATH_TRACE off).
  (void)difference; (void)stage; (void)complete_note; (void)branch_note;
  SolutionSet result;
  result.solutions = std::move(generators);
  result.conditions = Assumptions{}.with(integer(symbol("k")));
  result.status = value.type() == NodeType::Rational ? SolveStatus::Complete
                                                     : SolveStatus::BranchLimited;
  TRACE_STEP(stage, difference, Expression(),
             result.status == SolveStatus::Complete ? complete_note : branch_note);
  return result;
}

// |c|>1 como PROVA em Q exato nas dobras ACOTADAS (sin/cos: range [−1,1]). tan NÃO passa por
// aqui: é sobrejetiva em ℝ, logo todo c racional tem solução arctan(c)+πk (sem caso vazio).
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

// Folhas admitidas no termo constante b do argumento afim: Racionais e π (Constant "pi").
// Potências CONCRETAS valem também: o canônico emite divisão como pow(q,-1) (CONS-01),
// ex.: −π/3 = mul(-1, mul(pi, pow(3,-1))). Símbolos/Numeric/etc ⇒ recusa: DEC-09=A exige
// hipótese EXPLÍCITA para coeficientes/divisores simbólicos — afim-símbólico fica pro
// sub-lote D (ausência honesta).
bool constant_leaf_allowed(const Expression& node) {
  if (node.type() == NodeType::Rational || is_constant_named(node, "pi")) return true;
  if (node.type() == NodeType::Pow && node.args().size() == 2 &&
      (node.args()[0].type() == NodeType::Rational || is_constant_named(node.args()[0], "pi")))
    return true;   // pow(concreto, expoente): valor fixo, sem símbolo na base
  if (node.type() == NodeType::Add || node.type() == NodeType::Mul)
    for (const Expression& child : node.args())
      if (!constant_leaf_allowed(child)) return false;
  if (node.type() == NodeType::Add || node.type() == NodeType::Mul) return true;
  return false;   // símbolos/Numeric/etc: fora da dobra concreta (sub-lote D)
}

// Lê um termo linear q·x (q∈Q): átomo nu ou Mul com UM filho == incógnita e demais racionais.
// Expoente fraco ou coeficiente fora de Q ⇒ nullopt (DEC-09=A: nonzero(a) simbólico é hipótese
// explícita do sub-lote D, nunca inferida ad-hoc).
std::optional<Rational> linear_coefficient(const Expression& term, const Expression& unknown) {
  if (term == unknown) return Rational{1};
  if (term.type() != NodeType::Mul) return std::nullopt;
  Rational factor{1};
  bool atom_seen = false;
  for (const Expression& child : term.args()) {
    if (child == unknown) { atom_seen = true; continue; }
    const auto fraction = child.try_rational();
    if (!fraction) return std::nullopt;
    factor = canon_rat_mul(factor, *fraction);
  }
  return atom_seen ? std::optional<Rational>(factor) : std::nullopt;
}

struct AffineArgument { Rational coefficient; Expression offset; };

// Argumento afim a·x+b: a acumulado em Q exato via canon_rat_add (≠0 exigido estruturalmente)
// e b somado na ordem canônica de canon_flatten (determinismo C1). Símbolo em a ou b ⇒ nullopt.
std::optional<AffineArgument> read_affine(const Expression& argument,
                                          const Expression& unknown) {
  std::vector<Expression> parts;
  canon_flatten(argument, NodeType::Add, parts);
  AffineArgument affine{};
  bool slope_seen = false;
  for (const Expression& part : parts) {
    if (!references_unknown(part, unknown)) {
      if (!constant_leaf_allowed(part)) return std::nullopt;   // b símbolo: sub-lote D
      affine.offset = affine.offset.is_null() ? part : affine.offset + part;
      continue;
    }
    const auto slope = linear_coefficient(part, unknown);
    if (!slope) return std::nullopt;   // a símbolo/expoente: sub-lote D
    affine.coefficient = slope_seen ? canon_rat_add(affine.coefficient, *slope) : *slope;
    slope_seen = true;
  }
  if (!slope_seen || affine.coefficient.is_zero()) return std::nullopt;
  return affine;
}

// Ângulos-base por família (determinismo C1 declarado): sin → arcsin(c) primeiro e
// π−arcsin(c) depois (par simétrico do sub-lote B); cos → arccos(c) e −arccos(c), união
// equivalente ao par único com shift 2π; tan → gerador ÚNICO arctan(c) com período π
// (pegadinha pinada: NUNCA confundir com 2π). Polos implícitos de tan (prep §3 linha 6):
// arctan(c)∈(−π/2,π/2) aberto jamais toca polo π/2+πm e transladar por π preserva a
// distância ≢ π/2 (mod π) — a exclusão vem de graça, sem condition nonzero(cos) extra.
std::vector<Expression> base_angles(FnKind kind, const Expression& value,
                                    const Expression& shift) {
  if (kind == FnKind::Sin) {
    const Expression arc = arcsin(value);
    return {arc + shift, pi() - arc + shift};
  }
  if (kind == FnKind::Cos) {
    const Expression arc = arccos(value);
    return {arc + shift, -arc + shift};
  }
  return {arctan(value) + shift};
}

std::vector<std::vector<Replacement>> replacements_for(const Expression& unknown, FnKind kind,
                                                       const Expression& value,
                                                       const Expression& shift) {
  std::vector<std::vector<Replacement>> generators;
  for (const Expression& angle : base_angles(kind, value, shift))
    generators.push_back({Replacement{unknown, angle}});
  return generators;
}

constexpr const char* k_complete_note =
    "F2-B/C: c racional concreto dentro do range da familia => Complete com geradores "
    "publicados + integer(k)";
constexpr const char* k_branch_note =
    "F2-B/C: c sem prova de range (simbolo/numeric-opaco) => familia publicada mas "
    "BranchLimited (decisao dura DEC-S1=A: nunca Complete sem prova de completude)";

const char* family_stage(FnKind kind) {
  switch (kind) {
    case FnKind::Sin: return "solve/sin_family";
    case FnKind::Cos: return "solve/cos_family";
    default: return "solve/tan_family";
  }
}

// Dobra MONO-TERMO (sub-lotes B/C): argumento = incógnita NUA; período 2π em sin/cos e π em
// tan (período pinado — pegadinha da tabela prep §3 linha 6).
std::optional<SolutionSet> trig_mono_folder(const Expression& difference,
                                            const Expression& unknown, FnKind kind) {
  std::vector<Expression> rest;
  Expression argument;
  if (!split_trig_difference(difference, kind, unknown, false, rest, argument))
    return std::nullopt;
  const auto literal = literal_rhs(rest);
  if (kind != FnKind::Tan)   // tan é sobrejetiva em ℝ: não há caso |c|>1
    if (const auto empty = proved_out_of_range(literal, difference, family_stage(kind)))
      return empty;
  const Expression value = literal ? *literal : symbolic_rhs(rest);
  const Expression shift = kind == FnKind::Tan ? pi() * symbol("k") : number(2) * pi() * symbol("k");
  return gated_family(difference, value,
                      replacements_for(unknown, kind, value, shift), family_stage(kind),
                      k_complete_note, k_branch_note);
}

// Dobra ARGUMENTO AFIM (sub-lote C, prep §3 linha 7): sin/cos(a·x+b)=c com a∈Q\{0} e b
// concreto. Escala de período publicada pelo denominador em Q exato: x=(ângulo−b)/a, com
// 1/a via canon_rat_div/canon_rat_expr (ex.: sin(2x−π/3)=0 ⇒ rede π/6+πk/2).
std::optional<SolutionSet> trig_affine_folder(const Expression& difference,
                                              const Expression& unknown, FnKind kind) {
  std::vector<Expression> rest;
  Expression argument;
  if (!split_trig_difference(difference, kind, unknown, true, rest, argument))
    return std::nullopt;
  const auto affine = read_affine(argument, unknown);   // a/b símbolo ⇒ sub-lote D
  if (!affine) return std::nullopt;
  const auto inverse = canon_rat_div(Rational{1}, affine->coefficient);   // a≠0 estrutural
  if (!inverse) return std::nullopt;
  const auto literal = literal_rhs(rest);
  if (const auto empty = proved_out_of_range(literal, difference, "solve/affine_family"))
    return empty;
  const Expression value = literal ? *literal : symbolic_rhs(rest);
  const Expression scale = canon_rat_expr(*inverse);
  std::vector<std::vector<Replacement>> generators;
  for (const Expression& angle : base_angles(kind, value, number(2) * pi() * symbol("k"))) {
    // b ausente (offset nulo) NÃO entra na construção — push_operand rejeita operando nulo
    // (regra da casa); sem b o ramo é apenas a escala do ângulo-base.
    const Expression shifted = affine->offset.is_null() ? angle : angle - affine->offset;
    generators.push_back({Replacement{unknown, shifted * scale}});
  }
  return gated_family(difference, value, std::move(generators), "solve/affine_family",
                      k_complete_note, k_branch_note);
}

}  // namespace

std::optional<SolutionSet> trig_family_solution(const Expression& difference,
                                               const Expression& unknown) {
  // Ordem canônica do despacho: dobras mono-termo (argumento NUA) primeiro — são o caso mais
  // específico — depois o argumento afim (que também casa a=1,b=0, mas sempre perde p/ o mono).
  if (const auto solved = trig_mono_folder(difference, unknown, FnKind::Sin)) return solved;
  if (const auto solved = trig_mono_folder(difference, unknown, FnKind::Cos)) return solved;
  if (const auto solved = trig_mono_folder(difference, unknown, FnKind::Tan)) return solved;
  if (const auto solved = trig_affine_folder(difference, unknown, FnKind::Sin)) return solved;
  return trig_affine_folder(difference, unknown, FnKind::Cos);
}

}  // namespace solver_detail
}  // namespace symmath