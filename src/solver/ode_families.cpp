// Familias SIMBOLICAS de EDO — ver include/symmath/solver/ode_families.hpp.
//
// Contrato herdado do nucleo EDO-006 (src/solver/ode_exact.cpp): a familia so e publicada quando o
// RESIDUO da equacao ORIGINAL e identicamente zero sob canonicalizacao da casa (full_simplify, com
// `expand` como segunda chance). Sem prova ⇒ ausencia tipada; nunca palpite. Nada neste arquivo
// reinventa o oraculo: ele e o mesmo das faces vizinhas, aplicado por cadeias de prova LOCAIS.
//
// REUSE SEM MODIFICACAO: as familias ja landeadas (Separable / FirstOrderLinear) sao chamadas pelas
// APIs publicas internas (`ode_solve_exact`) — nenhum arquivo delas foi tocado. Onde um passo nao
// fecha, a saida espelha o FailureKind do oraculo ou vira ResourceLimit nomeado no doc-comment da
// face correspondente.
#include "symmath/solver/ode_families.hpp"

#include <algorithm>
#include <vector>

#include "symmath/algebra/expand.hpp"          // segunda chance da prova de zero (distributiva)
#include "symmath/algebra/simplify.hpp"        // full_simplify: canonico antes de provar zero
#include "symmath/algebra/structural.hpp"      // substitute / Replacement (v ↦ y/x)
#include "symmath/calculus/differentiate.hpp"  // differentiate(e, var)
#include "symmath/calculus/integrate.hpp"      // oraculo de primitivas (ConstantPolicy::None)
#include "symmath/core/identifier_generator.hpp"
#include "symmath/solver/solve.hpp"            // solve(): zeros de F(v)−v para as singularidades
#include "internal/ast_args.hpp"
#include "internal/nonzero_canon.hpp"          // [CANON-NONZERO] forma canônica do sujeito nonzero(...)

namespace symmath {

const char* ode_family_name(OdeFamily family) {
  switch (family) {
    case OdeFamily::Unspecified: return "unspecified";
    case OdeFamily::ExactDifferential: return "exact-differential";
    case OdeFamily::HomogeneousFirstOrder: return "homogeneous-first-order";
    case OdeFamily::Bernoulli: return "bernoulli";
    case OdeFamily::PowerSeriesLocal: return "power-series-local";
    case OdeFamily::LaplaceInitialValue: return "laplace-initial-value";
    // Extensão append-only da ENUMERAÇÃO AMPLIADA (spec do dono) — literais novos; os acima não mudam.
    case OdeFamily::Separable: return "separable";
    case OdeFamily::LinearFirstOrder: return "linear-first-order";   // ⇔ classe "first-order-linear"
    case OdeFamily::Riccati: return "riccati";
    case OdeFamily::Clairaut: return "clairaut";
    case OdeFamily::Lagrange: return "lagrange";
    case OdeFamily::Logistic: return "logistic";
    case OdeFamily::LinearHigherOrder: return "linear-higher-order";
    case OdeFamily::ConstantCoefficients: return "constant-coefficients";
    case OdeFamily::VariableCoefficients: return "variable-coefficients";
    case OdeFamily::CauchyEuler: return "cauchy-euler";
  }
  return "?";
}

const char* ode_solution_method_name(OdeSolutionMethod method) {
  switch (method) {
    case OdeSolutionMethod::Unspecified: return "unspecified";
    case OdeSolutionMethod::DirectIntegration: return "direct-integration";
    case OdeSolutionMethod::SeparationOfVariables: return "separation-of-variables";
    case OdeSolutionMethod::IntegratingFactor: return "integrating-factor";
    case OdeSolutionMethod::Substitution: return "substitution";
    case OdeSolutionMethod::ReductionOfOrder: return "reduction-of-order";
    case OdeSolutionMethod::VariationOfParameters: return "variation-of-parameters";
    case OdeSolutionMethod::UndeterminedCoefficients: return "undetermined-coefficients";
    case OdeSolutionMethod::PowerSeries: return "power-series";
    case OdeSolutionMethod::Frobenius: return "frobenius";
    case OdeSolutionMethod::LaplaceTransform: return "laplace-transform";
    case OdeSolutionMethod::GreenFunction: return "green-function";
  }
  return "?";
}

const char* ode_problem_type_name(OdeProblemType type) {
  switch (type) {
    case OdeProblemType::Unspecified: return "unspecified";
    case OdeProblemType::InitialValueProblem: return "initial-value-problem";
    case OdeProblemType::BoundaryValueProblem: return "boundary-value-problem";
    case OdeProblemType::EigenvalueProblem: return "eigenvalue-problem";
  }
  return "?";
}

const char* ode_support_status_name(OdeSupportStatus status) {
  switch (status) {
    case OdeSupportStatus::Unsupported: return "unsupported";
    case OdeSupportStatus::Recognized: return "recognized";
    case OdeSupportStatus::Solvable: return "solvable";
    case OdeSupportStatus::Solved: return "solved";
  }
  return "?";
}

// Tabela DECLARADA por família — cada valor reflete o estado REAL das rotas publicado em código
// (não deriva de reconhecimento). Regra de ouro do dono: reconhecido ≠ suportado.
OdeSupportStatus ode_family_support_status(OdeFamily family) {
  switch (family) {
    case OdeFamily::Unspecified:
      return OdeSupportStatus::Unsupported;   // sem detecção automática nesta superfície
    case OdeFamily::ExactDifferential:
      return OdeSupportStatus::Solvable;      // exata provada publica; nao-exata recusa nomeada
    case OdeFamily::HomogeneousFirstOrder:
      return OdeSupportStatus::Solvable;      // OAF-002 reduz p/ Separável com prova própria
    case OdeFamily::Bernoulli:
      return OdeSupportStatus::Recognized;    // fatia n∈{0,1} publicada; n geral ⇒ ResourceLimit medido
    case OdeFamily::PowerSeriesLocal:
      return OdeSupportStatus::Solvable;      // classe contratual Q-strict truncada honestamente
    case OdeFamily::LaplaceInitialValue:
      return OdeSupportStatus::Unsupported;   // facility AUSEENTE (recusa nomeada é o resultado certo)
    case OdeFamily::Separable:
      return OdeSupportStatus::Solvable;      // núcleo EDO-006.2/Autonomous verificados
    case OdeFamily::LinearFirstOrder:
      return OdeSupportStatus::Solvable;      // fator integrante + desdobramento exp∘log
    case OdeFamily::Riccati:
      return OdeSupportStatus::Recognized;    // requer PARTICULAR verificada; degeneradas caem nas
                                              // rotas separável/linear (medição individual abaixo)
    case OdeFamily::Clairaut:
      return OdeSupportStatus::Solvable;      // família geral y=C·x+f(C); envoltória omitida e declarada
    case OdeFamily::Lagrange:
      return OdeSupportStatus::Unsupported;   // SEM face (recusa nomeada `lagrange`)
    case OdeFamily::Logistic:
      return OdeSupportStatus::Solvable;     // face ODO-LOGISTIC publicada (canônica explícita
                                             // gateada por prova; implícita do núcleo como plano B;
                                             // equilíbrios só verificados — medido em pins)
    case OdeFamily::LinearHigherOrder:
      return OdeSupportStatus::Solvable;      // DirectIntegrate + ConstantCoefficients ordens 2–4
    case OdeFamily::ConstantCoefficients:
      return OdeSupportStatus::Solvable;      // característica P(r); gaps de forcing documentados
    case OdeFamily::VariableCoefficients:
      return OdeSupportStatus::Recognized;    // fatias via SpecialODE/CauchyEuler; genérica recusa
    case OdeFamily::CauchyEuler:
      return OdeSupportStatus::Solvable;      // equação indicial (fatia homogênea; forcante recusa)
  }
  return OdeSupportStatus::Unsupported;
}

OdeSupportStatus ode_support_status(const OdeSpec& spec, const SymbolicOdeResult& result) {
  if (result.failure == FailureKind::None && !result.family.is_null())
    return result.residual_verified ? OdeSupportStatus::Solved : OdeSupportStatus::Solvable;
  switch (result.failure) {
    case FailureKind::ResourceLimit:
      return OdeSupportStatus::Recognized;   // proposta existe, prova não fechou (ausência ≠ palpite)
    case FailureKind::NotSupported:
      // Forma reconhecida pela classe pedida, capacidade ausente NESTA chamada — o caso exato da
      // regra de ouro (Riccati sem particular cai aqui).
      return spec.kind == OdeClass::Unspecified ? OdeSupportStatus::Unsupported
                                                : OdeSupportStatus::Recognized;
    default:
      return OdeSupportStatus::Unsupported;  // InvalidArgument / demais: nem a forma foi aceita
  }
}

OdeFamily ode_family_of_class(OdeClass kind) {
  switch (kind) {
    case OdeClass::Separable: return OdeFamily::Separable;
    case OdeClass::Autonomous: return OdeFamily::Separable;   // roteia por Separável (fator-x unitário)
    case OdeClass::FirstOrderLinear: return OdeFamily::LinearFirstOrder;
    case OdeClass::ConstantCoefficients: return OdeFamily::ConstantCoefficients;
    case OdeClass::CauchyEuler: return OdeFamily::CauchyEuler;
    case OdeClass::Riccati: return OdeFamily::Riccati;
    case OdeClass::Clairaut: return OdeFamily::Clairaut;
    case OdeClass::Lagrange: return OdeFamily::Lagrange;
    default:
      // Sem contraparte direta (Demais classes/famílias têm face própria ou rotas internas):
      // ausência declarada, nunca chute de correspondência.
      return OdeFamily::Unspecified;
  }
}

namespace {

// ===== Primitivas locais de prova (mesma disciplina do nucleo, sem tocar os arquivos dele) =====

bool residual_zero(const Expression& candidate) {
  if (candidate.is_null()) return false;
  if (expr_equal(full_simplify(candidate), number(0))) return true;
  // Segunda chance: produtos sobre somas ficam inertes em full_simplify sozinho (medido no nucleo).
  return expr_equal(full_simplify(expand(candidate)), number(0));
}

bool integrable_step(const IntegrationResult& step) {
  return step.resolved() &&
         (step.status == IntegrationStatus::Closed || step.status == IntegrationStatus::Conditional);
}

// Primitiva SEM constante enterrada na arvore: a constante arbitraria da casa e sempre fresca e
// explicita (C#1), nunca o simbolo global "C" que o integrador devolve por padrao.
IntegrationResult primitive_without_constants(const Expression& expression, const Expression& variable) {
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  return integrate(expression, variable, Assumptions{}, options);
}

void collect_ids(const Expression& expression, std::vector<Identifier>& out) {
  if (!expression) return;
  if (auto identity = expression.try_symbol_identity()) {
    if (std::find(out.begin(), out.end(), *identity) == out.end()) out.push_back(*identity);
  }
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    collect_ids(ast_arg_at(expression, i), out);
}

// Par (identificador, Expressao) da constante fresca C#k — deterministico: duas chamadas iguais
// produzem a mesma familia (sem contador global, igual ao nucleo).
Expression fresh_constant_pair(const std::vector<Expression>& scope, unsigned long long index,
                               Identifier& identifier_out) {
  std::vector<Identifier> taken;
  for (const Expression& item : scope) collect_ids(item, taken);
  IdentifierGenerator generator(Identifier("C", Identifier::Origin::Generated), 1);
  for (unsigned long long step = 0; step < index; ++step) generator = generator.advance();
  Identifier candidate = generator.generate();
  while (std::find(taken.begin(), taken.end(), candidate) != taken.end()) {
    generator = generator.advance();
    candidate = generator.generate();
  }
  identifier_out = candidate;
  return symbol(candidate);
}

Expression nth_derivative(const Expression& expression, const Expression& variable, long long order) {
  Expression current = expression;
  for (long long k = 0; k < order; ++k) current = differentiate(current, variable);
  return current;
}

bool mentions(const Expression& haystack, const Expression& needle) {
  if (haystack.is_null() || needle.is_null()) return false;
  auto wanted = needle.try_symbol_identity();
  if (!wanted) return false;
  std::vector<Identifier> ids;
  collect_ids(haystack, ids);
  return std::find(ids.begin(), ids.end(), *wanted) != ids.end();
}

// =================================================================================================
// OAF-001 — EQUACAO EXATA M dx + N dy = 0
// =================================================================================================

SymbolicOdeResult solve_exact_differential(const OdeExactSpec& spec) {
  SymbolicOdeResult result;
  const Expression x_variable = spec.x_variable ? spec.x_variable : symbol("x");
  const Expression y_variable = spec.y_variable ? spec.y_variable : symbol("y");
  if (spec.mx.is_null() || spec.nx.is_null()) {
    result.failure = FailureKind::InvalidArgument;   // M ou N ausentes: nao ha forma a resolver
    return result;
  }
  if (expr_equal(x_variable, y_variable)) {
    result.failure = FailureKind::InvalidArgument;   // dx e dy sobre a MESMA variavel nao e EDO
    return result;
  }

  // Camada 1 — PROVA DA EXATIDAO: ∂M/∂y − ∂N/∂x tem de ser identicamente zero. Sem isso a forma
  // pedida pertence a classe "nao-exata" (fator integrante), declaradamente fora do escopo.
  if (!residual_zero(differentiate(spec.mx, y_variable) - differentiate(spec.nx, x_variable))) {
    result.failure = FailureKind::NotSupported;
    return result;
  }

  // Camada 2 — potencial em duas primitivas encadeadas.
  const IntegrationResult f0_step = primitive_without_constants(spec.mx, x_variable);
  if (!integrable_step(f0_step)) {
    result.failure = f0_step.failure != FailureKind::None ? f0_step.failure : FailureKind::NotSupported;
    result.conditions = f0_step.conditions;
    return result;
  }
  const Expression h = spec.nx - differentiate(f0_step.value, y_variable);
  const IntegrationResult g_step = primitive_without_constants(h, y_variable);
  if (!integrable_step(g_step)) {
    result.failure = g_step.failure != FailureKind::None ? g_step.failure : FailureKind::NotSupported;
    result.conditions = conjunction(result.conditions, g_step.conditions);
    return result;
  }
  // Prova do lado-y da construcao: dG/dy volta EXATAMENTE a N − ∂F₀/∂y.
  if (!residual_zero(differentiate(g_step.value, y_variable) - h)) {
    result.failure = FailureKind::ResourceLimit;   // construcao sem prova: ausencia, nao publicacao
    return result;
  }

  // Camada 3 — familia publicada e RE-PROVADA nos dois lados apos canonicalizacao. A forma canônica
  // e a preferida; quando o simplificador a reescreve para uma arvore cujo derivado nao colapsa de
  // volta em M/N, a construcao crua (mesma matematica) assume — a prova decide a apresentacao, nunca
  // o contrario. Sem nenhuma das duas provadas: ausencia.
  const Expression construction = make_add({f0_step.value, g_step.value});
  const Expression canonical = full_simplify(construction);
  const bool canonical_proven =
      residual_zero(differentiate(canonical, x_variable) - spec.mx) &&
      residual_zero(differentiate(canonical, y_variable) - spec.nx);
  const bool construction_proven = !canonical_proven &&
      residual_zero(differentiate(construction, x_variable) - spec.mx) &&
      residual_zero(differentiate(construction, y_variable) - spec.nx);
  if (!canonical_proven && !construction_proven) {
    result.family = Expression();
    result.failure = FailureKind::ResourceLimit;
    return result;
  }
  const Expression potential = canonical_proven ? canonical : construction;

  Identifier constant_id;
  const Expression constant = fresh_constant_pair({spec.mx, spec.nx}, 0, constant_id);
  result.family = cond_equal(potential, constant);
  result.implicit_form = true;
  result.constants.push_back(constant_id);
  result.conditions = conjunction(f0_step.conditions, g_step.conditions);
  result.residual_verified = true;
  result.status = SolveStatus::Generic;   // cobertura de familia nunca alegada aqui (SOLV-002)
  return result;
}

// =================================================================================================
// OAF-002 — HOMOGENEA y' = F(y/x)
// =================================================================================================

// Prova LOCAL da relacao implicita R(x,y) = 0: ao longo de uma solucao vale
// dR/dx = ∂R/∂x + (∂R/∂y)·y', e a EDO fornece y' = slope. Se essa combinacao canonicaliza a zero,
// a relacao really define solucao — sem precisar de diferenciacao total no motor.
bool relation_proven(const Expression& relation, const Expression& slope,
                     const Expression& x_variable, const Expression& y_variable) {
  if (relation.is_null() || relation.fn_kind() != FnKind::EvEqual) return false;
  if (ast_arg_count(relation) != 2) return false;
  const Expression left_side = ast_arg_at(relation, 0) - ast_arg_at(relation, 1);   // R = lhs − rhs
  const Expression total =
      differentiate(left_side, x_variable) + slope * differentiate(left_side, y_variable);
  return residual_zero(total);
}

SymbolicOdeResult solve_homogeneous(const OdeHomogeneousSpec& spec) {
  SymbolicOdeResult result;
  const Expression x_variable = spec.variable ? spec.variable : symbol("x");
  const Expression y_variable = spec.dependent ? spec.dependent : symbol("y");
  const Expression auxiliary = symbol("v");
  if (spec.ratio_function.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  // F TEM DE SER FUNCAO DE v: qualquer ocorrencia de x/y deixa a forma ambigua (nao e "y'=F(y/x)"
  // declarado, e sim outra coisa — adivinhar seria palpite).
  if (mentions(spec.ratio_function, x_variable) || mentions(spec.ratio_function, y_variable)) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }

  const Expression slope =
      full_simplify(substitute(spec.ratio_function, {Replacement{auxiliary, y_variable / x_variable}}));
  const Expression denominator = full_simplify(spec.ratio_function - auxiliary);   // F(v) − v

  // Caso degenerado F(v) ≡ v: a equacao e y' = y/x, que e PRIMEIRA ORDEM LINEAR homogenea — rota
  // ja verificada do nucleo, em vez de publicar uma relacao trivial sem prova propria.
  if (residual_zero(denominator)) {
    OdeSpec linear;
    linear.kind = OdeClass::FirstOrderLinear;
    linear.px = make_mul({number(-1), make_pow(x_variable, number(-1))});
    linear.qx = number(0);
    return ode_solve_exact(linear);
  }

  // Reducao canonica: dv/(F(v)−v) = dx/x — exactamente a classe Separable do nucleo.
  OdeSpec separated;
  separated.kind = OdeClass::Separable;
  separated.fx = make_pow(x_variable, number(-1));
  separated.gy = denominator;
  separated.unknown = auxiliary;
  separated.variable = x_variable;
  const SymbolicOdeResult general = ode_solve_exact(separated);
  if (!general.residual_verified || general.family.is_null()) {
    result.family = Expression();
    result.failure = general.failure != FailureKind::None ? general.failure : FailureKind::NotSupported;
    result.conditions = general.conditions;
    return result;
  }

  // Volta-substituicao: a relacao separada vive em v;publicamos em (x,y) com v = y/x — e a forma
  // Publicada e re-auditada pela derivada total (canonica e crua).
  const std::vector<Replacement> back{{auxiliary, y_variable / x_variable}};
  const Expression raw_relation = substitute(general.family, back);
  if (!relation_proven(raw_relation, slope, x_variable, y_variable)) {
    result.family = Expression();
    result.failure = FailureKind::ResourceLimit;   // prova local nao fechou: nada publicado
    return result;
  }
  const Expression relation = full_simplify(raw_relation);
  if (!relation_proven(relation, slope, x_variable, y_variable)) {
    result.family = Expression();
    result.failure = FailureKind::ResourceLimit;
    return result;
  }

  result.family = relation;
  result.implicit_form = true;
  result.constants = general.constants;
  result.conditions = general.conditions.with(detail::nonzero_canonical(x_variable));

  // Solucoes perdidas pela divisao por (F(v)−v): cada raiz RACIONAL v₀ gera y = v₀·x, publicada so
  // depois de re-provar a propria relacao pelo teste de derivada total (nada de lista decorativa).
  const SolutionSet roots = solve({cond_equal(denominator, number(0))}, {auxiliary});
  if (roots.status == SolveStatus::Complete && !is_failure(roots.failure)) {
    for (const std::vector<Replacement>& solution : roots.solutions) {
      if (solution.size() != 1 || !expr_equal(solution[0].from, auxiliary)) continue;
      if (!solution[0].to.try_rational()) continue;   // raizes nao racionais ficam de fora (gap declarado)
      // [OAD-102] The line lost to the division by (F(v)−v) is y = r·x (dependent times the
      // INDEPENDENT variable); the old code multiplied by y_variable, publishing "y = r·y" —
      // a tautology when r = 1 — while the true lines y = ±x were silently omitted.
      const Expression candidate = make_mul({solution[0].to, x_variable});
      // [OAD-102] Honest-absence policy: a singular solution is published ONLY when verified by
      // DIRECT SUBSTITUTION into the original ODE — the candidate's derivative minus the slope
      // field evaluated at the candidate must canonicalize to zero. Unverifiable => omitted
      // (never published unverified; precedent: DSolve prefers omission over false claims).
      const Expression substituted_slope =
          full_simplify(substitute(slope, {Replacement{y_variable, candidate}}));
      const Expression residual = differentiate(candidate, x_variable) - substituted_slope;
      if (!residual_zero(residual)) continue;         // not verifiable today: omit honestly
      bool known = false;
      for (const Expression& seen : result.singular) known |= expr_equal(seen, candidate);
      if (!known) result.singular.push_back(candidate);
    }
  }

  result.residual_verified = true;
  result.status = SolveStatus::Generic;
  return result;
}

// =================================================================================================
// OAF-003 — BERNOULLI y' + P·y = Q·y^n
// =================================================================================================

// Produto normalizado: evita herdar formas nao-foldadas do fabrica de expressoes (0·E continua
// literal hoje — gap SHC-207/252 da casa) antes de entregar coeficientes ao nucleo verificado.
Expression folded_product(const Expression& left, const Expression& right) {
  if (left.is_null() || right.is_null()) return Expression();
  const Expression simplified_left = full_simplify(left);
  const Expression simplified_right = full_simplify(right);
  if (expr_equal(simplified_left, number(0)) || expr_equal(simplified_right, number(0)))
    return number(0);
  return full_simplify(make_mul({simplified_left, simplified_right}));
}

SymbolicOdeResult solve_bernoulli(const OdeBernoulliSpec& spec) {
  SymbolicOdeResult result;
  const Expression x_variable = spec.variable ? spec.variable : symbol("x");
  if (spec.px.is_null() || spec.qx.is_null() || spec.exponent.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  if (!spec.exponent.try_rational()) {
    // Expoente fora de Q: a substitucao z = y^(1−n) segue valida em principio, mas nem o coeficiente
    // (1−n)P nem o residuo fechado sao auditaveis dentro do contrato atual ⇒ ausencia nomeada.
    result.failure = FailureKind::NotSupported;
    return result;
  }

  const Expression n = spec.exponent;
  const Expression m = full_simplify(number(1) - n);          // 1−n
  OdeSpec reduced;
  reduced.kind = OdeClass::FirstOrderLinear;
  reduced.variable = x_variable;

  // Regime delegado: n ∈ {0,1} tornam a equacao LINEAR DE FORMA (sem traducao de residuos).
  if (residual_zero(n)) {                                     // y' + P·y = Q
    reduced.px = spec.px;
    reduced.qx = spec.qx;
    return ode_solve_exact(reduced);
  }
  if (residual_zero(m)) {                                    // y' + P·y = Q·y ⇔ y' + (P−Q)·y = 0
    reduced.px = full_simplify(make_add({spec.px, make_mul({number(-1), spec.qx})}));
    reduced.qx = number(0);
    return ode_solve_exact(reduced);
  }

  // Regime geral: reduz pelo fator (1−n) e resolve a lineare JA VERIFICADA do nucleo.
  reduced.px = folded_product(m, spec.px);
  reduced.qx = folded_product(m, spec.qx);
  if (reduced.px.is_null() || reduced.qx.is_null()) {
    result.failure = FailureKind::ResourceLimit;
    return result;
  }
  const SymbolicOdeResult linear = ode_solve_exact(reduced);
  if (!linear.residual_verified || linear.family.is_null()) {
    result.family = Expression();
    result.failure = linear.failure != FailureKind::None ? linear.failure : FailureKind::NotSupported;
    result.conditions = linear.conditions;
    return result;
  }

  // Volta explicita: y = Z(x)^(1/(1−n)). O RESIDUO e provado diretamente sobre esta forma; se o
  // oraculo nao fecha (hoje: Pow aninhado + potencias de potencias), a resposta e ausencia honesta.
  const Expression power =
      full_simplify(make_pow(full_simplify(linear.family), full_simplify(number(1) / m)));
  const Expression residual =
      differentiate(power, x_variable) + folded_product(spec.px, power) -
      folded_product(spec.qx, make_pow(power, n));
  if (!residual_zero(residual)) {
    result.family = Expression();
    result.failure = FailureKind::ResourceLimit;   // reducao valida, prova nao fechou
    return result;
  }

  result.family = power;
  result.implicit_form = false;
  result.constants = linear.constants;
  result.conditions = linear.conditions;
  result.residual_verified = true;
  result.status = SolveStatus::Generic;
  return result;
}

// =================================================================================================
// OAF-004 — SERIES DE POTENCIAS LOCAIS
// =================================================================================================

// Rational → Expressao exata. Numerador/denominador fora de long long recusados ANTES de qualquer
// trabalho (Integer::to_long_long lanca; aqui a recusa e estruturada, nunca excecao vazando).
bool rational_expression(const Rational& value, Expression& out) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long()) return false;
  out = rational(value.numerator().to_long_long(), value.denominator().to_long_long());
  return true;
}

SymbolicSeriesSolution solve_power_series(const OdePowerSeriesSpec& spec) {
  SymbolicSeriesSolution solution;
  const Expression x_variable = spec.variable ? spec.variable : symbol("x");
  const Expression x0 = spec.expansion_point ? spec.expansion_point : number(0);

  if (spec.coefficients.size() < 2) {
    solution.failure = FailureKind::InvalidArgument;   // ordem < 1: nao ha recorrencia possivel
    return solution;
  }
  if (spec.terms < 1 || spec.terms > kOdePowerSeriesMaxTerms) {
    solution.failure = FailureKind::InvalidArgument;   // teto declarado: recusa nomeada, nao trava
    return solution;
  }
  const long long order = static_cast<long long>(spec.coefficients.size()) - 1;
  if (static_cast<long long>(spec.initial_data.size()) != order) {
    solution.failure = FailureKind::InvalidArgument;   // dados insuficientes nao sao inventados
    return solution;
  }
  const auto point_value = x0.try_rational();
  if (!point_value) {
    solution.failure = FailureKind::NotSupported;      // ponto ordinal fora de Q: fora da classe
    return solution;
  }

  std::vector<Rational> coefficients;                  // p_0..p_m em Q exato
  coefficients.reserve(spec.coefficients.size());
  for (const Expression& coefficient : spec.coefficients) {
    const auto value = coefficient.try_rational();
    if (!value) {                                     // coeficiente nao-racional: outra classe
      solution.failure = FailureKind::NotSupported;
      return solution;
    }
    coefficients.push_back(*value);
    Expression scalar;
    if (!rational_expression(*value, scalar)) {
      solution.failure = FailureKind::ResourceLimit;  // numeral fora do alcance declared
      return solution;
    }
  }
  if (coefficients.back().is_zero()) {                 // lider nulo ⇒ a ordem declarada eh mentira
    solution.failure = FailureKind::NotSupported;
    return solution;
  }

  // Escalar da recorrencia: −1/p_m em Q exato (nunca aproximacao).
  Expression recurrence_scalar;
  if (!rational_expression(Rational{-coefficients.back().denominator(),
                                        coefficients.back().numerator()},
                           recurrence_scalar)) {
    solution.failure = FailureKind::ResourceLimit;
    return solution;
  }

  // Recorrencia: D[k] = y^(k)(x₀). Os `order` primeiros vem dos dados; os demais saem das
  // DERIVACOES SUCCESSIVAS da propria EDO avaliadas em x₀ — a equacao de nivel t=
  // (k − ordem) e  Σ_i p_i·D[i+t] = 0, que determina D[ordem+t] a partir de D[t..t+ordem−1].
  std::vector<Expression> values;
  values.assign(spec.initial_data.begin(), spec.initial_data.end());
  for (long long k = order; k < spec.terms; ++k) {
    const long long level = k - order;                        // qual derivada da EDO foi tomada
    std::vector<Expression> pieces;
    for (long long i = 0; i < order; ++i) {
      if (coefficients[static_cast<std::size_t>(i)].is_zero()) continue;
      const std::size_t source = static_cast<std::size_t>(i + level);
      if (source >= values.size()) {                           // dado ainda nao construído: ausencia
        solution.failure = FailureKind::ResourceLimit;
        return solution;
      }
      Expression scalar;
      if (!rational_expression(coefficients[static_cast<std::size_t>(i)], scalar)) {
        solution.failure = FailureKind::ResourceLimit;
        return solution;
      }
      pieces.push_back(make_mul({scalar, values[source]}));
    }
    if (pieces.empty()) pieces.push_back(number(0));
    // Canonicalizacao por passo: sem ela a arvore cresce geometricamente entre niveis e a prova
    // final deixa de caber em memoria (medido). Simplificar e reescrita equivalente; a camada de
    // verificacao independente abaixo continua auditando o resultado.
    values.push_back(full_simplify(make_mul(
        {recurrence_scalar, pieces.size() == 1 ? pieces[0] : make_add(pieces)})));
  }

  // Corpo truncado: Σ_{k<N} D[k]/k!·(x−x₀)^k. O fatorial e inteiro exato (guarda de alcance).
  const Expression base = full_simplify(make_add({x_variable, make_mul({number(-1), x0})}));
  Expression body;
  Integer factorial{1};
  for (long long k = 0; k < spec.terms; ++k) {
    if (k > 0) factorial = factorial * Integer{k};
    if (!factorial.fits_long_long()) {
      solution.failure = FailureKind::ResourceLimit;   // fatorial saiu do alcance declared
      return solution;
    }
    Expression divisor;
    if (!rational_expression(Rational{Integer{1}, factorial}, divisor)) {
      solution.failure = FailureKind::ResourceLimit;
      return solution;
    }
    const Expression term = make_mul({make_mul({divisor, values[static_cast<std::size_t>(k)]}),
                                      make_pow(base, number(k))});
    body = body.is_null() ? term : make_add({body, term});
    if (k == 0) body = make_add({term});               // grau zero nao colapsa em Mul unitario
  }
  const Expression published = full_simplify(body);

  // Verificacao INDEPENDENTE: cada valor derivado (k ≥ ordem) e re-conferido diferenciando o corpo
  // publicado k vezes e avaliando em x₀. A recorrencia construiu D[k] a partir da EDO; esta camada
  // confere que o corpo realmente carrega esse dado de Taylor.
  bool verified = true;
  long long checked = 0;
  for (long long k = order; k < spec.terms; ++k) {
    const Expression evaluated = full_simplify(substitute(nth_derivative(published, x_variable, k),
                                                          {Replacement{x_variable, x0}}));
    // Comparacao pelo ORACULO da casa (nao por igualdade estrutural crua): a arvore derivada e a
    // valor guardado sao reescrituras equivalentes da mesma quantidade racional-simbolica.
    if (!residual_zero(evaluated - values[static_cast<std::size_t>(k)])) {
      verified = false;
      break;
    }
    ++checked;
  }

  solution.series = published;
  solution.order = order;
  solution.terms = spec.terms;
  solution.truncated_at = spec.terms;                   // limite exclusivo (semantica do O(x)^n)
  solution.derivative_values = values;
  solution.recurrence_verified = verified && checked == spec.terms - order && spec.terms > order;
  solution.conditions = Assumptions{};
  if (!verified) {                                     // corpo que nao reproduz seus proprios dados
    solution.series = Expression();
    solution.failure = FailureKind::ResourceLimit;
    solution.recurrence_verified = false;
  }
  return solution;
}

// =================================================================================================
// OAF-005 — IVP VIA LAPLACE: facility AUSENTE na casa (grep por "laplace" em include/+src/ nao
// acha nenhuma transformada). A face existe para deixar a lacuna visivel NA SUPERFICIE PUBLICA com
// canal nomeado, em vez de simular a rota e devolver valor nao provado. Validacao de forma roda
// ANTES da recusa, entao InvalidArgument e NotSupported ficam distinguiveis.
// =================================================================================================

SymbolicIvResult solve_ivp_laplace(const OdeSpec& spec,
                                   const std::vector<OdeInitialValue>& conditions) {
  SymbolicIvResult result;
  // Mesmas validacoes de entrada do núcleo (para que a recusa de capacidade nao mascare lixo):
  if (spec.order < 1) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  if (conditions.empty()) {
    result.failure = FailureKind::InvalidArgument;   // IVP sem condicao nao e IVP
    return result;
  }
  for (const OdeInitialValue& condition : conditions) {
    if (condition.order < 0 || condition.point.is_null() || condition.value.is_null()) {
      result.failure = FailureKind::InvalidArgument;
      return result;
    }
  }
  result.general = Expression();       // nada herdado: a rota de Laplace nao existe nesta casa
  result.determined = false;
  result.inconsistent = false;         // ausente != provadamente sem solucao
  result.failure = FailureKind::NotSupported;
  return result;
}

// =================================================================================================
// ODO-LOGISTIC — logistica y' = r·y·(1−y/K) (prioridade P1 da enumeração ampliada)
// =================================================================================================

SymbolicOdeResult solve_logistic(const OdeLogisticSpec& spec) {
  SymbolicOdeResult result;
  const Expression x_variable = spec.variable ? spec.variable : symbol("x");
  const Expression y_variable = spec.dependent ? spec.dependent : symbol("y");
  if (spec.rate.is_null() || spec.carrying_capacity.is_null()) {
    result.failure = FailureKind::InvalidArgument;   // r ou K ausentes: não há família declarada
    return result;
  }
  if (residual_zero(spec.carrying_capacity)) {
    result.failure = FailureKind::InvalidArgument;   // K≡0: a forma canônica divide por K
    return result;
  }

  // Rota herdada do núcleo (prova por substituição, não repetida): autônoma ⇒ separável com
  // fator-x unitário. A slope construída aqui é o MESMO campo da EDO original — qualquer prova
  // que o núcleo devolver vale para esta forma.
  const Expression slope =
      spec.rate * y_variable * (number(1) - y_variable / spec.carrying_capacity);
  OdeSpec core;
  core.kind = OdeClass::Autonomous;
  core.variable = x_variable;
  core.unknown = y_variable;
  core.gy = slope;
  const SymbolicOdeResult general = ode_solve_exact(core);

  // Equilíbrios perdidos pela divisão por y·(K−y): y=0 e y=K, publicados SOMENTE quando cada um
  // verifica por SUBSTITUIÇÃO DIRETA na EDO original ([OAD-102]: derivada do candidato menos o
  // campo avaliado no candidato deve canonicalizar a zero). Não-verificável ⇒ OMITIDO.
  auto verify_equilibrium = [&](const Expression& candidate) {
    const Expression substituted =
        full_simplify(substitute(slope, {Replacement{y_variable, candidate}}));
    return residual_zero(differentiate(candidate, x_variable) - substituted);
  };
  auto push_singular = [&](const Expression& candidate) {
    for (const Expression& seen : result.singular)
      if (expr_equal(seen, candidate)) return;
    result.singular.push_back(candidate);
  };

  // Caminho preferido: forma canônica EXPLÍCITA y = K/(1+C·e^(−r·x)), publicada somente quando a
  // substituição direta fecha o resíduo em x (d/dx[F] − r·F·(1−F/K) ≡ 0). Sem prova, a relação
  // implícita verificada do núcleo é entregue intacta (ausência ≠ palpite).
  Identifier constant_id;
  const Expression constant = fresh_constant_pair({spec.rate, spec.carrying_capacity}, 0, constant_id);
  const Expression C = symbol(constant_id);
  const Expression F_of_x =
      spec.carrying_capacity /
      (number(1) + exp(make_mul({number(-1), spec.rate, x_variable})) * C);
  const Expression explicit_slope_at_F =
      full_simplify(substitute(slope, {Replacement{y_variable, F_of_x}}));
  const bool explicit_proven =
      residual_zero(full_simplify(differentiate(F_of_x, x_variable) - explicit_slope_at_F));

  if (explicit_proven) {
    result.family = cond_equal(y_variable, F_of_x);
    result.implicit_form = false;               // atribuição direta PROVADA, não equação oculta
    result.constants.push_back(constant_id);
    result.conditions = general.conditions.with(detail::nonzero_canonical(spec.carrying_capacity));
    if (verify_equilibrium(number(0))) push_singular(number(0));                     // limite de C→∞
    if (verify_equilibrium(spec.carrying_capacity)) push_singular(spec.carrying_capacity);  // C=0
    result.residual_verified = true;
    result.status = SolveStatus::Generic;       // cobertura nunca alegada (SOLV-002)
    return result;
  }

  // Plano B honesto: relação IMPLÍCITA verificada do núcleo + equilíbrios provados.
  if (!general.residual_verified || general.family.is_null()) {
    result.family = Expression();
    result.failure = general.failure != FailureKind::None ? general.failure : FailureKind::NotSupported;
    result.conditions = general.conditions;
    return result;
  }
  result.family = general.family;
  result.implicit_form = general.implicit_form;
  result.constants = general.constants;
  result.conditions = general.conditions.with(detail::nonzero_canonical(spec.carrying_capacity));
  if (verify_equilibrium(number(0))) push_singular(number(0));
  if (verify_equilibrium(spec.carrying_capacity)) push_singular(spec.carrying_capacity);
  result.residual_verified = general.residual_verified;
  result.status = general.status;
  return result;
}

}  // namespace

SymbolicOdeResult ode_solve_exact_differential(const OdeExactSpec& spec) {
  return solve_exact_differential(spec);
}

SymbolicOdeResult ode_solve_homogeneous(const OdeHomogeneousSpec& spec) {
  return solve_homogeneous(spec);
}

SymbolicOdeResult ode_solve_bernoulli(const OdeBernoulliSpec& spec) {
  return solve_bernoulli(spec);
}

SymbolicSeriesSolution ode_solve_power_series(const OdePowerSeriesSpec& spec) {
  return solve_power_series(spec);
}

SymbolicIvResult ode_solve_ivp_laplace(const OdeSpec& spec,
                                       const std::vector<OdeInitialValue>& conditions) {
  return solve_ivp_laplace(spec, conditions);
}

SymbolicOdeResult ode_solve_logistic(const OdeLogisticSpec& spec) {
  return solve_logistic(spec);
}

}  // namespace symmath