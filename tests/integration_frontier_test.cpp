// integration_frontier — FRONTEIRA DE COBERTURA de integrais INDEFINIDAS (Entregável 2 do dono).
//
// POR QUE ESTE ARQUIVO EXISTE: missão ordenada pelo dono — medir honestamente quanto a engine
// resolve do que DEVERIA, ALÉM da tabela campanha (~304 formas em
// docs/reference/tabela_integracao_campanha.md). Corpus sistemático de 503 formas NOVAS
// (varredura paramétrica: forma clássica × escalas × composições lineares afins u=a·x+b × sinais;
// gerador evidence/fuzzint/gen_corpus.py; matriz completa evidence/fuzzint/matriz_fronteira.tsv; relatório
// docs/reference/fronteira_cobertura_integracao.md). GT do oráculo Wolfram (InputForm) medido caso
// a caso (evidence/fuzzint/gt_fronteira_*.out): das 74 recusas medidas, 71 TÊM GT ELEMENTAR (= fila de
// correção, pins [BUG-COB-nn] abaixo) e 3 são NÃO-ELEMENTARES até no oráculo ([TODO] comentado).
// ERROS SILENCIOSOS MEDIDOS: ZERO (Entregável 1, fuzz determinístico N=2048 seed 0x5EED20261701:
// 1737 primitivas publicadas verificadas d/dx(F)-f==0 por via canônica/oráculo/amostragem
// adversarial independente — evidence/fuzzint/fuzz_probe.cpp + --selftest prova que o detector não é
// vacuoso). Este arquivo NÃO altera src/ nem include/: registra capacidade atual e recusas vivas.
// Metodologia (CONVENTIONS M1/M3 + lição OAS-001 §20): validade SEMPRE por d/dx(F)-f==0
// (canônico via simplify/equivalent + amostragem numérica independente na stdlib do host);
// nunca comparação textual com o GT.
#include "harness.hpp"

#include "expr_parser.hpp"

#include <symmath/algebra/simplify.hpp>
#include <symmath/calculus/differentiate.hpp>
#include <symmath/calculus/integrate.hpp>

// Precedente da casa (tests/integration_campaign_test.cpp): mecânica interna de verificação.
#include "calculus/calc_detail.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

struct Caso {
  const char* id;
  const char* dsl;
};

IntegrationResult integrar(const char* dsl) { return integrate(net::parse_expression(dsl), symbol("x")); }

// ANCORAGEM PASS: fecha E o resíduo d/dx(F)-f é demonstrado canonicamente ou pelo oráculo do
// módulo (sem prova nada publicado — mesma disciplina da campanha).
void checa_passa_provado(const Caso& c) {
  const Expression x = symbol("x");
  const Expression f = net::parse_expression(c.dsl);
  const IntegrationResult r = integrate(f, x);
  if (!r.resolved()) {
    check(false, std::string(c.id) + ": fronteira deveria fechar mas RECUSOU ( regressao de cobertura?)");
    return;
  }
  const bool provado = calc_detail::confirms_antiderivative(f, r.value, x);
  check(provado, std::string(c.id) + ": fronteira fecha com resíduo PROVADO d/dx(F)-f==0");
}

// PIN DE CARACTERIZAÇÃO [BUG-COB-nn]: recusa ATUAL documentada VERDE (ausência honesta ≠ palpite).
// Cada pin carrega a CAUSA ESTRUTURAL medida (não sintoma) e a frequência na fila de correção.
// REVIEW(defect)[LIKELY]: any checa_recusa_atual case (e.g. tan(2*x+1)^2) -> only !resolved() checked; Divergent/BudgetExhausted would also pass, though pin claims a named refusal; expected status+failure check.
void checa_recusa_atual(const Caso& c, const char* marcador) {
  const IntegrationResult r = integrar(c.dsl);
  check(!r.resolved(), std::string(marcador) + " (" + c.id + "): recusa atual pinada; quando corrigir, "
                                          "INVERTER este pin para assert da primitiva + prova de resíduo");
}

// ---------------------------------------------------------------------------
// PASS âncoras por causa estrutural (famílias que FECHAM hoje — incl. migrações dos grupos
// BUG-INT 1-6 durante a campanha: base-a exponencial, artanh/arctan escalados, circular composta).
// ---------------------------------------------------------------------------
void fronteira_passa() {
  static const Caso casos[] = {
      {"ex3005", "(5)^(x)"},                     // regra a^x = e^(x ln a) (migrado: exp007-010 da campanha)
      {"at1001", "1/(4-(2*x+1)^2)"},             // artanh ESCALADO + deslocado (migrado: inv/rat da campanha)
      {"at2001", "1/(4+(2*x+1)^2)"},             // arctan escalado/deslocado
      {"cr1001", "1/sqrt(9-4*x^2)"},             // recíproco circular com escala nos dois lados
      {"cr4001", "1/sqrt(9-(2*x+1)^2)"},         // circular DESLOCADA c²−(ax+b)²
      {"qd2irr005", "1/(3*x^2+2*x+3)"},          // quadrático irredutível geral (disc<0)
      {"fc1003", "1/(x^2*(x-2))"},               // parciais fatoradas grau>=3
      {"tg1_lin", "sin(2*x+1)"},                 // sen/cos afim simples (potência 1)
      {"hy1_lin", "sinh(2*x+1)"},                // sinh/cosh afim simples
      // [BUG-COB-36/42/10/13 INVERTIDOS] potências² de sen/cos/sinh/cosh afins: a redução de
      // recorrência agora divide a cabeça por u' (1/u' via proporcionalidade monomial).
      {"tg1002", "sin(2*x+1)^2"},
      {"tg1014", "cos(2*x+1)^2"},
      {"hy1002", "sinh(2*x+1)^2"},
      {"hy1008", "cosh(2*x+1)^2"},
      // Argumento imaginário afim (relato do REPL: intg(sin(x*I)^4,x) recusava): mesmo 1/u'
      // com u' = I (escala monomial pow(I,-1)); gabaritos conferidos no oráculo Wolfram.
      {"im1002", "sin(x*I)^2"},
      {"im1003", "sin(x*I)^3"},
      {"im1004", "sin(x*I)^4"},
      {"im2002", "cos(x*I)^2"},
      {"rl1_lin", "sqrt(2*x+1)"},                // radical linear
      {"mx1001", "exp(2*x+0)*cos(3*x+1)"},       // exp×trig com escalas independentes
      {"ex4002", "exp(x)*exp(3*x)"},             // fold de produto de exponenciais
      // Âncoras de REGRESSÃO do FUZZ (integrands compostos do gerador determinístico N=2048):
      {"fz01", "x^2*exp(5*x-1)"},
      {"fz02", "7/2/(1/2*x+2)^2"},
      {"fz03", "exp(-2*x+0)*sin(-3*x+0)"},
  };
  group("fronteira_passa");
  for (const Caso& c : casos) checa_passa_provado(c);
}

// ---------------------------------------------------------------------------
// Fila de correção priorizada: recusas com GT ELEMENTAR (deveriam resolver). Pins verdes
// documentando a recusa ATUAL; números casam com evidence/fuzzint/matriz_fronteira.tsv.
// Frequência medida (71 BUG-COB total) — top causas:
//   18× tan/sec/csc/cot compostos afins (tg2)
//   12× sin²/cos²(ax+b) — ângulo-dobro não pré-aplicado na composição (tg1)
//   14× hiperbólicas compostas: ^2/^3/recíprocas (hy1+hy2)
//    6× sqrt(a²−b²x²) direta com escalas irracionais (cr1; recíprocos já fecham!)
//    7× log: potências/produtos/composição (lg1+lg2+lg3)
// ---------------------------------------------------------------------------
void fronteira_cob_bugs() {
  group("fronteira_cob_bugs");
  // Causa TG2 — regras de log trig básicas não generalizadas à composição afim:
  checa_recusa_atual({"tg2002", "tan(2*x+1)^2"}, "[BUG-COB-48] tan²afim");
  checa_recusa_atual({"tg2003", "tan(2*x+1)^3"}, "[BUG-COB-49] tan³afim");
  // [BUG-COB-50/51 INVERTIDOS] sec/csc afins fecham por make_log_abs (log|sec+tan|/log|csc-cot|).
  checa_passa_provado({"tg2004", "1/cos(2*x+1)"});
  checa_passa_provado({"tg2005", "1/sin(2*x+1)"});
  checa_recusa_atual({"tg2006", "1/cos(2*x+1)^2"}, "[BUG-COB-52] sec²afim");
  checa_recusa_atual({"tg2007", "1/sin(2*x+1)^2"}, "[BUG-COB-53] csc²afim");
  // Causa TG1/HY (^2 de sen/cos/sinh/cosh afins): CORRIGIDA — pins invertidos para
  // fronteira_passa (resíduo provado). Restam ^3+ e recíprocas compostas abaixo.
  checa_recusa_atual({"hy1014", "tanh(2*x+1)^2"}, "[BUG-COB-16] tanh²afim");
  checa_recusa_atual({"hy1015", "tanh(2*x+1)^3"}, "[BUG-COB-17] tanh³afim");
  checa_recusa_atual({"hy2001", "1/cosh(2*x+1)"}, "[BUG-COB-19] sech composto");
  checa_recusa_atual({"hy2002", "1/cosh(2*x+1)^2"}, "[BUG-COB-20] sech²afim (assimetria: monço hy2007 FECHA)");
  // Causa CR1 — sqrt(a²−b²x²) DIRETA com escalas (recíprocos cr1001/1002 já fecham):
  checa_recusa_atual({"cr1003", "sqrt(9-4*x^2)"}, "[BUG-COB-02] sqrt circular escalada");
  // Causa LG — potências/produtos de log e partes com log/x:
  checa_recusa_atual({"lg1003", "log(2*x+1)^2"}, "[BUG-COB-24] log²afim");
  checa_recusa_atual({"lg2002", "log(2*x+1)/x^2"}, "[BUG-COB-28] log/x² partes");
  // Causa RA2 — numerador grau ≥ denominador sobre racional linear elevado:
  // [B2] CORRIGIDO: expansão do denominador em row_rational entrega (2x−1)² expandido à via
  // INT-03 — pin invertido para assert da primitiva + prova de resíduo.
  checa_passa_provado({"ra2012", "x^2/((2*x-1)^2)"});
  // Causa RL2 — radical linear no numerador sobre x:
  checa_recusa_atual({"rl2001", "sqrt(2*x+1)/x"}, "[BUG-COB-34] sqrt(ax+b)/x");
  // Causa EX4 — folds de produtos/potências de exponenciais:
  // [BUG-COB-08 INVERTIDO] combine_exp_factors funde exp(A)·exp(B) em exp(A+B)
  // (oráculo confirma contra a forma combinada) — primitiva + prova de resíduo.
  checa_passa_provado({"ex4003", "exp(-x/2)*exp(x/2)"});
  // [FUZZ-EXP-IRRACIONAL] exp afim com coeficiente irracional (raízes de
  // y''-3y'-3y=0): jacobiana constante livre de x escala por 1/g' (antes,
  // affine_shape só via coeficientes racionais e canon_polynomial recusava).
  checa_passa_provado({"ex_irr1", "exp(sqrt(2)*x)"});
  checa_passa_provado({"ex_irr2", "exp((3/2 + 1/2*sqrt(21))*x)"});
  // Forma-quociente exp(r2x)/(c·exp(3x)) (integrando da variação de
  // parâmetros) fecha em integrate(), mas a prova do harness via
  // confirms_antiderivative direto não tem a perna de combinação de
  // exponenciais — o caminho é pinado no teste de dsolve (comb_integration).
  checa_recusa_atual({"ex4004", "(exp(2*x))^2"}, "[BUG-COB-09] fold (exp)^n");
  // Causa PRODUTO→SOMA — frequências distintas sem identidade prévia:
  checa_recusa_atual({"tg3006", "sin(1*x+0)*cos(3*x+1)"}, "[BUG-COB-66] produto freq. distinta");
  checa_recusa_atual({"tg4001", "sin(2*x+1)^2*cos(1*x+2)"}, "[BUG-COB-67] potência×frequência distinta");
  // Causa BN2 — potência fracionária de base não-linear:
  checa_recusa_atual({"bn2003", "(x^2+1)^(3/2)"}, "[BUG-COB-01] binômio base quadrática");
}

// ---------------------------------------------------------------------------
// Bloco TODO (NÃO assertado — fora do escopo legítimo hoje, decisão registrada):
//  [TODO-01..03] cot² afim ((cos(u)/sin(u))^2, u=ax+b): GT do próprio oráculo é NÃO-elementar
//                (Hypergeometric2F1) — recusa da engine é a comportamento honesto CORRETO
//                (medido em evidence/fuzzint/gt_fronteira_2.out, ids tg2008/2019/2030).
//  Defeito de GERADOR (não de engine/cobertura): fc1005/fc1006 ("x--1"/"x--2") o Wolfram rejeitou
//                a sintaxe; SymMath fecha ambos — excluídos da contagem de novidade.
// }  // fim do bloco comentado
}  // namespace

int symmath_suite_integration_frontier() {
  fronteira_passa();
  fronteira_cob_bugs();
  return 0;
}

SYM_MATH_REGISTER("integration_frontier", "calculus", symmath_suite_integration_frontier)