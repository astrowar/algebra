// Contrato quântico-1d (ordem do dono) — coeficiente PARAMÉTRICO na rota de coeficientes e
// funções especiais de EDO (Airy / autoestados de Hermite). Ver include/symmath/solver/ode_exact.hpp.
//
// Disciplina da casa aplicada aqui:
//   * todo VALOR esperado vem de fora do motor: GT Wolfram medido nesta missão (matriz em
//     docs/quantico_1d.md) ou aritmética exata independente (recorrência de Hermite escrita à
//     mão no teste, não a do produto);
//   * toda publicação carrega residual_verified — o pin exige o ROTEIRO DA PROVA, não só o veredicto;
//   * as recusas nomeadas são pins de primeira classe (ausência ≠ palpite; canal certo por FailureKind).
// Rotulagem DIR-2: [CONTRACT] = promessa ao usuário do header; [CHARACTERIZATION] = retrato medido.
#include "harness.hpp"

#include <symmath/solver/ode_exact.hpp>
#include <symmath/core/equivalence.hpp>   // oráculo equivalent(): identidade provada, não spelling
#include <symmath/core/format.hpp>

#include <cmath>
#include <string>

namespace symmath::testing {
namespace {

Expression X() { return symbol("x"); }
Expression K() { return symbol("k"); }

// Espelho INDEPENDENTE da base canônica esperada: construída com as mesmas fábricas públicas da
// casa (canonicalização estrutural idêntica), cujos MATEMÁTICOS vêm do GT Wolfram/identidades,
// nunca da saída do solver. Os NOMES das constantes arbitrárias ('C#1','C#2',...) são o contrato
// determinístico do gerador da casa (SOLV-006.4) — reconstruídos a partir de r.constants para não
// acoplar a um literal que o próprio identificador protege contra fabricação manual.
Expression c_symbol(const SymbolicOdeResult& r, std::size_t index) {
  return symbol(r.constants[index]);
}

// ---------------------------------------------------------------- ITEM 1: y''+k²·y=0 ----------
void suite_quantico_parametric_k_squared() {
  run([] {
    // [CONTRACT] GT Wolfram: DSolve[y''[x]+k^2 y[x]==0,y[x],x] → C[1] Cos[k x] + C[2] Sin[k x].
    OdeSpec spec;
    spec.kind = OdeClass::ParametricCoefficients;
    spec.order = 2;
    spec.coeffs = {make_pow(K(), number(2)), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && !r.family.is_null(),
          "[CONTRACT] y''+k^2 y publica familia paramétrica sem recusa");
    check(r.residual_verified,
          "[CONTRACT] residuo da EDO ORIGINAL provado zero (porta unica da casa)");
    check(r.constants.size() == 2u, "[CONTRACT] duas constantes arbitrarias frescas");
    const Expression expected = make_add({
        make_mul({c_symbol(r, 0), make_fn(FnKind::Cos, {make_mul({K(), X()})})}),
        make_mul({c_symbol(r, 1), make_fn(FnKind::Sin, {make_mul({K(), X()})})})});
    check(expr_equal(expected, r.family),
          "[CONTRACT] familia ≡ C#1·cos(k·x)+C#2·sin(k·x) (GT Wolfram, forma exata publicada)");
    check(r.conditions.has_nonzero(K()),
          "[CONTRACT] condicao append-only nonzero(k): k=0 colapsaria a base (Wronskiano ∝ k)");
    check(r.status == SolveStatus::Generic,
          "[CONTRACT] completude nunca alegada (SOLV-002: default conservador Generic)");
  });

  run([] {
    // NEGATIVO: coefficient dependente de x NÃO é parâmetro livre — recusa nomeada, jamais mistura.
    OdeSpec spec;
    spec.kind = OdeClass::ParametricCoefficients;
    spec.order = 2;
    spec.coeffs = {make_mul({K(), X()}), number(0), number(1)};   // y''+k·x·y=0: coeff EM x
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::InvalidArgument && r.family.is_null(),
          "[CONTRACT] coeff dependente de x cai em invalid-argument (nao confundir com parametro)");
  });

  run([] {
    // NEGATIVOS de domínio da classe: não-homogênea, mundo aproximado, líder nulo, ordem errada.
    OdeSpec nonhomogeneous;
    nonhomogeneous.kind = OdeClass::ParametricCoefficients;
    nonhomogeneous.order = 2;
    nonhomogeneous.coeffs = {make_pow(K(), number(2)), number(0), number(1)};
    nonhomogeneous.qx = X();
    check(ode_solve_exact(nonhomogeneous).failure == FailureKind::NotSupported,
          "[CONTRACT] fatia paramétrica é HOMOGÊNEA — forcing vira not-supported nomeado");

    OdeSpec approx_spec;
    approx_spec.kind = OdeClass::ParametricCoefficients;
    approx_spec.order = 2;
    approx_spec.coeffs = {approximate(Numeric{std::sqrt(2.0)}), number(0), number(1)};
    check(ode_solve_exact(approx_spec).failure == FailureKind::NotSupported,
          "[CONTRACT] coeff do mundo APROXIMADO fica fora da rota paramétrica (não há promoção)");

    OdeSpec zero_lead;
    zero_lead.kind = OdeClass::ParametricCoefficients;
    zero_lead.order = 2;
    zero_lead.coeffs = {K(), number(0), number(0)};
    check(ode_solve_exact(zero_lead).failure == FailureKind::InvalidArgument,
          "[CONTRACT] líder nulo invalida a entrada (invalid-argument)");
  });
}

// ------------------------------------ ITEM 1: parâmetros compostos/trig ------------------------
void suite_quantico_parametric_free_functions() {
  run([] {
    // [CONTRACT] Requisito adicional do dono: sin(k) — função transcendental de parâmetro livre
    // é CONSTANTE em x; raiz paramétrica √(sin k); condição nonzero(sin(k)).
    OdeSpec spec;
    spec.kind = OdeClass::ParametricCoefficients;
    spec.order = 2;
    spec.coeffs = {make_fn(FnKind::Sin, {K()}), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified,
          "[CONTRACT] y''+sin(k)·y fecha com prova de resíduo");
    const Expression expected = make_add({
        make_mul({c_symbol(r, 0),
                  make_fn(FnKind::Cos, {make_mul({make_pow(make_fn(FnKind::Sin, {K()}),
                                                           rational(1, 2)), X()})})}),
        make_mul({c_symbol(r, 1),
                  make_fn(FnKind::Sin, {make_mul({make_pow(make_fn(FnKind::Sin, {K()}),
                                                           rational(1, 2)), X()})})})});
    check(expr_equal(expected, r.family),
          "[CONTRACT] familia ≡ C#1·cos(√sin(k)·x)+C#2·sin(√sin(k)·x) (argumento na forma exata)");
    check(r.conditions.has_nonzero(make_fn(FnKind::Sin, {K()})),
          "[CONTRACT] condição append-only nonzero(sin(k)) viaja com o resultado");
  });

  run([] {
    // [CONTRACT] Composição linear/afim de parâmetro: (2k+1) — mesma disciplina.
    OdeSpec spec;
    spec.kind = OdeClass::ParametricCoefficients;
    spec.order = 2;
    spec.coeffs = {make_add({make_mul({number(2), K()}), number(1)}), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified,
          "[CONTRACT] y''+(2k+1)·y fecha com prova de resíduo");
    const Expression root = make_pow(make_add({make_mul({number(2), K()}), number(1)}),
                                     rational(1, 2));
    const Expression expected = make_add({
        make_mul({c_symbol(r, 0), make_fn(FnKind::Cos, {make_mul({root, X()})})}),
        make_mul({c_symbol(r, 1), make_fn(FnKind::Sin, {make_mul({root, X()})})})});
    check(expr_equal(expected, r.family),
          "[CONTRACT] familia ≡ C#1·cos(√(2k+1)·x)+C#2·sin(√(2k+1)·x)");
  });

  run([] {
    // [CONTRACT] Caso medido pelo dono: y''−(q·V−E)·y=0 (coeficiente −(qV−E) como o classificador
    // entrega). GT Wolfam: base exponencial e^{±√(qV−E)·x}; o span de {cos,sin}(√P·x) com P=−(qV−E)
    // é o MESMO espaço (identidade cos t=(e^{it}+e^{−it})/2) — forma da casa documentada em
    // docs/quantico_1d.md. O que o pin exige é o objeto PROBADO: residuo zero + condicao.
    const Expression q = symbol("q"), V = symbol("V"), E = symbol("E");
    const Expression S = make_add({make_mul({q, V}), make_mul({number(-1), E})});   // qV−E
    OdeSpec spec;
    spec.kind = OdeClass::ParametricCoefficients;
    spec.order = 2;
    spec.coeffs = {make_mul({number(-1), S}), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified,
          "[CONTRACT] y''-(qV-E)y fecha com prova de resíduo (caso medido do dono)");
    check(r.constants.size() == 2u, "[CONTRACT] família com duas constantes independentes");
    // CHARACTERIZATION: spelling canônico publicado hoje (radical sobre o coeficiente monizado).
    if (!r.family.is_null())
      check_dump(r.family,
                 "add(mul(C#1,cos(mul(pow(mul(-1,add(mul(q,V),mul(-1,E))),1/2),x))),mul(C#2,"
                 "sin(mul(pow(mul(-1,add(mul(q,V),mul(-1,E))),1/2),x))))",
                 "[CHARACTERIZATION] spelling radical do caso qV-E");
  });
}

// ------------------------------------------------ ITEM 2a: AIRY -------------------------------
void suite_quantico_airy() {
  run([] {
    // [CONTRACT] y''−x·y=0: GT Wolfram → AiryAi[x]·C[1]+AiryBi[x]·C[2]. Prova aceita pelo dono:
    // VERIFICAÇÃO ESTRUTURAL da identidade declarada D²Ai(u)=u·Ai(u) (dados do descritor, filosofia
    // EDO-008) — auditada pelo verificador de resíduo da própria classe SpecialODE.
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.coeffs = {make_mul({number(-1), X()}), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && !r.family.is_null(),
          "[CONTRACT] y''-x*y publica base Airy sem recusa");
    check(r.residual_verified,
          "[CONTRACT] residuo auditado pela regra DECLARADA D²Ai=u·Ai (estrutura, nao numerico)");
    const Expression expected = make_add({
        make_mul({c_symbol(r, 0), airy_function(SpecialFunction::AiryAi, X())}),
        make_mul({c_symbol(r, 1), airy_function(SpecialFunction::AiryBi, X())})});
    check(expr_equal(expected, r.family),
          "[CONTRACT] familia ≡ C#1·AiryAi(x)+C#2·AiryBi(x) (GT Wolfram)");
  });

  run([] {
    // [CONTRACT] y''+x·y=0: base Ai(−x)/Bi(−x) — a forma canônica determinística da casa (o GT
    // Wolfram usa Ai((-1)^(1/3)x); ambos resolvem a MESMA EDO e o span coincide — documentado).
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.coeffs = {X(), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified,
          "[CONTRACT] y''+x*y publica base Airy argumentada (-x)");
    const Expression neg_x = make_mul({number(-1), X()});
    const Expression expected = make_add({
        make_mul({c_symbol(r, 0), airy_function(SpecialFunction::AiryAi, neg_x)}),
        make_mul({c_symbol(r, 1), airy_function(SpecialFunction::AiryBi, neg_x)})});
    check(expr_equal(expected, r.family),
          "[CONTRACT] familia ≡ C#1·AiryAi(-x)+C#2·AiryBi(-x)");
  });

  run([] {
    // [CONTRACT] Identidade DECLARADA verificada estruturalmente: D²[Ai(x)] = x·Ai(x) e
    // D²[Ai(−x)] = −x·Ai(−x) — esta é a prova que autoriza a publicação acima (composição das duas
    // regras de derivação do descritor). Nenhum valor numérico existe nem é publicado.
    // Comparação por EQUIVALÊNCIA PROVADA (oráculo da casa): associações/ordem de produto são
    // spelling, não matemática — structural-equality aqui pinaria ortografia alheia ao objeto.
    const Expression ai = airy_function(SpecialFunction::AiryAi, X());
    const Expression second_at_x = special_derivative(special_derivative(ai, X()), X());
    check(equivalent(second_at_x, make_mul({X(), ai})),
          "[CONTRACT] D²(AiryAi(x)) ≡ x·AiryAi(x) — identidade das funções Airy (prova)");
    const Expression neg_x = make_mul({number(-1), X()});
    const Expression ai_neg = airy_function(SpecialFunction::AiryAi, neg_x);
    const Expression second_at_neg = special_derivative(special_derivative(ai_neg, X()), X());
    check(equivalent(second_at_neg, make_mul({neg_x, ai_neg})),
          "[CONTRACT] D²(AiryAi(-x)) ≡ -x·AiryAi(-x) — cadeia com argumento negativo (prova)");
    const Expression bi = airy_function(SpecialFunction::AiryBi, X());
    check(equivalent(special_derivative(special_derivative(bi, X()), X()), make_mul({X(), bi})),
          "[CONTRACT] D²(AiryBi(x)) ≡ x·AiryBi(x) — mesma identidade para a parceira Bi");
  });

  run([] {
    // [CONTRACT] Contrato ANTERIOR preservado: SpecialODE SEM parâmetro fora da forma Airy segue
    // devolvendo InvalidArgument (nenhuma capacidade existente muda de comportamento).
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.coeffs = {number(1), number(0), make_add({X(), X()})};   // forma sem coupling ±x puro
    check(ode_solve_exact(spec).failure == FailureKind::InvalidArgument,
          "[CONTRACT] sem parâmetro e fora da forma Airy: invalid-argument (contrato pré-existente)");
    // Fábrica Airy rejeita kinds que não são Airy (ausência tipada).
    check(airy_function(SpecialFunction::BesselJ, X()).is_null(),
          "[CONTRACT] airy_function(BesselJ) devolve ausência (kind fora da fábrica)");
  });
}

// ------------------------------------------------ ITEM 2b: HERMITE ----------------------------
void suite_quantico_hermite() {
  // Polinômios escritos À MÃO a partir do GT Wolfram medido (HermiteH[n,x]Exp[-x^2/2]):
  // H0=1, H1=2x, H2=4x²−2, H3=8x³−12x — valores esperados NUNCA vêm do produto.
  const Expression h0 = number(1);
  const Expression h1 = make_mul({number(2), X()});
  const Expression h2 = make_add({make_mul({number(4), make_pow(X(), number(2))}), number(-2)});
  const Expression h3 =
      make_add({make_mul({number(8), make_pow(X(), number(3))}), make_mul({number(-12), X()})});
  const Expression envelope = exp(make_mul({rational(-1, 2), make_pow(X(), number(2))}));
  const Expression* polys[] = {&h0, &h1, &h2, &h3};
  for (long long n = 0; n <= 3; ++n) {
    run([&polys, &envelope, n] {
      OdeSpec spec;
      spec.kind = OdeClass::HermiteEigenfunction;
      spec.order = 2;
      spec.coeffs = {make_add({number(2 * n + 1), make_mul({number(-1), make_pow(X(), number(2))})}),
                     number(0), number(1)};
      const SymbolicOdeResult r = ode_solve_exact(spec);
      check(r.failure == FailureKind::None && r.residual_verified,
            ("[CONTRACT] psi''+(2E-x^2)psi=0 com E=" + std::to_string(n) + "+1/2 publica e prova").c_str());
      check(r.constants.size() == 1u,
            "[CONTRACT] autoestador é base UNOPARAMÉTRICA (subfamília quantizada, não o espaço todo)");
      /* Comparação estrutural com NORMALIZAÇÃO CANÔNICA DA CASA (expand) aplicada ao esperado:
       * a ordem de operandos da soma é spelling (expand publica constante antes dos graus
       * maiores); a MATEMÁTICA do polinômio vem do GT Wolfram escrito à mão acima — expand só
       * reordena, não muda valores, e o portão matemático continua sendo residual_verified. */
      const Expression expected =
          make_add({make_mul({c_symbol(r, 0), make_mul({expand(*polys[n]), envelope})})});
      check(expr_equal(expected, r.family),
            ("[CONTRACT] familia ≡ C#1·H" + std::to_string(n) + "(x)·e^(-x²/2) (GT Wolfram)").c_str());
    });
  }

  run([] {
    // NEGATIVO: E fora de ℤ+½ (aqui E=1/3) — não há polinômio autovalorado; recusa nomeada.
    OdeSpec spec;
    spec.kind = OdeClass::HermiteEigenfunction;
    spec.order = 2;
    spec.coeffs = {make_add({make_mul({number(2), rational(1, 3)}),
                             make_mul({number(-1), make_pow(X(), number(2))})}),
                   number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::NotSupported && r.family.is_null(),
          "[CONTRACT] E=1/3 (fora de Z+1/2) recusa not-supported — ausencia honesta");
  });

  run([] {
    // NEGATIVO: termo linear em x presente (7−x+x²): a forma identicamente (2n+1)−x² NÃO prova —
    // recusa nomeada (a prova da forma é por canonicalização da diferença, não casamento pontual).
    OdeSpec spec;
    spec.kind = OdeClass::HermiteEigenfunction;
    spec.order = 2;
    spec.coeffs = {make_add({number(7), make_mul({number(-1), X()}),
                             make_pow(X(), number(2))}),
                   number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::NotSupported && r.family.is_null(),
          "[CONTRACT] coeff com termo linear recusa not-supported (forma nao e (2n+1)-x^2)");
  });

  run([] {
    // NEGATIVO: n acima do teto determinístico (HERMITE_EIGEN_N_MAX=64): recusa nomeada.
    OdeSpec spec;
    spec.kind = OdeClass::HermiteEigenfunction;
    spec.order = 2;
    spec.coeffs = {make_add({number(131), make_mul({number(-1), make_pow(X(), number(2))})}),
                   number(0), number(1)};   // 2n+1=131 ⇒ n=65 > teto
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::NotSupported && r.family.is_null(),
          "[CONTRACT] n=65 acima do teto recusa not-supported (orcamento deterministico)");
  });
}

int symmath_suite_quantico_1d() {
  std::cout << "SymMath — quântico-1d (paramétrico + Airy + Hermite)\n";
  scenario("quantico_parametric_k_squared", suite_quantico_parametric_k_squared);
  scenario("quantico_parametric_free_functions", suite_quantico_parametric_free_functions);
  scenario("quantico_airy", suite_quantico_airy);
  scenario("quantico_hermite", suite_quantico_hermite);
  return report("quântico-1d valida coeficiente paramétrico e funções especiais de EDO");
}

}  // namespace

SYM_MATH_REGISTER("quantico_1d", "quantico_1d", symmath_suite_quantico_1d)

}  // namespace symmath::testing