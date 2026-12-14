// trig_solve.cpp — F2 sub-lote B (docs/solver_engine_prep_f2.md §3 linhas 1–4): família
// mono-termo sin(x)=c com parâmetro k∈ℤ sob domínio Real (gate feito no chamador). Zero
// double no caminho simbólico: todo decisore é aritmética Rational exata. Determinismo C1:
// gerador principal primeiro, depois o companheiro de período. Stack (diretriz size_ledger §8
// @7c424ce): única recursão é a travessia da AST (profundidade = profundidade da árvore, sem
// acumulação por nível do solver); o teto defensivo global CORE-DEPTH (eb3c0cc) já cobre.
#include "solver/trig_solve.hpp"

#include <vector>

#include "internal/poly_canon.hpp"   // canon_flatten — mesmo padrão do matcher DEC-04=B em solve.cpp
#include "internal/trace.hpp"
#include "symmath/algebra/simplify.hpp"   // dobra de sinal exata da forma simbólica de c
#include "symmath/core/constants.hpp"   // pi() — átomo opaco único (TRG-03 consome a mesma forma)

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

// Divide a diferença normalizada em {sin(x-NUA)} + termos restantes livres de x.
// False fora da dobra mono-termo (segundo sin, cos/tan, arg afim, termo com a incógnita):
// o chamador cai no fluxo DEC-04=B intacto (ausência honesta > palpite).
bool split_sin_difference(const Expression& difference, const Expression& unknown,
                          std::vector<Expression>& rest) {
  std::vector<Expression> terms;
  canon_flatten(difference, NodeType::Add, terms);
  bool sin_seen = false;
  for (const Expression& term : terms) {
    if (!sin_seen && term.type() == NodeType::Fn && term.fn_kind() == FnKind::Sin &&
        term.args().size() == 1 && term.args()[0] == unknown) {
      sin_seen = true;
      continue;
    }
    if (references_unknown(term, unknown)) return false;   // forma não-reconhecida
    rest.push_back(term);
  }
  return sin_seen;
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

// Geradores canônicos sobre o símbolo livre reservado k: arcsin(c)+2πk primeiro (determinismo
// C1: ramo principal de arcsin), π−arcsin(c)+2πk depois. Fábricas públicas somente.
std::vector<std::vector<Replacement>> family_replacements(const Expression& unknown,
                                                          const Expression& value,
                                                          Expression* period_symbol) {
  const Expression k = symbol("k");
  *period_symbol = k;
  const Expression arc = arcsin(value);
  const Expression shift = number(2) * pi() * k;
  return {{Replacement{unknown, arc + shift}}, {Replacement{unknown, pi() - arc + shift}}};
}

// Famílias PUBLICADAS (Complete quando |c|∈[−1,1] racional; BranchLimited senão): geradores +
// condition integer(k). Sem hipótese de intervalo envolvida na dobra mono-termo.
SolutionSet published_family(const Expression& difference, const Expression& value,
                             const Expression& unknown) {
  (void)difference;   // só o canal de tracing consome (evapora quando SYMMATH_TRACE está off)
  Expression k;
  SolutionSet result;
  result.solutions = family_replacements(unknown, value, &k);
  result.conditions = Assumptions{}.with(integer(k));
  result.status = value.type() == NodeType::Rational ? SolveStatus::Complete
                                                     : SolveStatus::BranchLimited;
  TRACE_STEP("solve/sin_family", difference, Expression(),
             result.status == SolveStatus::Complete
                 ? "F2-B: sin(x)=c racional |c|<=1 => Complete {arcsin(c)+2pi k, pi-arcsin(c)+"
                   "2pi k} + integer(k)"
                 : "F2-B: c sem bound de |c| => familia publicada mas BranchLimited (decisao "
                   "dura DEC-S1=A: nunca Complete sem prova de completude)");
  return result;
}

}  // namespace

std::optional<SolutionSet> sin_family_solution(const Expression& difference,
                                               const Expression& unknown) {
  std::vector<Expression> rest;
  if (!split_sin_difference(difference, unknown, rest)) return std::nullopt;
  const auto literal = literal_rhs(rest);   // c racional CANÔNICO quando todos os restantes são Q
  if (literal && !rational_within_unit(*literal)) {
    SolutionSet proved_empty;   // |c|>1 É PROVA em Q exato: Complete+vazio => proven_empty()==true
    proved_empty.status = SolveStatus::Complete;   // default do struct é Unknown: declarar a prova
    TRACE_STEP("solve/sin_family", difference, Expression(),
               "F2-B: |c|>1 refutado estruturalmente sob Real => Complete+empty legitimo");
    return proved_empty;
  }
  return published_family(difference, literal ? *literal : symbolic_rhs(rest), unknown);
}

}  // namespace solver_detail
}  // namespace symmath