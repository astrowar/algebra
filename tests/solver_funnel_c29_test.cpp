// solver_funnel_c29_test.cpp — [cases-c29] conversão-a-regressão das linhas do funil
// solve→substitute de tmp/briefs/reports/shc_cycle_029_cases.tsv (+ mapa
// shc_cycle_029_funnel_solve_substitute_map.md), família solver.
//
// Todas as linhas RE-MEDIDAS localmente pré-conversão contra a lib PRISTINA
// (tmp/exec-cases-c2731/probe_c31.*, seção C29; probe NE ne_probe.* para canais-nulos).
//
// DEDUP-against-prep-mesa2 (tests/solver_systems_multi_test.cpp, runner-distinto): os núcleos
// SHC-169 (projeção-solve_values-descarta-incógnitas) e SHC-168 (ponte-single-pass-na-forma-
// fundida: cadeia-sintética + merge-{gen,k}) JÁ VIVEM lá com baseline-duro+PENDENTE — NÃO
// repetidos aqui. Também fora: SIN-ZERO-COMPLEX (pinado em solver_solve_test:533 DEC-04) e
// ABL-GATE1 (dado-de-ablação, só-relatório). Detalhes no frag docs/regressoes_cases_c27_c31.md.
#include "harness.hpp"

#include <string>
#include <vector>

#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/structural.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/solver/solve.hpp"

namespace {

using symmath::testing::X;
using symmath::testing::Y;
using symmath::testing::check;
using symmath::testing::group;
using symmath::testing::report;
using symmath::cond_equal;
using symmath::format;
using symmath::number;
using symmath::solve;
using symmath::SolveDomain;
using symmath::SolveOptions;
using symmath::SolutionSet;
using symmath::Expression;
using symmath::Replacement;
using symmath::find_instance;
using symmath::reduce_equations;
using symmath::solve_values;
using symmath::substitute;

std::vector<Expression> sistema_2x2() {
  return {cond_equal(X() - Y() - number(1), number(0)),
          cond_equal(X() + Y() - number(2), number(0))};
}

// --- A1 find-instance/reduce entregam as DUAS ligações (o-canhão-correto-existe-na-casa) ----
void cases_c29_canhao_completo_existe() {
  group("cases_c29_canhao_completo");
  const std::vector<Expression> unknowns = std::vector<Expression>{X(), Y()};
  const auto witness = find_instance(sistema_2x2(), unknowns);
  check(witness.has_value() && witness->size() == 2 && format((*witness)[0].to) == "3/2" &&
            format((*witness)[1].to) == "1/2",
        "[cases-c29/A1-find-instance·SHC-169-contexto] find_instance devolve a linha COMPLETA "
        "(2 ligações x→3/2, y→1/2) — o-canhao-correto existe; a queda é DA PROJEÇÃO (prep-mesa2 "
        "pinou solve_values=[[3/2]] size=1); somar-as-para-ver-a-perda");
  const auto valores = solve_values(sistema_2x2(), unknowns);
  check(valores.size() == 1 && valores[0].size() == 1,
        "[cases-c29/A1-reduce-controle] solve_values projeta SÓ a 1ª-incógnita (row size=1) — "
        "espelho-do-baseline-prep-mesa2 medido-aqui-de-novo (drift-em-any-lado-fica-visível)");
  check(format(reduce_equations(sistema_2x2(), unknowns).statement) ==
            "and(==(x,3/2),==(y,1/2))",
        "[cases-c29/A1-reduce] reduce_equations conjoina AMBAS as-affirmações — visão-completa "
        "pelo-canal-lógico (contexto-verde-do-map §Técnica-2)");
}

// --- Ordem-de-vetorização: alcance-do-solver é ordem-independente (VERDE medido) -----------
void cases_c29_ordem_independente_alcance() {
  group("cases_c29_ordem_independente");
  const Expression cadeia = X() + number(1);
  const std::vector<Replacement> ordem_a{{X(), Y() + number(1)}, {Y(), number(3)}};
  const std::vector<Replacement> ordem_b{{Y(), number(3)}, {X(), Y() + number(1)}};
  check(format(substitute(cadeia, ordem_a)) == format(substitute(cadeia, ordem_b)),
        "[cases-c29/A4-permutation] froms-DISJUNTOS: permutação-do-vetor NÃO muda o resultado — "
        "ordem-independência-dentro-do-alcance-do-solver (linhas têm froms-distintos; VERDE)");
  const Expression alvo5 = number(2) * X() + Y();
  const std::vector<Replacement> a5_um{{number(2) * X(), symmath::symbol("z")}, {X(), Y()}};
  const std::vector<Replacement> a5_dois{{X(), Y()}, {number(2) * X(), symmath::symbol("z")}};
  check(format(substitute(alvo5, a5_um)) == "add(z,y)" &&
            format(substitute(alvo5, a5_dois)) == "add(z,y)",
        "[cases-c29/A5-overlapping-froms] froms-aninhados: match-por-nó varre TODAS-as-regras "
        "antes-de-descer ⇒ ambas-as-ordens add(z,y) — ordem-irrelevante-aqui (VERDE medido)");
}

// --- DUPFROM borda: first-match-wins com froms-DUPLICADOS (classe-fora-do-alcance-do-solver) -
void cases_c29_dupfrom_first_match_wins() {
  group("cases_c29_dupfrom_borda");
  check(format(substitute(X() + number(5),
                          std::vector<Replacement>{{X(), Y()}, {X(), number(3)}})) == "add(y,5)",
        "[cases-c29/DUPFROMa] {x→y, x→3} sobre x+5 ⇒ add(y,5): FIRST-match-wins por construção "
        "de replace_deep — ORDEM decide com froms-duplicados (borda-registrada; os 4 produtores "
        "do solver emitem froms-disjuntos por linha — classe-fora-do-alcance, map §Obs)");
  check(format(substitute(X() + number(5),
                          std::vector<Replacement>{{X(), number(3)}, {X(), Y()}})) == "add(3,5)",
        "[cases-c29/DUPFROMb] ordem-invertida ⇒ add(3,5) — determinismo-documentado da borda "
        "(pinagem-como-comportamento-medido-hoje; fusão-com-sobreposição é mão-do-consumidor)");
}

// --- Soundness-terminante: ciclos / self-loops / crescimento na ponte (VERDE) ----------------
void cases_c29_ponte_terminante() {
  group("cases_c29_ponte_terminante");
  check(format(substitute(X() + Y(), std::vector<Replacement>{{X(), Y()}, {Y(), X()}})) ==
            "add(y,x)",
        "[cases-c29/A6-cycle] substituição-cíclica x↔y TERMINA (swap-uma-vez; to nunca é re-"
        "varrido) — soundness-da-ponte-sem-trava (VERDE medido)");
  check(format(substitute(X() + Y(), std::vector<Replacement>{{X(), X()}, {X(), X() + number(1)}})) ==
            "add(x,y)",
        "[cases-c29/A6-self] par-{x→x, x→x+1}: identidade-primeiro-match-devolve add(x,y) — "
        "terminante-e-determinístico (VERDE)");
  check(format(substitute(X() + Y(), std::vector<Replacement>{{X(), X() + number(1)}})) ==
            "add(add(x,1),y)",
        "[cases-c29/A6-self-controle] regra-x→x+1-sozinha aplica UMA passada (sem bloom) — "
        "single-pass-acaba-onde-fixpoint-ingeriria (contraste-com-GROWFX-do-map)");
  check(format(substitute(X() + Y(), std::vector<Replacement>{})) == "add(x,y)",
        "[cases-c29/EMPTYVEC] vetor-vazio = identidade-silenciosa no-op (edge-verde medido)");
}

// --- Canal-nulo pela PONTE-vetorial gr-X03 (SHC-159 atualização-de-evidência c29) -----------
void cases_c29_canal_nulo_ponte() {
  group("cases_c29_canal_nulo_ponte");
  // NULLVEC-EX: mesmo choke-point-de-c27 (reject-do-núcleo vaza pela face-pura). Host:
  // domain_error nomeado; NO_EXCEPTIONS: ABORT exit=127 (processo-isolado-medido nos DOIS
  // cycles) — EXPECT_REJECT registra a limitação-no-perfil-embarcado sem fingir cobertura.
  EXPECT_REJECT(substitute(X() + Y(), std::vector<Replacement>{{X(), Expression{}}}),
                "[cases-c29/NULLVEC-EX·SHC-159] null-em-'to'-dentro pela PONTE-vetorial "
                "gr-X03: reject-do-núcleo atravessa a face-pURA (entrada-do-funil-solver "
                "confirmada-ambos-perfis; evidência-atualizada-do-cartão)");
  // NULLTOP-EX: nulo-silencioso-no-topo nos DOIS perfis (probe NE idêntico ao host).
  check(substitute(X(), std::vector<Replacement>{{X(), Expression{}}}).is_null(),
        "[cases-c29/NULLTOP-EX·SHC-159] topo-null pela ponte = Expression() SILENCIOSO em "
        "AMBOS-os-perfis — indistinguível-de-resposta-legítima (paridade-com-replace_part é o "
        "gap; confirmada-sem-mudança-desde-c27)");
}

// --- SYMCOEF producer-inventory: sistema simbólico publica Complete + b/a + Nonzero(a) ------
void cases_c29_simcoef_produtor_honesto() {
  group("cases_c29_symcoef_produtor");
  const Expression a = symmath::symbol("a"), b = symmath::symbol("b");
  SolveOptions real_opts;
  real_opts.domain = SolveDomain::Real;
  const SolutionSet sim =
      solve({cond_equal(a * X() - b, number(0))}, std::vector<Expression>{X()},
            symmath::Assumptions{}, real_opts);
  bool ligacao_esperada = sim.size() == 1 && !sim.solutions.empty() &&
                          !sim.solutions[0].empty() &&
                          format(sim.solutions[0][0].to) == "mul(mul(-1,mul(-1,b)),pow(a,-1))";
  bool cond_nonzero_a = false;
  for (const symmath::Assumption& c : sim.conditions.items())
    if (c.kind == symmath::PredicateKind::Nonzero && !c.subject.is_null() &&
        symmath::expr_equal(c.subject, a))
      cond_nonzero_a = true;
  check(sim.status == symmath::SolveStatus::Complete && ligacao_esperada && cond_nonzero_a,
        "[cases-c29/SYMCOEF] ax−b=0 domínio-Real: Complete + x→b/a na forma-medida "
        "mul(mul(-1,mul(-1,b)),pow(a,-1)) + condição Nonzero(a) — parâmetros-livres-no-'to' são "
        "BY-DESIGN-do-produtor (feedstock-da-merge-chain-SHC-168; honesto-verde)");
}

// --- V1-witness: testemunha fecha-resíduo-0-EXATO (soundness-xcheck simpy-confirmado) -------
void cases_c29_testemunha_residuo_zero() {
  group("cases_c29_testemunha");
  const auto witness = find_instance({cond_equal(X() * X() - X(), number(0))},
                                     std::vector<Expression>{X()});
  check(witness.has_value() && witness->size() == 1 && format((*witness)[0].to) == "0" &&
            format(symmath::expand(substitute(X() * X() - X(),
                                              std::vector<Replacement>{(*witness)[0]}))) == "0",
        "[cases-c29/V1-witness] x²−x=0: testemunha x→0 com resíduo-expand EXATAMENTE 0 — "
        "testemunhas-sonoras-fecham-contra-o-núcleo (sympy-raízes-[0,1]-confirmado-no-ciclo)");
}

static int symmath_suite_solver_funnel_c29() {
  std::cout << "SymMath — [cases-c29] funil solve→substitute tsv ciclo-29 (dedup prep-mesa2)\n";
  cases_c29_canhao_completo_existe();
  cases_c29_ordem_independente_alcance();
  cases_c29_dupfrom_first_match_wins();
  cases_c29_ponte_terminante();
  cases_c29_canal_nulo_ponte();
  cases_c29_simcoef_produtor_honesto();
  cases_c29_testemunha_residuo_zero();
  return report("[cases-c29] funil tsv-29 verde (limitações-registradas ≠ cobertura-fingida)");
}

}  // namespace

SYM_MATH_REGISTER("solver_funnel_c29", "solver", symmath_suite_solver_funnel_c29)