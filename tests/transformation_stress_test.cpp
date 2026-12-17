// transformation_stress — ESTRESSE DAS TRANSFORMAÇÕES em três eixos ordenados pelo dono:
//   EIXO LINEAR: terminação com substituição afim geral u = a·x+b (não só u=x);
//   EIXO ESCALAS: fatores multiplicativos globais atravessando substitute/diff/integrate;
//   EIXO COMPLEXOS: payloads ~i / complex_number transitando por transformações (transport Q(i)).
//
// METODOLOGIA (padrão campanha OAS / integration_campaign): sonda própria tmp/tstress/ mediu o
// comportamento ATUAL antes de cada pin (NUNCA presumido); GT conferido contra Mathematica 12.3
// via WolframScript aquecido (tmp/tstress/gt.wl → tmp/tstress/gt_out.txt, rc=0 na corrida) + prova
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
// Por quê não só `equivalent`: medido (tmp/tstress/probe_e.cpp E2/E4/E13) que ele NÃO prova
// reordenação de operandos dentro de argumentos transcendentes (exp(2x+3) vs exp(x*2+3)) — ausência
// honesta do oráculo, contornada pela mesma dobra canônica que a casa já usa para publicar Closed.
bool provada_equivalente(const Expression& a, const Expression& b) {
  if (expr_equal(calc_detail::fold_exact(expand(a)), calc_detail::fold_exact(expand(b)))) return true;
  return equivalent(a, b);
}

// Prova de resíduo pela canonicalização direta (funciona p/ formas polinomiais/racionais onde
// D(F)-f colapsa a zero sem oráculo externo — medido na sonda tmp/tstress/probe_followup.cpp F13/F14).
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
//GT WolframScript: L1..L5 fecham com resíduo 0 (tmp/tstress/gt_out.txt).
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

  // ---- BUG-STRESS (pin de caracterização VERDE): integrais PARAMÉTRICOS afins recusam ----
  // Medidos na sonda tmp/tstress/probe_followup.cpp F1-F4: Unevaluated/NotSupported mesmo sob
  // hipótese nonzero(a). GT WolframScript (tmp/tstress/gt_out.txt B01-B04) fecha todos os quatro
  // — assimetria frontal com as versões literais que FECHAM acima (L-ok-01..04): generalizar
  // u=ax+b de concreto para símbolo é a linha que falta. Irmãos da campanha: par003-par010 pins
  // [BUG-INT-59..66] cobrem OUTRAS formas paramétricas (x·e^(ax), 1/(a²+x²), sin(ax)); estes
  // casos (potência/exponencial/cosseno com DESVIO b em base afim) são território novo desta
  // campanha. Se o irmão 'bugint-fix' generalizar a rota neste período, os pins aqui migram
  // recusa→PASS e serão reclassificados 'OK-migrado-durante-campanha'.
  group("tstress_linear_bug");
  {
    // [BUG-STRESS-01] int (a·x+b)^5 sob nonzero(a): GT WM=(b+ax)^6/(6a) — recusa atual pinada.
    const IntegrationResult r = ig_h("(a*x+b)^5",
        Assumptions{nonzero(symbol("a")), real(symbol("a")), real(Xv)});
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
              r.failure == FailureKind::NotSupported,
          "[BUG-STRESS-01] int (ax+b)^5 sob nonzero(a): recusa ATUAL documentada "
          "(deveria fechar (ax+b)^6/(6a) — GT Wolfram B01)");
  }
  {
    // [BUG-STRESS-02] int 1/(a·x+b) sob nonzero(a): GT WM=Log[b+ax]/a — recusa atual pinada.
    // Assimetria: a=2 literal fecha (L-ok-01); símbolo recusa.
    const IntegrationResult r = ig_h("1/(a*x+b)",
        Assumptions{nonzero(symbol("a")), real(symbol("a")), real(Xv)});
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
              r.failure == FailureKind::NotSupported,
          "[BUG-STRESS-02] int 1/(ax+b) sob nonzero(a): recusa ATUAL documentada "
          "(deveria fechar log(ax+b)/a — GT Wolfram B02)");
  }
  {
    // [BUG-STRESS-03] int exp(a·x+b) sob nonzero(a): GT WM=E^(b+ax)/a — recusa atual pinada.
    // Assimetria: exp(3x-1) literal fecha (L-ok-03). Nota: regra base-a do irmão (grupo 2,
    // pow(a,x)/ln a) trata A BASE variável, não a INCLINAÇÃO — formas distintas.
    const IntegrationResult r = ig_h("exp(a*x+b)",
        Assumptions{nonzero(symbol("a")), real(symbol("a")), real(Xv)});
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
              r.failure == FailureKind::NotSupported,
          "[BUG-STRESS-03] int exp(ax+b) sob nonzero(a): recusa ATUAL documentada "
          "(deveria fechar e^(ax+b)/a — GT Wolfram B03)");
  }
  {
    // [BUG-STRESS-04] int cos(a·x+b) sob nonzero(a): GT WM=sin(b+ax)/a — recusa atual pinada.
    // Assimetria: sin(2x+b) literal fecha (L-ok-04).
    const IntegrationResult r = ig_h("cos(a*x+b)",
        Assumptions{nonzero(symbol("a")), real(symbol("a")), real(Xv)});
    check(!r.resolved() && r.status == IntegrationStatus::Unevaluated &&
              r.failure == FailureKind::NotSupported,
          "[BUG-STRESS-04] int cos(ax+b) sob nonzero(a): recusa ATUAL documentada "
          "(deveria fechar sin(ax+b)/a — GT Wolfram B04)");
  }
}

}  // namespace

// ---------------------------------------------------------------------------
// EIXO ESCALAS — fatores multiplicativos globais atravessando as transformações
// (linearidade k·f em integrate/diff/substitute; k racional, negativo, zero, simbólico;
// composições scale∘scale). Medido na sonda tmp/tstress/probe_scale.cpp.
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

int symmath_suite_transformation_stress() {
  run(tstress_linear);
  run(tstress_scales);
  return report("TRANSFORMATION STRESS (linear+escalas) OK");
}

SYM_MATH_REGISTER("transformation_stress", "calculus", symmath_suite_transformation_stress)