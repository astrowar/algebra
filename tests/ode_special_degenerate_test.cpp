// ode_special_degenerate — pins de lib dos ramos de parâmetro degenerado
// de `src/solver/ode_special.cpp` (TEST_IMPROVEMENT_PLAN P1): portas
// estruturais (parâmetro ausente, qx não-homogêneo, aridade de coeffs),
// quantização de Hermite (n∈ℕ₀ apenas) e fábricas de funções especiais
// com entradas fora do domínio. As recusas aqui são CONTRATO (ausência
// tipada), não acidentes: cada uma foi medida contra o motor rebuildado.
#include "harness.hpp"

#include <symmath/solver/ode_exact.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }

// Equação de Bessel canônica: y'' + (1/x)y' + (1 − ν²/x²)y = 0.
OdeSpec bessel_spec(const Expression& parameter) {
  OdeSpec spec;
  spec.kind = OdeClass::SpecialODE;
  spec.order = 2;
  spec.coeffs = {make_add({number(1),
                           make_mul({make_mul({number(-1), make_pow(symbol("nu"), number(2))}),
                                     make_pow(X(), number(-2))})}),
                 make_pow(X(), number(-1)),
                 number(1)};
  if (!parameter.is_null()) spec.parameter = parameter;
  return spec;
}

// Bessel com ordem NUMÉRICA concreta: o coeficiente de y usa ν² da própria ordem
// (1 − ν²/x²) e `parameter` carrega a mesma ν. (Trocar só `parameter` em bessel_spec
// manteria ν simbólico nos coeffs, desalinhado da ordem declarada.)
OdeSpec bessel_spec_numeric(const Expression& nu) {
  OdeSpec spec;
  spec.kind = OdeClass::SpecialODE;
  spec.order = 2;
  spec.coeffs = {make_add({number(1),
                           make_mul({make_mul({number(-1), make_pow(nu, number(2))}),
                                     make_pow(X(), number(-2))})}),
                 make_pow(X(), number(-1)),
                 number(1)};
  spec.parameter = nu;
  return spec;
}

OdeSpec hermite_spec(const Expression& constant) {
  OdeSpec spec;
  spec.kind = OdeClass::HermiteEigenfunction;
  spec.order = 2;
  spec.coeffs = {make_add({constant, make_mul({number(-1), make_pow(X(), number(2))})}),
                 number(0),
                 number(1)};
  return spec;
}

void test_bessel_parameter_gates() {
  group("ode_special_bessel_gates");
  // Sem parâmetro: a camada Airy não casa a forma de Bessel => InvalidArgument
  // (contrato anterior preservado byte a byte).
  const SymbolicOdeResult no_param = ode_solve_exact(bessel_spec(Expression{}));
  check(no_param.failure == FailureKind::InvalidArgument && no_param.family.is_null(),
        "Bessel sem parâmetro: InvalidArgument, família nula");
  // qx não-nulo (não-homogênea) => NotSupported, mesmo com parâmetro.
  OdeSpec non_hom = bessel_spec(symbol("nu"));
  non_hom.qx = number(1);
  const SymbolicOdeResult r = ode_solve_exact(non_hom);
  check(r.failure == FailureKind::NotSupported && r.family.is_null(),
        "Bessel com qx (não-homogênea): NotSupported");
  // Aridade de coeffs != 3 => InvalidArgument.
  OdeSpec short_coeffs = bessel_spec(symbol("nu"));
  short_coeffs.coeffs.pop_back();
  check(ode_solve_exact(short_coeffs).failure == FailureKind::InvalidArgument,
        "Bessel com 2 coeffs: InvalidArgument");
  // Parâmetro simbólico fecha a base {J_ν, Y_ν} com resíduo provado
  // (a família {J_ν, J_−ν} nunca é publicada: colapsa para ν∈ℤ).
  const SymbolicOdeResult sym = ode_solve_exact(bessel_spec(symbol("nu")));
  check(sym.failure == FailureKind::None && sym.residual_verified && sym.constants.size() == 2,
        "Bessel ν simbólico: família de 2 constantes com resíduo provado");
  // Ordens NUMÉRICAS concretas (coeffs e parameter alinhados em ν): ν=0 e ν=1
  // fecham a base {J_ν, Y_ν} com resíduo provado, como o simbólico.
  for (const Expression& nu : {number(0), number(1)}) {
    const SymbolicOdeResult r = ode_solve_exact(bessel_spec_numeric(nu));
    check(r.failure == FailureKind::None && r.residual_verified && r.constants.size() == 2,
          "Bessel ν numérico concreto: família de 2 constantes com resíduo provado");
  }
  // ν=1/2 (ν²=1/4) também fecha a base {J_ν, Y_ν} com resíduo provado.
  const SymbolicOdeResult half = ode_solve_exact(bessel_spec_numeric(rational(1, 2)));
  check(half.failure == FailureKind::None && half.residual_verified && half.constants.size() == 2,
        "Bessel ν=1/2: família de 2 constantes com resíduo provado");
}

void test_airy_degenerate() {
  group("ode_special_airy_degenerado");
  // y'' = 0 (coeficiente de y nulo, sem parâmetro): fora da camada Airy
  // (que exige termo ±x·y) => InvalidArgument, não engole o degenerado.
  OdeSpec spec;
  spec.kind = OdeClass::SpecialODE;
  spec.order = 2;
  spec.coeffs = {number(0), number(0), number(1)};
  const SymbolicOdeResult r = ode_solve_exact(spec);
  check(r.failure == FailureKind::InvalidArgument && r.family.is_null(),
        "y''=0 sem parâmetro: InvalidArgument (degenerado não vira Airy)");
  // IVP sobre família Airy: fixar constantes exigiria avaliar Ai/Bi — ausente
  // por decisão (avaliação numérica opt-in desligada), nunca valor chutado.
  OdeSpec airy;
  airy.kind = OdeClass::SpecialODE;
  airy.order = 2;
  airy.coeffs = {make_mul({number(-1), X()}), number(0), number(1)};
  const SymbolicIvResult iv = ode_solve_ivp(airy, {{0, number(0), number(1)}});
  check(iv.failure == FailureKind::NotSupported && !iv.determined && !iv.inconsistent &&
            iv.solution.is_null(),
        "IVP Airy: NotSupported honesto, solução nula");
}

void test_hermite_quantization() {
  group("ode_special_hermite_quantizacao");
  // Constante 2n+1 com n∈ℕ₀ pequeno: publica autoestador com resíduo.
  for (const long long constant : {1LL, 3LL, 5LL}) {
    const SymbolicOdeResult r = ode_solve_exact(hermite_spec(number(constant)));
    check(r.failure == FailureKind::None && r.residual_verified && r.constants.size() == 1,
          "Hermite 2n+1=" + std::to_string(constant) + ": autoestador publicado e provado");
  }
  // Fora da quantização: n<0 (constante -1/-3), par (0, 2) e simbólica.
  for (const Expression& constant :
       {number(-1), number(-3), number(0), number(2), symbol("e")}) {
    const SymbolicOdeResult r = ode_solve_exact(hermite_spec(constant));
    check(r.failure == FailureKind::NotSupported && r.family.is_null(),
          "Hermite constante fora de 2ℕ₀+1: NotSupported, família nula");
  }
  // Sem coeffs / ordem errada: NotSupported (forma não prova).
  OdeSpec no_coeffs;
  no_coeffs.kind = OdeClass::HermiteEigenfunction;
  no_coeffs.order = 2;
  check(ode_solve_exact(no_coeffs).failure == FailureKind::NotSupported,
        "Hermite sem coeffs: NotSupported");
  // A forma é de SEGUNDA ordem: 3 coeffs (y, y', y'') exigem order=2 — ordem
  // declarada incompatível com a aridade dos coeffs é entrada fora do domínio
  // (precedente: rational_coefficients_valid recusa order != coeffs.size()-1 com
  // InvalidArgument), não um campo ignorado.
  OdeSpec wrong_order = hermite_spec(number(1));
  wrong_order.order = 1;
  const SymbolicOdeResult ro = ode_solve_exact(wrong_order);
  check(ro.failure == FailureKind::InvalidArgument && ro.family.is_null(),
        "Hermite order=1 com 3 coeffs: InvalidArgument (order deve ser 2)");
}

void test_special_factories_degenerate() {
  group("ode_special_fabricas_degeneradas");
  check(special_function(SpecialFunction::BesselJ, Expression{}, X()).is_null(),
        "special_function(BesselJ, ordem nula, x): ausência");
  check(special_function(SpecialFunction::BesselJ, number(1), Expression{}).is_null(),
        "special_function(BesselJ, 1, argumento nulo): ausência");
  check(special_function(SpecialFunction::None, number(1), X()).is_null(),
        "special_function(None): ausência");
  check(special_function(SpecialFunction::AiryAi, number(1), X()).is_null(),
        "special_function(AiryAi): aridade 1 só via airy_function");
  check(airy_function(SpecialFunction::AiryAi, Expression{}).is_null(),
        "airy_function(AiryAi, argumento nulo): ausência");
  check(airy_function(SpecialFunction::None, X()).is_null(), "airy_function(None): ausência");
  check(special_derivative(Expression{}, X()).has_value() == false,
        "special_derivative(nulo): ausência tipada");
}

}  // namespace

int symmath_suite_ode_special_degenerate() {
  test_bessel_parameter_gates();
  test_airy_degenerate();
  test_hermite_quantization();
  test_special_factories_degenerate();
  return report("ode_special_degenerate OK");
}

SYM_MATH_REGISTER("ode_special_degenerate", "ode_families", symmath_suite_ode_special_degenerate)
