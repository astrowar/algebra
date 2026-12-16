// solver_systems_multi_test.cpp (tests/) — PREP-BATCH-2 [PREP-mesa2] PINs-esperado-falhar-ate-arbitragem
// para a mesa-do-dono: SHC-169 (projeção-solve_values-multi-incógnita) e SHC-168 (ponte-vetorial-gr-X03
// single-pass-na-forma-fundida). Fonte-do-cartão: tmp/briefs/reports/shc_cycle_029_funnel_solve_substitute_map.md.
//
// Padrão-canônico ESPERADO-FALHAR-ATE-LAND (ba34044/kClusterDefinedLandado-style): cada cartão recebe
//   (a) pins-DUROS-verdes-hoje contra o comportamento-MEDIDO-atual (baseline-de-regressão honesto: o flip
//       futuro começa de um contrato-pinnado, não de suposição);
//   (b) checks-PENDENTE-descrevendo-a-propriedade-pós-arbitragem — imprimem PENDENTE e NUNCA falham
//       enquanto kPrepMesa2Landado==false; o flip é UMA flag no commit-do-land, sem reedição deste TU.
// Nenhum-arquivo-src foi editado neste lote; todos os formatos abaixo foram MEDIDOS-pré-pin por probe
// próprio (tmp/probe_prepm2.*) em HEAD 436f077 — §7 NUNCA-presuma-formato.

#include "harness.hpp"

#include <string>
#include <vector>

#include "symmath/algebra/structural.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/solver/solve.hpp"

namespace {

using symmath::testing::check;
using symmath::testing::checks;
using symmath::testing::group;
using symmath::testing::report;
using symmath::testing::X;
using symmath::testing::Y;
using symmath::number;
using symmath::Assumptions;
using symmath::cond_equal;
using symmath::Expression;
using symmath::Replacement;
using symmath::SolveOptions;
using symmath::SolveProvenance;
using symmath::solve_values;
using symmath::solve_values_with_status;
using symmath::substitute;
using symmath::FnKind;

constexpr bool kPrepMesa2Landado = false;

void pending_mesa2_check(bool condition, const std::string& description) {
  ++checks();
  if (condition || kPrepMesa2Landado) {
    check(condition, description);
    return;
  }
  std::cout << "  PENDENTE-arbitragem-mesa2 (esperado-falhar-ate-land): " << description << "\n";
}

std::vector<Expression> sistema_2x2() {
  std::vector<Expression> eqs;
  eqs.push_back(cond_equal(symmath::make_add({X(), symmath::make_mul({symmath::number(-1), Y()}),
                                              symmath::number(-1)}),
                           symmath::number(0)));
  eqs.push_back(cond_equal(symmath::make_add({X(), Y(), symmath::number(-2)}), symmath::number(0)));
  return eqs;
}

// --- [SHC-169] projeção-descarta-TODAS-as-incógnitas-além-da-primeira (medido: sistema x−y−1=0 ∧
// x+y−2=0 → solve_values=[[3/2]] size(row)=1≠2-unknowns; find_instance entrega as DUAS ligações;
// header-promete "valores encontrados para cada incógnita", solve.hpp:107; zero-pins-cobriam-hoje.)
void prep_mesa2_shc169_perda_silenciosa() {
  group("prep_mesa2_shc169");
  const std::vector<Expression> unknowns = std::vector<Expression>{X(), Y()};
  const auto valores = solve_values(sistema_2x2(), unknowns);
  check(valores.size() == 1 && !valores.empty() && valores[0].size() == 1,
        "[SHC-169 baseline-medido] hoje a linha-projetada tem size=1 mesmo-em-sistema-2×2-completo "
        "(y→1/2 some SEM canal — perda-silenciosa-atual pinada como contrato-de-regressão)");
  check(symmath::format(valores[0][0]) == "3/2",
        "[SHC-169 baseline-medido] valor-publicado-hoje é apenas x=3/2 (núcleo-completo confirmado-by-"
        "find_instance nas-duas-ligações)");
  SolveProvenance prov;
  const auto com_status = solve_values_with_status(sistema_2x2(), unknowns, Assumptions{}, SolveOptions{}, prov);
  check(com_status.size() == 1 && com_status[0].size() == 1 && prov.status == symmath::ProjectionStatus::Values,
        "[SHC-169 baseline-medido] with_status idem-size=1 porém status=Values — DEC-15 NÃO cobre coluna-"
        "descartada (canal-diferente)");
  // Flip-dependente-de-arbitragem: publicar TODAS-as-incógnitas OU recusa-tipada — nunca silêncio.
  pending_mesa2_check(valores.size() == 1 && valores[0].size() == 2,
      "[SHC-169 pós-arbitragem op-A] solve_values publica-as-duas-colunas x=3/2 E y=1/2 (header-"
      "\"cada-incógnita\" honrado) — ou op-B recusa-tipada estruturada; decisão-DO-DONO pendente");
}

// --- [SHC-168] ponte-vetorial-gr-X03 herda-single-pass-NÃO-DECLARADO-exatamente-onde-o-solver entrega
// formas-encadeadas (medido na forma-trig-fundida e na cadeia-sintética do relatório c29).
void prep_mesa2_shc168_single_pass_forma_fundida() {
  group("prep_mesa2_shc168");
  // Cadeia-sintética medida-no-relatório: {x→y+1, y→3} sobre x+1. Single-pass deixa y STALE;
  // substitute-sequencial-manual converge — AMBOS determinísticos, divergem-sem-fronteiras-publicadas.
  const Expression cadeia = symmath::make_add({X(), symmath::number(1)});
  const std::vector<Replacement> fundidas{{X(), symmath::make_add({Y(), symmath::number(1)})},
                                          {Y(), symmath::number(3)}};
  const Expression pela_ponte = substitute(cadeia, fundidas);
  const Expression sequencial =
      substitute(substitute(cadeia, X(), symmath::make_add({Y(), symmath::number(1)})), Y(),
                 symmath::number(3));
  check(symmath::format(pela_ponte) == "add(add(y,1),1)" &&
            symmath::format(sequencial) == "add(add(3,1),1)",
        "[SHC-168 baseline-medido] ponte-vetorial É single-pass: símbolo-reinserido-pela-primeira-"
        "troca permanece STALE (y) enquanto o-sequencial-manual-converge — nenhum-texto-público declara");
  // Forma-fundida-trig-do-funil: linha {gen→arccos(1)+2πk} fundida COM {k→1}.
  const Expression forma_com_k = symmath::make_add({symmath::make_fn(FnKind::ArcCos, {symmath::number(1)}),
                                                    Y()});   // par-mínimo-da-forma-trig-medida-no-c29
  const Expression corpo = symmath::make_mul({Y(), forma_com_k});
  const std::vector<Replacement> trig_fundida{
      {Y(), symmath::number(1)},                            // fixa o parâmetro k (=Y aqui)
      {forma_com_k, forma_com_k}};                          // linha-gen carrega k-de-novo no 'to'
  const Expression saida = substitute(corpo, trig_fundida);
  check(symmath::format(saida) == "mul(1,add(arccos(1),y))",
        "[SHC-168 baseline-medido] fusão-{k→1, gen→forma-com-k}: k-inserido-pela-SEGUNDA-troca "
        "PERMANECE-STALE-sem-canal-de-aviso (par-mínimo-da-mecânica-medida-no-c29, probe tmp/probe_prepm2.*)");
  pending_mesa2_check(symmath::format(pela_ponte) == "add(add(3,1),1)",
      "[SHC-168 pós-arbitragem op-A] normalizar-para-fixpoint-acotado-Gate-1-verde (irmãs-convergem) — "
      "ou op-B DECLARAR-single-pass-em-2-frases-aditivas-no-header (structural.hpp gr-X03); dono-pendente");
}

static int symmath_suite_solver_systems_multi() {
  std::cout << "SymMath — [PREP-mesa2] pins esperados-falhar-ate-arbitragem SHC-169/SHC-168\n";
  prep_mesa2_shc169_perda_silenciosa();
  prep_mesa2_shc168_single_pass_forma_fundida();
  return report("[PREP-mesa2] solver systems multi-incógnita + ponte vetorial");
}

}  // namespace

SYM_MATH_REGISTER("solver_systems_multi", "solver", symmath_suite_solver_systems_multi)