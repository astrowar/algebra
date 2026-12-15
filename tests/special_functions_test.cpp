// Suíte EDO-008 — funções especiais DEFINIDAS pela própria EDO (src/solver/ode_special.cpp).
// Metodologia: cada família é GERADA POR CONSTRUÇÃO (escolhe-se a solução e deriva-se a EDO que
// ela satisfaz), então o esperado é exato por derivação independente da saída do produto; os casos
// numéricos usam goldens mpmath dps≥60 rotulados `numeric-evidence`. Ausência afirmada é contrato
// (camada 3 do casamento): caso cujo veredito correto é RECUSAR não pode falhar a suíte.
#include "harness.hpp"

#include <string>
#include <vector>

#include "symmath/symmath.hpp"
#include "symmath/solver/ode_exact.hpp"
#include "symmath/numeric/ode.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

using symmath::Expression;

const Expression Nu() { return symbol("nu"); }

// x²y'' + x·y' + (x²−ν²)y = 0 em forma de coeficientes (coeffs[k] multiplica y^(k)).
OdeSpec bessel_canonical_spec(const Expression& parameter) {
  OdeSpec spec;
  spec.kind = OdeClass::SpecialODE;
  spec.parameter = parameter;
  const Expression x = X();
  spec.coeffs = {make_add({pow(x, number(2)), make_mul({number(-1), pow(parameter, number(2))})}),
                 x, pow(x, number(2))};
  return spec;
}

// Helpers do grupo 1: uma função por família de regras de derivada (checks/mensagens intactos).
void check_derivative_rule_bessel_j(const Expression& x, const Expression& nu) {
  // Por construção (regra clássica): J'_ν(x) = J_{ν−1}(x) − (ν/x)·J_ν(x) — estrutura esperada
  // DERIVADA À MÃO, nunca copiada da saída do produto.
  const Expression j = special_function(SpecialFunction::BesselJ, nu, x);
  const Expression expected_j =
      make_add({special_function(SpecialFunction::BesselJ, make_add({nu, number(-1)}), x),
                make_mul({number(-1), nu, pow(x, number(-1)), j})});
  check(expr_equal(full_simplify(special_derivative(j, x)), full_simplify(expected_j)),
        "J'_ν = J_{ν−1} − (ν/x)J_ν (regra de derivada do descritor)");
}

void check_derivative_rule_bessel_k(const Expression& x, const Expression& nu) {
  // K tem primeiros sinais trocados: K'_ν = −K_{ν−1} − (ν/x)K_ν — FIXADO POR EVIDÊNCIA mpmath
  // dps30 (K'_0 = −K_1 exato; K_{ν+1}=K_{ν−1}+(2ν/x)K_ν). Campo que audita a família modificada.
  const Expression k = special_function(SpecialFunction::ModifiedBesselK, nu, x);
  const Expression expected_k =
      make_add({make_mul({number(-1),
                          special_function(SpecialFunction::ModifiedBesselK,
                                           make_add({nu, number(-1)}), x)}),
                make_mul({number(-1), nu, pow(x, number(-1)), k})});
  check(expr_equal(full_simplify(special_derivative(k, x)), full_simplify(expected_k)),
        "K'_ν = −K_{ν−1} − (ν/x)K_ν (sinais da família modificada)");
}

void check_derivative_rule_chain_and_registry(const Expression& x, const Expression& nu) {
  // Regra da cadeia: d/dx J_ν(3x) = 3·[J_{ν−1}(3x) − (ν/(3x))·J_ν(3x)].
  const Expression scaled_arg = make_mul({number(3), x});
  const Expression js = special_function(SpecialFunction::BesselJ, nu, scaled_arg);
  const Expression expected_scaled =
      make_mul({number(3),
                make_add({special_function(SpecialFunction::BesselJ,
                                           make_add({nu, number(-1)}), scaled_arg),
                          make_mul({number(-1), nu, pow(scaled_arg, number(-1)), js})})});
  check(expr_equal(full_simplify(special_derivative(js, x)), full_simplify(expected_scaled)),
        "cadeia sobre J_ν(3x): fator 3 viaja (argumento composto)");
  // Registro consultável + gate honesto para o resto do catálogo.
  check(is_special_function(js) && special_function_kind(js) == SpecialFunction::BesselJ &&
            std::string(special_function_name(SpecialFunction::BesselY)) == "BesselY",
        "registro consultável: kind/name de BesselJ/BesselY");
  check(!is_special_function(sin(x)) && special_function_kind(sin(x)) == SpecialFunction::None,
        "sin(x) NÃO é função especial (gate honesto do registro)");
}

void edo008_1_regras_de_derivada() {
  group("edo008_1_regras_de_derivada");
  const Expression x = X();
  const Expression nu = Nu();
  check_derivative_rule_bessel_j(x, nu);
  check_derivative_rule_bessel_k(x, nu);
  check_derivative_rule_chain_and_registry(x, nu);
}

void edo008_1_forma_canonica() {
  group("edo008_1_forma_canonica");
  // Camada 1 (forma canônica direta) para vizinhos do ν: simbólico, 0, 1, ±1/2. Todos publicam
  // {J_ν, Y_ν} — base válida para ν GERAL. A pegadinha ν∈ℤ é coberta ESTRUTURALMENTE: a família
  // esperada é montada à mão com a ordem EXATA do parâmetro e comparada por igualdade estrutural,
  // provando que J_{−ν} jamais entra (base dependente em ν∈ℤ seria classe S2).
  const Expression x = X();
  for (const Expression& order : std::vector<Expression>{Nu(), number(0), number(1),
                                                         rational(1, 2), rational(-1, 2)}) {
    const SymbolicOdeResult res = symmath::ode_solve_exact(bessel_canonical_spec(order));
    check(!res.family.is_null() && res.residual_verified && res.status == SolveStatus::Generic &&
              res.constants.size() == 2,
          "canônica publica família verificada (status Generic — SOLV-002 conservador)");
    if (res.family.is_null() || res.constants.size() != 2) continue;
    const Expression expected =
        make_add({make_mul({symbol(res.constants[0]), special_function(SpecialFunction::BesselJ,
                                                                      order, x)}),
                  make_mul({symbol(res.constants[1]), special_function(SpecialFunction::BesselY,
                                                                      order, x)})});
    check(expr_equal(res.family, expected),
          "família é EXATAMENTE C#1·J_ν(x)+C#2·Y_ν(x): J_{−ν} jamais na base (pegadinha S2)");
    check(res.conditions.has_positive(X()),
          "domínio declarado x>0 (ramo em x<0 p/ ν não inteiro — DEC-04/DEC-10)");
  }
}

void edo008_2_escala_tres_x() {
  group("edo008_2_escala_tres_x");
  // Camada 2 (transformação paramétrica): x²y''+xy'+(9x²−ν²)y=0 ⇒ base {J_ν(3x), Y_ν(3x)}.
  // Construção por reconstrução EXATA: família esperada montada à mão com as MESMAS constantes
  // publicadas e comparada estruturalmente (ordem determinística do gerador da casa).
  OdeSpec spec = bessel_canonical_spec(Nu());
  const Expression nine = make_mul({number(9), pow(X(), number(2))});
  spec.coeffs[0] = make_add({nine, make_mul({number(-1), pow(Nu(), number(2))})});
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  // Guard antes de indexar: se o resíduo não provar, family E constants somem juntos (ausência).
  check(!res.family.is_null() && res.residual_verified && res.constants.size() == 2,
        "escala 3x caseia com prova de resíduo");
  if (res.family.is_null() || res.constants.size() != 2) return;
  const Expression three_x = make_mul({number(3), X()});
  const Expression expected =
      make_add({make_mul({symbol(res.constants[0]),
                          special_function(SpecialFunction::BesselJ, Nu(), three_x)}),
                make_mul({symbol(res.constants[1]),
                          special_function(SpecialFunction::BesselY, Nu(), three_x)})});
  check(expr_equal(res.family, expected),
        "família é EXATAMENTE C#1·J_ν(3x)+C#2·Y_ν(3x) (escala x→3x dentro da classe)");
}

void edo008_2_mudanca_bessel_sobre_x2() {
  group("edo008_2_mudanca_bessel_sobre_x2");
  // Forma já monizada y''+(1/x)y'+(1−ν²/x²)y=0 (Bessel/x²): mesmo par, coefficients Laurent.
  OdeSpec spec;
  spec.kind = OdeClass::SpecialODE;
  spec.parameter = Nu();
  const Expression x = X();
  spec.coeffs = {make_add({number(1), make_mul({number(-1), pow(Nu(), number(2)),
                                                pow(x, number(-2))})}),
                 pow(x, number(-1)), number(1)};
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  const std::string dumped = format(res.family);
  check(!res.family.is_null() && res.residual_verified &&
            dumped.find("BesselJ(nu,x)") != std::string::npos,
        "Bessel/X² caseia direto na forma Laurent monizada (camada 1)");
}

// Família esperada da camada-peso montada À MÃO: C#1·x^a·J_ν(u) + C#2·x^a·Y_ν(u) com as
// constantes publicadas — igualdade estrutural exata (helper dos grupos peso/Airy).
Expression expected_weighted_bessel_pair(const SymbolicOdeResult& res, const Expression& order,
                                         const Expression& weight, const Expression& argument) {
  return make_add({make_mul({symbol(res.constants[0]),
                             make_mul({weight, special_function(SpecialFunction::BesselJ,
                                                                order, argument)})}),
                   make_mul({symbol(res.constants[1]),
                             make_mul({weight, special_function(SpecialFunction::BesselY,
                                                                order, argument)})})});
}

void edo008_2_peso_y_menos_x_ao_quadrado() {
  group("edo008_2_peso_y_menos_x_ao_quadrado");
  // Camada 2 (peso+mudança): y''+x²y=0 ⇒ y=√x·{J_{±1/4}(x²/2), ...}. A identidade foi
  // confirmada INDEPENDENTEMENTE por mpmath dps60 (resíduo da substituição ~1e-21 nas pontas
  // 1.3 e 2.1 — numeric-evidence fora do repo). [BUG-23] O resíduo FECHA em HEAD (fix
  // shifted_exponent `b630e03` + ponto-fixo acotado do auditório): o ramo dual antigamente
  // tolerava ausência; agora a publicação verificada é OBRIGATÓRIA (pin estrito — regressão
  // volta vermelha em vez de passar silenciosamente pelo outro mundo).
  OdeSpec spec;
  spec.kind = OdeClass::SpecialODE;
  spec.parameter = rational(1, 4);
  const Expression x = X();
  spec.coeffs = {pow(x, number(2)), number(0), number(1)};
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(!res.family.is_null() && res.residual_verified && res.constants.size() == 2,
        "peso √x·J_{1/4}(x²/2) PUBLICA família com resíduo provado zero ([BUG-23] fechado)");
  if (res.family.is_null() || res.constants.size() != 2) return;
  const Expression u = make_mul({rational(1, 2), pow(x, number(2))});
  check(expr_equal(res.family,
                   expected_weighted_bessel_pair(res, rational(1, 4),
                                                pow(x, rational(1, 2)), u)),
        "família é EXATAMENTE √x·{C#1J_{1/4}(x²/2)+C#2Y_{1/4}(x²/2)} (estrutura à mão)");
  check(res.conditions.has_positive(x), "domínio declarado x>0 viaja com a camada-peso");
}

// Pegadinhas NEGATIVAS do grupo Airy: δ=a²−c²ν² incoêrente (ν=1/4 em vez de ±1/3) ⇒ resíduo
// não fecha; ν simbólico sem hipótese ⇒ consistência não-provável. Ambos DEVEM recusar.
void check_airy_negative_controls(const OdeSpec& spec) {
  OdeSpec wrong_order = spec;
  wrong_order.parameter = rational(1, 4);
  const SymbolicOdeResult trapped = symmath::ode_solve_exact(wrong_order);
  check(trapped.family.is_null() && trapped.failure == FailureKind::ResourceLimit &&
            !trapped.residual_verified,
        "y''+xy=0 com ν=1/4: AUSÊNCIA tipada (resíduo não fecha — honestidade > plausível)");
  OdeSpec symbolic_order = spec;
  symbolic_order.parameter = Nu();
  const SymbolicOdeResult unknown = symmath::ode_solve_exact(symbolic_order);
  check(unknown.family.is_null() && unknown.failure == FailureKind::ResourceLimit,
        "y''+xy=0 com ν simbólico: AUSÊNCIA (δ inconsistente não provável)");
}

void edo008_3_airy_parametrica() {
  group("edo008_3_airy_parametrica");
  // EDO-008.3 (frente paramétrica): y''+xy=0 casa na dedução paramétrica (a=1/2, c=3/2,
  // b=2/3, ν=1/3): base √x·{J_{1/3}(2x^{3/2}/3), Y_{1/3}(...)} — identidade conferida POR
  // EVIDÊNCIA EXTERNA mpmath dps60 (resíduos ~1e-11 por diferenças finitas nas pontas
  // x∈{0.9,1.7,2.5}; controle ν=1/4→resíduo NÃO-nulo — numeric-evidence fora do repo).
  // Rotular Ai/Bi exige regra definidora Z''=z·Z no descritor — gap separado anotado no TODO.
  const Expression x = X();
  OdeSpec spec;
  spec.kind = OdeClass::SpecialODE;
  spec.parameter = rational(1, 3);
  spec.coeffs = {x, number(0), number(1)};
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(!res.family.is_null() && res.residual_verified && res.constants.size() == 2,
        "y''+xy=0 caseia como ordem ±1/3 com resíduo PROVADO (porta destravada por BUG-23)");
  if (res.family.is_null() || res.constants.size() != 2) return;
  const Expression u = make_mul({rational(2, 3), pow(x, rational(3, 2))});
  check(expr_equal(res.family,
                   expected_weighted_bessel_pair(res, rational(1, 3),
                                                pow(x, rational(1, 2)), u)),
        "família é EXATAMENTE √x·{C#1J_{1/3}(⅔x^{3/2})+C#2Y_{1/3}(⅔x^{3/2})} (estrutura à mão)");
  check(res.conditions.has_positive(x), "domínio declarado x>0 (ramo fracionário de x^{3/2})");
  check_airy_negative_controls(spec);
}

// Helpers dos negativos: um por canal de recusa (checks/mensagens intactos).
void check_negative_residual_inconsistency() {
  const Expression x = X();
  const Expression nu = Nu();
  // NEGATIVO 1 (pedido do dono): EDO PARECIDA com Bessel mas com coeficiente a mais no potencial
  // (−4ν² em vez de −ν²): a forma STRUCTURAL caseia, mas o RESÍDUO não fecha ⇒ ausência nomeada,
  // nunca forçar J_ν(x) como resposta (a real seria J_{2ν}(x) — fora deste lote).
  OdeSpec trap;
  trap.kind = OdeClass::SpecialODE;
  trap.parameter = nu;
  trap.coeffs = {make_add({number(1), make_mul({number(-4), pow(nu, number(2)),
                                                pow(x, number(-2))})}),
                 pow(x, number(-1)), number(1)};
  const SymbolicOdeResult trapped = symmath::ode_solve_exact(trap);
  check(trapped.family.is_null() && trapped.failure == FailureKind::ResourceLimit &&
            !trapped.residual_verified,
        "potencial −4ν²/x²: casamento NÃO publica (resíduo não fecha — Honestidade > plausível)");
}

void check_negative_structural_and_arguments() {
  const Expression x = X();
  const Expression nu = Nu();
  // NEGATIVO 2: suporte fora da forma (três potências: x²+1−ν²/x²) ⇒ recusa estrutural.
  OdeSpec extra;
  extra.kind = OdeClass::SpecialODE;
  extra.parameter = nu;
  extra.coeffs = {make_add({pow(x, number(2)), number(1),
                            make_mul({number(-1), pow(nu, number(2)), pow(x, number(-2))})}),
                  x, pow(x, number(2))};
  const SymbolicOdeResult rejected = symmath::ode_solve_exact(extra);
  check(rejected.family.is_null() && rejected.failure == FailureKind::NotSupported,
        "coeficiente a MAIS no polinômio: recusa nomeada NotSupported (camada 3)");
  // NEGATIVO 3: entrada estrutural inválida / não-homogênea / parâmetro ausente.
  OdeSpec missing_param = bessel_canonical_spec(Nu());
  missing_param.parameter = Expression();
  check(symmath::ode_solve_exact(missing_param).failure == FailureKind::InvalidArgument,
        "ν ausente ⇒ InvalidArgument (ausência tipada)");
  OdeSpec nonhomogeneous = bessel_canonical_spec(Nu());
  nonhomogeneous.qx = number(1);
  check(symmath::ode_solve_exact(nonhomogeneous).failure == FailureKind::NotSupported,
        "Bessel não-homogêneo ⇒ NotSupported honesto (fora deste lote)");
}

void check_negative_ivp_singular_point() {
  // NEGATIVO 4 (pegadinha CI em ponto singular): IVP sobre família especial ⇒ NotSupported —
  // fixar constantes exigiria AVALIAR Z(ν,ponto) (opt-in desligada); em x=0 pode não haver
  // solução ou haver infinitas: AUSÊNCIA, nunca valor.
  OdeInitialValue at_origin;
  at_origin.order = 0;
  at_origin.point = number(0);
  at_origin.value = number(1);
  const SymbolicIvResult ivp =
      symmath::ode_solve_ivp(bessel_canonical_spec(Nu()), {at_origin});
  check(ivp.failure == FailureKind::NotSupported && !ivp.determined && !ivp.inconsistent &&
            ivp.solution.is_null(),
        "IVP em x=0 sobre Bessel: AUSÊNCIA tipada, jamais valor inventado");
}

void edo008_2_bessel_modificada() {
  group("edo008_2_bessel_modificada");
  // Família modificada: x²y''+x·y'−(x²+ν²)y=0 ⇒ monizado Q=−1−ν²/x²: coeficiente quadrático
  // NEGATIVO seleciona o par {I_ν, K_ν} (regra de derivada com sinais próprios do descritor).
  OdeSpec spec;
  spec.kind = OdeClass::SpecialODE;
  spec.parameter = Nu();
  const Expression x = X();
  spec.coeffs = {make_add({make_mul({number(-1), pow(x, number(2))}),
                           make_mul({number(-1), pow(Nu(), number(2))})}),
                 x, pow(x, number(2))};
  const SymbolicOdeResult res = symmath::ode_solve_exact(spec);
  check(!res.family.is_null() && res.residual_verified && res.constants.size() == 2,
        "Bessel modificada caseia com prova de resíduo");
  if (res.family.is_null() || res.constants.size() != 2) return;
  const Expression expected =
      make_add({make_mul({symbol(res.constants[0]),
                          special_function(SpecialFunction::ModifiedBesselI, Nu(), x)}),
                make_mul({symbol(res.constants[1]),
                          special_function(SpecialFunction::ModifiedBesselK, Nu(), x)})});
  check(expr_equal(res.family, expected),
        "família é EXATAMENTE C#1·I_ν(x)+C#2·K_ν(x) (sinal − na forma canônica troca o par)");
  check(res.conditions.has_positive(X()), "domínio x>0 viaja também na família modificada");
}

void edo008_negativos() {
  group("edo008_negativos");
  check_negative_residual_inconsistency();
  check_negative_structural_and_arguments();
  check_negative_ivp_singular_point();
}

// ===== Controle numérico independente (integrador existente vs soluções elementares) =====

// |got − golden| ≤ tol em aritmética Integer/Racional EXATA (sem double no veredicto).
bool within_tolerance(const Rational& got, const Rational& golden, const Rational& tol) {
  const Integer numerator =
      got.numerator() * golden.denominator() - golden.numerator() * got.denominator();
  const Integer denominator = got.denominator() * golden.denominator();
  const Integer abs_numerator = numerator.is_negative() ? -numerator : numerator;
  return abs_numerator * tol.denominator() <= tol.numerator() * denominator;
}

// Sistema do integrador para u''+(1/x)u'+(1−1/(4x²))u=0 (canônica ν=1/2 monizada):
// u'=v, v'=−v/x−(1−1/(4x²))u. O CONTRATO do integrador exige condições INICIAIS RACIONAIS
// (transcendentes são recusados honestamente — src/numeric/ode.cpp read_initial), então as ICs
// elementares de y_e=sen(x)/√x em x=1 ENTRAM como racionais de 18 casas vindos de mpmath dps40:
// sen(1)=0.8414709848078965 and y'(1)=cos(1)−sen(1)/2=0.1195668134641915 (o fator 1/2 da regra
// do produto!). Erro de IC ~1e-18 × condicionamento local ⇒ insignificante frente a 1e-7.
OdeSystem half_integer_system() {
  const Expression u = symbol("u");
  const Expression v = symbol("v");
  const Expression U = custom_function(u.symbol_identity(), {X()});
  const Expression V = custom_function(v.symbol_identity(), {X()});
  OdeSystem system;
  const Expression rhs_v =
      make_add({make_mul({number(-1), pow(X(), number(-1)), V}),
                make_mul({number(-1),
                          make_add({number(1), make_mul({rational(-1, 4), pow(X(), number(-2))})}),
                          U})});
  system.equations = {cond_equal(derivative_term(u, {1}), V),
                      cond_equal(derivative_term(v, {1}), rhs_v)};
  system.conditions = {
      cond_equal(custom_function(u.symbol_identity(), {number(1)}),
                 rational(841470984807896507LL, 1000000000000000000LL)),
      cond_equal(custom_function(v.symbol_identity(), {number(1)}),
                 rational(119566813464191464LL, 1000000000000000000LL))};
  system.unknowns = {u, v};
  system.variable = X();
  return system;
}

void check_half_integer_probe(long long endpoint, const Rational& golden) {
  OdeOptions options;
  options.starting_step = Rational(1, 100);
  const OdeSolution solution =
      ode_solve_numeric(half_integer_system(), OdeRange{number(1), number(endpoint)}, options);
  const Rational reached_u =
      solution.status == NumericStatus::Converged
          ? interpolate(solution.branches[0], 0, Rational(endpoint)).value
          : Rational();
  check(solution.status == NumericStatus::Converged &&
            within_tolerance(reached_u, golden, Rational(1, 10000000)),
        "numeric-evidence: integrador reproduz sen(x)/√x (=J_{1/2} até constante) em x=" +
            std::to_string(endpoint));
}

void edo008_numeric_evidence_meio_inteiro() {
  group("edo008_numeric_evidence_meio_inteiro");
  // Pegadinha ν=1/2 via rota INDEPENDENTE: J_{1/2}(x)=√(2/(πx))·sin(x) foi conferida em mpmath
  // dps60 (diferença 0.0 nas pontas 2 e 3 — numeric-evidence). Logo u(x)=sen(x)/√x resolve a
  // canônica ν=1/2, e o INTEGRADOR NUMÉRICO existente deve reproduzir esse trajeto. Goldens em
  // Racionais exatos vindos de mpmath dps60 (escala 1e18 — 1e19 NÃO cabe em long long):
  check_half_integer_probe(2, Rational(642970376623918016LL, 1000000000000000000LL));
  check_half_integer_probe(3, Rational(81475674641406498LL, 1000000000000000000LL));
}

// ===== GAP-AL/SHC-064 — canonicalização pré-leitura Laurent =====
// O MESMO objeto matemático recebe o MESMO veredito sob formas SINTÁTICAS diferentes: potências
// INTEIRAS aninhadas (pow(pow(x,2),-1)), produtos aninhados (mul(1,...)) e wrappers triviais
// denotam x^(−2); só expoentes inteiros compõem sem hipótese extra, logo formas fracionárias ou
// fora-da-classe CONTINUAM recusando (ausência honesta preservada — recusa nunca vira falha de TU).

// Bessel monizada y''+(1/x)y'+(1−c₀)x⁰y=0 com c₀ em qualquer forma-sintaxe dada.
OdeSpec laurent_shape_spec(const Expression& parameter, const Expression& c0) {
  OdeSpec spec;
  spec.kind = OdeClass::SpecialODE;
  spec.parameter = parameter;
  const Expression x = X();
  spec.coeffs = {c0, pow(x, number(-1)), number(1)};
  return spec;
}

// ===== GAP-AL/SHC-064
void edo008_2_canon_nu_um_duas_formas() {
  group("edo008_2_canon_nu_um_duas_formas");
  // ν=1 explícito: a MESMA EDO-de-Bessel monizada em duas sintaxes deve dar o MESMO veredito
  // (preenchia o achado cycle-10: direto publicava, aninhado recusava). Esperado [exact]:
  // y''+(1/x)y'+(1−1/x²)y=0 é a canônica de Bessel dividida por x² com ν=1 ⇒ {J₁, Y₁}.
  const Expression x = X();
  const Expression one = rational(1, 1);
  const OdeSpec direto =
      laurent_shape_spec(one, make_add({number(1), make_mul({number(-1), pow(x, number(-2))})}));
  const OdeSpec aninhado = laurent_shape_spec(
      one, make_add({number(1),
                     make_mul({number(-1), make_mul({number(1), pow(pow(x, number(2)), number(-1))})})}));
  const SymbolicOdeResult r_direto = symmath::ode_solve_exact(direto);
  const SymbolicOdeResult r_aninhado = symmath::ode_solve_exact(aninhado);
  check(!r_direto.family.is_null() && r_aninhado.family.is_null() == false,
        "nu=1: ambas as formas PUBLICAM (assimetria GAP-AL fechada)");
  check(expr_equal(r_direto.family, r_aninhado.family),
        "nu=1: família é IDÊNTICA entre as duas sintaxes (veredito segue o objeto, não a AST)");
  if (r_aninhado.family.is_null() || r_aninhado.constants.size() != 2) return;
  const Expression expected =
      make_add({make_mul({symbol(r_aninhado.constants[0]),
                          special_function(SpecialFunction::BesselJ, one, x)}),
                make_mul({symbol(r_aninhado.constants[1]),
                          special_function(SpecialFunction::BesselY, one, x)})});
  check(expr_equal(r_aninhado.family, expected),
        "família é EXATAMENTE C#1·J₁(x)+C#2·Y₁(x) (montada à mão — [exact])");
  check(r_aninhado.conditions.has_positive(X()), "domínio declarado x>0 viaja na forma aninhada");
}

void edo008_2_canon_wrappers_e_aninhado_generico() {
  group("edo008_2_canon_wrappers_e_aninhado_generico");
  // Vizinhos da família com ν GENERAL: wrapper +0, x·1 dentro da base e potência aninhada devem
  // publicar a MESMA família canônica {J_ν, Y_ν} da forma direta já pineada em outro grupo.
  const Expression x = X();
  const Expression direct_c0 =
      make_add({number(1), make_mul({number(-1), pow(Nu(), number(2)), pow(x, number(-2))})});
  const Expression x_wrapper =
      make_add({number(1), make_mul({number(-1), pow(Nu(), number(2)),
                                     pow(make_mul({x, number(1)}), number(-2))})});
  const Expression x_nested =
      make_add({number(1), make_mul({number(-1), pow(Nu(), number(2)),
                                     pow(pow(x, number(2)), number(-1))})});
  const std::vector<OdeSpec> wrapped = {
      laurent_shape_spec(Nu(), make_add({direct_c0, number(0)})),   // wrapper expr+0
      laurent_shape_spec(Nu(), x_wrapper),                          // x·1 dentro da base
      laurent_shape_spec(Nu(), x_nested)};                          // potência aninhada
  for (std::size_t i = 0; i < wrapped.size(); ++i) {
    const SymbolicOdeResult res = symmath::ode_solve_exact(wrapped[i]);
    check(!res.family.is_null() && res.residual_verified && res.constants.size() == 2,
          "forma canonicizada publicada com resíduo provado (wrapper/aninhado índice " +
              std::to_string(i) + ")");
    if (res.family.is_null() || res.constants.size() != 2) continue;
    const Expression expected =
        make_add({make_mul({symbol(res.constants[0]),
                            special_function(SpecialFunction::BesselJ, Nu(), x)}),
                  make_mul({symbol(res.constants[1]),
                            special_function(SpecialFunction::BesselY, Nu(), x)})});
    check(expr_equal(res.family, expected),
          "família é EXATAMENTE C#1·J_ν(x)+C#2·Y_ν(x) para toda sintaxe equivalente");
  }
}

void edo008_2_canon_recusas_permanecem() {
  group("edo008_2_canon_recusas_permanecem");
  // NEGATIVOS: canonicalização NÃO vira publicação-indecorosa. (a) grau>2 aninhado tira o suporte
  // de {2c−2,−2} ⇒ NotSupported; (b) expoente fracionário aninhado não compõe sem hipótese ⇒
  // NotSupported; (c) ν simbólico ausente dos coeficientes ⇒ δ inconsistente ⇒ AUSÊNCIA tipada
  // (recusa-honesta que PERMANECE — medido PRE e POST idênticos: resource-limit nas duas formas).
  const Expression x = X();
  const OdeSpec grau_seis = laurent_shape_spec(
      Nu(), make_add({number(1), make_mul({number(-1), pow(pow(x, number(-2)), number(3))})}));
  check(symmath::ode_solve_exact(grau_seis).failure == FailureKind::NotSupported,
        "pow(pow(x,-2),3): recusa nomeada NotSupported (suporte fora da classe)");
  const OdeSpec fracionario = laurent_shape_spec(
      Nu(), make_add({number(1),
                      make_mul({number(-1), pow(pow(x, number(2)), rational(-1, 2))})}));
  check(symmath::ode_solve_exact(fracionario).failure == FailureKind::NotSupported,
        "(x²)^(−1/2): recusa nomeada (expoente fracionário não compõe sem positive)");
  const OdeSpec descompasso =
      laurent_shape_spec(Nu(), make_add({number(1), make_mul({number(-1), pow(x, number(-2))})}));
  const SymbolicOdeResult descompasso_res = symmath::ode_solve_exact(descompasso);
  check(descompasso_res.family.is_null() &&
            descompasso_res.failure == FailureKind::ResourceLimit &&
            !descompasso_res.residual_verified,
        "ν simbólico fora dos coeficientes: AUSÊNCIA tipada mantida (δ não proof — honestidade)");
}

int run_special_functions() {
  edo008_1_regras_de_derivada();
  edo008_1_forma_canonica();
  edo008_2_escala_tres_x();
  edo008_2_mudanca_bessel_sobre_x2();
  edo008_2_canon_nu_um_duas_formas();
  edo008_2_canon_wrappers_e_aninhado_generico();
  edo008_2_canon_recusas_permanecem();
  edo008_2_bessel_modificada();
  edo008_2_peso_y_menos_x_ao_quadrado();
  edo008_3_airy_parametrica();
  edo008_negativos();
  edo008_numeric_evidence_meio_inteiro();
  return report("edo008 funcoes especiais");
}

}  // namespace

SYM_MATH_REGISTER("special_functions", "solver", run_special_functions)