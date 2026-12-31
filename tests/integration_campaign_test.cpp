// integration_campaign — CAMPANHA DE INTEGRAIS INDEFINIDAS (~304 casos).
//
// POR QUE ESTE ARQUIVO EXISTE: missao ordenada pelo dono (campanha de integrais
// indefinidas) sobre a base canonica docs/reference/integral_tables/pagina_*.md
// (Gradshteyn & Ryzhik, capitulo 2 "Indefinite Integrals of Elementary Functions":
// racionais 2.1xx, radicais 2.2xx, exponenciais/log, trigonometricas 2.4xx-2.5xx,
// inversas). Cada caso tem tres baldes decididos pelo dono:
//   PASS       — engine fecha corretamente (matriz no relatorio; aqui o pin e status);
//   BUG-INT-nn — deveria resolver e recusa: pin de CARACTERIZACAO da recusa atual
//                (VERDE ate a correcao; resposta ERRADA silenciosa seria bug grave —
//                a campanha NAO encontrou nenhuma, ver relatorio);
//   TODO-INT-nn— fora do escopo legitimo (funcoes especiais proprias / nao-elementares):
//                fica COMENTADO com a razao, nunca assertado.
// Metodologia (CONVENTIONS M1/M3): GT derivado do oraculo WolframScript (sessao aquecida
// com -version, rc=0, sem mudanca de character no meio da corrida); validade conferida
// por d/dx(F)-f==0 (canonico via simplify/equivalent + amostragem numerica independente
// na stdlib do host). Matriz completa: docs/reference/tabela_integracao_campanha.md.
#include "harness.hpp"
#include "symmath/algebra/expand.hpp"

// expr_parser.hpp: corpus TABELADO em texto — precedente da casa (tests/net_corpus.hpp usa
// a mesma DSL); os casos desta campanha vivem como texto porque a unidade testada É a
// integra sobre a forma, nao a construcao manual da arvore.
#include "expr_parser.hpp"

#include <symmath/algebra/simplify.hpp>
#include <symmath/calculus/differentiate.hpp>
#include <symmath/calculus/integrate.hpp>
#include <symmath/solver/ode_exact.hpp>

// Precedente da casa (tests/calculus_pole_audit_test.cpp consome "calculus/integ_radical.hpp"):
// suítes podem usar a mecânica interna de verificação do módulo calculus.
#include "calculus/calc_detail.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

struct Caso {
  const char* id;
  const char* dsl;
};

IntegrationResult integrar(const char* dsl) {
  return integrate(net::parse_expression(dsl), symbol("x"));
}

// Variante PARAMÉTRICA da campanha: hipoteses canonicas do lote par001..par010
// (a real e positiva; x real) — sem elas a recusa de quadráticos cai em outro canal tipado
// (QuadraticSignUndetermined), medido na sonda evidence/campaign/parprobe.cpp.
IntegrationResult integrar_param(const char* dsl) {
  const Assumptions hip = Assumptions{positive(symbol("a")), real(symbol("a")), real(symbol("x"))};
  return integrate(net::parse_expression(dsl), symbol("x"), hip);
}

// PIN DE PROFUNDIDADE (M1): nos casos ancora, a primitiva fechada é re-verificada por
// derivação estrutural: d/dx(F) - f canoniciza a ZERO (sem tocar oraculo externo).
bool residuo_zero_estrutural(const char* dsl) {
  const Expression x = symbol("x");
  const Expression f = net::parse_expression(dsl);
  const IntegrationResult r = integrate(f, x);
  if (!r.resolved()) return false;
  const Expression residuo = simplify(differentiate(r.value, x) - f);
  const auto q = residuo.try_rational();
  return q.has_value() && q->is_zero();
}

// PROVA DE RESÍDUO para primitivas com radicais exatos na árvore (formas circulares escaladas,
// arctan de discriminante irrational): reusa o oráculo vigente do módulo (calc_detail::confirms_
// antiderivative — differentiate público + expand + equivalent + parciais + PROVADOR DE RADICAIS).
// Sem prova nada publicado: o pin só fecha quando d/dx(F)-f ≡ 0 é demonstrado canonicamente.
bool residuo_provado(const char* dsl) {
  const Expression x = symbol("x");
  const Expression f = net::parse_expression(dsl);
  const IntegrationResult r = integrate(f, x);
  if (!r.resolved()) return false;
  return calc_detail::confirms_antiderivative(f, r.value, x);
}

// Variante PARAMÉTRICA do helper (mesmas hipóteses do lote par001..par010): a prova de resíduo
// é identiana em todos os átomos — as hipóteses entram só para o GATE declarado das linhas.
bool residuo_provado_param(const char* dsl) {
  const Expression x = symbol("x");
  const Expression a = symbol("a");
  const Assumptions hip{positive(a), real(a), real(x)};
  const Expression f = net::parse_expression(dsl);
  const IntegrationResult r = integrate(f, x, hip);
  if (!r.resolved()) return false;
  return calc_detail::confirms_antiderivative(f, r.value, x);
}

void checa_passa(const Caso& c) {
  const IntegrationResult r = integrar(c.dsl);
  check(r.resolved() && r.status == IntegrationStatus::Closed,
        std::string(c.id) + ": campanha fecha a primitiva (balde PASS na matriz do relatorio)");
  // Prova de resíduo sobre o MESMO r (sem reintegrar): a primitiva publicada é
  // re-derivada por calc_detail::confirms_antiderivative — um Closed com primitiva
  // errada NÃO passa, só o status não bastaria.
  check(r.resolved() && calc_detail::confirms_antiderivative(net::parse_expression(c.dsl), r.value, symbol("x")),
        std::string(c.id) + ": prova de resíduo d/dx(F)-f ≡ 0 (confirms_antiderivative)");
}

// Variante paramétrica: mesmas hipóteses de integrar_param (a>0, a e x reais).
void checa_passa_param(const Caso& c) {
  const IntegrationResult r = integrar_param(c.dsl);
  check(r.resolved() && r.status == IntegrationStatus::Closed,
        std::string(c.id) + ": campanha fecha a primitiva sob a>0 (balde PASS paramétrico)");
  check(r.resolved() && calc_detail::confirms_antiderivative(net::parse_expression(c.dsl), r.value, symbol("x")),
        std::string(c.id) + ": prova de resíduo d/dx(F)-f ≡ 0 sob hipóteses (confirms_antiderivative)");
}


// ---------------------------------------------------------------------------
// Familia polinomios e potencias (G&R 2.1xx).
// ---------------------------------------------------------------------------
void campanha_pol_passa() {
  static const Caso casos[] = {
    {"pol001", "x"},
    {"pol002", "x^2"},
    {"pol003", "x^3"},
    {"pol004", "x^4"},
    {"pol005", "x^5"},
    {"pol006", "x^6"},
    {"pol007", "x^7"},
    {"pol008", "x^8"},
    {"pol009", "x^9"},
    {"pol010", "x^10"},
    {"pol011", "x^11"},
    {"pol012", "x^12"},
    {"pol013", "x^-2"},
    {"pol014", "x^-3"},
    {"pol015", "x^-4"},
    {"pol016", "x^(-1/2)"},
    {"pol017", "x^(1/2)"},
    {"pol018", "x^(3/2)"},
    {"pol019", "x^(5/2)"},
    {"pol020", "x^(-3/2)"},
    {"pol021", "(2*x+1)^2"},
    {"pol022", "(2*x+1)^3"},
    {"pol023", "(x-3)^4"},
    {"pol024", "(3*x+2)^5"},
    {"pol025", "(1-x)^3"},
    {"pol026", "x*(x+1)^2"},
    {"pol027", "(x^2+1)^2"},
    {"pol028", "(x+1)*(x-2)*(x+3)"},
    {"pol029", "pow(x+1,1/2)"},
    {"pol030", "pow(2*x-5,3/2)"},
    {"pol031", "pow(x,7/2)"},
    {"pol032", "pow(x,1/3)"},
    {"pol033", "(x^2-x)^2"},
    {"pol034", "x^2*(x^3+1)"},
    {"pol035", "(2*x)^3"},
    {"pol036", "(x^2+2*x+1)^2"},
    {"pol037", "x*(x^2+1)^2"},
    {"pol038", "(x-1)^2*(x+1)^2"},
  };
  group("campanha_pol_passa");
  for (const Caso& c : casos) checa_passa(c);
}

void campanha_pol_bugs() {
  group("campanha_pol_bugs");
}

// ---------------------------------------------------------------------------
// Familia racionais simples e parciais (G&R 2.1xx).
// ---------------------------------------------------------------------------
void campanha_rat_passa() {
  static const Caso casos[] = {
    {"rat001", "1/x"},
    {"rat002", "1/x^2"},
    {"rat003", "1/x^3"},
    {"rat004", "1/(2*x+1)"},
    {"rat005", "1/(3*x-2)"},
    {"rat006", "1/(x+1)^2"},
    {"rat007", "1/(2*x+1)^2"},
    {"rat008", "1/(x-3)^3"},
    {"rat009", "1/(x^2+1)"},
    {"rat010", "1/(x^2+4)"},
    {"rat011", "1/(9+x^2)"},
    {"rat012", "1/(25+x^2)"},
    {"rat013", "4/(x^2+25)"},
    {"rat014", "1/(x^2-1)"},
    {"rat015", "1/(4*x^2-9)"},
    {"rat016", "1/(x^2-16)"},
    {"rat018", "1/(x^2+2*x+5)"},
    {"rat021", "(x+1)/(x^2-1)"},
    {"rat022", "(2*x+3)/(x^2-4)"},
    {"rat023", "x/(x^2+3*x+2)"},
    {"rat024", "1/(x*(x+1))"},
    {"rat025", "1/(x^2*(x+1))"},
    {"rat026", "(x^2+1)/(x+1)"},
    {"rat027", "x/(x-1)^2"},
    {"rat028", "1/((x-1)^2*(x+2))"},
    {"rat029", "(x+2)/(x^2+4)"},
    {"rat030", "(3*x-1)/(x^2-x-2)"},
    {"rat031", "x/(x^2+1)"},
    {"rat032", "x/(x^2+1)^2"},
    {"rat033", "x/(x^2+4)^2"},
    {"rat034", "1/(x*(x^2+1))"},
    {"rat035", "(x^3+1)/(x+1)"},
    {"rat038", "x^2/(x^3+1)"},
    {"rat039", "(2*x)/(x^2+1)^3"},
    {"rat040", "1/(2*x^2+8)"},
    {"rat041", "(x^2-1)/(x-1)"},
    {"rat042", "(x+3)/(x^2+9)"},
    {"rat043", "(x-1)/(x^2+2*x+2)"},
    {"rat044", "1/(x^4-1)"},
    {"rat045", "2*x/(x^2-9)"},
  };
  group("campanha_rat_passa");
  for (const Caso& c : casos) checa_passa(c);
}

void campanha_rat_bugs() {
  group("campanha_rat_bugs");
  // [BUG-INT-01] rat017 — FIXADO (campanha-int grupo 1): quadrático irredutível com discriminante
  // T=4AC-B²>0 → 2/√T·atan((2Ax+B)/√T); √3 irracional confirmado pelo provador de radicais.
  // GT normalizado (WolframScript): (2*ArcTan[(1 + 2*x)/Sqrt[3]])/Sqrt[3]
  {
    const IntegrationResult r = integrar("1/(x^2+x+1)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-01] rat017: 1/(x^2+x+1) agora FECHA (arctan de discriminante geral)");
    check(residuo_provado("1/(x^2+x+1)"),
          "[BUG-INT-01] rat017: prova de resíduo d/dx(F)-f≡0 (provador de radicais, √3 exato)");
  }
  // [BUG-INT-02] rat019 — FIXADO (campanha-int grupo 1): T=23 → 2/√23·atan((4x-1)/√23)
  // GT normalizado (WolframScript): (2*ArcTan[(-1 + 4*x)/Sqrt[23]])/Sqrt[23]
  {
    const IntegrationResult r = integrar("1/(2*x^2-x+3)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-02] rat019: 1/(2*x^2-x+3) agora FECHA (arctan de discriminante geral)");
    check(residuo_provado("1/(2*x^2-x+3)"),
          "[BUG-INT-02] rat019: prova de resíduo d/dx(F)-f≡0 (√23 exato)");
  }
  // [BUG-INT-03] rat020 — FIXADO (campanha-int grupo 1): T=84 → 2/√84·atan((6x+6)/√84)
  // GT normalizado (WolframScript): ArcTan[Sqrt[3/7]*(1 + x)]/Sqrt[21] (forma equivalente exata)
  {
    const IntegrationResult r = integrar("1/(3*x^2+6*x+10)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-03] rat020: 1/(3*x^2+6*x+10) agora FECHA (arctan de discriminante geral)");
    check(residuo_provado("1/(3*x^2+6*x+10)"),
          "[BUG-INT-03] rat020: prova de resíduo d/dx(F)-f≡0 (√84 exato)");
  }
  // [BUG-INT-04] rat036 — parciais de grau >= 3 (elementar); nota: 1/(x^4-1) FECHA — assimetria
  // GT normalizado (WolframScript): (-2*ArcTan[1 - Sqrt[2]*x] + 2*ArcTan[1 + Sqrt[2]*x] - Log[1 - Sqrt[2]*x + x^2] + Log[1 + Sqrt[2]*x + x^2])/(4*Sqrt[2])
  {
    const IntegrationResult r = integrar("1/(1+x^4)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-04] rat036: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-05] rat037 — FIXADO (campanha-int grupo 5): x³+1 = (x+1)(x²−x+1) tem raiz RACIONAL;
  // a parcela quadrática (irredutível, T=3 não-quadrado-perfeito) agora fecha pela perna de radixal
  // da parábola (MEDIDO antes: primitiva completa confirma=1 com o oráculo vigente — g5_probe).
  // GT normalizado (WolframScript): ArcTan[(-1 + 2*x)/Sqrt[3]]/Sqrt[3] + Log[1 + x]/3 - Log[1 - x + x^2]/6
  {
    const IntegrationResult r = integrar("1/(x^3+1)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-05] rat037: 1/(x^3+1) agora FECHA (parciais com raíz racional + atan de T irracional)");
    check(residuo_provado("1/(x^3+1)"),
          "[BUG-INT-05] rat037: prova de resíduo d/dx(F)-1/(x^3+1)≡0");
  }
}

// ---------------------------------------------------------------------------
// Familia exponenciais e^(ax+b) e a^(cx).
// ---------------------------------------------------------------------------
void campanha_exp_passa() {
  static const Caso casos[] = {
    {"exp001", "exp(x)"},
    {"exp002", "exp(-x)"},
    {"exp003", "exp(2*x)"},
    {"exp004", "exp(-3*x)"},
    {"exp005", "exp(2*x+1)"},
    {"exp006", "exp(x/2)"},
    {"exp011", "exp(x)*exp(2*x)"},
    {"exp012", "2*exp(3*x)"},
    {"exp013", "exp(x)+exp(2*x)"},
    {"exp014", "exp(x)-exp(-x)"},
    {"exp016", "exp(-2*x)"},
    {"exp021", "exp(5*x)-exp(3*x)"},
  };
  group("campanha_exp_passa");
  for (const Caso& c : casos) checa_passa(c);
}

void campanha_exp_bugs() {
  group("campanha_exp_bugs");
  // [BUG-INT-06] exp007 — FIXADO (campanha-int grupo 2): regra G&R 2.31x a^(mx+b) →
  // a^(mx+b)/(m·ln a); prova de resíduo pelo oráculo vigente.
  // GT normalizado (WolframScript): 2^x/Log[2]
  {
    const IntegrationResult r = integrar("pow(2,x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-06] exp007: pow(2,x) agora FECHA (base-a exponencial)");
    check(residuo_provado("pow(2,x)"),
          "[BUG-INT-06] exp007: prova de resíduo d/dx(2^x/ln2)-2^x≡0");
  }
  // [BUG-INT-07] exp008 — FIXADO (campanha-int grupo 2): 3^x/ln3
  // GT normalizado (WolframScript): 3^x/Log[3]
  {
    const IntegrationResult r = integrar("pow(3,x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-07] exp008: pow(3,x) agora FECHA (base-a exponencial)");
    check(residuo_provado("pow(3,x)"),
          "[BUG-INT-07] exp008: prova de resíduo d/dx(3^x/ln3)-3^x≡0");
  }
  // [BUG-INT-08] exp009 — FIXADO (campanha-int grupo 2): 2^(3x)/(3·ln2)
  // GT normalizado (WolframScript): 8^x/Log[8] (forma equivalente exata)
  {
    const IntegrationResult r = integrar("pow(2,3*x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-08] exp009: pow(2,3*x) agora FECHA (base-a com expoente afim)");
    check(residuo_provado("pow(2,3*x)"),
          "[BUG-INT-08] exp009: prova de resíduo d/dx(2^(3x)/(3ln2))-2^(3x)≡0");
  }
  // [BUG-INT-09] exp010 — FIXADO (campanha-int grupo 2): 5^(x/2)·2/ln5
  // GT normalizado (WolframScript): (2*5^(x/2))/Log[5]
  {
    const IntegrationResult r = integrar("pow(5,x/2)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-09] exp010: pow(5,x/2) agora FECHA (base-a com expoente fracionário)");
    check(residuo_provado("pow(5,x/2)"),
          "[BUG-INT-09] exp010: prova de resíduo d/dx(2·5^(x/2)/ln5)-5^(x/2)≡0");
  }
  // [BUG-INT-10] exp015 — (e^x)^n sem fold para exp(n x)
  // GT normalizado (WolframScript): E^(2*x)/2
  {
    const IntegrationResult r = integrar("pow(exp(x),2)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-10] exp015: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-11] exp017 — FIXADO (campanha-int grupo 2): 10^x/ln10
  // GT normalizado (WolframScript): 10^x/Log[10]
  {
    const IntegrationResult r = integrar("pow(10,x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-11] exp017: pow(10,x) agora FECHA (base-a exponencial)");
    check(residuo_provado("pow(10,x)"),
          "[BUG-INT-11] exp017: prova de resíduo d/dx(10^x/ln10)-10^x≡0");
  }
  // [BUG-INT-12] exp018 — expansao trivial de (e^x+1)^2 — polinomio em e^x
  // GT normalizado (WolframScript): 2*E^x + E^(2*x)/2 + x
  {
    const IntegrationResult r = integrar("(exp(x)+1)^2");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-12] exp018: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-13] exp019 — (e^x)^n sem fold para exp(n x)
  // GT normalizado (WolframScript): E^(3*x)/3
  {
    const IntegrationResult r = integrar("pow(exp(x),3)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-13] exp019: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-14] exp020 — FIXADO (campanha-int grupo 2): 2^(-x)/(-ln2) = -2^(-x)/ln2
  // GT normalizado (WolframScript): -(1/(2^x*Log[2]))
  {
    const IntegrationResult r = integrar("pow(2,-x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-14] exp020: pow(2,-x) agora FECHA (base-a com expoente negativo)");
    check(residuo_provado("pow(2,-x)"),
          "[BUG-INT-14] exp020: prova de resíduo d/dx(-2^(-x)/ln2)-2^(-x)≡0");
  }
  // [FIXED-BUG-INT-15] exp022 — euler()^x (Constant e, não Rational): row_pow_base_a agora
  // aceita bases Constant π/e (e Pow fechada positiva ≠ 1); GT normalizado: E^x → E^x + C.
  {
    const IntegrationResult r = integrar("e^(x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[FIXED-BUG-INT-15] exp022: e^(x) agora FECHA (base Constant e na linha a^(mx+b))");
    check(residuo_provado("e^(x)"),
          "[FIXED-BUG-INT-15] exp022: prova de resíduo d/dx(e^x) - e^x ≡ 0");
  }
}

// ---------------------------------------------------------------------------
// Familia trigonometricas basicas, potencias e produtos (G&R 2.4xx).
// ---------------------------------------------------------------------------
void campanha_trig_passa() {
  static const Caso casos[] = {
    {"trig001", "sin(x)"},
    {"trig002", "cos(x)"},
    {"trig003", "sin(2*x)"},
    {"trig004", "sin(3*x)"},
    {"trig005", "sin(4*x)"},
    {"trig006", "sin(5*x)"},
    {"trig007", "sin(6*x)"},
    {"trig008", "cos(2*x)"},
    {"trig009", "cos(3*x)"},
    {"trig010", "cos(4*x)"},
    {"trig011", "cos(5*x)"},
    {"trig012", "cos(6*x)"},
    {"trig013", "tan(x)"},
    {"trig016", "cos(x)/sin(x)"},
    {"trig017", "1/cos(x)^2"},
    {"trig020", "sin(x)^2"},
    {"trig021", "cos(x)^2"},
    {"trig022", "sin(x)^3"},
    {"trig023", "cos(x)^3"},
    {"trig024", "sin(x)^4"},
    {"trig026", "sin(x)*cos(x)"},
    {"trig027", "sin(x)^2*cos(x)"},
    {"trig028", "cos(x)^2*sin(x)"},
    {"trig029", "sin(x)^3*cos(x)"},
    {"trig030", "sin(x)*cos(x)^3"},
    {"trig031", "sin(x)^2*cos(x)^2"},
    {"trig032", "(sin(x)/cos(x))/cos(x)"},
    {"trig035", "sin(x)/(1+cos(x))"},
    {"trig037", "cos(x)*cos(3*x)"},
    {"trig038", "sin(2*x)*cos(2*x)"},
    {"trig040", "sin(x)*sin(x+1)"},
    {"trig041", "cos(2*x+1)"},
    {"trig042", "sin(3*x)*cos(3*x)"},
    {"trig046", "sin(x)^5"},
    {"trig048", "sin(x)^6"},
    {"trig051", "sin(x)/(1-cos(x))"},
  };
  group("campanha_trig_passa");
  for (const Caso& c : casos) checa_passa(c);
}

void campanha_trig_bugs() {
  group("campanha_trig_bugs");
  // [BUG-INT-16] trig014 — sec: FIXADO por make_log_abs (log|sec+tan| via f'/f).
  {
    const IntegrationResult r = integrar("1/cos(x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-16] trig014: 1/cos(x) FECHA (sec via make_log_abs)");
    check(residuo_provado("1/cos(x)"),
          "[BUG-INT-16] trig014: prova de resíduo d/dx(F)-sec x≡0");
  }
  // [BUG-INT-17] trig015 — csc: FIXADO por make_log_abs (log|csc-cot| via f'/f).
  {
    const IntegrationResult r = integrar("1/sin(x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-17] trig015: 1/sin(x) FECHA (csc via make_log_abs)");
    check(residuo_provado("1/sin(x)"),
          "[BUG-INT-17] trig015: prova de resíduo d/dx(F)-csc x≡0");
  }
  // [BUG-INT-18] trig018 — FIXADO (campanha-int grupo 3; RE-FECHADO pela arquitetura-int §3 do
  // dono): ∫csc² sai pela COMPLETUDÃO DA FAMÍLIA de recíprocos ao quadrado na row_sech_squared
  // (mecanismo geral de catálogo cobrindo as quatro bases PartnerFirst) — a row específica
  // anterior foi aposentada.
  // GT normalizado (WolframScript): -Cot[x]
  {
    const IntegrationResult r = integrar("1/sin(x)^2");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-18] trig018: 1/sin(x)^2 FECHA via família geral de recíprocos ao quadrado");
    check(residuo_provado("1/sin(x)^2"),
          "[BUG-INT-18] trig018: prova de resíduo d/dx(-cos/sin)-1/sin^2≡0");
  }
  // [BUG-INT-19] trig019 — FIXADO: a distribuição de expand() no fallback
  // expand_children (antes só distribuía via canon polinomial, que recusa
  // expoentes negativos) destravou o caminho geral para cot². GT normalizado
  // (WolframScript): -x - Cot[x]; prova por resíduo d/dx(F)-f ≡ 0.
  {
    const IntegrationResult r = integrar("(cos(x)/sin(x))^2");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
        "[BUG-INT-19] trig019: cot² fecha (distribuição de expand no fallback)");
    check(residuo_zero_estrutural("(cos(x)/sin(x))^2"),
        "[BUG-INT-19] trig019: resíduo d/dx(F)-f canoniciza a zero");
  }
  // [BUG-INT-20] trig025 — FIXADO (campanha-int grupo 4): ∫cos^4 fecha pela recorrência U5;
  // a ASSIMETRIA contra sin^4 vivia na PROVA (piragráfica só reescrevia cos²→1−sin²) — tentativa
  // espelho sen²→1−cos² em power_basis_equal destravou a confirmação do oráculo.
  // GT normalizado (WolframScript): (3*x)/8 + Sin[2*x]/4 + Sin[4*x]/32 (forma equivalente exata)
  {
    const IntegrationResult r = integrar("cos(x)^4");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-20] trig025: cos(x)^4 agora FECHA (simetria com sin^4 restaurada)");
    check(residuo_provado("cos(x)^4"),
          "[BUG-INT-20] trig025: prova de resíduo d/dx(F)-cos^4≡0 (piragráfica espelho)");
  }
  // [BUG-INT-21] trig033 — tan^2*sec — reducao classico
  // GT normalizado (WolframScript): -1/2*ArcTanh[Sin[x]] + (Sec[x]*Tan[x])/2
  {
    const IntegrationResult r = integrar("(sin(x)/cos(x))^2/cos(x)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-21] trig033: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-22] trig034 — 1/(sen.cos) = log(tan x) — classico. FIXADO por make_log_abs.
  {
    const IntegrationResult r = integrar("1/(sin(x)*cos(x))");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-22] trig034: 1/(sin(x)cos(x)) FECHA (log|tan| via make_log_abs)");
    check(residuo_provado("1/(sin(x)*cos(x))"),
          "[BUG-INT-22] trig034: prova de resíduo d/dx(F)-1/(sin·cos)≡0");
  }
  // [BUG-INT-23] trig036 — produto de angles multiplos — produto-soma elementar
  // GT normalizado (WolframScript): Sin[x]/2 - Sin[3*x]/6
  {
    const IntegrationResult r = integrar("sin(x)*sin(2*x)");
    // §15: candidato proposto mas oráculo rejeitou as 3 pernas => NotProven (não NotSupported).
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotProven,
        "[BUG-INT-23] trig036: candidato sem prova do oráculo => NotProven (§15)");
  }
  // [BUG-INT-24] trig039 — produto de angles multiplos — produto-soma elementar
  // GT normalizado (WolframScript): Cos[x]/2 - Cos[3*x]/6
  {
    const IntegrationResult r = integrar("sin(x)*cos(2*x)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotProven,
        "[BUG-INT-24] trig039: candidato sem prova do oráculo => NotProven (§15)");
  }
  // [BUG-INT-25] trig043 — tan^3 — reducao via sec^2-1
  // GT normalizado (WolframScript): Log[Cos[x]] + Sec[x]^2/2
  {
    const IntegrationResult r = integrar("tan(x)^3");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-25] trig043: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-26] trig044 — sec^3/csc^3 — reducoes classicas (alta dificuldade)
  // GT normalizado (WolframScript): (-Log[Cos[x/2] - Sin[x/2]] + Log[Cos[x/2] + Sin[x/2]] + Sec[x]*Tan[x])/2
  {
    const IntegrationResult r = integrar("(1/cos(x))^3");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-26] trig044: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-27] trig045 — sec^3/csc^3 — reducoes classicas (alta dificuldade)
  // GT normalizado (WolframScript): -1/8*Csc[x/2]^2 - Log[Cos[x/2]]/2 + Log[Sin[x/2]]/2 + Sec[x/2]^2/8
  {
    const IntegrationResult r = integrar("(1/sin(x))^3");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-27] trig045: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-28] trig047 — FIXADO (campanha-int grupo 4): ∫cos^5 via U5; mesma piragráfica
  // espelho do grupo destrava a prova (simetria com sin^5).
  // GT normalizado (WolframScript): (5*Sin[x])/8 + (5*Sin[3*x])/48 + Sin[5*x]/80 (forma equivalente exata)
  {
    const IntegrationResult r = integrar("cos(x)^5");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-28] trig047: cos(x)^5 agora FECHA (simetria com sin^5 restaurada)");
    check(residuo_provado("cos(x)^5"),
          "[BUG-INT-28] trig047: prova de resíduo d/dx(F)-cos^5≡0 (piragráfica espelho)");
  }
  // [BUG-INT-29] trig049 — produto de angles multiplos — produto-soma elementar
  // GT normalizado (WolframScript): Cos[x]/4 - Cos[3*x]/6 + Cos[5*x]/20
  {
    const IntegrationResult r = integrar("sin(x)^2*sin(3*x)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotProven,
        "[BUG-INT-29] trig049: candidato sem prova do oráculo => NotProven (§15)");
  }
  // [BUG-INT-30] trig050 — produto de angles multiplos — produto-soma elementar
  // GT normalizado (WolframScript): x/4 + Sin[2*x]/4 + Sin[4*x]/16
  {
    const IntegrationResult r = integrar("cos(x)^2*cos(2*x)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-30] trig050: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-31] trig052 — 1/(1+sen^2) — substituicao t=tan xclassica
  // GT normalizado (WolframScript): ArcTan[Sqrt[2]*Tan[x]]/Sqrt[2]
  {
    const IntegrationResult r = integrar("1/(sin(x)^2+1)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-31] trig052: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
}

// ---------------------------------------------------------------------------
// Familia trigonometricas inversas e formas circulares.
// ---------------------------------------------------------------------------
void campanha_inv_passa() {
  static const Caso casos[] = {
    {"inv001", "arcsin(x)"},
    {"inv002", "arctan(x)"},
    {"inv003", "arccos(x)"},
    {"inv004", "1/sqrt(1-x^2)"},
    {"inv006", "2/sqrt(1-x^2)"},
    {"inv007", "x/sqrt(1-x^2)"},
    {"inv008", "x/sqrt(9-x^2)"},
    {"inv011", "x*sqrt(1-x^2)"},
    {"inv013", "1/sqrt(x^2+1)"},
    {"inv014", "x/sqrt(x^2+1)"},
    {"inv015", "x*sqrt(x^2+1)"},
    {"inv017", "1/sqrt(x^2-1)"},
    {"inv018", "x/sqrt(x^2-1)"},
    {"inv019", "x*sqrt(x^2-1)"},
    {"inv021", "x*arctan(x)"},
    {"inv022", "x^2*arctan(x)"},
    {"inv023", "arcsin(x)^2"},
    {"inv025", "arctan(2*x)"},
    {"inv026", "1/(x^2-6*x+13)"},
    {"inv027", "arccos(3*x)"},
  };
  group("campanha_inv_passa");
  for (const Caso& c : casos) checa_passa(c);
}

void campanha_inv_bugs() {
  group("campanha_inv_bugs");
  // [BUG-INT-32] inv005 — FIXADO (campanha-int grupo 1): 1/√(a²-x²) → arcsin(x/a); a linha
  // asin-form já propunha arcsin(x/3) mas o oráculo não provava (bases √(1-x²/9) vs √(9-x²) são
  // proporcionais por 1/9 — absorção de base na perna de radicais do provador destrava a prova).
  // GT normalizado (WolframScript): ArcSin[x/3]
  {
    const IntegrationResult r = integrar("1/sqrt(9-x^2)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-32] inv005: 1/sqrt(9-x^2) agora FECHA (arcsin(x/3))");
    check(residuo_provado("1/sqrt(9-x^2)"),
          "[BUG-INT-32] inv005: prova de resíduo d/dx(arcsin(x/3))-1/sqrt(9-x^2)≡0");
  }
  // [BUG-INT-33] inv009 — sqrt(a^2-x^2) direta — forma de circulo
  // GT normalizado (WolframScript): (x*Sqrt[1 - x^2] + ArcSin[x])/2
  {
    const IntegrationResult r = integrar("sqrt(1-x^2)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-33] inv009: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-34] inv010 — sqrt(a^2-x^2) direta — forma de circulo
  // GT normalizado (WolframScript): (x*Sqrt[4 - x^2])/2 + 2*ArcSin[x/2]
  {
    const IntegrationResult r = integrar("sqrt(4-x^2)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-34] inv010: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-35] inv012 — x^2/sqrt(1-x^2) — reducao clasica (G&R 2.263/2.83 residuo)
  // GT normalizado (WolframScript): -1/2*(x*Sqrt[1 - x^2]) + ArcSin[x]/2
  // FECHADO por row_xn_sqrt_quadratic (recorrencia I_m); pin agora Closed.
  // REVIEW(defect)[LIKELY]: inv012 -> only resolved()+Closed checked, unlike neighbouring fixed pins with residuo_provado; a wrong primitive would pass; expected residuo_provado("x^2/sqrt(1-x^2)").
  {
    const IntegrationResult r = integrar("x^2/sqrt(1-x^2)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
        "[BUG-INT-35] inv012: x^2/sqrt(1-x^2) => Closed (G&R 2.831 residuo)");
  }
  // [BUG-INT-36] inv016 — x^2*sqrt(x^2+1) — reducao classica
  // GT normalizado (WolframScript): (Sqrt[1 + x^2]*(x + 2*x^3) - ArcSinh[x])/8
  {
    const IntegrationResult r = integrar("x^2*sqrt(x^2+1)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-36] inv016: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-37] inv020 — x*arcsen(x) — partes classico (G&R 2.831)
  // GT normalizado (WolframScript): (x*Sqrt[1 - x^2] + (-1 + 2*x^2)*ArcSin[x])/4
  // FECHADO por row_xn_arcsin; pin agora Closed.
  // REVIEW(defect)[LIKELY]: inv020 -> only resolved()+Closed checked, no residuo_provado; expected residual proof for the claimed antiderivative.
  {
    const IntegrationResult r = integrar("x*arcsin(x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
        "[BUG-INT-37] inv020: x*arcsin(x) => Closed (G&R 2.831)");
  }
}

// ---------------------------------------------------------------------------
// Familia logaritmos.
// ---------------------------------------------------------------------------
void campanha_log_passa() {
  static const Caso casos[] = {
    {"log001", "log(x)"},
    {"log002", "log(2*x)"},
    {"log003", "log(x+1)"},
    {"log004", "log(3*x+2)"},
    {"log005", "log(x)/x"},
    {"log006", "log(x)^2/x"},
    {"log007", "log(x)^3/x"},
    {"log008", "log(x)^2"},
    {"log009", "x*log(x)"},
    {"log010", "x^2*log(x)"},
    {"log011", "1/(x*log(x))"},
    {"log012", "log(x^2)"},
    {"log014", "log(1+x)"},
  };
  group("campanha_log_passa");
  for (const Caso& c : casos) checa_passa(c);
}

void campanha_log_bugs() {
  group("campanha_log_bugs");
  // [BUG-INT-38] log013 — x*log(x^2) — linearidade/fold de coeficiente
  // GT normalizado (WolframScript): -1/2*x^2 + (x^2*Log[x^2])/2
  {
    const IntegrationResult r = integrar("x*log(x^2)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-38] log013: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [FIXED-BUG-INT-39] log015 — log(x)/x^n: partes LIATE com rank de monômio x^{-2}
  // (dv viável mesmo com expoente negativo). GT: -x^(-1) - Log[x]/x
  {
    const IntegrationResult r = integrar("log(x)/x^2");
    check(r.status == IntegrationStatus::Closed && r.resolved(),
          "[FIXED-BUG-INT-39] log015: log(x)/x^2 fecha como Closed");
    check_dump(r.value, "add(add(mul(-1,log(x),pow(x,-1)),mul(-1,pow(x,-1))),C)",
               "[FIXED-BUG-INT-39] log015: primitiva = -(1+log x)/x (GT WolframScript)");
  }
  // [FIXED-BUG-INT-40] log016 — log(x)/x^n: GT -1/4*1/x^2 - Log[x]/(2*x^2)
  {
    const IntegrationResult r = integrar("log(x)/x^3");
    check(r.status == IntegrationStatus::Closed && r.resolved(),
          "[FIXED-BUG-INT-40] log016: log(x)/x^3 fecha como Closed");
    check_dump(r.value, "add(add(mul(-1/2,log(x),pow(x,-2)),mul(-1/4,pow(x,-2))),C)",
               "[FIXED-BUG-INT-40] log016: primitiva = -(log x)/2x^2 - 1/4x^2 (GT WolframScript)");
  }
}

// ---------------------------------------------------------------------------
// Familia mistas por partes (x e^x, x sen x, e^x sen x...).
// ---------------------------------------------------------------------------
void campanha_mix_passa() {
  static const Caso casos[] = {
    {"mix001", "x*exp(x)"},
    {"mix002", "x*exp(-x)"},
    {"mix003", "x^2*exp(x)"},
    {"mix004", "x*exp(2*x)"},
    {"mix005", "x*exp(-3*x)"},
    {"mix006", "x*sin(x)"},
    {"mix007", "x*cos(x)"},
    {"mix008", "x^2*sin(x)"},
    {"mix009", "x^2*cos(x)"},
    {"mix010", "exp(x)*sin(x)"},
    {"mix011", "exp(x)*cos(x)"},
    {"mix012", "exp(2*x)*sin(3*x)"},
    {"mix013", "exp(-x)*sin(x)"},
    {"mix014", "exp(-x)*cos(x)"},
    {"mix015", "x^2*exp(-x)"},
    {"mix016", "x*sin(2*x)"},
    {"mix017", "x*cos(3*x)"},
    {"mix018", "x^3*exp(x)"},
    {"mix019", "x*sin(x)*cos(x)"},
    {"mix020", "exp(x)*(sin(x)+cos(x))"},
    {"mix021", "(x+1)*exp(x)"},
    {"mix022", "x^2*exp(2*x)"},
    {"mix023", "sin(2*x)*exp(x)"},
    {"mix024", "cos(x)*exp(-2*x)"},
    {"mix025", "x*cos(2*x)"},
    {"mix026", "x^2*exp(-2*x)"},
    {"mix027", "sin(x)*exp(3*x)"},
  };
  group("campanha_mix_passa");
  for (const Caso& c : casos) checa_passa(c);
}

void campanha_mix_bugs() {
  group("campanha_mix_bugs");
}

// ---------------------------------------------------------------------------
// Familia radicais sqrt(ax+b), sqrt(a^2-x^2) etc. (G&R 2.2xx).
// ---------------------------------------------------------------------------
void campanha_rad_passa() {
  static const Caso casos[] = {
    {"rad002", "x^2/sqrt(x+1)"},
    {"rad004", "x/sqrt(2*x+1)"},
    {"rad005", "x^2/sqrt(2*x+1)"},
    {"rad010", "1/sqrt(x^2+4)"},
    {"rad011", "x*sqrt(4+x^2)"},
    {"rad012", "x/sqrt(x^2-4)"},
    {"rad013", "x*sqrt(x^2-4)"},
    {"rad014", "(x+1)/sqrt(x^2-1)"},
    {"rad016", "x*sqrt(9-x^2)"},
    {"rad020", "(2*x+3)/sqrt(x+1)"},
    {"rad021", "sqrt(x+1)*(x+2)"},
    {"rad023", "x*sqrt(1-x)"},
    {"rad024", "1/sqrt(2*x+3)"},
  };
  group("campanha_rad_passa");
  for (const Caso& c : casos) checa_passa(c);
}

void campanha_rad_bugs() {
  group("campanha_rad_bugs");
  // [BUG-INT-41] rad001 — forma artanh de G&R 2.26x (sqrt(ax+b) sobre x)
  // GT normalizado (WolframScript): 2*Sqrt[1 + x] - 2*ArcTanh[Sqrt[1 + x]]
  {
    const IntegrationResult r = integrar("sqrt(x+1)/x");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-41] rad001: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-42] rad003 — FIXADO (campanha-int grupo 6): ∫dx/(x·√(x+c)) com c quadrado-perfeito
  // racional → (1/r)·log((s−r)/(s+r)), s=√(x+c), r=√c exato (G&R 2.263; raiz irracional segue
  // ausência honesta). MEDIDO antes: forma log confirmada pelo oráculo (evidence/bugint/g6_probe).
  // GT normalizado (WolframScript): -2*ArcTanh[Sqrt[1 + x]] (forma equivalente exata em log)
  {
    const IntegrationResult r = integrar("1/(x*sqrt(x+1))");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-42] rad003: 1/(x*sqrt(x+1)) agora FECHA (forma log de G&R 2.263)");
    check(residuo_provado("1/(x*sqrt(x+1))"),
          "[BUG-INT-42] rad003: prova de resíduo d/dx(F)-1/(x√(x+1))≡0");
  }
  // [BUG-INT-43] rad006 — produto de radicais lineares — G&R 2.2xx
  // GT normalizado (WolframScript): (Sqrt[x/(1 + x)]*(Sqrt[x]*(1 + x) - Sqrt[1 + x]*ArcSinh[Sqrt[x]]))/Sqrt[x]
  {
    const IntegrationResult r = integrar("sqrt(x)/sqrt(x+1)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-43] rad006: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-44] rad007 — sqrt(a+x^2) direta — G&R 2.26x
  // GT normalizado (WolframScript): (x*Sqrt[1 + x^2] + ArcSinh[x])/2
  {
    const IntegrationResult r = integrar("sqrt(1+x^2)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-44] rad007: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-45] rad008 — sqrt(x^2-a^2) com forma log — G&R 2.26x
  // GT normalizado (WolframScript): (x*Sqrt[-1 + x^2])/2 - Log[x + Sqrt[-1 + x^2]]/2
  {
    const IntegrationResult r = integrar("sqrt(x^2-1)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-45] rad008: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-46] rad009 — sqrt(a+x^2) direta — G&R 2.26x
  // GT normalizado (WolframScript): (x*Sqrt[4 + x^2])/2 + 2*ArcSinh[x/2]
  {
    const IntegrationResult r = integrar("sqrt(4+x^2)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-46] rad009: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-47] rad015 — x^2/sqrt(a^2-x^2) — reducao (a=2)
  // GT normalizado (WolframScript): -1/2*(x*Sqrt[4 - x^2]) + 2*ArcSin[x/2]
  // FECHADO por row_xn_sqrt_quadratic; pin agora Closed.
  // REVIEW(defect)[LIKELY]: rad015 -> only resolved()+Closed checked, no residuo_provado; expected residual proof for the claimed antiderivative.
  {
    const IntegrationResult r = integrar("x^2/sqrt(4-x^2)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
        "[BUG-INT-47] rad015: x^2/sqrt(4-x^2) => Closed (recorrencia a^2-x^2)");
  }
  // [BUG-INT-48] rad017 — 1/(x^2 sqrt(x^2-1)) = sqrt(x^2-1)/x — simples!
  // GT normalizado (WolframScript): Sqrt[-1 + x^2]/x
  {
    const IntegrationResult r = integrar("1/(x^2*sqrt(x^2-1))");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-48] rad017: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-49] rad018 — FIXADO (campanha-int grupo 6): ∫dx/(x√(x²−1)) = atan(√(x²−1))
  // (fatia MÔNICA arcsec de G&R 2.27x, precedente SQ-CIRCLE para slices fail-closed monônicos).
  // MEDIDO antes: confirma=1 (família única √(x²−1) nos dois lados — evidence/bugint/g6_probe).
  // GT normalizado (WolframScript): ArcTan[Sqrt[-1 + x^2]]
  {
    const IntegrationResult r = integrar("1/(x*sqrt(x^2-1))");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-49] rad018: 1/(x*sqrt(x^2-1)) agora FECHA (atan(√(x²−1)))");
    check(residuo_provado("1/(x*sqrt(x^2-1))"),
          "[BUG-INT-49] rad018: prova de resíduo d/dx(atan√(x²−1))-1/(x√(x²−1))≡0");
  }
  // [BUG-INT-50] rad019 — produto de radicais lineares — G&R 2.2xx
  // GT normalizado (WolframScript): (Sqrt[x]*Sqrt[3 + x]*(3 + 2*x) - 9*ArcSinh[Sqrt[x]/Sqrt[3]])/(2*Sqrt[2])
  {
    const IntegrationResult r = integrar("sqrt(2*x)*sqrt(x+3)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-50] rad019: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-51] rad022 — x^3/sqrt(x^2+1) — substitucao direta (u=x^2+1)
  // GT normalizado (WolframScript): ((-2 + x^2)*Sqrt[1 + x^2])/3
  {
    const IntegrationResult r = integrar("x^3/sqrt(x^2+1)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-51] rad022: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-52] rad025 — produto de radicais lineares — G&R 2.2xx
  // GT normalizado (WolframScript): ((10 + 9*x + 2*x^2)/Sqrt[(2 + x)/(3 + x)] - ArcSinh[Sqrt[2 + x]])/4
  {
    const IntegrationResult r = integrar("pow(x+2,1/2)*pow(x+3,1/2)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-52] rad025: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-53] rad026 — produto de radicais lineares — G&R 2.2xx
  // GT normalizado (WolframScript): (Sqrt[-((-1 + x)*x)]*(-1 + 2*x) - ArcSin[Sqrt[1 - x]])/4
  {
    const IntegrationResult r = integrar("sqrt(x)*sqrt(1-x)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-53] rad026: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-54] rad027 — x^2*sqrt(x^2-1) — reducao
  // GT normalizado (WolframScript): (x*Sqrt[-1 + x^2]*(-1 + 2*x^2) - Log[x + Sqrt[-1 + x^2]])/8
  {
    const IntegrationResult r = integrar("x^2*sqrt(x^2-1)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-54] rad027: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
}

// ---------------------------------------------------------------------------
// Familia hiperbolicas.
// ---------------------------------------------------------------------------
void campanha_hyp_passa() {
  static const Caso casos[] = {
    {"hyp001", "sinh(x)"},
    {"hyp002", "cosh(x)"},
    {"hyp003", "tanh(x)"},
    {"hyp005", "1/cosh(x)^2"},
    {"hyp006", "tanh(x)^2"},
    {"hyp007", "cosh(x)^2"},
    {"hyp008", "sinh(x)^2"},
    {"hyp009", "sinh(x)*cosh(x)"},
    {"hyp010", "sinh(x)^2*cosh(x)"},
    {"hyp011", "cosh(x)^2*sinh(x)"},
    {"hyp012", "sinh(2*x)"},
    {"hyp013", "cosh(3*x)"},
    {"hyp016", "x*sinh(x)"},
    {"hyp017", "x*cosh(x)"},
    {"hyp018", "exp(x)*sinh(x)"},
    {"hyp019", "exp(x)*cosh(x)"},
    {"hyp020", "sinh(x)^4"},
    {"hyp021", "tanh(x)/cosh(x)^2"},
    {"hyp022", "cosh(x)^3"},
  };
  group("campanha_hyp_passa");
  for (const Caso& c : casos) checa_passa(c);
}

void campanha_hyp_bugs() {
  group("campanha_hyp_bugs");
  // [BUG-INT-55] hyp004 — FIXADO (campanha-int grupo 4; RE-FECHADO pela arquitetura-int §3 do
  // dono): ∫coth = log(sinh) por SUBSTITUIÇÃO/DEFINIÇÃO — açúcar definicional pow(tanh,-1) ≡
  // cosh·sinh^{-1} + row_log_ratio vigente (f'/f = log). NENHUMA regra específica: as composições
  // escaladas do dono abaixo provam generalidade do mecanismo.
  // GT normalizado (WolframScript): Log[Sinh[x]]
  {
    const IntegrationResult r = integrar("1/tanh(x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-55] hyp004: 1/tanh(x) FECHA via mecanismo geral (definição + f'/f)");
    check(residuo_provado("1/tanh(x)"),
          "[BUG-INT-55] hyp004: prova de resíduo d/dx(log sinh)-1/tanh≡0");
  }
  // [BUG-INT-56] hyp014 — sech — FIXADO (KF-2): ∫1/cosh(x) = 2·arctan(e^x)+C
  // (row_sech + lei de expoentes prova-side exp(c·t)->exp(t)^c em power_basis_equal,
  // tentativa D; forma equivalente a 2*ArcTan[Tanh[x/2]] até constante).
  // GT normalizado (WolframScript): 2*ArcTan[Tanh[x/2]]
  {
    const IntegrationResult r = integrar("1/cosh(x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-56] hyp014: 1/cosh(x) FECHA (2*arctan(e^x)+C; KF-2)");
    check(residuo_provado("1/cosh(x)"),
          "[BUG-INT-56] hyp014: prova de resíduo d/dx(2*arctan(e^x))-1/cosh(x)≡0 "
          "(lei de expoentes e^x·e^-x=1 no oráculo)");
    const auto primitiva = [](const char* dsl) {
      const IntegrationResult rr = integrar(dsl);
      return (rr.resolved() && rr.status == IntegrationStatus::Closed) ? rr.value : Expression{};
    };
    check_dump(primitiva("1/cosh(x)"), "add(mul(2,arctan(exp(x))),C)",
               "[BUG-INT-56] hyp014: forma pública 2*arctan(e^x)+C");
    check(residuo_provado("cosh(x)^(-1)"),
          "[BUG-INT-56] hyp014: forma-canônica cosh(x)^(-1) fecha pela mesma rota");
  }
  // [BUG-INT-57] hyp015 — tanh^3 — reducao via sech^2
  // GT normalizado (WolframScript): Log[Cosh[x]] + Sech[x]^2/2
  {
    const IntegrationResult r = integrar("tanh(x)^3");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-57] hyp015: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
}

// ---------------------------------------------------------------------------
// Familia parametricas com hipoteses a>0.
// ---------------------------------------------------------------------------
void campanha_par_passa() {
  // par002 sob as hipóteses paramétricas (a>0, a e x reais), como par001/par009:
  // 1/(x^2-a^2) fecha também sem elas, logo o pin precisa do canal com hipóteses
  // para exercitar a dependência declarada (não só o fechamento acidental).
  static const Caso casos[] = {
    {"par002", "1/(x^2-a^2)"},
  };
  group("campanha_par_passa");
  for (const Caso& c : casos) checa_passa_param(c);
}

void campanha_par_bugs() {
  group("campanha_par_bugs");
  // [BUG-INT-58] par001 — FIXADO (campanha-int grupo 6): 1/(x²+a²) com a>0 DECLARADO →
  // atan(x/a)/a; perna NOVA row_atan_declared_square consome o canal de hipoteses (o gate
  // options-domain do DEC-29 permanece intacto). MEDIDO antes (evidence/bugint/g6_probe: confirma=1).
  // GT normalizado (WolframScript): ArcTan[x/a]/a
  {
    const IntegrationResult r = integrar_param("1/(x^2+a^2)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-58] par001: 1/(x^2+a^2) agora FECHA sob a>0 declarado (atan(x/a)/a)");
    check(residuo_provado_param("1/(x^2+a^2)"),
          "[BUG-INT-58] par001: prova de resíduo d/dx(atan(x/a)/a)-1/(x^2+a^2)≡0");
  }
  // [BUG-INT-59] par003 — FIXADO (campanha-int grupo 6): pow(a,x) com a>0 DECLARADO →
  // a^x/log(a); row_pow_base_a generalizada à base simbólica positivamente declarada.
  // GT normalizado (WolframScript): a^x/Log[a]
  {
    const IntegrationResult r = integrar_param("pow(a,x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-59] par003: pow(a,x) agora FECHA sob a>0 declarado (a^x/log a)");
    check(residuo_provado_param("pow(a,x)"),
          "[BUG-INT-59] par003: prova de resíduo d/dx(a^x/log a)-a^x≡0");
  }
  // [BUG-INT-60] par004 — FIXADO (campanha-int grupo 6): exp(a*x) → e^(ax)/a (jacobiana paramétrica)
  // GT normalizado (WolframScript): E^(a*x)/a
  {
    const IntegrationResult r = integrar_param("exp(a*x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-60] exp(a*x) agora FECHA (primitiva/jacobiana paramétrica)");
    check(residuo_provado_param("exp(a*x)"),
          "[BUG-INT-60] par004: prova de resíduo d/dx(e^(ax)/a)-e^(ax)≡0");
  }
  // [BUG-INT-61] par005 — FIXADO (campanha-int grupo 6): (ax+b)^n paramétrico n≠−1 → u^(n+1)/((n+1)a)
  // GT normalizado (WolframScript): (b + a*x)^3/(3*a)
  {
    const IntegrationResult r = integrar_param("(a*x+b)^2");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-61] (a*x+b)^2 agora FECHA ((ax+b)^3/(3a))");
    check(residuo_provado_param("(a*x+b)^2"),
          "[BUG-INT-61] par005: prova de resíduo d/dx((ax+b)^3/(3a))-(ax+b)^2≡0");
  }
  // [BUG-INT-62] par006 — parametrico: recusa TIPADA quadratic_rule_absent com a>0 declarado
  // GT normalizado (WolframScript): ArcTan[x/Sqrt[a^2 - x^2]]
  {
    const IntegrationResult r = integrar_param("1/sqrt(a^2-x^2)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported && r.refusal == IntegrationRefusal::QuadraticRuleAbsent,
        "[BUG-INT-62] par006: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-63] par007 — FIXADO (campanha-int grupo 6): pow(a*x+b,1/2) → 2(ax+b)^(3/2)/(3a)
  // GT normalizado (WolframScript): (2*(b + a*x)^(3/2))/(3*a)
  {
    const IntegrationResult r = integrar_param("pow(a*x+b,1/2)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-63] pow(a*x+b,1/2) agora FECHA (regra da potência paramétrica)");
    check(residuo_provado_param("pow(a*x+b,1/2)"),
          "[BUG-INT-63] par007: prova de resíduo d/dx(2(ax+b)^(3/2)/(3a))-(ax+b)^(1/2)≡0");
  }
  // [BUG-INT-64] par008 — parametrico sob hipoteses a>0/x real — linha de regra ausente
  // GT normalizado (WolframScript): (E^(a*x)*(-1 + a*x))/a^2
  {
    const IntegrationResult r = integrar_param("x*exp(a*x)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-64] par008: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-65] par009 — FIXADO (campanha-int grupo 6): 1/(a²+x²) com a>0 declarado → atan(x/a)/a
  // GT normalizado (WolframScript): ArcTan[x/a]/a
  {
    const IntegrationResult r = integrar_param("1/(a^2+x^2)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-65] par009: 1/(a^2+x^2) agora FECHA sob a>0 declarado (atan(x/a)/a)");
    check(residuo_provado_param("1/(a^2+x^2)"),
          "[BUG-INT-65] par009: prova de resíduo d/dx(atan(x/a)/a)-1/(a^2+x^2)≡0");
  }
  // [BUG-INT-66] par010 — FIXADO (campanha-int grupo 6): sin(a*x) → -cos(ax)/a (jacobiana paramétrica)
  // GT normalizado (WolframScript): -(Cos[a*x]/a)
  {
    const IntegrationResult r = integrar_param("sin(a*x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[BUG-INT-66] par010: sin(a*x) agora FECHA (-cos(ax)/a)");
    check(residuo_provado_param("sin(a*x)"),
          "[BUG-INT-66] par010: prova de resíduo d/dx(-cos(ax)/a)-sin(ax)≡0");
  }
}

// ---------------------------------------------------------------------------
// Bloco TODO da campanha — funcoes NAO elementares / fora do escopo legitimo.
// Conforme decisao do dono, ficam COMENTADOS (nao assertados): a recusa atual
// (Unevaluated/NotSupported) é honesta e estas formas pertencem a um estágio
// futuro com funções especiais próprias (Si/Ci/li/Erfi/Fresnel/elípticas/
// hipergeométricas/PolyLog).
// ---------------------------------------------------------------------------
// [TODO-INT-01] inv024  Integrate(arctan(x)^2, x) — GT contem PolyLog[2,...]: nao elementar propria (dilogaritmo) — fora do catalogo
// [TODO-INT-02] log017  Integrate(1/log(x), x) — GT = LogIntegral[x]: integral logaritmica, funcao especial propria
// [TODO-INT-03] log018  Integrate(log(sin(x)), x) — GT contem PolyLog/Clausius: nao elementar propria
// [TODO-INT-04] nel002  Integrate(exp(x^2), x) — GT = Erfi[x]: funcao especial imaginary-erf — fora do escopo
// [TODO-INT-05] nel003  Integrate(sin(x)/x, x) — GT = SinIntegral[x]: integral senoidal, funcao especial propria
// [TODO-INT-06] nel004  Integrate(cos(x)/x, x) — GT = CosIntegral[x]: integral cosenoidal, funcao especial propria
// [TODO-INT-07] nel005  Integrate(1/log(x), x) — GT = LogIntegral[x] (alias de log017 sob outra forma)
// [TODO-INT-08] nel006  Integrate(sqrt(sin(x)), x) — GT = EllipticE: integral eliptica — fora do escopo declarada (G&R 2.5xx)
// [TODO-INT-09] nel007  Integrate(sqrt(1+x^4), x) — GT = EllipticF/hipergeometrica: eliptica propria
// [TODO-INT-10] nel008  Integrate(sin(x^2), x) — GT = FresnelS: integral de Fresnel — fora do escopo
// [TODO-INT-11] nel009  Integrate(1/sqrt(1-x^4), x) — GT = EllipticF (lemniscatica): eliptica propria
// [TODO-INT-12] nel010  Integrate(x*tan(x), x) — GT contem PolyLog complexo: nao elementar propria
// [TODO-INT-13] nel011  Integrate(tan(x)/x, x) — O proprio GT fica AVALIADA no Mathematica — nem o oráculo fecha
// [TODO-INT-14] nel012  Integrate(sqrt(x^3+1), x) — GT = Hypergeometric2F1: hipergeometrica — fora do catalogo
// [TODO-INT-15] nel013  Integrate(exp(sin(x)), x) — O proprio GT fica AVALIADA no Mathematica — nem o oráculo fecha
// [TODO-INT-16] nel014  Integrate(1/sqrt(x^3-1), x) — GT = Hypergeometric2F1: hipergeometrica — fora do catalogo
// [TODO-INT-17] nel015  Integrate(x/sqrt(1-x^3), x) — GT = Hypergeometric2F1: hipergeometrica — fora do catalogo
// [TODO-INT-18] nel016  Integrate(pow(x,x), x) — x^x: fora do catalogo elementar da lib (sem fabrica/parser) e sem primitiva elementar

// Âncoras de profundidade: re-verificação por derivação estrutural (d/dx(F)-f ≡ 0),
// uma por família coberta — contrato independente do GT externo (M1).
void campanha_ancoras_derivacao() {
  group("campanha_ancoras_derivacao");
  check(residuo_zero_estrutural("x"), "ancora pol001: d/dx(x^2/2) = x (zero canonico)");
  check(residuo_zero_estrutural("1/(x^2+1)"), "ancora rat009: d/dx(arctan x) = 1/(x^2+1)");
  check(residuo_zero_estrutural("1/(x^2+2*x+5)"), "ancora rat018: quadratico irredutivel monico fecha");
  check(residuo_zero_estrutural("exp(2*x)"), "ancora exp003: d/dx(e^{2x}/2) = e^{2x}");
  check(residuo_zero_estrutural("sin(x)"), "ancora trig001: d/dx(-cos x) = sin x");
  check(residuo_zero_estrutural("arctan(x)"), "ancora inv002: primitiva de arctan por partes fecha");
  check(residuo_zero_estrutural("log(x)/x"), "ancora log005: d/dx(log^2(x)/2) = log(x)/x");
  check(residuo_zero_estrutural("x*exp(x)"), "ancora mix001: partes classico x*e^x fecha");
  check(residuo_zero_estrutural("x*sqrt(4+x^2)"), "ancora rad011: radical por substituicao fecha");
  check(residuo_zero_estrutural("sinh(x)"), "ancora hyp001: d/dx(cosh x) = sinh x");
  /* [arquitetura-int/casos-extra-do-dono] As composições ESCALADAS provam que o mecanismo geral
   * (açúcar definicional pow(tanh,-1) ≡ cosh·sinh^{-1} + row_log_ratio f'/f) NÃO é casuístico:
   * fecham SEM nenhuma regra específica nova — cada uma com prova de resíduo d/dx(F)-f≡0. */
  check(residuo_provado("3*tanh(3*x)^(-1)"),
        "arq-coth-composicao: ∫3coth(3x)dx = log(sinh(3x)) — sem regra nova (mecanismo geral)");
  check(residuo_provado("cosh(5*x)/sinh(5*x)"),
        "arq-coth-composicao: ∫cosh(5x)/sinh(5x)dx = log(sinh(5x))/5 — sem regra nova");
  // nel001 (e^{-x^2} = sqrt(pi)/2*erf x) NAO entra aqui: o resíduo exige canonicizar
  // sqrt(pi)/sqrt(pi)=1, prova numérica na campanha (host stdlib), não estrutural.
}

/* [EXEC-fusao-row/RED] Pins de caracterização da fusão das row_* (plano §14.3 do ledger,
 * ordenado pelo dono: passos 1️⃣+2️⃣). Estes pins documentam o ESTADO INTERMEDIÁRIO DESEJADO:
 * FALHAM antes da remoção física (a via específica ainda publica a forma antiga) e passam depois
 * (closure_antiderivative/mecanismos gerais assumem). Cada re-pin foi PROVADO equivalente até
 * constante ANTES de ser pinado — dupla prova em evidence/exec_row/equiv_probe.cpp (D(P_new−P_old)≡0
 * estrutural E confirms_antiderivative das duas formas para o mesmo f): nada silencioso.
 * Cobertura de FECHAMENTO dos mesmos casos permanece nos pins antigos (rat bugs, ancoras).
 * Os pins da trinceta (passo 2️⃣) entraram na fase RED deste passo (snapshot de origem em
 * evidence/exec_row/step2_pins_snippet.cpp). */
void campanha_fusao_row_repin()
{
  group("campanha_fusao_row_repin");
  // Primitiva canônica do caso (Expressão nula quando não fecha — o dump então falha alto).
  const auto primitiva = [](const char* dsl) {
    const IntegrationResult r = integrar(dsl);
    return (r.resolved() && r.status == IntegrationStatus::Closed) ? r.value : Expression{};
  };
  // --- passo 1: família atan 5-em-1 (formas novas medidas na variante atanfuse da auditoria) ---
  check_dump(primitiva("1/(x^2+x+1)"),
             "add(mul(2,pow(3,-1/2),arctan(mul(2,pow(3,-1/2),add(1/2,x)))),C)",
             "fusao-atan/rat017: forma pós-fusão (equivalente-até-constante provado: D(diff)=0 + dupla confirmação do oráculo)");
  check_dump(primitiva("1/(2*x^2-x+3)"),
             "add(mul(2,pow(23,-1/2),arctan(mul(4,pow(23,-1/2),add(-1/4,x)))),C)",
             "fusao-atan/rat019: forma pós-fusão (equivalente-até-constante provado)");
  check_dump(primitiva("1/(3*x^2+6*x+10)"),
             "add(mul(2,pow(84,-1/2),arctan(mul(6,pow(84,-1/2),add(1,x)))),C)",
             "fusao-atan/rat020: forma pós-fusão (equivalente-até-constante provado)");
  check_dump(primitiva("1/(x^2+2*x+5)"),
             "add(mul(1/2,arctan(mul(1/2,add(1,x)))),C)",
             "fusao-atan/rat018: forma pós-fusão (equivalente-até-constante provado)");
  check_dump(primitiva("1/(x^2-6*x+13)"),
             "add(mul(1/2,arctan(mul(1/2,add(-3,x)))),C)",
             "fusao-atan/inv026: forma pós-fusão (equivalente-até-constante provado)");

  // --- passo 2: trinceta circle/fnparlin/logratio (formas novas medidas na variante trifuse) ---
  check_dump(primitiva("1/(2*x+1)"),
             "add(mul(1/2,log(abs(add(1/2,x)))),C)",
             "fusao-trinceta/rat004: forma pós-fusão (½log|2x+1|−½log|x+½|=const: D(diff)=0 provado; log|·|)");
  check_dump(primitiva("1/(3*x-2)"),
             "add(mul(1/3,log(abs(add(-2/3,x)))),C)",
             "fusao-trinceta/rat005: forma pós-fusão (equivalente-até-constante provado; log|·|)");
  check_dump(primitiva("2*x/(x^2-9)"),
             "add(add(log(abs(add(-3,x))),log(abs(add(3,x)))),C)",
             "fusao-trinceta/rat045: forma pós-fusão log|x²−9|=log|x−3|+log|x+3| até constante (D(diff)=0 provado)");
  check_dump(primitiva("log(3*x+2)"),
             "add(add(mul(log(add(2,mul(3,x))),x),add(mul(-1,x),mul(2/3,log(abs(add(2/3,x)))))),C)",
             "fusao-trinceta/log004: forma pós-fusão (equivalente-até-constante provado; log|·|)");
  // [PRED-SIMPL/make_log_abs] x^2-x+1 é provadamente positivo (discriminante < 0):
  // o segundo log sai SEM Abs; o primeiro (x+1, com zero real) mantém log|·|.
  check_dump(primitiva("x^2/(x^3+1)"),
             "add(add(mul(1/3,log(abs(add(1,x)))),mul(1/3,log(add(1,mul(-1,x),pow(x,2))))),C)",
             "fusao-trinceta/rat038: forma pós-fusão por parciais (x³+1=(x+1)(x²−x+1); D(diff)=0 provado; log|·| só em x+1)");
}

// ---------------------------------------------------------------------------
// [DONO/BUG-COT-SECH] Lote colado do REPL do dono — dois defeitos distintos:
//   D2 [primitiva faltante]: 1/tan(x)=cot(x) tem primitiva elementar log|sin x|+C;
//      ARQUITETURA OBRIGATÓRIA (docs/arbitragem §3 / precedente hyp004-coth_log): fechar
//      pelos MECANISMOS GERAIS — açúcar definicional cos/sin ↔ cot + regra f'/f vigente,
//      NENHUMA regra casuística por identidade. Verificações: portão de resíduo d/dx(F)-f≡0
//      + GT Wolfram medido nesta sessão (evidence/cotgt/gt.wl): Integrate[Cot[x],x]=Log[Sin[x]],
//      Integrate[Sech[x],x]=2*ArcTan[Tanh[x/2]], Integrate[Coth[x],x]=Log[Sinh[x]].
//   D1 [recusa sem nome]: toda recusa imediata carrega literal canônico append-only da
//      matriz de motivos — hoje 'intg(exp(x^2),x)' sai SEM <...> porque classify_primitive_
//      failure devolve IntegrationRefusal::None fora da família quadrática-paramétrica e o
//      adapter só publica qualifier quando refusal != None (medido em symmath_adapter.cpp).
// Pins RED-first: falham ANTES da correção em src/calculus/integrate.cpp.
// ---------------------------------------------------------------------------
void campanha_cot_sech_dono() {
  group("campanha_cot_sech_dono");
  // Primitiva canônica do caso (Expressão nula quando não fecha — o dump então falha alto).
  const auto primitiva = [](const char* dsl) {
    const IntegrationResult r = integrar(dsl);
    return (r.resolved() && r.status == IntegrationStatus::Closed) ? r.value : Expression{};
  };

  // --- D2a: ∫cot via mecanismo geral (definição cot = cos/sin + f'/f vigente) -------------
  // Espelho exato dohyp004/coth_log: o açúcar definicional age na normalização de entrada;
  // a linha f'/f que já existe fecha log(sin x) com condição nonzero(sin(x)) PUBLICADA.
  {
    const IntegrationResult r = integrar("1/tan(x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[DONO/D2a] intg(1/tan(x)) FECHA via mecanismo geral (definição + f'/f); GT: Log[Sin[x]]");
    check(residuo_provado("1/tan(x)"),
          "[DONO/D2a] prova de resíduo d/dx(log sin x)-1/tan x≡0 (portão vigente)");
    check(r.conditions.has_nonzero(sin(symbol("x"))),
          "[DONO/D2a] condição nonzero(sin(x)) publicada junto à primitiva");
  }
  // Forma-canônica pow: tan(x)^(-1) é a MESMA forma estrutural que o parser do produto gera
  // para 1/tan(x) — mesmo caminho, mesma saída.
  check(residuo_provado("tan(x)^(-1)"),
        "[DONO/D2a] tan(x)^(-1) fecha pela mesma rota definicional (forma-canônica Pow)");

  // Lei da casa: decimal EXATO dobra para o inteiro — '1.0/(tan(x))' é o MESMO integrando
  // que 1/tan(x) (medição no REPL do dono; fold exato na borda).
  {
    const IntegrationResult r_dec = integrar("1.0/(tan(x))");
    const IntegrationResult r_int = integrar("1/tan(x)");
    check(r_dec.resolved() && r_dec.status == IntegrationStatus::Closed,
          "[DONO/D2a] intg(1.0/(tan(x))) FECHA — decimal 1.0 dobra para 1 (lei da casa)");
    check(r_dec.resolved() && r_int.resolved()
              && format(r_dec.value) == format(r_int.value),
          "[DONO/D2a] 1.0/(tan(x)) e 1/tan(x) publicam a MESMA primitiva byte-a-byte");
    check(residuo_provado("1.0/(tan(x))"),
          "[DONO/D2a] prova de resíduo na forma decimal do dono");
  }

  // Escala afim SIMPLES herdada sem regra nova (mecanismo geral, como ∫3coth(3x) no coth_log):
  // ∫cot(2x)dx = ½·log(sin 2x)+C; GT Wolfram: Integrate[Cot[2*x],x] = Log[Sin[2*x]]/2.
  {
    check(residuo_provado("1/tan(2*x)"),
          "[DONO/D2a] intg(1/tan(2x)) FECHA sem regra nova — composição afim herda o mecanismo");
    check_dump(primitiva("1/tan(2*x)"),
               "add(mul(1/2,log(abs(sin(mul(2,x))))),C)",
               "[DONO/D2a] forma pública ½·log|sin 2x|+C (espelha arq-coth-composicao; log|·|)");
  }

  // --- Caso (a): REGRESSÃO POSITIVA com decimal exato (coth_log vivo) ----------------------
  // intg(1.0/(tanh(x))) já funciona no REPL do dono; pin de regressão ao lado dos novos.
  {
    const IntegrationResult r = integrar("1.0/(tanh(x))");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[DONO/a] intg(1.0/(tanh(x))) permanece FECHADO log(sinh x)+C (não regredir)");
    check(residuo_provado("1.0/(tanh(x))"),
          "[DONO/a] prova de resíduo d/dx(log sinh)-1/tanh≡0 na forma decimal do dono");
  }

  // --- Caso (c): ∫sech — DESBLOQUEADO (KF-2) ---------------------------------------------------
  // A via (substituição exponencial u=e^(ax+b) + together/apart + machinery arctan) fecha em
  // u (2·arctan(u)+C); o PORTÃO DE PROVA exigia a lei de expoentes exp(x)·exp(-x)=1, ausente
  // dos átomos de canon_rat_functions_equal. Desbloqueio prova-side (power_basis_equal,
  // tentativa D): exp(c·t) -> exp(t)^c nos dois lados definicionais, de modo que
  // d/dx(2·arctan(eˣ)) = 2eˣ/(1+e^{2x}) ≡ 2/(eˣ+e⁻ˣ) = 1/cosh(x) fecha por expoentes
  // inteiros no produto cruzado. row_sech PROPÕE só pow(cosh(x),-1) (argumento == x);
  // argumento afim (1/cosh(2x+1)) segue recusa honesta nesta fatia (pin [BUG-COB-19]).
  // GT Wolfram medido: Integrate[Sech[x],x] = 2*ArcTan[Tanh[x/2]] (=2·arctan(eˣ) até constante).
  {
    const IntegrationResult r = integrar("1/cosh(x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "[DONO/c] intg(1/cosh(x)) FECHA (2*arctan(e^x)+C; KF-2, lei de expoentes)");
    check(residuo_provado("1/cosh(x)"),
          "[DONO/c] prova de resíduo d/dx(2*arctan(e^x))-1/cosh(x)≡0 via lei de expoentes");
    check_dump(primitiva("1/cosh(x)"), "add(mul(2,arctan(exp(x))),C)",
               "[DONO/c] forma pública 2*arctan(e^x)+C");
    // Controle negativo da lei: candidato errado NÃO confirma no oráculo (não é palpite).
    check(!calc_detail::confirms_antiderivative(net::parse_expression("1/cosh(x)"),
                                                 make_mul({number(2), make_fn(FnKind::ArcTan,
                                                              {make_fn(FnKind::Exp,
                                                                       {make_mul({number(2), symbol("x")})})})}),
                                                 symbol("x")),
          "[DONO/c] controle: 2*arctan(e^{2x}) NÃO confirma como primitiva de 1/cosh(x)");
    // Fronteira desta fatia: argumento afim segue recusa nomeada (não estender sem prova).
    const IntegrationResult r_affine = integrar("1/cosh(2*x+1)");
    check(!r_affine.resolved() && r_affine.failure == FailureKind::NotSupported &&
              r_affine.refusal == IntegrationRefusal::NoVerifiedPrimitive,
          "[DONO/c] 1/cosh(2*x+1) segue recusa nomeada no_verified_primitive (argumento afim fora desta fatia)");
  }
  // Variante natural 1/cosh²: já fecha pela row_sech_squared vigente — regressão explícita.
  check(residuo_provado("1/cosh(x)^2"),
        "[DONO/c] variante 1/cosh(x)² segue fechando (tanh x+C; row_sech_squared intacta)");

  // Coth definicional (coso do catálogo futuro coth≡cosh/sinh): já fecha por f'/f — regression.
  check(residuo_provado("cosh(x)/sinh(x)"),
        "[DONO/b] cosh(x)/sinh(x) (=coth definicional) fecha log(sinh x)+C — GT: Log[Sinh[x]]");

  // --- D1: toda recusa imediata carrega o literal canônico append-only ----------------------
  // Causa-raiz pinada: classify_primitive_failure devolvia None fora da família quadrática —
  // a recusa escapava pelo canal FailureKind SEM causa tipada (tela crua do dono).
  {
    // exp(x²) passou a fechar via erfi (G&R 2.15x); o pin do literal canônico
    // usa agora exp(x³), que segue sem primitiva verificável.
    const IntegrationResult r = integrar("exp(x^3)");
    check(!r.resolved() && r.failure == FailureKind::NotSupported
              && r.refusal == IntegrationRefusal::NoVerifiedPrimitive,
          "[DONO/D1] intg(exp(x^3),x) recusa com literal canônico no_verified_primitive "
          "(canal tipado; antes vinha SEM nome)");
    check(std::string(integration_refusal_name(r.refusal)) == "no_verified_primitive",
          "[DONO/D1] o literal publicado é o canônico do enum (ponto único de nome)");
  }
}

// [C-F18] Laplace: tabela sobre polinomios/exponenciais/trig, verificada por integral quando fecha.
void campanha_laplace() {
  group("campanha_laplace");
  const Expression x = symbol("x");
  auto lap = [&](const char* dsl) { return laplace_transform(net::parse_expression(dsl), x); };
  auto espera = [&](const char* dsl, const char* esperado, bool verificado = false) {
    const LaplaceResult r = lap(dsl);
    check(r.resolved(), std::string("[C-F18] laplace(") + dsl + ") resolve");
    const bool diff_zero = r.resolved() &&
        full_simplify(r.value - net::parse_expression(esperado)).try_rational().has_value() &&
        full_simplify(r.value - net::parse_expression(esperado)).try_rational()->is_zero();
    const bool eq_ok = r.resolved() &&
        (equivalent(expand(r.value), expand(net::parse_expression(esperado))) ||
         equivalent(expand(full_simplify(r.value)), expand(full_simplify(net::parse_expression(esperado)))) ||
         diff_zero);
    check(eq_ok, std::string("[C-F18] laplace(") + dsl + ") == " + esperado);
    if (verificado)
      check(r.verified_by_integral,
            std::string("[C-F18] laplace(") + dsl + ") verificado pela integral de integrate()");
  };
  espera("1", "1/s", true);
  espera("2", "2/s");
  espera("exp(a*x)", "1/(s-a)", true);
  espera("exp(2*x)", "1/(s-2)");
  espera("sin(x)", "1/(s^2+1)");
  espera("cos(x)", "s/(s^2+1)");
  espera("sin(3*x)", "3/(s^2+9)");
  espera("x", "1/s^2");
  espera("x^2", "2/s^3");
  espera("x^3", "6/s^4");
  espera("2*x+1", "2/s^2+1/s");
  espera("exp(a*x)*sin(x)", "1/((s-a)^2+1)");
  espera("x*exp(2*x)", "1/(s-2)^2");
  espera("x*sin(x)", "2*s*(s^2+1)^(-2)");
  check(!lap("log(x)").resolved() && lap("log(x)").failure == FailureKind::NotSupported &&
            lap("log(x)").refusal == LaplaceRefusal::OutOfTable,
        "[C-F18] log(x) fora da tabela: recusa nomeada OutOfTable");
  check(lap("1/x").refusal == LaplaceRefusal::NegativePower,
        "[C-F18] 1/x: recusa NegativePower");
  check(lap("x^(1/2)").refusal == LaplaceRefusal::NonIntegerPower,
        "[C-F18] x^(1/2): recusa NonIntegerPower");
  check(lap("exp(x^2)").refusal == LaplaceRefusal::ExpArgumentNotLinear,
        "[C-F18] exp(x^2): recusa ExpArgumentNotLinear");
  check(lap("sin(x^2)").refusal == LaplaceRefusal::TrigArgumentNotLinear,
        "[C-F18] sin(x^2): recusa TrigArgumentNotLinear");
  check(lap("sin(x+1)").refusal == LaplaceRefusal::TrigPhaseUnsupported,
        "[C-F18] sin(x+1): fase nao nula recusada (TrigPhaseUnsupported)");
  check(laplace_transform(net::parse_expression("1"), x, symbol("x")).failure ==
            FailureKind::InvalidArgument,
        "[C-F18] variavel de transformacao == variavel: InvalidArgument");
  check(equivalent(simplify(laplace_transform(net::parse_expression("1"), x, symbol("p")).value),
                   simplify(net::parse_expression("1/p"))),
        "[C-F18] variavel de transformacao customizada p: 1/p");
  check(!lap("exp(a*x)").conditions.empty(),
        "[C-F18] exp(a*x) publica condicao de convergencia greater(s,a)");
}

// [C-F03] Ramo log 2.103-4: disc4<0 (raizes reais distintas) fecha por fracoes parciais.
void campanha_cf03_log_quadratic() {
  group("campanha_cf03_log_quadratica");
  for (const char* dsl : {"1/(x^2+3*x+1)", "1/(x^2-3*x+2)", "(2*x+1)/(x^2+3*x+1)",
                           "1/(x^2+3*x+1)^2"}) {
    const IntegrationResult r = integrar(dsl);
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          std::string("[C-F03] ") + dsl + " FECHA (ramo log, disc4<0)");
    check(residuo_provado(dsl), std::string("[C-F03] ") + dsl + ": d/dx(F)-f==0 provado");
  }
}

// log|·| do livro: primitivas recíprocas/lineares emitem log(|base|) com nonzero guard
// publicado em conditions; a certificação é por derivação (D log|base| = base′/base).
void campanha_log_abs() {
  group("campanha_log_abs");
  const auto primitiva = [](const char* dsl) {
    const IntegrationResult r = integrar(dsl);
    return (r.resolved() && r.status == IntegrationStatus::Closed) ? r.value : Expression{};
  };
  check_dump(primitiva("1/x"), "add(log(abs(x)),C)", "intg(1/x): log(|x|)+C (log|·| do livro)");
  {
    const IntegrationResult r = integrar("1/x");
    check(r.conditions.has_nonzero(symbol("x")), "intg(1/x): condição nonzero(x) publicada (guarda)");
  }
  check_dump(primitiva("1/(2*x+1)"), "add(mul(1/2,log(abs(add(1/2,x)))),C)",
             "intg(1/(2x+1)): ½·log|2x+1| até constante (forma pós-fusão log|·|)");
  check_dump(primitiva("1/(x^2-1)"),
             "add(add(mul(1/2,log(abs(add(-1,x)))),mul(-1/2,log(abs(add(1,x))))),C)",
             "intg(1/(x^2-1)): frações parciais em log|·|");
  check(residuo_provado("1/x"), "intg(1/x): resíduo d/dx log|x| − 1/x ≡ 0 provado");
  check(residuo_provado("1/(2*x+1)"), "intg(1/(2x+1)): resíduo provado na forma log|·|");
  // Elo simplify da cadeia: sign(u)/|u| = 1/u sob guarda sobre a base.
  const Expression x = symbol("x");
  const Expression sign_abs = make_mul({make_fn(FnKind::Sign, {x}),
                                        make_pow(make_fn(FnKind::Abs, {x}), number(-1))});
  check(simplify(sign_abs, Assumptions{nonzero(x)}) == make_pow(x, number(-1)),
        "simplify(sign(x)·|x|^(-1)) sob nonzero(x): x^(-1)");
  check(simplify(sign_abs) == sign_abs, "simplify(sign(x)·|x|^(-1)) SEM hipótese: forma intacta");
  const Expression base = make_add({make_mul({number(2), x}), number(1)});
  check(simplify(make_mul({number(2), make_fn(FnKind::Sign, {base}),
                           make_pow(make_fn(FnKind::Abs, {base}), number(-1))}),
                 Assumptions{nonzero(base)}) == make_mul({number(2), make_pow(base, number(-1))}),
        "simplify(2·sign(2x+1)·|2x+1|^(-1)) sob nonzero(2x+1): 2·(2x+1)^(-1)");
}


// Pins de make_log_abs/prove (lote de propriedade): Abs so sob nao-prova; log(f) sob
// prova de positividade (intervalos sin/cos, quadratica disc<0, cosh/exp) e log(-f)
// sob prova de negatividade (sin-2). Formas dump sao o contrato.
void campanha_make_log_abs() {
  group("campanha_make_log_abs");
  const auto primitiva = [](const char* dsl) {
    const IntegrationResult r = integrar(dsl);
    return (r.resolved() && r.status == IntegrationStatus::Closed) ? r.value : Expression{};
  };
  check_dump(primitiva("tan(x)"), "add(mul(-1,log(abs(cos(x)))),C)",
             "[make_log_abs] intg(tan)= -log(|cos x|)+C");
  check_dump(primitiva("1/tan(x)"), "add(log(abs(sin(x))),C)",
             "[make_log_abs] intg(cot)= log(|sin x|)+C");
  check_dump(primitiva("1/cos(x)"), "add(log(abs(add(pow(cos(x),-1),tan(x)))),C)",
             "[make_log_abs] intg(sec)= log(|sec+tan|)+C");
  check_dump(primitiva("1/sin(x)"),
             "add(log(abs(add(pow(sin(x),-1),mul(-1,cos(x),pow(sin(x),-1))))),C)",
             "[make_log_abs] intg(csc)= log|csc-cot|+C");
  check_dump(primitiva("tanh(x)"), "add(log(cosh(x)),C)",
             "[make_log_abs] intg(tanh)= log(cosh x)+C (sem Abs: cosh>0 provado)");
  check_dump(primitiva("1/tanh(x)"), "add(log(abs(sinh(x))),C)",
             "[make_log_abs] intg(coth)= log(|sinh x|)+C");
  check_dump(primitiva("2*x/(x^2+1)"), "add(log(add(1,pow(x,2))),C)",
             "[make_log_abs] intg(2x/(x^2+1))= log(1+x^2)+C (sem Abs)");
  check_dump(primitiva("2*x/(x^2-1)"),
             "add(add(log(abs(add(-1,x))),log(abs(add(1,x)))),C)",
             "[make_log_abs] intg(2x/(x^2-1)) mantem soma de log|.|");
  check_dump(primitiva("cos(x)/(2+sin(x))"), "add(log(add(2,sin(x))),C)",
             "[make_log_abs] intg(cos/(2+sin))= log(2+sin x)+C (sem Abs)");
  check_dump(primitiva("cos(x)/(sin(x)-2)"), "add(log(add(2,mul(-1,sin(x)))),C)",
             "[make_log_abs] intg(cos/(sin-2))= log(2-sin x)+C (negativo -> log(-f))");
  check_dump(primitiva("1/(x*log(x))"), "add(log(abs(log(x))),C)",
             "[make_log_abs] intg(1/(x log x))= log(|log x|)+C");
  check_dump(primitiva("1/sqrt(x^2+1)"),
             "add(log(add(x,pow(add(1,pow(x,2)),1/2))),C)",
             "[make_log_abs] intg(1/sqrt(x^2+1)): log(x+sqrt(x^2+1))+C (sqrt(quad)>|linear|)");
  // prove(): exemplos do motor (conservador: Unknown != negativo).
  const Expression x = symbol("x");
  check(prove(net::parse_expression("2+sin(x)"), Property::Positive, Assumptions{}) == TruthValue::True,
        "[prove] 2+sin(x) Positive (sin em [-1,1])");
  check(prove(net::parse_expression("1+sin(x)"), Property::NonNegative, Assumptions{}) == TruthValue::True,
        "[prove] 1+sin(x) NonNegative");
  check(prove(net::parse_expression("sin(x)-2"), Property::Negative, Assumptions{}) == TruthValue::True,
        "[prove] sin(x)-2 Negative");
  check(prove(make_pow(x, number(2)), Property::NonNegative, Assumptions{}) == TruthValue::True,
        "[prove] x^2 NonNegative");
  check(prove(make_pow(x, number(2)), Property::Positive, Assumptions{}) == TruthValue::Unknown,
        "[prove] x^2 Positive sem nonzero(x) e Unknown (nao False)");
  check(prove(make_pow(x, number(2)), Property::Positive, Assumptions{nonzero(x)}) == TruthValue::True,
        "[prove] x^2 Positive sob nonzero(x)");
  check(prove(net::parse_expression("sin(x)^2+cos(x)^2"), Property::Positive, Assumptions{}) == TruthValue::True,
        "[prove] sin^2+cos^2 Positive (=1)");
  check(prove(make_fn(FnKind::Cosh, {x}), Property::Positive, Assumptions{}) == TruthValue::True,
        "[prove] cosh(x) Positive");
  // dsolve: a primitiva de tan/sec entra na familia via integrate().
  {
    OdeSpec spec; spec.kind = OdeClass::DirectIntegrate; spec.order = 1;
    spec.fx = tan(x); spec.variable = x;
    const auto r = ode_solve_exact(spec);
    check(r.residual_verified && format(r.family) == "add(mul(-1,log(abs(cos(x)))),C#1)",
          "[make_log_abs] dsolve y'=tan(x) mostra log(|cos x|)");
  }
  {
    OdeSpec spec; spec.kind = OdeClass::DirectIntegrate; spec.order = 1;
    spec.fx = make_pow(cos(x), number(-1)); spec.variable = x;
    const auto r = ode_solve_exact(spec);
    check(r.residual_verified &&
          format(r.family) == "add(log(abs(add(pow(cos(x),-1),tan(x)))),C#1)",
          "[make_log_abs] dsolve y'=sec(x) mostra log(|sec+tan|)");
  }
}

// --- Metamorphic integrator suite [PRED-SIMPL batch 21] -------------------------------------
// Gera F(x) de uma família, constrói g = F'/F e exige: (1) integrate(g,x) fecha
// e (2) a primitiva derivada volta a g pela disciplina vigente
// (calc_detail::confirms_antiderivative, a mesma de residuo_provado) e (3) o
// domínio publicado não é sobrerestrito: nenhum Log tem Abs em volta de um
// argumento cuja positividade é PROVÁVEL por prove() (ex.: F=1+x^2 ->
// log(1+x^2), nunca log(|1+x^2|)). Asserções estritas: família que falha
// fica vermelha, nunca relaxada.
bool metamorphic_has_redundant_abs(const Expression& e) {
  if (e.is_null()) return false;
  const auto args = e.args();  // copia local: referencia a temporario de args() nao sobrevive
  if (e.type() == identity_of(FunctionalNodeType::Fn) && e.fn_kind() == FnKind::Log &&
      args.size() == 1u) {
    const Expression& arg = args.front();
    const auto abs_args = arg.args();
    if (arg.type() == identity_of(FunctionalNodeType::Fn) && arg.fn_kind() == FnKind::Abs &&
        abs_args.size() == 1u &&
        prove(abs_args.front(), Property::Positive, Assumptions{}) == TruthValue::True)
      return true;
  }
  for (const Expression& child : args)
    if (metamorphic_has_redundant_abs(child)) return true;
  return false;
}

void metamorphic_case(const char* family, const Expression& f) {
  const Expression x = symbol("x");
  const std::string label = std::string("[metamorphic/") + family + "] F=" + format(f);
  const Expression df = differentiate(f, x);
  check(!df.is_null(), label + ": F' existe (premissa da derivação logarítmica)");
  if (df.is_null()) return;
  const Expression g = make_mul({df, make_pow(f, number(-1))});
  const IntegrationResult r = integrate(g, x);
  check(r.resolved() && r.status == IntegrationStatus::Closed,
        label + ": integrate(F'/F,x) fecha (Closed)");
  if (!r.resolved()) return;
  check(calc_detail::confirms_antiderivative(g, r.value, x),
        label + ": derivada da primitiva volta a F'/F (disciplina residuo_provado)");
  check(!metamorphic_has_redundant_abs(r.value),
        label + ": sem Abs redundante em volta de argumento provadamente positivo");
}

void campanha_metamorfica_log_derivativa() {
  group("campanha_metamorfica_log_derivativa");
  const Expression x = symbol("x");
  const Expression x2 = make_pow(x, number(2));
  const Expression one_plus_x2 = make_add({number(1), x2});
  metamorphic_case("polynomial", make_add({x2, make_mul({number(2), x}), number(2)}));
  metamorphic_case("polynomial", make_add({x, number(2)}));
  metamorphic_case("rational", make_mul({make_add({x, number(1)}), make_pow(make_add({x, number(2)}), number(-1))}));
  metamorphic_case("rational", make_mul({one_plus_x2, make_pow(make_add({x, number(2)}), number(-1))}));
  metamorphic_case("rational", make_mul({make_add({x, number(1)}), make_pow(one_plus_x2, number(-1))}));
  metamorphic_case("sin", make_fn(FnKind::Sin, {x}));
  metamorphic_case("sin", make_fn(FnKind::Sin, {make_add({make_mul({number(2), x}), number(1)})}));
  metamorphic_case("cos", make_fn(FnKind::Cos, {x}));
  metamorphic_case("cos", make_fn(FnKind::Cos, {make_mul({number(2), x})}));
  metamorphic_case("exp", make_fn(FnKind::Exp, {x}));
  metamorphic_case("exp", make_fn(FnKind::Exp, {x2}));
  metamorphic_case("exp", make_fn(FnKind::Exp, {make_add({make_mul({number(2), x}), number(1)})}));
  metamorphic_case("1+g^2", one_plus_x2);
  metamorphic_case("1+g^2", make_add({number(1), make_mul({number(4), x2})}));
  metamorphic_case("product", make_mul({make_add({x, number(2)}), one_plus_x2}));
  metamorphic_case("product", make_mul({make_add({x, number(-1)}), one_plus_x2}));
  metamorphic_case("quotient", make_mul({one_plus_x2, make_pow(make_add({x, number(2)}), number(-1))}));
  metamorphic_case("power", make_pow(one_plus_x2, number(2)));
  metamorphic_case("power", make_pow(make_add({x, number(1)}), number(3)));
  metamorphic_case("power", make_pow(make_fn(FnKind::Sin, {x}), number(2)));
  // Pin de publicação (PRED-SIMPL): dsolve y''=1/x publica SO nonzero(x).
  {
    OdeSpec spec;
    spec.kind = OdeClass::DirectIntegrate;
    spec.order = 2;
    spec.fx = make_pow(x, number(-1));
    spec.variable = x;
    const SymbolicOdeResult r = ode_solve_exact(spec);
    check(r.residual_verified && r.failure == FailureKind::None,
          "[PRED-SIMPL] dsolve y''=1/x fecha com resíduo provado (premissa do pin)");
    check(r.conditions.size() == 1u && r.conditions.has_nonzero(x),
          "[PRED-SIMPL] dsolve y''=1/x publica SO nonzero(x) (nonzero(abs(x)) colapsado)");
  }
}

// C-G02 (fatia): linhas Si/Ci e trig(exp(afim)). Cada primitiva é conferida por
// residuo_provado (calc_detail::confirms_antiderivative: differentiate + expand +
// equivalent) — a tabela propõe, a derivação confirma. erf(x²) fica FORA de
// propósito: a forma citada na avaliação anterior (x·erf(x²) − erf(x) +
// (2x/√π)·e^{−x²}) NÃO passa na derivação — d/dx[x·erf(x²)] traz e^{−x⁴},
// sobrando (4x²/√π)(e^{−x⁴} − e^{−x²}); ∫erf(x²) dx exige gamma incompleta,
// fora do catálogo. O oráculo rejeita e a recusa é o comportamento correto.
void campanha_c_g02_special_integrals() {
  group("campanha_c_g02_special_integrals");
  const auto resolved_with = [](const char* dsl, const char* needle) {
    const IntegrationResult r = integrar(dsl);
    return r.resolved() && r.status == IntegrationStatus::Closed &&
           format(r.value).find(needle) != std::string::npos;
  };
  check(resolved_with("sin(x)/x", "si(x)") && residuo_provado("sin(x)/x"),
        "[C-G02] ∫sin(x)/x = Si(x) (prova por derivação)");
  check(resolved_with("cos(x)/x", "ci(x)") && residuo_provado("cos(x)/x"),
        "[C-G02] ∫cos(x)/x = Ci(x) (prova por derivação)");
  check(resolved_with("sin(2*x+1)/(2*x+1)", "si(") && residuo_provado("sin(2*x+1)/(2*x+1)"),
        "[C-G02] ∫sin(2x+1)/(2x+1) = Si(2x+1)/2 (afim, prova por derivação)");
  check(resolved_with("cos(2*x+1)/(2*x+1)", "ci(") && residuo_provado("cos(2*x+1)/(2*x+1)"),
        "[C-G02] ∫cos(2x+1)/(2x+1) = Ci(2x+1)/2 (afim, prova por derivação)");
  check(resolved_with("sin(exp(x))", "si(exp(x))") && residuo_provado("sin(exp(x))"),
        "[C-G02] ∫sin(exp(x)) = Si(exp(x)) (regra da cadeia, prova por derivação)");
  check(resolved_with("cos(exp(x))", "ci(exp(x))") && residuo_provado("cos(exp(x))"),
        "[C-G02] ∫cos(exp(x)) = Ci(exp(x)) (regra da cadeia, prova por derivação)");
  check(resolved_with("sin(exp(2*x))", "si(exp(") && residuo_provado("sin(exp(2*x))"),
        "[C-G02] ∫sin(exp(2x)) = Si(exp(2x))/2 (afim, prova por derivação)");
  // Controles pré-existentes: erf afim já resolve (row_erf_fn_primitive);
  // erf(x²) e argumentos não polinomiais seguem recusa nomeada. A DSL da campanha
  // não tem erf (parse_error aborta), logo os casos erf constroem-se por make_fn.
  const Expression x = symbol("x");
  const auto erf_of = [&](const Expression& arg) {
    return integrate(make_fn(FnKind::Erf, {arg}), x);
  };
  check(erf_of(x).resolved() && erf_of(x).status == IntegrationStatus::Closed &&
            calc_detail::confirms_antiderivative(make_fn(FnKind::Erf, {x}), erf_of(x).value, x),
        "[C-G02] ∫erf(x) afim: pré-existente, prova por derivação");
  check(!erf_of(make_pow(x, number(2))).resolved(),
        "[C-G02] ∫erf(x^2) recusa (forma da avaliação anterior falha na derivação; gamma incompleta fora do catálogo)");
  check(!erf_of(make_pow(x, number(3))).resolved() &&
            !erf_of(make_fn(FnKind::Sin, {x})).resolved(),
        "[C-G02] ∫erf(x^3)/∫erf(sin(x)): recusa (fora do mônico x²/afin)");
  check(!integrar("sin(exp(x^2))").resolved() && !integrar("cos(x^2)/x^2").resolved(),
        "[C-G02] sin(exp(x^2))/cos(x²)/x²: recusa (exp/u não-afins)");
}

// Canal tipado de verified_primitive (§15): NotProven (candidato, oráculo rejeitou) vs
// NotSupported legado (nenhuma linha propôs) vs BudgetExhausted (corte depth>kMaxDepth).
void campanha_verified_primitive_typed() {
  group("campanha_verified_primitive_typed");
  const IntegrationResult rejected = integrar("sin(x)*sin(2*x)");
  check(!rejected.resolved() && rejected.failure == FailureKind::NotProven &&
            rejected.refusal == IntegrationRefusal::NoVerifiedPrimitive,
        std::string("NotProven: sin(x)*sin(2*x) proposto sem prova (failure=") +
            failure_kind_name(rejected.failure) + ")");
  const IntegrationResult no_candidate = integrar("1/(1+x^4)");
  check(!no_candidate.resolved() && no_candidate.failure == FailureKind::NotSupported,
        std::string("NotSupported legado: 1/(1+x^4) sem linha proponente (failure=") +
            failure_kind_name(no_candidate.failure) + ")");
  const IntegrationResult closed = integrar("pow(x,2)");
  check(closed.resolved() && closed.status == IntegrationStatus::Closed &&
            closed.failure == FailureKind::None,
        "primitiva confirmada pelo oráculo: Closed + failure None (outcome de sucesso)");
  // log(x)^18 em forma produto: a recorrência de partes acumula depth>kMaxDepth
  // (medido: sem o diagnóstico, era o mesmo nullopt mudo de qualquer ausência).
  const IntegrationResult deep = integrar(
      "log(x)*log(x)*log(x)*log(x)*log(x)*log(x)*log(x)*log(x)*log(x)*log(x)*log(x)*log(x)*"
      "log(x)*log(x)*log(x)*log(x)*log(x)*log(x)");
  check(!deep.resolved() && deep.failure == FailureKind::BudgetExhausted,
        std::string("BudgetExhausted: log(x)^18 corta em depth>kMaxDepth (failure=") +
            failure_kind_name(deep.failure) + ")");
}

int symmath_suite_integration_campaign() {
  campanha_metamorfica_log_derivativa();
  campanha_laplace();
  campanha_cf03_log_quadratic();
  campanha_ancoras_derivacao();
  campanha_fusao_row_repin();
  campanha_log_abs();
  campanha_make_log_abs();
  campanha_pol_passa();
  campanha_pol_bugs();
  campanha_rat_passa();
  campanha_rat_bugs();
  campanha_exp_passa();
  campanha_exp_bugs();
  campanha_trig_passa();
  campanha_trig_bugs();
  campanha_inv_passa();
  campanha_inv_bugs();
  campanha_log_passa();
  campanha_log_bugs();
  campanha_mix_passa();
  campanha_mix_bugs();
  campanha_rad_passa();
  campanha_rad_bugs();
  campanha_hyp_passa();
  campanha_hyp_bugs();
  campanha_par_passa();
  campanha_par_bugs();
  campanha_cot_sech_dono();
  campanha_c_g02_special_integrals();
  campanha_verified_primitive_typed();
  // Bloco NEL/TODO: ver suite_footer abaixo — nada assertado (decisao do dono).
  return 0;
}

}  // namespace

// Registro da suíte (R2): nome novo = módulo novo dentro da família calculus.
SYM_MATH_REGISTER("integration_campaign", "calculus", symmath_suite_integration_campaign)
