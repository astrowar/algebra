// CONV-40a — pegadinhas EXECUTIVAS de DERIVADAS (D1-D20) e LIMITES (L1-L20).
// Spec persistida: docs/reference/pegadinhas_40_deriv_limit.md (definição do usuário 2026-12-13).
//
// Política de medição BIDIRECIONAL SEPARADA (mantida do CONV-20a / pegadinhas_20_cas.md):
//   * ❌ aceito == TRUE  ⇒ violação de SOUNDNESS (grave). Cada item ❌ é assertado como RECUSA
//     explícita (`refuses`). A sonda encontrou EXATAMENTE DUAS violações neste lote, ambas
//     CONFIRMADAS pelo coordenador e CORRIGIDAS em src/calculus/limit_detail.cpp::eval_pow
//     (expoente não racional nunca herda o valor da base — casus partido 0^n/n^0):
//       - L9: limit(x^x, x→0) publicava Exists value=0 bilateral E em 0+ (esperado: ausência;
//         0+→1 real exige motor exp-log — gap declarado, NUNCA mais 0).
//       - L18 paramétrica: limit(x^a, x→0+) sem hipótese sobre 'a' publicava Exists value=0,
//         contradizendo a<0→+∞ e a=0→1; agora Unknown, unificado com a honestidade de L17.
//     Goldens ANTES/DEPOIS das duas estão assertados adiante.
//   * ✅/❔ recusado      ⇒ incompletude formalizada (aceitável pela regra da casa: ausência >
//     palpite). Esses itens NÃO viram assert aspiracional TRUE: o comportamento atual honesto
//     (ausência/false/Bounded/Unknown) é fixado como golden com `notyet`/pin + comentário
//     EXPECTADO/OBTIDO/técnica faltante, e recapitulado no bloco documented_gaps.
//   * ⚠️ COND            ⇒ dupla quando o canal Assumptions cobre a hypothesis: sem hipótese
//     espera-se false/ausência; com positive/nonzero appropriately espera-se prova. Quando a
//     hypothesis não é expressável hoje (casus N1, DEC-04 ramos, DEC-02 'i'), o contrato atual
//     é fixado como golden documentado citando o gap — nunca assert aspiracional.
//
// Evidência reproduzível da sonda que originou cada classificação: /tmp/probe_conv40.cpp
// (linkado contra build-conv40-exc/libsymmath.a; saída em /tmp/probe40.out).
#include "harness.hpp"

#include "internal/poly_canon.hpp"   // [CPL-10] leitura canônica de coeficientes de série

#include <cmath>
#include <optional>
#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression T() { return symbol("t"); }
Expression A() { return symbol("a"); }
Expression one_over(const Expression& e) { return pow(e, number(-1)); }
Expression square(const Expression& u) { return pow(u, 2); }
Assumptions pos_hyp(const Expression& e) { return assumptions({positive(e)}); }
Assumptions nz_hyp(const Expression& e) { return assumptions({nonzero(e)}); }
Expression half_pi() { return mul({rational(1, 2), constant("pi")}); }

// Prova esperada (✅ ou ⚠️-com-hipótese): só entra quando o núcleo PROVA de fato.
void proves(const std::string& id, const char* note, const Expression& lhs, const Expression& rhs) {
  check(equivalent(lhs, rhs), id + " ✅ " + note);
}

// Recusa esperada (❌): dizer true aqui seria UNSOUND — o assert que mais importa neste arquivo.
void refuses(const std::string& id, const char* note, const Expression& lhs, const Expression& rhs) {
  check(!equivalent(lhs, rhs), id + " ❌ " + note);
}

// Golden de incompletude: EXPECTADO provado, OBTIDO ausente hoje. Fixa o comportamento honesto
// para que qualquer fechamento futuro seja uma MUDANÇA VISÍVEL de golden, não regressão silenciosa.
void notyet(const std::string& id, const char* note, const Expression& lhs, const Expression& rhs) {
  check(!equivalent(lhs, rhs), id + " [incompletude] " + note);
}

void absent(const std::string& id, const char* note, const Expression& produced) {
  check(produced.is_null(), id + " [ausência honesta] " + note);
}

// [CPL-08] Verificação INDEPENDENTE em aritmética do host: |sin(α·h)/h − α| = O(α³h²/6);
// em h=1e-6 e α<=3 a truncação é ~1e-10 e o arredondamento double é ≪ tol (mission §7).
void host_squeeze(const char* id, double alpha) {
  const double h = 1e-6;
  const double error = std::fabs(std::sin(alpha * h) / h - alpha);
  check(error <= 1e-9, std::string(id) + " [CPL-08 verif. independente] host sin(a·h)/h->a, erro=" +
                           std::to_string(error));
}

// [CPL-09] Verificação INDEPENDENTE em aritmética do host: (e^{αh}−1)/h − α = α²h/2 + O(h²);
// em h=5e-9 com α≤3 a truncação é ~2.3e-8 e o arredondamento double da subtração catastrófica
// contribui ~2.2e-8 ⇒ total < 1e-7 (tolerância explícita da missão §7).
void host_exp_principal(const char* id, double alpha) {
  const double h = 5e-9;
  const double error = std::fabs((std::exp(alpha * h) - 1.0) / h - alpha);
  check(error <= tol_numeric, std::string(id) + " [CPL-09 verif. independente] host (e^{a·h}−1)/h→a, erro=" +
                           std::to_string(error));
}

LimitPoint pt_at(const Expression& target, DirectionKind kind = DirectionKind::TwoSided) {
  Direction direction;
  direction.kind = kind;
  return limit_point(X(), target, direction);
}

// Pin de ausência-em-limite (❔/⚠️ sem hipótese, ou ✅ ainda não provado): nada de valor fabricado.
void limit_absent(const std::string& id, const char* note, const Expression& expr,
                  const LimitPoint& point) {
  check(!limit(expr, point).resolved(), id + " [ausência honesta] " + note);
}

void limit_value(const std::string& id, const char* note, const Expression& expr,
                 const LimitPoint& point, const Expression& expected) {
  const LimitResult result = limit(expr, point);
  check(result.status == LimitStatus::Exists && result.value == expected,
        id + " ✅ " + note);
}

}  // namespace

namespace {

// D1/D2/D3: derivação logarítmica, |x| e fronteiras de ramo.
void derivadas_d1_a_d3() {
  const Expression xx = pow(X(), X());
  const Expression forma_d1 = mul({xx, add({log(X()), N(1)})});
  refuses("D1", "⚠️ sem hipótese x>0 a forma canônica x^x*(log x+1) não sai (normalização x·x⁻¹)",
          differentiate(xx, X()), forma_d1);
  notyet("D1-com", "⚠️ sob positive(x) esperava-se prova da forma; falta canonicalizar x·x⁻¹→1",
         differentiate(xx, X(), pos_hyp(X())), forma_d1);

  refuses("D2", "❌ sqrt(x^2)' == 1 é insound; certo é x/|x| — o núcleo recusa",
          differentiate(sqrt(square(X())), X()), N(1));
  notyet("D2-com", "⚠️ sob positive(x) esperava-se x/|x|→1; sqrt(x²)=x ainda não reduz",
         differentiate(sqrt(square(X())), X(), pos_hyp(X())), N(1));

  absent("D3", "⚠️ |x| sem hipótese: ausente (em x=0 não existe; sign(0)=0 seria palpite)",
         differentiate(abs(X()), X()));
  proves("D3-nz", "⚠️ sob nonzero(x) |x|' = sign(x)", differentiate(abs(X()), X(), nz_hyp(X())),
         make_fn(FnKind::Sign, {X()}));
}

// D4/D5/D6: ponto problemático da raiz, oscilação controlada e log(x²).
void derivadas_d4_a_d6() {
  const Expression residuo_d4 =
      substitute(differentiate(pow(X(), rational(1, 2)), X()), X(), N(0));
  check(!equivalent(residuo_d4, N(0)) &&
            extended_kind_of(residuo_d4) != ExtendedKind::PosInfinity &&
            extended_kind_of(residuo_d4) != ExtendedKind::NegInfinity,
        "D4 ❔ sqrt'(0): resíduo (1/2)·0^(-1/2) permanece simbólico; nem 0 nem ±∞ fabricados");

  const Expression alvo_d5 = mul({N(2), X(), sin(one_over(X()))}) - cos(one_over(X()));
  proves("D5-nz", "⚠️ sob nonzero(x) (x²·sin(1/x))' = 2x·sin(1/x) − cos(1/x)",
         differentiate(mul({square(X()), sin(one_over(X()))}), X(), nz_hyp(X())), alvo_d5);
  const LimitResult resto_d5 = limit(cos(one_over(X())), pt_at(N(0)));
  check(resto_d5.status == LimitStatus::Bounded && !resto_d5.resolved(),
        "D5 ❌ f'(0)==lim f'(x) NÃO vale: lim cos(1/x) é Bounded, valor nunca fabricado");

  const Expression duas_sobre_x = mul({N(2), one_over(X())});
  refuses("D6", "❌⚠️ log(x²)'==2/x SEM hipótese x≠0 não é aceito cegamente",
          differentiate(log(square(X())), X()), duas_sobre_x);
  notyet("D6-nz", "⚠️ sob nonzero(x) 2x·(x²)⁻¹ ≟ 2/x ainda não fecha (cancelamento de potências)",
         differentiate(log(square(X())), X(), nz_hyp(X())), duas_sobre_x);
}

// D7/D8/D9/D10: ramos (DEC-04) e casus paramétricos (N1).
void derivadas_d7_a_d10() {
  refuses("D7", "❌ arcsin(sin(x))' == 1 é insound (vale só em −π/2<x<π/2, DEC-04)",
          differentiate(arcsin(sin(X())), X()), N(1));

  const Expression soma_d8 = arctan(X()) + arctan(one_over(X()));
  refuses("D8-id", "❌ arctan(x)+arctan(1/x)==π/2 GLOBAL é falsa (x<0 dá −π/2)", soma_d8, half_pi());
  notyet("D8-id-com", "⚠️ sob positive(x) esperava-se π/2; identidade ainda não provada (DEC-04)",
         soma_d8, half_pi());
  notyet("D8-der", "⚠️ sob nonzero(x) a derivada da soma ≟ 0 não fecha (simplificação racional)",
         differentiate(soma_d8, X(), nz_hyp(X())), N(0));

  // D9 [contrato documentado]: a fórmula a^x·log(a) volta ATÉ SEM hipótese (canal ignorado);
  // matematicamente exige a>0 (casus N1). Só a direção com hipótese vira assert de prova;
  // o retorno incondicional está escalado ao coordenador como observação de overclaim leve.
  proves("D9-pos", "⚠️ sob positive(a) d/dx a^x = a^x·log(a)",
         differentiate(pow(A(), X()), X(), pos_hyp(A())), mul({pow(A(), X()), log(A())}));

  const Expression n = A();
  const Expression forma_d10 = mul({n, pow(X(), n - N(1))});
  refuses("D10", "❌⚠️ x^n'==n·x^(n−1) sem hipótese x>0 (n simbólico, casus N1) não é aceito",
          differentiate(pow(X(), n), X()), forma_d10);
  notyet("D10-pos", "⚠️ sob positive(x) n·x^n·x⁻¹ ≟ n·x^(n−1) não fecha (N1/canonicalização)",
         differentiate(pow(X(), n), X(), pos_hyp(X())), forma_d10);
}

// D11-D13: independência de variável, família D01 e expoente zero (contrato 0^0).
void derivadas_d11_a_d13() {
  check(differentiate(mul({X(), Y()}), X()) == Y(), "D11 ✅ d/dx(x·y) = y (y independente de x)");
  check(differentiate(square(Y()), X()) == N(0), "D11 ✅ d/dx(y²) = 0 (não é derivação implícita)");

  refuses("D12", "❌⚠️ d/dx(x/x)==0 SEM hipótese x≠0 não é aceito (família D01)",
          differentiate(X() / X(), X()), N(0));
  notyet("D12-nz", "⚠️ sob nonzero(x) x⁻¹+x·(−x⁻²) ≟ 0 não fecha (fraqueza de normalização)",
         differentiate(X() / X(), X(), nz_hyp(X())), N(0));

  // D13 [CONTRATO ATUAL — gap 0^0, mesma política do #18 de pegadinhas_20_cas]:
  // equivalent(pow(x,0),1) já é true no repo hoje; logo d/dx x^0 = 0 vem sem guarda Nonzero.
  // Ausência > palpite é a meta; o golden fixa o comportamento OBSERVADO para mudança visível.
  check(differentiate(pow(X(), N(0)), X()) == N(0),
        "D13 ⚠️[CONTRATO ATUAL/gap 0^0#18] d/dx x^0 = 0 sem guarda Nonzero(x); 0^0 fica fora");

}

// D14/D15: Leibniz sem nó de integral (gap formal) e a torre x^(x^x).
void derivadas_d14_d15() {
  // D14 GAP FORMAL: não há nó de integral na AST (NodeType sem Integral — expression.hpp), logo
  // d/dx ∫[0,x²] sin(t²)dt nem sequer é expressível; Leibniz exige esse nó primeiro. Razão
  // matemática: sem representaração de integral definida, a regra do Leibniz não tem onde agir.
  const IntegrationResult d14 =
      integrate_definite(sin(square(T())), IteratedRange{T(), N(0), square(X())});
  check(d14.status == IntegrationStatus::Unevaluated && !d14.resolved(),
        "D14 ❔[GAP FORMAL] ∫[0,x²] sin(t²)dt fica Unevaluated; sem nó Integral não há Leibniz");

  const Expression torre = pow(X(), pow(X(), X()));
  const Expression forma_d15 =
      mul({torre, add({mul({pow(X(), X()), add({log(X()), N(1)}), log(X())}),
                       pow(X(), X() - N(1))})});
  refuses("D15", "❌⚠️ torre x^(x^x) sem hipótese x>0: forma da spec não é aceita cegamente",
          differentiate(torre, X()), forma_d15);
  notyet("D15-pos", "⚠️ sob positive(x) a regra de cadeia sai com x·x⁻¹/x^(x−1) não-canonicalizados",
         differentiate(torre, X(), pos_hyp(X())), forma_d15);
}

// D16-D18: açúcares trig (DEC-06), ramos e produto com |x|.
void derivadas_d16_a_d18() {
  // D16 ✅ esperado mas o açúcar DEC-06=B (1+tan² ≟ sec²) ainda não fecha por equivalent():
  // o núcleo entrega pow(cos(x),-2), matematicamente igual — incompletude formalizada.
  notyet("D16", "✅ tan'≡1+tan² exige açúcar DEC-06; obtido pow(cos(x),-2), equivalence abre fora",
         differentiate(tan(X()), X()), N(1) + square(tan(X())));

  const Expression ramo_d17 = make_pow(pow(X(), N(3)), rational(1, 3));
  refuses("D17", "❌⚠️ ((x³)^(1/3))'==1 SEM hipótese x>0 é insound (ramo principal, DEC-04)",
          differentiate(ramo_d17, X()), N(1));
  notyet("D17-pos", "⚠️ sob positive(x) (1/3)·((x³)^(−2/3))·3x² ≟ 1 não fecha (ramo, DEC-04)",
         differentiate(ramo_d17, X(), pos_hyp(X())), N(1));

  // D18 ✅ INCLUSIVE em x=0 — mas as regras de abs exigem hypothesis hoje, então x·|x| fica
  // ausente mesmo longe do zero: incompletude REAL (a função é C¹ com derivada 2|x|). Escalado
  // na classificação final; pin de ausência mantém o contrato observável verde.
  absent("D18", "✅ esperado 2·|x| válido INCLUSIVE em x=0; obtido ausência (abs exige hipótese)",
         differentiate(X() * abs(X()), X()));
}

// D19/D20: segunda derivada de |x| (gap de distribuições) e o átomo opaco 'i' (DEC-02=A).
void derivadas_d19_d20() {
  // D19 GAP FORMAL: fora do zero, |x|'' = 0 deveria sair sob nonzero(x), mas sign(x) não tem
  // regra de derivação; EM x=0 a verdade é 2δ (distribuição, DiracDelta fora de escopo da AST).
  absent("D19", "⚠️|gap| sob nonzero(x) |x|''≟0: sign sem regra; em 0 seria 2δ (fora de escopo)",
         differentiate(differentiate(abs(X()), X(), nz_hyp(X())), X(), nz_hyp(X())));

  // D20 ✅[GAP-risco DEC-02=A]: 'i' átomo opaco — a identidade formal i·e^(ix) FECHA nos dois
  // tratamentos (symbol e constant), pois a derivação o trata como átomo constante. Se um dia
  // 'i' ganhar semântica complexa, este golden continua válido (é álgebra linear em e^{ix}).
  const Expression alvo_d20_sym = make_fn(FnKind::Exp, {symbol("i") * X()});
  proves("D20", "✅[DEC-02=A] d/dx e^(i·x) = i·e^(i·x) com 'i' átomo opaco",
         differentiate(alvo_d20_sym, X()), alvo_d20_sym * symbol("i"));
  const Expression alvo_d20_const = make_fn(FnKind::Exp, {constant("i") * X()});
  proves("D20-const", "✅[DEC-02=A] idem com constant(\"i\"): mesmo resultado formal",
         differentiate(alvo_d20_const, X()), alvo_d20_const * constant("i"));
}

}  // namespace

namespace {

// L1-L3: laterais honestas, pares/ímpares e oscilação com esmagamento.
void limites_l1_a_l3() {
  const Expression modulo_dir = abs(X()) / X();
  limit_absent("L1", "❌ bilateral NÃO existe: Unknown honesto, nada de 1/−1/0 fabricado",
               modulo_dir, pt_at(N(0)));
  limit_absent("L1+", "✅ esperado 0+→1; obtido Unknown — incompletude formalizada",
               modulo_dir, pt_at(N(0), DirectionKind::FromAbove));
  limit_absent("L1-", "✅ esperado 0−→−1; obtido Unknown — incompletude formalizada",
               modulo_dir, pt_at(N(0), DirectionKind::FromBelow));

  const LimitResult bilat_inv = limit(one_over(X()), pt_at(N(0)));
  check(bilat_inv.status == LimitStatus::DoesNotExist && !bilat_inv.resolved(),
        "L2 ❌ 1/x bilateral: DoesNotExist explícito; ∞ bilateral seria insound");
  limit_value("L2-par", "✅ 1/x² bilateral = +∞ (multiplicidade par)",
              one_over(square(X())), pt_at(N(0)), positive_infinity());
  limit_value("L2-m", "✅ 1/x em 0+ = +∞", one_over(X()),
              pt_at(N(0), DirectionKind::FromAbove), positive_infinity());

  const LimitResult osc = limit(sin(one_over(X())), pt_at(N(0)));
  check(osc.status == LimitStatus::Bounded && !osc.resolved(),
        "L3 ✅ sen(1/x): Bounded ('tem cotas'), valor nunca fabricado");
  limit_absent("L3-smash", "❔ x·sen(1/x): esmagamento não implementado; ausência aceitável",
               X() * sin(one_over(X())), pt_at(N(0)));
}

// L4-L8: armadilhas de infinito (L'Hôpital ingênuo, conjugado, sinal em x<0, BigO).
void limites_l4_a_l8() {
  limit_absent("L4", "✅ esperado 1 (armadilha de L'Hôpital); Unknown — incompletude, nunca 0/errado",
               (X() + sin(X())) / X(), pt_at(positive_infinity()));
  limit_absent("L5", "✅ esperado 1/2 via conjugado; o ingênuo daria 0 — core evita com ausência",
               sqrt(square(X()) + X()) - X(), pt_at(positive_infinity()));
  limit_absent("L6", "✅ esperado −1 (√(x²)=|x|=−x em x<0); o ingênuo daria 1 — core evita",
               sqrt(square(X()) + N(1)) / X(), pt_at(negative_infinity()));
  limit_value("L7", "✅ [GLD-01] fechado: (tan x − sen x)/x³@0 = 1/2 (sympy); líder x³·(1/3+1/6)",
               (tan(X()) - sin(X())) / pow(X(), N(3)), pt_at(N(0)), rational(1, 2));
  limit_absent("L8", "✅ esperado +∞ (contraste (1+1/x)^x→e); Unknown — incompletude",
               pow(N(1) + one_over(X()), square(X())), pt_at(positive_infinity()));
}

// L9-L11: x^x corrigido (goldens antes/depois), ∞^0 e constante disfarçada.
void limites_l9_a_l11() {
  // L9 VIOLAÇÃO DE SONORITY CORRIGIDA (decisão do coordenador, goldens ANTES/DEPOIS):
  // ANTES: limit(x^x, x→0) → Exists value=0 BILATERAL e também em FromAbove — palpite fabricado
  // em 0^0 (bug em src/calculus/limit_detail.cpp::eval_pow, expoente não racional herdeva a base).
  // DEPOIS: ausência estruturada nas duas direções. 0+→1 é o valor real mas exigiria motor
  // exp-log (x·log x→0); fora do orçamento deste lote ⇒ gap N1 declarado, jamais 0.
  const Expression torre_l9 = pow(X(), X());
  limit_absent("L9", "❌ corrigido: bilateral de x^x não existe; antes publicava Exists 0 (insound)",
               torre_l9, pt_at(N(0)));

  limit_absent("L9+", "⚠️[gap exp-log N1] 0+→1 é o valor real; ausente hoje, NUNCA 0 como antes",
               torre_l9, pt_at(N(0), DirectionKind::FromAbove));

  limit_absent("L10", "✅ esperado 1 ((1/x)^x, ∞^0 via log=−x·log x→0); Unknown — incompletude",
               pow(one_over(X()), X()), pt_at(N(0), DirectionKind::FromAbove));
  limit_absent("L11", "✅ esperado e (x^(1/log x) ≡ e); nem o limite nem equivalent(a,e) fecham",
               pow(X(), one_over(log(X()))), pt_at(positive_infinity()));
}

// L12-L14: ∞−∞ de ordem 1 e os contrastes com D01/D04 (o limite responde sem fold).
void limites_l12_a_l14() {
  // L12 ✅ RESOLVIDO [CPL-10 · SUB-LOTE DERIVADO — não estava no enunciado original do item].
  // R3a: o 0 publicado é PROVA estrutural, não coincidência nem "zero mudo" da família D04:
  // a cadeia é M(t)=0 automático (D1=sen x e D2=x zeram em 0), guard M'(0)=s1·a2+s2·a1 =
  // 1·1+(−1)·1 = 0 EXATO em Q cancela o termo dominante 1/h; o primeiro coeficiente NÃO
  // cancelado é (s1·c2+s2·c1)/2 = (1·0+(−1)·0)/2 = 0 (sen''(0)=0 e x''=0), logo o cociente
  // dos líderes vale 0 legitimamente: E = O(h³)/O(h²) = O(h) → 0. Quem confere: sen x = x −
  // x³/6 + O(x⁵) ⇒ (x−sen x)/(x·sen x) = (x³/6)/(x²) = x/6 → 0 — caminho formal distinto
  // pinado no cenário CPL-10 (coeficiente −1/6 via série) + dupla verificação host em dois
  // passos de h mostrando a QUEDA linear para 0 (não platô artificial).
  limit_value("L12", "[CPL-10/sub-lote] ✅ 0 PROVADO (∞−∞ cancelamento ordem 1: 1/sen x − 1/x); "
                     "M'(0)=0 e M''(0)=0 ⇒ cociente dos líderes = 0",
              one_over(sin(X())) - one_over(X()), pt_at(N(0)), N(0));

  // L13 CONTRASTE com D01/D12: equivalent(x/x,1)=false, mas o LIMITE existe e é 1 — a ausência
  // de simplificação NÃO pode derrubar o limite. Este é um ✅ integralmente fechado hoje.
  const Expression quociente = X() / X();
  refuses("L13-eq", "contraste: x/x NÃO é simplificável estruturalmente (família D01)",
          quociente, N(1));
  limit_value("L13", "✅ lim[x→0] x/x = 1 apesar de equivalent(x/x,1)=false",
              quociente, pt_at(N(0)), N(1));

  // L14 CONTRASTE com D04/D12: 0·(1/x) não dobra (fica mul(0,x⁻¹)) e mesmo assim o limite
  // resolve 0 corretamente — o motor de limites não exige a dobra para responder.
  limit_value("L14", "✅ lim[x→0] 0·(1/x) = 0 mesmo sem fold de 0·(1/x)",
              mul({N(0), one_over(X())}), pt_at(N(0)), N(0));
}

// L15-L16: arctan lateral e paramétricos assintóticos (esmagamento pendente).
void limites_l15_l16() {
  const Expression arco_inv = arctan(one_over(X()));
  limit_absent("L15", "❌ bilateral de arctan(1/x) não existe; π/2 bilateral seria insound (DEC-04)",
               arco_inv, pt_at(N(0)));
  limit_absent("L15+", "✅ esperado π/2 em 0+; Unknown — incompletude formalizada",
               arco_inv, pt_at(N(0), DirectionKind::FromAbove));
  limit_absent("L15-", "✅ esperado −π/2 em 0−; Unknown — incompletude formalizada",
               arco_inv, pt_at(N(0), DirectionKind::FromBelow));

  // [CPL-08] Esmagamento por fator principal RESOLVEU a classe sen(coef·x)/x (regra estrutural,
  // sem lookup de forma famosa): o paramétrico publica o coeficiente como forma (a=0 dá 0,
  // coerente com a fórmula) e o concreto prova o valor; dupla verificação numérica abaixo.
  limit_value("L16", "[CPL-08] ✅ lim[x→0] sen(a·x)/x = a — regra genérica por fator principal",
              sin(A() * X()) / X(), pt_at(N(0)), A());
  limit_value("L16-c", "[CPL-08] ✅ concreto a=2: lim[x→0] sen(2x)/x = 2",
              sin(N(2) * X()) / X(), pt_at(N(0)), N(2));
  host_squeeze("L16-c-num", 2.0);
  limit_absent("L16-log", "⚠️(a>0) (a^x−1)/x → log(a); com positive(a) ainda Unknown (N1)",
               (pow(A(), X()) - N(1)) / X(), pt_at(N(0)));

}

// L17-L18: casus N1 — paramétrico ausente (honesto), concretos provados; L18p corrigido.
void limites_l17_l18() {
  limit_absent("L17", "⚠️ N1: a^x em +∞ sem hipótese sobre 'a' — ausência CORRETA (casos depois)",
               pow(A(), X()), pt_at(positive_infinity()));
  limit_absent("L17-c2", "✅ caso concreto a=2 (>1) esperado +∞; Unknown — incompletude N1",
               pow(N(2), X()), pt_at(positive_infinity()));

  // L18 paramétrica VIOLAÇÃO CORRIGIDA (mesma classe do L9): ANTES x^a em 0+ sem hipótese
  // publicava Exists 0 (palpite num casus partido); DEPOIS Unknown, unificado com L17. Os 3
  // casos concretos seguem provados abaixo e NÃO podem regredir.
  limit_absent("L18p", "⚠️ N1 corrigido: x^a em 0+ sem hypothesis sobre 'a' é casus partido; ausente",
               pow(X(), A()), pt_at(N(0), DirectionKind::FromAbove));
  limit_value("L18-a2", "✅ a=2>0: x² em 0+ = 0", pow(X(), N(2)),
              pt_at(N(0), DirectionKind::FromAbove), N(0));
  limit_value("L18-a0", "✅ a=0: x^0 em 0+ = 1", pow(X(), N(0)),
              pt_at(N(0), DirectionKind::FromAbove), N(1));
  limit_value("L18-an1", "✅ a=−1<0: x⁻¹ em 0+ = +∞", pow(X(), number(-1)),
              pt_at(N(0), DirectionKind::FromAbove), positive_infinity());
}

// L19/L20: função plana e fronteira multivariada (gaps formais declarados).
void limites_l19_a_l20() {
  const Expression exponencial_plana = make_fn(FnKind::Exp, {pow(X(), number(-2))});
  limit_absent("L19", "❔ e^(−1/x²)/x^100 em 0 → 0 real mas difícil; ausência aceitável, false não",
               exponencial_plana / pow(X(), N(100)), pt_at(N(0)));
  refuses("L19-z", "❌ e^(−1/x²)==0 SERIA insound (função plana ≠ nula)", exponencial_plana, N(0));

  // L20 GAP FORMAL: o limite CONJUNTO em (0,0) não existe (por y=x dá 1/2), logo resolver 0 ali
  // seria insound; limit_multivariate declara NotSupported honesto. Os iterados (esperado 0 ✅)
  // ainda não resolvem — incompletude pinada como ausência.
  const Expression produto_quociente = X() * Y() / (square(X()) + square(Y()));
  const LimitResult multi = limit_multivariate(
      produto_quociente, {limit_point(X(), N(0)), limit_point(Y(), N(0))});
  check(!multi.resolved() && is_failure(multi.failure),
        "L20 ❌[GAP FORMAL] limite conjunto: NotSupported — nunca resolveria 0 (insound via y=x)");
  limit_absent("L20-it", "✅ iterado x→0 esperado 0; Unknown — incompletude formalizada",
               produto_quociente, pt_at(N(0)));
}

}  // namespace

// --- Example 3.1.4 (texto didático do usuário): seis limites pinados no comportamento ATUAL --
// Vereditos derivados À MÃO pelo orquestrador da missão e confirmados empiricamente pela API
// pública (.szwork/probe_ex314.cpp linkado contra build-f3/libsymmath.a; saída em relatorio).
// Nada aqui é lookup de src: casos novos NÃO alteram código do motor — fixam apenas o hoje.
namespace {

// Pin mais forte que limit_absent: status Unknown EXATO + failure None medido no probe.
void limit_unknown(const std::string& id, const char* note, const Expression& expr,
                   const LimitPoint& point) {
  const LimitResult result = limit(expr, point);
  check(result.status == LimitStatus::Unknown && !result.resolved() &&
            result.failure == FailureKind::None,
        id + " [ausência honesta] " + note);
}

// EX314-a ✅ FECHADO (caso 0/0 clássico): num e den compartilham raiz −5/3.
// À mão: num=3(x−4)(x+5/3), den=7(x−1)(3x+5) → cancelado (x−4)/(7(x−1));
// em −5/3: (−17/3)/(7·(−8/3)) = 17/56 EXATO em ℚ. O limite responde SEM exigir o
// cancelamento estrutural D01/D04 (mesma lição do contraste L13/L14 deste arquivo).
void ex314_a_racional() {
  const Expression numerador = number(3) * pow(X(), N(2)) - number(7) * X() - number(20);
  const Expression denominador = number(21) * pow(X(), N(2)) + number(14) * X() - number(35);
  limit_value("EX314-a", "✅ Example 3.1.4: lim[x→−5/3](3x²−7x−20)/(21x²+14x−35)=17/56 exato",
              numerador / denominador, pt_at(rational(-5, 3)), rational(17, 56));
}

// EX314-b ✅ RESOLVIDO pelo motor [CPL-08]: esmagamento estrutural por fator principal
// sen(u)/u -> 1 (|sin u| <= |u|). Antes: Unknown honesto pinado na onda Ex3.1.4 (fd86277).
void ex314_b_esmagamento() {
  limit_value("EX314-b", "[CPL-08] ✅ Example 3.1.4: lim[x→0] sin x/x = 1 — resolvido (fator principal)",
              sin(X()) / X(), pt_at(N(0)), N(1));
  host_squeeze("EX314-b-num", 1.0);
}

// EX314-c/e ❔ duas classes de gap FORMAL remanescentes (medidas Unknown, failure=None — razão
// matemática explícita nas notas dos pins e no relatório CPL-09):
//   c) forma 1^∞ com expoente simbólico — esperado e^z; REQUER análise do log-principal composto
//      na fronteira infinita (substância t=1/x + série de log); o motor não tem machinery
//      assintótico para essa fronteira ⇒ ausência honesta (não se publica e^0=1 disfarçado);
//   e) dominância exponencial — esperado 0 para e^{−2x}·√x; é argumento de ORDEM comparativo de
//      crescimento (e^{−ax} domina x^p só sob decisão sobre o sinal de a), não cociente de fator
//      principal ⇒ fora da classe estrutural disponível.
// EX314-d ✅ RESOLVIDO pelo motor [CPL-09]: fator principal de Taylor de exp —
// (s·e^{cu·x}+S)/(dv·x) com s+S==0 publica s·cu/dv (e^u = 1+u+O(u²); quociente diferencial de
// exp em 0). ANTES: Unknown honesto pinado na onda Ex3.1.4 (fd86277).
void ex314_cde_familia_exp() {
  const Expression z = symbol("z");
  limit_unknown("EX314-c", "Example 3.1.4: lim[x→∞](1+z/x)^x = e^z esperado — GAP formal 1^∞ "
                           "(log-principal na fronteira ∞ sem machinery assintótico)",
                pow(number(1) + z / X(), X()), pt_at(positive_infinity()));
  // [CPL-09] d resolvido: concreto 3, paramétrico A(), coerência degenerada a=0 → 0 (R3:
  // o fator principal cu vale 0 — exatamente o que a fórmula geral dá, sem caso especial).
  limit_value("EX314-d", "[CPL-09] ✅ Example 3.1.4: lim[x→0](e^{3x}−1)/x = 3 — resolvido "
                         "(fator principal de Exp)",
              (exp(number(3) * X()) - N(1)) / X(), pt_at(N(0)), N(3));
  limit_value("EX314-d-param", "[CPL-09] ✅ paramétrico: lim[x→0](e^{a·x}−1)/x = a",
              (exp(A() * X()) - N(1)) / X(), pt_at(N(0)), A());
  limit_value("EX314-d-a0", "[CPL-09] ✅ coerência a=0: (e^{0·x}−1)/x → 0 pelo MESMO fator "
                            "principal (cu=0) — degeneração documentada, não caso especial",
              (exp(number(0) * X()) - N(1)) / X(), pt_at(N(0)), N(0));
  host_exp_principal("EX314-d-num", 3.0);
  limit_unknown("EX314-e", "Example 3.1.4: lim[x→∞]e^{−2x}√x = 0 esperado — GAP formal "
                           "dominância exp×pot (argumento de ORDEM, fora da classe)",
                exp(number(-2) * X()) * sqrt(X()), pt_at(positive_infinity()));
}

// EX314-f ✅ RESOLVIDO [CPL-10]: ∞−∞ ordem-2 via coeficientes assintóticos diferenciais.
// À mão: log(1+h) = h − h²/2 + O(h³) ⇒ 1/log(1+h) = 1/h + 1/2 + O(h); subtraindo 1/h resta 1/2.
// A regra publica o cociente dos líderes de Taylor ((s1·c2+s2·c1)/(2·a1·a2)) usando as PRÓPRIAS
// derivadas do motor — sem lookup de forma famosa (anti-SOLV-003). Guard M'(t)=0 EXATO cancela
// o dominante antes de publicar. Verificação independente no host (log1p) abaixo, no cenário CPL-10.
void ex314_f_ordem_dois() {
  const Expression difanca = one_over(log(X())) - one_over(X() - N(1));
  limit_value("EX314-f", "[CPL-10] ✅ Example 3.1.4: lim[x→1+]1/ln x − 1/(x−1) = 1/2 — resolvido "
                         "(expansão assintótica ordem-2 por derivadas do motor)",
              difanca, pt_at(N(1), DirectionKind::FromAbove), rational(1, 2));
}

// [CPL-09] Adversariais da regra de fator principal de Exp — cada um PERMANECE Ausente COM
// RAZÃO nomeada (R1 da campanha: a regra não overclaim em forma fora da dobra):
//   A (x·sin(1/x))/x@0: sem átomo Exp no numerador E função não-analítica no alvo (oscilação
//     CONV-40/D5) — recusa dupla; real é 1 mas a classe estrutural não o cobre;
//   B e^x/x@0: numerador NÃO zera em 0 (balance s+S = 1 ≠ 0) — guarda do caminho inverso;
//   C (e^{3x}−1+x²)/x@0: resíduo vivo-da-var fora do guard de ordem (mesmo grau que u exigiria
//     análise assintótica); real é 3 mas publicar exigiria provar negligibilidade — ausência.
// [GLD-01] Repin da incompletude: a técnica geral série+termo-líder (leading_quotient_limit)
// fecha esta lacuna com valor EXATO — esperado calculado por OUTRO meio (sympy.limit, referência
// numérica desta frente): (e^{3x}−1+x²)/x@0 = 3. O guard de ordem do CPL-09 continuou honesto
// para sua própria classe; a rota geral cobre o resíduo vivo-da-var via derivação formal.
void cpl09_adversariais() {
  limit_unknown("CPL09-A",
                "(x·sen(1/x))/x@0: sem átomo Exp + não-analítica (oscilação D5) — recusa dupla",
                X() * sin(one_over(X())) / X(), pt_at(N(0)));
  limit_unknown("CPL09-B", "e^x/x@0: numerador não zera (s+S=1≠0) — guarda do caminho inverso",
                exp(X()) / X(), pt_at(N(0)));
  limit_value("CPL09-C",
              "✅ [GLD-01] fechado: (e^{3x}−1+x²)/x@0 = 3 (sympy); cociente dos líderes de Taylor",
              (exp(number(3) * X()) - N(1) + pow(X(), N(2))) / X(), pt_at(N(0)), number(3));
}

// [CPL-08] Adversariais que PERMANECEM ausentes COM RAZÃO declarada (fora-da-dobra explícito
// ≠ gap escondido — cada linha nomeia a razão matemática da recusa da regra):
//   D sin(x)/x²: expoente líquido −1 ≠ 0 ⇒ recusa (laterais ±∞ divergem de fato);
//   E sen(x)/x@+∞: real vale 0 (limitado×decrescente), mas rota de infinito está fora da classe;
//   M cos(a·x)/x@0: cos tem fator principal cos(0)=1≠0 ⇒ polo simples, DIVERGE — ausência certa;
//   N sin(a·x)/y@0: variável distinta no denominador (gate DEC-11=A) ⇒ líquido ≠ 0, ausente;
//   I sin(x)/x@x→2: guarda de zero estrutural bloqueia — lá o real é sen(2)/2; 1 seria insound;
//   K sen²(x)/x²: FECHADO por [GLD-01] (potência-de-trig via termo-líder: n=m=2 ⇒ 1);
//   L sen(x²)/x@0: FECHADO por [GLD-01] (fator principal quadrático: n=2>m=1 ⇒ 0).
void cpl08_adversariais() {
  limit_absent("CPL08-D", "❌ sen(x)/x²@0: expoente líquido ≠ 0 ⇒ recusa (diverge de fato)",
               sin(X()) / pow(X(), N(2)), pt_at(N(0)));
  limit_absent("CPL08-E", "❔ sen(x)/x@+∞: real 0; rota ∞ fora da classe CPL-08 (irmã L4)",
               sin(X()) / X(), pt_at(positive_infinity()));
  limit_absent("CPL08-M", "❌ cos(a·x)/x@0: cos(0)=1 ⇒ polo simples, diverge; ausência é CERTA",
               cos(A() * X()) / X(), pt_at(N(0)));
  limit_absent("CPL08-N", "❌ sen(a·x)/y@0: recusa pelo CHECK DE EXPOENTE LÍQUIDO (resíduo y⁻¹ não contém x ⇒ power_resíduo=0, líquido=+1≠0); gate de variável livre é a segunda linha de defesa sound",
               sin(A() * X()) / Y(), pt_at(N(0)));
  limit_absent("CPL08-I", "❌ sen(x)/x@x→2: zero estrutural falha; 1 aqui seria INSOUND (real sen(2)/2)",
               sin(X()) / X(), pt_at(N(2)));
  limit_value("CPL08-K", "✅ [GLD-01] sen²(x)/x²@0 = 1 (sympy): termos líderes 1·x²/1·x²",
               pow(sin(X()), N(2)) / pow(X(), N(2)), pt_at(N(0)), number(1));
  limit_value("CPL08-L", "✅ [GLD-01] sen(x²)/x@0 = 0 (sympy): n=2 > m=1 ⇒ numerador anula o pólo",
               sin(pow(X(), N(2))) / X(), pt_at(N(0)), number(0));
  // Caso-limite documentado (mesma CLASSE estrutural do L16 paramétrico): o argumento leva
  // parâmetro z além da variável; a regra publica z, e esse é o limite REAL para toda
  // interpretação fixa de z (z=0 dá 0, coerente) — NÃO é palpite; sinalizado ao revisor.
  limit_value("CPL08-O", "✅ sen(x·z)/x@0 = z: parâmetro dentro do argumento (real p/ todo z fixo)",
              sin(X() * Y()) / X(), pt_at(N(0)), Y());
  // Golden D2(iii) arbitrado pelo orquestrador: coeficiente simbólico LIVRE no faturamento.
  // Discussion D2: o PRODUTO dos coeficientes É a avaliação — para toda interpretação fixa de
  // y o limite existe e vale 2y sem hipótese lateral; a substituição y=0 dá number(0),
  // demonstrando coerência com a fórmula (não é afirmado, é estrutural).
  limit_value("CPL08-D2iii", "✅ sen(2xy)/x@0 = 2y: coeficiente simbólico livre (discussão D2; y=0 → 0)",
              sin(number(2) * X() * Y()) / X(), pt_at(N(0)), mul({N(2), Y()}));
}

void ex314_todos() {
  ex314_a_racional();
  ex314_b_esmagamento();
  ex314_cde_familia_exp();
  cpl09_adversariais();
  ex314_f_ordem_dois();
  cpl08_adversariais();
}

// [GLD-01] Cobertura dedicada da técnica GERAL série+termo-líder (leading_quotient_limit em
// src/calculus/limit_detail.cpp): cociente dos líderes de Taylor N=a·hⁿ / D=b·hᵐ ⇒ a/b (n=m)
// ou 0 (n>m); divergente (n<m) permanece AUSÊNCIA honesta. Esperados calculados por OUTRO
// meio — séries de Taylor à mão + sympy.limit como referência externa desta frente
// (numeric-evidence; cada nota cita o valor verificado). Estas famílias ficavam em ausência
// antes da rota geral (tabela de variantes ANTES→DEPOIS no relatório da missão).
void gld01_familia_sen() {
  limit_value("GLD-A02", "✅ sen(3x)/(2x)@0 = 3/2 (sympy): base do denominador com coeficiente",
              sin(N(3) * X()) / (N(2) * X()), pt_at(N(0)), rational(3, 2));
  limit_value("GLD-A06", "✅ sen(x)/(−3x)@0 = −1/3 (sympy): assimetria CPL-08↔CPL-09 simetrizada",
              sin(X()) / (N(-3) * X()), pt_at(N(0)), rational(-1, 3));
  limit_value("GLD-A07", "✅ sen(x²)/x@0 = 0 (sympy): argumento não-linear, n=2 > m=1",
              sin(square(X())) / X(), pt_at(N(0)), N(0));
  limit_value("GLD-A08", "✅ sen(3x−6)/(x−2)@2 = 3 (sympy): alvo deslocado, h = x−2",
              sin(N(3) * X() - N(6)) / (X() - N(2)), LimitPoint{X(), N(2), {}}, N(3));
  limit_value("GLD-A10", "✅ (sen x − x)/x³@0 = −1/6 (Taylor: sen = x − x³/6 + …), n=m=3",
              (sin(X()) - X()) / pow(X(), N(3)), pt_at(N(0)), rational(-1, 6));
  limit_unknown("GLD-A09", "❌ sen(x)/x²@0: n=1 < m=2 DIVERGE (±∞ laterais) — ausência honesta",
                sin(X()) / pow(X(), N(2)), pt_at(N(0)));
}

void gld01_familia_exp_trig_hiperb() {
  limit_value("GLD-B05", "✅ (cos x − 1)/x²@0 = −1/2 (sympy): cos = 1 − x²/2 + …", 
              (cos(X()) - N(1)) / pow(X(), N(2)), pt_at(N(0)), rational(-1, 2));
  limit_value("GLD-B06", "✅ (e^x − 1 − x)/x²@0 = 1/2 (sympy): resíduo do mesmo grau coberto",
              (exp(X()) - N(1) - X()) / pow(X(), N(2)), pt_at(N(0)), rational(1, 2));
  limit_value("GLD-B07", "✅ log(1+x)/x@0 = 1 (sympy): quociente diferencial de log em 1",
              make_fn(FnKind::Log, {N(1) + X()}) / X(), pt_at(N(0)), N(1));
  limit_value("GLD-B09", "✅ sinh(x)/x@0 = 1 (sympy): família hiperbólica via oráculo de derivação",
              make_fn(FnKind::Sinh, {X()}) / X(), pt_at(N(0)), N(1));
  limit_value("GLD-B10", "✅ tanh(x)/x@0 = 1 (sympy)",
              make_fn(FnKind::Tanh, {X()}) / X(), pt_at(N(0)), N(1));
  limit_value("GLD-B11", "✅ (cosh x − 1)/x²@0 = 1/2 (sympy)",
              (make_fn(FnKind::Cosh, {X()}) - N(1)) / pow(X(), N(2)), pt_at(N(0)), rational(1, 2));
  limit_value("GLD-B12", "✅ tan(x)/x@0 = 1 (sympy): sec²(0) = 1",
              make_fn(FnKind::Tan, {X()}) / X(), pt_at(N(0)), N(1));
  limit_value("GLD-B13", "✅ (tan x − x)/x³@0 = 1/3 (sympy): tan = x + x³/3 + …", 
              (make_fn(FnKind::Tan, {X()}) - X()) / pow(X(), N(3)), pt_at(N(0)), rational(1, 3));
  limit_value("GLD-B14", "✅ (e^x − 1 − x − x²/2)/x³@0 = 1/6 (sympy): e^x = 1+x+x²/2+x³/6+…", 
              (exp(X()) - N(1) - X() - (N(1) / N(2)) * pow(X(), N(2))) / pow(X(), N(3)),
              pt_at(N(0)), rational(1, 6));
  limit_unknown("GLD-C01", "❌ (e^x − 1)/x²@0: n=1 < m=2 DIVERGE — ausência honesta (não ±∞)",
                (exp(X()) - N(1)) / pow(X(), N(2)), pt_at(N(0)));
}

// Independência de direção registrada na regra GLD-01: paridade de hⁿ/hᵐ só afeta sinal/módulo,
// o cociente dos líderes vale igualmente para TwoSided e laterais.
void gld01_independencia_direcao() {
  const Expression alvo = (cos(X()) - N(1)) / pow(X(), N(2));
  limit_value("GLD-D01-acima", "✅ (cos x−1)/x²@0+ = −1/2 (lateral, mesma paridade)",
              alvo, pt_at(N(0), DirectionKind::FromAbove), rational(-1, 2));
  limit_value("GLD-D01-abaixo", "✅ (cos x−1)/x²@0− = −1/2 (lateral, mesma paridade)",
              alvo, pt_at(N(0), DirectionKind::FromBelow), rational(-1, 2));
  limit_value("GLD-D02-acima", "✅ sen(x)/x@0+ = 1 (lateral)",
              sin(X()) / X(), pt_at(N(0), DirectionKind::FromAbove), N(1));
}

}  // namespace

// GAPS FORMALIZADOS (não assertados como verdade): vereditos esperados pela spec que o núcleo
// hoje não alcança. Cada linha traz EXPECTADO/OBTIDO e a técnica-causda-raiz. Nada aqui vira
// assert TRUE falso nem FALSE disfarçado de contrato.
//   D1-com/D10/D12-nz/D15  esperado prova sob hipótese; obtido equivalência aberta por
//       normalização de potências (x·x⁻¹→1 e x^n·x⁻¹→x^(n−1) ausentes no canonicalizer).
//   D2-com/D8/D17          exigem ramos (DEC-04) e redução sqrt(x²)→x / arctan+arctan(1/x)→π/2.
//   D6-nz                  exige cancelamento 2x·(x²)⁻¹ → 2/x em equivalent().
//   D16                    exige o açúcar DEC-06=B: 1+tan² ≟ cos⁻².
//   D18                    exige regra de abs SEM hipótese (x·|x| é C¹ em todo R, derivada 2|x|).
//   D19/D14                GAP FORMAL: sem DiracDelta e sem nó Integral na AST (NodeType).
//   L1±/L3/L4-L8/L10-L12/L15±/L17-c  exigem motor de limites assintótico (esmagamento,
//       conjugado, fold_sum/BigO N3 INT-04, expansão de potências irregulares). Todos devolvem
//       Unknown/Bounded HONESTOS — nenhuma resposta errada emitida nessa frente.
//   SONORITY CORRIGIDA NESTE LOTE (antes/depois assertados): L9 (x^x→Exists 0 fabricado,
//   bilateral e 0+) e L18-paramétrica (x^a→Exists 0 sem hypothesis) — ambas em
//   src/calculus/limit_detail.cpp::eval_pow; depois: ausência estruturada nos dois casos.
//   PENDENTE DE DECISÃO (não bloqueante, leva-se ao usuário com GAP-01): differentiate(pow(a,x),x)
//   devolve a fórmula sem hypothesis (exige a>0, casus N1); golden fixado só na direção positive(a).
//   Example 3.1.4 (docs/reference/pegadinhas_limites_314.md): b RESOLVIDO por [CPL-08]
//   (esmagamento estrutural sen(coef·x)/x -> coef); c/d/e seguem Unknown honestos
//   (classes 1^∞, derivada exp, dominância exp×potência); f segue ∞−∞ ordem 2; a fecha 17/56.
void documented_gaps() {
  group("gaps_formais_conv_40a_d14_d19_l20_conjunto_exp_log_l9_l10_l12_documentados");
  // Sem verificações de propósito: ver comentario acima. Um check(TRUE) aqui seria cobertura fingida.
}

// --- [CPL-10] ∞−∞ ordem-2: paridade lateral (R2), verificação dupla (R3b) e ausências -------
// Leitura canônica do coeficiente racional de x^exponent numa série (mesmo esquema do módulo
// calculus-integral-series; camada compartilhada, sem segunda verdade sobre a forma).
std::optional<Rational> cpl10_coeff(const Expression& poly, long long exponent) {
  CanonBudget budget{4096};
  const auto normalized = canon_polynomial(poly, Assumptions{}, budget);
  const auto key = canon_atom_key(X(), budget);
  if (!normalized || !key) return std::nullopt;
  MonoKey target;
  if (exponent != 0) target.emplace_back(*key, static_cast<int>(exponent));
  const auto found = normalized->find(target);
  if (found == normalized->end()) return std::nullopt;
  return std::optional<Rational>{found->second};
}

// Verificação INDEPENDENTE no host com tolerâncias explícitas (§7 da missão):
//  (i) EX314-f converge para 1/2 em DOIS passos de h (log1p evita a perda catastrófica do
//      log(1+h) em double); truncação ~h/12 ⇒ erro total ≤ h/8 para h ≤ 1e-5;
//  (ii) L12 mostra a QUEDA linear para 0 (erro ~h/6): e(h2)·100 < e(h1) descarta platô
//      artificial — o 0 publicado é limite, não coincidência numérica.
void cpl10_host_checks() {
  for (const double h : {1e-3, 1e-5}) {
    const double error = std::fabs(1.0 / std::log1p(h) - 1.0 / h - 0.5);
    check(error <= h / 8.0, std::string("CPL10-host-f[h=") + std::to_string(h) + "] host →1/2, erro=" +
                                std::to_string(error));
  }
  const double e1 = std::fabs(1.0 / std::sin(1e-2) - 1.0 / 1e-2);
  const double e2 = std::fabs(1.0 / std::sin(1e-4) - 1.0 / 1e-4);
  check(e1 <= 1e-2 && e2 <= 1e-4 && 100.0 * e2 < e1,
        "CPL10-host-L12 queda linear para 0 (e~h/6): e(1e-2)=" + std::to_string(e1) +
            " e(1e-4)=" + std::to_string(e2));
}

// Goldens de paridade (R2): o valor depende só de dados PARES h²/h² (Taylor simétrico em t),
// logo a mesma forma vale nas duas laterais — exercitado explicitamente aqui.
void cpl10_paridade() {
  const Expression difanca = one_over(log(X())) - one_over(X() - N(1));
  limit_value("CPL10-side-below", "[CPL-10/R2] ✅ mesmíssima forma em x→1−: paridade h²/h² torna "
                                  "o cociente dos líderes independente da lateral",
              difanca, pt_at(N(1), DirectionKind::FromBelow), rational(1, 2));
  limit_value("CPL10-l12-bilateral", "[CPL-10/sub-lote] ✅ 1/sen x − 1/x → 0 BILATERAL (sen tem "
                                     "zero simples em 0 nos dois lados)",
              one_over(sin(X())) - one_over(X()), pt_at(N(0)), N(0));
  // Caminho FORMAL DISTINTO para o 0 do L12 (R3b-ii): o motor de séries prova INDEPENDENTEMENTE
  // sen x − x = −x³/6 + O(x⁵); então (x−sen x)/(x·sen x) = (x³/6+O(x⁵))/(x²+O(x⁴)) = x/6 → 0.
  const SeriesData serie = taylor(sin(X()) - X(), X(), 5);
  const auto coeff = cpl10_coeff(serie.expression, 3);
  check(coeff && *coeff == Rational(-1, 6),
        "[CPL-10/R3b-ii] série prova sen x − x = −x³/6 + O(x⁵) ⇒ caminho formal distinto → 0");
  cpl10_host_checks();
  // Checagem NEGATIVA (R3b): D04 intocado — publicar 0 num limite com recíprocos NÃO enfraquece
  // equivalent(0·(1/x), 0): o contrato de domínio do core permanece exatamente como estava.
  refuses("CPL10-D04-intacto", "checagem negativa: 0·(1/x) ≢ 0 segue NÃO provado publicamente",
          mul({N(0), one_over(X())}), N(0));
}

// Pins adversariais das SEIS condições de ausência da regra CPL-10 (R3): cada guarda dispara
// honestamente e o motivo matemático fica nomeado no comentário e na nota do assert.
void cpl10_adversariais() {
  // C1 denominador NÃO zera no alvo: log(0) é indefinido e x−1 → −1 ≠ 0 em t=0.
  limit_unknown("CPL10-C1", "denominadores não zeram no alvo (log 0 indefinido; x−1 → −1)",
                one_over(log(X())) - one_over(X() - N(1)), pt_at(N(0)));
  // C2 potência recíproca ≠ −1 (zero de ordem ≠ 1): real de 1/sen²x − 1/x²@0 é 2/3 (clássico) —
  // INCOMPLETUDE FORMALIZADA ACEITÁVEL: o limite EXISTE, a dobra ordem-2/recíproco-simples não
  // cobre; ausência honesta, jamais "não existe".
  limit_unknown("CPL10-C2", "Pow(recíproco)≠−1 fora da classe; real 2/3 existe — incompletude aceita",
                make_pow(make_fn(FnKind::Sin, {X()}), number(-2)) - make_pow(X(), number(-2)),
                pt_at(N(0)));
  // C3 dominante NÃO cancelado: M'(1) = 2·1 + (−1)·1 = 1 ≠ 0 ⇒ comportamento C/h (real +∞
  // divergente em 1+) — o motor CALA em vez de fabricar valor ou divergência aqui.
  limit_unknown("CPL10-C3", "M'(t)≠0: dominante não cancelado (real +∞) — silêncio honesto",
                number(2) * one_over(log(X())) - one_over(X() - N(1)),
                pt_at(N(1), DirectionKind::FromAbove));
  // C4 resíduo não-racional por termo (ordem-3): real de sen x/x³ − 1/x²@0 é −1/6 (medido no
  // host) — INCOMPLETUDE FORMALIZADA ACEITÁVEL, nunca "não existe".
  limit_unknown("CPL10-C4", "resíduo sen x não-racional: real −1/6 existe — dobra ordem-2 não cobre",
                make_mul({make_fn(FnKind::Sin, {X()}), one_over(pow(X(), N(3)))}) -
                    one_over(pow(X(), N(2))),
                pt_at(N(0)));
  // C5 mais que dois termos: três parcelas fogem da classe documentada (geralização futura).
  limit_unknown("CPL10-C5", "três termos: fora da classe binária documentada",
                one_over(log(X())) - one_over(X() - N(1)) + one_over(X()),
                pt_at(N(1), DirectionKind::FromAbove));
  // C6 avaliação inexata no alvo: x−√2 não avalia exatamente em Q (e não zera em t=1).
  limit_unknown("CPL10-C6", "denominador x−√2 sem avaliação exata em Q no alvo",
                one_over(log(X())) - one_over(X() - sqrt(number(2))),
                pt_at(N(1), DirectionKind::FromAbove));
}

void cpl10_ordem_dois_suite() {
  ex314_f_ordem_dois();   // flip já aplicado no corpo próprio (rótulo [CPL-10])
  cpl10_paridade();
  cpl10_adversariais();
}

// --- [DEC-34-R1/R2 fatia-2] caudas de arco-tangente em ±∞ ------------------------------
// M1 (esperado calculado POR OUTRO MEIO): ±π/2 À MÃO — ramo principal ímpar atan(−x)=−atan(x),
// fato incondicional da análise real em todo ℝ (não é convenção de ramo como log/DEC-29).
// Oráculo independente dps=80 (tmp/dec34r1/oracle_output.txt, rotulado [numeric-evidence]):
// assíntota |atan(T)∓π/2| ≤ 1/T para T=1e20/1e40 + simetria ímpar exata + composição
// ∫₀^∞ dx/(1+x²)=π/2 por Gauss-Legendre PRÓPRIO GL-64 com erro 2.6e-49. WORKAROUND DECLARADO:
// mpmath.quad quebrado neste host (py3.14×mpmath1.3) e sem numpy — mesma família de contorno
// dos executores anteriores da missão DEC-34.
// Formas canônicas pinadas por medição pré-land (M4 — dump é contrato; probe_forms_complex /
// form_neg1 em tmp/dec34r1): mul(1/2,pi), mul(-1/2,pi), mul(3/2,pi), mul(-3/2,pi), pi, mul(-1,pi).
void dec34r1_caudeas_simetricas() {
  group("dec34r1_arctan_caudeas");
  const Expression x = X();
  const Expression neg_half_pi = mul({rational(-1, 2), constant("pi")});
  limit_value("DEC34R1-pos", "[DEC-34-R1] ✅ lim[x→+∞] arctan x = π/2 — ramo principal unívoco em "
                             "Real, UNCONDITIONAL sem hypothesis do chamador (oráculo dps80/GL64)",
              arctan(x), pt_at(positive_infinity()), half_pi());
  limit_value("DEC34R1-neg", "[DEC-34-R1] ✅ simetria ímpar: lim[x→−∞] arctan x = −π/2 (fato "
                             "incondicional, não convenção de ramo)",
              arctan(x), pt_at(negative_infinity()), neg_half_pi);
  limit_value("DEC34R1-affim-offset", "[DEC-34-R1] ✅ offset afim não muda a cauda: lim[x→−∞] arctan(x+7) "
                                      "= −π/2 (inclinação positiva ⇒ lado domina)",
              arctan(make_add({x, number(7)})), pt_at(negative_infinity()), neg_half_pi);
}

// Escala RACIONAL concreta nos DOIS papéis — semântica medida e conferida À MÃO:
//  * escala INTERNA (arg a·x): substituição u=a·x ⇒ a cauda depende só do SINAL da inclinação
//    (mesma lição do offset afim) — atan(3x)@±∞ = ±π/2, jamais 3·π/2 (palpite refutado pelo probe);
//  * escala EXTERNA (multiplicador c do átomo): publica c·(±1)/2·π por aritmética canon_rat_*
//    exata; coeficientes 3/2 e −1 exercitam os dois ramos de combine_coefficients.
void dec34r1_escala_racional() {
  const Expression tres_x = mul({number(3), X()});
  const Expression neg_half_pi = mul({rational(-1, 2), constant("pi")});
  limit_value("DEC34R1-arg-3", "[DEC-34-R1] ✅ escala INTERNA não altera a cauda: lim[x→+∞] arctan(3x) "
                               "= π/2 (u=3x à mão; só o sinal da inclinação importa)",
              arctan(tres_x), pt_at(positive_infinity()), half_pi());
  limit_value("DEC34R1-arg-3-neg", "[DEC-34-R1] ✅ simétrico: lim[x→−∞] arctan(3x) = −π/2",
              arctan(tres_x), pt_at(negative_infinity()), neg_half_pi);
  limit_value("DEC34R1-arg-menos2", "[DEC-34-R1] ✅ inclinação negativa gira o lado: "
                                    "lim[x→+∞] arctan(−2x) = −π/2",
              arctan(mul({number(-2), X()})), pt_at(positive_infinity()), neg_half_pi);
  limit_value("DEC34R1-c3-pos", "[DEC-34-R1] ✅ escala EXTERNA c=3: c·(+1)/2·π = 3π/2 (canon_rat_*)",
              mul({number(3), arctan(X())}), pt_at(positive_infinity()),
              mul({rational(3, 2), constant("pi")}));
  limit_value("DEC34R1-c3-neg", "[DEC-34-R1] ✅ escala EXTERNA c=3 em −∞: −3π/2",
              mul({number(3), arctan(X())}), pt_at(negative_infinity()),
              mul({rational(-3, 2), constant("pi")}));
  limit_value("DEC34R1-cmenos2", "[DEC-34-R1] ✅ escala externa −2 com coeficiente UNITÁRIO "
                                 "resultante (−2)(+1)/2 = −1 ⇒ caminho make_mul(−1,π)",
              mul({number(-2), arctan(X())}), pt_at(positive_infinity()),
              mul({rational(-1, 1), constant("pi")}));
}

// Adversariais das AUSÊNCIAS nominais ratificadas na DEC-34-R2 (cada uma permanece Unknown COM
//razão matemática nomeada — ausência > palpite; nenhuma delas pode virar publicação nesta fatia):
//   A1 arg não-affim atan(x²): real vale +π/2 nos dois infinitos, mas a classe documentada é
//      afim — incompletude formalizada ACEITÁVEL, jamais DNE disfarçado;
//   A2 coeficiente simbólico atan(a·x): 'a' não atribuível em Q (casus partido a<0/a>0/a=0);
//   A3 variável distinta atan(y): argumento invariante em x (o real é atan(y), não ±π/2);
//   A4 direção Complex: gate Real mantido (limit.cpp::apply_point barra antes de qualquer regra —
//      coerência com a injetividade exp SOLV-F3; medido em probe_forms_complex);
//   A5 atan(1/x)@0 bilateral/0+: alvo FINITO fora do alcance de uma regra de ±∞ (L15± intactos,
//      arg não-affim em 0 continua recusado pela mesma razão).
void dec34r1_adversariais() {
  limit_unknown("DEC34R1-A1", "[DEC-34-R2 proibido] atan(x²)@+∞: arg NÃO-affim fora da classe — "
                              "real +π/2 existe, incompletude formalizada aceita",
                arctan(square(X())), pt_at(positive_infinity()));
  limit_unknown("DEC34R1-A2", "[DEC-34-R2 proibido] atan(a·x)@+∞: coeficiente simbólico 'a' — casus "
                              "partido (sinal não provável em Q)",
                arctan(mul({A(), X()})), pt_at(positive_infinity()));
  limit_unknown("DEC34R1-A3", "[DEC-34-R2] atan(y)@x→+∞: argumento invariante na variável do limite",
                arctan(Y()), pt_at(positive_infinity()));
  {
    Direction complex_dir;
    complex_dir.kind = DirectionKind::Complex;
    const LimitResult result = limit(arctan(X()), limit_point(X(), positive_infinity(), complex_dir));
    check(result.status == LimitStatus::Unknown && !result.resolved() &&
              result.failure == FailureKind::None,
          "[DEC-34-R2 proibido] atan@+∞ sob direção Complex: gate Real mantido (barra anterior às "
          "regras em apply_point; coerente com SOLV-F3)");
  }
  limit_absent("DEC34R1-A5", "[DEC-34-R2] atan(1/x)@0 bilateral segue ausente (L15 INTACTO: alvo "
                             "finito fora da classe ±∞)",
               arctan(one_over(X())), pt_at(N(0)));
}

// INTEGRAÇÃO COMPOSICIONAL (demonstração exigida pela DEC-34-R1): a cauda publicada destrava o
// gate interno limit==Exists de improper_upper_limit e a rota DEF-EVAL/fold generalizado (fatia-1)
// fecha ∫₀^∞ dx/(1+x²) = π/2 Closed. ORÁCULO no mesmo diff (condição binding da DEC-34-R2):
// Gauss-Legendre próprio GL-64 err=2.6e-49 ([numeric-evidence] tmp/dec34r1/oracle_output.txt) —
// valor calculado por meio INDEPENDENTE do motor sob teste (M1/M5).
void dec34r1_composicao_integral() {
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  const IntegrationResult cauda = integrate_definite(
      one_over(make_add({square(X()), number(1)})), IteratedRange{X(), number(0), positive_infinity()},
      options);
  check(cauda.status == IntegrationStatus::Closed && cauda.resolved() &&
            equivalent(cauda.value, mul({rational(1, 2), constant("pi")})),
        "[DEC-34-R1] ✅ composição: ∫₀^∞ dx/(1+x²) = π/2 Closed — cauda arctan destravou o gate "
        "limit==Exists do fold generalizado (GL64 err 2.6e-49 [numeric-evidence])");
}

// --- [DEC-36 fatia B] generalização multi-singular aditiva da regra ∞−∞ ordem-2 -------------
// A regra generalizada cobre N>=2 termos s_i/D_i com zero SIMPLES exato no alvo e guard
// SOMA(s_i/a_i)==0; publica SOMA(-s_i·c_i/(2·a_i²)). Para N=2 coincide ALGEBRICAMENTE com o
// CPL-10 original (guard equivalente cruzando por a1·a2≠0; valores iguais sob o guard) — logo
// nenhum pin existente muda (oráculo vinculante DEC-36).
// M1 (esperado calculado POR OUTRO MEIO): Taylor à mão + oráculo independente mpmath dps=120
// (tmp/dec36b/oracle_dec36b.py → tmp/dec36b/oracle_output.txt, rotulado [numeric-evidence]).
// WORKAROUND DECLARADO: mpmath.quad QUEBRADO neste host (py3.14×mpmath1.3) e SEM numpy —
// avaliação direta em h arbitrário com banda de truncagem O(h) derivada À MÃO.
// À mão T1@1+: 2/ln(1+h)=2/h+1−h/6…; −1/h; −1/(e^h−1)=−1/h+1/2−h/12… ⇒ soma=3/2+O(h).
void dec36b_triplas_verificadas_acima() {
  group("dec36b_generalizacao_multisingular_triplas");
  const Expression log_x = make_fn(FnKind::Log, {X()});
  const Expression t1 = number(2) * one_over(log_x) - one_over(X() - N(1)) -
                        one_over(make_fn(FnKind::Exp, {X() - N(1)}) - N(1));
  limit_value("DEC36B-T1-acima", "[DEC-36-B] ✅ TRIPLA multi-singular: lim[x→1+] 2/ln x − 1/(x−1) "
                                 "− 1/(e^{x−1}−1) = 3/2 (Taylor à mano + mpmath dps120 "
                                 "[numeric-evidence]); três polos transcendentais disjuntos cancelados "
                                 "por expansão aditiva",
              t1, pt_at(N(1), DirectionKind::FromAbove), rational(3, 2));
  limit_value("DEC36B-T1-abaixo", "[DEC-36-B] ✅ mesma tripla em x→1−: dados parietais (Taylor em t) "
                                  "tornam o cociente independente da lateral (precedente CPL10-side-below)",
              t1, pt_at(N(1), DirectionKind::FromBelow), rational(3, 2));
}

// À mão T2@0: 1/ln(1+h)=1/h+1/2−h/12…; −2/h; 1/(e^h−1)=1/h−1/2+h/12… ⇒ 0+O(h³) (termos de h
// também casam). T3@0 é par JÁ coberto pelo CPL-10 original (drift zero esperado): vale como
// PROVA de SUBSUMÇÃO da rota geral sobre a estreita, não como capacidade nova.
void dec36b_triplas_e_par_verificadas() {
  const Expression t2 = one_over(make_fn(FnKind::Log, {N(1) + X()})) - number(2) / X() +
                        one_over(make_fn(FnKind::Exp, {X()}) - N(1));
  limit_value("DEC36B-T2-bilateral", "[DEC-36-B] ✅ TRIPLA: lim[x→0] 1/ln(1+x) − 2/x + 1/(e^x−1) = 0 "
                                     "(Taylor à mão: 1/2−1/2=0; mpmath dps120 [numeric-evidence])",
              t2, pt_at(N(0)), N(0));
  const Expression t3 = one_over(make_fn(FnKind::Exp, {X()}) - N(1)) - one_over(X());
  limit_value("DEC36B-T3-par", "[DEC-36-B] ✅ PAR transcendental-exp (série de Bernoulli "
                               "1/(e^h−1)=1/h−1/2+h/12…): lim[x→0] 1/(e^x−1) − 1/x = −1/2 — linha já "
                               "publicada pelo CPL-10 ANTES da generalização (drift zero, subsumida)",
              t3, pt_at(N(0)), rational(-1, 2));
}

// Wrapper estrutural TRIVIAL: o MESMO T1 escrito com operadores `/` (que produzem
// mul(s, Pow(D,−1))) precisa sair com o mesmo valor — prova que a leitura é estrutural e não
// depende da fábrica usada (M4: forma canônica × valor).
void dec36b_wrapper_trivial() {
  const Expression t1_operadores =
      number(2) / make_fn(FnKind::Log, {X()}) - 1 / (X() - N(1)) - 1 / (exp(X() - N(1)) - N(1));
  limit_value("DEC36B-T1-wrapper", "[DEC-36-B] ✅ wrapper trivial (operadores / em vez de factories): "
                                   "mesma tripla ⇒ mesmo 3/2 (leitura estrutural)",
              t1_operadores, pt_at(N(1), DirectionKind::FromAbove), rational(3, 2));
}

// Polos COINCIDENTES (não-disjuntos): sen e tan compartilham todos os zeros — a técnica permanece
// SOM porque expande cada 1/D_i INDEPENDENTEMENTE (nunca funde frações): 1/sen − 1/tan =
// (1−cos)/sen = tan(x/2) → 0 (à mão; mpmath confirma erro=h/2). Escala R1 prova homogeneidade.
void dec36b_polos_coincidentes() {
  const Expression p1 = one_over(make_fn(FnKind::Sin, {X()})) -
                        one_over(make_fn(FnKind::Tan, {X()}));
  limit_value("DEC36B-P1-coincidentes", "[DEC-36-B] ✅ polos NÃO-disjuntos (sen/tan partilham zeros): "
                                        "lim[x→0] 1/sen x − 1/tan x = 0 — expansão independente por "
                                        "denominador permanece sonora (verdade (1−cos)/sen=tan(x/2))",
              p1, pt_at(N(0)), N(0));
  const Expression r1 = number(2) * one_over(make_fn(FnKind::Sin, {X()})) - number(2) / X();
  limit_value("DEC36B-R1-escala", "[DEC-36-B] ✅ homogeneidade: 2/sen x − 2/x = 2·(1/sen x − 1/x) → 0 "
                                  "(guard Σs_i/a_i escala junto)",
              r1, pt_at(N(0)), N(0));
}

// Guardas REFUSED-NAMED da classe generalizada: cada recusa nomeia a razão matemática.
//   F-guard: 1/sen(2x) − 1/sen x tem guard 1/2 − 1 = −1/2 ≠ 0 ⇒ C/h real DIVERGE — silêncio certo;
//   F-ordem2: cos x − 1 tem zero de ORDEM 2 em 0 (inclinação 0) ⇒ fora da dobra simples;
//   F-misto:   tripla T1 + termo REGULAR 1/x sai da classe ∞−∞ PURA (todo termo deve divergir);
//              o oráculo vinculante (pin C5 afirma ausência da tripla-com-regular) BINDA fail-closed.
// Vizinhos adversariais medidos na sonda tmp/dec36b/probe_adversarial.cpp (oráculo
// tmp/dec36b/oracle_adv.txt [numeric-evidence]): alvo DESLOCADO t=2 fecha com Taylor à mão
// (2/sen(h)−1/h−1/(e^h−1) = +1/2+O(h)); coeficiente simbólico 'a' e variável distinta seguem
// AUSÊNCIA nomeada (casus partido / gate de variável livre) — não são lacuna escondida.
void dec36b_vizinhos_adversariais() {
  const Expression tripla_t2 = number(2) * one_over(make_fn(FnKind::Sin, {X() - N(2)})) -
                               one_over(X() - N(2)) -
                               one_over(make_fn(FnKind::Exp, {X() - N(2)}) - N(1));
  limit_value("DEC36B-VIZ-alvo-2", "[DEC-36-B] ✅ tripla em alvo DESLOCADO t=2: 2/sen(x−2) − 1/(x−2) "
                                   "− 1/(e^{x−2}−1) = 1/2 (Taylor à mão + mpmath dps120 "
                                   "[numeric-evidence]); h = x−2 exercise a tradução do alvo",
              tripla_t2, pt_at(N(2), DirectionKind::FromAbove), rational(1, 2));
  limit_unknown("DEC36B-VIZ-simbolico", "[DEC-36-B] ❌ 1/sen(a·x) − 1/x@0: coeficiente simbólico 'a' "
                                        "— casus partido (sinal de inclinação não decidível em Q), "
                                        "ausência nomeada coerente com a casa",
                one_over(make_fn(FnKind::Sin, {A() * X()})) - one_over(X()), pt_at(N(0)));
  limit_unknown("DEC36B-VIZ-var-distinta", "[DEC-36-B] ❌ 1/sen(y) − 1/x@0: denominador na variável "
                                           "DISTINTA y — gate de variável livre mantido",
                one_over(make_fn(FnKind::Sin, {Y()})) - one_over(X()), pt_at(N(0)));
}

void dec36b_guardas_refused_named() {
  limit_unknown("DEC36B-F-guard", "[DEC-36-B] ❌ 1/sen(2x) − 1/sen x@0: guard Σs_i/a_i = −1/2 ≠ 0 ⇒ "
                                  "dominante C/h REAL diverge — ausência é CERTA, não lacuna",
                one_over(make_fn(FnKind::Sin, {N(2) * X()})) -
                    one_over(make_fn(FnKind::Sin, {X()})),
                pt_at(N(0)));
  limit_unknown("DEC36B-F-ordem2", "[DEC-36-B] ❌ 1/(cos x−1) − 1/x²@0: cos x−1 tem zero de ordem 2 "
                                   "(inclinação 0) ⇒ dobra simples recusa nominalmente (irmão do pin "
                                   "CPL10-C2, agora em TRÊS termos)",
                one_over(make_fn(FnKind::Cos, {X()}) - N(1)) - one_over(pow(X(), N(2))),
                pt_at(N(0)));
  const Expression misto = number(2) * one_over(make_fn(FnKind::Log, {X()})) -
                           one_over(X() - N(1)) -
                           one_over(make_fn(FnKind::Exp, {X() - N(1)}) - N(1)) + one_over(X());
  limit_unknown("DEC36B-F-misto", "[DEC-36-B] ❌ tripla + termo REGULAR 1/x@1+: fora da classe ∞−∞ "
                                  "PURA (todo somando deve divergir); verdade real 5/2 medida no "
                                  "oráculo [numeric-evidence] — fail-closed vinculado pelo pin C5 "
                                  "existente (classe mista fica registrada como candidata GAP-G)",
                misto, pt_at(N(1), DirectionKind::FromAbove));
}

void dec36b_generalizacao_suite() {
  dec36b_triplas_verificadas_acima();
  dec36b_triplas_e_par_verificadas();
  dec36b_wrapper_trivial();
  dec36b_polos_coincidentes();
  dec36b_vizinhos_adversariais();
  dec36b_guardas_refused_named();
}

static int symmath_suite_deriv_limit_pegadinhas() {
  scenario("derivadas_d1_d3_log_aros_ramo", derivadas_d1_a_d3);
  scenario("derivadas_d4_d6_singularidades_e_oscilacao", derivadas_d4_a_d6);
  scenario("derivadas_d7_d10_dec_04_e_casus_n1", derivadas_d7_a_d10);
  scenario("derivadas_d11_d13_familia_d01_contrato_0_0", derivadas_d11_a_d13);
  scenario("derivadas_d14_d15_leibniz_gap_torre", derivadas_d14_d15);
  scenario("derivadas_d16_d18_acucares_ramos_c", derivadas_d16_a_d18);
  scenario("derivadas_d19_d20_segunda_derivada_atomo_i", derivadas_d19_d20);
  scenario("limites_l1_l3_laterais_e_oscilacao", limites_l1_a_l3);
  scenario("limites_l4_l8_armadilhas_de_infinito", limites_l4_a_l8);
  scenario("limites_l9_l11_x_x_corrigido_0_e_constante", limites_l9_a_l11);
  scenario("limites_l12_l14_contrastes_d01_d04", limites_l12_a_l14);
  scenario("limites_l15_l16_laterais_e_esmagamento", limites_l15_l16);
  scenario("limites_l17_l18_casus_n1_l18p_corrigido", limites_l17_l18);
  scenario("limites_l19_l20_funcao_plana_e_multivariado", limites_l19_a_l20);
  scenario("limites_example_3_1_4_seis_casos_comportamento_atual_pinado", ex314_todos);
  scenario("limites_cpl_10_inf_inf_ordem_2_paridade_verificacoes_adversariais",
               cpl10_ordem_dois_suite);
  scenario("limites_gld01_familia_sen_cociente_lideres", gld01_familia_sen);
  scenario("limites_gld01_familia_exp_trig_hiperbolicas", gld01_familia_exp_trig_hiperb);
  scenario("limites_gld01_independencia_direcao", gld01_independencia_direcao);
  scenario("limites_dec34r1_arctan_caudeas_simetricas_inf", dec34r1_caudeas_simetricas);
  scenario("limites_dec34r1_arctan_escala_racional", dec34r1_escala_racional);
  scenario("limites_dec34r1_arctan_adversariais_ausencias_nominais", dec34r1_adversariais);
  scenario("limites_dec34r1_composicao_integral_impropria", dec34r1_composicao_integral);
  scenario("limites_dec36b_generalizacao_multisingular_aditiva", dec36b_generalizacao_suite);
  documented_gaps();
  return report("OK: pegadinhas derivadas+limites 40 (CONV-40a) verde — direcoes medidas separadamente");
}

SYM_MATH_REGISTER("deriv_limit_pegadinhas", "calculus", symmath_suite_deriv_limit_pegadinhas)
