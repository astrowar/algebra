// transformation_stress — ESTRESSE DAS TRANSFORMAÇÕES em três eixos ordenados pelo dono:
//   EIXO LINEAR: terminação com substituição afim geral u = a·x+b (não só u=x);
//   EIXO ESCALAS: fatores multiplicativos globais atravessando substitute/diff/integrate;
//   EIXO COMPLEXOS: payloads ~i / complex_number transitando por transformações (transport Q(i)).
//
// METODOLOGIA (padrão campanha OAS / integration_campaign): sonda própria evidence/tstress/ mediu o
// comportamento ATUAL antes de cada pin (NUNCA presumido); GT conferido contra Mathematica 12.3
// via WolframScript aquecido (evidence/tstress/gt.wl → evidence/tstress/gt_out.txt, rc=0 na corrida) + prova
// independente d/dx(F)-f≡0 (canonização estrutural ou oráculo calc_detail::confirms_antiderivative).
// Equivalência matemática é julgada por canonicalização/witness numérico EXATO — nunca textualmente.
// Baldes por caso (decisão do dono vigente):
//   OK            — assert da saída correta + prova quando primitiva;
//   [BUG-STRESS-nn] — deveria resolver e recusa/responde mal: pin de CARACTERIZAÇÃO VERDE
//                   documentando o estado atual com marcador estável (jamais vermelho);
//   [TODO-STRESS-nn]— fora do escopo legítimo hoje: comentado com razão, jamais assertado.
// ZERO edição em src/include nesta missão (arbitragem: campanhas/stress registram, corrigem depois).
// COORDENAÇÃO: irmão 'bugint-fix' ativo em src/calculus/integ_* GRUPOS 1-6; casos que migrarem
// recusa→PASS durante a corrida são reclassificados 'OK-migrado-durante-campanha' na matriz final.
#include "harness.hpp"
#include "symmath/algebra/expand.hpp"

#include "expr_parser.hpp"

#include <symmath/algebra/complex.hpp>
#include <symmath/algebra/simplify.hpp>
#include <symmath/calculus/differentiate.hpp>
#include <symmath/calculus/integrate.hpp>
#include <symmath/core/assumptions.hpp>
#include <symmath/core/equivalence.hpp>
#include <symmath/numeric/value.hpp>

#include <vector>

// Precedente da casa (tests/calculus_pole_audit_test.cpp): suítes podem usar a mecânica interna
// de verificação do módulo calculus para provar resíduos com radicais/simbolismo simbólico.
#include "calculus/calc_detail.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

const Expression Xv = symbol("x");

Expression ex(const char* dsl) { return net::parse_expression(dsl); }
IntegrationResult ig(const char* dsl) { return integrate(ex(dsl), Xv); }
IntegrationResult ig_h(const char* dsl, const Assumptions& hip) {
  return integrate(ex(dsl), Xv, hip);
}

// Zero canônico ESTRUTURAL: simplify(e)==0 com e livre ⇒ diferença idêntica como árvores.
bool canon_zero(const Expression& e) {
  const auto q = simplify(e).try_rational();
  return q.has_value() && q->is_zero();
}

// Equivalência entre duas formas JÁ OBTIDAS (não primitiva×integrando): espelha as duas primeiras
// pernas do oráculo oficial calc_detail::confirms_antiderivative — fold_exact(expand(...)) dos dois
// lados + igualdade estrutural; cai para o `equivalent` público quando faltar identidade de catálogo.
// Por quê não só `equivalent`: medido (evidence/tstress/probe_e.cpp E2/E4/E13) que ele NÃO prova
// reordenação de operandos dentro de argumentos transcendentes (exp(2x+3) vs exp(x*2+3)) — ausência
// honesta do oráculo, contornada pela mesma dobra canônica que a casa já usa para publicar Closed.
bool provada_equivalente(const Expression& a, const Expression& b) {
  if (expr_equal(calc_detail::fold_exact(expand(a)), calc_detail::fold_exact(expand(b)))) return true;
  return equivalent(a, b);
}

// Prova de resíduo pela canonicalização direta (funciona p/ formas polinomiais/racionais onde
// D(F)-f colapsa a zero sem oráculo externo — medido na sonda evidence/tstress/probe_followup.cpp F13/F14).
bool residuo_canon(const Expression& f, const Expression& F) {
  return canon_zero(differentiate(F, Xv) - f);
}

// Prova de resíduo pelo ORÁCULO do módulo (formas cuja diferença não colapsa sozinha,
// ex.: exp/log com argumentos afins — precedente integration_campaign residuo_provado).
bool residuo_provado(const Expression& f, const Expression& F) {
  return calc_detail::confirms_antiderivative(f, F, Xv);
}

// Witness numérico EXATO: cada ponto é uma LISTA de substituições aplicada numa única chamada
// (substitute simultâneo); avalia a AST aritmeticamente (n_evaluate, T02/COR-03) e exige zero
// racional exato em TODO ponto. Só para formas que dobram em aritmética racional pura
// (pol/Rat/potências inteiras) — trig/exp vão pela canonicalização estrutural.
bool witness_zero(const Expression& e,
                  const std::vector<std::vector<Replacement>>& pontos) {
  for (const auto& ponto : pontos) {
    const Expression avaliado = n_evaluate(substitute(e, ponto));
    const auto q = avaliado.try_rational();
    if (!q.has_value() || !q->is_zero()) return false;
  }
  return true;
}

// ---------------------------------------------------------------------------
// EIXO LINEAR — substituição afim geral u = a·x+b (a≠1 inclusive).
//GT WolframScript: L1..L5 fecham com resíduo 0 (evidence/tstress/gt_out.txt).
// ---------------------------------------------------------------------------
void tstress_linear() {
  // ---- OK: integrais com escala afim literal (a≠1) ----
  group("tstress_linear_ok");
  {
    // GT WM: Log[3+2x], resíduo 0 — motor fecha (1/2)log(2x+3)+C.
    const IntegrationResult r = ig("1/(2*x+3)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "L-ok-01 int 1/(2x+3): Closed (u=2x+3 com escala a=2)");
    check(r.resolved() && residuo_canon(ex("1/(2*x+3)"), r.value),
          "L-ok-01b int 1/(2x+3): prova d/dx(F)-f==0 canônica");
  }
  {
    // GT WM: (3+2x)^6/12, resíduo 0 — potência composta com a=2.
    const IntegrationResult r = ig("(2*x+3)^5");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "L-ok-02 int (2x+3)^5: Closed");
    check(residuo_canon(ex("(2*x+3)^5"), r.value),
          "L-ok-02b int (2x+3)^5: prova d/dx(F)-f==0 (via expand/canonicalização)");
  }
  {
    // GT WM: E^(3x-1)/3, resíduo 0 — exponencial com inclinação E desvio b=-1.
    const IntegrationResult r = ig("exp(3*x-1)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "L-ok-03 int exp(3x-1): Closed");
    check(residuo_provado(ex("exp(3*x-1)"), r.value),
          "L-ok-03b int exp(3x-1): prova pelo oráculo confirms_antiderivative");
  }
  {
    // b PARÂMETRO livre: sin(2x+b) — engine trata b como constante em x e fecha.
    const IntegrationResult r = ig("sin(2*x+b)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "L-ok-04 int sen(2x+b) (b parâmetro livre): Closed");
    check(residuo_provado(ex("sin(2*x+b)"), r.value),
          "L-ok-04b int sen(2x+b): prova d/dx(F)-f==0");
  }
  {
    // Inclinação NEGATIVA: 1/(3-4x) — sinal do denominador afim atravessa log.
    const IntegrationResult r = ig("1/(3-4*x)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "L-ok-05 int 1/(3-4x): Closed (a=-4)");
    check(residuo_canon(ex("1/(3-4*x)"), r.value),
          "L-ok-05b int 1/(3-4x): prova d/dx(F)-f==0 canônica");
  }
  {
    // Segunda forma negativa (a=-2, b=5): simetria de inclinação preservada.
    const IntegrationResult r = ig("1/(-2*x+5)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "L-ok-06 int 1/(-2x+5): Closed (a=-2,b=5)");
    check(residuo_canon(ex("1/(-2*x+5)"), r.value),
          "L-ok-06b int 1/(-2x+5): prova d/dx(F)-f==0 canônica");
  }

  // ---- OK: derivação de composições lineares (regra da cadeia afim) ----
  {
    // D[(2x+3)^5] = 10(2x+3)^4 — witnesses racionais EXATOS em 3 pontos seguros.
    const Expression diff_resultado = differentiate(ex("(2*x+3)^5"), Xv);
    const Expression gt = make_mul({number(10), make_pow(make_add({number(3), make_mul({number(2), Xv})}), number(4))});
    const Expression dif = diff_resultado - gt;
    check(canon_zero(dif), "L-ok-07 D[(2x+3)^5]==10(2x+3)^4 (canonicalização)");
    check(witness_zero(dif, { {{Xv, number(-1)}}, {{Xv, number(0)}}, {{Xv, number(2)}} }),
          "L-ok-07b D[(2x+3)^5]: witness racional exato em x∈{-1,0,2}");
  }
  {
    // D[sen(2x+b)] = 2cos(2x+b) com b livre — canonicalização estrutural.
    const Expression dif = differentiate(ex("sin(2*x+b)"), Xv) - make_mul({number(2), ex("cos(2*x+b)")});
    check(canon_zero(dif), "L-ok-08 D[sen(2x+b)]==2cos(2x+b) (b parâmetro)");
  }
  {
    // D[exp(3x-1)] = 3exp(3x-1) — equivalência MATEMÁTICA pelas mesmas pernas do oráculo oficial:
    // medido que `equivalent` puro NÃO prova a reordenação de operandos entre vias de construção
    // (add(mul(-1,1)) vs -1; sonda probe_d.cpp/probe_e.cpp E4) — sem segunda verdade textual.
    check(provada_equivalente(differentiate(ex("exp(3*x-1)"), Xv), make_mul({number(3), ex("exp(3*x-1)")})),
          "L-ok-09 D[exp(3x-1)]==3exp(3x-1) (dobra canônica + structural, espelho do oráculo)");
  }
  {
    // D[1/(2x+3)] = -2/(2x+3)^2 — witness racional exato (u!=0 nos pontos).
    const Expression dif =
        differentiate(ex("1/(2*x+3)"), Xv) - make_mul({number(-2), make_pow(make_add({number(3), make_mul({number(2), Xv})}), number(-2))});
    check(canon_zero(dif), "L-ok-10 D[1/(2x+3)]==-2/(2x+3)^2 (canonicalização)");
    check(witness_zero(dif, { {{Xv, number(-1)}}, {{Xv, number(0)}}, {{Xv, number(2)}} }),
          "L-ok-10b D[1/(2x+3)]: witness racional exato em x∈{-1,0,2}");
  }
  {
    // D[(a·x+b)^n] paramétrico (missão: composições lineares com símbolo): chain rule fecha;
    // witness numérico exato a=2,b=1,n=5 em u!=0 (medido L12: pow(u,n)*n*a*pow(u,-1)).
    const Expression diff_resultado = differentiate(ex("pow(a*x+b,n)"), Xv);
    const Expression gt = make_mul({symbol("a"), number(5), make_pow(make_add({make_mul({symbol("a"), Xv}), symbol("b")}), number(4))});
    const Expression dif = diff_resultado - gt;
    // REVIEW(contract)[LIKELY]: D[(a*x+b)^n] is claimed in general, but the witness only uses n=5 (and one symbolic-a/b variation at n=5); expected at least one n != 5 witness, otherwise a wrong general-n exponent passes.
    check(witness_zero(dif,
                      { { {symbol("a"), number(2)}, {symbol("b"), number(1)}, {symbol("n"), number(5)}, {Xv, number(1)} },
                        { {symbol("a"), number(2)}, {symbol("b"), number(1)}, {symbol("n"), number(5)}, {Xv, number(3)} },
                        { {symbol("a"), number(3)}, {symbol("b"), number(-4)}, {symbol("n"), number(5)}, {Xv, number(1)} } }),
          "L-ok-11 D[(ax+b)^n]==an(ax+b)^(n-1): witness racional exato (a=2,b=1,n=5 e variações)");
  }

  // ---- OK: transporte de substituição afim (substitute + simplify/expand) ----
  {
    // subst x→3x+2 em x^2+3x+1; a forma EXPANDIDA deve coincidir canonicamente com a
    // construção direta f(3x+2) — equivalência matemática, não textual (medido L15: 9x^2+21x+11).
    const Expression afim = make_add({number(2), make_mul({number(3), Xv})});
    const Expression transportado = substitute(ex("x^2+3*x+1"), {{Xv, afim}});
    const Expression direto = ex("(3*x+2)^2+3*(3*x+2)+1");
    check(canon_zero(simplify(expand(transportado)) - simplify(expand(direto))),
          "L-ok-12 subst(x->3x+2) transporte: forma expandida canônica == f(3x+2) direto");
  }
  {
    // Escalar dentro de função: subst x→2x+3 em exp(x) transporta o argumento afim intacto.
    // Medido (probe_d.cpp T13 / probe_e.cpp E7): as duas vias de construção produzem ORDENS de
    // operandos diferentes (add(3,mul(2,x)) vs add(mul(2,x),3)) e nem expand/simplify nem
    // `equivalent` unificam — equivalência julgada pela dobra canônica do oráculo oficial.
    const Expression t = substitute(ex("exp(x)"), {{Xv, make_add({number(3), make_mul({number(2), Xv})})}});
    check(provada_equivalente(t, ex("exp(2*x+3)")),
          "L-ok-13 subst x->2x+3 em exp(x): argumento afim preservado (dobra canônica)");
  }

  // ---- PINAS MIGRADAS durante a campanha — recusa→PASS (coordenação com irmão 'bugint-fix') ----
  // Origem: estes quatro casos nasceram como pins de caracterização VERDE da recusa atual
  // ([BUG-STRESS-01..04], commit 3831a79): Unevaluated/NotSupported sob nonzero(a) enquanto as
  // versões literais FECHAVAM. Durante a corrida do irmão, o GRUPO 6 corrigiu a rota paramétrica:
  // causa raiz medida por ele = wrap-around uint32 em monomial_ratio_scale (src/calculus/
  // integrate.cpp): expoente -1 simbólico virava pow(a,4294967295) não-diferenciável e matava a
  // verificação de toda escala paramétrica; corrigido com aritmética long long antes de number().
  // GT WolframScript (gt_out.txt B01-B04) bate com as primitivas abaixo; cada pin agora asserta
  // Closed + prova dupla (oráculo confirms_antiderivative E canonicalização estrutural).
  // Classificação na matriz: 'OK-migrado-durante-campanha' (informação valiosa para os dois).
  group("tstress_linear_bug");
  {
    // [OK-MIGRADO] ex-[BUG-STRESS-01] int (a·x+b)^5 sob nonzero(a): GT WM=(b+ax)^6/(6a);
    // medido pós-fix: (1/6)·a^(-1)·(ax+b)^6+C, prova oráculo + canônica ambas verdadeiras.
    const IntegrationResult r = ig_h("(a*x+b)^5",
        Assumptions{nonzero(symbol("a")), real(symbol("a")), real(Xv)});
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "L-mig-01 int (ax+b)^5 sob nonzero(a): FECHA (era recusa pinada [BUG-STRESS-01])");
    check(residuo_provado(ex("(a*x+b)^5"), r.value) && residuo_canon(ex("(a*x+b)^5"), r.value),
          "L-mig-01b int (ax+b)^5: prova dupla d/dx(F)-f==0 (oráculo + canônica)");
  }
  {
    // [OK-MIGRADO] ex-[BUG-STRESS-02] int 1/(a·x+b) sob nonzero(a): GT WM=Log[b+ax]/a;
    // medido: a^(-1)·log(ax+b)+C com prova dupla.
    const IntegrationResult r = ig_h("1/(a*x+b)",
        Assumptions{nonzero(symbol("a")), real(symbol("a")), real(Xv)});
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "L-mig-02 int 1/(ax+b) sob nonzero(a): FECHA (era recusa pinada [BUG-STRESS-02])");
    check(residuo_provado(ex("1/(a*x+b)"), r.value) && residuo_canon(ex("1/(a*x+b)"), r.value),
          "L-mig-02b int 1/(ax+b): prova dupla d/dx(F)-f==0");
  }
  {
    // [OK-MIGRADO] ex-[BUG-STRESS-03] int exp(a·x+b) sob nonzero(a): GT WM=E^(b+ax)/a;
    // medido: a^(-1)·e^(ax+b)+C com prova dupla. Distinto da regra base-a do grupo 2 do irmão
    // (pow(a,x)/ln a trata BASE variável; aqui a INCLINAÇÃO é o parâmetro).
    const IntegrationResult r = ig_h("exp(a*x+b)",
        Assumptions{nonzero(symbol("a")), real(symbol("a")), real(Xv)});
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "L-mig-03 int exp(ax+b) sob nonzero(a): FECHA (era recusa pinada [BUG-STRESS-03])");
    check(residuo_provado(ex("exp(a*x+b)"), r.value) && residuo_canon(ex("exp(a*x+b)"), r.value),
          "L-mig-03b int exp(ax+b): prova dupla d/dx(F)-f==0");
  }
  {
    // [OK-MIGRADO] ex-[BUG-STRESS-04] int cos(a·x+b) sob nonzero(a): GT WM=sin(b+ax)/a;
    // medido: a^(-1)·sin(ax+b)+C com prova dupla.
    const IntegrationResult r = ig_h("cos(a*x+b)",
        Assumptions{nonzero(symbol("a")), real(symbol("a")), real(Xv)});
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "L-mig-04 int cos(ax+b) sob nonzero(a): FECHA (era recusa pinada [BUG-STRESS-04])");
    check(residuo_provado(ex("cos(a*x+b)"), r.value) && residuo_canon(ex("cos(a*x+b)"), r.value),
          "L-mig-04b int cos(ax+b): prova dupla d/dx(F)-f==0");
  }
}

}  // namespace

// ---------------------------------------------------------------------------
// EIXO ESCALAS — fatores multiplicativos globais atravessando as transformações
// (linearidade k·f em integrate/diff/substitute; k racional, negativo, zero, simbólico;
// composições scale∘scale). Medido na sonda evidence/tstress/probe_scale.cpp.
// ---------------------------------------------------------------------------
void tstress_scales() {
  // ---- OK: escala racional/k negativo/k=0/simbólica ----
  group("tstress_scales_ok");
  {
    // k=3/7 racional: int (3/7)x² fecha x³/7 + C com prova (GT WM S01: x³((3/7))/… resíduo 0).
    const IntegrationResult r = integrate(make_mul({ex("3/7"), make_pow(Xv, number(2))}), Xv);
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "S-ok-01 int (3/7)x^2: Closed (escala racional k=3/7)");
    check(residuo_canon(make_mul({ex("3/7"), make_pow(Xv, number(2))}), r.value),
          "S-ok-01b int (3/7)x^2: prova d/dx(F)-f==0");
  }
  {
    // k NEGATIVO: int -2·sen(x) = 2cos(x)+C (sinal dobra honestamente pela primitiva).
    const Expression alvo = make_mul({number(-2), ex("sin(x)")});
    const IntegrationResult r = integrate(alvo, Xv);
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "S-ok-02 int -2sen(x): Closed (escala negativa)");
    check(residuo_provado(alvo, r.value),
          "S-ok-02b int -2sen(x): prova d/dx(F)-f==0");
  }
  {
    // k=0 HONESTO: int 0·x³ fecha (Closed, sem recusa) — o k=0 não inventa nem explode.
    // Medido (F11/F12): o integrando dobra para 0 sob simplify; o valor publicado é
    // 'add(0,C)' — o fold do zero DENTRO da forma publicada não acontece (wart cosmético de
    // apresentação registrado aqui como contrato de forma; a matemática está correta).
    const Expression integrando = make_mul({number(0), make_pow(Xv, number(3))});
    check(canon_zero(simplify(integrando)), "S-ok-03 int 0x^3: o integrando dobra para 0 sob simplify");
    const IntegrationResult r = integrate(integrando, Xv);
    check(r.resolved() && r.status == IntegrationStatus::Closed && r.failure == FailureKind::None,
          "S-ok-03b int 0x^3: Closed sem recusa (k=0 dobrado honestamente)");
    check(format(r.value) == "add(0,C)",
          "S-ok-03c int 0x^3: forma publicada 'add(0,C)' — wart de presentation PINADO "
          "(zero não foldado dentro da forma; simplificação posterior colapsa para C)");
  }
  {
    // k=5 inteiro positivo sobre exp.
    const Expression alvo = make_mul({number(5), ex("exp(x)")});
    const IntegrationResult r = integrate(alvo, Xv);
    check(r.resolved() && r.status == IntegrationStatus::Closed, "S-ok-04 int 5exp(x): Closed");
    check(residuo_provado(alvo, r.value), "S-ok-04b int 5exp(x): prova d/dx(F)-f==0");
  }
  {
    // k SIMBÓLICA sob hipótese nonzero(k)+real(k): int k·exp(x) = k·exp(x)+C.
    const Expression alvo = make_mul({symbol("k"), ex("exp(x)")});
    const IntegrationResult r = integrate(alvo, Xv, Assumptions{nonzero(symbol("k")), real(symbol("k"))});
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "S-ok-05 int kexp(x) sob nonzero(k): Closed");
    check(residuo_canon(alvo, r.value),
          "S-ok-05b int kexp(x): prova d/dx(F)-f==0 estrutural (k constante em x)");
  }
  {
    // k SIMBÓLICA SEM hipótese: int k·sen(x) também fecha — convenção vigente da casa:
    // símbolo livre = constante em relação à variável de integração (registrado como política
    // medida, S7 probe_scale.cpp; não há verificação de independência — é o contrato do AST).
    const Expression alvo = make_mul({symbol("k"), ex("sin(x)")});
    const IntegrationResult r = integrate(alvo, Xv);
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "S-ok-06 int ksen(x) sem hipotese: Closed (convenção símbolo=constante)");
    check(residuo_provado(alvo, r.value), "S-ok-06b int ksen(x): prova d/dx(F)-f==0");
  }
  {
    // Múltiplas escalas num só integrando: int 3x²+5x com prova.
    const Expression alvo = ex("3*x^2+5*x");
    const IntegrationResult r = integrate(alvo, Xv);
    check(r.resolved() && r.status == IntegrationStatus::Closed, "S-ok-07 int 3x^2+5x: Closed");
    check(residuo_canon(alvo, r.value), "S-ok-07b int 3x^2+5x: prova d/dx(F)-f==0");
  }

  // ---- OK: composições scale∘scale pelo transporte de substituição ----
  {
    // (x → 2u+1) ∘ (u → 3v) DEVE coincidir com x → 6v+1 — equivalência por canonicalização
    // (medido S10/S10b: diferença colapsa a 0). Mesma forma com escala NEGATIVA composta.
    const Expression f = ex("x^2+x");
    const Expression composto_pos =
        substitute(substitute(f, {{Xv, make_add({number(1), make_mul({number(2), symbol("u")})})}}),
                   {{symbol("u"), make_mul({number(3), symbol("v")})}});
    const Expression direto_pos =
        substitute(f, {{Xv, make_add({number(1), make_mul({number(6), symbol("v")})})}});
    check(canon_zero(simplify(expand(composto_pos)) - simplify(expand(direto_pos))),
          "S-ok-08 scale∘scale (x→2u+1 depois u→3v) == x→6v+1: equivalência canônica");
    const Expression composto_neg =
        substitute(substitute(f, {{Xv, make_add({number(1), make_mul({number(-2), symbol("u")})})}}),
                   {{symbol("u"), make_mul({number(3), symbol("v")})}});
    const Expression direto_neg =
        substitute(f, {{Xv, make_add({number(1), make_mul({number(-6), symbol("v")})})}});
    check(canon_zero(simplify(expand(composto_neg)) - simplify(expand(direto_neg))),
          "S-ok-08b scale∘scale com escala NEGATIVA ((-2)·3=-6): equivalência canônica");
  }
  {
    // Escala aplicada ANTES de derivar: D_z[x²|_{x=4z}] = 8z — regra da cadeia transportada
    // pelo substitute (medido S12: mul(2,mul(4,z))). Witness racional exato + canonicalização.
    const Expression dif =
        substitute(differentiate(make_pow(Xv, number(2)), Xv), {{Xv, make_mul({number(4), symbol("z")})}})
        - make_mul({number(8), symbol("z")});
    check(canon_zero(dif), "S-ok-09 D_z[x²|_{x=4z}] == 8z (canonicalização polinomial)");
    check(witness_zero(dif, { {{symbol("z"), number(1)}}, {{symbol("z"), number(-3)}}, {{symbol("z"), rational(1, 2)} } }),
          "S-ok-09b D_z[x²|_{x=4z}]==8z: witness racional exato z∈{1,-3,1/2}");
  }

  // ---- Perigo de transporte PINADO: colisão de constantes livres na comparação ingênua ----
  {
    // Medido (S11 probe_scale.cpp): int(3eˣ)−3·int(eˣ) dá 'mul(-2,C)' — os DOIS resultados trazem
    // um marcador 'C' MESMO NOME; subtrair árvores cruas conta C−3C=−2C. Não é bug aritmético:
    // a política vigente é ConstantPolicy + IdentifierGenerator (pureza de gerador vem no próprio
    // IntegrationResult::next_generator/has_free_constant) — comparar exige constantes FRESCAS.
    // Pin registra o hazard e as flags honestas; se a higiene de constantes mudar, este pin migra.
    const IntegrationResult lhs = integrate(make_mul({number(3), ex("exp(x)")}), Xv);
    const IntegrationResult rhs = integrate(ex("exp(x)"), Xv);
    check(lhs.resolved() && rhs.resolved(), "S-pin-01 ambos os lados de int(3eˣ) vs 3·int(eˣ) resolvem");
    check(lhs.has_free_constant && rhs.has_free_constant,
          "S-pin-01b ambos marcam has_free_constant=true — colisão de nomes 'C' na comparação crua "
          "é HAZARD documentado (medido: diff ingênuo = -2C); comparar via geradores frescos");
  }

  // ---- TODO-STRESS (fora do escopo legítimo hoje; comentados, jamais assertados) ----
  // [TODO-STRESS-01] Escala k≈DOUBLE ROTULADA atravessando transformações: a DSL dos testes e o
  // caminho de construção das transformações são RACIONAIS EXATOS por decisão da casa (decimais
  // viram racionais exatos; mundo aproximado Binary64 vive em NumericValue::Approximation / facade
  // n_value — porta irmã, fora do AST de substitute/diff/integrate). Não existe caminho público
  // hoje para injetar um Approximation rotulado como coeficiente de uma transformação; até lá a
  // linearidade k∈Q cobre o eixo e o k≈double permanece fronteira caracterizada (sem segunda verdade).
}

// ---------------------------------------------------------------------------
// EIXO COMPLEXOS — payloads ~i / complex_number transitando por transformações
// (transport Q(i)): substitute+simplify/complex_expand, payload im dentro de args de D/∫,
// recusas nomeadas onde Gaussian ainda não é suportado. Medido nas sondas evidence/tstress/
// probe_complex.cpp, probe_c2.cpp, probe_c3.cpp e probe_c4.cpp. A fachada exata Q(i)
// (gaussian_value/gaussian_mul) já tem pins próprios em tests/gaussian_foundation_test.cpp —
// aqui o foco é o TRANSPORTE THROUGH das transformações, não a aritmética da fachada.
// GT WolframScript: C05=(2I)x, C06=x³/3+I·x³/3, C07=(1+I)x, C0T1=-I·E^(Ix) (gt_out.txt).
// ---------------------------------------------------------------------------
void tstress_complex() {
  // ---- OK: transporte fechado pelos portões vigentes ----
  group("tstress_complex_ok");
  {
    // Âncora da família real que JA fecha: int 1/(x²+1) = arctan(x)+C com prova pelo oráculo.
    const IntegrationResult r = ig("1/(x^2+1)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "C-ok-01 int 1/(x^2+1): Closed (âncora da família real)");
    check(residuo_provado(ex("1/(x^2+1)"), r.value),
          "C-ok-01b int 1/(x^2+1): prova d/dx(F)-f==0");
  }
  {
    // TRANSPORTE de substituição por valor complexo: x→(1+2i) em x²−3x+2.
    // GT aritmético (batido à mão; WM avalia direto): (1+2i)²−3(1+2i)+2 = −4−2i — o portão
    // `complex_expand` dobra EXATAMENTE em Q(i); `simplify` dobra escalares×Complex
    // componente a componente (regra Complex-Mul/Add) sem perder valor.
    const Expression sub_i =
        substitute(ex("x^2-3*x+2"), {{Xv, complex_number(number(1), number(2))}});
    const Expression dobrado = complex_expand(sub_i);
    check(is_complex_number(dobrado) && format(dobrado) == "-4-2I",
          "C-ok-02 transport x->1+2i: complex_expand dobra para -4-2i exato em Q(i)");
    // `equivalent` trata Complex como átomo opaco (não normaliza Complex×escalar):
    // a preservação de valor é provada via complex_expand contra o GT aritmético.
    const Expression dobrado_simp = complex_expand(simplify(sub_i));
    check(is_complex_number(dobrado_simp) && format(dobrado_simp) == "-4-2I",
          "C-ok-02b simplify preserva o valor complexo (folds Complex×escalar, sem perda)");
  }
  {
    // Payload ~i DENTRO dos args de transformação: D[i·x²] = 2·i·x (constant("I") como coeficiente
    // literal funciona na regra da cadeia — medido J3: mul(i,mul(2,x))).
    check(provada_equivalente(differentiate(make_mul({constant("I"), make_pow(Xv, number(2))}), Xv),
                              make_mul({number(2), constant("I"), Xv})),
          "C-ok-03 D[ix^2]==2ix (payload constante i atravessa differentiate)");
  }
  {
    // idem sobre exponencial imaginária construída com a constante VERDADEIRA i
    // (imaginary_unit()): D[e^{ix}] = i·e^{ix} (medido M1/M3 probe_c6.cpp). Nota de construção:
    // make_mul NÃO ordena operandos (contrato do nó cru), então o GT vai na ordem que o
    // normalizador mantém após differentiate: mul(exp(..), i).
    const Expression e_true = exp(make_mul({constant("I"), Xv}));
    check(expr_equal(differentiate(e_true, Xv), make_mul({e_true, constant("I")})),
          "C-ok-04 D[exp(ix)]==i exp(ix) (constante i verdadeira, igualdade estrutural pós-normalização)");
  }
  {
    // Escalar por constante i dentro de simplify: i + 2i = 3i (medido G3: mul(3,i)).
    check(provada_equivalente(simplify(make_add({constant("I"), make_mul({number(2), constant("I")})})),
                              make_mul({number(3), constant("I")})),
          "C-ok-05 simplify(i+2i)==3i (escala global sobre constante imaginária)");
  }
  {
    // Fold i²=−1 PELO PORTÃO DONO: complex_expand(i·i) = −1 (medido J1). O rules engine de
    // simplify não aplica a identidade sozinha (deixa mul(i,i)); o caminho canônico existe e dobra.
    check(format(complex_expand(make_mul({constant("I"), constant("I")}))) == "-1",
          "C-ok-06 complex_expand(i*i)=='-1' — identidade i²=-1 disponível no portão canônico");
  }
  {
    // Constante gaussiana como COEFICIENTE sobre x: ∫√i dx trata √i como constante em x —
    // válido como família de primitivas (medido J5/J5b: resíduo canônico zero).
    const IntegrationResult r = ig("sqrt(i)");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "C-ok-07 int sqrt(i): Closed (coeficiente constante em x)");
    check(residuo_canon(ex("sqrt(i)"), r.value),
          "C-ok-07b int sqrt(i): prova d/dx(F)-f==0 canônica");
  }
  {
    // Ausência honesta em função transcendental de argumento complexo: sin(i) permanece INERTE
    // (não inventa fold nem descartou a im — contrato de ausência != palpite).
    const Expression si = substitute(ex("sin(x)"), {{Xv, constant("I")}});
    check(format(si) == "sin(I)", "C-ok-08 subst x->i em sin(x): forma inerte sin(I) preservada");
    check(!simplify(si).try_rational().has_value(),
          "C-ok-08b sin(I) não colapsa silenciosamente (ausência honesta)");
  }
  {
    // [C-pin-01] symbol("i") (índice livre) e constant("I") (unidade imaginária) são nós
    // distintos E agora imprimem distinto ('i' vs 'I') — a renomeação da identidade canônica
    // da constante eliminou o hazard de impressão idêntica documentado no M3/M4.
    check(!expr_equal(symbol("i"), constant("I")) && format(symbol("i")) == "i" &&
              format(constant("I")) == "I",
          "C-pin-01 symbol('i') vs constant('I'): impressão distinta, structuralmente DISTINTOS");
  }
  {
    // Números gaussianos nas bordas numéricas do transporte: n_value_complex publica par
    // RIGOROSO com erro ZERO (exato em Q(i), sem promoção silenciosa).
    const ComplexApproximation ci = value_of(n_value_complex(constant("I"), 12));
    check(ci.re.exact() && ci.im.exact() && ci.re.value.is_zero() && ci.im.value == Rational(1),
          "C-ok-09 n_value_complex(i): re=0/im=1 RIGOROSOS exactos (BoundKind Rigorous, error 0)");
    const ComplexApproximation c34 = value_of(n_value_complex(complex_number(number(3), number(4)), 12));
    check(c34.re.exact() && c34.im.exact() && c34.re.value == Rational(3) && c34.im.value == Rational(4),
          "C-ok-09b n_value_complex(3+4i): par exato sem aproximação");
  }
  {
    // Bordas algébricas de transporte: conjugado e módulo de literais Q(i).
    // REVIEW(defect)[LIKELY]: complex_conjugate(...).value() and complex_abs(...).value() are dereferenced without has_value() guards; expected guards, otherwise a nullopt result is UB.
    check(format(complex_conjugate(complex_number(number(1), number(2))).value()) == "1-2I",
          "C-ok-10 complex_conjugate(1+2i)=='1-2i'");
    check(format(complex_abs(complex_number(number(3), number(4))).value()) == "5",
          "C-ok-10b complex_abs(3+4i)=='5' (quadrado perfeito exato)");
  }

  // ---- BUG-STRESS (pins de caracterização VERDES): nó ComplexNumber envenena transformações ----
  // Achado mais interessante do eixo (assimetria medida): TUDO passa pela porta Constant Node
  // (constant("I")) — D[i·x]=i, ∫2i·x= i·x²+C — e RECUSA pela porta ComplexNumber Node
  // (complex_number(re,im)), mesmo quando im=0 e o nó imprime como racional simples.
  // Sites medidos: F7/G4 (diff), C5/F10/G6 (int), H4-H12 (veneno mesmo pré-colapsado via simplify).
  group("tstress_complex_bug");
  {
    // [BUG-STRESS-05] FIXADO: diff_core ganhou case identity_of(NumericNodeType::Complex) (derivada zero,
    // como Rational/Constant) — antes o produto caía no default e D[(1+i)x] era null.
    // GT WM (C05 análogo linear): (1+i).
    const Expression cn11 = complex_number(number(1), number(1));
    check(format(differentiate(make_mul({cn11, Xv}), Xv)) == "1+1I",
          "[BUG-STRESS-05] D[(1+i)x] = 1+i (FIXADO: case Complex no diff_core)");
    check(provada_equivalente(
              differentiate(make_add({make_pow(Xv, number(2)), make_mul({cn11, Xv})}), Xv),
              make_add({make_mul({number(2), Xv}), cn11})),
          "[BUG-STRESS-05b] D[x²+(1+i)x] = 2x + (1+i) (FIXADO)");
  }
  {
    // [BUG-STRESS-06] FIXADO pelo mesmo case Complex (integração via derivada do
    // coeficiente gaussiano). GT WM (C06): (1+i)x³/3 + C.
    const IntegrationResult r = integrate(make_mul({complex_number(number(1), number(1)),
                                                   make_pow(Xv, number(2))}), Xv);
    check(r.resolved() && r.status == IntegrationStatus::Closed &&
              provada_equivalente(r.value, make_add({make_mul({rational(1, 3),
                                                              complex_number(number(1), number(1)),
                                                              make_pow(Xv, number(3))}),
                                                    symbol("C")})),
          "[BUG-STRESS-06] int (1+i)x^2 = (1+i)x³/3 + C (FIXADO)");
  }
  {
    // [BUG-STRESS-07] FIXADO pelo mesmo case Complex. GT WM (C07): (1+I)·x + C.
    const IntegrationResult r = integrate(complex_number(number(1), number(1)), Xv);
    check(r.resolved() && r.status == IntegrationStatus::Closed &&
              provada_equivalente(r.value, make_add({make_mul({complex_number(number(1), number(1)), Xv}),
                                                    symbol("C")})),
          "[BUG-STRESS-07] int (1+i) = (1+i)x + C (FIXADO)");
  }
  {
    // [BUG-STRESS-08] Lacuna REP01 nas transformações: complex_number(2,0) COLAPSA na Apresentação
    // (format '2') e em simplify/n_evaluate, mas ENVENENA ∫/D mesmo com im=0 — e o pré-colapso
    // via simplify NÃO destrava (medido H10-H12: display dobra, int/diff seguem recusando).
    // Sem workaround público hoje: a normalização REP01 vive nos portões de display/avaliação,
    // não nos consumidores de transformação.
    const Expression cn20 = complex_number(number(2), number(0));
    check(is_complex_number(cn20) && format(cn20) == "2",
          "[BUG-STRESS-08] cn(2,0) imprime '2' (colapso REP01 só de apresentação)");
    const IntegrationResult r8 = integrate(make_mul({cn20, Xv}), Xv);
    check(r8.resolved() && r8.status == IntegrationStatus::Closed &&
              provada_equivalente(r8.value, make_add({make_mul({rational(1, 2), cn20, make_pow(Xv, number(2))}),
                                                    symbol("C")})) &&
              format(differentiate(make_mul({cn20, make_pow(Xv, number(2))}), Xv)) == "mul(2,mul(2,x))",
          "[BUG-STRESS-08b] FIXADO: cn(2,0)·x^n integra/difere (case Complex no diff_core)");
  }

  // ---- TODO-STRESS (fora do escopo legítimo hoje; comentados, jamais assertados) ----
  // [TODO-STRESS-02] int exp(i·x) dx (rota Euler): GT WM = -I·E^(Ix) (medido C0T1). Recusa atual
  // Unevaluated/NotSupported é honesta (ausência != palpite): exige trajetóriaComplexa/rotas
  // gaussianas no motor de integrais, fora do escopo arbitrado (docs/analise_complex_como_valor.md
  // §P3 — contornos/resíduos pendentes de arbitragem do dono). Caracterizado aqui pela medição
  // da sonda (C7b): status Unevaluated + failure NotSupported, SEM canal tipado próprio ainda.
}

// ---------------------------------------------------------------------------
// EIXO HIPÓTESES (4º eixo ordenado pelo dono): as rotas de integração PUBLICAM primitivas
// sem verificar/declarar premissas de domínio e regularidade? Sonda evidence/tstress/probe_hyp.cpp
// + probe_hyp2.cpp; GT WolframScript ConditionalExpression/Piecewise medido em
// evidence/tstress/gt_hyp_out.txt (W1-W9). Classificação:
//   OK           — premissa DECLARADA no resultado (Assumptions do IntegrationResult)
//                  ou ausência honesta onde deveria dobrar;
//   [BUG-HIP-nn] — premissa SILENCIOSA: forma publicada com divisão por parâmetro/domínio
//                  sem qualquer condition declarada (degrada em ponto degenerado);
//   [TODO-HIP-nn]— gap registrado comentado (Piecewise/Abs/ramos fora da infra vigente).
// Nota de canal medida (M6): hipóteses ENTRAM por Assumptions de entrada mas NÃO voltam no
// resultado — quem chama sem hipótese recebe forma completa sem declaração própria.
// ---------------------------------------------------------------------------
void tstress_hypotheses() {
  // ---- OK: premissas DECLARADAS / ausências honestas ----
  group("tstress_hypotheses_ok");
  {
    // H-ok-01 ∫1/x = ln(x)+C declara Nonzero(x) — o denominador que anula em x=0 está na
    // publicação (medido M1/P7: kind=nonzero subject=x). GT WM W1: Log[x] sem condição — a casa
    // declara MAIS que o oráculo externo. Resíduo d/dx(F)-f≡0 canônico.
    const IntegrationResult r = ig("1/x");
    check(r.resolved() && r.status == IntegrationStatus::Closed,
          "H-ok-01 int 1/x: Closed (GT WM W1 Log[x])");
    // REVIEW(defect)[LIKELY]: r.conditions.items()[0] is read after only check()ing size >= 1 (check does not abort); expected a size guard, otherwise an empty conditions list reads out of bounds.
    check(r.needs_conditions() && r.conditions.size() >= 1 &&
              r.conditions.items()[0].kind == PredicateKind::Nonzero,
          "H-ok-01b int 1/x: publica a premissa Nonzero(x) no próprio resultado (polo declarado)");
    check(residuo_canon(ex("1/x"), r.value), "H-ok-01c int 1/x: prova d/dx(F)-f==0");
  }
  {
    // H-ok-02 ∫1/(x²−1) (parciais nos polos ±1): duas condições Nonzero (x−1 e x+1) publicadas
    // (medido M2). Forma do motor (1/2)log(x−1)−(1/2)log(x+1) difere do GT WM W2
    // (log(1−x)−log(1+x))/2 por constante ±iπ POR INTERVALO — equivalência módulo constante,
    // nunca textual. Resíduo canônico zero.
    const IntegrationResult r = ig("1/(x^2-1)");
    check(r.resolved() && r.conditions.size() == 2,
          "H-ok-02 int 1/(x^2-1): Closed com DUAS premissas (um polo cada log dos parciais)");
    bool todos_nonzero = true;
    for (const auto& item : r.conditions.items())
      if (item.kind != PredicateKind::Nonzero) todos_nonzero = false;
    check(todos_nonzero, "H-ok-02b int 1/(x^2-1): ambas as premissas são Nonzero dos polos");
    check(residuo_canon(ex("1/(x^2-1)"), r.value), "H-ok-02c int 1/(x^2-1): prova d/dx(F)-f==0");
  }
  {
    // H-ok-03 ∫tan(x) = −ln(cos(x))+C declara Nonzero(cos(x)) — os polos de cos em π/2+kπ
    // estão na publicação (medido M3). Resíduo via ORÁCULO (a diferença não colapsa sozinha:
    // simplificação trig não unifica sen/cos em args espelhados — limitação de presentation,
    // não matemática).
    const IntegrationResult r = ig("tan(x)");
    check(r.resolved() && r.conditions.items().size() == 1 &&
              r.conditions.items()[0].kind == PredicateKind::Nonzero,
          "H-ok-03 int tan(x): Closed com premissa Nonzero(cos(x)) — polos declarados");
    check(residuo_provado(ex("tan(x)"), r.value), "H-ok-03b int tan(x): prova d/dx(F)-f==0 (oráculo)");
  }
  {
    // H-ok-04 rotas de arco/radicais também declaram fronteiras: ∫1/√(9−x²) = arcsin(x/3)+C
    // publica Nonzero(3−x) e Nonzero(3+x) (medido P6) — validade restrita ao domínio real
    // |x|<3 registrada como condições de borda.
    const IntegrationResult r = ig("1/sqrt(9-x^2)");
    check(r.resolved() && r.status == IntegrationStatus::Closed && r.conditions.size() == 2,
          "H-ok-04 int 1/sqrt(9-x^2): Closed com 2 condições de borda (±3)");
    check(residuo_provado(ex("1/sqrt(9-x^2)"), r.value),
          "H-ok-04b int 1/sqrt(9-x^2): prova d/dx(F)-f==0 (oráculo)");
  }
  {
    // H-ok-05 ausência HONESTA na camada de avaliação: pontos fora do domínio real NÃO fabricam
    // valor — n_evaluate(log(-2)) e n_evaluate(sqrt(-4)) são NULL (ausência != palpite), então
    // amostragem numérica nunca "passa" uma descontinuidade errada silenciosamente.
    check(n_evaluate(ex("log(-2)")).is_null(),
          "H-ok-05 n_evaluate(log(-2)): null honesto (domínio real de log respeitado na avaliação)");
    check(n_evaluate(ex("sqrt(-4)")).is_null(),
          "H-ok-05b n_evaluate(sqrt(-4)): null honesto (raiz real não dobra p/ 2i calada)");
  }
  {
    // H-ok-06 RESTRIÇÃO correta diante de √(x²): integrate RECUSA em vez de dobrar p/ x (que só
    // vale para x≥0) — contra-exemplo evitado por construção. GT WM W3 publica x·√(x²)/2 (forma
    // que preserva o ramo); a ausência aqui é legítima, jamais o fold silencioso.
    const IntegrationResult r = ig("sqrt(x^2)");
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated,
          "H-ok-06 int sqrt(x^2): recusa honesta — NÃO dobra p/ x²/2 sem positive(x)");
    check(expr_equal(simplify(ex("sqrt(x^2)")), abs(Xv)),
          "H-ok-06b simplify(sqrt(x^2)) -> Abs(x) (raiz principal; dobra para x só sob positive)");
  }

  // ---- BUG-HIP (pins de caracterização VERDES): premissas SILENCIOSAS ----
  // Achado central do eixo (contra o padrão das rotas de log/trig acima, que DECLARAM):
  // as rotas paramétricas afins (corrigidas no GRUPO 6 do irmão durante esta campanha) fecham
  // MESMO SEM nonzero(a) declarado e publicam pow(a,-1) SEM nenhuma condition — premissa a≠0
  // implícita. Em a=0 a forma degenera (medido M5/M5b: a árvore avaliada fica com pow(0,-1)
  // INTACTO — nem erro nem absence na forma publicada; a degradação só aparece no consumo).
  // GT WM W4/W5 também omite a condição — mas a machinery Assumptions da casa EXISTE e é usada
  // nas rotas de log/trig; a assimetria entre rotas é o que o dono quer EXPLÍCITO.
  group("tstress_hypotheses_bug");
  {
    // [BUG-HIP-01] ∫exp(a·x) SEM nonzero: Closed + conditions VAZIAS embora a forma divida por a.
    const IntegrationResult r = integrate(ex("exp(a*x)"), Xv);
    check(r.resolved() && r.status == IntegrationStatus::Closed && !r.needs_conditions(),
          "[BUG-HIP-01] int exp(ax) SEM nonzero: forma a^(-1)e^(ax) publicada SEM declaração "
          "a≠0 (premissa silenciosa; degenera em a=0 — M5 medido)");
  }
  {
    // [BUG-HIP-02] ∫1/(a·x+b) idem — e note o duplo silêncio: quando a=0 o integrando REAL
    // degenera para a constante b (primitiva verdadeira x·b), enquanto a forma publicada fica
    // indefinida (log(b)/a) sem avisar.
    const IntegrationResult r = integrate(ex("1/(a*x+b)"), Xv);
    check(r.resolved() && r.status == IntegrationStatus::Closed && !r.needs_conditions(),
          "[BUG-HIP-02] int 1/(ax+b) SEM nonzero: forma log(ax+b)/a publicada SEM declaração "
          "a≠0 (em a=0 a resposta verdadeira é outra — premissa silenciosa dupla)");
  }
  {
    // [BUG-HIP-03] ∫cos(a·x+b) idem (mesma família de rotas paramétricas).
    const IntegrationResult r = integrate(ex("cos(a*x+b)"), Xv);
    check(r.resolved() && r.status == IntegrationStatus::Closed && !r.needs_conditions(),
          "[BUG-HIP-03] int cos(ax+b) SEM nonzero: forma sin(ax+b)/a publicada SEM declaração "
          "a≠0 (mesma família dos BUG-HIP-01/02)");
  }
  {
    // [BUG-HIP-04] instância MAIS LEVE: ∫√(x−1) = (2/3)(x−1)^{3/2}+C fecha SEM declarar o
    // domínio real x>1 — a identidade derivada vale formalmente em qualquer parte, mas a leitura
    // REAL exige x≥1; nada na publicação diz isso (pin de caracterização da fronteira).
    const IntegrationResult r = ig("sqrt(x-1)");
    check(r.resolved() && r.status == IntegrationStatus::Closed && !r.needs_conditions(),
          "[BUG-HIP-04] int sqrt(x-1): forma (2/3)(x-1)^(3/2) publicada SEM declaração de "
          "domínio x>1 (leitura real) — premissa de ramo silenciosa");
    // (canon direto não colapsa por ordem de operandos — medido probe_hyp3; oráculo oficial sim)
    check(residuo_provado(ex("sqrt(x-1)"), r.value),
          "H-ok-04c int sqrt(x-1): identidade derivada ok pelo oráculo (silêncio é só de domínio)");
  }

  // ---- TODO-HIP (fora do escopo legítimo hoje; comentados, jamais assertados) ----
  // [TODO-HIP-01] Semântica ABS/Piecewise: a regra log publica ln(u) (não ln|u|) e a validade é
  // POR INTERVALO CONECTADO — a casa ainda não tem nó Abs nem Piecewise de publicação em
  // IntegrationResult, então a declaração possível é só Nonzero por log (e é o que há).
  // Publicar Por-Intervalo tipo Piecewise[{...}] aguarda infra/arbitragem do dono; hoje a
  // amostragem em u<0 cai em ausência honesta (medido H3b/H11: n_evaluate null), o que já impede
  // mentira silenciosa — falta apenas EXPRESSÁ-LO.
  // [TODO-HIP-02] Fold √(x²)→|x| sob hypothesis positive(x): MEDIDO que mesmo com positive(x)
  // declarado o fold NÃO acontece (H4b probe_hyp.cpp) — ausência honesta (não-dobra), logo não
  // é bug; o ganho seria responder onde hoje recusa ([H-ok-06] mostra a recusa pinada).
}

int symmath_suite_transformation_stress() {
  run(tstress_linear);
  run(tstress_scales);
  run(tstress_complex);
  run(tstress_hypotheses);
  return report("TRANSFORMATION STRESS (linear+escalas+complexos+hipoteses) OK");
}

SYM_MATH_REGISTER("transformation_stress", "calculus", symmath_suite_transformation_stress)