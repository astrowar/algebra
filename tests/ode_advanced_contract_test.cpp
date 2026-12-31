// ode_advanced_contract — família "numeric". Superfície DECLARADA das lacunas numéricas de EDO do
// docs/roadmap_edo.txt (§2 métodos/contorno, §5 BVP, §6 eventos/rigidez/jacobiana) — ver
// include/symmath/numeric/ode_advanced.hpp e docs/tests/ode_avancado_numerico.md.
//
// O QUE ESTE ARQUIVO PROTEGE (duas metades distintas, propositalmente no mesmo binário):
//   A) RECUSA NAMENADA — cada face nova tem que recusar pelo canal certo: entrada malformada vira
//      `InvalidArgument` com motivo próprio, entrada bem-formada vira `NotProven` (E-05) com o literal de
//      `ode_advanced_absence_reason`. Se alguém trocar um canal pelo outro, ou publicar valor antes de
//      existir corpo, os pinos abaixo quebram. Isso é o DIR-3 ("não conseguiu ≠ resultado correto")
//      aplicado à fronteira de EDO.
//   B) FATOS EXISTENTES tocados na triagem — o que `n_ode_solve` faz HOJE com os slots de
//      método (BDF/implícito/extrapolação recusam; adaptativo integra), o denso output de EDO-004 e
//      a integração para trás. Pinar o MEDIDO, nunca o suposto: são os fatos que a triagem registrou
//      como "já existe", e pini-los impede regressão silenciosa quando as faces novas crescerem.
//
// EXPECTATIVAS DERIVADAS À MÃO (M1): nada aqui usa número mágico de tolerância emprestado de outra
// frente. Os casos exatos comparam por igualdade estrutural de racionais; os decimais usam as
// tolerâncias canônicas do harness (M2) e onde o esperado é DECIMAL derivado à mão, a constante nomeada
// leva a justificativa ao lado. Recusa é afirmação tipada (M3): checa-se o KIND e o MOTIVO. Status
// antes de valor (A5): nenhum teste lê conteúdo numérico sem antes ler o canal de falha.
//
// PERFIS: nenhuma asserção depende de exceção. As faces novas devolvem ausência TIPADA (funcionam
// igual em host com exceções e no perfil embarcado sem unwind); `interpolate` também devolve
// Result (ok()/error_of()), nunca lança — as recusas fora dos nós são checadas nesse canal.
#include "harness.hpp"
#include "symmath/engine/status.hpp"

#include <string>

#include "symmath/numeric/ode_advanced.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

// --- Sistemas usados pelos cenários -------------------------------------------------------------
// Mesma convenção pública do integrador (src/numeric/ode.cpp cabeçalho): equação i escreve
// y_i' = g_i(x, y_1..y_n) com cada componente lida como custom_function("y_i", {x}); UMA condição
// inicial por componente na âncora x=0. Derivadas vêm de `derivative_term`, condições de `cond_equal`.

OdeSystem scalar_decay() {   // y'(x) = -2·y(x), y(0) = 1  ⇒ y(1) = e⁻²
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}), mul({number(-2), custom_function(y.symbol_identity(), {X()})}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(1))};
  system.unknowns = {y};
  system.variable = X();
  return system;
}

OdeSystem rotation_system() {   // x' = y, y' = -x — sistema acoplado de duas componentes
  const Expression x = symbol("x");
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(x, {1}), custom_function(y.symbol_identity(), {X()})),
                      cond_equal(derivative_term(y, {1}), mul({number(-1), custom_function(x.symbol_identity(), {X()})}))};
  system.conditions = {cond_equal(custom_function(x.symbol_identity(), {number(0)}), number(1)),
                       cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(0))};
  system.unknowns = {x, y};
  system.variable = X();
  return system;
}

OdeOptions forward_unit() {
  OdeOptions options;
  options.method = OdeMethod::ExplicitRungeKutta;
  options.starting_step = Rational(1, 10);
  return options;
}

bool same_reason(FailureDetail got, FailureDetail expected) {
  return got == expected;
}

// --- GRUPO 1: registro observável das faces -----------------------------------------------------

// Por que: os nomes são canal de diagnostico (log), não texto de apresentação. Trocar um literal
// silenciosamente mudaria o vocabulário que consumidores e testes usam para SEPARAR as faces.
void test_nomes_das_faces() {
  check(std::string(ode_advanced_face_name(OdeAdvancedFace::Events)) == "events",
        "face de eventos se chama \"events\" (literal ASCII estável)");
  check(std::string(ode_advanced_face_name(OdeAdvancedFace::BoundaryValue)) == "boundary-value",
        "face de valor de contorno se chama \"boundary-value\"");
  check(std::string(ode_advanced_face_name(OdeAdvancedFace::StiffnessDiagnosis)) == "stiffness-diagnosis",
        "face de rigidez se chama \"stiffness-diagnosis\"");
  check(std::string(ode_advanced_face_name(OdeAdvancedFace::AutomaticJacobian)) == "automatic-jacobian",
        "face de jacobiana se chama \"automatic-jacobian\"");
}

// Por que: capacidade ZERO hoje é a declaração executável da ausência (docs/BLOCKING.md §C). Um flip
// para true só pode vir junto de corpo medido — este pino obriga o flip a ser deliberado e documentado.
void test_capacidade_zero_declarada() {
  check(!ode_advanced_available(OdeAdvancedFace::Events),
        "eventos: capacidade indisponivel ate o gancho do integrador existir (EDO-002b)");
  check(!ode_advanced_available(OdeAdvancedFace::BoundaryValue),
        "valor de contorno: backend ausente ate SOLV-F4b ter corpo");
  check(!ode_advanced_available(OdeAdvancedFace::StiffnessDiagnosis),
        "rigidez: medicao ausente ate EDO-005 (espectro/jacobiana) landed");
  check(!ode_advanced_available(OdeAdvancedFace::AutomaticJacobian),
        "jacobiana: conversao de estado nao tem face publica ate ROAD-012");
}

// Por que: os quatro motivos precisam ser DISTINTOS (enum OdeAdvancedRefusal, nao
// literal). Dois sítios de recusa compartilhando valor tornariam impossivel dizer,
// pelo diagnostico, qual lacuna falta (lição SHC-206/SHC-251 do ciclo).
void test_motivos_distintos_e_nomes() {
  check(ode_advanced_absence_reason(OdeAdvancedFace::Events) ==
            OdeAdvancedRefusal::EventDetectionNotImplemented,
        "motivo de eventos = EventDetectionNotImplemented (falta o gancho entre nos aceitos)");
  check(ode_advanced_absence_reason(OdeAdvancedFace::BoundaryValue) ==
            OdeAdvancedRefusal::BvpBackendNotImplemented,
        "motivo de contorno = BvpBackendNotImplemented (shooting/FD/colocacao sem corpo)");
  check(ode_advanced_absence_reason(OdeAdvancedFace::StiffnessDiagnosis) ==
            OdeAdvancedRefusal::StiffnessMeasureNotImplemented,
        "motivo de rigidez = StiffnessMeasureNotImplemented (nada medido => nada declarado)");
  check(ode_advanced_absence_reason(OdeAdvancedFace::AutomaticJacobian) ==
            OdeAdvancedRefusal::JacobianNotImplemented,
        "motivo de jacobiana = JacobianNotImplemented");
  const OdeAdvancedRefusal reasons[] = {ode_advanced_absence_reason(OdeAdvancedFace::Events),
                                        ode_advanced_absence_reason(OdeAdvancedFace::BoundaryValue),
                                        ode_advanced_absence_reason(OdeAdvancedFace::StiffnessDiagnosis),
                                        ode_advanced_absence_reason(OdeAdvancedFace::AutomaticJacobian)};
  bool distinct = true;
  for (int i = 0; i < 4; ++i)
    for (int j = i + 1; j < 4; ++j)
      if (reasons[i] == reasons[j]) distinct = false;
  check(distinct, "os quatro motivos sao pairwise distintos — recusa sem nome e recusa ambigua");
}

// --- GRUPO 2: eventos — recusa namenada ---------------------------------------------------------

// Por que: entrada BEM-FORMADA tem que cair em capacidade ausente (NotSupported), nunca em
// InvalidArgument — dizer "entrada inválida" sobre uma pergunta legítima transfere a culpa ao chamador.
void test_eventos_bem_formados_recusam_por_capacidade() {
  const OdeEvent cross{custom_function(X().symbol_identity(), {X()})};   // g = x; cruzamento em x = 0
  const OdeEventsOutcome out = locate_ode_events(scalar_decay(), OdeRange{number(0), number(7)}, {cross});
  check(out.failure == FailureKind::NotProven &&
            out.refusal == OdeAdvancedRefusal::EventDetectionNotImplemented,
        "evento bem-formado recusa por capacidade: FailureKind::NotProven + refusal tipado (nao InvalidArgument)");
  check(out.refusal == ode_advanced_absence_reason(OdeAdvancedFace::Events),
        "evento bem-formado carrega o motivo canonico da face de eventos");
  check(out.crossings.empty() && !out.resolved(),
        "nenhum cruzamento publicado: vazio SIGNIFICA nada-medido, jamais zero travessias");
  check(out.status == NumericStatus::NotConverged,
        "status default permanece ausencia explicita (NotConverged) — sucesso mudo nao existe");
}

// Por que: lista vazia é pergunta sem objeto. Recusa ANTES da capacidade deixa claro que a ordem de
// checagem é contrato (validacao > capacidade), como documentado no cabecalho.
void test_eventos_entrada_malformada() {
  const OdeEventsOutcome vazio = locate_ode_events(scalar_decay(), OdeRange{number(0), number(1)}, {});
  check(vazio.failure == FailureKind::InvalidArgument && same_reason(vazio.reason, FailureDetail::EmptyEventList),
        "lista de eventos vazia => InvalidArgument \"empty_event_list\" (antes de qualquer capacidade)");
  const OdeEvent nulo{Expression()};
  const OdeEventsOutcome cond = locate_ode_events(scalar_decay(), OdeRange{number(0), number(1)}, {nulo});
  check(cond.failure == FailureKind::InvalidArgument && same_reason(cond.reason, FailureDetail::NullCondition),
        "condicao nula => InvalidArgument \"null_condition\": evento sem condicao nao se monitora");
  const OdeEvent ruim{X(), 2};   // direction = +2 nao existe como "qualquer sinal"
  const OdeEventsOutcome dir = locate_ode_events(scalar_decay(), OdeRange{number(0), number(1)}, {ruim});
  check(dir.failure == FailureKind::InvalidArgument && same_reason(dir.reason, FailureDetail::DirectionOutOfRange),
        "direction = 2 => InvalidArgument \"direction_out_of_range\" (so -1/0/+1 tem sentido)");
}

// Por que: direcoes LITERAIS (-1, +1) sao dominios validos: o gate de direcao tem que aceitar o que
// a superficie promete, senão a recusa viraria muralha falsa (classe GAP/ALCANCE da casa).
void test_eventos_direcoes_validas_passam_o_gate() {
  const OdeEvent descendo{custom_function(Y().symbol_identity(), {X()}), -1};
  const OdeEvent subindo{custom_function(Y().symbol_identity(), {X()}), +1};
  const OdeEventsOutcome a = locate_ode_events(rotation_system(), OdeRange{number(0), number(1)}, {descendo});
  const OdeEventsOutcome b = locate_ode_events(rotation_system(), OdeRange{number(0), number(1)}, {subindo});
  check(a.failure == FailureKind::NotProven && b.failure == FailureKind::NotProven &&
            a.refusal == OdeAdvancedRefusal::EventDetectionNotImplemented &&
            b.refusal == OdeAdvancedRefusal::EventDetectionNotImplemented,
        "direcoes -1 e +1 atravessam a validacao e caem na mesma ausencia nomeada de capacidade");
}

// Por que: sistema mal-formado e intervalo nao-racional tambem sao ENTRADA. Sem estes pinos, uma
// futura implementacao poderia publicar cruzamento sobre uma borda simbólica — plausivel e errado.
void test_eventos_sistema_e_intervalo_invalidos() {
  OdeSystem sem_unknowns;
  sem_unknowns.equations = {cond_equal(derivative_term(X(), {1}), X())};
  sem_unknowns.variable = X();
  const OdeEvent cross{custom_function(X().symbol_identity(), {X()})};
  const OdeEventsOutcome um = locate_ode_events(sem_unknowns, OdeRange{number(0), number(1)}, {cross});
  check(um.failure == FailureKind::InvalidArgument && same_reason(um.reason, FailureDetail::SystemWithoutUnknowns),
        "sistema sem unknowns => InvalidArgument \"system_without_unknowns\"");
  OdeSystem sem_variavel = rotation_system();
  sem_variavel.variable = Expression();
  const OdeEventsOutcome dois = locate_ode_events(sem_variavel, OdeRange{number(0), number(1)}, {cross});
  check(dois.failure == FailureKind::InvalidArgument && same_reason(dois.reason, FailureDetail::SystemWithoutVariable),
        "sistema sem variavel => InvalidArgument \"system_without_variable\"");
  const OdeEventsOutcome tres = locate_ode_events(scalar_decay(), OdeRange{number(0), X()}, {cross});
  check(tres.failure == FailureKind::InvalidArgument && same_reason(tres.reason, FailureDetail::NonRationalIntervalBounds),
        "borda simbolica => InvalidArgument \"non_rational_interval_bounds\" (contrato exato da casa)");
}

// --- GRUPO 3: valor de contorno — recusa namenada ----------------------------------------------

BvpProblem bvp_formado() {   // y'' + y = 0 reduzido à forma canônica de primeira ordem,
                             // y(0)=0, y(1)=1 — problema BEM posto (solução única y = sin(x)/sin(1))
  // Redução de segunda ordem: unknowns (y, v) com y' = v e v' = −y, logo y'' = v' = −y.
  // (Não reutilizar rotation_system(): seus unknowns (x, y) colidem com o nome da variável
  // independente e carregam condições IVP — a forma de contorno aqui é só a redução + bordas.)
  const Expression y = symbol("y");
  const Expression v = symbol("v");
  BvpProblem problem;
  problem.system.equations = {
      cond_equal(derivative_term(y, {1}), custom_function(v.symbol_identity(), {X()})),
      cond_equal(derivative_term(v, {1}), mul({number(-1), custom_function(y.symbol_identity(), {X()})}))};
  problem.system.unknowns = {y, v};
  problem.system.variable = X();
  problem.interval = OdeRange{number(0), number(1)};
  // BvpCondition carrega AS DUAS bordas da componente 0: y(0)=0 (at_start) e y(1)=1 (at_end).
  problem.conditions = {BvpCondition{0, number(0), number(1)}};
  return problem;
}

void test_contorno_bem_posto_recusa_por_backend() {
  const ShootingOutcome out = bvp_shooting(bvp_formado());
  check(out.failure == FailureKind::NotProven &&
            out.refusal == OdeAdvancedRefusal::BvpBackendNotImplemented,
        "BVP bem-posto recusa por backend ausente: FailureKind::NotProven + refusal tipado (SOLV-F4b sem corpo)");
  check(out.refusal == ode_advanced_absence_reason(OdeAdvancedFace::BoundaryValue),
        "BVP bem-posto carrega o motivo canonico da face de contorno");
  check(!out.integrated && out.residual.has_value() == false,
        "nada integrado e NENHUM residuo alegado: opcional vazio = nada medido, nao zero");
  check(out.solution.status == NumericStatus::NotConverged && out.solution.failure == FailureKind::NotSupported,
        "a solucao interna tambem permanece em ausencia explicita — shooting nao esconde sucesso mudo");
}

// Por que: as cinco portas de validacao do BVP precisam de pino individual. Cada uma delas declara
// UM motivo; se colapsarem todas em NotSupported, o chamador perde a informacao de que sua entrada
// era rejeitável (mesma lição de canal-generico registrada em SHC-251).
void test_contorno_portas_de_validacao() {
  BvpProblem sem_cond = bvp_formado();
  sem_cond.conditions.clear();
  check(bvp_shooting(sem_cond).failure == FailureKind::InvalidArgument &&
            same_reason(bvp_shooting(sem_cond).reason, FailureDetail::MissingBoundaryConditions),
        "sem condicao de contorno => InvalidArgument \"missing_boundary_conditions\" (problema sub-determinado)");
  BvpProblem componente_ruim = bvp_formado();
  componente_ruim.conditions[0].component = 9;
  check(bvp_shooting(componente_ruim).failure == FailureKind::InvalidArgument &&
            same_reason(bvp_shooting(componente_ruim).reason, FailureDetail::ComponentOutOfRange),
        "componente fora de unknowns => InvalidArgument \"component_out_of_range\"");
  BvpProblem valor_nulo = bvp_formado();
  valor_nulo.conditions[0].at_end = Expression();
  check(bvp_shooting(valor_nulo).failure == FailureKind::InvalidArgument &&
            same_reason(bvp_shooting(valor_nulo).reason, FailureDetail::NullBoundaryValue),
        "valor de borda nulo => InvalidArgument \"null_boundary_value\"");
  BvpProblem borda_simbolica = bvp_formado();
  borda_simbolica.interval = OdeRange{number(0), X()};
  check(bvp_shooting(borda_simbolica).failure == FailureKind::InvalidArgument &&
            same_reason(bvp_shooting(borda_simbolica).reason, FailureDetail::NonRationalIntervalBounds),
        "borda nao-racional => InvalidArgument \"non_rational_interval_bounds\"");
  BvpProblem sem_sistema;
  check(bvp_shooting(sem_sistema).failure == FailureKind::InvalidArgument &&
            same_reason(bvp_shooting(sem_sistema).reason, FailureDetail::SystemWithoutUnknowns),
        "sistema vazio => InvalidArgument \"system_without_unknowns\"");
}

// --- GRUPO 4: rigidez — recusa namenada --------------------------------------------------------

// Por que: "stiff" sem espectro eh OPINIAO. O pino fixa que a face devolve opcionais VAZIOS e
// `stiff_declared=false`: ausencia declarada, nao zeros plausiveis nem bool achista.
void test_rigidez_nao_declara_sem_medicao() {
  const StiffnessDiagnosis out = stiffness_diagnosis(rotation_system(), OdeRange{number(0), number(1)});
  check(out.failure == FailureKind::NotProven &&
            out.refusal == OdeAdvancedRefusal::StiffnessMeasureNotImplemented,
        "rigidez recusa por capacidade: FailureKind::NotProven + refusal tipado (EDO-005 HOLD sob prioridade-TAMANHO)");
  check(out.refusal == ode_advanced_absence_reason(OdeAdvancedFace::StiffnessDiagnosis),
        "rigidez carrega o motivo canonico da face de stiffness");
  check(out.fastest_scale.has_value() == false && out.slowest_scale.has_value() == false &&
            out.ratio_estimate.has_value() == false && out.sampled_nodes == 0 && !out.stiff_declared,
        "escalas opcionais vazias, zero nos amostrados, stiff_declared=false — ausencia, nao palpite");
  check(!out.resolved(), "resolved() falso: sem medicao nao ha veredito de rigidez alegavel");
}

void test_rigidez_portas_de_validacao() {
  OdeSystem sem_equacoes;
  sem_equacoes.unknowns = {symbol("y")};
  sem_equacoes.variable = X();
  check(stiffness_diagnosis(sem_equacoes, OdeRange{number(0), number(1)}).failure == FailureKind::InvalidArgument &&
            same_reason(stiffness_diagnosis(sem_equacoes, OdeRange{number(0), number(1)}).reason, FailureDetail::SystemWithoutUnknowns),
        "sistema sem equacoes => InvalidArgument \"system_without_unknowns\"");
  OdeSystem sem_variavel = rotation_system();
  sem_variavel.variable = Expression();
  // REVIEW(contract)[LIKELY]: stiffness_diagnosis(sem_variavel / symbolic bound) -> only reason checked, not failure; expected failure==InvalidArgument too (reason alone could accompany another failure kind).
  check(same_reason(stiffness_diagnosis(sem_variavel, OdeRange{number(0), number(1)}).reason, FailureDetail::SystemWithoutVariable),
        "sistema sem variavel => InvalidArgument \"system_without_variable\"");
  check(same_reason(stiffness_diagnosis(rotation_system(), OdeRange{number(0), X()}).reason, FailureDetail::NonRationalIntervalBounds),
        "intervalo com borda simbolica => InvalidArgument \"non_rational_interval_bounds\"");
}

// --- GRUPO 5: jacobiana — recusa namenada ------------------------------------------------------

// Por que: `components` reflete o tamanho de estado DECLARADO (informacao gratuita e verdadeira do
// sistema), enquanto `rows` continua vazio. Separação importante: declarar o que o chamador pediu nao
// eh publicar calculo — e pinar os dois impede que alguém preencha linhas sem corpo.
void test_jacobiana_declara_tamanho_mas_publica_nada() {
  const JacobianOutcome out = ode_jacobian(rotation_system());
  check(out.components == 2, "jacobiana declara o tamanho de estado lido do sistema (2 componentes)");
  check(out.rows.empty() && !out.complete(),
        "zero linhas publicadas e complete()==false — nada foi diferenciado");
  check(out.failure == FailureKind::NotProven &&
            out.refusal == OdeAdvancedRefusal::JacobianNotImplemented &&
            out.refusal == ode_advanced_absence_reason(OdeAdvancedFace::AutomaticJacobian),
        "jacobiana recusa por capacidade ausente com o motivo canonico da face (ROAD-012)");
  check(out.status == NumericStatus::NotConverged, "status permanece ausencia explicita (NotConverged)");
}

void test_jacobiana_portas_de_validacao() {
  const JacobianOutcome sem = ode_jacobian(OdeSystem{});
  check(sem.failure == FailureKind::InvalidArgument && same_reason(sem.reason, FailureDetail::SystemWithoutUnknowns),
        "sistema vazio => InvalidArgument \"system_without_unknowns\"");
  OdeSystem sem_variavel = rotation_system();
  sem_variavel.variable = Expression();
  check(same_reason(ode_jacobian(sem_variavel).reason, FailureDetail::SystemWithoutVariable),
        "sistema sem variavel => InvalidArgument \"system_without_variable\"");
}

// --- GRUPO 6: fatos EXISTENTES pinados pela triagem --------------------------------------------

// Por que: o roadmap pede Euler implicito/BDF/Rosenbrock. Hoje `n_ode_solve` RECUSA esses slots
// com ausencia estruturada (NUM-03 method-honesty: rodar RK4 rotulado de BDF seria fingir integracao).
// Este pino congela esse fato — a face nova de rigidez nao o reabre nem o contradiz.
void test_slots_stiff_recusam_com_ausencia() {
  const OdeSystem system = scalar_decay();
  const OdeRange range{number(0), number(1)};
  OdeOptions bdf = forward_unit();
  bdf.method = OdeMethod::BDF;
  const OdeSolution out_bdf = n_ode_solve(system, range, bdf);
  check(out_bdf.failure == FailureKind::NotSupported && out_bdf.status == NumericStatus::NotConverged &&
            out_bdf.branches.empty(),
        "slot BDF recusa com ausencia estruturada (NotSupported/NotConverged/sem branches) — EDO-005 pendente");
  OdeOptions implicito = forward_unit();
  implicito.method = OdeMethod::ImplicitRungeKutta;
  const OdeSolution out_imp = n_ode_solve(system, range, implicito);
  check(out_imp.failure == FailureKind::NotSupported && out_imp.branches.empty(),
        "slot implicito de Runge-Kutta tambem recusa com ausencia — nenhum metodo fantasma roda");
  OdeOptions extrap = forward_unit();
  extrap.method = OdeMethod::Extrapolation;
  const OdeSolution out_ext = n_ode_solve(system, range, extrap);
  check(out_ext.failure == FailureKind::NotSupported && out_ext.branches.empty(),
        "slot de extrapolacao recusa com ausencia — promessa de metodo exige metodo");
}

// Por que: controle POSITIVO da mesma porta. Sem ele, a recusa acima poderia ser uma muralha generica
// que barra tudo — o discriminador prova que o machinery vive e so os slots sem corpo e que recusam.
void test_metodos_com_corpo_integram() {
  const OdeSystem system = scalar_decay();
  const OdeRange range{number(0), number(1)};
  const OdeSolution explicito = n_ode_solve(system, range, forward_unit());
  check(explicito.failure == FailureKind::None && explicito.status == NumericStatus::Converged,
        "controle: ExplicitRungeKutta (RK4 classico) CONVERGE — a recusa dos slots stiff nao e muralha");
  check(!explicito.branches.empty() && explicito.reached == Rational(1),
        "controle: RK4 alcanca a borda direita (reached == 1) e devolve a branch da trajetoria");
  OdeOptions adaptativo = forward_unit();
  adaptativo.method = OdeMethod::AdaptiveRungeKutta;
  adaptativo.abs_tol = Rational(1, 1000000000);   // 1e-9: tolerancia explicita por chamada (EDO-001)
  adaptativo.rel_tol = Rational(1, 1000000000);
  const OdeSolution dp = n_ode_solve(system, range, adaptativo);
  check(dp.failure == FailureKind::None && dp.status == NumericStatus::Converged,
        "controle: AdaptiveRungeKutta (Dormand–Prince 5(4)) CONVERGE com tolerancias declaradas");
}

// Por que: densidade (EDO-004) e integracao para tras (§5 do roadmap) sao capacidades JA EXISTENTES.
// Piná-las aqui custa duas assercoes e impede que o crescimento das faces novas apague o que funciona.
void test_denso_output_e_marcha_para_tras() {
  const OdeSystem system = scalar_decay();
  const OdeSolution out = n_ode_solve(system, OdeRange{number(0), number(1)}, forward_unit());
  // REVIEW(defect)[LIKELY]: n_ode_solve returns branches empty -> branches.front() is UB before any status check; expected guard !branches.empty() first (as the BDF component helpers do).
  const Interpolant& linha = out.branches.front();
  check(linha.nodes.size() >= 2 && linha.derivs.size() == 1 && linha.derivs[0].size() == linha.nodes.size(),
        "EDO-004: linha DENSE existe (derivadas nodais alinhadas aos nos) — dense output ja entregue");
  // Ponto STRICTAMENTE INTERIOR a um passo: 3/20 = 0,15 nao é nó da grade de passo 1/10 usada
  // acima. Em um nó o denso output devolveria o próprio nó e a comparacao com a corda seria vazia.
  const Rational ponto(3, 20);
  std::size_t index = 0;
  bool interno_a_passo = false;
  for (; index + 1 < linha.nodes.size(); ++index)
    if (linha.nodes[index] < ponto && ponto < linha.nodes[index + 1]) {
      interno_a_passo = true;
      break;
    }
  check(interno_a_passo, "pre-condicao: existe um passo cuja abertura estrita contém x = 3/20");
  const Approximation dentro = value_of(interpolate(linha, 0, ponto));
  // CONTROLE interno da mesma porta: a MESMA trajetoria com `derivs` limpo cai no fallback historico
  // (corda linear). Comparar as duas rotas prova qual delas de fato rodou — sem tocar em aritmetica
  // interna nem inventar tolerancia: e comparacao EXATA entre dois racionais.
  Interpolant so_corda = linha;
  so_corda.derivs.clear();
  const Approximation corda = value_of(interpolate(so_corda, 0, ponto));
  check(dentro.bound == BoundKind::Unknown && dentro.error.is_negative() == false,
        "denso output devolve valor com rastreio Unknown e erro nao-negativo (sem modelo proprio de resto)");
  check(dentro.value != corda.value,
        "Medido: a rota DENSE (hermitica cubica, EDO-004) NAO coincide com a corda linear do mesmo par"
        " de nos — o fallback historico continua vivo, mas nao e o que roda aqui");
  // Integracao para tras: ancora na borda DIREITA caminha em direcao negativa ate a esquerda.
  OdeSystem reverso = scalar_decay();
  reverso.conditions = {cond_equal(custom_function(symbol("y").symbol_identity(), {number(1)}), number(2))};   // y(1) = 2
  const OdeSolution atras = n_ode_solve(reverso, OdeRange{number(0), number(1)}, forward_unit());
  check(atras.failure == FailureKind::None && atras.status == NumericStatus::Converged &&
            atras.reached == Rational(0),
        "integracao para tras: ancora em x=1 marcha ate reached == 0 (direcao -1 ja suportada)");
  // Valor na borda de destino: y(0) = 2·e^2 (de y(1)=2 e y'=-2y). Sem este pin, um
  // valor errado na marcha para trás passaria com failure/status/reached corretos.
  if (!atras.branches.empty()) {
    const Rational y0 = value_of(interpolate(atras.branches.front(), 0, Rational(0))).value;
    const double got = NumericValue(y0).to_double().value_or(-1.0);
    check(std::fabs(got - 2.0 * std::exp(2.0)) < 0.01,
          "integracao para tras: y(0) ~= 2e^2 (h=1/10, probe 14.777...)");
  } else {
    check(false, "integracao para tras: branch ausente para ler y(0)");
  }
}

// --- GRUPO 7: métodos explícitos de baixa ordem (L-ODE-NUM) ------------------------------------

OdeSystem growth_system() {   // y'(x) = y(x), y(0) = 1  ⇒ y(1) = e
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}), custom_function(y.symbol_identity(), {X()}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(1))};
  system.unknowns = {y};
  system.variable = X();
  return system;
}

// e truncado a 15 casas (2718281828459045/10^15): erro de truncatura ~1e-16, muito abaixo do
// erro global medido em qualquer grade pinada aqui (h >= 1/16), logo não contamina os comparadores.
const Rational GT_E(2718281828459045LL, 1000000000000000LL);

// Erro absoluto EXATO |valor - e| como Rational (produto cruzado em Integer, sem double).
Rational low_order_error(const Rational& value) {
  Integer diff = value.numerator() * GT_E.denominator() - GT_E.numerator() * value.denominator();
  if (diff.is_negative()) diff = -diff;
  return Rational(diff, value.denominator() * GT_E.denominator());
}

Rational low_order_final(OdeMethod method, long long denom) {
  OdeOptions options;
  options.method = method;
  options.starting_step = Rational(1, denom);
  const OdeSolution out = n_ode_solve(growth_system(), OdeRange{number(0), number(1)}, options);
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            out.reached == Rational(1) && out.steps == denom,
        "baixo-ordem converge e atinge x=1 em exatamente `denom` passos fixos");
  // REVIEW(defect)[LIKELY]: low_order_final(...) with a failing solve -> branches.front() is UB (check only records failure); expected empty guard like bdf1_component_value / rosenbrock_component_value.
  return value_of(interpolate(out.branches.front(), 0, Rational(1))).value;
}

// Por que: cada método novo precisa ser um CORPO real (não RK4 rotulado): o erro global em
// y'=y tem de diminuir ESTRITAMENTE ao refinar o passo — comportamento de ordem 1/2/2/3.
void test_metodos_baixa_ordem_convergem_para_e() {
  const std::pair<OdeMethod, const char*> methods[] = {{OdeMethod::Euler, "euler"},
                                                       {OdeMethod::Heun, "heun"},
                                                       {OdeMethod::RK2, "rk2"},
                                                       {OdeMethod::RK3, "rk3"}};
  for (const auto& [method, name] : methods) {
    check(std::string(ode_method_name(method)) == name, "nome diagnóstico do método de baixa ordem");
    Rational previous;
    bool first = true;
    for (const long long denom : {2LL, 4LL, 8LL, 16LL}) {
      const Rational error = low_order_error(low_order_final(method, denom));
      check(error > Rational(0), "erro estritamente positivo (método de baixa ordem não é exato)");
      // REVIEW(contract)[LIKELY]: low-order convergence asserts only error>0 and strict decrease vs GT e, with no absolute bound; expected an absolute |y(1)-e| bound at denom=16 (a method converging to a wrong limit can still decrease).
      if (!first) check(error < previous, "erro diminui estritamente ao refinar o passo");
      previous = error;
      first = false;
    }
  }
}

// Por que: ordem maior tem de aparecer no MEDIDO, não só na tabela: a mesmo h, Heun e RK3
// (ordens 2 e 3) batem Euler (ordem 1), e RK3 bate Heun — se RK3 rodasse a tabela de RK2,
// este pino quebraria.
void test_metodos_baixa_ordem_ordem_relativa() {
  for (const long long denom : {2LL, 4LL}) {
    const Rational euler = low_order_error(low_order_final(OdeMethod::Euler, denom));
    const Rational heun = low_order_error(low_order_final(OdeMethod::Heun, denom));
    const Rational rk2 = low_order_error(low_order_final(OdeMethod::RK2, denom));
    const Rational rk3 = low_order_error(low_order_final(OdeMethod::RK3, denom));
    check(heun < euler && rk3 < euler, "Heun/RK3 mais precisos que Euler ao mesmo passo");
    // REVIEW(unhandled)[LIKELY]: relative-order checks omit rk2 vs heun and rk3 vs rk2 -> RK3-as-RK2 or RK2-as-Heun implementations can pass; expected pairwise comparisons at the same h.
    check(rk2 < euler, "RK2 (ponto médio, ordem 2) mais preciso que Euler ao mesmo passo");
    check(rk3 < heun, "RK3 (ordem 3) mais preciso que Heun (ordem 2) ao mesmo passo");
  }
}

// Por que: fora dos nos nao ha extrapolacao silenciosa — `interpolate` devolve Result com
// recusa tipada (InvalidArgument), nunca lanca. As checagens usam ok()/error_of(), como em
// test_base_interpolate_component_0_based: EXPECT_REJECT descartaria a expressao e sempre passaria.
void test_extrapolacao_fora_dos_nos_e_recusada() {
  const OdeSolution out = n_ode_solve(scalar_decay(), OdeRange{number(0), number(1)}, forward_unit());
  if (out.branches.empty()) {
    check(false, "pre-condicao do pino de recusa: solve sem branches para delimitar dominio");
    return;
  }
  const Interpolant& linha = out.branches.front();
  check(linha.nodes.size() >= 2, "pre-condicao do pino de recusa: a trajetoria tem nos para delimitar dominio");
  check(!ok(interpolate(linha, 0, Rational(2))) &&
            error_of(interpolate(linha, 0, Rational(2))).kind == FailureKind::InvalidArgument,
        "ponto fora do dominio dos nos: recusa InvalidArgument (extrapolacao silenciosa e proibida)");
  check(!ok(interpolate(linha, 5, Rational(1, 2))) &&
            error_of(interpolate(linha, 5, Rational(1, 2))).kind == FailureKind::InvalidArgument,
        "componente fora do alcance: recusa InvalidArgument — indíce invalido nao devolve zero mudo");
  const Interpolant sem_nos;
  check(!ok(interpolate(sem_nos, 0, Rational(0))) &&
            error_of(interpolate(sem_nos, 0, Rational(0))).kind == FailureKind::InvalidArgument,
        "interpolante sem nos: recusa InvalidArgument — ausencia afirmada, nunca corda sobre nada");
}

// --- GRUPO 8: BDF1 — Euler implícito (L-ODE-NUM/BDF1) ---------------------------------------

OdeSystem decay_minus_one_system() {   // y'(x) = -y(x), y(0) = 1  ⇒  y(t) = e^{-t}
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}), mul({number(-1), custom_function(y.symbol_identity(), {X()})}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(1))};
  system.unknowns = {y};
  system.variable = X();
  return system;
}

OdeSystem blowup_system() {   // y'(x) = y(x)^2, y(0) = 1  ⇒  y(t) = 1/(1-t): blow-up finito em t = 1
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}),
                                 mul({custom_function(y.symbol_identity(), {X()}),
                                      custom_function(y.symbol_identity(), {X()})}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(1))};
  system.unknowns = {y};
  system.variable = X();
  return system;
}

// Constantes truncadas a 16 casas: erro de truncatura ~1e-17, abaixo do erro global de
// qualquer grade pinada aqui (h >= 1/32), logo não contamina os comparadores.
const Rational GT_E_MINUS_1(3678794411714423LL, 10000000000000000LL);    // e^{-1}
const Rational GT_COS_1(5403023058681397LL, 10000000000000000LL);        // cos(1)
const Rational GT_SIN_1(8414709848078965LL, 10000000000000000LL);        // sin(1)

// Erro absoluto EXATO |valor - alvo| como Rational (produto cruzado em Integer, sem double).
Rational absolute_rational_diff(const Rational& value, const Rational& target) {
  Integer diff = value.numerator() * target.denominator() - target.numerator() * value.denominator();
  if (diff.is_negative()) diff = -diff;
  return Rational(diff, value.denominator() * target.denominator());
}

// value < (num/den)·base, por produto cruzado exato em Integer (Rational não tem operador *).
bool less_than_fraction(const Rational& value, const Rational& base, long long num, long long den) {
  const Integer left = value.numerator() * base.denominator() * Integer(den);
  const Integer right = base.numerator() * value.denominator() * Integer(num);
  return left < right;
}

// value > (num/den)·base, por produto cruzado exato em Integer.
bool greater_than_fraction(const Rational& value, const Rational& base, long long num, long long den) {
  const Integer left = value.numerator() * base.denominator() * Integer(den);
  const Integer right = base.numerator() * value.denominator() * Integer(num);
  return left > right;
}

// Valor de `component` em x = 1 para BDF1 com `denom` passos fixos; o check de convergência
// fica aqui para nenhuma chamada ler trajetória sem antes ler o canal de falha.
Rational bdf1_component_value(const OdeSystem& system, long long denom, long long component) {
  OdeOptions options;
  options.method = OdeMethod::BDF1;
  options.starting_step = Rational(1, denom);
  const OdeSolution out = n_ode_solve(system, OdeRange{number(0), number(1)}, options);
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            out.reached == Rational(1) && out.steps == denom && !out.branches.empty(),
        "BDF1 converge e atinge x=1 em exatamente `denom` passos fixos");
  if (out.branches.empty()) return Rational(0);
  return value_of(interpolate(out.branches.front(), component, Rational(1))).value;
}

Rational bdf1_error(const OdeSystem& system, const Rational& target, long long denom) {
  return absolute_rational_diff(bdf1_component_value(system, denom, 0), target);
}

// Por que: decaimento linear é o caso em que o Newton de BDF1 resolve em um passo (resíduo
// linear), mas a precisão GLOBAL é a do método (ordem 1): a tolerância aceitável tem de
// apertar junto com h. As faixas abaixo são as do valor medido (1/(1+h))^n vs e^{-1}.
void test_bdf1_decay_tolerancia_decresce_com_h() {
  check(std::string(ode_method_name(OdeMethod::BDF1)) == "bdf1", "nome diagnóstico do BDF1");
  const long long denoms[] = {2, 4, 8, 16};
  const Rational tolerances[] = {Rational(1, 10), Rational(1, 20), Rational(1, 32), Rational(1, 64)};
  Rational previous;
  bool first = true;
  for (std::size_t i = 0; i < 4; ++i) {
    const Rational error = bdf1_error(decay_minus_one_system(), GT_E_MINUS_1, denoms[i]);
    check(error > Rational(0), "BDF1 não é exato em y'=-y: erro estritamente positivo");
    check(error < tolerances[i], "erro do BDF1 em y'=-y dentro da tolerância decrescente com h");
    if (!first) check(error < previous, "erro do BDF1 diminui estritamente ao refinar o passo");
    previous = error;
    first = false;
  }
}

// Por que: ordem 1 é afirmação MEDIDA, não tabela. Ao halvar h, um método de ordem 1 tem
// erro(h/2)/erro(h) → 1/2; ordem 2 daria ~1/4 e estagnação ~1. A faixa (1/3, 2/3) exclui
// os dois vizinhos e piná-la aqui faz a ordem 1 ser verificável pela suíte.
void test_bdf1_primeira_ordem_ao_halvar_h() {
  const long long denoms[] = {4, 8, 16, 32};
  Rational previous;
  bool first = true;
  for (std::size_t i = 0; i < 4; ++i) {
    const Rational error = bdf1_error(decay_minus_one_system(), GT_E_MINUS_1, denoms[i]);
    if (!first) {
      check(less_than_fraction(error, previous, 2, 3), "halvar h corta o erro do BDF1 para menos de 2/3");
      check(greater_than_fraction(error, previous, 1, 3), "halvar h não corta o erro para menos de 1/3 (não é ordem >= 2)");
    }
    previous = error;
    first = false;
  }
}

// Por que: dimensão > 1 é parte do contrato herdado (mesmo `prepare_walk`/dimensão dos
// explícitos). rotation_system() é y'' = -y em forma de primeira ordem (x' = y, y' = -x),
// com x(1) = cos(1) e y(1) = -sin(1): o sistema 2×2 de Newton tem de fechar nas duas
// componentes, não só na primeira.
void test_bdf1_oscilador_2d() {
  const Rational x32 = bdf1_component_value(rotation_system(), 32, 0);
  const Rational y32 = bdf1_component_value(rotation_system(), 32, 1);
  const Rational neg_sin_1(-8414709848078965LL, 10000000000000000LL);
  check(absolute_rational_diff(x32, GT_COS_1) < Rational(1, 50),
        "BDF1 no oscilador: x(1) dentro de 1/50 de cos(1) com h = 1/32");
  check(absolute_rational_diff(y32, neg_sin_1) < Rational(1, 50),
        "BDF1 no oscilador: y(1) dentro de 1/50 de -sin(1) com h = 1/32");
  check(absolute_rational_diff(bdf1_component_value(rotation_system(), 32, 0), GT_COS_1) <
            absolute_rational_diff(bdf1_component_value(rotation_system(), 16, 0), GT_COS_1),
        "BDF1 no oscilador: erro em x(1) diminui ao halvar h de 1/16 para 1/32");
  check(absolute_rational_diff(bdf1_component_value(rotation_system(), 32, 1), neg_sin_1) <
            absolute_rational_diff(bdf1_component_value(rotation_system(), 16, 1), neg_sin_1),
        "BDF1 no oscilador: erro em y(1) diminui ao halvar h de 1/16 para 1/32");
}

// Por que: y' = y^2 explode em t = 1; a equação de BDF1 (h·y^2 - y + y_n = 0) perde a
// raiz real quando y_n > 1/(4h), então o Newton não tem para onde convergir. O contrato é
// recusa NOMEADA e sem trajetória parcial — não divergência silenciosa nem loop infinito
// (teto de Newton por passo + teto de passos tornam o retorno em tempo limitado).
void test_bdf1_blowup_recusa_nomeada() {
  for (const long long denom : {10LL, 20LL}) {
    OdeOptions options;
    options.method = OdeMethod::BDF1;
    options.starting_step = Rational(1, denom);
    const OdeSolution out = n_ode_solve(blowup_system(), OdeRange{number(0), number(1)}, options);
    check(!out.converged() && out.status == NumericStatus::NotConverged &&
              out.failure == FailureKind::ResourceLimit,
          "BDF1 em y'=y^2 recusa por não-convergência de Newton: NotConverged/ResourceLimit");
    check(out.branches.empty() && out.reached < Rational(1),
          "BDF1 em blow-up não publica trajetória parcial: branches vazio e reached < 1");
  }
}

// Regressão (rk4_one_step): a derivada nodal direita é reamostrada em (t+h,
// estado final), não o estágio k4 (amostrado em y + h·k3). Para y'=-y, h=1/10,
// a derivada no nó 1/10 deve ser -y(1/10) (erro de digitalização ~1e-15),
// não o k4 medido (-0,90475 vs verdadeiro -0,904837, diferença ~9e-5).
void test_rk4_derivada_nodal_reamostrada() {
  const OdeSolution out = n_ode_solve(decay_minus_one_system(), OdeRange{number(0), number(1)},
                                      forward_unit());
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            !out.branches.empty(),
        "regressão RK4: marcha converge com branch para derivada nodal");
  if (out.branches.empty() || out.branches.front().nodes.size() < 2 ||
      out.branches.front().derivs.empty() || out.branches.front().derivs[0].size() < 2)
    return;
  const Interpolant& linha = out.branches.front();
  check(linha.nodes[1] == Rational(1, 10) && linha.derivs[0].size() == linha.nodes.size(),
        "regressão RK4: segundo nó é 1/10 com derivada nodal alinhada");
  const Rational derivada = linha.derivs[0][1].value;
  const Rational valor_no = linha.values[0][1].value;
  check(absolute_rational_diff(derivada, Rational{-valor_no.numerator(), valor_no.denominator()}) <
            Rational(1, 1000000000000),
        "regressão RK4: derivada no nó 1/10 é -y(1/10) (reamostrada no estado final)");
}

// Regressão (BDF2/BDF3 não-uniformes): [0, 1.05] com passo 1/10 termina num
// passo aparado de 0.05. O erro em 1.05 deve ser da mesma ordem do erro
// uniforme h=1/10 em x=1 (razão < 2), não o ~3x medido quando o resíduo
// usava o passo corrente nas duas/três janelas.
const Rational GT_E_MINUS_1_05(34993774911115535LL, 100000000000000000LL);   // e^{-1.05}
Rational bdf_value_at_hi(OdeMethod method, const Rational& hi, long long denom) {
  OdeOptions options;
  options.method = method;
  options.starting_step = Rational(1, denom);
  const OdeSolution out = n_ode_solve(
      decay_minus_one_system(), OdeRange{number(0), rational(hi.numerator(), hi.denominator())}, options);
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            out.reached == hi && !out.branches.empty(),
        "regressão BDF aparado: marcha atinge a borda aparada com branch");
  if (out.branches.empty()) return Rational(0);
  return value_of(interpolate(out.branches.front(), 0, hi)).value;
}

void test_bdf2_passo_aparado_nao_uniforme() {
  const OdeSolution trimmed = n_ode_solve(
      decay_minus_one_system(), OdeRange{number(0), rational(21, 20)},
      [] {
        OdeOptions o;
        o.method = OdeMethod::BDF2;
        o.starting_step = Rational(1, 10);
        return o;
      }());
  check(trimmed.failure == FailureKind::None && trimmed.status == NumericStatus::Converged &&
            trimmed.reached == Rational(21, 20) && trimmed.steps == 11 &&
            !trimmed.branches.empty(),
        "regressão BDF2: [0,1.05] h=1/10 converge em 11 passos (10 de 0.1 + 0.05 aparado)");
  const Rational err_uniform = absolute_rational_diff(bdf_value_at_hi(OdeMethod::BDF2, Rational(1), 10),
                                                      GT_E_MINUS_1);
  const Rational err_trimmed = absolute_rational_diff(
      bdf_value_at_hi(OdeMethod::BDF2, Rational(21, 20), 10), GT_E_MINUS_1_05);
  check(err_uniform > Rational(0) && less_than_fraction(err_trimmed, err_uniform, 2, 1),
        "regressão BDF2: erro no passo aparado 1.05 é da ordem do uniforme h=1/10 em x=1 (não ~3x)");
}

void test_bdf3_passo_aparado_nao_uniforme() {
  const OdeSolution trimmed = n_ode_solve(
      decay_minus_one_system(), OdeRange{number(0), rational(21, 20)},
      [] {
        OdeOptions o;
        o.method = OdeMethod::BDF3;
        o.starting_step = Rational(1, 10);
        return o;
      }());
  check(trimmed.failure == FailureKind::None && trimmed.status == NumericStatus::Converged &&
            trimmed.reached == Rational(21, 20) && trimmed.steps == 11 &&
            !trimmed.branches.empty(),
        "regressão BDF3: [0,1.05] h=1/10 converge em 11 passos (10 de 0.1 + 0.05 aparado)");
  const Rational err_uniform = absolute_rational_diff(bdf_value_at_hi(OdeMethod::BDF3, Rational(1), 10),
                                                      GT_E_MINUS_1);
  const Rational err_trimmed = absolute_rational_diff(
      bdf_value_at_hi(OdeMethod::BDF3, Rational(21, 20), 10), GT_E_MINUS_1_05);
  check(err_uniform > Rational(0) && less_than_fraction(err_trimmed, err_uniform, 2, 1),
        "regressão BDF3: erro no passo aparado 1.05 é da ordem do uniforme h=1/10 em x=1 (não ~3x)");
}

// --- GRUPO 9: BDF2 — dois passos, ordem 2 (L-ODE-NUM/BDF2) -------------------------------

// Valor de `component` em x = 1 para BDF2 com `denom` passos fixos; o check de convergência
// fica aqui para nenhuma chamada ler trajetória sem antes ler o canal de falha.
Rational bdf2_component_value(const OdeSystem& system, long long denom, long long component) {
  OdeOptions options;
  options.method = OdeMethod::BDF2;
  options.starting_step = Rational(1, denom);
  const OdeSolution out = n_ode_solve(system, OdeRange{number(0), number(1)}, options);
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            out.reached == Rational(1) && out.steps == denom && !out.branches.empty(),
        "BDF2 converge e atinge x=1 em exatamente `denom` passos fixos");
  if (out.branches.empty()) return Rational(0);
  return value_of(interpolate(out.branches.front(), component, Rational(1))).value;
}

Rational bdf2_error(const OdeSystem& system, const Rational& target, long long denom) {
  return absolute_rational_diff(bdf2_component_value(system, denom, 0), target);
}

// Por que: ordem 2 é afirmação MEDIDA, não tabela. Ao halvar h, um método de ordem 2 tem
// erro(h/2)/erro(h) → 1/4; ordem 1 daria ~1/2 e estagnação ~1. A faixa (1/5, 1/3) exclui
// os dois vizinhos e piná-la aqui faz a ordem 2 ser verificável pela suíte (a faixa também
// admite o efeito de startup BDF1, de erro local O(h^2) num único passo, que decae junto
// com h e não muda a taxa assintótica).
void test_bdf2_segunda_ordem_ao_halvar_h() {
  check(std::string(ode_method_name(OdeMethod::BDF2)) == "bdf2", "nome diagnóstico do BDF2");
  const long long denoms[] = {8, 16, 32, 64};
  Rational previous;
  bool first = true;
  for (std::size_t i = 0; i < 4; ++i) {
    const Rational error = bdf2_error(decay_minus_one_system(), GT_E_MINUS_1, denoms[i]);
    // REVIEW(contract)[LIKELY]: BDF2/BDF3 order tests assert only halving ratios and error>0, no absolute |value-GT| bound; expected an absolute tolerance like the BDF1 decay table (wrong-limit methods with correct ratio pass).
    check(error > Rational(0), "BDF2 não é exato em y'=-y: erro estritamente positivo");
    if (!first) {
      check(less_than_fraction(error, previous, 1, 3), "halvar h corta o erro do BDF2 para menos de 1/3");
      check(greater_than_fraction(error, previous, 1, 5), "halvar h não corta o erro do BDF2 para menos de 1/5 (não é ordem >= 3)");
    }
    previous = error;
    first = false;
  }
}

// Por que: dimensão > 1 e a fórmula de dois passos precisam fechar nas duas componentes
// do sistema 2×2 de Newton. rotation_system() é y'' = -y em forma de primeira ordem
// (x' = y, y' = -x), com x(1) = cos(1) e y(1) = -sin(1).
void test_bdf2_oscilador_2d() {
  const Rational x32 = bdf2_component_value(rotation_system(), 32, 0);
  const Rational y32 = bdf2_component_value(rotation_system(), 32, 1);
  const Rational neg_sin_1(-8414709848078965LL, 10000000000000000LL);
  check(absolute_rational_diff(x32, GT_COS_1) < Rational(1, 50),
        "BDF2 no oscilador: x(1) dentro de 1/50 de cos(1) com h = 1/32");
  check(absolute_rational_diff(y32, neg_sin_1) < Rational(1, 50),
        "BDF2 no oscilador: y(1) dentro de 1/50 de -sin(1) com h = 1/32");
  check(absolute_rational_diff(bdf2_component_value(rotation_system(), 64, 0), GT_COS_1) <
            absolute_rational_diff(bdf2_component_value(rotation_system(), 32, 0), GT_COS_1),
        "BDF2 no oscilador: erro em x(1) diminui ao halvar h de 1/32 para 1/64");
  check(absolute_rational_diff(bdf2_component_value(rotation_system(), 64, 1), neg_sin_1) <
            absolute_rational_diff(bdf2_component_value(rotation_system(), 32, 1), neg_sin_1),
        "BDF2 no oscilador: erro em y(1) diminui ao halvar h de 1/32 para 1/64");
}

// Por que: y' = y^2 explode em t = 1; a equação do BDF2 perde a raiz real quando o
// discriminante 9 − 8h(4·y_n − y_{n−1}) fica negativo, então o Newton não tem para onde
// convergir. O contrato é recusa NOMEADA e sem trajetória parcial — não divergência
// silenciosa nem loop infinito (teto de Newton por passo + teto de passos).
void test_bdf2_blowup_recusa_nomeada() {
  for (const long long denom : {10LL, 20LL}) {
    OdeOptions options;
    options.method = OdeMethod::BDF2;
    options.starting_step = Rational(1, denom);
    const OdeSolution out = n_ode_solve(blowup_system(), OdeRange{number(0), number(1)}, options);
    check(!out.converged() && out.status == NumericStatus::NotConverged &&
              out.failure == FailureKind::ResourceLimit,
          "BDF2 em y'=y^2 recusa por não-convergência de Newton: NotConverged/ResourceLimit");
    check(out.branches.empty() && out.reached < Rational(1),
          "BDF2 em blow-up não publica trajetória parcial: branches vazio e reached < 1");
  }
}

// --- GRUPO 10: BDF3 — três passos, ordem 3 da fórmula (L-ODE-NUM/BDF3) ---------------------

// Valor de `component` em x = 1 para BDF3 com `denom` passos fixos; o check de convergência
// fica aqui para nenhuma chamada ler trajetória sem antes ler o canal de falha.
Rational bdf3_component_value(const OdeSystem& system, long long denom, long long component) {
  OdeOptions options;
  options.method = OdeMethod::BDF3;
  options.starting_step = Rational(1, denom);
  const OdeSolution out = n_ode_solve(system, OdeRange{number(0), number(1)}, options);
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            out.reached == Rational(1) && out.steps == denom && !out.branches.empty(),
        "BDF3 converge e atinge x=1 em exatamente `denom` passos fixos");
  if (out.branches.empty()) return Rational(0);
  return value_of(interpolate(out.branches.front(), component, Rational(1))).value;
}

Rational bdf3_error(const OdeSystem& system, const Rational& target, long long denom) {
  return absolute_rational_diff(bdf3_component_value(system, denom, 0), target);
}

// Por que: a fórmula de BDF3 é de ordem 3 e o startup RK4 (ordem 4, história com erro
// global O(h^4)) preserva a ordem 3 global. Ao halvar h em y' = -y, as razões de erro
// tendem a 1/8; a faixa (1/10, 1/6) abaixo exclui ordem 2 (~1/4), estagnação (~1) e
// ordem >= 4 (~1/16), tornando a ordem 3 medida verificável pela suíte.
void test_bdf3_terceira_ordem_ao_halvar_h() {
  check(std::string(ode_method_name(OdeMethod::BDF3)) == "bdf3", "nome diagnóstico do BDF3");
  const long long denoms[] = {8, 16, 32, 64};
  Rational previous;
  bool first = true;
  for (std::size_t i = 0; i < 4; ++i) {
    const Rational error = bdf3_error(decay_minus_one_system(), GT_E_MINUS_1, denoms[i]);
    check(error > Rational(0), "BDF3 não é exato em y'=-y: erro estritamente positivo");
    if (!first) {
      check(less_than_fraction(error, previous, 1, 6),
            "halvar h corta o erro do BDF3 para menos de 1/6 (ordem 3: razão -> 1/8)");
      check(greater_than_fraction(error, previous, 1, 10),
            "halvar h não corta o erro do BDF3 para menos de 1/10 (não é ordem >= 4)");
    }
    previous = error;
    first = false;
  }
}

// Por que: dimensão > 1 e a fórmula de três passos precisam fechar nas duas componentes
// do sistema 2×2 de Newton. rotation_system() é y'' = -y em forma de primeira ordem
// (x' = y, y' = -x), com x(1) = cos(1) e y(1) = -sin(1).
void test_bdf3_oscilador_2d() {
  const Rational x32 = bdf3_component_value(rotation_system(), 32, 0);
  const Rational y32 = bdf3_component_value(rotation_system(), 32, 1);
  const Rational neg_sin_1(-8414709848078965LL, 10000000000000000LL);
  check(absolute_rational_diff(x32, GT_COS_1) < Rational(1, 50),
        "BDF3 no oscilador: x(1) dentro de 1/50 de cos(1) com h = 1/32");
  check(absolute_rational_diff(y32, neg_sin_1) < Rational(1, 50),
        "BDF3 no oscilador: y(1) dentro de 1/50 de -sin(1) com h = 1/32");
  check(absolute_rational_diff(bdf3_component_value(rotation_system(), 64, 0), GT_COS_1) <
            absolute_rational_diff(bdf3_component_value(rotation_system(), 32, 0), GT_COS_1),
        "BDF3 no oscilador: erro em x(1) diminui ao halvar h de 1/32 para 1/64");
  check(absolute_rational_diff(bdf3_component_value(rotation_system(), 64, 1), neg_sin_1) <
            absolute_rational_diff(bdf3_component_value(rotation_system(), 32, 1), neg_sin_1),
        "BDF3 no oscilador: erro em y(1) diminui ao halvar h de 1/32 para 1/64");
}

// Por que: y' = y^2 explode em t = 1; a equação do BDF3 perde a raiz real quando o
// discriminante da janela de três passos fica negativo, então o Newton não tem para onde
// convergir. O contrato é recusa NOMEADA e sem trajetória parcial — não divergência
// silenciosa nem loop infinito (teto de Newton por passo + teto de passos).
void test_bdf3_blowup_recusa_nomeada() {
  for (const long long denom : {10LL, 20LL}) {
    OdeOptions options;
    options.method = OdeMethod::BDF3;
    options.starting_step = Rational(1, denom);
    const OdeSolution out = n_ode_solve(blowup_system(), OdeRange{number(0), number(1)}, options);
    check(!out.converged() && out.status == NumericStatus::NotConverged &&
              out.failure == FailureKind::ResourceLimit,
          "BDF3 em y'=y^2 recusa por não-convergência de Newton: NotConverged/ResourceLimit");
    check(out.branches.empty() && out.reached < Rational(1),
          "BDF3 em blow-up não publica trajetória parcial: branches vazio e reached < 1");
  }
}

// --- GRUPO 11: BVP de segunda ordem por shooting (L-ODE-NUM/BVP) ---------------------------
// pi digitalizado a 15 casas: o erro ~2.4e-16 faz cos(b) diferir de -1 por ~3e-32, muito
// abaixo do erro de RK4 em qualquer grade pinada aqui.
const Rational GT_PI(3141592653589793LL, 1000000000000000LL);
Expression pi_expr() { return rational(3141592653589793LL, 1000000000000000LL); }
OdeSystem second_order_bvp_system(const Expression& rhs, const Expression& left_anchor,
                                  const Expression& right_anchor, const Expression& left_value,
                                  const Expression& right_value) {
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {2}), rhs)};
  system.conditions = {
      cond_equal(custom_function(y.symbol_identity(), {left_anchor}), left_value),
      cond_equal(custom_function(y.symbol_identity(), {right_anchor}), right_value)};
  system.unknowns = {y};
  system.variable = X();
  return system;
}
Rational bvp_value(const OdeSystem& system, const OdeRange& range, long long denom,
                   long long component, const Rational& point) {
  SecondOrderBvpOptions options;
  options.starting_step = Rational(1, denom);
  const OdeSolution out = n_ode_solve_bvp(system, range, options);
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            !out.branches.empty(),
        "BVP shooting converge e publica uma branch");
  if (out.branches.empty()) return Rational(0);
  return value_of(interpolate(out.branches.front(), component, point)).value;
}
void test_bvp_cos_tolerancia_decresce_com_h() {
  const Expression y = symbol("y");
  const OdeSystem system = second_order_bvp_system(
      mul({number(-1), custom_function(y.symbol_identity(), {X()})}), number(0), pi_expr(),
      number(1), number(-1));
  const OdeRange range{number(0), pi_expr()};
  // [MEM] Grades {8, 16, 32} bastam para provar convergencia (erro estrito
  // decresce ao halvar h) — medido: 1,6e-6 / 1,0e-7 / 6,6e-9. O denom 128
  // (404 nos x 456 B x 2 trajetorias concorrentes no Newton ~368 KB) estourava
  // o orcamento de 256 KB do ESP32 para uma precisao que nenhum consumidor
  // declara; o teto de precisao aqui e' 1e-7, nao 1e-9.
  const long long denoms[] = {8, 16, 32};
  const Rational tolerances[] = {Rational(1, 100000), Rational(1, 1000000),
                                 Rational(1, 10000000)};
  Rational previous;
  bool first = true;
  for (std::size_t i = 0; i < 3; ++i) {
    const Rational error = absolute_rational_diff(
        bvp_value(system, range, denoms[i], 0, Rational(1)), GT_COS_1);
    check(error > Rational(0), "BVP shooting nao e exato em y''=-y: erro estritamente positivo");
    check(error < tolerances[i], "erro do BVP em cos(1) dentro da tolerancia decrescente com h");
    if (!first) check(error < previous, "erro do BVP em cos(1) diminui ao halvar h");
    previous = error;
    first = false;
  }
  SecondOrderBvpOptions options;
  options.starting_step = Rational(1, 32);
  const OdeSolution out = n_ode_solve_bvp(system, range, options);
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            out.reached == GT_PI && !out.branches.empty() &&
            out.branches.front().values.size() == 2,
        "BVP shooting em cos: atinge b = pi digitalizado com componentes [y, v]");
  if (!out.branches.empty()) {
    check(absolute_rational_diff(
              value_of(interpolate(out.branches.front(), 1, Rational(0))).value, Rational(0)) <
              Rational(1, 100),
          "inclinação inicial encontrada é ~0 (cos t tem y'(0)=0)");
    check(absolute_rational_diff(
              value_of(interpolate(out.branches.front(), 0, GT_PI)).value, Rational(-1)) <
              Rational(1, 100000),
          "borda direita y(b) fecha em -1 dentro da tolerância de shooting");
  }
}
void test_bvp_linear_solucao_t() {
  const OdeSystem system =
      second_order_bvp_system(number(0), number(0), number(1), number(0), number(1));
  const OdeRange range{number(0), number(1)};
  for (const long long denom : {4LL, 8LL, 16LL}) {
    check(absolute_rational_diff(bvp_value(system, range, denom, 0, Rational(1, 2)),
                                 Rational(1, 2)) < Rational(1, 1000000),
          "BVP em y''=0: y(1/2) dentro de 1e-6 de 1/2");
    check(absolute_rational_diff(bvp_value(system, range, denom, 0, Rational(1)), Rational(1)) <
              Rational(1, 1000000),
          "BVP em y''=0: y(1) fecha em 1 dentro de 1e-6");
    check(absolute_rational_diff(bvp_value(system, range, denom, 1, Rational(0)), Rational(1)) <
              Rational(1, 1000),
          "BVP em y''=0: inclinação inicial encontrada é ~1");
  }
}
void test_bvp_y2_recusa_nomeada() {
  const Expression y = symbol("y");
  const OdeSystem system = second_order_bvp_system(
      mul({custom_function(y.symbol_identity(), {X()}),
           custom_function(y.symbol_identity(), {X()})}),
      number(0), number(2), number(1), number(-1));
  const OdeRange range{number(0), number(2)};
  SecondOrderBvpOptions options;
  options.starting_step = Rational(1, 10);
  const OdeSolution out = n_ode_solve_bvp(system, range, options);
  check(!out.converged() && out.status == NumericStatus::NotConverged &&
            out.failure == FailureKind::ResourceLimit,
        "BVP em y''=y^2 com borda incompatível recusa: NotConverged/ResourceLimit");
  check(out.branches.empty() && out.reached == Rational(0),
        "BVP recusado não publica trajetória parcial: branches vazio e reached == a");
  SecondOrderBvpOptions bracketed;
  bracketed.starting_step = Rational(1, 10);
  bracketed.slope_bracket_lo = 0.0;
  bracketed.slope_bracket_hi = 1.0;
  const OdeSolution dentro = n_ode_solve_bvp(system, range, bracketed);
  check(!dentro.converged() && dentro.failure == FailureKind::ResourceLimit &&
            dentro.branches.empty(),
        "bracket explícito [0,1] sem troca de sinal também recusa sem publicar branch");
}
void test_bvp_entrada_invalida() {
  const Expression y = symbol("y");
  OdeSystem primeira_ordem;
  primeira_ordem.equations = {cond_equal(
      derivative_term(y, {1}),
      mul({number(-1), custom_function(y.symbol_identity(), {X()})}))};
  primeira_ordem.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(1)),
                               cond_equal(custom_function(y.symbol_identity(), {number(1)}), number(0))};
  primeira_ordem.unknowns = {y};
  primeira_ordem.variable = X();
  check(n_ode_solve_bvp(primeira_ordem, OdeRange{number(0), number(1)}).failure ==
            FailureKind::InvalidArgument,
        "equação de primeira ordem => InvalidArgument (recorte é segunda ordem)");
  const OdeSystem linear =
      second_order_bvp_system(number(0), number(0), number(1), number(0), number(1));
  OdeSystem so_esquerda = linear;
  so_esquerda.conditions.pop_back();
  check(n_ode_solve_bvp(so_esquerda, OdeRange{number(0), number(1)}).failure ==
            FailureKind::InvalidArgument,
        "uma única condição de contorno => InvalidArgument (Dirichlet exige as duas bordas)");
  const OdeSystem com_derivada = second_order_bvp_system(
      derivative_term(y, {1}), number(0), number(1), number(0), number(1));
  check(n_ode_solve_bvp(com_derivada, OdeRange{number(0), number(1)}).failure ==
            FailureKind::InvalidArgument,
        "RHS com derivada de y => InvalidArgument (y'' = f(t, y) só)");
  SecondOrderBvpOptions bracket_incompleto;
  bracket_incompleto.slope_bracket_lo = -1.0;
  check(n_ode_solve_bvp(linear, OdeRange{number(0), number(1)}, bracket_incompleto).failure ==
            FailureKind::InvalidArgument,
        "bracket com só uma ponta => InvalidArgument");
}

// --- GRUPO 11: eventos nos métodos fixos (L-ODE-NUM/WHEN-EVENT) --------------------------
// pi/2 e ln 2 truncados a 15-16 casas: erro de truncatura ~1e-16, abaixo do erro global de
// qualquer grade pinada aqui (h >= 1/20), logo não contamina os comparadores. A bisseção
// (tolerância padrão 1e-10) só refina o bracket do passo; o erro dominante é o global do
// método fixo, daí as faixas 1e-3 (RK4) e 1e-2 (RK3) — apertar além disso fingiria precisão.
const Rational GT_PI_OVER_2(3141592653589793LL, 2000000000000000LL);          // pi/2
const Rational GT_LN2(6931471805599453LL, 10000000000000000LL);               // ln 2

Expression event_x_zero() {   // componente 0 do oscilador: x(t) = cos t
  const Expression x = symbol("x");
  return custom_function(x.symbol_identity(), {X()});
}
Expression event_y_minus_half() {   // y(t) - 1/2 para y' = -y: cruzamento em t = ln 2
  const Expression y = symbol("y");
  return custom_function(y.symbol_identity(), {X()}) - rational(1, 2);
}
OdeOptions event_rk4(long long denom, const Expression& event, bool stop = false) {
  OdeOptions options;
  options.method = OdeMethod::ExplicitRungeKutta;
  options.starting_step = Rational(1, denom);
  options.event_function = event;
  options.stop_on_event = stop;
  return options;
}
Rational event_final_value(const OdeSolution& out) {
  if (out.branches.empty()) return Rational(0);
  return value_of(interpolate(out.branches.front(), 0, out.reached)).value;
}

// Por que: x = cos t cruza zero em pi/2. Com h = 1/20 o passo [1.55, 1.60] contém o evento:
// a bisseção re-integrando a partir de 1.55 com o mesmo RK4 tem de publicar tempo e estado
// (x ~ 0, y ~ -1) próximos do exato, e a marcha (padrão) CONTINUA até o alvo 2.
void test_eventos_oscilador_pi_sobre_dois() {
  const OdeSolution out = n_ode_solve(rotation_system(), OdeRange{number(0), number(2)},
                                      event_rk4(20, event_x_zero()));
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            out.reached == Rational(2) && out.steps == 40,
        "evento no oscilador: RK4 converge até x=2 (stop_on_event padrão=false: continua)");
  check(out.events.size() == 1, "evento no oscilador: exatamente um cruzamento x=0 em [0,2]");
  if (out.events.size() == 1) {
    check(absolute_rational_diff(out.events[0].time, GT_PI_OVER_2) < Rational(1, 1000),
          "evento no oscilador: tempo do evento dentro de 1e-3 de pi/2");
    check(out.events[0].state.size() == 2 &&
              absolute_rational_diff(out.events[0].state[0].value, Rational(0)) < Rational(1, 100),
          "evento no oscilador: estado x no evento dentro de 1/100 de 0");
    check(absolute_rational_diff(out.events[0].state[1].value, Rational(-1)) < Rational(1, 100),
          "evento no oscilador: estado y no evento dentro de 1/100 de -1");
    check(out.events[0].value > -0.001 && out.events[0].value < 0.001,
          "evento no oscilador: g amostrado no evento próximo de zero");
  }
}

// Por que: y = e^-t vale 1/2 em t = ln 2. O evento é g = y - 1/2 (exatidão do evento não
// vem da bisseção, e sim do RK4 com h = 1/20; a faixa 1e-3 deixa margem ~10x sobre o erro
// global medido sem admitir um erro de método errado).
void test_eventos_decaimento_ln_dois() {
  const OdeSolution out = n_ode_solve(decay_minus_one_system(), OdeRange{number(0), number(1)},
                                      event_rk4(20, event_y_minus_half()));
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            out.reached == Rational(1) && out.steps == 20,
        "evento em y'=-y: RK4 converge até x=1 em 20 passos");
  check(out.events.size() == 1, "evento em y'=-y: exatamente um cruzamento y=1/2 em [0,1]");
  if (out.events.size() == 1) {
    check(absolute_rational_diff(out.events[0].time, GT_LN2) < Rational(1, 1000),
          "evento em y'=-y: tempo do evento dentro de 1e-3 de ln 2");
    check(out.events[0].state.size() == 1 &&
              absolute_rational_diff(out.events[0].state[0].value, Rational(1, 2)) < Rational(1, 100),
          "evento em y'=-y: estado no evento dentro de 1/100 de 1/2");
  }
}

// Por que: g = y - 2 nunca cruza (y em (0,1], g em (-2,-1]). A lista tem de ser VAZIA e a
// trajetória byte-idêntica à corrida sem evento: detecção não pode perturbar o método.
void test_eventos_sem_cruzamento_trajetoria_inalterada() {
  const Expression y = symbol("y");
  OdeOptions sem_evento;
  sem_evento.method = OdeMethod::ExplicitRungeKutta;
  sem_evento.starting_step = Rational(1, 20);
  const OdeSolution plain = n_ode_solve(decay_minus_one_system(), OdeRange{number(0), number(1)},
                                        sem_evento);
  const OdeSolution com_evento = n_ode_solve(
      decay_minus_one_system(), OdeRange{number(0), number(1)},
      event_rk4(20, custom_function(y.symbol_identity(), {X()}) - number(2)));
  check(com_evento.failure == FailureKind::None && com_evento.status == NumericStatus::Converged &&
            com_evento.reached == Rational(1) && com_evento.steps == 20,
        "sem cruzamento: corrida com evento converge como a sem evento");
  check(com_evento.events.empty() && plain.events.empty(),
        "sem cruzamento: lista de eventos vazia (com e sem evento declarado)");
  check(!com_evento.branches.empty() && !plain.branches.empty() &&
            com_evento.branches.front().nodes == plain.branches.front().nodes &&
            event_final_value(com_evento) == event_final_value(plain),
        "sem cruzamento: nós e valor final idênticos à corrida sem evento");
}

// Por que: stop_on_event=true para após o passo que contém o evento. Com h = 1/10 o passo
// [3/2, 8/5] contém pi/2: reached deve ser 8/5 (nó do fim do passo) e steps 16, não 20.
void test_eventos_stop_on_event_para_apos_passo() {
  const OdeSolution out = n_ode_solve(rotation_system(), OdeRange{number(0), number(2)},
                                      event_rk4(10, event_x_zero(), true));
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            out.reached == Rational(8, 5) && out.steps == 16,
        "stop_on_event: para após o passo [3/2, 8/5] que contém pi/2 (reached == 8/5, 16 passos)");
  check(out.events.size() == 1 &&
            absolute_rational_diff(out.events[0].time, GT_PI_OVER_2) < Rational(1, 100),
        "stop_on_event: um evento publicado, tempo dentro de 1/100 de pi/2");
}

// Por que: g = y - 1 vale zero EXATO na âncora (y(0) = 1). O contrato: registrar uma vez
// naquele nó (não re-registrar nos passos seguintes, não inventar cruzamento). Com stop,
// para antes de qualquer passo.
void test_eventos_zero_exato_no_no() {
  const Expression y = symbol("y");
  const Expression evento = custom_function(y.symbol_identity(), {X()}) - number(1);
  const OdeSolution out = n_ode_solve(decay_minus_one_system(), OdeRange{number(0), number(1)},
                                      event_rk4(10, evento));
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            out.events.size() == 1 && out.events[0].time == Rational(0),
        "zero exato na âncora: um evento em t=0, registrado uma única vez");
  if (out.events.size() == 1)
    check(absolute_rational_diff(out.events[0].state[0].value, Rational(1)) < Rational(1, 100),
          "zero exato na âncora: estado y=1 no evento");
  const OdeSolution parado = n_ode_solve(decay_minus_one_system(), OdeRange{number(0), number(1)},
                                         event_rk4(10, evento, true));
  // REVIEW(contract)[LIKELY]: stop_on_event at anchor -> only events/reached/steps checked, not failure/status; expected failure==None && status==Converged as in the non-stop case above.
  check(parado.events.size() == 1 && parado.reached == Rational(0) && parado.steps == 0,
        "zero exato na âncora com stop_on_event: para sem nenhum passo (reached == 0)");
}

// Por que: g = (y - 1/2)^2 toca zero em ln 2 sem trocar de sinal. Sem bracket não há
// bisseção: a lista tem de ficar vazia, mesmo que a trajetória passe pelo zero.
void test_eventos_toque_sem_cruzamento_nao_adivinha() {
  const Expression y = symbol("y");
  const Expression evento = pow(custom_function(y.symbol_identity(), {X()}) - rational(1, 2), 2LL);
  const OdeSolution out = n_ode_solve(decay_minus_one_system(), OdeRange{number(0), number(1)},
                                      event_rk4(20, evento));
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            out.reached == Rational(1) && out.events.empty(),
        "toque sem cruzamento: (y-1/2)^2 não gera evento (sem troca de sinal, sem palpite)");
}

// Por que: a detecção não é só RK4: o mesmo gancho cobre os fixos de baixa ordem, e a
// bisseção re-integra com o MESMO método (RK3). Faixa mais larga (1/100) que a do RK4:
// erro global de ordem 3 com h = 1/20 é ~100x o de ordem 4.
void test_eventos_baixa_ordem_rk3() {
  OdeOptions options;
  options.method = OdeMethod::RK3;
  options.starting_step = Rational(1, 20);
  options.event_function = event_y_minus_half();
  const OdeSolution out = n_ode_solve(decay_minus_one_system(), OdeRange{number(0), number(1)}, options);
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            out.events.size() == 1,
        "evento RK3: um cruzamento y=1/2 localizado com o mesmo método fixo");
  if (out.events.size() == 1)
    check(absolute_rational_diff(out.events[0].time, GT_LN2) < Rational(1, 100),
          "evento RK3: tempo dentro de 1/100 de ln 2");
}

// Por que: canal de falha espelhado nos demais métodos: evento nulo ou tolerância <= 0 é
// InvalidArgument sem branches; evento em método adaptativo (sem corpo de eventos) é
// ausência NotSupported, nunca integração com o evento silenciosamente ignorado.
void test_eventos_entrada_invalida_e_metodo_nao_fixo() {
  OdeOptions nulo;
  nulo.method = OdeMethod::ExplicitRungeKutta;
  nulo.starting_step = Rational(1, 10);
  nulo.event_function = Expression();
  const OdeSolution out_nulo = n_ode_solve(decay_minus_one_system(), OdeRange{number(0), number(1)}, nulo);
  check(out_nulo.failure == FailureKind::InvalidArgument && out_nulo.branches.empty() &&
            out_nulo.events.empty(),
        "evento nulo => InvalidArgument sem branches nem eventos");
  OdeOptions tol_ruim = event_rk4(10, event_y_minus_half());
  tol_ruim.event_tolerance = 0.0;
  const OdeSolution out_tol = n_ode_solve(decay_minus_one_system(), OdeRange{number(0), number(1)}, tol_ruim);
  check(out_tol.failure == FailureKind::InvalidArgument && out_tol.branches.empty(),
        "event_tolerance == 0 => InvalidArgument sem branches");
  OdeOptions adaptativo;
  adaptativo.method = OdeMethod::AdaptiveRungeKutta;
  adaptativo.starting_step = Rational(1, 10);
  adaptativo.event_function = event_y_minus_half();
  const OdeSolution out_adapt = n_ode_solve(decay_minus_one_system(), OdeRange{number(0), number(1)}, adaptativo);
  check(out_adapt.failure == FailureKind::NotSupported && out_adapt.status == NumericStatus::NotConverged &&
            out_adapt.branches.empty(),
        "evento em AdaptiveRungeKutta => NotSupported (sem corpo de eventos), sem integração fingida");
}

// --- GRUPO 12: Rosenbrock — dois estágios, ordem 2 (L-ODE-NUM/Rosenbrock) -------------

// Valor de `component` em x = 1 para Rosenbrock com `denom` passos fixos; o check de
// convergência fica aqui para nenhuma chamada ler trajetória sem antes ler o canal de falha.
Rational rosenbrock_component_value(const OdeSystem& system, long long denom, long long component) {
  OdeOptions options;
  options.method = OdeMethod::Rosenbrock;
  options.starting_step = Rational(1, denom);
  const OdeSolution out = n_ode_solve(system, OdeRange{number(0), number(1)}, options);
  check(out.failure == FailureKind::None && out.status == NumericStatus::Converged &&
            out.reached == Rational(1) && out.steps == denom && !out.branches.empty(),
        "Rosenbrock converge e atinge x=1 em exatamente `denom` passos fixos");
  if (out.branches.empty()) return Rational(0);
  return value_of(interpolate(out.branches.front(), component, Rational(1))).value;
}

Rational rosenbrock_error(const OdeSystem& system, const Rational& target, long long denom) {
  return absolute_rational_diff(rosenbrock_component_value(system, denom, 0), target);
}

// Por que: ordem 2 é afirmação MEDIDA, não tabela. Ao halvar h, um método de ordem 2 tem
// erro(h/2)/erro(h) -> 1/4; ordem 1 daria ~1/2 e ordem 3 ~1/8. A faixa (1/5, 1/3)
// exclui os dois vizinhos e piná-la aqui faz a ordem 2 ser verificável pela suíte.
// (O conjunto gamma = (1 + 1/sqrt(3))/2 daria razões ~1/8 neste problema linear —
// medida e rejeitado; o conjunto usado, gamma = 1/2, dá razões ~1/4, como pinado.)
void test_rosenbrock_segunda_ordem_ao_halvar_h() {
  check(std::string(ode_method_name(OdeMethod::Rosenbrock)) == "rosenbrock",
        "nome diagnóstico do Rosenbrock");
  const long long denoms[] = {8, 16, 32, 64};
  Rational previous;
  bool first = true;
  for (std::size_t i = 0; i < 4; ++i) {
    const Rational error = rosenbrock_error(decay_minus_one_system(), GT_E_MINUS_1, denoms[i]);
    check(error > Rational(0), "Rosenbrock não é exato em y'=-y: erro estritamente positivo");
    if (!first) {
      check(less_than_fraction(error, previous, 1, 3),
            "halvar h corta o erro do Rosenbrock para menos de 1/3 (ordem 2: razão -> 1/4)");
      check(greater_than_fraction(error, previous, 1, 5),
            "halvar h não corta o erro do Rosenbrock para menos de 1/5 (não é ordem >= 3)");
    }
    previous = error;
    first = false;
  }
  // UMA Jacobiana por passo: com dim = 1, cada passo gasta 4 amostras escalares
  // (f0 + 1 coluna FD + f do 2o estágio + reta do nó direito). Uma Jacobiana por
  // estágio gastaria 5 por passo — o contador pina a disciplina de uma só.
  OdeOptions options;
  options.method = OdeMethod::Rosenbrock;
  options.starting_step = Rational(1, 8);
  const OdeSolution out = n_ode_solve(decay_minus_one_system(), OdeRange{number(0), number(1)}, options);
  check(out.failure == FailureKind::None && out.evaluations == 32,
        "Rosenbrock com 8 passos em dim 1 usa exatamente 32 amostras (4 por passo: uma Jacobiana)");
}

// Por que: dimensão > 1 e os dois estágios com a MESMA matriz (I - gamma*h*J) precisam
// fechar nas duas componentes. rotation_system() é y'' = -y em forma de primeira
// ordem (x' = y, y' = -x), com x(1) = cos(1) e y(1) = -sin(1).
void test_rosenbrock_oscilador_2d() {
  const Rational x32 = rosenbrock_component_value(rotation_system(), 32, 0);
  const Rational y32 = rosenbrock_component_value(rotation_system(), 32, 1);
  const Rational neg_sin_1(-8414709848078965LL, 10000000000000000LL);
  check(absolute_rational_diff(x32, GT_COS_1) < Rational(1, 50),
        "Rosenbrock no oscilador: x(1) dentro de 1/50 de cos(1) com h = 1/32");
  check(absolute_rational_diff(y32, neg_sin_1) < Rational(1, 50),
        "Rosenbrock no oscilador: y(1) dentro de 1/50 de -sin(1) com h = 1/32");
  check(absolute_rational_diff(rosenbrock_component_value(rotation_system(), 64, 0), GT_COS_1) <
            absolute_rational_diff(rosenbrock_component_value(rotation_system(), 32, 0), GT_COS_1),
        "Rosenbrock no oscilador: erro em x(1) diminui ao halvar h de 1/32 para 1/64");
  check(absolute_rational_diff(rosenbrock_component_value(rotation_system(), 64, 1), neg_sin_1) <
            absolute_rational_diff(rosenbrock_component_value(rotation_system(), 32, 1), neg_sin_1),
        "Rosenbrock no oscilador: erro em y(1) diminui ao halvar h de 1/32 para 1/64");
}

OdeSystem growth_twenty_system() {   // y'(x) = 20*y(x), y(0) = 1: Jacobiana quase singular
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {cond_equal(derivative_term(y, {1}), mul({number(20), custom_function(y.symbol_identity(), {X()})}))};
  system.conditions = {cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(1))};
  system.unknowns = {y};
  system.variable = X();
  return system;
}

// Por que: com h = 1/10 e gamma = 1/2, I - gamma*h*J = 1 - 0.5*0.1*20 ≈ 0: a matriz
// comum aos dois estágios é quase singular, o primeiro estágio produz um incremento
// da ordem de 1e10 e a amostragem seguinte estoura o teto de digitalização da casa
// (|v| < 1e12). A recusa tem de ser NOMEADA e sem trajetória parcial — o canal dos
// BDF (NotConverged/ResourceLimit, branches vazio) — não um valor astronômico
// publicado como se fosse solução. (y' = y^2 NÃO serve aqui: o estágio linear
// sempre resolve e publica valores enormes; medido, por isso não pinado como recusa.)
void test_rosenbrock_jacobiana_quase_singular_recusa_nomeada() {
  OdeOptions options;
  options.method = OdeMethod::Rosenbrock;
  options.starting_step = Rational(1, 10);
  const OdeSolution out = n_ode_solve(growth_twenty_system(), OdeRange{number(0), number(1)}, options);
  check(!out.converged() && out.status == NumericStatus::NotConverged &&
            out.failure == FailureKind::ResourceLimit,
        "Rosenbrock com Jacobiana quase singular recusa: NotConverged/ResourceLimit");
  check(out.branches.empty() && out.reached < Rational(1),
        "Rosenbrock recusado não publica trajetória parcial: branches vazio e reached < 1");
}

// Por que: teto de passos é canal distinto da falha de estágio: EvaluationLimit
// (não NotConverged), também com failure ResourceLimit e sem ramo.
void test_rosenbrock_teto_de_passos_evaluation_limit() {
  OdeOptions options;
  options.method = OdeMethod::Rosenbrock;
  options.starting_step = Rational(1, 10);
  options.max_steps = 1;
  const OdeSolution out = n_ode_solve(decay_minus_one_system(), OdeRange{number(0), number(1)}, options);
  check(out.status == NumericStatus::EvaluationLimit && out.failure == FailureKind::ResourceLimit,
        "Rosenbrock com max_steps = 1 recusa por teto de passos: EvaluationLimit/ResourceLimit");
  check(out.branches.empty() && out.steps == 1 && out.reached == Rational(1, 10),
        "Rosenbrock no teto de passos: 1 passo, reached == 1/10 e branches vazio");
}

// --- GRUPO: bases de indice (D-14/A.3, arbitragem A) ---------------------------------------
// Cada base abaixo foi PROBADA no corpo antes de ser documentada no header (a ordem e
// contrato do dono: um teste fixa cada base antes de documenta-la). Nenhum valor muda
// aqui: os pinos medem a base ja existente — 0-based nas tres faces — e quebram se
// alguem trocar a base silenciosamente (ex.: `component` 1-based faria 0 recusar e 1
// devolver a primeira componente; `component == unknowns.size()` so e valido em base 1).

// Por que: `interpolate` indexa `Interpolant::values[component]` diretamente
// (src/numeric/ode.cpp: `component < 0 || component >= values.size()` e
// `values[static_cast<std::size_t>(component)]` em linear_interpolation/hermite_segment).
// O discriminador usa duas componentes com valores DISTINTOS e `derivs` vazio (corda
// linear): em base 0, 0 devolve a primeira linha (10..20) e 1 a segunda (100..200);
// em base 1, 0 recusaria e 1 devolveria 15 no ponto medio, nao 150.
void test_base_interpolate_component_0_based() {
  Interpolant linha;
  linha.nodes = {Rational(0), Rational(1)};
  linha.values = {{{Rational(10), Rational(0)}, {Rational(20), Rational(0)}},
                  {{Rational(100), Rational(0)}, {Rational(200), Rational(0)}}};
  const auto primeiro_no_meio = interpolate(linha, 0, Rational(1, 2));
  check(ok(primeiro_no_meio) && value_of(primeiro_no_meio).value == Rational(15),
        "interpolate(component=0): primeira componente (10..20) — base 0, nao 1");
  const auto segundo_no_meio = interpolate(linha, 1, Rational(1, 2));
  check(ok(segundo_no_meio) && value_of(segundo_no_meio).value == Rational(150),
        "interpolate(component=1): segunda componente (100..200) — base 0");
  check(ok(interpolate(linha, 0, Rational(0))) &&
            value_of(interpolate(linha, 0, Rational(0))).value == Rational(10) &&
            value_of(interpolate(linha, 1, Rational(0))).value == Rational(100) &&
            value_of(interpolate(linha, 0, Rational(1))).value == Rational(20) &&
            value_of(interpolate(linha, 1, Rational(1))).value == Rational(200),
        "interpolate nas bordas: 0 -> primeira linha, 1 -> segunda linha (base 0)");
  check(!ok(interpolate(linha, -1, Rational(1, 2))) &&
            error_of(interpolate(linha, -1, Rational(1, 2))).kind == FailureKind::InvalidArgument,
        "interpolate(component=-1): recusado (base 0 nao tem componente -1)");
  check(!ok(interpolate(linha, 2, Rational(1, 2))) &&
            error_of(interpolate(linha, 2, Rational(1, 2))).kind == FailureKind::InvalidArgument,
        "interpolate(component=2 == values.size()): recusado — ultimo valido e 1 (base 0)");
}

// Por que: `bvp_shooting` valida `condition.component >= system.unknowns.size()`
// (src/numeric/ode_advanced.cpp) — faixa valida [0, unknowns.size()-1]. Com
// rotation_system() (2 unknowns): 0 e 1 atravessam a validacao (caem na ausencia de
// backend, NotSupported) e 2 e recusado. Em base 1, 0 recusaria e 2 seria valido.
void test_base_bvp_condition_component_0_based() {
  check(BvpCondition{}.component == 0,
        "BvpCondition default: component == 0 (primeiro unknown, base 0)");
  const BvpProblem base = bvp_formado();   // rotation_system(): 2 unknowns; component 0
  check(bvp_shooting(base).failure == FailureKind::NotProven,
        "BvpCondition::component=0 atravessa a validacao (unknowns[0]) e cai em backend ausente");
  BvpProblem ultimo = bvp_formado();
  ultimo.conditions[0].component = 1;   // unknowns.size() - 1
  check(bvp_shooting(ultimo).failure == FailureKind::NotProven,
        "BvpCondition::component=1 (unknowns.size()-1, ultimo unknown) atravessa a validacao");
  BvpProblem fora = bvp_formado();
  fora.conditions[0].component = 2;   // unknowns.size()
  check(bvp_shooting(fora).failure == FailureKind::InvalidArgument &&
            same_reason(bvp_shooting(fora).reason, FailureDetail::ComponentOutOfRange),
        "BvpCondition::component=2 (== unknowns.size()) recusado — faixa e [0, size-1] (base 0)");
}

// Por que: `OdeCrossing::event_index` e std::size_t com default 0 e NENHUM produtor
// existe no repo (`locate_ode_events` ainda recusa por capacidade e nunca publica
// cruzamento) — portanto nao ha cruzamento medido para sondar funcionalmente. O pino
// fixa o que e observavel hoje e ancora o contrato 0-based aprovado (Decisoes.md
// sec.8 D-14): default 0 = primeiro OdeEvent da lista, sem traducao ao construir, e
// nenhuma publicacao fabricada de cruzamento que reinterpretaria o indice.
void test_base_ode_crossing_event_index_0_based() {
  check(OdeCrossing{}.event_index == 0,
        "OdeCrossing default: event_index == 0 (primeiro OdeEvent da lista, base 0 por contrato)");
  const OdeCrossing explicito{1, Rational(1), Rational(2)};
  check(explicito.event_index == 1,
        "OdeCrossing{1, ...}: event_index armazenado sem traducao (+1/-1) ao construir");
  std::vector<OdeEvent> eventos{ {custom_function(Y().symbol_identity(), {X()}), +1},
                                  {custom_function(Y().symbol_identity(), {X()}), -1} };
  check(eventos.size() == 2 && eventos[OdeCrossing{}.event_index].direction == +1 &&
            eventos[1].direction == -1,
        "event_index 0 indexa eventos[0] (o primeiro da lista) na indexacao C++ usual");
  const OdeEventsOutcome out = locate_ode_events(rotation_system(), OdeRange{number(0), number(1)}, eventos);
  check(out.failure == FailureKind::NotProven && out.crossings.empty(),
        "locate_ode_events sem corpo nao fabrica cruzamento: nenhum event_index publicado para reinterpretar");
}

// E-02: recusa TIPADA (OdeAdvancedRefusal) em todas as faces — `refusal` carrega o valor,
// `reason` é só o diagnóstico derivado, e o FailureKind vem da tabela única. Nomes preservam
// os literais históricos; capacidade = NotProven (E-05), entrada = InvalidArgument.
void test_recusas_tipadas_e02() {
  check(std::string(ode_advanced_refusal_name(OdeAdvancedRefusal::SystemWithoutUnknowns)) ==
            "system_without_unknowns" &&
            ode_advanced_refusal_failure_kind(OdeAdvancedRefusal::SystemWithoutUnknowns) ==
                FailureKind::InvalidArgument &&
            std::string(ode_advanced_refusal_name(OdeAdvancedRefusal::EmptyEventList)) ==
                "empty_event_list" &&
            std::string(ode_advanced_refusal_name(OdeAdvancedRefusal::JacobianNotImplemented)) ==
                "state_back_substitution_not_implemented" &&
            ode_advanced_refusal_failure_kind(OdeAdvancedRefusal::JacobianNotImplemented) ==
                FailureKind::NotProven,
        "[E-02] nome/kind: entrada -> InvalidArgument, capacidade -> NotProven, literais preservados");
  check(std::string(ode_advanced_refusal_name(static_cast<OdeAdvancedRefusal>(99))) == "?" &&
            ode_advanced_refusal_failure_kind(static_cast<OdeAdvancedRefusal>(99)) ==
                FailureKind::InvalidArgument,
        "[E-02] refusal fora de faixa: nome '?' e kind defensivo InvalidArgument");
  const OdeEventsOutcome vazio = locate_ode_events(scalar_decay(), OdeRange{number(0), number(1)}, {});
  check(vazio.refusal == OdeAdvancedRefusal::EmptyEventList &&
            vazio.reason == FailureDetail::EmptyEventList,
        "[E-02] lista vazia: refusal tipado EmptyEventList e reason derivado");
  const OdeEventsOutcome bem_formado =
      locate_ode_events(scalar_decay(), OdeRange{number(0), number(7)},
                        std::vector<OdeEvent>{OdeEvent{custom_function(X().symbol_identity(), {X()})}});
  check(bem_formado.refusal == OdeAdvancedRefusal::EventDetectionNotImplemented &&
            bem_formado.refusal == ode_advanced_absence_reason(OdeAdvancedFace::Events),
        "[E-02] capacidade de eventos: refusal tipado e == ausencia canonica da face");
  BvpProblem sem_cond = bvp_formado();
  sem_cond.conditions.clear();
  check(bvp_shooting(sem_cond).refusal == OdeAdvancedRefusal::MissingBoundaryConditions,
        "[E-02] BVP sem condicoes: refusal MissingBoundaryConditions");
  check(stiffness_diagnosis(OdeSystem{}, OdeRange{number(0), number(1)}).refusal ==
            OdeAdvancedRefusal::SystemWithoutUnknowns &&
            ode_jacobian(OdeSystem{}).refusal == OdeAdvancedRefusal::SystemWithoutUnknowns,
        "[E-02] sistema vazio: refusal SystemWithoutUnknowns em rigidez e jacobiana");
  check(!OdeEventsOutcome{}.refusal.has_value() && OdeEventsOutcome{}.failure == FailureKind::NotProven,
        "[E-02/E-05] default do outcome: NotProven sem refusal alegado (nada inventado)");
}

}  // namespace

static int symmath_suite_ode_advanced_contract() {
  std::cout << "SymMath " << symmath_version() << " — contrato da face avancada de EDO\n";
  scenario("nomes_das_faces", test_nomes_das_faces);
  scenario("capacidade_zero_declarada", test_capacidade_zero_declarada);
  scenario("motivos_distintos_e_nomes", test_motivos_distintos_e_nomes);
  scenario("eventos_bem_formados_recusam_por_capacidade", test_eventos_bem_formados_recusam_por_capacidade);
  scenario("eventos_entrada_malformada", test_eventos_entrada_malformada);
  scenario("eventos_direcoes_validas_passam_o_gate", test_eventos_direcoes_validas_passam_o_gate);
  scenario("eventos_sistema_e_intervalo_invalidos", test_eventos_sistema_e_intervalo_invalidos);
  scenario("contorno_bem_posto_recusa_por_backend", test_contorno_bem_posto_recusa_por_backend);
  scenario("contorno_portas_de_validacao", test_contorno_portas_de_validacao);
  scenario("rigidez_nao_declara_sem_medicao", test_rigidez_nao_declara_sem_medicao);
  scenario("rigidez_portas_de_validacao", test_rigidez_portas_de_validacao);
  scenario("jacobiana_declara_tamanho_mas_publica_nada", test_jacobiana_declara_tamanho_mas_publica_nada);
  scenario("jacobiana_portas_de_validacao", test_jacobiana_portas_de_validacao);
  scenario("slots_stiff_recusam_com_ausencia", test_slots_stiff_recusam_com_ausencia);
  scenario("metodos_com_corpo_integram", test_metodos_com_corpo_integram);
  scenario("denso_output_e_marcha_para_tras", test_denso_output_e_marcha_para_tras);
  scenario("extrapolacao_fora_dos_nos_e_recusada", test_extrapolacao_fora_dos_nos_e_recusada);
  scenario("metodos_baixa_ordem_convergem_para_e", test_metodos_baixa_ordem_convergem_para_e);
  scenario("metodos_baixa_ordem_ordem_relativa", test_metodos_baixa_ordem_ordem_relativa);
  scenario("bdf1_decay_tolerancia_decresce_com_h", test_bdf1_decay_tolerancia_decresce_com_h);
  scenario("bdf1_primeira_ordem_ao_halvar_h", test_bdf1_primeira_ordem_ao_halvar_h);
  scenario("bdf1_oscilador_2d", test_bdf1_oscilador_2d);
  scenario("bdf1_blowup_recusa_nomeada", test_bdf1_blowup_recusa_nomeada);
  scenario("bdf2_segunda_ordem_ao_halvar_h", test_bdf2_segunda_ordem_ao_halvar_h);
  scenario("bdf2_oscilador_2d", test_bdf2_oscilador_2d);
  scenario("bdf2_blowup_recusa_nomeada", test_bdf2_blowup_recusa_nomeada);
  scenario("bdf3_terceira_ordem_ao_halvar_h", test_bdf3_terceira_ordem_ao_halvar_h);
  scenario("bdf3_oscilador_2d", test_bdf3_oscilador_2d);
  scenario("bdf3_blowup_recusa_nomeada", test_bdf3_blowup_recusa_nomeada);
  scenario("rk4_derivada_nodal_reamostrada", test_rk4_derivada_nodal_reamostrada);
  scenario("bdf2_passo_aparado_nao_uniforme", test_bdf2_passo_aparado_nao_uniforme);
  scenario("bdf3_passo_aparado_nao_uniforme", test_bdf3_passo_aparado_nao_uniforme);
  scenario("bvp_cos_tolerancia_decresce_com_h", test_bvp_cos_tolerancia_decresce_com_h);
  scenario("bvp_linear_solucao_t", test_bvp_linear_solucao_t);
  scenario("bvp_y2_recusa_nomeada", test_bvp_y2_recusa_nomeada);
  scenario("bvp_entrada_invalida", test_bvp_entrada_invalida);
  scenario("eventos_oscilador_pi_sobre_dois", test_eventos_oscilador_pi_sobre_dois);
  scenario("eventos_decaimento_ln_dois", test_eventos_decaimento_ln_dois);
  scenario("eventos_sem_cruzamento_trajetoria_inalterada", test_eventos_sem_cruzamento_trajetoria_inalterada);
  scenario("eventos_stop_on_event_para_apos_passo", test_eventos_stop_on_event_para_apos_passo);
  scenario("eventos_zero_exato_no_no", test_eventos_zero_exato_no_no);
  scenario("eventos_toque_sem_cruzamento_nao_adivinha", test_eventos_toque_sem_cruzamento_nao_adivinha);
  scenario("eventos_baixa_ordem_rk3", test_eventos_baixa_ordem_rk3);
  scenario("eventos_entrada_invalida_e_metodo_nao_fixo", test_eventos_entrada_invalida_e_metodo_nao_fixo);
  scenario("rosenbrock_segunda_ordem_ao_halvar_h", test_rosenbrock_segunda_ordem_ao_halvar_h);
  scenario("rosenbrock_oscilador_2d", test_rosenbrock_oscilador_2d);
  scenario("rosenbrock_jacobiana_quase_singular_recusa_nomeada", test_rosenbrock_jacobiana_quase_singular_recusa_nomeada);
  scenario("rosenbrock_teto_de_passos_evaluation_limit", test_rosenbrock_teto_de_passos_evaluation_limit);
  scenario("base_interpolate_component_0_based", test_base_interpolate_component_0_based);
  scenario("base_bvp_condition_component_0_based", test_base_bvp_condition_component_0_based);
  scenario("base_ode_crossing_event_index_0_based", test_base_ode_crossing_event_index_0_based);
  scenario("recusas_tipadas_e02", test_recusas_tipadas_e02);
  return report("contrato da face avancada de EDO valido");
}

SYM_MATH_REGISTER("ode_advanced_contract", "numeric", symmath_suite_ode_advanced_contract)