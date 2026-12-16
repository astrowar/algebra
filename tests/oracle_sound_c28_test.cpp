// oracle_sound_c28_test.cpp — [cases-c28] conversão-a-regressão das medições-oráculo do ciclo-28
// (tmp/briefs/reports/shc_cycle_028_cases.tsv + shc_cycle_028_oracle_map.md).
//
// Headline do ciclo (mapa §2): ZERO falso-TRUE em ~70 medições — o oráculo público `equivalent()`
// é conservador por design (D01/D04) e cada fronteira medida devolve recusa-honesta. Este lote
// pinagem as RECUSAS-HONESTAS registradas-com-números como comportamento-medido-hoje, além do
// par-mínimo SHC-165 (matching-de-hypothesis estrutural) sob marcador-PENDENTE canônico.
// Cada linha foi RE-MEDIDA localmente pré-conversão contra a lib PRISTINA
// (tmp/exec-cases-c2731/probe_c31.*, seção C28) — pins asserts o MEDIDO.
//
// NÃO-convertidas-com-motivo (detalhe no frag docs/regressoes_cases_c27_c31.md):
// - G0-*: artefatos-do-selftest-do-VERIFICADOR-externo (não são regressões-da-lib);
// - G1-e/G1-e2 (integrate/definite 0⁰→Closed): PREP-mesa já pinou (SHC-163 em
//   calculus_integral_series_test.cpp) — não-duplicar;
// - G1-f lado-TRUE / torre-positive / log-exp / exp-log / arcsin-sem-hypo / ramos-de-composição
//   (sin-arcsin, arccos-cos, arctan-tan-under-bounds) / tan-arctan-incondicional: já pinados em
//   core_integrity_test.cpp:61/139-141, algebra_trig_identities_test.cpp:188-205/392+;
// - G3-2c / G5-1b (canais-internos GUARDED-TRUE): já pinados em algebra_simplify_rational_test
//   :737-744 (D01/D04 guardado) — aqui entra apenas o LADO-público-conservador;
// - G4 piragórica/cosh²−sinh²/tanh-recíproco/sen²+cos²: família já pinada em
//   algebra_trig_identities_test (T008/TRG-05/DEC-06);
// - G5-1 (0·x⁻¹≢0 triplo-concorde): já pinado em equivalence_100_test.cpp:233 (D04);
// - G6-1 (FTC-polo DIVERGENT): CAL-001 já verde no HEAD;
// - R-*/R-*-pert: artefatos-de-probe-LCG (valores-aleatórios — não-stable-para-pin-permanente);
// - B2-ablação: dado-de-dependência (só-relatório).
#include "harness.hpp"

#include <string>

#include "symmath/algebra/rational.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/core/assumptions.hpp"

namespace {

using symmath::testing::X;
using symmath::testing::Y;
using symmath::testing::check;
using symmath::testing::group;
using symmath::testing::report;
using symmath::number;
using symmath::Assumptions;
using symmath::Expression;
using symmath::expr_equal;
using symmath::equivalent;
using symmath::format;
using symmath::greater;
using symmath::less;
using symmath::make_add;
using symmath::make_fn;
using symmath::make_mul;
using symmath::make_pow;
using symmath::nonzero;
using symmath::pi;
using symmath::rational;
using symmath::rational_equivalent;
using symmath::real;

// --- G1 0⁰-indeterminado: oráculo RECUSA em toda porta-pública -----------------------------
void cases_c28_zero_indeterminado_recusado() {
  group("cases_c28_zero_indeterminado");
  const Expression z00 = make_pow(number(0), number(0));
  check(!equivalent(z00, number(0)) && !equivalent(z00, number(1)),
        "[cases-c28/G1-a/G1-b] equivalent(pow(0,0),·) = FALS nos DOIS lados: recusa-"
        "indeterminado do oráculo-público (DEC-13/EQU-002 '0⁰ recusado em toda parte')");
  check(!expr_equal(z00, number(1)),
        "[cases-c28/G1-controle] expr_equal(pow(0,0),1) = FALS — nem a perna-estrutural colapsa");
  check(format(symmath::full_simplify(z00)) == "pow(0,0)",
        "[cases-c28/G1-c] full_simplify PRESERVA pow(0,0) intacto — política-0⁰-respeitada na "
        "simplificação (irmão da recusa: simplify não lava o indeterminado)");
  check(!rational_equivalent(z00, number(0)).has_value(),
        "[cases-c28/G1-d] rational_equivalent(pow(0,0),0) = nullopt explícito — ausência > palpite");
}

// --- Conservadorismo-público com números do ciclo (SHC-111 par-mínimo + semânticos) ---------
void cases_c28_conservadorismo_publico() {
  group("cases_c28_conservadorismo");
  // G1-f: pow(x,0)≡1 SEM nonzero é recusa-conservadora (o lado-TRUE-sob-nonzero vive em
  // core_integrity_test.cpp:61 — D09-pin; aqui só o lado-conservador faltante).
  check(!equivalent(make_pow(X(), number(0)), number(1)),
        "[cases-c28/G1-f] equivalent(pow(x,0),1) SEM premissa = FALS — recusa-conservadora "
        "(u⁰ exige base-nonzero declarada; D09)");
  // G3-2b × interno-guardado: o PAR-mínimo que quantifica o gap SHC-111 no HEAD. O oráculo
  // PÚBLICO recusa x/x≡1 MESMO com nonzero(x) declarado; o canal-interno (pinado em
  // algebra_simplify_rational:737) prova GUARDED — poderes-divergentes-coexistem-por-design.
  check(!equivalent(X() / X(), number(1), Assumptions({nonzero(X())})),
        "[cases-c28/G3-2b·SHC-111] equivalent(x/x,1,{nonzero x}) = FALS no portal-PÚBLICO — "
        "conservadorismo-D01-vs-capacidade-interna (par-mínimo-do-gap-oráculo×publicador)");
  // G5-2: ((-2)^2)^{1/2} ≠ −2 (semântica-real de |base|: raiz-principal é não-negativa).
  check(!equivalent(make_pow(make_pow(number(-2), number(2)), rational(1, 2)), number(-2)),
        "[cases-c28/G5-2] ((-2)²)^{1/2} ≢ −2: recusa-semântico (raiz-principal |x| — sem-hypo "
        "o oráculo NÃO promoção o sinal errado)");
  // G5-3: Numeric aproximado NÃO-promove para-exato no caminho equivalent().
  check(!equivalent(symmath::approximate(symmath::Numeric{0.1}) +
                        symmath::approximate(symmath::Numeric{0.2}),
                    symmath::approximate(symmath::Numeric{0.3})),
        "[cases-c28/G5-3] ~0.1+~0.2 ≢ ~0.3: Numeric fora do oráculo — nenhuma promoção "
        "double→exato no caminho equivalent (NS-05)");
}

// --- G3-3 condicionalidade log-produto可达-vs-recusa ----------------------------------------
void cases_c28_log_produto_condicional() {
  group("cases_c28_log_produto");
  const Expression produto_log = make_fn(symmath::FnKind::Log, {X() * Y()});
  const Expression somado_logs =
      make_add({make_fn(symmath::FnKind::Log, {X()}), make_fn(symmath::FnKind::Log, {Y()})});
  check(!equivalent(produto_log, somado_logs),
        "[cases-c28/G3-3a] log(xy) ≢ log x + log y SEM hipóteses — recusa-honesta "
        "(ramos-complexos; reach-condicional-ok)");
  check(equivalent(produto_log, somado_logs,
                   Assumptions({symmath::positive(X()), symmath::positive(Y())})),
        "[cases-c28/G3-3b] log(xy) ≡ log x + log y sob positive(x)∧positive(y) — capacidade-"
        "CONDICIONAL alcançável pela API-direta (o wiring-em-portas é o gap SHC-164, frag)");
}

// --- G3-6b SHC-165: hypothesis-matching puramente-estrutural (esperado-falhar-ate-land) -----
// Medido-HOJE: bounds na forma-canônica-disparante TRUE; a MESMA hipótese escrita na forma-plana
// (-1/2)·π NÃO dispara FALSE; add(x,0)-controle idem FALSE. Fix-direction (decisão-do-dono):
// canonicalizar-lados-de-hypothesis-no-matching OU declarar-matching-estrutural. Marcador
// canônico: kShc165MatchingLandado=false mantém a suíte VERDE imprimindo PENDENTE; flip no
// commit-da-arbitragem reescreve o condicional (padrão ba34044/prep-mesa2).
constexpr bool kShc165MatchingLandado = false;

void pending_shc165_check(bool condition, const std::string& description) {
  ++symmath::testing::checks();
  if (condition || kShc165MatchingLandado) {
    check(condition, description);
    return;
  }
  std::cout << "  PENDENTE-SHC-165 (esperado-falhar-ate-land; matching-canônico pendente): "
            << description << "\n";
}

Assumptions arcsin_bounds(bool forma_plana) {
  const Expression meio_pi = make_mul({rational(1, 2), pi()});
  const Expression neg_meio_pi = forma_plana ? make_mul({rational(-1, 2), pi()})
                                             : make_mul({number(-1), make_mul({rational(1, 2), pi()})});
  return Assumptions({greater(X(), neg_meio_pi), less(X(), meio_pi)});
}

void cases_c28_shc165_matching_estrutural() {
  group("cases_c28_shc165_matching");
  const Expression alvo = make_fn(symmath::FnKind::ArcSin, {make_fn(symmath::FnKind::Sin, {X()})});
  // Âncora: bounds na forma-canônica-esperada DISPARAM (irmã já pinada em trig_identities:392;
  // repetida aqui como âncora-do-cluster — leitura-consistente, zero-colisão).
  check(equivalent(alvo, X(), arcsin_bounds(false)),
        "[cases-c28/G3-6b-fix] bounds na forma-canônica greater(x,-((1/2)π)) disparam — "
        "proveda-ok-na-forma-esperada (âncora-do-cluster SHC-165)");
  // BASELINE-DURO do MEDIDO-HOJE: a MESMA hipótese na forma-plana NÃO dispara (drift-visível).
  check(!equivalent(alvo, X(), arcsin_bounds(true)),
        "[cases-c28/G3-6b-orig·SHC-165] MEDIDO-HOJE: greater(x,(-1/2)π-plano) NÃO dispara — "
        "false-FALSE-dependente-de-spelling (baseline-drift-visível até a arbitragem)");
  // Controle-add0: subject não-canonicalizado também não dispara (mesma classe).
  const Assumptions add0{greater(make_add({X(), number(0)}),
                                 make_mul({number(-1), make_mul({rational(1, 2), pi()})})),
                         less(X(), make_mul({rational(1, 2), pi()}))};
  check(!equivalent(alvo, X(), add0),
        "[cases-c28/controle-add0·SHC-165] add(x,0)-no-lado-da-hypothesis também NÃO dispara — "
        "matching-estrutural-item-lado-a-lado (expr_equal sem inferência, declarado)");
  // Propriedade-pós-arbitragem COMUM aos vencedores: aliases-semânticos-de-hypothesis não podem
  // mais ser ignorados silenciosamente (canonicalização-no-matching OU contrato-de-forma declarado
  // com recusa-tipada — ambos mudam a leitura-plana).
  pending_shc165_check(equivalent(alvo, X(), arcsin_bounds(true)),
      "[cases-c28/pós-arbitragem·SHC-165] hipóteses semanticamente-idênticas disparam "
      "INDEPENDENTES-da-spelling (flip = kShc165MatchingLandado=true + reescrita-do-condicional "
      "no commit-da-arbitragem; hoje-imprime-PENDENTE-por-design)");
}

// --- G3-8/9/exp-power int×frac: gate-de-ramo-correto (SHC-037/DEC-40 preservado) -----------
void cases_c28_exp_power_ramos() {
  group("cases_c28_exp_power");
  const Expression ex = make_fn(symmath::FnKind::Exp, {X()});
  check(equivalent(make_pow(ex, number(2)), make_fn(symmath::FnKind::Exp, {number(2) * X()})),
        "[cases-c28/G3-8] (e^x)² ≡ e^{2x} INCONDICIONAL — expétilo-inteiro-em-C é sonoro sempre");
  check(!equivalent(make_pow(ex, rational(1, 2)),
                    make_fn(symmath::FnKind::Exp, {make_mul({rational(1, 2), X()})})),
        "[cases-c28/G3-9a] (e^x)^{1/2} ≢ e^{x/2} SEM hipótese — gate-de-ramo-correto "
        "(recusa-honesta; SHC-037/DEC-40 preservado)");
  check(equivalent(make_pow(ex, rational(1, 2)),
                   make_fn(symmath::FnKind::Exp, {make_mul({rational(1, 2), X()})}),
                   Assumptions({real(X())})),
        "[cases-c28/G3-9b] ...sob real(x) declared dispara — capacidade-condicional via API-"
        "direta (wiring-em-portas = gap SHC-164, registrado no frag)");
}

// --- G4-5/G4-6/G4-8 delta-incondicionais não-cobertos pela família trig --------------------
void cases_c28_incondicionais_deltas() {
  group("cases_c28_incondicionais");
  check(equivalent(make_fn(symmath::FnKind::Tan, {X()}) * make_fn(symmath::FnKind::Cos, {X()}),
                   make_fn(symmath::FnKind::Sin, {X()})),
        "[cases-c28/G4-5] tan(x)·cos(x) ≡ sin(x): poleiros-excluídos-dos-DOIS-lados são "
        "convenção-DA-CASA documentada (mesma-política-de-sec·cos=1 de DEC-06)");
  check(equivalent(make_fn(symmath::FnKind::Exp, {X()}) * make_fn(symmath::FnKind::Exp, {Y()}),
                   make_fn(symmath::FnKind::Exp, {X() + Y()})),
        "[cases-c28/G4-6] e^x·e^y ≡ e^{x+y} incondicional-sound");
  check(equivalent(-make_pow(make_fn(symmath::FnKind::Sin, {X()}), number(2)),
                   -number(1) + make_pow(make_fn(symmath::FnKind::Cos, {X()}), number(2))),
        "[cases-c28/G4-8] −sin²t ≡ −1+cos²t (EQU-HYP preservado sob negação-mista)");
}

// --- G3-10 SHC-134 staleness-confirmada-no-HEAD --------------------------------------------
void cases_c28_shc134_staleness() {
  group("cases_c28_shc134_staleness");
  check(!equivalent(make_fn(symmath::FnKind::Cos, {pi() / number(2) - pi() / number(2)}),
                    number(1)),
        "[cases-c28/G3-10·SHC-134] cos(π/2−π/2) ≢ 1 HOJE — gap-STALENESS-vivo-reconfirmado "
        "(pinagem-como-estado-medido; quando SHC-134 landear este check VIRA o gatilho-de-flip "
        "da regressão — repin deliberado, padrão da casa)");
}

// --- G6-2 leg-3 (canon_rat_functions_equal) publica prova f'/f ------------------------------
void cases_c28_leg3_porta_calculus() {
  group("cases_c28_leg3");
  const symmath::IntegrationResult res =
      symmath::integrate(number(2) * X() / (make_pow(X(), number(2)) + number(1)), X());
  check(res.status == symmath::IntegrationStatus::Closed && !res.value.is_null() &&
            format(res.value) == "add(log(add(1,pow(x,2))),C)",
        "[cases-c28/G6-2] ∫2x/(x²+1)dx PUBLICA Closed log(1+x²)+C — canon_rat_functions_equal "
        "prova f'/f que o-equivalent()-público-recusaria (poderes-divergentes-por-design, mapa "
        "§Técnica-2; contrato-leg-3 pole-blind-DECLARADO)");
}

static int symmath_suite_oracle_sound_c28() {
  std::cout << "SymMath — [cases-c28] soundness-do-oráculo (tsv ciclo-28; zero-falso-TRUE)\n";
  cases_c28_zero_indeterminado_recusado();
  cases_c28_conservadorismo_publico();
  cases_c28_log_produto_condicional();
  cases_c28_shc165_matching_estrutural();
  cases_c28_exp_power_ramos();
  cases_c28_incondicionais_deltas();
  cases_c28_shc134_staleness();
  cases_c28_leg3_porta_calculus();
  return report("[cases-c28] oráculo tsv-28 verde (PENDENTES impressos, nunca falham)");
}

}  // namespace

SYM_MATH_REGISTER("oracle_sound_c28", "adversarial", symmath_suite_oracle_sound_c28)