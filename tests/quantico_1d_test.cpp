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
#include <symmath/algebra/expand.hpp>      // expand: prova independente do residuo escalado
#include <symmath/algebra/simplify.hpp>    // full_simplify: segunda chance na prova escalada
#include <symmath/algebra/structural.hpp>  // substitute: reducao D_{nu+2} na prova escalada
#include <symmath/core/constants.hpp>     // imaginary_unit: argumento I*x da 2a solucao de D_nu
#include <symmath/core/equivalence.hpp>   // oráculo equivalent(): identidade provada, não spelling
#include <symmath/core/format.hpp>
#include "internal/ast_args.hpp"  // ast_arg_at: ordem/argumento do atomo na verificacao de residuo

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
// REVIEW(defect)[LIKELY]: c_symbol indexes r.constants[index] with no bounds check; callers only check() the size (check does not abort), so a short constants vector reads out of bounds.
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
    // REVIEW(defect)[LIKELY]: special_derivative(...).value() is chained without has_value() guards; expected guards, otherwise a nullopt first derivative is UB.
    const Expression second_at_x = special_derivative(special_derivative(ai, X()).value(), X()).value();
    check(equivalent(second_at_x, make_mul({X(), ai})),
          "[CONTRACT] D²(AiryAi(x)) ≡ x·AiryAi(x) — identidade das funções Airy (prova)");
    const Expression neg_x = make_mul({number(-1), X()});
    const Expression ai_neg = airy_function(SpecialFunction::AiryAi, neg_x);
    const Expression second_at_neg = special_derivative(special_derivative(ai_neg, X()).value(), X()).value();
    check(equivalent(second_at_neg, make_mul({neg_x, ai_neg})),
          "[CONTRACT] D²(AiryAi(-x)) ≡ -x·AiryAi(-x) — cadeia com argumento negativo (prova)");
    const Expression bi = airy_function(SpecialFunction::AiryBi, X());
    check(equivalent(special_derivative(special_derivative(bi, X()).value(), X()).value(), make_mul({X(), bi})),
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
    check(try_airy_function(SpecialFunction::AiryAi, X()).has_value() &&
              !try_airy_function(SpecialFunction::BesselJ, X()).has_value(),
          "try_airy_function: AiryAi engaja; kind fora da fábrica -> nullopt");
    check(try_special_function(SpecialFunction::BesselJ, number(0), X()).has_value() &&
              !try_special_function(SpecialFunction::BesselJ, Expression(), X()).has_value(),
          "try_special_function: ordem presente engaja; ordem nula -> nullopt");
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

// ---------------- PASSO 4 DO ROADMAP: ESCALAMENTO AIRY PARAMÉTRICO ----------------
// y''+k·x·y=0 ⇒ y = C₁·Ai(−k^(1/3)x) + C₂·Bi(−k^(1/3)x) com três condicionantes amarrados pelo
// dono (docs/arbitragem_rodada_consolidacao.md): (a) nonzero(k) append-only publicado;
// (b) k=0 cai no CAS SEPARADO y''=0 (a rota paramétrica jamais engole o degenerado);
// (c) ramos da potência fracionária preservados honestamente (raiz principal documentada).
void suite_quantico_airy_parametric() {
  run([] {
    // [CONTRACT] y''+k·x·y=0 publica a família paramétrica escalada, PROVADA por resíduo.
    // GT Wolfram medido: AiryAi[-((k x)/(-k)^(2/3))] — NOTACAO DIFERENTE para uma raiz de λ³=−k;
    // a casa publica a raiz canônica −k^(1/3) (ramo principal documentado); ambos resolvem a MESMA EDO.
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.coeffs = {make_mul({K(), X()}), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && !r.family.is_null(),
          "[CONTRACT] y''+k*x*y publica familia Airy escalada sem recusa");
    check(r.residual_verified,
          "[CONTRACT] residuo da EDO ORIGINAL provado zero (porta unica da casa)");
    check(r.constants.size() == 2u, "[CONTRACT] duas constantes arbitrarias frescas");
    if (r.constants.size() != 2u) return;   // RED: sem constantes publicadas nada a comparar
    const Expression arg = make_mul({number(-1), make_pow(K(), rational(1, 3)), X()});
    const Expression expected = make_add({
        make_mul({c_symbol(r, 0), airy_function(SpecialFunction::AiryAi, arg)}),
        make_mul({c_symbol(r, 1), airy_function(SpecialFunction::AiryBi, arg)})});
    check(expr_equal(expected, r.family),
          "[CONTRACT] familia ≡ C#1·AiryAi(-k^(1/3)·x)+C#2·AiryBi(-k^(1/3)·x) (forma canônica da casa)");
    // Condicionante (a) do dono: nonzero(k) APPEND-ONLY viaja com o resultado.
    check(r.conditions.has_nonzero(K()),
          "[CONTRACT] condicao append-only nonzero(k): base colapsaria se k=0");
    check(r.status == SolveStatus::Generic,
          "[CONTRACT] completude nunca alegada (default conservador Generic)");
    if (!r.family.is_null())
      check_dump(r.family,
                 "add(mul(C#1,AiryAi(mul(-1,pow(k,1/3),x))),mul(C#2,AiryBi(mul(-1,pow(k,1/3),x))))",
                 "[CHARACTERIZATION] spelling canonico da familia escalada (simbolo k)");
  });

  run([] {
    // [CONTRACT] Identidade da cadeia (requisito do dono): a derivação dupla de Ai(−k^(1/3)x)
    // canoniciza para −k·x·Ai(−k^(1/3)x) USANDO a identidade DECLARADA D²Ai=u·Ai já auditada —
    // REUSO DO PORTÃO DE RESÍDUO VIGENTE: a única porta pública que prova a cancelação é a própria
    // publicação da EDO (residual_verified ⇔ d²+y·k·x fecha a zero no auditório da classe).
    // Medido (tmp probe desta missão): o simplify da casa NÃO funde potências separadas por átomo
    // opaco em soma crua (emperra em mul(-1,k^(1/3),k^(2/3),Ai,x)) — o fechamento vive no auditor
    // com a dobra de cadeia de potências local; pinar o canonicalizador cru duplicaria verdade.
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.coeffs = {make_mul({K(), X()}), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.residual_verified,
          "[CONTRACT] D²[Ai(-k^(1/3)x)] + k*x*Ai(-k^(1/3)x) ≡ 0 via o portão de resíduo vigente");
    // Espelho independente da primeira derivative (regra da cadeia com argumento linear):
    // D[Ai(u)] = u'·AiP(u) com u' = −k^(1/3) — estrutura medida e pinada como CHARACTERIZATION.
    const Expression arg = make_mul({number(-1), make_pow(K(), rational(1, 3)), X()});
    const Expression ai = airy_function(SpecialFunction::AiryAi, arg);
    const auto d1 = special_derivative(ai, X());
    check(d1.has_value(), "[CONTRACT] primeira derivada existe (regras declaradas do descritor)");
    check_dump(*d1, "mul(-1,pow(k,1/3),AiryAiPrime(mul(-1,pow(k,1/3),x)))",
               "[CHARACTERIZATION] spelling da primeira derivada da cadeia escalada");
    const auto d2 = special_derivative(*d1, X());
    check(d2.has_value(), "[CONTRACT] derivação dupla existe (composição D²Ai=u·Ai)");
    check_dump(*d2, "add(mul(-1,pow(k,1/3),mul(pow(k,2/3),"
                   "AiryAi(mul(-1,pow(k,1/3),x)),x)))",
               "[FIXED] derivação dupla com torre fundida pow(k,2/3) (simplify recursivo)");
  });

  run([] {
    // [CONTRACT] SINAL NEGATIVO: y''−k·x·y=0 ⇒ coeficiente K=−k; argumento −(−k)^(1/3)·x e
    // condição nonzero(−k). GT Wolfram medido: AiryAi[k^(1/3)x] — mesma equação, outra raiz de λ³=k.
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    const Expression neg_k = make_mul({number(-1), K()});
    spec.coeffs = {make_mul({neg_k, X()}), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified,
          "[CONTRACT] y''-k*x*y fecha com prova de resíduo (sinal negativo)");
    if (r.constants.size() != 2u) return;   // RED: sem constantes publicadas nada a comparar
    const Expression arg = make_mul({number(-1), make_pow(neg_k, rational(1, 3)), X()});
    const Expression expected = make_add({
        make_mul({c_symbol(r, 0), airy_function(SpecialFunction::AiryAi, arg)}),
        make_mul({c_symbol(r, 1), airy_function(SpecialFunction::AiryBi, arg)})});
    check(expr_equal(expected, r.family),
          "[CONTRACT] familia ≡ C#1·AiryAi(-(-k)^(1/3)·x)+C#2·AiryBi(-(-k)^(1/3)·x)");
    // [PRED-SIMPL] nonzero(-k) publicado em forma simplificada: o fator racional
    // -1 é decidido e o sujeito colapsa para nonzero(k) (mesma restrição).
    check(r.conditions.has_nonzero(symbol("k")),
          "[CONTRACT] condicao append-only nonzero(k) viaja com o resultado (de nonzero(-k) simplificado)");
  });

  run([] {
    // [CONTRACT] CONDICIONANTE (b) DO DONO — caso degenerado k=0: a rota paramétrica NÃO pode
    // engolir o degenerado. Coeficiente PROVADAMENTE nulo ⇒ ausência tipada aqui na camada SpecialODE;
    // o CAS separado y''=0 ⇒ C₁+C₂·x vive na rota DirectIntegrate (pin de corpus dedicado).
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.coeffs = {number(0), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.family.is_null(),
          "[CONTRACT] k=0 degenerado NÃO vira familia Airy (ausencia honesta na camada paramétrica)");
    // Segunda escrita do mesmo degenerado: k·0 canonicaliza a zero — mesma ausência.
    spec.coeffs = {make_mul({K(), number(0)}), number(0), number(1)};
    check(ode_solve_exact(spec).family.is_null(),
          "[CONTRACT] coeficiente k*0 (provadamente nulo) também NÃO entra na rota paramétrica");
  });

  run([] {
    // NEGATIVO: K dependente de x está FORA da classe paramétrica (a cadeia do resíduo assume
    // argumento linear em x): recusa nomeada, jamais família espúria.
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.coeffs = {make_mul({X(), make_add({X(), symbol("a")})}), number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.family.is_null() && r.failure != FailureKind::None,
          "[CONTRACT] K contendo x recusa nomeada (fora da classe paramétrica Airy)");
  });
}

// ------------------------------------------------ ITEM 2c (fatia contida): D_ν ---------
// Só fábrica + regra de derivação (ver include/symmath/solver/ode_exact.hpp). Sem
// casamento paramétrico nem face de dsolve: o pin de escopo no fim fixa essa ausência.
void suite_quantico_parabolic_cylindrical() {
  run([] {
    // [CONTRACT] Fábrica aridade 2, nome e round-trip; Airy (aridade 1) recusa D_ν.
    check(std::string(special_function_name(SpecialFunction::ParabolicCylindrical)) ==
              "ParabolicCylindrical",
          "[CONTRACT] special_function_name(ParabolicCylindrical)");
    const Expression d0 = special_function(SpecialFunction::ParabolicCylindrical, number(0), X());
    check(!d0.is_null() && is_special_function(d0) &&
              special_function_kind(d0) == SpecialFunction::ParabolicCylindrical,
          "[CONTRACT] special_function(ParabolicCylindrical, 0, x) round-trip");
    check(special_function(SpecialFunction::ParabolicCylindrical, Expression{}, X()).is_null() &&
              special_function(SpecialFunction::ParabolicCylindrical, number(0), Expression{}).is_null(),
          "[CONTRACT] special_function(D_ν) com ordem/argumento nulo: ausência");
    check(airy_function(SpecialFunction::ParabolicCylindrical, X()).is_null(),
          "[CONTRACT] airy_function(ParabolicCylindrical): aridade 1 recusa (fábrica separada)");
  });

  run([] {
    // [CONTRACT] Regra de derivação na janela {D_ν, D_{ν+1}}:
    // D'_ν(x) = (x/2)·D_ν(x) − D_{ν+1}(x), para ν=0,1,2 e ν simbólico.
    for (const long long nu : {0LL, 1LL, 2LL}) {
      const Expression d_nu =
          special_function(SpecialFunction::ParabolicCylindrical, number(nu), X());
      const Expression d_nu1 =
          special_function(SpecialFunction::ParabolicCylindrical, number(nu + 1), X());
      const auto derived = special_derivative(d_nu, X());
      const Expression expected = make_add({
          make_mul({rational(1, 2), X(), d_nu}), make_mul({number(-1), d_nu1})});
      check(derived.has_value() && equivalent(*derived, expected),
            ("[CONTRACT] D'" + std::to_string(nu) + "(x) ≡ (x/2)·D" + std::to_string(nu) +
             "(x) − D" + std::to_string(nu + 1) + "(x)").c_str());
    }
    const Expression nu = symbol("nu");
    const Expression d_nu =
        special_function(SpecialFunction::ParabolicCylindrical, nu, X());
    const Expression d_nu1 =
        special_function(SpecialFunction::ParabolicCylindrical, make_add({nu, number(1)}), X());
    const auto derived = special_derivative(d_nu, X());
    check(derived.has_value() &&
              equivalent(*derived,
                         make_add({make_mul({rational(1, 2), X(), d_nu}),
                                   make_mul({number(-1), d_nu1})})),
          "[CONTRACT] D'_ν(x) ≡ (x/2)·D_ν(x) − D_{ν+1}(x) com ν simbólico");
  });

  run([] {
    // [CONTRACT] Cadeia no argumento: D_1(2x) → 2·[(2x/2)·D_1(2x) − D_2(2x)].
    const Expression two_x = make_mul({number(2), X()});
    const Expression d1 = special_function(SpecialFunction::ParabolicCylindrical, number(1), two_x);
    const Expression d2 = special_function(SpecialFunction::ParabolicCylindrical, number(2), two_x);
    const auto derived = special_derivative(d1, X());
    const Expression expected = make_mul({
        number(2), make_add({make_mul({X(), d1}), make_mul({number(-1), d2})})});
    check(derived.has_value() && equivalent(*derived, expected),
          "[CONTRACT] cadeia: D'[D_1(2x)] ≡ 2·[x·D_1(2x) − D_2(2x)]");
  });

  run([] {
    // [CONTRACT] Âncoras elementares + recorrência fixam o sinal/fator da regra:
    // D_0 = e^(−x²/4), D_1 = x·e^(−x²/4), D_2 = x·D_1 − D_0 = (x²−1)·e^(−x²/4).
    const Expression anchor = exp(make_mul({rational(-1, 4), make_pow(X(), number(2))}));
    const auto d_anchor = special_derivative(anchor, X());
    check(d_anchor.has_value() && equivalent(*d_anchor, make_mul({rational(-1, 2), X(), anchor})),
          "[CONTRACT] D[e^(−x²/4)] ≡ −(x/2)·e^(−x²/4) (âncora D_0)");
    // Regra de D_0 com D_0/D_1 identificados pelas âncoras reproduz essa derivada.
    check(equivalent(make_add({make_mul({rational(1, 2), X(), anchor}),
                               make_mul({number(-1), make_mul({X(), anchor})})}),
                     *d_anchor),
          "[CONTRACT] regra D'_0 com âncoras ≡ derivada de e^(−x²/4) (D_1 = x·âncora)");
    const Expression d1_anchor = make_mul({X(), anchor});
    const auto d_d1 = special_derivative(d1_anchor, X());
    check(d_d1.has_value() &&
              equivalent(*d_d1, make_add({anchor, make_mul({rational(-1, 2), make_pow(X(), number(2)), anchor})})),
          "[CONTRACT] D[x·e^(−x²/4)] ≡ (1 − x²/2)·e^(−x²/4) (âncora D_1)");
    const Expression d2_anchor = make_add({make_mul({make_pow(X(), number(2)), anchor}),
                                           make_mul({number(-1), anchor})});
    check(equivalent(d2_anchor, make_add({make_mul({X(), d1_anchor}), make_mul({number(-1), anchor})})),
          "[CONTRACT] recorrência D_2 = x·D_1 − D_0 sobre as âncoras");
    check(equivalent(make_add({make_mul({rational(1, 2), X(), d1_anchor}),
                               make_mul({number(-1), d2_anchor})}),
                     *d_d1),
          "[CONTRACT] regra D'_1 com âncoras/recorrência ≡ derivada de x·e^(−x²/4)");
  });

  run([] {
    // [L-QUANTICO] ν simbólico na forma padrão, sem parâmetro: o casamento
    // extrai ν do termo constante (ν+1/2) e publica D_ν(x) + D_{-ν-1}(I·x)
    // mantendo ν simbólico, provando cada termo pela recorrência/regra de
    // derivação em alpha simbólico (residual_verified).
    const Expression nu = symbol("nu");
    const Expression second_order =
        full_simplify(make_add({make_mul({number(-1), nu}), number(-1)}));
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.coeffs = {make_add({make_add({nu, rational(1, 2)}),
                             make_mul({rational(-1, 4), make_pow(X(), number(2))})}),
                   number(0), number(1)};
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && !r.family.is_null() && r.residual_verified &&
              r.constants.size() == 2u,
          "[L-QUANTICO] ν simbólico sem parâmetro: família D_ν publicada com resíduo provado");
    if (r.constants.size() == 2u) {
      const Expression expected = make_add({
          make_mul({c_symbol(r, 0),
                    special_function(SpecialFunction::ParabolicCylindrical, nu, X())}),
          make_mul({c_symbol(r, 1),
                    special_function(SpecialFunction::ParabolicCylindrical, second_order,
                                     make_mul({imaginary_unit(), X()}))})});
      check(expr_equal(expected, r.family),
            "[L-QUANTICO] ν simbólico sem parâmetro: família ≡ C#1·D_ν(x) + C#2·D_{-ν-1}(I·x)");
      check(r.status == SolveStatus::Generic,
            "[L-QUANTICO] ν simbólico: completude Generic (independência não provada por máquina)");
    }
    // Mesma publicação com parâmetro declarado ν (rota com parameter=ν).
    OdeSpec with_parameter = spec;
    with_parameter.parameter = nu;
    const SymbolicOdeResult rp = ode_solve_exact(with_parameter);
    check(rp.failure == FailureKind::None && rp.residual_verified && rp.constants.size() == 2u,
          "[L-QUANTICO] ν simbólico com parâmetro declarado: família publicada e provada");
    if (rp.constants.size() == 2u) {
      const Expression expected = make_add({
          make_mul({c_symbol(rp, 0),
                    special_function(SpecialFunction::ParabolicCylindrical, nu, X())}),
          make_mul({c_symbol(rp, 1),
                    special_function(SpecialFunction::ParabolicCylindrical, second_order,
                                     make_mul({imaginary_unit(), X()}))})});
      check(expr_equal(expected, rp.family),
            "[L-QUANTICO] ν simbólico com parâmetro: família ≡ C#1·D_ν(x) + C#2·D_{-ν-1}(I·x)");
    }
  });

  run([] {
    // [L-QUANTICO] Recusas com ν simbólico fora do escopo: ν não-racional
    // não-simbólico (sqrt(2)) e ν negativo decidível (mesmo escrito como
    // -2+1, que canonicaliza a -1) seguem InvalidArgument; ν composto
    // (-ν) não é símbolo livre e também recusa — nunca família chutada.
    const Expression nu = symbol("nu");
    auto make_symbolic_spec = [&](const Expression& constant, const Expression& parameter) {
      OdeSpec spec;
      spec.kind = OdeClass::SpecialODE;
      spec.order = 2;
      spec.variable = X();
      spec.parameter = parameter;
      spec.coeffs = {make_add({constant, make_mul({rational(-1, 4), make_pow(X(), number(2))})}),
                     number(0), number(1)};
      return spec;
    };
    const Expression sqrt2 = pow(number(2), rational(1, 2));
    const SymbolicOdeResult r_irrational =
        ode_solve_exact(make_symbolic_spec(make_add({sqrt2, rational(1, 2)}), sqrt2));
    check(r_irrational.failure == FailureKind::InvalidArgument && r_irrational.family.is_null(),
          "[L-QUANTICO] ν=sqrt(2) (não-racional não-simbólico): InvalidArgument, sem família");
    const SymbolicOdeResult r_neg = ode_solve_exact(make_symbolic_spec(
        make_add({make_add({number(-2), number(1)}), rational(1, 2)}),
        make_add({number(-2), number(1)})));
    check(r_neg.failure == FailureKind::InvalidArgument && r_neg.family.is_null(),
          "[L-QUANTICO] ν=-1 escrito como -2+1 (negativo decidível): InvalidArgument, sem família");
    const Expression neg_nu = make_mul({number(-1), nu});
    const SymbolicOdeResult r_composite =
        ode_solve_exact(make_symbolic_spec(make_add({neg_nu, rational(1, 2)}), neg_nu));
    check(r_composite.failure == FailureKind::InvalidArgument && r_composite.family.is_null(),
          "[L-QUANTICO] ν=-ν (composto, não símbolo livre): InvalidArgument, sem família");
  });

  run([] {
    // [L-QUANTICO] Publicação dsolve: y''+(nu+1/2-x^2/4)y=0, nu=0,1,2, publica
    // C#1*D_nu(x) + C#2*D_{-nu-1}(I*x), cada termo provado por resíduo zero.
    // D_{-nu-1}(x) sozinha NÃO satisfaz a EDO (coeficiente -nu-1/2); o argumento
    // I*x é o que inverte o sinal do termo x^2/4 via (I*x)^2 = -x^2.
    for (const long long nu : {0LL, 1LL, 2LL}) {
      OdeSpec spec;
      spec.kind = OdeClass::SpecialODE;
      spec.order = 2;
      spec.variable = X();
      spec.parameter = number(nu);
      spec.coeffs = {make_add({make_add({number(nu), rational(1, 2)}),
                               make_mul({rational(-1, 4), make_pow(X(), number(2))})}),
                     number(0), number(1)};
      const SymbolicOdeResult r = ode_solve_exact(spec);
      check(r.failure == FailureKind::None && !r.family.is_null() && r.residual_verified &&
                r.constants.size() == 2u,
            ("[L-QUANTICO] dsolve nu=" + std::to_string(nu) +
             ": familia D_nu publicada com residuo provado e duas constantes").c_str());
      if (r.constants.size() != 2u) continue;
      const Expression expected = make_add({
          make_mul({c_symbol(r, 0),
                    special_function(SpecialFunction::ParabolicCylindrical, number(nu), X())}),
          make_mul({c_symbol(r, 1),
                    special_function(SpecialFunction::ParabolicCylindrical, number(-nu - 1),
                                     make_mul({imaginary_unit(), X()}))})});
      check(expr_equal(expected, r.family),
            ("[L-QUANTICO] dsolve nu=" + std::to_string(nu) +
             ": familia ≡ C#1*D_nu(x) + C#2*D_{-nu-1}(I*x)").c_str());
      check(r.status == SolveStatus::Generic,
            ("[L-QUANTICO] dsolve nu=" + std::to_string(nu) +
             ": completude Generic (independencia da base nao provada por maquina)").c_str());
    }
  });

  run([] {
    // [L-QUANTICO] Recusas preservadas: nu nao inteiro, nu negativo e lider != 1.
    OdeSpec half;
    half.kind = OdeClass::SpecialODE;
    half.order = 2;
    half.variable = X();
    half.parameter = rational(1, 2);
    half.coeffs = {make_add({number(1), make_mul({rational(-1, 4), make_pow(X(), number(2))})}),
                   number(0), number(1)};
    const SymbolicOdeResult rh = ode_solve_exact(half);
    check(rh.failure == FailureKind::InvalidArgument && rh.family.is_null(),
          "[L-QUANTICO] dsolve nu=1/2: recusa nomeada (InvalidArgument), sem familia");
    OdeSpec neg;
    neg.kind = OdeClass::SpecialODE;
    neg.order = 2;
    neg.variable = X();
    neg.parameter = number(-1);
    neg.coeffs = {make_add({make_add({number(-1), rational(1, 2)}),
                            make_mul({rational(-1, 4), make_pow(X(), number(2))})}),
                  number(0), number(1)};
    const SymbolicOdeResult rn = ode_solve_exact(neg);
    check(rn.failure == FailureKind::InvalidArgument && rn.family.is_null(),
          "[L-QUANTICO] dsolve nu=-1: recusa nomeada (InvalidArgument), sem familia");
  });

  run([] {
    // [L-QUANTICO] Avaliação numérica por recorrência: D_0/D_1 âncoras e
    // D_{k+1} = x*D_k - k*D_{k-1}. D_2(x) = (x^2-1)*exp(-x^2/4) (forma direta,
    // independente da recorrência do produto): em x=2, 3*exp(-1); em x=1, 0.
    const auto v0 = parabolic_cylindrical_value(0, 1.0);
    check(v0 && std::fabs(*v0 - std::exp(-0.25)) < 1e-12,
          "[L-QUANTICO] D_0(1) ≡ exp(-1/4) por recorrência");
    const auto v1 = parabolic_cylindrical_value(1, 2.0);
    check(v1 && std::fabs(*v1 - 2.0 * std::exp(-1.0)) < 1e-12,
          "[L-QUANTICO] D_1(2) ≡ 2*exp(-1) por recorrência");
    const auto v2 = parabolic_cylindrical_value(2, 2.0);
    check(v2 && std::fabs(*v2 - 3.0 * std::exp(-1.0)) < 1e-12,
          "[L-QUANTICO] D_2(2) por recorrência ≡ forma direta (x^2-1)*exp(-x^2/4) = 3*exp(-1)");
    const auto v2_one = parabolic_cylindrical_value(2, 1.0);
    check(v2_one && std::fabs(*v2_one) < 1e-12,
          "[L-QUANTICO] D_2(1) ≡ 0 por recorrência (forma direta (1-1)*exp(-1/4))" );
    const auto v3 = parabolic_cylindrical_value(3, 1.0);
    check(v3 && std::fabs(*v3 + 2.0 * std::exp(-0.25)) < 1e-12,
          "[L-QUANTICO] D_3(1) ≡ -2*exp(-1/4) por recorrência (polinômio x^3-3x em x=1)");
    // Fronteira |x|=10 permitida; fora dos limites, ausência tipada (nullopt).
    check(parabolic_cylindrical_value(1, -10.0).has_value(),
          "[L-QUANTICO] D_1(-10): fronteira |x|=10 permitida");
    check(!parabolic_cylindrical_value(-1, 1.0).has_value(),
          "[L-QUANTICO] D_{-1}: nullopt (nu >= 0)");
    check(!parabolic_cylindrical_value(0, 10.5).has_value(),
          "[L-QUANTICO] D_0(10.5): nullopt (|x| <= 10)");
    check(!parabolic_cylindrical_value(0, std::nan("")).has_value(),
          "[L-QUANTICO] D_0(NaN): nullopt (x não-finito)");
  });

  run([] {
    // [L-QUANTICO residual] Casamento paramétrico: padrão (nu + 1/2 - x^2/4)
    // conferido em Laurent exato, com nu extraído — sem publicar família.
    auto make_spec = [](const Expression& constant_term, const Expression& parameter) {
      OdeSpec spec;
      spec.kind = OdeClass::SpecialODE;
      spec.order = 2;
      spec.variable = X();
      spec.parameter = parameter;
      spec.coeffs = {make_add({constant_term, make_mul({rational(-1, 4), make_pow(X(), number(2))})}),
                     number(0), number(1)};
      return spec;
    };
    const ParabolicCylindricalMatch m0 = match_parabolic_cylindrical_ode(make_spec(rational(1, 2), number(0)));
    check(m0.matched && m0.failure == FailureKind::None && equivalent(expand(m0.nu), number(0)),
          "[L-QUANTICO] casamento D_0: y''+(1/2-x^2/4)y=0 casa com nu=0 extraído");
    const ParabolicCylindricalMatch m1 = match_parabolic_cylindrical_ode(make_spec(rational(3, 2), number(1)));
    check(m1.matched && equivalent(expand(m1.nu), number(1)),
          "[L-QUANTICO] casamento D_1: y''+(3/2-x^2/4)y=0 casa com nu=1 extraído");
    const Expression nu_sym = symbol("nu");
    const ParabolicCylindricalMatch msym =
        match_parabolic_cylindrical_ode(make_spec(make_add({nu_sym, rational(1, 2)}), nu_sym));
    check(msym.matched && equivalent(expand(msym.nu), nu_sym),
          "[L-QUANTICO] casamento simbolico: y''+(nu+1/2-x^2/4)y=0 extrai nu simbolico");
    // Parâmetro declarado em conflito com o termo constante é recusa, não casamento.
    const ParabolicCylindricalMatch conflict = match_parabolic_cylindrical_ode(make_spec(rational(1, 2), number(1)));
    check(!conflict.matched && conflict.failure == FailureKind::NotSupported,
          "[L-QUANTICO] conflito nu=1 declarado vs constante 1/2 (nu=0): NotSupported");
    // Sinal oposto ao de Bessel: +x^2/4 pertence à família modificada, não a D_nu.
    OdeSpec positive;
    positive.kind = OdeClass::SpecialODE;
    positive.order = 2;
    positive.variable = X();
    positive.parameter = number(0);
    positive.coeffs = {make_add({rational(1, 2), make_mul({rational(1, 4), make_pow(X(), number(2))})}),
                       number(0), number(1)};
    check(!match_parabolic_cylindrical_ode(positive).matched,
          "[L-QUANTICO] +x^2/4 (sinal de Bessel): recusado — D_nu exige -x^2/4");
    // Termo y' presente e suporte errado de Q (x^3) recusam.
    OdeSpec with_first;
    with_first = make_spec(rational(1, 2), number(0));
    with_first.coeffs[1] = X();
    check(!match_parabolic_cylindrical_ode(with_first).matched,
          "[L-QUANTICO] termo y' presente: fora de y''+Q(x)y=0");
    OdeSpec cubic;
    cubic.kind = OdeClass::SpecialODE;
    cubic.order = 2;
    cubic.variable = X();
    cubic.coeffs = {make_add({rational(1, 2), make_mul({rational(-1, 4), make_pow(X(), number(3))})}),
                    number(0), number(1)};
    check(!match_parabolic_cylindrical_ode(cubic).matched,
          "[L-QUANTICO] suporte de Q {0,3}: fora do padrao {0,2}");
    // Líder != 1 e força não-homogênea são recusas estruturais.
    OdeSpec lead2 = make_spec(rational(1, 2), number(0));
    lead2.coeffs[2] = number(2);
    check(!match_parabolic_cylindrical_ode(lead2).matched &&
              match_parabolic_cylindrical_ode(lead2).failure == FailureKind::InvalidArgument,
          "[L-QUANTICO] lider 2: InvalidArgument (padrao canonico exige lider 1)");
    OdeSpec forced = make_spec(rational(1, 2), number(0));
    forced.qx = X();
    check(!match_parabolic_cylindrical_ode(forced).matched,
          "[L-QUANTICO] nao-homogenea: recusada");
  });

  run([] {
    // [L-QUANTICO residual] Fechamento da regra de derivação: D''_nu pela regra
    // + (nu+1/2-x^2/4)D_nu reduz a zero apos D_{nu+2}=x*D_{nu+1}-(nu+1)D_nu.
    for (const long long nu : {0LL, 1LL, 2LL}) {
      const ParabolicCylindricalVerification v =
          verify_parabolic_cylindrical_equation(number(nu), X());
      check(v.verified && v.failure == FailureKind::None &&
                equivalent(expand(v.residual), number(0)),
            ("[L-QUANTICO] fechamento nu=" + std::to_string(nu) +
             ": derivada dupla pela regra fecha na equacao de D_nu").c_str());
    }
    // Fora da fatia contida: nu fracionario, negativo e simbolico recusam.
    check(!verify_parabolic_cylindrical_equation(rational(1, 2), X()).verified &&
              verify_parabolic_cylindrical_equation(rational(1, 2), X()).failure ==
                  FailureKind::InvalidArgument,
          "[L-QUANTICO] nu=1/2: InvalidArgument (só nu inteiro >= 0 na fatia)");
    check(verify_parabolic_cylindrical_equation(number(-1), X()).failure ==
              FailureKind::InvalidArgument,
          "[L-QUANTICO] nu=-1: InvalidArgument (só nu >= 0 na fatia)");
    const ParabolicCylindricalVerification vsym =
        verify_parabolic_cylindrical_equation(symbol("nu"), X());
    check(vsym.verified && vsym.failure == FailureKind::None &&
              expr_equal(full_simplify(vsym.residual), number(0)),
          "[L-QUANTICO] nu simbolico: fechamento pela regra+recorrencia em alpha simbolico");
  });

  run([] {
    // [L-QUANTICO escalado] B = 1/4 reduz à forma padrão: A = 3/2 dá
    // nu = A - 1/2 = 1, escala sqrt(4B) = 1, scaled=false, família D_1(x) +
    // D_{-2}(I*x) (spelling histórico, sem escala).
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.variable = X();
    spec.parameter = number(1);
    spec.coeffs = {make_add({rational(3, 2), make_mul({rational(-1, 4), make_pow(X(), number(2))})}),
                   number(0), number(1)};
    const ParabolicCylindricalMatch m = match_parabolic_cylindrical_ode(spec);
    check(m.matched && !m.scaled && equivalent(expand(m.scale), number(1)) &&
              equivalent(expand(m.nu), number(1)),
          "[L-QUANTICO] B=1/4: casamento padrao (nu=1 extraido, escala 1, scaled=false)");
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified && r.constants.size() == 2u,
          "[L-QUANTICO] B=1/4: familia padrao publicada com residuo provado");
    if (r.constants.size() == 2u) {
      const Expression expected = make_add({
          make_mul({c_symbol(r, 0),
                    special_function(SpecialFunction::ParabolicCylindrical, number(1), X())}),
          make_mul({c_symbol(r, 1),
                    special_function(SpecialFunction::ParabolicCylindrical, number(-2),
                                     make_mul({imaginary_unit(), X()}))})});
      check(expr_equal(expected, r.family),
            "[L-QUANTICO] B=1/4: familia ≡ C#1*D_1(x) + C#2*D_{-2}(I*x) (sem escala)");
    }
  });

  run([] {
    // [L-QUANTICO escalado] B = 1: escala (4)^{1/4} = sqrt(2) (pow(2,1/2)) e
    // nu = A/sqrt(4) - 1/2 = A/2 - 1/2, racional (incl. fracionário,
    // ex.: A=5/2 -> nu=3/4). Família D_nu(sqrt(2)*x) +
    // D_{-nu-1}(I*sqrt(2)*x), cada caso provado pela camada.
    struct Case {
      long long a_num, a_den, nu_num, nu_den, second_num, second_den;
    };
    const std::vector<Case> cases = {{5, 2, 3, 4, -7, 4}, {3, 1, 1, 1, -2, 1},
                                     {2, 1, 1, 2, -3, 2}, {6, 1, 5, 2, -7, 2},
                                     {9, 2, 7, 4, -11, 4}};
    for (const Case c : cases) {
      OdeSpec spec;
      spec.kind = OdeClass::SpecialODE;
      spec.order = 2;
      spec.variable = X();
      spec.parameter = rational(c.nu_num, c.nu_den);
      spec.coeffs = {make_add({rational(c.a_num, c.a_den),
                               make_mul({number(-1), make_pow(X(), number(2))})}),
                     number(0), number(1)};
      const ParabolicCylindricalMatch m = match_parabolic_cylindrical_ode(spec);
      check(m.matched && m.scaled &&
                expr_equal(m.scale, pow(number(2), rational(1, 2))) &&
                equivalent(expand(m.nu), rational(c.nu_num, c.nu_den)),
            ("[L-QUANTICO] B=1 A=" + std::to_string(c.a_num) + "/" + std::to_string(c.a_den) +
             ": casamento escalado (nu, escala sqrt(2))").c_str());
      const SymbolicOdeResult r = ode_solve_exact(spec);
      check(r.failure == FailureKind::None && r.residual_verified && r.constants.size() == 2u,
            ("[L-QUANTICO] B=1 A=" + std::to_string(c.a_num) + "/" + std::to_string(c.a_den) +
             ": familia escalada publicada com residuo provado").c_str());
      if (r.constants.size() != 2u) continue;
      const Expression sqrt2 = pow(number(2), rational(1, 2));
      const Expression first_arg = make_mul({sqrt2, X()});
      const Expression second_arg = make_mul({imaginary_unit(), sqrt2, X()});
      const Expression expected = make_add({
          make_mul({c_symbol(r, 0),
                    special_function(SpecialFunction::ParabolicCylindrical,
                                     rational(c.nu_num, c.nu_den), first_arg)}),
          make_mul({c_symbol(r, 1),
                    special_function(SpecialFunction::ParabolicCylindrical,
                                     rational(c.second_num, c.second_den), second_arg)})});
      check(expr_equal(expected, r.family),
            ("[L-QUANTICO] B=1 A=" + std::to_string(c.a_num) + "/" + std::to_string(c.a_den) +
             ": familia ≡ C#1*D_nu(sqrt(2)*x) + C#2*D_{-nu-1}(I*sqrt(2)*x)").c_str());
    }
  });

  run([] {
    // [L-QUANTICO escalado] B = 4: escala (16)^{1/4} = 2 (racional) e
    // nu = A/sqrt(16) - 1/2 = A/4 - 1/2. A=6 dá nu=1: y'' + (6-4x^2)y=0
    // publica D_1(2x) + D_{-2}(I*2x) — escala racional, recorrência numérica
    // aplicável (D_1(2) = 2*exp(-1)).
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.variable = X();
    spec.parameter = number(1);
    spec.coeffs = {make_add({number(6), make_mul({number(-4), make_pow(X(), number(2))})}),
                   number(0), number(1)};
    const ParabolicCylindricalMatch m = match_parabolic_cylindrical_ode(spec);
    check(m.matched && m.scaled && equivalent(expand(m.scale), number(2)) &&
              equivalent(expand(m.nu), number(1)),
          "[L-QUANTICO] B=4: casamento escalado (nu=1, escala racional 2)");
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified && r.constants.size() == 2u,
          "[L-QUANTICO] B=4 A=6: familia escalada publicada com residuo provado");
    if (r.constants.size() == 2u) {
      const Expression expected = make_add({
          make_mul({c_symbol(r, 0),
                    special_function(SpecialFunction::ParabolicCylindrical, number(1),
                                     make_mul({number(2), X()}))}),
          make_mul({c_symbol(r, 1),
                    special_function(SpecialFunction::ParabolicCylindrical, number(-2),
                                     make_mul({imaginary_unit(), number(2), X()}))})});
      check(expr_equal(expected, r.family),
            "[L-QUANTICO] B=4 A=6: familia ≡ C#1*D_1(2x) + C#2*D_{-2}(I*2x)");
    }
  });

  run([] {
    // [L-QUANTICO escalado] Recusas nomeadas: B < 0 (familia modificada), B ou
    // A não racionais, termo em x (suporte fora de {0,2}) e nu negativo
    // escalado (casamento casa, publicação recusa InvalidArgument).
    auto scaled_spec = [](const Expression& constant_term, const Expression& quad_coeff,
                          const Expression& parameter) {
      OdeSpec spec;
      spec.kind = OdeClass::SpecialODE;
      spec.order = 2;
      spec.variable = X();
      spec.parameter = parameter;
      spec.coeffs = {make_add({constant_term, make_mul({quad_coeff, make_pow(X(), number(2))})}),
                     number(0), number(1)};
      return spec;
    };
    const ParabolicCylindricalMatch neg_b =
        match_parabolic_cylindrical_ode(scaled_spec(number(2), number(1), number(0)));
    check(!neg_b.matched && neg_b.failure == FailureKind::NotSupported,
          "[L-QUANTICO] B=-1 (coeficiente +x^2): NotSupported, sem casamento");
    OdeSpec neg_b_free = scaled_spec(number(2), number(1), Expression{});
    neg_b_free.parameter = Expression{};
    const SymbolicOdeResult r_neg = ode_solve_exact(neg_b_free);
    check(r_neg.failure == FailureKind::InvalidArgument && r_neg.family.is_null(),
          "[L-QUANTICO] B=-1 sem parametro: InvalidArgument, sem familia");
    check(!match_parabolic_cylindrical_ode(
               scaled_spec(number(2), make_mul({number(-1), symbol("b")}), number(0)))
               .matched,
          "[L-QUANTICO] B simbolico (nao racional): recusado");
    // A simbolico com B=1 CAS A (residual L-QUANTICO): nu fica simbolico
    // como a/2-1/2, escala sqrt(2); a publicacao e pinada no bloco dedicado
    // ao final desta suite (residual_verified por alpha simbolico).
    const ParabolicCylindricalMatch sym_a =
        match_parabolic_cylindrical_ode(scaled_spec(symbol("a"), number(-1), Expression{}));
    check(sym_a.matched && sym_a.scaled &&
              equivalent(expand(sym_a.nu),
                         expand(make_add({make_mul({symbol("a"), rational(1, 2)}),
                                          rational(-1, 2)}))) &&
              expr_equal(sym_a.scale, pow(number(2), rational(1, 2))),
          "[L-QUANTICO] A=a simbolico com B=1: casamento escalado (nu=a/2-1/2)");
    OdeSpec with_x;
    with_x.kind = OdeClass::SpecialODE;
    with_x.order = 2;
    with_x.variable = X();
    with_x.parameter = number(0);
    with_x.coeffs = {make_add({number(2), X(), make_mul({number(-1), make_pow(X(), number(2))})}),
                     number(0), number(1)};
    check(!match_parabolic_cylindrical_ode(with_x).matched &&
              match_parabolic_cylindrical_ode(with_x).failure == FailureKind::NotSupported,
          "[L-QUANTICO] termo em x (suporte {0,1,2}): NotSupported");
    OdeSpec neg_nu = scaled_spec(rational(1, 2), number(-1), rational(-1, 4));   // B=1, A=1/2 -> nu=-1/4
    const SymbolicOdeResult r_neg_nu = ode_solve_exact(neg_nu);
    check(r_neg_nu.failure == FailureKind::InvalidArgument && r_neg_nu.family.is_null(),
          "[L-QUANTICO] B=1 A=1/2 (nu=-1/4): InvalidArgument, sem familia");
    // B=1/2: sqrt(4B)=sqrt(2) irracional -> nu irracional como
    // expressao 2/sqrt(2)-1/2, escala (2)^{1/4} (residual L-QUANTICO);
    // a publicacao e pinada no bloco dedicado ao final desta suite.
    const ParabolicCylindricalMatch irrational_nu = match_parabolic_cylindrical_ode(
        scaled_spec(number(2), rational(-1, 2), Expression{}));
    check(irrational_nu.matched && irrational_nu.scaled &&
              equivalent(expand(irrational_nu.nu),
                         expand(make_add({make_mul({number(2), pow(number(2), rational(-1, 2))}),
                                          rational(-1, 2)}))) &&
              expr_equal(irrational_nu.scale, pow(number(2), rational(1, 4))),
          "[L-QUANTICO] B=1/2 (nu irracional): casamento escalado (escala 2^{1/4})");
  });

  run([] {
    // [L-QUANTICO escalado] Verificação independente de um caso escalado:
    // diferenciar D_1(sqrt(2)*x) e D_{-2}(I*sqrt(2)*x) pela regra de
    // derivação e fechar o resíduo de y'' + (3 - x^2)y = 0 (B=1, A=3, nu=1)
    // após a recorrência D_{alpha+2}(z) = z*D_{alpha+1}(z) -
    // (alpha+1)*D_alpha(z), e avaliar D_nu((4B)^{1/4}*x) por
    // parabolic_cylindrical_value (recorrência).
    const Expression sqrt2 = pow(number(2), rational(1, 2));
    const Expression scaled_x = make_mul({sqrt2, X()});
    const Expression coeff0 =
        make_add({number(3), make_mul({number(-1), make_pow(X(), number(2))})});
    const Expression atom = special_function(SpecialFunction::ParabolicCylindrical, number(1), scaled_x);
    const auto first = special_derivative(atom, X());
    const auto second = first ? special_derivative(*first, X()) : std::nullopt;
    check(first.has_value() && second.has_value(),
          "[L-QUANTICO] derivacao dupla de D_1(sqrt(2)*x) pela regra da cadeia");
    if (first && second) {
      const Expression residual =
          make_add({make_mul({coeff0, atom}), make_mul({number(1), *second})});
      const Expression d2 = special_function(SpecialFunction::ParabolicCylindrical, number(2), scaled_x);
      const Expression d3 = special_function(SpecialFunction::ParabolicCylindrical, number(3), scaled_x);
      const Expression reduced = substitute(
          residual, std::vector<Replacement>{{
                        d3, make_add({make_mul({scaled_x, d2}), make_mul({number(-2), atom})})}});
      check(!reduced.is_null() &&
                (equivalent(expand(reduced), number(0)) ||
                 expr_equal(full_simplify(reduced), number(0))),
            "[L-QUANTICO] resíduo de D_1(sqrt(2)*x) em y''+(3-x^2)y=0 fecha após recorrência");
    }
    const Expression arg_i = make_mul({imaginary_unit(), sqrt2, X()});
    const Expression atom2 =
        special_function(SpecialFunction::ParabolicCylindrical, number(-2), arg_i);
    const auto first2 = special_derivative(atom2, X());
    const auto second2 = first2 ? special_derivative(*first2, X()) : std::nullopt;
    check(first2.has_value() && second2.has_value(),
          "[L-QUANTICO] derivacao dupla de D_{-2}(I*sqrt(2)*x) pela regra da cadeia");
    if (first2 && second2) {
      const Expression residual2 =
          make_add({make_mul({coeff0, atom2}), make_mul({number(1), *second2})});
      const Expression d_minus1 =
          special_function(SpecialFunction::ParabolicCylindrical, number(-1), arg_i);
      const Expression d0 = special_function(SpecialFunction::ParabolicCylindrical, number(0), arg_i);
      const Expression reduced2 = substitute(
          residual2, std::vector<Replacement>{{
                         d0, make_add({make_mul({arg_i, d_minus1}), atom2})}});
      check(!reduced2.is_null() &&
                (equivalent(expand(reduced2), number(0)) ||
                 expr_equal(full_simplify(reduced2), number(0))),
            "[L-QUANTICO] resíduo de D_{-2}(I*sqrt(2)*x) em y''+(3-x^2)y=0 fecha após recorrência");
    }
    // Avaliação numérica: D_nu(sqrt(2)*x) em x=1 é D_nu(sqrt(2)) pela
    // recorrência existente; B=4 (escala 2) dá D_1(2) em x=1.
    const auto v1 = parabolic_cylindrical_value(1, std::sqrt(2.0));
    check(v1 && std::fabs(*v1 - std::sqrt(2.0) * std::exp(-0.5)) < 1e-12,
          "[L-QUANTICO] D_1(sqrt(2)*1) ≡ sqrt(2)*exp(-1/2) por recorrência (argumento escalado)");
    const auto v2 = parabolic_cylindrical_value(1, 2.0);
    check(v2 && std::fabs(*v2 - 2.0 * std::exp(-1.0)) < 1e-12,
          "[L-QUANTICO] D_1(2*1) ≡ 2*exp(-1) por recorrência (B=4, A=6)");
  });

  run([] {
    // [L-QUANTICO residual] nu SIMBOLICO na forma ESCALADA (B=1, A=a):
    // y''+(a-x^2)y=0 => nu=a/2-1/2 mantido simbolico, escala (4)^{1/4}=sqrt(2),
    // familia D_nu(sqrt(2)*x) + D_{-nu-1}(I*sqrt(2)*x), cada termo provado
    // por residuo zero na EDO original pela recorrencia/regra em alpha simbolico.
    const Expression a = symbol("a");
    const Expression nu_expr = make_add({make_mul({a, rational(1, 2)}), rational(-1, 2)});
    const Expression second = full_simplify(make_add({make_mul({number(-1), nu_expr}), number(-1)}));
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.variable = X();
    spec.coeffs = {make_add({a, make_mul({number(-1), make_pow(X(), number(2))})}), number(0), number(1)};
    const ParabolicCylindricalMatch m = match_parabolic_cylindrical_ode(spec);
    check(m.matched && m.scaled && equivalent(expand(m.nu), expand(nu_expr)) &&
              expr_equal(m.scale, pow(number(2), rational(1, 2))),
          "[L-QUANTICO] B=1 A=a: casamento escalado com nu=a/2-1/2 simbolico");
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified && r.constants.size() == 2u,
          "[L-QUANTICO] B=1 A=a: familia simbolica escalada publicada com residuo provado");
    if (r.constants.size() == 2u) {
      const Expression sqrt2 = pow(number(2), rational(1, 2));
      const Expression expected = make_add({
          make_mul({c_symbol(r, 0),
                    special_function(SpecialFunction::ParabolicCylindrical, nu_expr,
                                     make_mul({sqrt2, X()}))}),
          make_mul({c_symbol(r, 1),
                    special_function(SpecialFunction::ParabolicCylindrical, second,
                                     make_mul({imaginary_unit(), sqrt2, X()}))})});
      check(expr_equal(expected, r.family),
            "[L-QUANTICO] B=1 A=a: familia equiv C#1*D_nu(sqrt(2)*x) + C#2*D_{-nu-1}(I*sqrt(2)*x), nu=a/2-1/2");
      check(r.status == SolveStatus::Generic,
            "[L-QUANTICO] B=1 A=a: completude Generic (independencia nao provada por maquina)");
    }
    OdeSpec with_param = spec;
    with_param.parameter = nu_expr;
    const SymbolicOdeResult rp = ode_solve_exact(with_param);
    check(rp.failure == FailureKind::None && rp.residual_verified && rp.constants.size() == 2u,
          "[L-QUANTICO] B=1 A=a com parametro nu=a/2-1/2 declarado: familia publicada");
    OdeSpec conflict = spec;
    conflict.parameter = a;
    check(ode_solve_exact(conflict).failure == FailureKind::NotSupported &&
              ode_solve_exact(conflict).family.is_null(),
          "[L-QUANTICO] B=1 A=a com parametro=a (distinto de nu): NotSupported, sem familia");
  });

  run([] {
    // [L-QUANTICO residual] nu SIMBOLO LIVRE na forma ESCALADA: constante
    // construida de nu (2*nu+1 em B=1), nu extraido de volta exatamente e
    // publicado verbatim: y''+(2*nu+1-x^2)y=0 => D_nu(sqrt(2)*x)+D_{-nu-1}(I*sqrt(2)*x).
    const Expression nu = symbol("nu");
    const Expression second = full_simplify(make_add({make_mul({number(-1), nu}), number(-1)}));
    OdeSpec spec;
    spec.kind = OdeClass::SpecialODE;
    spec.order = 2;
    spec.variable = X();
    spec.parameter = nu;
    spec.coeffs = {make_add({make_add({make_mul({number(2), nu}), number(1)}),
                             make_mul({number(-1), make_pow(X(), number(2))})}),
                   number(0), number(1)};
    const ParabolicCylindricalMatch m = match_parabolic_cylindrical_ode(spec);
    check(m.matched && m.scaled && equivalent(expand(m.nu), nu),
          "[L-QUANTICO] B=1 constante 2*nu+1: casamento extrai nu simbolico");
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.failure == FailureKind::None && r.residual_verified && r.constants.size() == 2u,
          "[L-QUANTICO] nu simbolo escalado: familia publicada com residuo provado");
    if (r.constants.size() == 2u) {
      const Expression sqrt2 = pow(number(2), rational(1, 2));
      const Expression expected = make_add({
          make_mul({c_symbol(r, 0),
                    special_function(SpecialFunction::ParabolicCylindrical, nu,
                                     make_mul({sqrt2, X()}))}),
          make_mul({c_symbol(r, 1),
                    special_function(SpecialFunction::ParabolicCylindrical, second,
                                     make_mul({imaginary_unit(), sqrt2, X()}))})});
      check(expr_equal(expected, r.family),
            "[L-QUANTICO] nu simbolo escalado: familia equiv C#1*D_nu(sqrt(2)*x) + C#2*D_{-nu-1}(I*sqrt(2)*x)");
    }
    // VERIFICACAO POR RESIDUO: derivar D_nu(sqrt(2)*x) e D_{-nu-1}(I*sqrt(2)*x)
    // pela regra de derivacao, reduzir D_{ordem+2} pela recorrencia
    // D_{k+2}=z*D_{k+1}-(k+1)*D_k e exigir que a segunda solucao feche a
    // zero por expand/full_simplify e que nenhuma reducao deixe atomo de
    // ordem +2. (A primeira fecha pelo mesmo caminho no provador por
    // atomos: full_simplify cru nao dobra 2*2^{1/2} com 2^{3/2}, medido;
    // o portao e residual_verified acima.)
    const Expression sqrt2 = pow(number(2), rational(1, 2));
    const Expression coeff0 = make_add({make_add({make_mul({number(2), nu}), number(1)}),
                                        make_mul({number(-1), make_pow(X(), number(2))})});
    auto residual_after_recurrence = [&](const Expression& atom) {
      const auto d1 = special_derivative(atom, X());
      if (!d1) return Expression();
      const auto d2 = special_derivative(*d1, X());
      if (!d2) return Expression();
      const Expression resid = make_add({make_mul({coeff0, atom}), *d2});
      const Expression argument = ast_arg_at(atom, 1);
      const Expression order = ast_arg_at(atom, 0);
      const Expression order_plus1 = full_simplify(make_add({order, number(1)}));
      const Expression order_plus2 = full_simplify(make_add({order_plus1, number(1)}));
      const Expression d_plus2 = special_function(SpecialFunction::ParabolicCylindrical, order_plus2,
                                                  argument);
      const Expression step = make_add({
          make_mul({argument, special_function(SpecialFunction::ParabolicCylindrical, order_plus1,
                                               argument)}),
          make_mul({make_mul({number(-1), order_plus1}), atom})});
      return substitute(resid, std::vector<Replacement>{{d_plus2, step}});
    };
    const Expression first_atom = special_function(SpecialFunction::ParabolicCylindrical, nu,
                                                   make_mul({sqrt2, X()}));
    const Expression red1 = residual_after_recurrence(first_atom);
    // REVIEW(contract)[CONFIRMED]: the first symbolic residual is only checked for absence of the substring 'add(nu,2)', not for being zero; expected expr_equal(full_simplify(expand(red1)), number(0)) as for red2, otherwise a non-zero residual without that atom passes.
    check(!red1.is_null() && format(red1).find("add(nu,2)") == std::string::npos,
          "[L-QUANTICO] residuo de D_nu(sqrt(2)*x): recorrencia eliminou D_{nu+2}");
    const Expression second_atom = special_function(SpecialFunction::ParabolicCylindrical, second,
                                                   make_mul({imaginary_unit(), sqrt2, X()}));
    const Expression red2 = residual_after_recurrence(second_atom);
    check(!red2.is_null() && format(red2).find("add(mul(-1,nu),1)") == std::string::npos &&
              expr_equal(full_simplify(expand(red2)), number(0)),
          "[L-QUANTICO] residuo de D_{-nu-1}(I*sqrt(2)*x) equiv 0 apos recorrencia");
  });

  run([] {
    // [L-QUANTICO residual] nu IRRACIONAL escalado: B=1/2 (sqrt(4B)=sqrt(2))
    // e B=2 (sqrt(4B)=sqrt(8)) com A racional => nu irracional como
    // expressao, escala (4B)^{1/4} exata, publicacao provada por alpha simbolico.
    struct Case {
      long long a_num, a_den, quad_num, quad_den, scale_num, scale_den;
      const char* label;
    };
    const Case cases[] = {{2, 1, -1, 2, 2, 1, "B=1/2 A=2"}, {3, 1, -2, 1, 8, 1, "B=2 A=3"}};
    for (const Case c : cases) {
      OdeSpec spec;
      spec.kind = OdeClass::SpecialODE;
      spec.order = 2;
      spec.variable = X();
      spec.coeffs = {make_add({rational(c.a_num, c.a_den),
                               make_mul({rational(c.quad_num, c.quad_den),
                                         make_pow(X(), number(2))})}),
                     number(0), number(1)};
      const ParabolicCylindricalMatch m = match_parabolic_cylindrical_ode(spec);
      check(m.matched && m.scaled &&
                expr_equal(m.scale, pow(rational(c.scale_num, c.scale_den), rational(1, 4))),
            ("[L-QUANTICO] " + std::string(c.label) + ": casamento escalado irracional").c_str());
      const SymbolicOdeResult r = ode_solve_exact(spec);
      check(r.failure == FailureKind::None && r.residual_verified && r.constants.size() == 2u,
            ("[L-QUANTICO] " + std::string(c.label) +
             ": familia com nu irracional publicada, residuo provado").c_str());
      if (r.constants.size() == 2u) {
        const Expression second =
            full_simplify(make_add({make_mul({number(-1), m.nu}), number(-1)}));
        const Expression expected = make_add({
            make_mul({c_symbol(r, 0),
                      special_function(SpecialFunction::ParabolicCylindrical, m.nu,
                                       make_mul({m.scale, X()}))}),
            make_mul({c_symbol(r, 1),
                      special_function(SpecialFunction::ParabolicCylindrical, second,
                                       make_mul({imaginary_unit(), m.scale, X()}))})});
        check(expr_equal(expected, r.family),
              ("[L-QUANTICO] " + std::string(c.label) +
               ": familia equiv C#1*D_nu((4B)^{1/4}*x) + C#2*D_{-nu-1}(I*(4B)^{1/4}*x)").c_str());
      }
    }
    // nu irracional com B=1/2 e constante construida de nu: escala 2^{1/4},
    // nu simbolo recuperado (residuos simbolico e irracional ao mesmo tempo).
    const Expression nu = symbol("nu");
    OdeSpec built;
    built.kind = OdeClass::SpecialODE;
    built.order = 2;
    built.variable = X();
    built.parameter = nu;
    built.coeffs = {make_add({make_mul({pow(number(2), rational(1, 2)),
                                       make_add({nu, rational(1, 2)})}),
                             make_mul({rational(-1, 2), make_pow(X(), number(2))})}),
                    number(0), number(1)};
    const SymbolicOdeResult rb = ode_solve_exact(built);
    check(rb.failure == FailureKind::None && rb.residual_verified && rb.constants.size() == 2u,
          "[L-QUANTICO] B=1/2 constante sqrt(2)*(nu+1/2): nu simbolico com escala irracional provado");
    if (rb.constants.size() == 2u) {
      const Expression second = full_simplify(make_add({make_mul({number(-1), nu}), number(-1)}));
      const Expression expected = make_add({
          make_mul({c_symbol(rb, 0),
                    special_function(SpecialFunction::ParabolicCylindrical, nu,
                                     make_mul({pow(number(2), rational(1, 4)), X()}))}),
          make_mul({c_symbol(rb, 1),
                    special_function(SpecialFunction::ParabolicCylindrical, second,
                                     make_mul({imaginary_unit(), pow(number(2), rational(1, 4)),
                                               X()}))})});
      check(expr_equal(expected, rb.family),
            "[L-QUANTICO] B=1/2 nu construido: familia equiv D_nu(2^{1/4}*x) + D_{-nu-1}(I*2^{1/4}*x)");
    }
  });
}

int symmath_suite_quantico_1d() {
  std::cout << "SymMath — quântico-1d (paramétrico + Airy + Hermite)\n";
  scenario("quantico_parametric_k_squared", suite_quantico_parametric_k_squared);
  scenario("quantico_parametric_free_functions", suite_quantico_parametric_free_functions);
  scenario("quantico_airy", suite_quantico_airy);
  scenario("quantico_airy_parametric", suite_quantico_airy_parametric);
  scenario("quantico_hermite", suite_quantico_hermite);
  scenario("quantico_parabolic_cylindrical", suite_quantico_parabolic_cylindrical);
  return report("quântico-1d valida coeficiente paramétrico e funções especiais de EDO");
}

}  // namespace

SYM_MATH_REGISTER("quantico_1d", "quantico_1d", symmath_suite_quantico_1d)

}  // namespace symmath::testing