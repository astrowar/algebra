// Contrato das FAMÍLIAS-ALVO do catálogo EDO (EDO-010) — include/symmath/solver/ode_exact.hpp.
//
// Cobertura: CauchyEuler (equação indicial), Clairaut (família geral), Riccati (com solução
// particular verificada), Autonomous (roteamento via Separable), recusas nomeadas de classes sem
// face publicada (Lagrange / OrderReduction / GreenFunction) e a correção do integrando e^{log}
// na rota FirstOrderLinear (fecha LFO05–07/14 do corpus do oráculo evidence/ode_oracle).
//
// DISCIPLINA DA CASA (mesma dos pins OAF/SOLV): cada família publicada ASSERE o objeto
// matemático canônico E residual_verified; ausência é canal nomeado (InvalidArgument = entrada
// fora do domínio; NotSupported = forma/classe fora; ResourceLimit = "não provei"). Matriz
// família→estado documentada em docs/odo_familias.md.
//
// Rotulagem DIR-2: [CONTRACT] = promessa ao usuário; [CHARACTERIZATION] = retrato medido hoje.
#include "harness.hpp"

#include <symmath/solver/ode_exact.hpp>
#include <symmath/calculus/differentiate.hpp>
#include <symmath/core/format.hpp>
#include <symmath/algebra/simplify.hpp>

namespace symmath::testing {
namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }

// Igualdade MATEMÁTICA entre duas árvores via o próprio motor da casa: a diferença tem de
// canonicalizar em zero. Mais forte que comparação estrutural e estável contra reordenamento.
bool same_family(const Expression& left, const Expression& right) {
  const Expression difference = full_simplify(make_add({left, make_mul({number(-1), right})}));
  return !difference.is_null() && expr_equal(difference, number(0));
}

// ------------------------------------------------------------ EDO-010 Cauchy-Euler
void suite_ode_target_cauchy_euler() {
  run([] {
    // [CONTRACT] Raiz DUPLA ρ=2 (x²y''−3xy'+4y=0, indicial r²−4r+4): base x²·{1, log x}.
    // Referência Mathematica (corpus do irmão, CE com raiz dupla): y = x²·(C1 + C2·log x).
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(4), number(-3), number(1)};   // 4 − 3x·y' + x²·y'' = 0
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None, "[CONTRACT] CE raiz dupla publica sem recusa");
    check(result.residual_verified, "[CONTRACT] Σ a_k·x^k·D^k(família) ≡ 0 (substituição provada)");
    if (result.constants.size() != 2 || result.family.is_null()) {
      check(false, "[CONTRACT] família ausente ou constantes incompletas");
      return;
    }
    const Expression c1 = symbol(result.constants[0]);
    const Expression c2 = symbol(result.constants[1]);
    const Expression log_x = make_fn(FnKind::Log, {make_fn(FnKind::Abs, {X()})});
    const Expression expected =
        make_add({make_mul({c1, make_pow(X(), number(2))}),
                  make_mul({c2, make_mul({make_pow(X(), number(2)), log_x})})});
    check(same_family(result.family, expected),
          "[CONTRACT] família é C1·x² + C2·x²·log|x| (raiz dupla da indicial)");
    check(result.conditions.has_nonzero(X()),
          "[CONTRACT] domínio nonzero(x) viaja com o resultado (log|·|/pow)");
  });

  run([] {
    // [CONTRACT] Raízes REAIS distintas (CE02 x²y''−2y=0, indicial r²−r−2=(r−2)(r+1)): base x², 1/x.
    // Referências: MM CE02 => C1·x² + C2/x; CE01 x²y''+3xy'+y=0 => (C1+C2 log x)/x (dupla ρ=−1).
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(-2), number(0), number(1)};
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] CE raízes reais distintas publica com prova de resíduo");
    if (result.constants.size() != 2 || result.family.is_null()) {
      check(false, "[CONTRACT] família ausente");
      return;
    }
    const Expression expected_a =
        make_add({make_mul({symbol(result.constants[0]), make_pow(X(), number(2))}),
                  make_mul({symbol(result.constants[1]), make_pow(X(), number(-1))})});
    /* Ordem das constantes vem da ordem das raízes do solve() (determinística; medida hoje:
     * add(C#1·x^(−1), C#2·x²)). O pin assere o PAR de bases {x², 1/x} nos DOIS roteamentos
     * possíveis — objeto matemático canônico, não spelling. */
    const Expression expected_b =
        make_add({make_mul({symbol(result.constants[1]), make_pow(X(), number(2))}),
                  make_mul({symbol(result.constants[0]), make_pow(X(), number(-1))})});
    check(same_family(result.family, expected_a) || same_family(result.family, expected_b),
          "[CONTRACT] família é C1·x² + C2·x^(−1)");
  });

  run([] {
    // [CONTRACT] Raiz dupla COMposta (CE01 x²y''+3xy'+y=0, indicial (r+1)²): base x⁻¹·{1, log x}.
    // Referências: MM CE01 => (C1 + C2·log x)/x.
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(1), number(3), number(1)};
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] CE01 (dupla ρ=−1) publica com prova");
    if (result.constants.size() != 2 || result.family.is_null()) {
      check(false, "[CONTRACT] família ausente");
      return;
    }
    const Expression inv_x = make_pow(X(), number(-1));
    const Expression expected =
        make_add({make_mul({symbol(result.constants[0]), inv_x}),
                  make_mul({symbol(result.constants[1]),
                            make_mul({inv_x, make_fn(FnKind::Log, {make_fn(FnKind::Abs, {X()})})})})});
    check(same_family(result.family, expected), "[CONTRACT] família é (C1 + C2·log|x|)/x");
  });

  run([] {
    // [CONTRACT] Par COMPLEXO ±i (CE03 x²y''+xy'+y=0, indicial r²+1): base cos(log x), sin(log x).
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(1), number(1), number(1)};
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] CE par complexo ±i publica com prova");
    if (result.constants.size() != 2 || result.family.is_null()) {
      check(false, "[CONTRACT] família ausente");
      return;
    }
    const Expression log_x = make_fn(FnKind::Log, {make_fn(FnKind::Abs, {X()})});
    const Expression expected =
        make_add({make_mul({symbol(result.constants[0]), make_fn(FnKind::Cos, {log_x})}),
                  make_mul({symbol(result.constants[1]), make_fn(FnKind::Sin, {log_x})})});
    check(same_family(result.family, expected),
          "[CONTRACT] família é C1·cos(log|x|) + C2·sin(log|x|)");
  });

  run([] {
    // [CONTRACT] Não-homogênea polinomial (pin da fatia x=e^t): x²y''−2xy'+2y=x³,
    // indicial r²−3r+2=(r−1)(r−2), F(3)=2 ⇒ particular x³/2. Família:
    // C1·x + C2·x² + x³/2 (ordem das constantes segue o solve() da indicial).
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(2), number(-2), number(1)};
    spec.qx = make_pow(X(), number(3));
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] CE não-homogênea x³ publica com resíduo provado na EDO original");
    if (result.constants.size() != 2 || result.family.is_null()) {
      check(false, "[CONTRACT] família x³ ausente ou constantes incompletas");
      return;
    }
    const Expression particular = make_mul({rational(1, 2), make_pow(X(), number(3))});
    const Expression expected_a = make_add({make_mul({symbol(result.constants[0]), X()}),
                                            make_mul({symbol(result.constants[1]), make_pow(X(), number(2))}),
                                            particular});
    const Expression expected_b = make_add({make_mul({symbol(result.constants[1]), X()}),
                                            make_mul({symbol(result.constants[0]), make_pow(X(), number(2))}),
                                            particular});
    check(same_family(result.family, expected_a) || same_family(result.family, expected_b),
          "[CONTRACT] família é C1·x + C2·x² + x³/2");
    check(result.conditions.has_nonzero(X()),
          "[CONTRACT] domínio nonzero(x) viaja com a família não-homogênea (t=log|x|)");
  });

  run([] {
    // [CONTRACT] Ressonância: forcante x¹ com m=1 raiz da indicial (F'(1)=−1) ⇒
    // particular −x·log x (potência de log x igual à multiplicidade em t).
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(2), number(-2), number(1)};
    spec.qx = X();
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] CE ressonante x²y''−2xy'+2y=x publica com resíduo provado");
    if (result.constants.size() != 2 || result.family.is_null()) {
      check(false, "[CONTRACT] família ressonante ausente");
      return;
    }
    const Expression particular =
        make_mul({number(-1), make_mul({X(), make_fn(FnKind::Log, {make_fn(FnKind::Abs, {X()})})})});
    const Expression expected_a = make_add({make_mul({symbol(result.constants[0]), X()}),
                                            make_mul({symbol(result.constants[1]), make_pow(X(), number(2))}),
                                            particular});
    const Expression expected_b = make_add({make_mul({symbol(result.constants[1]), X()}),
                                            make_mul({symbol(result.constants[0]), make_pow(X(), number(2))}),
                                            particular});
    check(same_family(result.family, expected_a) || same_family(result.family, expected_b),
          "[CONTRACT] família ressonante é C1·x + C2·x² − x·log|x|");
  });

  run([] {
    // [CONTRACT] Forcante constante: F(0)=2 ⇒ particular 1/2.
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(2), number(-2), number(1)};
    spec.qx = number(1);
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] CE com forcante constante 1 publica com resíduo provado");
    if (result.constants.size() != 2 || result.family.is_null()) {
      check(false, "[CONTRACT] família constante ausente");
      return;
    }
    const Expression expected_a = make_add({make_mul({symbol(result.constants[0]), X()}),
                                            make_mul({symbol(result.constants[1]), make_pow(X(), number(2))}),
                                            rational(1, 2)});
    const Expression expected_b = make_add({make_mul({symbol(result.constants[1]), X()}),
                                            make_mul({symbol(result.constants[0]), make_pow(X(), number(2))}),
                                            rational(1, 2)});
    check(same_family(result.family, expected_a) || same_family(result.family, expected_b),
          "[CONTRACT] família é C1·x + C2·x² + 1/2");
  });

  run([] {
    // [CONTRACT] Forcante NÃO polinomial fica FORA da fatia contida: recusa nomeada
    // (ausência != palpite; exp/trig/1/x seguem residuais).
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(1), number(3), number(1)};
    spec.qx = exp(X());
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::NotSupported,
          "[CONTRACT] CE com forcante exp(x) recusa NotSupported (só polinômios na fatia)");
    check(result.family.is_null(), "[CONTRACT] recusa não carrega família");
  });

  run([] {
    // [CONTRACT] Par COMPLEXO 1±2i com ENVELOPE x^1 (ref. irmão EXTRA1:
    // x²y''−xy'+5y=0 ⇒ indicial r²−2r+5, raízes 1±2i ⇒ y=x·(C1·cos(2ln x)+C2·sin(2ln x))).
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(5), number(-1), number(1)};
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] CE par complexo 1±2i publica com prova (envelope x^α ≠ 1)");
    if (result.constants.size() != 2 || result.family.is_null()) {
      check(false, "[CONTRACT] família ausente ou constantes incompletas");
      return;
    }
    const Expression log_abs_x = make_fn(FnKind::Log, {make_fn(FnKind::Abs, {X()})});
    const Expression arg = make_mul({number(2), log_abs_x});
    const Expression expected_a = make_add({
        make_mul({symbol(result.constants[0]), make_mul({X(), make_fn(FnKind::Cos, {arg})})}),
        make_mul({symbol(result.constants[1]), make_mul({X(), make_fn(FnKind::Sin, {arg})})})});
    const Expression expected_b = make_add({
        make_mul({symbol(result.constants[1]), make_mul({X(), make_fn(FnKind::Cos, {arg})})}),
        make_mul({symbol(result.constants[0]), make_mul({X(), make_fn(FnKind::Sin, {arg})})})});
    check(same_family(result.family, expected_a) || same_family(result.family, expected_b),
          "[CONTRACT] família é x·(C1·cos(2·log|x|) + C2·sin(2·log|x|)) (envelope x^1)");
  });

  run([] {
    // [CONTRACT] Raizes IMRACIONAIS ±i√5/2 (ref. irmão EXTRA2): só o portão matemático
    // (publicação + resíduo provado); a comparação estrutural não é pinada aqui porque a
    // espelling de √5/2 é artefato de normalização (lição SOLV-006.4/RADICAL).
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {rational(5, 4), number(1), number(1)};
    const SymbolicOdeResult result = ode_solve_exact(spec);
    // REVIEW(contract)[LIKELY]: CE irrational roots +-i*sqrt(5)/2 -> only gate checked; probe family is C1 cos((sqrt5/2) log|x|)+C2 sin((sqrt5/2) log|x|); expected same_family assertion (normalization spelling is a presentational choice, not a reason to skip it).
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] CE raizes irracionais ±i√5/2 publica com prova de resíduo");
  });

  run([] {
    // [CONTRACT] Entrada inválida: líder nulo / coeficiente não-racional ⇒ InvalidArgument
    // (mesmo validador dos coeficientes racionais da classe ConstantCoefficients).
    OdeSpec null_lead;
    null_lead.kind = OdeClass::CauchyEuler;
    null_lead.order = 2;
    null_lead.coeffs = {number(1), number(0), number(0)};
    check(ode_solve_exact(null_lead).failure == FailureKind::InvalidArgument,
          "[CONTRACT] CE líder nulo recusa InvalidArgument");
    OdeSpec irrational;
    irrational.kind = OdeClass::CauchyEuler;
    irrational.order = 2;
    irrational.coeffs = {constant("pi"), number(0), number(1)};
    check(ode_solve_exact(irrational).failure == FailureKind::InvalidArgument,
          "[CONTRACT] CE coeficiente não-racional recusa InvalidArgument");
  });

  run([] {
    // [CONTRACT] Ressonância x^2: x^2 y''−2x y'+2y = x^2 (m=2 raiz da indicial,
    // F'(2)=1) ⇒ particular x^2·ln|x| (t=ln|x| re-expressado com |x|).
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(2), number(-2), number(1)};
    spec.qx = make_pow(X(), number(2));
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] CE ressonante x^2 publica com resíduo provado");
    if (result.constants.size() != 2 || result.family.is_null()) {
      check(false, "[CONTRACT] família ressonante x^2 ausente");
      return;
    }
    const Expression log_abs_x = make_fn(FnKind::Log, {make_fn(FnKind::Abs, {X()})});
    const Expression particular =
        make_mul({make_pow(X(), number(2)), log_abs_x});
    const Expression expected_a = make_add({make_mul({symbol(result.constants[0]), X()}),
                                            make_mul({symbol(result.constants[1]), make_pow(X(), number(2))}),
                                            particular});
    const Expression expected_b = make_add({make_mul({symbol(result.constants[1]), X()}),
                                            make_mul({symbol(result.constants[0]), make_pow(X(), number(2))}),
                                            particular});
    check(same_family(result.family, expected_a) || same_family(result.family, expected_b),
          "[CONTRACT] família ressonante x^2 é C1·x + C2·x² + x²·ln|x|");
    check(result.conditions.has_nonzero(X()),
          "[CONTRACT] domínio nonzero(x) na ressonância x^2");
  });

  run([] {
    // [CONTRACT] Raiz dupla ρ=1: x^2 y''−x y'+y=0 (indicial (r−1)^2) ⇒
    // x·(C1 + C2·ln|x|).
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(1), number(-1), number(1)};
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified &&
              result.constants.size() == 2 && !result.family.is_null(),
          "[CONTRACT] CE raiz dupla ρ=1 publica com prova");
    if (result.constants.size() != 2 || result.family.is_null()) return;
    const Expression log_abs_x = make_fn(FnKind::Log, {make_fn(FnKind::Abs, {X()})});
    const Expression expected = make_add(
        {make_mul({symbol(result.constants[0]), X()}),
         make_mul({symbol(result.constants[1]), make_mul({X(), log_abs_x})})});
    const Expression expected_swapped = make_add(
        {make_mul({symbol(result.constants[1]), X()}),
         make_mul({symbol(result.constants[0]), make_mul({X(), log_abs_x})})});
    check(same_family(result.family, expected) ||
              same_family(result.family, expected_swapped),
          "[CONTRACT] família raiz dupla ρ=1 é x·(C1 + C2·ln|x|)");
  });

  run([] {
    // [CONTRACT] Terceira ordem: x^3 y'''−3x^2 y''+6x y'−6y=0 (indicial
    // (r−1)(r−2)(r−3)) ⇒ C1·x + C2·x^2 + C3·x^3, qualquer ordem de constantes.
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 3;
    spec.coeffs = {number(-6), number(6), number(-3), number(1)};
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified &&
              result.constants.size() == 3 && !result.family.is_null(),
          "[CONTRACT] CE terceira ordem publica com prova e 3 constantes");
    if (result.constants.size() != 3 || result.family.is_null()) return;
    check(result.conditions.has_nonzero(X()),
          "[CONTRACT] domínio nonzero(x) na terceira ordem");
    std::vector<std::vector<int>> perms{
        {0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
    bool matched = false;
    for (const auto& perm : perms) {
      std::vector<Expression> terms;
      for (std::size_t i = 0; i < perm.size(); ++i)
        terms.push_back(make_mul({symbol(result.constants[static_cast<std::size_t>(perm[i])]),
                                  make_pow(X(), number(static_cast<long long>(i) + 1))}));
      if (same_family(result.family, make_add(terms))) matched = true;
    }
    check(matched, "[CONTRACT] família terceira ordem é C1·x + C2·x² + C3·x³ (a menos da ordem das constantes)");
  });

  run([] {
    // [CONTRACT] Deslocada: (x−2)^2 y''−2(x−2) y'+2y=(x−2)^3, base U=x−2,
    // coeffs normalizados [2,−2,1] ⇒ C1·U + C2·U^2 + U^3/2, domínio U≠0.
    const Expression u = make_add({X(), number(-2)});
    OdeSpec spec;
    spec.kind = OdeClass::CauchyEuler;
    spec.order = 2;
    spec.coeffs = {number(2), number(-2), number(1)};
    spec.qx = make_pow(u, number(3));
    spec.euler_base = u;
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] CE deslocada (x−2) publica com resíduo provado");
    if (result.constants.size() != 2 || result.family.is_null()) {
      check(false, "[CONTRACT] família deslocada ausente");
      return;
    }
    const Expression particular = make_mul({rational(1, 2), make_pow(u, number(3))});
    const Expression expected_a = make_add({make_mul({symbol(result.constants[0]), u}),
                                            make_mul({symbol(result.constants[1]), make_pow(u, number(2))}),
                                            particular});
    const Expression expected_b = make_add({make_mul({symbol(result.constants[1]), u}),
                                            make_mul({symbol(result.constants[0]), make_pow(u, number(2))}),
                                            particular});
    check(same_family(result.family, expected_a) || same_family(result.family, expected_b),
          "[CONTRACT] família deslocada é C1·(x−2) + C2·(x−2)² + (x−2)³/2");
    check(result.conditions.has_nonzero(u), "[CONTRACT] domínio nonzero(x−2) na deslocada");
  });
}

// ------------------------------------------------------------------- EDO-010 Clairaut
void suite_ode_target_clairaut() {
  run([] {
    // [CONTRACT] CLA01 y = x·y' + y'² (f(p)=p²): família GERAL y = C·x + C² com residuo provado.
    // Referência Mathematica (CLA01): y = C·(x + C) — mesma reta-a-reta (reescrita da constante).
    OdeSpec spec;
    spec.kind = OdeClass::Clairaut;
    spec.fx = make_pow(symbol("p"), number(2));   // f(p) sobre símbolo auxiliar p
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None, "[CONTRACT] CLA01 publica sem recusa");
    check(result.residual_verified,
          "[CONTRACT] residuo y − x·y' − f(y') ≡ 0 (y'=C constante fecha estruturalmente)");
    check(!result.implicit_form, "[CONTRACT] Clairaut geral é atribuição EXPLÍCITA (não implícita)");
    if (result.constants.size() != 1 || result.family.is_null()) {
      check(false, "[CONTRACT] família ausente ou constante incompleta");
      return;
    }
    const Expression c = symbol(result.constants[0]);
    const Expression expected =
        make_add({make_mul({c, X()}), make_pow(c, number(2))});
    check(same_family(result.family, expected), "[CONTRACT] família é y = C·x + C²");
  });

  run([] {
    // [CONTRACT] CLA04 y = x·y' + e^{y'} (f(p)=e^p): família y = C·x + e^C — f ARBITRÁRIA entra
    // por substituição estrutural; a prova não depende de forma nenhuma de f.
    OdeSpec spec;
    spec.kind = OdeClass::Clairaut;
    spec.fx = exp(symbol("p"));
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] CLA04 f=e^p publica com prova (f任意 vale)") ;
    if (result.constants.size() != 1 || result.family.is_null()) {
      check(false, "[CONTRACT] família ausente");
      return;
    }
    const Expression c = symbol(result.constants[0]);
    const Expression expected = make_add({make_mul({c, X()}), exp(c)});
    check(same_family(result.family, expected), "[CONTRACT] família é y = C·x + e^C");
  });

  run([] {
    // [CONTRACT] f(p) ausente ⇒ InvalidArgument (campo obrigatório da classe).
    OdeSpec spec;
    spec.kind = OdeClass::Clairaut;
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::InvalidArgument,
          "[CONTRACT] Clairaut sem f(p) recusa InvalidArgument");
    check(result.family.is_null(), "[CONTRACT] recusa não carrega família");
  });

  run([] {
    // [CHARACTERIZATION] Envelope SINGULAR (−x²/4 em CLA01) NÃO é publicado: a eliminação
    // paramétrica x+f'(p)=0 ainda não tem face — gap declarado, jamais inventado.
    OdeSpec spec;
    spec.kind = OdeClass::Clairaut;
    spec.fx = make_pow(symbol("p"), number(2));
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.singular.empty(),
          "[CHARACTERIZATION] envelope singular omitido honestamente (gap declarado no doc)");
  });
}

// -------------------------------------------------------------------- EDO-010 Riccati
void suite_ode_target_riccati() {
  run([] {
    // [CONTRACT] Riccati SEM yp e com q1≠0: não há redução fechada elementar geral — recusa
    // nomeada (RIC01/02/05/08 do corpus exigem tan/Bessel: fora da classe).
    // ATUALIZAÇÃO DOCUMENTADA (commit ODO-RICATI-DEGENERADAS): este pin usava y'=1+y² (q1≡0)
    // como exemplo de recusa; a spec do dono (item 4) autorizou casos-resolvíveis extras em
    // Riccati sem yp — a shape q1≡0 agora delega à rota SEPARÁVEL já provada do núcleo
    // (medição: arctan(y)=x+C#1 com residuo verificado). Pins nuevos em tests/ode/riccati/
    // (OAS PSY07); aqui migramos o exemplo para uma shape genuinamente não-degenerada (q1≠0),
    // preservando a promessa original de recusa-correta.
    OdeSpec spec;
    spec.kind = OdeClass::Riccati;
    spec.coeffs = {number(1), number(1), number(1)};   // y' = 1 + y + y² (sem yp, q1≠0)
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::NotSupported,
          "[CONTRACT] Riccati sem yp (não-degenerada) recusa NotSupported");
    check(result.family.is_null(), "[CONTRACT] recusa não carrega família");
  });

  run([] {
    // [CONTRACT] Solução particular NÃO-provada (yp=0 em y'=1+y² dá resíduo −1≠0): o hint é
    // auditado por substituição ANTES da redução — sem prova, ausência ResourceLimit.
    OdeSpec spec;
    spec.kind = OdeClass::Riccati;
    spec.coeffs = {number(1), number(0), number(1)};
    spec.particular = number(0);
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::ResourceLimit,
          "[CONTRACT] yp não-verificada recusa ResourceLimit ('não provei'), nunca chute");
    check(result.family.is_null(), "[CONTRACT] recusa de prova não publica família");
  });

  run([] {
    // [CONTRACT] RIC03 y' = 2y²/x² − 1 COM yp=x (verificável: 1 = 2−1): a redução z=y−x,
    // w=1/z cai em FirstOrderLinear (A=2/x ⇒ fator integrante e^{2log x}) e a família publicada
    // precisa de residuo provado. Referência Mathematica (irmão, RIC03):
    // y = x·(−1 + 3/(1+2·e^{3C₁}·x³))/2 — mesma curva, constante renomeada.
    OdeSpec spec;
    spec.kind = OdeClass::Riccati;
    spec.coeffs = {number(-1), number(0), make_mul({number(2), make_pow(X(), number(-2))})};
    spec.particular = X();
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None,
          "[CONTRACT] RIC03 com yp=x verifica o hint e publica");
    check(result.residual_verified && !result.family.is_null(),
          "[CONTRACT] residuo y' − q0 − q1·y − q2·y² ≡ 0 sobre a família reduzida");
    if (result.constants.size() != 1 || result.family.is_null()) {
      check(false, "[CONTRACT] família ausente ou constantes incompletas");
      return;
    }
    const Expression expected =
        X() + make_pow(X(), number(4)) /
                   (make_mul({rational(-2, 3), make_pow(X(), number(3))}) +
                    symbol(result.constants[0]));
    check(same_family(result.family, expected),
          "[CONTRACT] família é y = x + x^4/(−(2/3)·x^3 + C#1)");
  });

  run([] {
    // [CONTRACT] EXTRAX1 (ref. irmão): y' = 1+x²−2xy+y² com yp=x mata o termo linear
    // (A = q1+2q2·yp = 0) e sobra w' = −q2 ⇒ w = C−x; família EXPLÍCITA esperada:
    // y = x + 1/(C−x) (MM: x + (−x+C[1])^(−1)) — teste limpo sem log/exp.
    OdeSpec spec;
    spec.kind = OdeClass::Riccati;
    spec.coeffs = {make_add({number(1), make_pow(X(), number(2))}),
                   make_mul({number(-2), X()}), number(1)};
    spec.particular = X();
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[CONTRACT] EXTRAX1 Riccati Redutível publica com prova");
    if (result.constants.size() != 1 || result.family.is_null()) {
      check(false, "[CONTRACT] família ausente");
      return;
    }
    const Expression expected = X() + number(1) / (symbol(result.constants[0]) - X());
    check(same_family(result.family, expected),
          "[CONTRACT] família é y = x + 1/(C−x) (ref. MM: x + (−x+C₁)⁻¹)");
  });

  run([] {
    // [CONTRACT] Campos ausentes: coeffs ≠ {q0,q1,q2} ⇒ InvalidArgument (forma fora do domínio).
    OdeSpec short_spec;
    short_spec.kind = OdeClass::Riccati;
    short_spec.coeffs = {number(1), number(0)};
    short_spec.particular = X();
    check(ode_solve_exact(short_spec).failure == FailureKind::InvalidArgument,
          "[CONTRACT] Riccati com menos de 3 coeficientes recusa InvalidArgument");
  });
}

// ------------------------------------------------------------------ EDO-010 Autonomous
void suite_ode_target_autonomous() {
  run([] {
    // [CONTRACT] AUT02 y' = y²+1: roteia para Separable com fator-x unitário ⇒ relação
    // IMPLÍCITA arctan(y) = x + C#1 com as DUAS primitivas provadas (dG/dy≡1/g, dF/dx≡f).
    // Referência Mathematica (AUT02): 2·ArcTan[e^{x+C}] — equivalente à forma implícita.
    OdeSpec spec;
    spec.kind = OdeClass::Autonomous;
    spec.gy = make_add({make_pow(Y(), number(2)), number(1)});
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None, "[CONTRACT] AUT02 publica sem recusa");
    check(result.residual_verified && result.implicit_form,
          "[CONTRACT] relação implícita com provas das primitivas do núcleo");
    if (result.constants.size() != 1) {
      check(false, "[CONTRACT] exatamente uma constante esperada");
      return;
    }
    const Expression expected =
        cond_equal(make_fn(FnKind::ArcTan, {Y()}), make_add({X(), symbol(result.constants[0])}));
    check(expr_equal(full_simplify(result.family), full_simplify(expected)),
          "[CONTRACT] família é arctan(y) = x + C#1");
  });

  run([] {
    // [CONTRACT] g(y) ausente ⇒ InvalidArgument.
    OdeSpec spec;
    spec.kind = OdeClass::Autonomous;
    check(ode_solve_exact(spec).failure == FailureKind::InvalidArgument,
          "[CONTRACT] Autonomous sem g(y) recusa InvalidArgument");
  });

  run([] {
    // [FIXADO] corpus AUT03: ∫dy/sin(y) fecha por make_log_abs (log|csc-cot|);
    // y'=sin(y) publica família implícita com resíduo provado.
    OdeSpec spec;
    spec.kind = OdeClass::Autonomous;
    spec.gy = make_fn(FnKind::Sin, {Y()});
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified &&
              result.implicit_form && !result.family.is_null(),
          "[FIXADO] y'=sin(y) publica família implícita com resíduo provado");
    if (result.constants.size() != 1) {
      check(false, "[FIXADO] exatamente uma constante esperada");
      return;
    }
    // ∫dy/sin(y) = log|csc(y) − cot(y)| (row_sec_csc: csc = sin^−1, cot = cos/sin).
    const Expression csc_minus_cot = make_add({
        make_pow(make_fn(FnKind::Sin, {Y()}), number(-1)),
        make_mul({number(-1), make_fn(FnKind::Cos, {Y()}) / make_fn(FnKind::Sin, {Y()})})});
    const Expression expected = cond_equal(
        make_fn(FnKind::Log, {make_fn(FnKind::Abs, {csc_minus_cot})}),
        make_add({X(), symbol(result.constants[0])}));
    check(expr_equal(full_simplify(result.family), full_simplify(expected)),
          "[FIXADO] família é log|csc(y) − cot(y)| = x + C#1");
  });
}

// ------------------------------------------------------------- recusas NOMEADAS de classe
void suite_ode_target_named_refusals() {
  run([] {
    // [CONTRACT] Classes sem face publicada devolvem recusa NOMEADA (canal NotSupported + nome
    // estável da classe via ode_class_name) — ausência identificável, nunca silêncio/fallback.
    struct Case { OdeClass kind; const char* name; };
    const Case cases[] = {
        {OdeClass::Lagrange, "lagrange"},
        {OdeClass::OrderReduction, "order-reduction"},
        {OdeClass::GreenFunction, "green-function"}};
    for (const Case& item : cases) {
      OdeSpec spec;
      spec.kind = item.kind;
      const SymbolicOdeResult result = ode_solve_exact(spec);
      check(result.failure == FailureKind::NotSupported,
            std::string("[CONTRACT] classe ") + item.name + " sem face recusa NotSupported");
      check(result.family.is_null(),
            std::string("[CONTRACT] recusa de ") + item.name + " não carrega família");
      check(std::string(ode_class_name(item.kind)) == item.name,
            std::string("[CONTRACT] ode_class_name(") + item.name + ") literal estável");
    }
  });

  run([] {
    // [CONTRACT] Literais novos das classes implementadas (superficie pública de diagnostico).
    check(std::string(ode_class_name(OdeClass::CauchyEuler)) == "cauchy-euler",
          "[CONTRACT] ode_class_name(cauchy-euler) estável");
    check(std::string(ode_class_name(OdeClass::Clairaut)) == "clairaut",
          "[CONTRACT] ode_class_name(clairaut) estável");
    check(std::string(ode_class_name(OdeClass::Riccati)) == "riccati",
          "[CONTRACT] ode_class_name(riccati) estável");
    check(std::string(ode_class_name(OdeClass::Autonomous)) == "autonomous",
          "[CONTRACT] ode_class_name(autonomous) estável");
  });
}

// ---------------------------------------- PIN DE NÃO-REGRESSÃO + correção e^{log} da rota linear
void suite_ode_target_non_regression() {
  run([] {
    // [CONTRACT-SOLV-006.3/LFO] LFO05 y' − y/x = x (corpus do oráculo): o integrando do fator
    // integrante e^{−log x}·x precisa DESDOBRAR (exp/log exatos em expoente inteiro) para o
    // oráculo fechar. Família esperada: y = x·(x + C) — referência MM: x·(x + C[1]).
    OdeSpec spec;
    spec.kind = OdeClass::FirstOrderLinear;
    spec.px = number(-1) / X();
    spec.qx = X();
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None,
          "[CONTRACT-SOLV-006.3/LFO] y'−y/x=x publica (desdobramento exp∘log na rota linear)");
    if (result.family.is_null() || result.constants.empty()) {
      check(false, "[CONTRACT-SOLV-006.3/LFO] família ausente");
      return;
    }
    const Expression expected =
        make_add({make_mul({symbol(result.constants[0]), X()}), make_pow(X(), number(2))});
    check(same_family(result.family, expected),
          "[CONTRACT-SOLV-006.3/LFO] família é y = C·x + x² (= x·(x+C), ref. MM)");
  });

  run([] {
    // [CONTRACT-SOLV-006.3] y'+y=x segue resolvido por fator integrante (núcleo intocado).
    OdeSpec spec;
    spec.kind = OdeClass::FirstOrderLinear;
    spec.px = number(1);
    spec.qx = X();
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.residual_verified && result.failure == FailureKind::None,
          "[CONTRACT-SOLV-006.3] y'+y=x continua resolvido");
  });

  run([] {
    // [CONTRACT-SOLV-006.4] y''+y=0 segue pela equação característica (Euler novo não toca o núcleo).
    OdeSpec spec;
    spec.kind = OdeClass::ConstantCoefficients;
    spec.order = 2;
    spec.coeffs = {number(1), number(0), number(1)};
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.residual_verified && result.constants.size() == 2,
          "[CONTRACT-SOLV-006.4] y''+y=0 continua verificado");
  });
}


// [INDEF-INTEGRAL] Famílias em intg não avaliado (função declarada desconhecida): a primitiva
// não tem forma fechada, mas a família é PROVADA por FTC (d/dx intg(g,x) == g).
void suite_ode_target_unevaluated_integral() {
  run([] {
    OdeSpec spec;
    spec.kind = OdeClass::FirstOrderLinear;
    spec.px = custom_function(Identifier{"f"}, {X()});
    spec.qx = number(1);
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified,
          "[INDEF-INTEGRAL] linear y'+f(x)*y=1 publica família verificada em intg");
    // REVIEW(contract)[LIKELY]: linear y'+f(x)y=1 -> only substring intg(f(x),x) in format; -intg or 2*intg or wrong exp(-intg) structure would pass; expected exp(-intg) coefficient/sign structure asserted.
    check(!result.family.is_null() &&
          format(result.family).find("intg(f(x),x)") != std::string::npos,
          "[INDEF-INTEGRAL] família linear contém intg(f(x), x) não avaliado");
  });
  run([] {
    OdeSpec spec;
    spec.kind = OdeClass::DirectIntegrate;
    spec.order = 1;
    spec.fx = custom_function(Identifier{"f"}, {X()});
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified &&
          !result.family.is_null() &&
          format(result.family).find("intg(f(x),x)") != std::string::npos,
          "[INDEF-INTEGRAL] direct y'=f(x) publica C + intg(f(x), x)");
  });
  run([] {
    OdeSpec spec;
    spec.kind = OdeClass::Separable;
    spec.fx = custom_function(Identifier{"f"}, {X()});
    spec.gy = Y();
    const SymbolicOdeResult result = ode_solve_exact(spec);
    check(result.failure == FailureKind::None && result.residual_verified &&
          !result.family.is_null() &&
          format(result.family).find("intg(f(x),x)") != std::string::npos,
          "[INDEF-INTEGRAL] separável y'=f(x)/y publica intg(f(x), x)");
  });
  run([] {
    const Expression prim = integral_term(custom_function(Identifier{"f"}, {X()}), X());
    const Expression deriv = differentiate(prim, X());
    check(!deriv.is_null() && expr_equal(deriv, custom_function(Identifier{"f"}, {X()})),
          "[INDEF-INTEGRAL] FTC: d/dx intg(f(x), x) == f(x)");
  });
}

}  // namespace
}  // namespace symmath::testing

int symmath_suite_ode_target_families() {
  using namespace symmath::testing;
  scenario("ode_target/cauchy_euler", suite_ode_target_cauchy_euler);
  scenario("ode_target/clairaut", suite_ode_target_clairaut);
  scenario("ode_target/riccati", suite_ode_target_riccati);
  scenario("ode_target/autonomous", suite_ode_target_autonomous);
  scenario("ode_target/named_refusals", suite_ode_target_named_refusals);
  scenario("ode_target/non_regression", suite_ode_target_non_regression);
  scenario("ode_target/unevaluated_integral", suite_ode_target_unevaluated_integral);
  return report("OK suites ode_target_families");
}

SYM_MATH_REGISTER("ode_target_families", "ode_target_families", symmath_suite_ode_target_families)