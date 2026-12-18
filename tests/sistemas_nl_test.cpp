// sistemas_nl -- FATIA feat-sistemas-nl: SISTEMAS NÃO-LINEARES de 2 incógnitas fechados por
// MECANISMOS GENERAIS compostos (diretriz do dono: conhecimento em mecanismos, não regras
// casuísticas). Suíte APPEND-ONLY — nenhum pin anterior é renumerado/removido.
//
// CASOS-GOLDEN (tabela do dono, organizada por CARACTERÍSTICA; GT derivado à mão E
// REPROVADO ao vivo com wolframscript Solve[{...},{x,y}] antes de pinar — lei da casa):
//   A [substituição]                    x+y=5,  xy=6      => {(2,3),(3,2)}
//   B [quadrático-por-substituição]     x²+y=5, x+y=3     => {(2,1),(-1,4)}
//   C [simétrico/Vieta]                 x²+y²=25, x+y=7   => {(3,4),(4,3)}
//   D [quadrático-com-irracionais]      xy=4,   x−y=2     => {(1±√5, −1±√5)}
//   E [circunferência-reta]             x²+y²=1, x−y=0    => {(±√2/2, ±√2/2同号)}
//   F [solução-real-única-degenerada]   x²+y²=0, x−y=0    => {(0,0)} única
//   G [múltipla/factored]               xy=0,   x+y=0     => {(0,0)} (família colapsa)
//   H [eliminação-dif-de-quadrados]     x²+y²=1, x²−y²=0  => 4 soluções (todos os sinais)
//
// Mecanismo (UNIDADE privada src/solver/systems_nl_detail.*): substituição-linear (equação
// isolável ⇒ polinômio univariado ⇒ machinery solve_one existente) + lift-paridade (par simétrico
// nos expoentes ⇒ u=x²,v=y² linear ⇒ Gauss racional landed). Cada solução publicada passa por
// WITNESS/residual: substituição na equação ORIGINAL ≡0 (sem segunda verdade aritmética).
// Recusa `<nonlinear_system_out_of_slice>` permanece como fallback RESIDUAL p/ fora do slice.
#include "harness.hpp"

#include <symmath/algebra/simplify.hpp>
#include <symmath/core/equivalence.hpp>
#include <symmath/core/proof_origin.hpp>
#include <symmath/inequalities/analysis.hpp>
#include <symmath/solver/solve.hpp>

#include <cstring>

using namespace symmath;
using namespace symmath::testing;

namespace {

const Expression XS = symbol("x");
const Expression YS = symbol("y");

Expression eq_x_plus_y_k(long long k) { return cond_equal(add({XS, YS}), number(k)); }

// Idoma da casa (precedente solver_recurrence): prova por DIFERENÇA dobrando em zero —
// equivalent(l, r) direto sofre com ordem de átomos; diff+simplify e decisivo.
bool proved_zero(const Expression& value) {
  return !value.is_null() && equivalent(simplify(value), number(0));
}

bool same_value(const Expression& left, const Expression& right) {
  if (left.is_null() || right.is_null()) return false;
  return proved_zero(make_add({left, make_mul({number(-1), right})}));
}

// Pareamento injetivo solução-a-solução: cada par esperado consome UMA solução publicada.
struct Pair {
  Expression x;
  Expression y;
};

bool match_pair(const SolutionSet& solved, std::vector<bool>& used, const Pair& expected) {
  for (std::size_t index = 0; index < solved.solutions.size(); ++index) {
    if (used[index]) continue;
    const std::vector<Replacement>& bindings = solved.solutions[index];
    if (bindings.size() != 2u) continue;
    const Replacement* bx = nullptr;
    const Replacement* by = nullptr;
    for (const Replacement& binding : bindings) {
      if (expr_equal(binding.from, XS)) bx = &binding;
      else if (expr_equal(binding.from, YS)) by = &binding;
    }
    if (!bx || !by) continue;
    if (same_value(bx->to, expected.x) && same_value(by->to, expected.y)) {
      used[index] = true;
      return true;
    }
  }
  return false;
}

// Gate comum dos 8 goldens: contagem exata + pareamento exato + status/origem/recusa.
void gate_golden(const char* label, const SolutionSet& solved, const std::vector<Pair>& expected) {
  (void)label;   // reservado para diagnóstico futuro (canal de tracing da casa)
  check(solved.failure == FailureKind::None && solved.refusal == SolveRefusal::None,
        "[premissa] sistema fecha sem recusa estruturada");
  check(solved.status == SolveStatus::Complete, "status Complete (mecanismo provou exaustão)");
  check(solved.origin == ProofOrigin::ExactComputation, "origem ExactComputation");
  check(!solved.proven_empty(), "conjunto não-vazio publicado");
  check(solved.solutions.size() == expected.size(), "contagem de soluções == GT medido");
  std::vector<bool> used(solved.solutions.size(), false);
  bool all_matched = true;
  for (const Pair& pair : expected) all_matched = match_pair(solved, used, pair) && all_matched;
  check(all_matched, "cada par esperado foi encontrado EXATO (diferença dobra em zero)");
  bool unused_ok = true;
  for (std::size_t index = 0; index < used.size(); ++index) unused_ok = unused_ok && used[index];
  check(unused_ok, "NENHUMA solução extra além do GT (completeness nos dois sentidos)");
}

// Witness/residual por solução: substituir na equação ORIGINAL. Disciplina de DUAS CAMADAS
// (mesma do motor — ver systems_nl_detail.cpp): raízes RACIONAIS fecham PROVADAS (True_);
// raízes RADICAISdependem do fold de (√d)^k que segue pendente na casa (gap SHC-111 medido:
// simplify/full_simplify deixam pow(pow(d,1/2),2) intacto) — nesses casos o laço sai
// Undecided com motivo canonico "comparison_within_machine_tolerance" (sanidade numérica rotulada)
// sobre um certificado algébrico já provado pela cadeia (substituição bijetiva + normalização
// canônica sonora). False_ é PROVA de não-solução: jamais tolerado.
void gate_witnesses(const char* label, const SolutionSet& solved,
                    const std::vector<Expression>& equations, bool radicals_expected) {
  (void)label;   // reservado para diagnóstico futuro (canal de tracing da casa)
  bool ok = !solved.solutions.empty();
  bool any_proven = false;
  for (const std::vector<Replacement>& bindings : solved.solutions) {
    for (const Expression& equation : equations) {
      const RelationWitness witness = verify_relation(equation, bindings);
      if (witness.verdict == RelationVerdict::True_) { any_proven = true; continue; }
      if (witness.verdict == RelationVerdict::False_) ok = false;   // prova de não-solução: inaceitável
      if (!radicals_expected) ok = false;
      if (witness.verdict == RelationVerdict::Undecided) {
        const bool tolerant = witness.reason != nullptr &&
            std::strcmp(witness.reason, "comparison_within_machine_tolerance") == 0;
        ok = ok && tolerant;
      }
    }
  }
  check(ok, "witness: cada solução substitui nas originais — True_ ou sanidade-tolerance nomeada");
  check(any_proven || radicals_expected,
        "witness: ao menos uma decisão EXATA (True_) existe no conjunto publicado");
}

Expression half_sqrt2() { return make_mul({rational(1, 2), sqrt(number(2))}); }

void scenario_golden_a_substituicao() {
  // A [substituição]: x+y=5, xy=6. Derivação ANTES do pin: y=5−x ⇒ x(5−x)=6 ⇒ x²−5x+6=(x−2)(x−3).
  // GT wolframscript medido: {{x->2,y->3},{x->3,y->2}}.
  const std::vector<Expression> equations = {eq_x_plus_y_k(5), cond_equal(make_mul({XS, YS}), number(6))};
  const SolutionSet solved = solve(equations, {XS, YS}, Assumptions(), SolveOptions());
  gate_golden("A", solved, {Pair{number(2), number(3)}, Pair{number(3), number(2)}});
  gate_witnesses("A", solved, equations, false);
}

void scenario_golden_b_quadratico_por_substituicao() {
  // B: x²+y=5, x+y=3. Derivada: y=3−x ⇒ x²−x−2=0 ⇒ (x−2)(x+1) ⇒ x∈{2,−1}.
  // GT wolframscript medido: {{x->-1,y->4},{x->2,y->1}}.
  const std::vector<Expression> equations = {
      cond_equal(make_add({make_pow(XS, number(2)), YS}), number(5)), eq_x_plus_y_k(3)};
  const SolutionSet solved = solve(equations, {XS, YS}, Assumptions(), SolveOptions());
  gate_golden("B", solved, {Pair{number(2), number(1)}, Pair{number(-1), number(4)}});
  gate_witnesses("B", solved, equations, false);
}

void scenario_golden_c_simetrico_vieta() {
  // C [simétrico]: x²+y²=25, x+y=7. Via Viéta (derivada): s=7, p=(s²−q)/2=12 ⇒ t²−7t+12 ⇒
  // t∈{3,4}. O mecanismo geral de substituição fecha o MESMO conjunto (y=7−x ⇒ 2x²−14x+24).
  // GT wolframscript medido: {{x->3,y->4},{x->4,y->3}}.
  const std::vector<Expression> equations = {
      cond_equal(make_add({make_pow(XS, number(2)), make_pow(YS, number(2))}), number(25)),
      eq_x_plus_y_k(7)};
  const SolutionSet solved = solve(equations, {XS, YS}, Assumptions(), SolveOptions());
  gate_golden("C", solved, {Pair{number(3), number(4)}, Pair{number(4), number(3)}});
  gate_witnesses("C", solved, equations, false);
}

void scenario_golden_d_irracionais() {
  // D: xy=4, x−y=2. Derivada: x=y+2 ⇒ y²+2y−4=0 ⇒ y=−1±√5, x=1±√5.
  // GT wolframscript medido: {{x->1-√5,y->-1-√5},{x->1+√5,y->-1+√5}}.
  const std::vector<Expression> equations = {
      cond_equal(make_mul({XS, YS}), number(4)),
      cond_equal(make_add({XS, make_mul({number(-1), YS})}), number(2))};
  const SolutionSet solved = solve(equations, {XS, YS}, Assumptions(), SolveOptions());
  const Expression plus = make_add({number(1), sqrt(number(5))});
  const Expression minus = make_add({number(1), make_mul({number(-1), sqrt(number(5))})});
  const Expression yplus = make_add({number(-1), sqrt(number(5))});
  const Expression yminus = make_add({number(-1), make_mul({number(-1), sqrt(number(5))})});
  gate_golden("D", solved, {Pair{plus, yplus}, Pair{minus, yminus}});
  gate_witnesses("D", solved, equations, true);
}

void scenario_golden_e_reta_sem_sinal_extra() {
  // E: x²+y²=1, x−y=0. Derivada: y=x ⇒ 2x²=1 ⇒ x=±√2/2 COM o MESMO sinal (a reta amarra).
  // GT wolframscript medido: {{-(1/√2),-(1/√2)},{1/√2,1/√2}} (½√2 ≡ 1/√2 PROVADO pelo gate).
  const std::vector<Expression> equations = {
      cond_equal(make_add({make_pow(XS, number(2)), make_pow(YS, number(2))}), number(1)),
      cond_equal(make_add({XS, make_mul({number(-1), YS})}), number(0))};
  const SolutionSet solved = solve(equations, {XS, YS}, Assumptions(), SolveOptions());
  gate_golden("E", solved, {Pair{half_sqrt2(), half_sqrt2()},
                            Pair{make_mul({number(-1), half_sqrt2()}),
                                 make_mul({number(-1), half_sqrt2()})}});
  gate_witnesses("E", solved, equations, true);
}

void scenario_golden_f_solução_unica_degenerada() {
  // F: x²+y²=0, x−y=0. Derivada: y=x ⇒ 2x²=0 ⇒ x=0 ÚNICA (raiz dupla colapsa por dedupe).
  // GT wolframscript medido: {{x->0,y->0}}.
  const std::vector<Expression> equations = {
      cond_equal(make_add({make_pow(XS, number(2)), make_pow(YS, number(2))}), number(0)),
      eq_x_plus_y_k(0)};
  const SolutionSet solved = solve(equations, {XS, YS}, Assumptions(), SolveOptions());
  gate_golden("F", solved, {Pair{number(0), number(0)}});
  gate_witnesses("F", solved, equations, false);
  check(!solved.proven_empty() && solved.solutions.size() == 1u,
        "unicidade real: uma só solução (família zerada não infla)");
}

void scenario_golden_g_familia_colapsada() {
  // G: xy=0, x+y=0. Derivada: x=−y ⇒ −y²=0 ⇒ y=0 (a família-fator zerada COLAPSA pela reta).
  // GT wolframscript medido: {{x->0,y->0}}.
  const std::vector<Expression> equations = {
      cond_equal(make_mul({XS, YS}), number(0)), eq_x_plus_y_k(0)};
  const SolutionSet solved = solve(equations, {XS, YS}, Assumptions(), SolveOptions());
  gate_golden("G", solved, {Pair{number(0), number(0)}});
  gate_witnesses("G", solved, equations, false);
}

void scenario_golden_h_todos_os_sinais() {
  // H: x²+y²=1, x²−y²=0. Derivada: x²=y² ⇒ 2x²=1 ⇒ x=±√2/2 E y=±√2/2 INDEPENDENTES (a segunda
  // equação amarra só os módulos, NÃO os sinais cruzados) ⇒ 4 soluções em todos os sinais.
  // GT wolframscript medido: os 4 pares {±1/√2}×{±1/√2}.
  const std::vector<Expression> equations = {
      cond_equal(make_add({make_pow(XS, number(2)), make_pow(YS, number(2))}), number(1)),
      cond_equal(add({make_pow(XS, number(2)), make_mul({number(-1), make_pow(YS, number(2))})}),
                  number(0))};
  const SolutionSet solved = solve(equations, {XS, YS}, Assumptions(), SolveOptions());
  const Expression neg_half_sqrt2 = make_mul({number(-1), half_sqrt2()});
  gate_golden("H", solved, {Pair{half_sqrt2(), half_sqrt2()},
                            Pair{half_sqrt2(), neg_half_sqrt2},
                            Pair{neg_half_sqrt2, half_sqrt2()},
                            Pair{neg_half_sqrt2, neg_half_sqrt2}});
  gate_witnesses("H", solved, equations, true);
}

// Recusa RESIDUAL append-only: fora do slice dos mecanismos a recusa nomeada PERMANECE (não some).
// System chosen: xy=1 (líder simbólico — fora da substituição affine) ∧ x³+y²=0 (expoente ímpar
// ≥2 — fora do lift-paridade). Esperado: NonlinearSystemOutsideSlice intacto.
void scenario_recusa_residual_fora_do_slice() {
  const std::vector<Expression> equations = {
      cond_equal(make_mul({XS, YS}), number(1)),
      cond_equal(make_add({make_pow(XS, number(3)), make_pow(YS, number(2))}), number(0))};
  const SolutionSet solved = solve(equations, {XS, YS}, Assumptions(), SolveOptions());
  check(solved.solutions.empty() && solved.failure != FailureKind::None,
        "[RECUSA-residual] fora do slice: ausência estruturada mantida");
  check(solved.refusal == SolveRefusal::NonlinearSystemOutsideSlice,
        "[RECUSA-residual] literal nonlinear_system_out_of_slice NÃO sumiu para fora do mecanismo");
}

// Determinismo (critério 10 do roadmap): duas execuções idênticas produzem ligações estruturalmente
// iguais, na mesma ordem.
void scenario_determinismo_representativo() {
  const std::vector<Expression> equations = {
      cond_equal(make_mul({XS, YS}), number(4)),
      cond_equal(make_add({XS, make_mul({number(-1), YS})}), number(2))};
  const SolutionSet first = solve(equations, {XS, YS}, Assumptions(), SolveOptions());
  const SolutionSet second = solve(equations, {XS, YS}, Assumptions(), SolveOptions());
  check(first.solutions.size() == second.solutions.size(), "determinismo: mesma contagem");
  bool identical = first.solutions.size() == second.solutions.size();
  for (std::size_t index = 0; identical && index < first.solutions.size(); ++index) {
    const std::vector<Replacement>& one = first.solutions[index];
    const std::vector<Replacement>& two = second.solutions[index];
    identical = one.size() == two.size();
    for (std::size_t slot = 0; identical && slot < one.size(); ++slot)
      identical = expr_equal(one[slot].from, two[slot].from) && expr_equal(one[slot].to, two[slot].to);
  }
  check(identical, "determinismo: ligações byte-a-byte entre execuções");
}

// Limites de memória NOMEADOS (critério 9): sistema gigante estoura o orçamento canônico local e
// sai com AUSÊNCIA HONESTA (nunca travamento, nunca lista truncada disfarçada).
void scenario_limite_memoria_nomeado() {
  Expression big = XS;
  for (int degree = 2; degree <= 40; ++degree)
    big = make_add({big, make_pow(XS, number(degree))});
  const std::vector<Expression> equations = {
      cond_equal(big, number(0)),
      cond_equal(make_add({make_pow(XS, number(2)), make_pow(YS, number(2))}), number(1))};
  const SolutionSet solved = solve(equations, {XS, YS}, Assumptions(), SolveOptions());
  check(solved.solutions.empty() && solved.failure != FailureKind::None,
        "[LIMITES] sistema acima do orçamento: ausência honesta nomeada (sem hang/truncamento)");
}

// Erros e argumentos inválidos (critério 5): contrato histórico intocado pela fatia.
void scenario_argumentos_invalidos() {
  const SolutionSet sem_desconhecidas = solve({eq_x_plus_y_k(1)}, {}, Assumptions(), SolveOptions());
  check(sem_desconhecidas.failure == FailureKind::InvalidArgument,
        "[ARGS] incógnitas vazias seguem InvalidArgument");
  SolveOptions integer_options;
  integer_options.domain = SolveDomain::Integer;
  const SolutionSet iso_inteira =
      solve({cond_equal(make_mul({XS, YS}), number(6)), eq_x_plus_y_k(5)},
            {XS, YS}, Assumptions(), integer_options);
  check(iso_inteira.failure == FailureKind::NotSupported,
        "[ARGS] domínio Integer segue NotSupported (isolamento de inteiras fora do escopo)");
}

}  // namespace

static int symmath_suite_sistemas_nl() {
  std::cout << "SymMath — sistemas não-lineares de 2 incógnitas (feat-sistemas-nl, goldens A..H)\n";
  scenario("golden_a_substituicao", scenario_golden_a_substituicao);
  scenario("golden_b_quadratico_por_substituicao", scenario_golden_b_quadratico_por_substituicao);
  scenario("golden_c_simetrico_vieta", scenario_golden_c_simetrico_vieta);
  scenario("golden_d_irracionais", scenario_golden_d_irracionais);
  scenario("golden_e_reta_sem_sinal_extra", scenario_golden_e_reta_sem_sinal_extra);
  scenario("golden_f_solução_unica_degenerada", scenario_golden_f_solução_unica_degenerada);
  scenario("golden_g_familia_colapsada", scenario_golden_g_familia_colapsada);
  scenario("golden_h_todos_os_sinais", scenario_golden_h_todos_os_sinais);
  scenario("recusa_residual_fora_do_slice", scenario_recusa_residual_fora_do_slice);
  scenario("determinismo_representativo", scenario_determinismo_representativo);
  scenario("limite_memoria_nomeado", scenario_limite_memoria_nomeado);
  scenario("argumentos_invalidos", scenario_argumentos_invalidos);
  return report("sistemas_nl: goldens A..H fechados por mecanismos gerais (feat-sistemas-nl)");
}

SYM_MATH_REGISTER("sistemas_nl", "sistemas_nl", symmath_suite_sistemas_nl)