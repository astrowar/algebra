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

// expr_parser.hpp: corpus TABELADO em texto — precedente da casa (tests/net_corpus.hpp usa
// a mesma DSL); os casos desta campanha vivem como texto porque a unidade testada É a
// integra sobre a forma, nao a construcao manual da arvore.
#include "expr_parser.hpp"

#include <symmath/algebra/simplify.hpp>
#include <symmath/calculus/differentiate.hpp>
#include <symmath/calculus/integrate.hpp>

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

void checa_passa(const Caso& c) {
  const IntegrationResult r = integrar(c.dsl);
  check(r.resolved() && r.status == IntegrationStatus::Closed,
        std::string(c.id) + ": campanha fecha a primitiva (balde PASS na matriz do relatorio)");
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
  // [BUG-INT-01] rat017 — quadratico irredutivel -> arctan com constante irrational (linha de regra parcial)
  // GT normalizado (WolframScript): (2*ArcTan[(1 + 2*x)/Sqrt[3]])/Sqrt[3]
  {
    const IntegrationResult r = integrar("1/(x^2+x+1)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-01] rat017: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-02] rat019 — quadratico irredutivel -> arctan com constante irrational (linha de regra parcial)
  // GT normalizado (WolframScript): (2*ArcTan[(-1 + 4*x)/Sqrt[23]])/Sqrt[23]
  {
    const IntegrationResult r = integrar("1/(2*x^2-x+3)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-02] rat019: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-03] rat020 — quadratico irredutivel -> arctan com constante irrational (linha de regra parcial)
  // GT normalizado (WolframScript): ArcTan[Sqrt[3/7]*(1 + x)]/Sqrt[21]
  {
    const IntegrationResult r = integrar("1/(3*x^2+6*x+10)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-03] rat020: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-04] rat036 — parciais de grau >= 3 (elementar); nota: 1/(x^4-1) FECHA — assimetria
  // GT normalizado (WolframScript): (-2*ArcTan[1 - Sqrt[2]*x] + 2*ArcTan[1 + Sqrt[2]*x] - Log[1 - Sqrt[2]*x + x^2] + Log[1 + Sqrt[2]*x + x^2])/(4*Sqrt[2])
  {
    const IntegrationResult r = integrar("1/(1+x^4)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-04] rat036: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-05] rat037 — parciais de grau >= 3 (elementar); nota: 1/(x^4-1) FECHA — assimetria
  // GT normalizado (WolframScript): ArcTan[(-1 + 2*x)/Sqrt[3]]/Sqrt[3] + Log[1 + x]/3 - Log[1 - x + x^2]/6
  {
    const IntegrationResult r = integrar("1/(x^3+1)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-05] rat037: recusa ATUAL documentada (pin de caracterizacao da campanha)");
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
  // [BUG-INT-06] exp007 — familia a^(cx): base-a classica fora da tabela hoje
  // GT normalizado (WolframScript): 2^x/Log[2]
  {
    const IntegrationResult r = integrar("pow(2,x)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-06] exp007: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-07] exp008 — familia a^(cx): base-a classica fora da tabela hoje
  // GT normalizado (WolframScript): 3^x/Log[3]
  {
    const IntegrationResult r = integrar("pow(3,x)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-07] exp008: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-08] exp009 — familia a^(cx): base-a classica fora da tabela hoje
  // GT normalizado (WolframScript): 8^x/Log[8]
  {
    const IntegrationResult r = integrar("pow(2,3*x)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-08] exp009: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-09] exp010 — familia a^(cx): base-a classica fora da tabela hoje
  // GT normalizado (WolframScript): (2*5^(x/2))/Log[5]
  {
    const IntegrationResult r = integrar("pow(5,x/2)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-09] exp010: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-10] exp015 — (e^x)^n sem fold para exp(n x)
  // GT normalizado (WolframScript): E^(2*x)/2
  {
    const IntegrationResult r = integrar("pow(exp(x),2)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-10] exp015: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-11] exp017 — familia a^(cx): base-a classica fora da tabela hoje
  // GT normalizado (WolframScript): 10^x/Log[10]
  {
    const IntegrationResult r = integrar("pow(10,x)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-11] exp017: recusa ATUAL documentada (pin de caracterizacao da campanha)");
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
  // [BUG-INT-14] exp020 — familia a^(cx): base-a classica fora da tabela hoje
  // GT normalizado (WolframScript): -(1/(2^x*Log[2]))
  {
    const IntegrationResult r = integrar("pow(2,-x)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-14] exp020: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
  // [BUG-INT-15] exp022 — euler()^x nao canoniza para exp(x)
  // GT normalizado (WolframScript): E^x
  {
    const IntegrationResult r = integrar("e^(x)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
          r.failure == FailureKind::NotSupported,
        "[BUG-INT-15] exp022: recusa ATUAL documentada (pin de caracterizacao da campanha)");
  }
}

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
  // nel001 (e^{-x^2} = sqrt(pi)/2*erf x) NAO entra aqui: o resíduo exige canonicizar
  // sqrt(pi)/sqrt(pi)=1, prova numérica na campanha (host stdlib), não estrutural.
}

int symmath_suite_integration_campaign() {
  campanha_ancoras_derivacao();
  campanha_pol_passa();
  campanha_pol_bugs();
  campanha_rat_passa();
  campanha_rat_bugs();
  campanha_exp_passa();
  campanha_exp_bugs();
  return 0;
}

}  // namespace

// Registro da suíte (R2): nome novo = módulo novo dentro da família calculus.
SYM_MATH_REGISTER("integration_campaign", "calculus", symmath_suite_integration_campaign)
