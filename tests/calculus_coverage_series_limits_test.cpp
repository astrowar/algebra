// COBERTURA MATEMÁTICA — casos curtos ainda não cobertos nas famílias séries/limites e vizinhas
// óbvias (integrais definidas/somas numéricas, derivadas de ordem superior). Lote "cobertura hoje"
// (dono: "crie testes e veja a cobertura deles hoje"); medido na HEAD do lote contra
// docs/reference/gap_series_limites_wolfram.md (matriz 26 itens) sem tocar src/include.
//
// METODOLOGIA (CONVENTIONS.md):
//   * M1 — TODO esperado foi calculado POR OUTRO MEIO, nunca da saída do motor: coeficientes de
//     série e limites por derivação à mão conferidos com SymPy 1.14 (series/limit); integrais
//     numéricas e somas por mpmath dps≥60 (quad / Sum.doit). As constantes abaixo citam o oráculo.
//   * M3/A5 — toda ausência é AFIRMAÇÃO explícita com o canal de status quando existe
//     (LimitStatus/FailureKind/IntegrationStatus/NumericStatus). Séries NÃO têm canal FailureKind
//     (SeriesData carrega expression=nulo), então os gaps de série afirmam `.is_null()` com a
//     técnica que os destravaria nomeada no descritor (precedente: series_degenerados).
//   * M2 — tolerâncias só pelas constantes canônicas; caminhos racionais comparam EXATOS por
//     igualdade estrutural (Rational), incluindo a contenção de intervalo das somas/approximações.
//
// CLASSIFICAÇÃO DO LOTE (medida; zero DEFITO):
//   PASS              = o motor publica o valor correto (séries transcendentais profundas,
//                       GLD-01 em formas 0/0 novas, derivadas de ordem alta/mistas, nintegrate,
//                       nsum finita exata e infinita cotada).
//   AUSENTE-HONRA     = recusa estruturada COM motivo/canal nomeado e contrato já declarado
//                       (DEC-25 paramétrico, LIM-OSC-WIDE sub-cobertura, primitiva e^{−x²} presa
//                       à ilha Complex CPL-04/DEC-02). Teste pinagens a AUSÊNCIA — nunca falha.
//   FALTA-CAPACIDADE  = ausência honesta que expõe técnica ainda inexistente; marcada com
//                       capability_gap(...) abaixo (o marcador documenta o esperado futuro; quando
//                       a técnica chegar ESTE teste vira gatilho visível, não regressão silenciosa).
#include "harness.hpp"

#include "calculus/calc_detail.hpp"   // fold_exact: camada compartilhada usada pela lib ([SER-NOTABLE])
#include "internal/notable_angles.hpp"  // [SHC-132] coerência-inversa↔forward via linha do lattice
#include "internal/poly_canon.hpp"      // [SHC-132] canon_rat_expr: chave-canônica da linha-inversa

#include <cmath>
#include <optional>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression one_over(const Expression& u) { return pow(u, number(-1)); }
Expression div_e(const Expression& a, const Expression& b) { return make_mul({a, one_over(b)}); }

// Coeficiente racional de x^k lido pela API PÚBLICA sobre normal_series(...) — o residual O(...)
// contamina coefficient() direto no termo constante (medido: coeff(0) devolve add(O(...),1));
// normalizar antes é o caminho público canônico (M4: forma→dump, valor→estrutura).
std::optional<Rational> serie_coeff(const SeriesData& data, long long k) {
  if (data.expression.is_null()) return std::nullopt;
  const auto got = coefficient(normal_series(data), X(), k);
  if (got.is_null()) return std::nullopt;
  return got.try_rational();
}

bool coeff_is(const SeriesData& data, long long k, const Rational& expected) {
  const auto got = serie_coeff(data, k);
  return got && *got == expected;
}

bool coeff_absent(const SeriesData& data, long long k) { return !serie_coeff(data, k).has_value(); }

// Contenção exata de intervalo por multiplicação cruzada de INTEIROS ([c−r,c+r] toca [lo,hi]):
// caminhos com oráculo externo comparam por igualdade estrutural, sem epsilon solto (M2).
bool interval_overlap(const Rational& c, const Rational& r, const Rational& lo, const Rational& hi) {
  const Integer numerator = c.numerator(), denominator = c.denominator();
  const Integer radius_numerator = r.numerator(), radius_denominator = r.denominator();
  const Integer shared = denominator * radius_denominator;
  const Integer upper_sum = numerator * radius_denominator + radius_numerator * denominator;
  const Integer lower_difference = numerator * radius_denominator - radius_numerator * denominator;
  const bool above_lo = !(upper_sum * lo.denominator() < lo.numerator() * shared);
  const bool below_hi = !(lower_difference * hi.denominator() > hi.numerator() * shared);
  return above_lo && below_hi;
}

// Marcador capability_gap: afirma explicitamente a AUSÊNCIA observada hoje (M3) e registra o
// ESPERADO FUTURO + técnica no descritor. Ausência NÃO enfraquece nem falha a suíte; quando a
// técnica for implementada o check inverte de propósito (gatilho) e o caso migra p/ assert de valor.
void capability_gap(const char* tecnica, bool ausencia_observada, const std::string& esperado_futuro,
                    const std::string& descricao) {
  check(ausencia_observada,
        std::string("[capability-gap ") + tecnica + "] " + descricao + " — esperado futuro: " +
            esperado_futuro);
}

// Limite publicado como Exists exige canal limpo ANTES do valor (A5): status primeiro.
bool limit_exists_with(const Expression& expr, const Expression& target, const Rational& expected,
                       Direction dir = {}) {
  const LimitResult result = limit(expr, limit_point(X(), target, dir));
  if (result.status != LimitStatus::Exists || !result.resolved()) return false;
  const auto value = result.value.try_rational();
  return value && *value == expected;
}

}  // namespace

// --- SÉRIES: expansão profunda de funções já suportadas (PASS medido) ------------------------
void cov_serie_transcendentais_profundas() {
  group("cov_serie_taylor_profunda");
  // M1 SymPy: series(sin,x,0,9) = x − x³/6 + x⁵/120 − x⁷/5040 + O(x⁹) — termo profundo novo.
  const SeriesData sine9 = taylor(sin(X()), X(), 9);
  check(coeff_is(sine9, 7, Rational(-1, 5040)) && coeff_is(sine9, 5, Rational(1, 120)),
        "sin@0 o9: c₇=−1/5040 e c₅=1/120 (SymPy series; goldens anteriores paravam em o7)");
  check(sine9.order == 9, "sin o9: metadado de ordem exclusivo honrado");

  // M1 SymPy: tan = x + x³/3 + 2x⁵/15 + O(x⁶).
  const SeriesData tangent = taylor(tan(X()), X(), 6);
  check(coeff_is(tangent, 1, Rational{1}) && coeff_is(tangent, 3, Rational(1, 3)) &&
            coeff_is(tangent, 5, Rational(2, 15)),
        "tan@0 o6: x + x³/3 + 2x⁵/15 (paridade ímpar completa)");
  check(coeff_absent(tangent, 2) && coeff_absent(tangent, 4), "tan@0 o6: termos pares ausentes");

  // M1 SymPy: exp(sin x) = 1 + x + x²/2 − x⁴/8 + O(x⁵) (c₃=0 é omitido da árvore).
  const SeriesData exp_sin = taylor(exp(sin(X())), X(), 5);
  check(coeff_is(exp_sin, 0, Rational{1}) && coeff_is(exp_sin, 1, Rational{1}) &&
            coeff_is(exp_sin, 2, Rational(1, 2)) && coeff_is(exp_sin, 4, Rational(-1, 8)),
        "exp(sin x)@0 o5: 1 + x + x²/2 − x⁴/8 (composição via rota de derivação)")
      ;
  check(coeff_absent(exp_sin, 3), "exp(sin x)@0 o5: c₃=0 omitido (ausência ≠ zeros inventados)");
}

void cov_serie_racionais_e_inversas() {
  group("cov_serie_geometrica_e_arctan");
  // M1 à mão: 1/(1−x)@0 o6 = Σₖ xᵏ, k=0..5 (série geométrica formal).
  const SeriesData geometrica = taylor(one_over(make_add({number(1), mul({number(-1), X()})})), X(), 6);
  bool todos_um = true;
  for (long long k = 0; k < 6; ++k) todos_um = todos_um && coeff_is(geometrica, k, Rational{1});
  check(todos_um, "1/(1−x)@0 o6: coeficientes 1,1,1,1,1,1 (geométrica formal fechada)");

  // M1 SymPy: arctan = x − x³/3 + O(x⁵) — trig inversa cuja rota de derivação JÁ funciona.
  const SeriesData arc_tan = taylor(arctan(X()), X(), 5);
  check(coeff_is(arc_tan, 1, Rational{1}) && coeff_is(arc_tan, 3, Rational(-1, 3)),
        "arctan@0 o5: x − x³/3 (SymPy series(asin→tan invert); canal de Maclaurin vivo)");
  check(coeff_absent(arc_tan, 0) && coeff_absent(arc_tan, 2), "arctan@0 o5: termos pares ausentes");
}

// Gaps de série medidos @HEAD: cada caso afirma a AUSÊNCIA e grava o esperado futuro — exceto
// os já RESOLVIDOS pelo lote FASE-B ([SER-BIN] dobra de potências racionais exatas + canal
// Laurent), que invertem de propósito (gatilho documentado no cabeçalho do arquivo).
void cov_serie_gaps_capability() {
  group("cov_serie_gaps_documentados");
  const Expression x = X();
  // [SER-BIN] M1 SymPy 1.14: series(sqrt(1+x),x,0,5) = 1+x/2−x²/8+x³/16−5x⁴/128 + O(x⁵)
  // (tmp/evidence_fase_b.py); fechado pela rota geral de derivação uma vez que pow(racional,
  // racional) passa a dobrar quando a raiz é EXATA — sem segunda verdade binomial.
  const SeriesData raiz_1p_x = taylor(sqrt(make_add({number(1), x})), x, 5);
  check(coeff_is(raiz_1p_x, 0, Rational(1)) && coeff_is(raiz_1p_x, 1, Rational(1, 2)) &&
            coeff_is(raiz_1p_x, 2, Rational(-1, 8)) && coeff_is(raiz_1p_x, 3, Rational(1, 16)) &&
            coeff_is(raiz_1p_x, 4, Rational(-5, 128)),
        "[SER-BIN resolvido] √(1+x)@0 o5 = 1+x/2−x²/8+x³/16−5x⁴/128 (SymPy series; gap virou gatilho)");
  // [SER-BIN] M1 SymPy: series(sqrt(1+x²),x,0,6) = 1+x²/2−x⁴/8 + O(x⁶) — composição fracionária.
  const SeriesData raiz_1px2 = taylor(sqrt(make_add({number(1), pow(x, 2)})), x, 6);
  check(coeff_is(raiz_1px2, 0, Rational(1)) && coeff_is(raiz_1px2, 2, Rational(1, 2)) &&
            coeff_is(raiz_1px2, 4, Rational(-1, 8)),
        "[SER-BIN resolvido] √(1+x²)@0 o6 = 1+x²/2−x⁴/8 (SymPy series)");
  // CONTROLE SONORO: √x em 0 exige Puiseux (expoente −1/2 na 1ª derivada blow-up) — permanece null.
  check(taylor(sqrt(x), x, 5).expression.is_null(),
        "[SER-BIN controle] √x@0 continua AUSENTE (Puiseux fora de inteiros; recusa honrada)");
}

// [SER-TIGINV→SER-BIN] M1 SymPy: series(asin(x),x,0,7) = x+x³/6+3x⁵/40 + O(x⁷) — a assimetria
// arctan×arcsin morre junto: (1−x²)^(−1/2) em 0 vale 1 EXATO sob a dobra estendida.
void cov_serie_arcsin_resolvido() {
  group("cov_serie_arcsin_resolvido");
  const SeriesData arco_seno = taylor(make_fn(FnKind::ArcSin, {X()}), X(), 7);
  check(coeff_is(arco_seno, 1, Rational(1)) && coeff_is(arco_seno, 3, Rational(1, 6)) &&
            coeff_is(arco_seno, 5, Rational(3, 40)),
        "[SER-TIGINV resolvido] arcsin@0 o7 = x+x³/6+3x⁵/40 (SymPy; assimetria fechada)");
}

// --- [SER-TIGINV] controles negativos + fronteira medida ----------------------------------------
// Refinamento de convergência até 1e-10 PERMANECE BLOQUEADO por defeito PRÉ-EXISTENTE medido em
// HEAD (não desta linha): taylor(arcsin(x),x,n) trava para TODO n>=8 (probe tmp: o7 OK, o8..o29
// hang sob timeout 15s; lib sem as mudanças de SER-NOTABLE — bisseção por reversão). Esperado
// externo pronto para quando destravar (M1, mpmath dps=60): asin(1/2)=π/6=
// 0.5235987755982988730771072305465838…; erros do oráculo o15≈5.4e-7 … o27≈5.4e-11.
double arc_serie_em(const SeriesData& data, double ponto) {
  double total = 0.0;
  double potencia = 1.0;
  for (long long k = 0; k < data.order; ++k) {
    if (k > 0) potencia *= ponto;
    const auto coeff = serie_coeff(data, k);
    if (coeff)
      total += static_cast<double>(coeff->numerator().to_long_long()) /
                   static_cast<double>(coeff->denominator().to_long_long()) * potencia;
  }
  return total;
}

SeriesData arcsin_taylor(long long ordem) {
  return taylor(make_fn(FnKind::ArcSin, {X()}), X(), ordem);
}

void cov_serie_tiginv_controles() {
  group("cov_serie_tiginv_controles");
  const SeriesData profunda = arcsin_taylor(7);
  check(coeff_is(profunda, 1, Rational(1)) && coeff_is(profunda, 3, Rational(1, 6)) &&
            coeff_is(profunda, 5, Rational(3, 40)) && profunda.expansion_point == number(0),
        "[SER-TIGINV] arcsin@0 o7 re-pinado com metadado honesto: c₁=1, c₃=1/6, c₅=3/40, "
        "ponto de expansão 0 (SymPy series(asin,x,0,7))");
  // CONTROLE NEGATIVO dentro do raio-de-forma: em x=2 (>1) os coeficientes são formais e as
  // parciais DIVERGEM — a série publica coeficientes sem alegar convergência ali (raio é gap nomeado).
  const double fora5 = std::fabs(arc_serie_em(arcsin_taylor(5), 2.0));
  const double fora7 = std::fabs(arc_serie_em(arcsin_taylor(7), 2.0));
  check(fora7 > fora5,
        "[SER-TIGINV controle] x=2 fora do radio |x|<=1: parciais crescem (divergem) — nenhuma "
        "alegação de convergência fora do radio");
  // Ausências honestas medida em probe: centro fora do domínio, ponto singular ±1 e argumento
  // simbólico sem hipótese caem em expression nula (canal FailureKind não existe p/ séries).
  const Expression a = symbol("a");
  check(series(make_fn(FnKind::ArcSin, {X()}), X(), 5, number(2)).expression.is_null() &&
            series(make_fn(FnKind::ArcSin, {X()}), X(), 5, number(1)).expression.is_null() &&
            taylor(make_fn(FnKind::ArcSin, {make_add({a, X()})}), X(), 5).expression.is_null(),
        "[SER-TIGINV controle] centro=2 (fora de [-1,1]), centro=1 (ponto singular) e argumento "
        "simbólico seguem AUSENTES (recusa honrada, técnica que destravaria: hipóteses DEC-25)");
}

// Canal Laurent (SER-LAU): gaps 1/x e removível viram RESOLVIDOS (contrato em docs/reference/
// contrato_ser_lau_forma.md; suíte completa de polos em cross_domain ser_lau_polos_reais).

// --- [SER-NOTABLE] tabela de valores notáveis fora-de-zero (dobra do lado calculus) ------------
// Cada entrada foi calculada POR OUTRO MEIO antes de pinar: SymPy 1.14 exato + mpmath dps=60
// (tmp/evidence_tiginv_notable.py — saídas citadas por linha). Estruturais exatos (M2): a dobra
// devolve numeral/racional×pi() e comparamos por igualdade estrutural, sem epsilon.
Expression half_pi_atom() { return make_mul({rational(1, 2), pi()}); }

void cov_notable_angulos_pio() {
  group("cov_notable_angulos_pio");
  const Expression x3_2 = mul({rational(3, 2), pi()});
  check(calc_detail::fold_exact(sin(half_pi_atom())) == number(1) &&
            calc_detail::fold_exact(sin(mul({number(-1), half_pi_atom()}))) == number(-1) &&
            calc_detail::fold_exact(sin(pi())) == number(0) &&
            calc_detail::fold_exact(sin(x3_2)) == number(-1),
        "[SER-NOTABLE] sen(kπ/2): sen(π/2)=1, sen(−π/2)=−1, sen(π)=0, sen(3π/2)=−1 "
        "(SymPy exatos; mpmath ±1.000…/0 a 55 dígitos)");
  check(calc_detail::fold_exact(cos(half_pi_atom())) == number(0) &&
            calc_detail::fold_exact(cos(pi())) == number(-1) &&
            calc_detail::fold_exact(cos(x3_2)) == number(0),
        "[SER-NOTABLE] cos(kπ/2): cos(π/2)=0, cos(π)=−1, cos(3π/2)=0 (SymPy exatos)");
  check(calc_detail::fold_exact(tan(mul({rational(1, 4), pi()}))) == number(1) &&
            calc_detail::fold_exact(tan(mul({rational(3, 4), pi()}))) == number(-1),
        "[SER-NOTABLE] tan(π/4)=1 e tan(3π/4)=−1 (SymPy exatos)");
}

void cov_notable_inversas_padrao() {
  group("cov_notable_inversas_padrao");
  const Expression root2_2 = mul({rational(1, 2), sqrt(number(2))});   // √2/2
  const Expression root3 = sqrt(number(3));
  check(calc_detail::fold_exact(make_fn(FnKind::ArcSin, {number(1)})) == half_pi_atom() &&
            calc_detail::fold_exact(make_fn(FnKind::ArcSin, {rational(-1, 2)})) ==
                mul({rational(-1, 6), pi()}) &&
            calc_detail::fold_exact(make_fn(FnKind::ArcSin, {root2_2})) ==
                mul({rational(1, 4), pi()}),
        "[SER-NOTABLE] arcsin: 1→π/2, −1/2→−π/6, √2/2→π/4 (SymPy exatos, ramo principal)");
  check(calc_detail::fold_exact(make_fn(FnKind::ArcCos, {number(0)})) == half_pi_atom() &&
            calc_detail::fold_exact(make_fn(FnKind::ArcCos, {number(-1)})) == pi() &&
            calc_detail::fold_exact(make_fn(FnKind::ArcCos, {rational(-1, 2)})) ==
                mul({rational(2, 3), pi()}),
        "[SER-NOTABLE] arccos: 0→π/2, −1→π, −1/2→2π/3 (SymPy exatos)");
  check(calc_detail::fold_exact(make_fn(FnKind::ArcTan, {root3})) == mul({rational(1, 3), pi()}) &&
            calc_detail::fold_exact(make_fn(FnKind::ArcTan, {mul({rational(1, 3), root3})})) ==
                mul({rational(1, 6), pi()}),
        "[SER-NOTABLE] arctan: √3→π/3, √3/3→π/6 (SymPy exatos)");
}

// --- [SHC-132] Marcas-forward SEXTOS-RACIONAIS (lattice fechado; esperados SymPy/tabela-exatos
// conferidos numericamente a 1e-12 pelo verificador independente do lote — tmp/probe_sixths.*) ----
// Coerência-inversa↔forward: o par (½ ↔ π/6) agora fecha nos DOIS sentidos da MESMA dona —
// sen(π/6)=½ adiante e arcsin(½)=π/6 atrás (roundtrip por substituição-exata; sem-parser-na-lib
// conforme DEC-50). Quintos/sextos-radicals seguem fora (negativos nomeados no pin-controle).
void cov_notable_sextons_racionais_forward() {
  group("cov_notable_sextons");
  check(calc_detail::fold_exact(sin(mul({rational(1, 6), pi()}))) == rational(1, 2) &&
            calc_detail::fold_exact(sin(mul({rational(5, 6), pi()}))) == rational(1, 2) &&
            calc_detail::fold_exact(sin(mul({rational(7, 6), pi()}))) == rational(-1, 2) &&
            calc_detail::fold_exact(sin(mul({rational(11, 6), pi()}))) == rational(-1, 2),
        "[SHC-132] sen dos sextos-racionais: π/6=½, 5π/6=½, 7π/6=−½, 11π/6=−½ (SymPy exatos)");
  check(calc_detail::fold_exact(cos(mul({rational(1, 3), pi()}))) == rational(1, 2) &&
            calc_detail::fold_exact(cos(mul({rational(2, 3), pi()}))) == rational(-1, 2) &&
            calc_detail::fold_exact(cos(mul({rational(4, 3), pi()}))) == rational(-1, 2) &&
            calc_detail::fold_exact(cos(mul({rational(5, 3), pi()}))) == rational(1, 2),
        "[SHC-132] cos dos sextos-racionais: π/3=½, 2π/3=−½, 4π/3=−½, 5π/3=½ (SymPy exatos)");
  // Coerência-inversa↔forward na MESMA linha do lattice: ambas as metades da dona convergem.
  const auto arco = internal::inverse_mag_row(FnKind::ArcSin, canon_rat_expr(Rational(1, 2)));
  check(arco && arco->first == 1 && arco->second == 6,
        "[SHC-132 coerência] arcsin(½)=π/6 (linha-inversa existente) e sen(π/6)=½ (forward novo) "
        "fecham o MESMO par — roundtrip por tabela, sem parser (DEC-50)");
}

void cov_notable_controles_negativos() {
  group("cov_notable_controles_negativos");
  const Expression polo = make_fn(FnKind::Tan, {half_pi_atom()});
  const Expression unitario = cos(number(1));
  const Expression simbolico = make_fn(FnKind::ArcSin, {X()});
  // [SHC-132 REPIN-R2] sen(π/6) SAI desta lista de ausências: o lattice sextos-RACIONAIS agora
  // publica ½ (card SHC-132, aditivo-arbitrado-dispatch); os SEXTOS-RADICAIS ficam na lista de
  // RECUSA-nomeada abaixo — a fronteira DEC-65(Q2) permanece INTACTA (nada approxima √3/2).
  check(calc_detail::fold_exact(polo) == polo &&
            calc_detail::fold_exact(unitario) == unitario &&
            calc_detail::fold_exact(simbolico) == simbolico,
        "[SER-NOTABLE controle pós-SHC-132] TAN POLO π/2 e cos(1) (sem forma fechada elementar) "
        "seguem AUSENTES — recusa honrada, jamais palpite");
  const Expression sexto_radical_cos = cos(mul({rational(1, 6), pi()}));   // cos(π/6)=√3/2 rad
  const Expression sexto_radical_sin = sin(mul({rational(1, 3), pi()}));   // sin(π/3)=√3/2 rad
  const Expression tan_sexto = tan(mul({rational(1, 6), pi()}));           // tan(π/6)=√3/3 rad
  check(calc_detail::fold_exact(sexto_radical_cos) == sexto_radical_cos &&
            calc_detail::fold_exact(sexto_radical_sin) == sexto_radical_sin &&
            calc_detail::fold_exact(tan_sexto) == tan_sexto,
        "[SHC-132 NEGATIVO nomeado] sextos-RADICAIS seguem recusados-by-name (política-de-"
        "constantes DEC-65(Q2)/DEC-63-intocada — jamais aproximados nem publicados-parcialmente)");
  const Expression fora_lattice = sin(mul({rational(1, 5), pi()}));        // π/5: quintos≠lattice
  check(calc_detail::fold_exact(fora_lattice) == fora_lattice,
        "[SHC-132 NEGATIVO] ângulos-fora-do-lattice (quintos π/5...) seguem honestamente ausentes");
  capability_gap("SER-RAD", true,
                 "acessador nomeado do raio de convergência em SeriesData (campo novo ⇒ regen "
                 "HY-07 + revisão; card registrado no TODO SER)",
                 "raio |x|<=1 de arcsen/arctan NÃO tem accessor público — ausência nomeada, "
                 "prefiro ausencia a publicar raio chutado");
}

void cov_serie_laurent_resolvido() {
  group("cov_serie_laurent_resolvido");
  const Expression x = X();
  // M1 SymPy: series(1/x,{x,0,3}) = 1/x e sin(x)/x@0 o7 = 1−x²/6+x⁴/120−x⁶/5040 + O(x⁷).
  const SeriesData polo = taylor(div_e(number(1), x), x, 3);
  check(!polo.expression.is_null() && has_residual_term(polo.expression),
        "[SER-LAU resolvido] 1/x@0 não é mais null — série própria + residual publicados"
        " (estrutura conferida em ser_lau_polos_reais; SymPy series)");
  const SeriesData removivel = taylor(div_e(sin(x), x), x, 7);
  check(coeff_is(removivel, 0, Rational(1)) && coeff_is(removivel, 2, Rational(-1, 6)) &&
            coeff_is(removivel, 6, Rational(-1, 5040)),
        "[SER-LAU resolvido] sen(x)/x@0 o7: 1−x²/6+…−x⁶/5040 (singularidade removível; SymPy)");
}

// --- LIMITES: formas 0/0 novas via técnica geral série+líder (GLD-01, commit f6ba677) ---------
void cov_limite_formas_indeterminadas() {
  group("cov_limite_gld01_formas_novas");
  // M1 SymPy limit() dos cinco casos; todos rationais exatos — comparação estrutural (M2).
  const Expression x = X();
  check(limit_exists_with(div_e(make_add({log(make_add({number(1), x})), mul({number(-1), x}),
                                          mul({rational(1, 2), pow(x, 2)})}),
                                pow(x, 3)),
                           number(0), Rational(1, 3)),
        "(log(1+x) − x + x²/2)/x³ @0 = 1/3 (SymPy limit; forma log-nova do GLD-01)");
  check(limit_exists_with(div_e(make_add({exp(x), number(-1), mul({number(-1), x})}), pow(x, 2)),
                           number(0), Rational(1, 2)),
        "(eˣ − 1 − x)/x² @0 = 1/2 (SymPy limit; expoencial em 0/0)");
  check(limit_exists_with(div_e(make_add({cos(x), number(-1), mul({rational(1, 2), pow(x, 2)}),
                                          mul({rational(-1, 24), pow(x, 4)})}),
                                pow(x, 6)),
                           number(0), Rational(-1, 720)),
        "(cos x − 1 + x²/2 − x⁴/24)/x⁶ @0 = −1/720 (sinal NEGATIVO confirmado por SymPy — o "
        " erro de sinal '1/720' foi capturado pelo oráculo externo, M1)");
  check(limit_exists_with(div_e(make_add({sec(x), number(-1), mul({rational(-1, 2), pow(x, 2)})}),
                                pow(x, 4)),
                           number(0), Rational(5, 24)),
        "(sec x − 1 − x²/2)/x⁴ @0 = 5/24 (SymPy limit; sec via 1/cos na rota geral)");
  check(limit_exists_with(div_e(make_add({pow(make_add({number(1), x}), rational(1, 3)), number(-1)}),
                                x),
                           number(0), Rational(1, 3)),
        "((1+x)^{1/3} − 1)/x @0 = 1/3 (GLD-01 cobre expoente RACIONAL em limites mesmo sem "
        " série de potências fracionárias — fronteira medida da matriz M12×L-b)");
}

// Ausências HONRAS pinadas (contrato, não defeito): DEC-25 e LIM-OSC-WIDE.
void cov_limite_ausencias_honras_dec25_osc() {
  group("cov_limite_ausencia_dec25_osc_wide");
  // DEC-25 @41a2bdc (LIM-GLD-GAPS adiado-com-gatilho): paramétrico permanece Unknown estruturado
  // — failure=None significa "Unknown não-fabricado", nunca Exists espúrio (probe L04 reproduzido).
  const Expression a = symbol("a");
  const LimitResult parametrico =
      limit(div_e(mul({a, sin(mul({a, X()}))}), X()), limit_point(X(), number(0)));
  check(parametrico.status == LimitStatus::Unknown && !parametrico.resolved() &&
            parametrico.failure == FailureKind::None,
        "DEC-25/LIM-GLD-GAPS: a·sen(a·x)/x @0 permanece Unknown estruturado (failure None — "
        "adiado-com-gatilho, ausência-honesta definitiva enquanto não-gatilhado)");
  // L-g/LIM-OSC-WIDE (gap-analysis Wolfram): o gate `oscillatory` só publica Bounded com fator
  // Pow expoente-negativo; sen(x)@+∞ devolve Unknown honesto although |sen x|≤1 (sub-cobertura
  // declarada, NÃO fabrication — Unknown ≠ falso). Flip futuro exigiria golden público.
  const LimitResult oscilante = limit(sin(X()), limit_point(X(), positive_infinity()));
  check(oscilante.status == LimitStatus::Unknown && !oscilante.resolved(),
        "LIM-OSC-WIDE: sen(x)@+∞ permanece Unknown (gate oscillatory não classifica argumento "
        "limitado-em-x como Bounded; ausência honesta declarada, não bug)");
}

// --- DERIVADAS de ordem superior e mistas ------------------------------------------------------
void cov_derivadas_ordem_superior() {
  group("cov_derivadas_ordem_alta_mistas");
  // M1 SymPy diff(): d⁵/dx⁵ sen = cos (ciclo de período 4: 5≡1 mod 4).
  check(equivalent(differentiate(sin(X()), X(), 5), cos(X())),
        "d⁵/dx⁵ sen(x) = cos(x) (ciclo de derivação mod 4; SymPy diff verificado)");
  // M1 SymPy: d⁴/dx⁴ e^{2x} = 16 e^{2x}.
  check(equivalent(differentiate(exp(mul({number(2), X()})), X(), 4),
                   make_mul({number(16), exp(mul({number(2), X()}))})),
        "d⁴/dx⁴ e^{2x} = 16·e^{2x} (regra da cadeia iterada; SymPy diff verificado)");
  // M1 regra do produto duas vezes: d²/dx² (x·sen x) = 2cos x − x·sen x.
  check(equivalent(differentiate(make_mul({X(), sin(X())}), X(), 2),
                   make_add({make_mul({number(2), cos(X())}),
                             mul({number(-1), make_mul({X(), sin(X())})})})),
        "d²/dx² (x·sen x) = 2·cos x − x·sen x (regra do produto aplicada duas vezes; SymPy diff)");
  // M1 à mão: ∂²/∂x∂y (x·y²) = ∂/∂y(y²) = 2y — exato estrutural (Integer, sem epsilon).
  check(equivalent(differentiate(make_mul({X(), pow(Y(), 2)}),
                                 {diff_var(X()), diff_var(Y())}),
                   mul({number(2), Y()})),
        "∂²/∂x∂y (x·y²) = 2y (parciais mistas na ordem literal DiffVar; SymPy diff verificado)");
}

// --- INTEGRAIS: ausência não-elementar presa à ilha Complex + gap SER-CROSS-I -------------------
void cov_integral_primitiva_nao_elementar() {
  group("cov_integral_erf_ausencia_honesta");
  // M1/SymPy: ∫e^{−x²}dx = √π·erf(x)/2 fora do mundo elementar. A engine RECUSA com motivo
  // nomeado (unevaluated + NotSupported) — ausência honesta; a primitiva real depende da ilha
  // Complex (NUM-CONTOUR/CPL-04/DEC-02), decisão pendente, não fila de implementação.
  const IntegrationResult primitiva = integrate(exp(mul({number(-1), pow(X(), 2)})), X());
  check(primitiva.status == IntegrationStatus::Unevaluated && !primitiva.resolved() &&
            primitiva.failure == FailureKind::NotSupported,
        "∫e^{−x²}dx: recusa ESTRUTURADA not-supported (sem primitiva elementar; erf preso à "
        "ilha Complex CPL-04/DEC-02 — ausência-honesta com canal, nunca palpite)");
}

void cov_integral_termo_a_termo_gap() {
  group("cov_integral_ser_cross_i_gap");
  // Medido @HEAD: limite superior SIMBÓLIO derruba a FTC (try_rational falha → NotSupported).
  // A técnica que fecha é SER-CROSS-I (proposta P3 da matriz gap): integrar monômio em Q e
  // residual +1 ordem. Esperado futuro verificado por SymPy series(integrate(e^{−t²},(t,0,x))).
  const Expression t = symbol("t");
  const IntegrationResult definida_simbolica =
      integrate_definite(exp(mul({number(-1), pow(t, 2)})), IteratedRange{t, number(0), X()});
  capability_gap("SER-CROSS-I",
                 definida_simbolica.status == IntegrationStatus::Unevaluated &&
                     !definida_simbolica.resolved(),
                 "∫₀ˣ e^{−t²}dt = x − x³/3 + x⁵/10 − x⁷/42 + O(x⁹)",
                 "integrada com limite superior simbólico declara ausência (FTC exige ambos "
                 "extremos em Q; integração termo-a-termo é a técnica faltante)");
}

// --- [SER-CROSS-I] integração termo-a-termo pública de séries -------------------------------
// A rota pública nova fecha o caso pinado acima SEM tocar integrate_definite (a FTC formal com
// limite simbólico permanece recusando — os dois lotes são independentes, como reconciliado na
// linha SER-CROSS-I do TODO). Esperados: SymPy 1.14 series(integrate(e^{-t^2},(t,0,x)),x,0,9)
// e parciais exatos à mão conferidos com mpmath dps=60 (probe descartável desta rodada).
void sercrossi_integracao_termo_a_termo() {
  group("sercrossi_integracao_termo_a_termo");
  const Expression x = X();
  // M1 SymPy: series(e^{-t²},t,0,8) = 1−t²+t⁴/2−t⁶/6+O(t⁸); antiderivada vanecendo em 0:
  // F(x)=x−x³/3+x⁵/10−x⁷/42+O(x⁹), c_k=(−1)^k/(k!(2k+1)).
  const SeriesData integranda = taylor(exp(mul({number(-1), pow(x, 2)})), x, 8);
  const SeriesData integral = integrate_series(integranda);
  check(!integral.expression.is_null() && integral.order == 9 &&
            has_residual_term(integral.expression),
        "[SER-CROSS-I] ∫₀ˣe^{−t²}dt publica série com residual O(x⁹) — ordem 8+1: integrar "
        "eleva TODO expoente em 1 (primeiro omitido vira 9)");
  check(coeff_is(integral, 1, Rational{1}) && coeff_is(integral, 3, Rational(-1, 3)) &&
            coeff_is(integral, 5, Rational(1, 10)) && coeff_is(integral, 7, Rational(-1, 42)),
        "[SER-CROSS-I] F(x)=x−x³/3+x⁵/10−x⁷/42 (SymPy series(integrate(e^{-t²},(t,0,x)),x,0,9))");
  // M1 à mão + mpmath quad dps=60: F(1/2)=4133/8960 EXATO (parciais o8 da série); o mpmath dá
  // 0.46128100641… e |4133/8960−valor|≈8.68e-6 ≤ próximo termo 1/(216·2⁹)≈9.04e-6 (alternante).
  const Approximation avaliada =
      n_value(substitute(normal_series(integral), x, rational(1, 2)), 16);
  check(avaliada.exact() && avaliada.value == Rational(4133, 8960),
        "[SER-CROSS-I] F(1/2)=4133/8960 exato (n_value Rigorous erro-zero; trajectória em Q)");
}

void sercrossi_familias_e_recusas() {
  group("sercrossi_familias_e_recusas");
  const Expression x = X();
  // M1 à mão: geométrica Σ_{k<4}xᵏ integrada = x+x²/2+x³/3+x⁴/4, resíduo O(x⁵) (SimPy confirma).
  const Expression u_inv = pow(make_add({number(1), mul({number(-1), x})}), number(-1));
  const SeriesData geo = integrate_series(taylor(u_inv, x, 4));
  check(geo.order == 5 && coeff_is(geo, 1, Rational{1}) && coeff_is(geo, 2, Rational(1, 2)) &&
            coeff_is(geo, 3, Rational(1, 3)) && coeff_is(geo, 4, Rational(1, 4)),
        "[SER-CROSS-I] ∫1/(1−x) = x+x²/2+x³/3+x⁴/4 + O(x⁵) (antiderivada da geométrica, à mão)");
  // Polo simples Laurent (T⁻¹): ∫du/u=log está FORA da família de monômios em Q — ausência
  // honesta (M3), enquanto o controle mostra que a série 1/x@0 segue publicada (SER-LAU vivo).
  const SeriesData polo = taylor(pow(x, number(-1)), x, 3);
  check(!polo.expression.is_null(), "controle: 1/x@0 o3 é publicado como Laurent (SER-LAU vivo)");
  check(integrate_series(polo).expression.is_null(),
        "[SER-CROSS-I controle] T⁻¹ ⇒ ∫=log fora dos monômios: AUSÊNCIA (nunca palpite)");
  // Coeficiente não-racional (TRG-03d: e em centro 1) também fica fora da família Q.
  const SeriesData exp_centro_um = series(exp(x), x, 3, number(1));
  check(!exp_centro_um.expression.is_null() &&
            integrate_series(exp_centro_um).expression.is_null(),
        "[SER-CROSS-I controle] coeficiente e (centro≠0) fora de Q: AUSÊNCIA honesta");
}

void sercrossi_ausencias_e_limites() {
  group("sercrossi_ausencias_e_limites");
  const Expression x = X();
  // Ausências se propagam; infinito preserva o gap de série no infinito.
  check(integrate_series(taylor(sqrt(x), x, 5)).expression.is_null(),
        "[SER-CROSS-I controle] série inexistente (√x Puiseux) propaga AUSÊNCIA");
  const SeriesData no_infinito = series(exp(x), x, 5, positive_infinity());
  check(integrate_series(no_infinito).expression.is_null(),
        "[SER-CROSS-I controle] expansão no infinito: AUSÊNCIA preservada (gap de série)");
  // Entrada inválida: ordem manual negativa é rejeita NOMEADA; ordem no teto local (64) estoura
  // ao somar +1 (reject_overflow — política consistente com series()).
  SeriesData invalido;
  invalido.order = -1;
  EXPECT_REJECT(integrate_series(invalido), "[SER-CROSS-I] ordem negativa manual é entrada inválida");
  const SeriesData no_teto = taylor(make_add({pow(x, 2), x}), x, 64);
  EXPECT_REJECT(integrate_series(no_teto),
                "[SER-CROSS-I] ordem 64 (teto local): +1 excede o teto → overflow nomeado");
}

// --- [SER-COEFF] acessor nomeado de coeficiente (M7 de gap_series_limites_wolfram) ----------
void sercoeff_acessor_nomeado() {
  group("sercoeff_acessor_nomeado");
  const Expression x = X();
  const SeriesData sine7 = taylor(sin(x), x, 7);
  // M1/SymPy + probe S10 da matriz M7: c₃(sin,o7)=−1/6; zeros omitidos da árvore seguem sendo
  // AUSÊNCIA (pass-through de coefficient(): null ≠ zero inventado).
  const auto c3 = series_coefficient(sine7, 3);
  const auto c3_como_racional = c3.is_null() ? std::optional<Rational>() : c3.try_rational();
  check(c3_como_racional && *c3_como_racional == Rational(-1, 6),
        "[SER-COEFF] c₃(sin,o7)=−1/6 via acessor nomeado (SymPy series; normaliza antes de ler)");
  check(series_coefficient(sine7, 2).is_null() && series_coefficient(sine7, 9).is_null(),
        "[SER-COEFF] c₂=0 omitido e k≥ordem: AUSÊNCIA (igualdade estrutural de coefficient())");
  // BigO NÃO contamina: lido direto da árvore, c₀(via sin o7) seria O(x⁷) (medido no probe);
  // o acessor normaliza e devolve ausência honesta para o termo constante zero.
  check(series_coefficient(sine7, 0).is_null(),
        "[SER-COEFF] c₀ sem termo constante = AUSÊNCIA (residual O(...) não vaza pelo acessor)");
  // Ausência preserva ausência; índice negativo é recusa nomeada (política trap da casa).
  check(series_coefficient(taylor(sqrt(x), x, 5), 1).is_null(),
        "[SER-COEFF] série inexistente → acessor nulo (sem crash)");
  const SeriesData no_infinito = series(exp(x), x, 5, positive_infinity());
  check(series_coefficient(no_infinito, 0).is_null(),
        "[SER-COEFF] série no infinito (ausente) → acessor nulo");
  EXPECT_REJECT(series_coefficient(sine7, -1), "[SER-COEFF] índice negativo é entrada inválida");
}

// Números independentes: nintegrate vs mpmath e nsum finita/infinita — contenção por intervalos
// racionais EXATOS (M2: nada de epsilon solto; a cota viajou junto com o valor).
void cov_numericos_contra_oraculo_externo() {
  group("cov_numericos_nintegrate_nsum");
  // M1 mpmath dps=60: quad(e^{-u²},[0,1]) = 0.74682413281242702539… truncado em 17 casas;
  // o intervalo [lo,hi] de largura 1e-17 contém o valor verdadeiro por arredondamento.
  const Rational lo(74682413281242702LL, 100000000000000000LL);
  const Rational hi(74682413281242703LL, 100000000000000000LL);
  const NIntegrationResult area =
      nintegrate(exp(mul({number(-1), pow(X(), 2)})), {IteratedRange{X(), number(0), number(1)}});
  check(area.status == NumericStatus::Converged && area.value.trustworthy() &&
            area.value.error <= Rational(1, 1000000000000LL) &&
            interval_overlap(area.value.value, area.value.error, lo, hi),
        "∫₀¹ e^{−x²}dx converge dentro do valor mpmath (contenção exata de intervalo ±error)");

  // M1 à mão: Σ_{k=0..5} (1/2)^k = 63/32 EXATO (parciais de geométrica; caminho Direct Rigorous).
  const Expression k = symbol("n");
  const NSumResult parcial = nsum(pow(rational(1, 2), k), k, number(0), number(5));
  check(parcial.status == NumericStatus::Converged && parcial.value.exact() &&
            parcial.value.value == Rational(63, 32),
        "Σ_{k=0..5}(1/2)^k = 63/32 exato (Rigorous com erro zero — esgotamento finito É prova)");

  // M1 SymPy Sum(1/2^k,(k,0,oo)).doit() = 2; nsum publica Estimado HONESTO contendo 2 na cota.
  const NSumResult infinito = nsum(pow(rational(1, 2), k), k, number(0), positive_infinity());
  check(infinito.status == NumericStatus::Converged &&
            infinito.value.bound == BoundKind::Estimated && infinito.convergence_verified &&
            interval_overlap(infinito.value.value, infinito.value.error, Rational{2}, Rational{2}),
        "Σ_{k=0..∞}(1/2)^k: Converged com cota Estimated contendo o valor exato 2 (semi-infinito "
        "via razão medida q<1 — ausência de superfície simbólica nunca vira número fabricated)");
}

// --- [SER-HANG] colecao genuina de potencias no laco de derivacao -----------------------------
// Defeito medido em HEAD antes da correcao: derivative_terms diferencia a MESMA arvore `order`
// vezes e, nas familias cuja derivada de catalogo envolve potencias eninhaçadas/produtos
// compostos, o tamanho cresce multiplicativamente (medido ≈×4-6 por ordem). Efeitos:
//   arcsin/arccos o8 19 s, o9 ~144 s, o15+ inviável; exp(-x²) o10 82 s; sin(x²) o10 49 s.
// A correcao é um MECANISMO geral dentro de src/calculus/series.cpp (achatar a soma em monômios
// c·∏ b_i^{e_i}, fundir fatores de mesma base somando expoentes em Q exato e canonicalizar bases
// por expand); nenhuma função é nomeada. Por isso os controles abaixo incluem IRMÃOS que não são
// arcsin/arccos — se o mecanismo só servisse à família original, estes grupos falhariam.
//
// Esperados: M1 SymPy 1.14 series(...) removendo O(...) e convertido para Fraction (Q exato, sem
// epsilon), impressos nos comentários; comparados structuralmente pelo judicador abaixo.
// Judicador EXATO de vetor de coeficientes: cada par (k, esperado) precisa existir e coincidir por
// IGUALDADE ESTRUTURAL de Rational, e nenhum coeficiente racional EXTRA pode ter sido publicado
// dentro da janela (zeros omitidos contam como ausência, política existente). É o MESMO judicador
// exercitado nos controles negativos deste bloco: um judicador que não rejeita coeficiente errado
// seria decorativo (regra de cobertura discriminante de docs/mission_rules.md).
bool coeff_vector_is_var(const SeriesData& data, const Expression& var,
                         std::initializer_list<std::pair<long long, Rational>> expected) {
  if (data.expression.is_null()) return false;
  std::size_t esperados = 0;
  for (const auto& item : expected) {
    const auto crua = coefficient(normal_series(data), var, item.first);
    const auto obtido = crua.is_null() ? std::optional<Rational>() : crua.try_rational();
    if (!obtido || *obtido != item.second) return false;
    ++esperados;
  }
  // Contagem sobre coeficientes RACIONAIS: familias cujo c0 é nao-racional (arccos => pi/2,
  // [TRG-03d]) teriam esse termo contado como "extra" indevido; ele é verificado aparte por forma.
  std::size_t presentes = 0;
  for (long long k = 0; k < data.order; ++k) {
    const auto cru = coefficient(normal_series(data), var, k);
    if (!cru.is_null() && cru.try_rational()) ++presentes;
  }
  return presentes == esperados;
}

// Versão curta sobre a variável canônica do TU (X()); mesma semântica, menos ruído de chamada.
bool coeff_vector_is(const SeriesData& data,
                     std::initializer_list<std::pair<long long, Rational>> expected) {
  return coeff_vector_is_var(data, X(), expected);
}

// A ordem RESIDUAL declarada nunca excede a computada: nenhum expoente >= order sobrevive na
// árvore publicada (lido pela API pública de coefficient(), não pelo metadado da consulta).
bool sem_expoente_na_janela_residuo(const SeriesData& data) {
  if (!has_residual_term(data.expression)) return false;
  for (long long k = data.order; k < data.order + 3; ++k)
    if (serie_coeff(data, k)) return false;
  return true;
}

void serhang_arcsin_arccos_ordens_altas() {
  group("serhang_arcsin_arccos_ordens_altas");
  const Expression x = X();
  const SeriesData asin8 = taylor(make_fn(FnKind::ArcSin, {x}), x, 8);
  check(coeff_vector_is(asin8, {{1, Rational{1}}, {3, Rational(1, 6)}, {5, Rational(3, 40)},
                                {7, Rational(5, 112)}}),
        "[SER-HANG] arcsin@0 o8 publica os 4 termos de SymPy series(asin,x,0,8) sem travar "
        "(antes: 19 181 ms medidos; agora ordens de milissegundos)");
  const SeriesData asin16 = taylor(make_fn(FnKind::ArcSin, {x}), x, 16);
  check(coeff_vector_is(asin16, {{1, Rational{1}}, {3, Rational(1, 6)}, {5, Rational(3, 40)},
                                 {7, Rational(5, 112)}, {9, Rational(35, 1152)},
                                 {11, Rational(63, 2816)}, {13, Rational(231, 13312)},
                                 {15, Rational(143, 10240)}}),
        "[SER-HANG] arcsin@0 o16 = ate x^15 com c9=35/1152, c11=63/2816, c13=231/13312, "
        "c15=143/10240 (SymPy em Q exato; antes desta linha o15 era inviável)");
  check(sem_expoente_na_janela_residuo(asin16),
        "[SER-HANG] ordem residual declarada NAO excede a computada: resíduo O(x^16) presente e "
        "nenhum expoente >= 16 sobrevivendo na árvore");
}

void serhang_arccos_mesmo_mecanismo() {
  group("serhang_arccos_mesmo_mecanismo");
  const Expression x = X();
  // arccos cai pela MESMA forma de catálogo (InvSqrtSigned com sinal trocado): mesmo mecanismo,
  // nenhum caminho paralelo por função. Esperados: SymPy series(acos,x,0,15) = pi/2 - serie de
  // arcsin ate x^13 (c0=pi/2 sai do comparador racional e é verificado como forma aparte).
  const SeriesData acos15 = taylor(make_fn(FnKind::ArcCos, {x}), x, 15);
  check(!acos15.expression.is_null() &&
            coeff_vector_is(acos15, {{1, Rational(-1)}, {3, Rational(-1, 6)},
                                     {5, Rational(-3, 40)}, {7, Rational(-5, 112)},
                                     {9, Rational(-35, 1152)}, {11, Rational(-63, 2816)},
                                     {13, Rational(-231, 13312)}}),
        "[SER-HANG] arccos@0 o15 publica os racionais de SymPy com sinal trocado (-x, -x³/6, ...)");
  check(format(series_coefficient(acos15, 0)) == format(mul({rational(1, 2), pi()})),
        "[SER-HANG] arccos@0 conserva o termo constante exato pi/2 (nao virou rational nem suma)");
}

void serhang_irmaos_nao_arcsin() {
  group("serhang_irmaos_nao_arcsin");
  const Expression x = X();
  // PROVA DE GENERALIZAÇÃO: estas duas funções NÃO são arcsin/arccos — eram os casos que ainda
  // travavam em HEAD (QA mediu exp(-x²) parando em o10 e sin(x²) em o11, ≈4,7× por ordem). Se o
  // mecanismo colapsasse só o ninho InvSqrtSigned, estes checks ficariam lentos/ausentes.
  const SeriesData exp_neg_o10 = taylor(exp(mul({number(-1), pow(x, 2)})), x, 10);
  check(coeff_vector_is(exp_neg_o10, {{0, Rational{1}}, {2, Rational(-1)}, {4, Rational(1, 2)},
                                      {6, Rational(-1, 6)}, {8, Rational(1, 24)}}),
        "[SER-HANG irmão] e^{−x²}@0 o10 = 1−x²+x⁴/2−x⁶/6+x⁸/24 (SymPy em Q; produto composto com "
        "expoente inteiro negativo: mesma colecao, familia estranha a arcsin)");
  const SeriesData sin_x2_o11 = taylor(make_fn(FnKind::Sin, {pow(x, 2)}), x, 11);
  check(coeff_vector_is(sin_x2_o11, {{2, Rational{1}}, {6, Rational(-1, 6)},
                                      {10, Rational(1, 120)}}),
        "[SER-HANG irmão] sen(x²)@0 o11 = x²−x⁶/6+x¹⁰/120 (SymPy em Q; composição trig com "
        "argumento potência — segundo irmão medido, não o caso central)");
  // Raiz DUPLA eninhaçada ((1+x)^{1/2})^{1/2} = (1+x)^{1/4}: atravessa ninhos de pow com
  // expoente fracionário encadeado, outro caminho estrutural além do InvSqrtSigned.
  const SeriesData raiz_dupla = taylor(pow(sqrt(make_add({number(1), x})), rational(1, 2)), x, 9);
  check(coeff_vector_is(raiz_dupla, {{0, Rational{1}}, {1, Rational(1, 4)}, {2, Rational(-3, 32)},
                                     {3, Rational(7, 128)}, {4, Rational(-77, 2048)},
                                     {5, Rational(231, 8192)}, {6, Rational(-1463, 65536)},
                                     {7, Rational(4807, 262144)},
                                     {8, Rational(-129789, 8388608)}}),
        "[SER-HANG irmão] (1+x)^{1/4}@0 o9 até −129789/8388608·x⁸ (SymPy em Q; ninho pow-pow "
        "composto a mão, sem nome de função no mecanismo)");
}

void serhang_rota_laurent() {
  group("serhang_rota_laurent");
  const Expression x = X();
  // O canal LAURENT diferencia h e g pela MESMA cadeia: 1/√(1−x²) tem denominador de expoente
  // inteiro negativo na forma bruta e cai por lá. Esperado: derivada de arctanh (SymPy).
  const SeriesData inv_sqrt = taylor(one_over(sqrt(make_add({number(1), mul({number(-1), pow(x, 2)})}))),
                                    x, 7);
  check(coeff_vector_is(inv_sqrt, {{0, Rational{1}}, {2, Rational(1, 2)}, {4, Rational(3, 8)},
                                   {6, Rational(5, 16)}}),
        "[SER-HANG] 1/√(1−x²)@0 o7 = 1+x²/2+3x⁴/8+5x⁶/16 (deriva de arctanh, SymPy em Q; rota "
        "LAURENT — o mesmo mecanismo vale nos dois laços de derivação)");
}

void serhang_argumentos_vizinhos() {
  group("serhang_argumentos_vizinhos");
  const Expression x = X();
  // Vizinhos de ARGUMENTO: escalado, sinal trocado e wrappers triviais precisam dar o MESMO vetor
  // de coeficientes da forma canônica — a coleção não pode depender da forma como está escrito.
  const SeriesData meio = taylor(make_fn(FnKind::ArcSin, {div_e(x, number(2))}), x, 9);
  check(coeff_vector_is(meio, {{1, Rational(1, 2)}, {3, Rational(1, 48)}, {5, Rational(3, 1280)},
                               {7, Rational(5, 14336)}}),
        "[SER-HANG vizinho] arcsin(x/2)@0 o9 = x/2+x³/48+3x⁵/1280+5x⁷/14336 (SymPy em Q; antes "
        "desta linha o27 travava >60 s)");
  const SeriesData oposto = taylor(make_fn(FnKind::ArcSin, {mul({number(-1), x})}), x, 9);
  check(coeff_vector_is(oposto, {{1, Rational(-1)}, {3, Rational(-1, 6)}, {5, Rational(-3, 40)},
                                 {7, Rational(-5, 112)}}),
        "[SER-HANG vizinho] arcsin(−x)@0 = −arcsin(x) coeficiente a coeficiente (ímpar, Sinal "
        "trocado propagado de forma exata)");
  const Expression envoltorio =
      make_fn(FnKind::ArcSin, {make_add({x, number(0)})});
  check(format(taylor(envoltorio, x, 15).expression) ==
            format(taylor(make_fn(FnKind::ArcSin, {x}), x, 15).expression),
        "[SER-HANG propriedade] wrapper trivial e+0 não altera a série publicada (forma idêntica)");
  // Invariância de renomeamento: comparar o VETOR de coeficientes (não o texto — a variável muda).
  const Expression y = symbol("y");
  // ordem 16: retém expoentes < 16, então o último termo esperado é x^15 (a mesma janela do o16).
  const SeriesData em_y = taylor(make_fn(FnKind::ArcSin, {y}), y, 16);
  check(coeff_vector_is_var(em_y, y, {{1, Rational{1}}, {3, Rational(1, 6)}, {5, Rational(3, 40)},
                               {7, Rational(5, 112)}, {9, Rational(35, 1152)},
                               {11, Rational(63, 2816)}, {13, Rational(231, 13312)},
                               {15, Rational(143, 10240)}}),
        "[SER-HANG propriedade] renomear x por y preserva o vetor de coeficientes (invariância)");
}

void serhang_controles_discriminantes() {
  group("serhang_controles_discriminantes");
  const Expression x = X();
  const SeriesData asin16 = taylor(make_fn(FnKind::ArcSin, {x}), x, 16);
  // COBERTURA DISCRIMINANTE (prova de que o judicador acima FALHA quando a implementação erra):
  // os mesmos vectores com um coeficiente perturbado e com um coeficiente removido devem ser
  // REJEITADOS. Sem isto, um teste verde poderia passar mesmo com c7 errado.
  check(!coeff_vector_is(asin16, {{1, Rational{1}}, {3, Rational(1, 6)}, {5, Rational(3, 40)},
                                  {7, Rational(5 * 1000 + 1, 112 * 1000)},
                                  {9, Rational(35, 1152)}, {11, Rational(63, 2816)},
                                  {13, Rational(231, 13312)}, {15, Rational(143, 10240)}}),
        "controle: o judicador REJEITA c7 perturbado em +1/1000 (cobertura discriminante, nao "
        "decorativa)");
  check(!coeff_vector_is(asin16, {{1, Rational{1}}, {3, Rational(1, 6)}, {5, Rational(3, 40)},
                                  {9, Rational(35, 1152)}, {11, Rational(63, 2816)},
                                  {13, Rational(231, 13312)}, {15, Rational(143, 10240)}}),
        "controle: o judicador REJEITA o vetor com c7 OMITIDO (off-by-one de truncamento)");
  check(!coeff_vector_is(asin16, {{1, Rational{1}}, {3, Rational(1, 6)}, {5, Rational(3, 40)},
                                  {7, Rational(5, 112)}, {9, Rational(35, 1152)},
                                  {11, Rational(63, 2816)}, {13, Rational(231, 13312)},
                                  {15, Rational(143, 10240)}, {2, Rational{1}}}),
        "controle: o judicador REJEITA um coeficiente EXTRA publicado dentro da janela");
}

void serhang_ausencias_intactas() {
  group("serhang_ausencias_intactas");
  const Expression x = X();
  // Ausências que existiam antes continuam sendo ausência nomeada (nenhuma foi enfraquecida).
  check(taylor(sqrt(x), x, 9).expression.is_null() &&
            taylor(make_fn(FnKind::ArcSin, {make_add({symbol("a"), x})}), x, 9).expression.is_null() &&
            taylor(make_fn(FnKind::ArcSin, {x}), x, 0).expression.is_null(),
        "[SER-HANG controle] Puiseux √x@0, argumento simbólico e ordem 0 seguem AUSENTES após a "
        "correção (recusa honrada preservada)");
  check(series(make_fn(FnKind::ArcSin, {x}), x, 5, number(2)).expression.is_null() &&
            series(make_fn(FnKind::ArcSin, {x}), x, 5, number(1)).expression.is_null(),
        "[SER-HANG controle] centros fora de [−1,1] e o centro singular ±1 seguem AUSENTES na "
        "ordem pinada hoje (sem alargamento semântico disfarçado de correção)");
  EXPECT_REJECT(taylor(make_fn(FnKind::ArcSin, {x}), x, 65),
                "[SER-HANG] ordem 65 acima do teto local (64) continua recusada por overflow "
                "nomeado — o teto da família não mudou com a correção");
}

// --- [SER-HANG/RAMO] guarda de ramo do colapso de ninhos (S1 devolvido pela QA) ---------------
// Achado: coletar pow(pow(b,q),p) como b^{q·p} é válido quando b é ESTITAMENTE POSITIVO perto do
// ponto de expansão (ramo principal real: b^q = e^{q ln b}); para b ≤ 0 no ponto a identidade falha
// e o valor publicado deixa de ser a função. Medido sem guarda: taylor(sqrt((x−2)²),x,5) verdadeiro
// é 2−x (SymPy + mpmath dps=60 em x=1/2: 3/2) e o coletor publicava 2+x.
// A guarda implementada é a opção (1): medir b no próprio ponto pela dobra exata da casa e só
// atravessar o ninho com b > 0; expoentes inteiros em qualquer nível seguem sempre permitidos.
Expression base_lineal(long long intercept) { return make_add({X(), number(intercept)}); }

void serhang_ramo_ninho_base_negativa() {
  group("serhang_ramo_ninho_base_negativa");
  const Expression x = X();
  // CASO A: ((x−2)²)^{1/2} = |x−2| NÃO é analítica em 0. SymPy series(sqrt((x-2)**2),x,0,7) =
  // 2 − x (coeficientes c₀=2, c₁=−1). Publicar 2 + x seria o S1; publicar nada também é aceitável,
  // mas valor trocado é defecto — por isso se afirma o vetor EXATO do oráculo, não só "não-nulo".
  const SeriesData caso_a_3 = taylor(pow(pow(base_lineal(-2), number(2)), rational(1, 2)), x, 3);
  const SeriesData caso_a_7 = taylor(pow(pow(base_lineal(-2), number(2)), rational(1, 2)), x, 7);
  check(coeff_vector_is(caso_a_7, {{0, Rational{2}}, {1, Rational(-1)}}) &&
            coeff_vector_is(caso_a_3, {{0, Rational{2}}, {1, Rational(-1)}}),
        "[SER-HANG/RAMO controle] ((x−2)²)^{1/2}@0 = 2−x em o3 E o7 (SymPy; independe da ordem) — "
        "NÃO pode virar 2+x, que era o S1");
  // CASO C: mesma fronteira com base x−1/2 (raiz no meio da janela): SymPy dá 1/2 − x.
  const Expression base_meio = make_add({x, rational(-1, 2)});
  check(coeff_vector_is(taylor(pow(pow(base_meio, number(2)), rational(1, 2)), x, 7),
                        {{0, Rational(1, 2)}, {1, Rational(-1)}}),
        "[SER-HANG/RAMO controle] ((x−1/2)²)^{1/2}@0 = 1/2−x (SymPy; segunda instância da fronteira)");
  // CASO G: expoente 3/2 inverte TODOS os termos ímpares sem guarda (medido: 8+12x−6x²+x³);
  // correto é |x−2|³ = 8−12x+6x²−x³ (SymPy/Abs reescrito).
  check(coeff_vector_is(taylor(pow(pow(base_lineal(-2), number(2)), rational(3, 2)), x, 7),
                        {{0, Rational{8}}, {1, Rational(-12)}, {2, Rational{6}},
                         {3, Rational(-1)}}),
        "[SER-HANG/RAMO controle] ((x−2)²)^{3/2}@0 = 8−12x+6x²−x³ (SymPy; termos ímpares com o "
        "sinal certo — sem guarda elesvinham invertidos)");
  // CONTROLE DISCRIMINANTE: o judicador PRECISA rejeitar o valor errado que o defeito produzia.
  // Sem este check, um teste verde não distinguiria "corrigido" de "desligado".
  check(!coeff_vector_is(caso_a_7, {{0, Rational{2}}, {1, Rational{1}}}),
        "controle: o judicador REJEITA o vetor 2+x do S1 (cobertura discriminante do guarding)");
}

void serhang_ramo_controles_positivos_colapsam() {
  group("serhang_ramo_controles_positivos_colapsam");
  const Expression x = X();
  // PROVA DE QUE A GUARDA NÃO DESLIGOU A TÉCNICA: bases positivamente definidas no ponto continuam
  // colapsando e continuam rápidas/exatas. Sem isto não há evidência de ganho preservado.
  check(coeff_vector_is(taylor(pow(pow(make_add({number(3), x}), number(2)), rational(1, 2)), x, 7),
                        {{0, Rational{3}}, {1, Rational{1}}}),
        "[SER-HANG/RAMO controle+] ((x+3)²)^{1/2}@0 = 3+x (base positiva ⇒ identidade válida)");
  check(coeff_vector_is(taylor(pow(pow(base_lineal(-2), number(4)), rational(1, 2)), x, 7),
                        {{0, Rational{4}}, {1, Rational(-4)}, {2, Rational{1}}}),
        "[SER-HANG/RAMO controle] ((x−2)⁴)^{1/2}@0 = 4−4x+x² (expoente par interno: forma correta)");
  const SeriesData asin15 = taylor(make_fn(FnKind::ArcSin, {x}), x, 15);
  check(coeff_vector_is(asin15, {{1, Rational{1}}, {3, Rational(1, 6)}, {5, Rational(3, 40)},
                                 {7, Rational(5, 112)}, {9, Rational(35, 1152)},
                                 {11, Rational(63, 2816)}, {13, Rational(231, 13312)}}),
        "[SER-HANG/RAMO controle+] arcsin@0 o15 segue colapsando (base 1−x² vale 1>0 em 0) com os "
        "coeficientes de SymPy — ganho de desempenho preservado pela guarda");
  const SeriesData exp_o10 = taylor(exp(mul({number(-1), pow(x, 2)})), x, 10);
  check(coeff_vector_is(exp_o10, {{0, Rational{1}}, {2, Rational(-1)}, {4, Rational(1, 2)},
                                  {6, Rational(-1, 6)}, {8, Rational(1, 24)}}),
        "[SER-HANG/RAMO controle+] e^{−x²}@0 o10 segue colapsando (irmão da QA medido)");
  const SeriesData raiz_dupla = taylor(pow(sqrt(make_add({number(1), x})), rational(1, 2)), x, 9);
  check(coeff_vector_is(raiz_dupla, {{0, Rational{1}}, {1, Rational(1, 4)}, {2, Rational(-3, 32)},
                                     {3, Rational(7, 128)}, {4, Rational(-77, 2048)},
                                     {5, Rational(231, 8192)}, {6, Rational(-1463, 65536)},
                                     {7, Rational(4807, 262144)},
                                     {8, Rational(-129789, 8388608)}}),
        "[SER-HANG/RAMO controle+] (1+x)^{1/4}@0 colapsa igual (base 1+x vale 1>0 em 0)");
}

// --- [SER-HANG/LIMITE] fronteira declarada do mecanismo (limitação implícita => contrato pinado)
// Os três limites residuais que o PACKAGE declarou deixam de ser silêncios: cada caso abaixo fixa
// a janela BARATA onde a família funciona hoje e declara por escrito onde ela NÃO é capability.
// Nada aqui alega ordem alta: as ordens cobertas são as que completam em milissegundos medidos.
void serhang_limites_residual_pinados() {
  group("serhang_limites_residual_pinados");
  const Expression x = X();
  // trig composto de alta ordem: tan(x²) fecha barato até o6 (55 ms medido); o10 já custa ~5,7 s
  // e o12 ~97 s — LIMITE RESIDUAL declarado, não regressão (PRE era pior). Pinamos a janela boa.
  check(coeff_vector_is(taylor(make_fn(FnKind::Tan, {pow(x, number(2))}), x, 8),
                        {{2, Rational{1}}, {6, Rational(1, 3)}}),
        "[SER-HANG/LIMITE] tan(x²)@0 o8 = x²+x⁶/3 (SymPy em Q; janela barata pinada — ordens "
        "altas seguem caras e NÃO são capability declarada)");
  // produtos de bases DISTINTAS não-monomiais: ((1−x²)²)^{-3/2} abre correto em ordem baixa (8 ms),
  // mas o crescimento superexponencial persiste nas DUAS libs (rc=124 medido PRE e POST em o7).
  const Expression triplo =
      pow(pow(make_add({number(1), mul({number(-1), pow(x, 2)})}), number(2)), rational(-3, 2));
  check(coeff_vector_is(taylor(triplo, x, 5), {{0, Rational{1}}, {2, Rational{3}}, {4, Rational{6}}}),
        "[SER-HANG/LIMITE] ((1−x²)²)^{−3/2}@0 o5 = 1+3x²+6x⁴ (SymPy em Q) — janela correta; as "
        "ordens altas permanecem SUPEREXPOENCIAIS em PRE e POST (limite do mecanismo: ele funde "
        "fatores da MESMA base, não trata produtos de bases distintas)");
  check(coeff_vector_is(taylor(make_fn(FnKind::Cos, {pow(x, number(3))}), x, 9),
                        {{0, Rational{1}}, {6, Rational(-1, 2)}}),
        "[SER-HANG/LIMITE] cos(x³)@0 o9 = 1−x⁶/2 (SymPy em Q; composição trig com potência ímpar "
        "fecha na janela coberta)");
}

// Blocos de execução da suíte, agrupados por família: a função de registro só orquestra. Cada bloco
// chama os grupos NA ORDEM ORIGINAL — nenhum cenário foi removido, reordenado ou enfraquecido; o
// objetivo é exclusivamente manter o corpo do registro dentro do teto duro de linhas.
// --- [SER-HANG/FRONTEIRA] limites residuais medidos viram CONTRATO pinado --------------------
// Cada bloco abaixo began por probe público MEDIDO (tmp/exec-calculus/probe_frontiers.cpp e
// probe_irr.cpp) antes de qualquer assert: o que a engine faz HOJE nessas fronteiras fica escrito
// como contrato verificável, para que uma edição futura não transforme limite em valor fabricado.
// Regra dura 1: onde a resposta honesta é ausência, afirma-se AUSÊNCIA — nunca se normaliza o
// comportamento duvidoso e nunca se pinava valor sem prova de ramo/sinal.
bool ausencia_em_ordens(const Expression& f, const Expression& var, long long ordem) {
  for (long long n = 3; n <= ordem; ++n)
    if (!taylor(f, var, n).expression.is_null()) return false;
  return true;
}

void serhang_fronteira_base_nula_e_ramo() {
  group("serhang_fronteira_base_nula_e_ramo");
  const Expression x = X();
  // Base que ANULA no ponto: ((x²)^{1/2}) = |x| NÃO é analítica em 0, e ((x²)^{-1/2}) tem polo.
  // Medido: as duas devolvem expression nula em o3 e o5 — ausência nomeada, hoje e antes do lote.
  check(ausencia_em_ordens(pow(pow(x, number(2)), rational(1, 2)), x, 5),
        "[SER-HANG/FRONTEIRA] ((x²)^{1/2})@0 = |x| permanece AUSENTE em o3/o5 (não-analítica em 0; "
        "recusa honrada, mesma nos dois lados do lote — medido por probe)");
  check(ausencia_em_ordens(pow(pow(x, number(2)), rational(-1, 2)), x, 5),
        "[SER-HANG/FRONTEIRA] ((x²)^{−1/2})@0 permanece AUSENTE em o3/o5 (polo na base); "
        "ausência ≠ sucesso silencioso");
  // Páginas de ramo que SIM publicam, com o sinal certo medido contra SymPy 1.14:
  // sqrt((4−x²)²)=4−x² (base positiva em 0 ⇒ colapso legítimo) e sqrt((x−4)²)=4−x
  // (base negativa em 0 ⇒ guarda recusa o colapso e o valor ainda sai correto).
  const SeriesData pos = taylor(pow(pow(make_add({number(4), mul({number(-1), pow(x, 2)})}),
                                        number(2)), rational(1, 2)), x, 5);
  check(coeff_vector_is(pos, {{0, Rational{4}}, {2, Rational(-1)}}),
        "[SER-HANG/FRONTEIRA] ((4−x²)²)^{1/2}@0 o5 = 4−x² (SymPy; base positiva no ponto colapsa)");
  const SeriesData neg = taylor(pow(pow(make_add({x, number(-4)}), number(2)), rational(1, 2)), x, 5);
  check(coeff_vector_is(neg, {{0, Rational{4}}, {1, Rational(-1)}}),
        "[SER-HANG/FRONTEIRA] ((x−4)²)^{1/2}@0 o5 = 4−x (SymPy; base negativa no ponto NÃO colapsa "
        "e o valor publicado continua certo)");
  // CONTROLE DISCRIMINANTE: os judicadores precisam REJEITAR as variantes de sinal trocado — sem
  // isso um verde não distinguiria "ramo certo" de "valor inventado".
  check(!coeff_vector_is(pos, {{0, Rational{4}}, {2, Rational{1}}}) &&
            !coeff_vector_is(neg, {{0, Rational{4}}, {1, Rational{1}}}),
        "controle: o judicador rejeita 4+x² e 4+x (variantes erradas das duas páginas de ramo)");
}

void serhang_fronteira_base_irracional() {
  group("serhang_fronteira_base_irracional");
  const Expression x = X();
  // Guarda conservadora medida: quando a base vale em 0 um número NÃO-racional (aqui sqrt(2)), o
  // colapso é recusado. Hoje a série nonetheless PUBLICA estrutura simbólica; o que falta é o canal
  // numérico confiável. Pinamos exatamente esse par (publica forma + avaliação ausente) para que
  // ninguém leia `.value` sem checagem nem assuma que a forma colapsou.
  const Expression base = make_add({sqrt(number(2)), pow(x, number(2))});
  const SeriesData irracional = taylor(pow(pow(base, number(2)), rational(1, 2)), x, 5);
  const auto avaliacao = trusted_value(n_value(substitute(normal_series(irracional), x,
                                                          rational(1, 2)), 12));
  check(!irracional.expression.is_null() && !avaliacao.has_value(),
        "[SER-HANG/FRONTEIRA] ninho de base IRRACIONAL em 0: forma publicada, mas n_value/"
        "trusted_value devolve NULLOPT (medido) — a avaliação não existe, logo nada de número aqui");
  // CONTROLE positivo da mesma forma com base racional positiva: dá o EXATO 15/4 (=4−(1/2)²).
  const SeriesData racional = taylor(pow(pow(make_add({number(4), mul({number(-1), pow(x, 2)})}),
                                            number(2)), rational(1, 2)), x, 5);
  const auto valor = trusted_value(n_value(substitute(normal_series(racional), x,
                                                      rational(1, 2)), 12));
  check(valor && *valor == Rational(15, 4),
        "[SER-HANG/FRONTEIRA controle+] idêntica forma com base RACIONAL positiva avalia 15/4 exato "
        "(SymPy: 4−1/4) — a ausência acima é específica da base irracional, não recusa genérica");
  // tan(x²): LIMITE DE CUSTO medido e rotulado (numeric-evidence) — o8 fecha em ~0,5 s e está
  // pinado em serhang_limites_residual_pinados; o10 custa ~5,7 s e o12 ~87 s. Não se pinagem tempo
  // em teste unitário: o contrato matemático é o que se fixa, o custo fica declarado aqui.
  check(coeff_vector_is(taylor(make_fn(FnKind::Tan, {pow(x, number(6))}), x, 7), {{6, Rational{1}}}),
        "[SER-HANG/FRONTEIRA] tan(x⁶)@0 o7 = x⁶ (SymPy; único expoente < 7) — a fronteira trig "
        "composta cara fica pinada só pela MATEMÁTICA, jamais por assert de tempo");
}

// --- [SER-SUM-slice] fatia geométrica de somas infinitas (DEC-32 @8d5e073) --------------------------
// Oráculo INDEPENDENTE do motor: tmp/exec-series/oracle_geom_sum.py — mpmath dps=80 comparando
// soma parcial S_200 vs limite previsto a/(1−r) + prova telescópica EXATA em Q
// (L − S_N == a·r^(N+1)/(1−r); saída "telescópica-exata-em-Q: PASS" em oracle_output.txt).
// Valores abaixo vêm DELE / à mão, nunca da saída do motor (M1). Rótulo [numeric-evidence].

bool sersum_is_converged(const SeriesSumOutcome& outcome) {
  return !outcome.value.is_null() && outcome.status == SeriesSumStatus::ConvergedConditional &&
         outcome.failure == FailureKind::None;
}

bool sersum_value_is(const SeriesSumOutcome& outcome, const Rational& expected) {
  const auto got = outcome.value.try_rational();
  return got && *got == expected;
}

void sersum_fatia_geometrica_convergida() {
  group("sersum_fatia_geometrica_convergida");
  const Expression k = symbol("k");
  // M1 [numeric-evidence] mpmath dps=80 (oracle_output.txt): Σ(1/2)^k = 2 exato (S_200=2.0,
  // cauda ~6.2e-61, resíduo telescópico 0); Σ2·(1/3)^k = 3; Σ5·(−2/5)^k = 25/7 (à mão:
  // 5/(1+2/5)=25/7); Σ(−1/3)^k = 3/4 (à mão: 1/(1+1/3)=3/4).
  check(sersum_value_is(series_sum(pow(rational(1, 2), k), k), Rational{2}) &&
            sersum_value_is(series_sum(mul({number(2), pow(rational(1, 3), k)}), k),
                            Rational{3}),
        "[SER-SUM] Σ(1/2)^k=2 e Σ2·(1/3)^k=3 EXATOS (oráculo mpmath dps80 + telescópica em Q)");
  check(sersum_value_is(series_sum(mul({number(5), pow(rational(-2, 5), k)}), k),
                        Rational(25, 7)) &&
            sersum_value_is(series_sum(pow(rational(-1, 3), k), k), Rational(3, 4)),
        "[SER-SUM] razão negativa/fracionária: Σ5·(−2/5)^k=25/7 e Σ(−1/3)^k=3/4 (à mão)");
  const auto convergeu = series_sum(pow(rational(1, 2), k), k);
  check(sersum_is_converged(convergeu) && convergeu.conditions.size() == 0,
        "[DEC-32(i)] |r|<1 literal PROVADO por aritmética: conditions VAZIAS-provadas, "
        "failure=None (nada a declarar pelo chamador)");
  // COBERTURA DISCRIMINANTE: o judicador acima REJEITA expectativa perturbada — não é decorativo.
  check(!sersum_value_is(convergeu, Rational(7, 3)),
        "[SER-SUM controle] judicador REJEITA 7/3 no lugar de 2 (falha sob perturbação)");
}

void sersum_wrappers_e_renomeada() {
  group("sersum_wrappers_e_renomeada");
  const Expression k = symbol("k");
  const Expression limpo = pow(rational(1, 2), k);
  // Wrappers triviais: o fold canônico anterior ao leitor os dissolve — resultado IDÊNTICO.
  check(sersum_value_is(series_sum(mul({limpo, number(1)}), k), Rational{2}) &&
            sersum_value_is(series_sum(add({limpo, number(0)}), k), Rational{2}),
        "[SER-SUM] wrappers (e)*1 e e+0 publicam o MESMO 2 da forma limpa");
  // Variável renomeada: n no lugar de k — estrutura-idêntica, mesmo valor.
  const Expression n = symbol("n");
  check(sersum_value_is(series_sum(pow(rational(1, 2), n), n), Rational{2}),
        "[SER-SUM] índice renomeado k→n: mesmo 2 (invariância de renomeação)");
  // Base inferior L≠0: Σ_{k≥1}(1/2)^k = 2−1 = 1 e Σ_{k≥−2}(1/2)^k = 4+2+… = 8 (à mão:
  // a·r^L/(1−r) com a=1: (1/2)/½=1 e (1/2)^(−2)/½ = 4·2 = 8).
  check(sersum_value_is(series_sum(limpo, k, number(1)), Rational{1}) &&
            sersum_value_is(series_sum(limpo, k, number(-2)), Rational{8}),
        "[SER-SUM] deslocamento da base: Σ_{k≥1}=1 e Σ_{k≥−2}=8 EXATOS (fórmula a·r^L/(1−r))");
}

void sersum_divergentes_recusa_nomeada() {
  group("sersum_divergentes_recusa_nomeada");
  const Expression k = symbol("k");
  // Borda r=1: parciais crescem sem limite → RECUSA nomeada, jamais número (DEC-32).
  const auto borda_um = series_sum(pow(number(1), k), k);
  // Borda r=−1: oscila 1,0,1,0… SEM limite — Abel/Cesàro (½) é PROIBIDO sem declaração.
  const auto borda_menos_um = series_sum(pow(number(-1), k), k);
  check(borda_um.value.is_null() && borda_um.status == SeriesSumStatus::RefusedDivergent &&
            borda_menos_um.value.is_null() &&
            borda_menos_um.status == SeriesSumStatus::RefusedDivergent,
        "[SER-SUM] bordas r=±1 ⇒ RefusedDivergent com value NULO (Abel 1/2 nunca publicado)");
  // |r|>1 divergente explode: recusa também nomeada, sem palpite.
  const auto divergente = series_sum(pow(number(2), k), k);
  const auto oscilante_explosivo = series_sum(pow(number(-2), k), k);
  check(divergente.value.is_null() && divergente.status == SeriesSumStatus::RefusedDivergent &&
            oscilante_explosivo.value.is_null() &&
            oscilante_explosivo.status == SeriesSumStatus::RefusedDivergent,
        "[SER-SUM] r=2 e r=−2 (divergentes) ⇒ Recusa DIVERGENTE nomeada — [numeric-evidence] "
        "mpmath: S_200≈3.2e60 crescendo (oracle_output.txt)");
  // Controle negativo do judicador: um outcome DIVERGENTE NÃO pode satisfazer o predicado
  // de convergência (prova que sersum_is_converged falha sob o estado errado).
  check(!sersum_is_converged(divergente),
        "[SER-SUM controle] judicador REJEITA classificar divergente como convergido");
}

void sersum_fora_da_familia_recusa() {
  group("sersum_fora_da_familia_recusa");
  const Expression k = symbol("k");
  // Famílias fora da estrutura a·r^k: harmônica, p-serie e transcendental do índice saem
  // RefusedOutOfFamily (ausência nomeada, jamais valor plausível). Soma de duas geométricas
  // convergentes era pinada aqui PRÉ-A1; DEC-36 (§3 docs/TODO.md) subordinou este contrato.
  const SeriesSumOutcome harmonica = series_sum(pow(k, number(-1)), k);
  const SeriesSumOutcome pserie = series_sum(pow(k, number(-2)), k);
  check(harmonica.value.is_null() && harmonica.status == SeriesSumStatus::RefusedOutOfFamily &&
            pserie.value.is_null() && pserie.status == SeriesSumStatus::RefusedOutOfFamily,
        "[SER-SUM] Σ1/n² e Σ1/n (p-series) ⇒ RefusedOutOfFamily — o card proíbe Abel/Cesàro "
        "e qualquer número plausível para famílias fora da fatia");
  const SeriesSumOutcome transcendentais = series_sum(make_fn(FnKind::Sin, {k}), k);
  // ANTES da fatia A1 (DEC-36) uma soma de DUAS geométricas também caía aqui; a arbitragem
  // DEC-36/docs/TODO.md §3 subordinou ESTE ponto: o par convergente agora publica (coberto em
  // sersum_dec36_split_par_trinario). Permanecem pinadas as famílias REALMENTE fora da estrutura.
  check(transcendentais.status == SeriesSumStatus::RefusedOutOfFamily,
        "[SER-SUM] sen(k) ⇒ fora da fatia (leitor estrutural único; soma de geométricas migrou "
        "para o split DEC-36 A1)");
  // Entrada inválida é trap NOMEADA (política house: reject/reject_overflow, não exceção muda).
  EXPECT_REJECT(series_sum(pow(rational(1, 2), k), number(3)),
                "[SER-SUM] índice não-símbolo é entrada inválida");
  EXPECT_REJECT(series_sum(pow(rational(1, 2), k), k, rational(1, 2)),
                "[SER-SUM] limite inferior não-inteiro é entrada inválida");
  EXPECT_REJECT(series_sum(pow(rational(1, 2), k), k, number(65)),
                "[SER-SUM] limite inferior acima do teto local ±64 estoura o budget");
}

void sersum_hypotheses_simbolicas() {
  group("sersum_hypotheses_simbolicas");
  const Expression k = symbol("k");
  const Expression x = symbol("x");
  // Ratio simbólico SEM hypothesis ⇒ AUSÊNCIA nomeada (M3: afirma-se o canal, não só o vazio).
  const SeriesSumOutcome sem_hyp = series_sum(pow(x, k), k);
  check(sem_hyp.value.is_null() && sem_hyp.status == SeriesSumStatus::ConvergedConditional &&
            sem_hyp.failure == FailureKind::NotSupported,
        "[DEC-32(ii)] Σx^k sem hypothesis ⇒ AUSÊNCIA nomeada (ConvergedConditional+NotSupported, "
        "value nulo) — nunca valor silencioso");
  // Meia hipótese (só less) NÃO publica: o sandbox |r|<1 exige o PAR completo.
  const SeriesSumOutcome meia = series_sum(pow(x, k), k, number(0),
                                          Assumptions{less(x, number(1))});
  check(meia.value.is_null() && meia.failure == FailureKind::NotSupported,
        "[DEC-32(ii)] meia hypothesis (só less(x,1)) ⇒ AUSÊNCIA mantida — par incompleto não "
        "estabelece |r|<1");
  // Hypothesis band completa ⇒ publica a forma fechada simbólica; condições VIAJAM no outcome.
  const Assumptions completa{less(x, number(1)), greater(x, number(-1))};
  const SeriesSumOutcome com_band = series_sum(pow(x, k), k, number(0), completa);
  check(!com_band.value.is_null() && sersum_is_converged(com_band) &&
            com_band.conditions.size() == 2,
        "[DEC-32(ii)] Σx^k sob band declarada ⇒ 1/(1−x) publicado com as 2 condições viajando");
  check_dump(com_band.value, "pow(add(1,mul(-1,x)),-1)",
             "[SER-SUM] forma fechada simbólica canônica a/(1−r) = (1−x)^-1 (forma é contrato)");
}

void sersum_coeff_symbolico_sem_hypothesis() {
  group("sersum_coeff_symbolico_sem_hypothesis");
  const Expression k = symbol("k");
  // Coeficiente simbólico sob razão DECIDIDA por aritmética: letra de DEC-32(ii) ("átomo livre
  // em r OU a") — sem hypothesis, AUSÊNCIA; a leitura de borda vai reportada ao QA no PACKAGE.
  const SeriesSumOutcome coeff_symbolico = series_sum(mul({symbol("a"), pow(rational(1, 2), k)}),
                                                      k);
  check(coeff_symbolico.value.is_null() &&
            coeff_symbolico.failure == FailureKind::NotSupported,
        "[DEC-32(ii) letra] coeficiente simbólico sem hypothesis ⇒ AUSÊNCIA nomeada (fail-closed; "
            "a identidade a/(1−r) vale ∀a, mas a decisão exige hypothesis — ver PACKAGE)");
}

void sersum_coeficiente_nulo_e_rao_zero() {
  group("sersum_coeficiente_nulo_e_rao_zero");
  const Expression k = symbol("k");
  // a=0: TODOS os termos são identicamente nulos — converge a 0 NÃO importa |r| (mapeamento
  // documentado no header; prova elementar direta, independe da razão).
  const SeriesSumOutcome nulo = series_sum(mul({number(0), pow(number(7), k)}), k);
  check(sersum_value_is(nulo, Rational{0}) && sersum_is_converged(nulo),
        "[SER-SUM] Σ0·7^k = 0 CONVERGIDO mesmo com |r|=7>1 (termos identicamente nulos)");
  // razão 0 na base L≤0: 0⁰ indeterminado em k=lower ⇒ fora da fatia por construção.
  const SeriesSumOutcome zero_baixo = series_sum(pow(number(0), k), k);
  check(zero_baixo.value.is_null() &&
            zero_baixo.status == SeriesSumStatus::RefusedOutOfFamily,
        "[SER-SUM] Σ0^k (base 0, L=0): 0⁰ indeterminado ⇒ RefusedOutOfFamily nomeada, sem valor");
}

// --- [DEC-36 A1] SPLIT-LINEARIDADE em somas geométricas ------------------------------------------
// Esperados INDEPENDENTES: racionais à mão (2+3/2=7/2; 2+3+5/6=35/6; 2+3/4=11/4; 1+1/2=3/2)
// confirmados por mpmath dps=60 sem quad: tmp/exec-dec36-a1/oracle_dec36_a1.py (delta ~0).
// Rótulo [numeric-evidence]. Forma do caso misto: dump canônico observado da formatter pública;
// valor matemático conferido POR OUTRO MEIO pela substituição x=¼ ⇒ 2+1/(1−¼)=10/3 (oracle
// dps=60, delta 3.1e-61). Contraste normativo: o pin pré-A1 "soma de DUAS geométricas ⇒ fora da
// fatia" foi SUBERDADO pela arbitragem DEC-36 (docs/TODO.md §3) — a recusa nomeada continua
// exemplar para parte DIVERGENTE/não-provada/estranha, publicada apenas quando cada parte passa.
void sersum_dec36_split_par_trinario() {
  group("sersum_dec36_split_par_trinario");
  const Expression k = symbol("k");
  const auto par = series_sum(add({pow(rational(1, 2), k), pow(rational(1, 3), k)}), k);
  const auto trinario =
      series_sum(add({pow(rational(1, 2), k), mul({number(2), pow(rational(1, 3), k)}),
                      pow(rational(-1, 5), k)}),
                  k);
  check(sersum_value_is(par, Rational(7, 2)) && sersum_value_is(trinario, Rational(35, 6)) &&
            sersum_is_converged(par) && sersum_is_converged(trinario) &&
            par.conditions.size() == 0 && trinario.conditions.size() == 0,
        "[DEC-36 A1] Σ(½)^k+Σ(⅓)^k=7/2 e trio=35/6 EXATOS com conditions VAZIAS-provadas "
        "(mpmath dps60 oracle_output.txt + aritmética à mão: 2+3/2, 2+3+5/6)");
  // DISCRIMINANTE: o judicador rejeita publicação PARCIAL (só uma parte) e expectativa perturbada.
  check(!sersum_value_is(par, Rational{2}) && !sersum_value_is(par, Rational(3, 2)) &&
            !sersum_value_is(par, Rational{7}),
        "[DEC-36 A1 controle] judicador REJEITA 2 ou 3/2 (publicação parcial de UMA parte) e 7 "
        "(perturbação) no lugar de 7/2 — falha sob expectativa errada");
}

void sersum_dec36_split_sinal_e_base_inferior() {
  group("sersum_dec36_split_sinal_e_base_inferior");
  const Expression k = symbol("k");
  const auto negmix = series_sum(add({pow(rational(1, 2), k), pow(rational(-1, 3), k)}), k);
  const auto deslocado =
      series_sum(add({pow(rational(1, 2), k), pow(rational(1, 3), k)}), k, number(1));
  check(sersum_value_is(negmix, Rational(11, 4)) && sersum_value_is(deslocado, Rational(3, 2)),
        "[DEC-36 A1] Σ(½)^k+Σ(−⅓)^k=11/4 e Σ_{k≥1}(½^k+⅓^k)=3/2 EXATOS (à mão: 2+3/4 e 1+1/2; "
        "oráculo mpmath dps60 confirma os dois)");
  check(!sersum_value_is(negmix, Rational(13, 4)),
        "[DEC-36 A1 controle] judicador REJEITA 13/4 (sinal da 2ª parte trocado) no lugar de 11/4");
}

void sersum_dec36_split_divergente_domina() {
  group("sersum_dec36_split_divergente_domina");
  const Expression k = symbol("k");
  // UMA parte divergente ⇒ recusa DIVERGENTE nomeada do TODO nas duas posições — cancelamento
  // entre partes nunca é calculado (DEC-36: σ(aₙ)+σ(bₙ) pode convergir classicamente; machinery
  // de prova não existe aqui — classe vedada de resposta plausível sem prova).
  const auto explode = series_sum(add({pow(number(2), k), pow(rational(1, 2), k)}), k);
  const auto explode_atez = series_sum(add({pow(rational(1, 2), k), pow(number(3), k)}), k);
  const auto borda = series_sum(add({pow(number(-1), k), pow(rational(1, 2), k)}), k);
  check(explode.value.is_null() && explode.status == SeriesSumStatus::RefusedDivergent &&
            explode_atez.value.is_null() && explode_atez.status == SeriesSumStatus::RefusedDivergent &&
            borda.value.is_null() && borda.status == SeriesSumStatus::RefusedDivergent,
        "[DEC-36 A1] 2^k+½^k, ½^k+3^k e (−1)^k+½^k (borda) ⇒ RefusedDivergent do TODO, value NULO "
        "— jamais publicação parcial nem Abel/Cesàro silencioso");
  check(!sersum_is_converged(explode) && !sersum_is_converged(borda),
        "[DEC-36 A1 controle] judicador REJEITA classificar split-divergente como convergido");
}

void sersum_dec36_split_simbolico_fail_closed() {
  group("sersum_dec36_split_simbolico_fail_closed");
  const Expression k = symbol("k");
  const Expression x = symbol("x");
  // Parte simbólica SEM band (ou com meia band) ⇒ AUSÊNCIA do todo no mesmo canal do termo único
  // (value nulo + ConvergedConditional + NotSupported): fail-closed consolidado pela própria série.
  const auto sem_hyp = series_sum(add({pow(x, k), pow(rational(1, 2), k)}), k);
  const auto meia = series_sum(add({pow(x, k), pow(rational(1, 2), k)}), k, number(0),
                                  Assumptions{less(x, number(1))});
  check(sem_hyp.value.is_null() && sem_hyp.status == SeriesSumStatus::ConvergedConditional &&
            sem_hyp.failure == FailureKind::NotSupported && meia.value.is_null() &&
            meia.status == SeriesSumStatus::ConvergedConditional &&
            meia.failure == FailureKind::NotSupported,
        "[DEC-36 A1] x^k+½^k sem hypothesis (ou meia band) ⇒ AUSÊNCIA do todo — par incompleto não "
        "estabelece |x|<1, a parte provada NÃO publica sozinha");
  // Parte fora-da-família (1/k) ou constante (5) contamina o todo: recusas nomeadas intactas.
  const auto harmonica = series_sum(add({pow(rational(1, 2), k), pow(k, number(-1))}), k);
  const auto constante = series_sum(add({pow(rational(1, 2), k), number(5)}), k);
  check(harmonica.value.is_null() && harmonica.status == SeriesSumStatus::RefusedOutOfFamily &&
            constante.value.is_null() && constante.status == SeriesSumStatus::RefusedOutOfFamily,
        "[DEC-36 A1] ½^k+1/k e ½^k+5 ⇒ RefusedOutOfFamily do todo (parte não-geométrica fail-closed)");
  // Borda 0⁰ dentro do split: mesma recusa nomeada do termo único (base 0, limite inferior ≤0).
  const auto zero_baixo = series_sum(add({pow(number(0), k), pow(rational(1, 2), k)}), k);
  check(zero_baixo.value.is_null() &&
            zero_baixo.status == SeriesSumStatus::RefusedOutOfFamily,
        "[DEC-36 A1] 0^k+½^k (0⁰ em L=0) ⇒ RefusedOutOfFamily do todo — mesmo canal do caso único");
}

void sersum_dec36_split_misto_conditions_mescladas() {
  group("sersum_dec36_split_misto_conditions_mescladas");
  const Expression k = symbol("k");
  const Expression x = symbol("x");
  const Assumptions completa{less(x, number(1)), greater(x, number(-1))};
  const auto misto = series_sum(add({pow(x, k), pow(rational(1, 2), k)}), k, number(0), completa);
  check(sersum_is_converged(misto) && misto.conditions.size() == 2,
        "[DEC-36 A1] x^k+½^k sob band declarada ⇒ publicado com as 2 condições MESCLADAS (a parte "
        "½ é provada por aritmética e não exige hipótese)");
  // Forma = contrato de dump: soma canônica da constante exata + forma fechada simbólica.
  // Valor independente: substituição x=¼ dá 2+1/(1−¼)=10/3 (mpmath dps60, delta 3.1e-61).
  check_dump(misto.value, "add(2,pow(add(1,mul(-1,x)),-1))",
             "[DEC-36 A1] forma mista 2 + (1−x)^-1 — substituição x=¼ fecha em 10/3 contra oracle");
  // DISCRIMINANTE: a forma publicada NÃO pode ser só a parte simbólica (constante perdida) nem
  // só a racional — qualquer publicação parcial cai vermelha.
  check(!expr_equal(misto.value,
                    pow(add({number(1), mul({number(-1), x})}), number(-1))) &&
            !expr_equal(misto.value, number(2)),
        "[DEC-36 A1 controle] judicador REJEITA a forma parcial (1−x)^-1 ou 2 isolados — falha "
        "sob perda da parcela outra");
  // Ordem inversa dos somandos: MESMO resultado (composição pura não depende da posição).
  const auto invertido =
      series_sum(add({pow(rational(1, 2), k), pow(x, k)}), k, number(0), completa);
  check(expr_equal(invertido.value, misto.value) && invertido.conditions.size() == 2,
        "[DEC-36 A1] ordem inversa dos somandos publica a MESMA árvore e mesmas conditions");
}

// --- [DEC-36 A2] REINDEXAÇÃO r^{c·k} em somas geométricas --------------------------------------
// Esperados INDEPENDENTES: racionais à mão confirmados por somas parciais mpmath dps=60 em N=600
// (sem quad nem nsum cru): tmp/exec-dec36-a2/oracle_dec36_a2.py -> oracle_output.txt
// (|delta| ≤ 9.4e-60 em todos; cauda telescópica residual 0.0). Rótulo [numeric-evidence].
// Regra de ramo: só c INTEIRO-ESTRUTURAL publica — com expoente inteiro a identidade
// r^{ck}=(r^c)^k vale sem ambiguidade de ramo mesmo em base negativa; c fracionário/simbólico é
// AUSÊNCIA nomeada fail-closed (não há hypothesis declarável de integralidade na casa).
void sersum_dec36_a2_reindexacao_c_positiva() {
  group("sersum_dec36_a2_reindexacao_c_positiva");
  const Expression k = symbol("k");
  const auto c2 = series_sum(pow(rational(1, 2), mul({number(2), k})), k);
  const auto c2_a3 = series_sum(mul({number(3), pow(rational(1, 3), mul({number(2), k}))}), k);
  check(sersum_value_is(c2, Rational(4, 3)) && sersum_value_is(c2_a3, Rational(27, 8)) &&
            c2.conditions.size() == 0 && c2_a3.conditions.size() == 0,
        "[DEC-36 A2] Σ(½)^{2k}=4/3 e Σ3·(⅓)^{2k}=27/8 EXATOS com ratio efetivo s=r² provado por "
        "aritmética (conditions vazias-provadas; mpmath dps60 delta 0/9.3e-61)");
  const auto l1 = series_sum(pow(rational(1, 2), mul({number(2), k})), k, number(1));
  const auto lmenos1 = series_sum(pow(rational(1, 2), mul({number(2), k})), k, number(-1));
  check(sersum_value_is(l1, Rational(1, 3)) && sersum_value_is(lmenos1, Rational(16, 3)),
        "[DEC-36 A2] deslocamento sob reindexação: Σ_{k≥1}(½)^{2k}=1/3 e Σ_{k≥−1}=16/3 EXATOS "
        "(à mão: s^L/(1−s) com s=¼; oráculo confirma os dois)");
  const auto base_neg_par = series_sum(pow(rational(-1, 2), mul({number(2), k})), k);
  check(sersum_value_is(base_neg_par, Rational(4, 3)),
        "[DEC-36 A2/ramo] (-½)^{2k}=(¼)^k ⇒ 4/3: expoente INTEIRO torna a fusão segura até em "
        "base negativa (identidade sem ambiguidade de ramo — regra SER-HANG respeitada)");
  // DISCRIMINANTE: judicador rejeita a fórmula ingênua que NÃO eleva a razão a c e perturbações.
  check(!sersum_value_is(c2, Rational{2}) && !sersum_value_is(c2, Rational(4, 9)),
        "[DEC-36 A2 controle] judicador REJEITA 2 (esqueceu s=r²) e 4/9 (perturbação) no lugar "
        "de 4/3 — falha sob expectativa errada");
}

void sersum_dec36_a2_reindexacao_c_negativa() {
  group("sersum_dec36_a2_reindexacao_c_negativa");
  const Expression k = symbol("k");
  // c=−1 INVERTE convergência nos dois sentidos: base divergente converge e base convergente não.
  const auto reviveu = series_sum(pow(number(2), mul({number(-1), k})), k);
  const auto neg_base = series_sum(pow(number(-2), mul({number(-1), k})), k);
  check(sersum_value_is(reviveu, Rational{2}) && sersum_value_is(neg_base, Rational(2, 3)),
        "[DEC-36 A2] Σ2^(−k)=Σ(½)^k=2 e Σ(−2)^(−k)=Σ(−½)^k=2/3 EXATOS — base DIVERGENTE ressuscita "
        "sob reindexação (à mão s=1/(−2)=−½; oráculo delta 0/7.8e-62)");
  const auto destruida = series_sum(pow(rational(1, 2), mul({number(-1), k})), k);
  check(destruida.value.is_null() && destruida.status == SeriesSumStatus::RefusedDivergent,
        "[DEC-36 A2] Σ(½)^(−k) tem s=2 ⇒ RefusedDivergent: o gate DEC-32 incide sobre a RAZÃO "
        "EFETIVA s=r^c, não sobre a base crua — Abel/Cesàro jamais publicado");
  // DISCRIMINANTE: a fórmula ingênua a/(1−r)=1/(1−2)=−1 não pode sair; divergente não convence.
  check(!sersum_is_converged(destruida) && !sersum_value_is(reviveu, Rational{-1}),
        "[DEC-36 A2 controle] judicador REJEITA −1 (fórmula sem |s|<1) e classificar s=2 como "
        "convergido — falha sob perturbação");
}

void sersum_dec36_a2_borda_e_degenerada() {
  group("sersum_dec36_a2_borda_e_degenerada");
  const Expression k = symbol("k");
  const auto borda_um = series_sum(pow(number(1), mul({number(2), k})), k);
  const auto borda_menos_um = series_sum(pow(number(-1), mul({number(2), k})), k);
  check(borda_um.value.is_null() && borda_um.status == SeriesSumStatus::RefusedDivergent &&
            borda_menos_um.value.is_null() &&
            borda_menos_um.status == SeriesSumStatus::RefusedDivergent,
        "[DEC-36 A2] bordas |s|=1 (1^{2k} e (−1)^{2k}=1^k) ⇒ RefusedDivergent com value NULO — "
        "borda continua recusa nomeada após reindexação (DEC-32 intacto)");
  const auto degenerada = series_sum(pow(rational(1, 4), mul({number(0), k})), k);
  check(degenerada.value.is_null() &&
            degenerada.status == SeriesSumStatus::RefusedOutOfFamily,
        "[DEC-36 A2] c=0 degrada para CONSTANTE (fold dissolve 0·k e r⁰): cai no canal de constante "
        "pré-existente — mesma recusa nomeada do pin '½^k+5'");
  const auto zero_pos = series_sum(pow(number(0), mul({number(2), k})), k);
  const auto zero_neg = series_sum(pow(number(0), mul({number(-1), k})), k);
  check(zero_pos.value.is_null() && zero_pos.failure == FailureKind::InvalidArgument &&
            zero_neg.value.is_null() && zero_neg.failure == FailureKind::InvalidArgument,
        "[DEC-36 A2] 0^{2k} (0⁰ em L=0) e 0^{−k} (indefinida) ⇒ RefusedOutOfFamily + "
        "InvalidArgument — mesmo mapeamento do caminho sem escala");
  check(!sersum_is_converged(degenerada),
        "[DEC-36 A2 controle] judicador REJEITA classificar a constante degenerada como convergida");
}

void sersum_dec36_a2_c_nao_estrutural_absencia() {
  group("sersum_dec36_a2_c_nao_estrutural_absencia");
  const Expression k = symbol("k");
  // c fracionário ou simbólico SEM hypothesis ⇒ AUSÊNCIA nomeada no canal da hipótese insuficiente
  // (M3: afirma-se o CANAL completo — value nulo + ConvergedConditional + NotSupported).
  const auto fracionaria = series_sum(pow(rational(1, 4), mul({rational(1, 2), k})), k);
  const auto simbolica = series_sum(pow(rational(1, 4), mul({symbol("c"), k})), k);
  check(fracionaria.value.is_null() &&
            fracionaria.status == SeriesSumStatus::ConvergedConditional &&
            fracionaria.failure == FailureKind::NotSupported && simbolica.value.is_null() &&
            simbolica.status == SeriesSumStatus::ConvergedConditional &&
            simbolica.failure == FailureKind::NotSupported,
        "[DEC-36 A2] c=½ e c=símbolo ⇒ AUSÊNCIA nomeada (mesmo canal de DEC-32(ii)): reindexação "
        "toca lattice de expoentes e colide com regras de ramo — sem integralidade declarável, "
        "fail-closed. GAP declarado: Σ(¼)^{k/2}=Σ(½)^k=2 matematicamente (oráculo mediu 2.0) mas "
        "NÃO publica — incompletude honesta, nunca palpite");
  check(!sersum_is_converged(fracionaria) && !sersum_is_converged(simbolica),
        "[DEC-36 A2 controle] judicador REJEITA classificar ausência-de-c como convergido");
}

void sersum_dec36_a2_simbolico_band_na_razao_efetiva() {
  group("sersum_dec36_a2_simbolico_band_na_razao_efetiva");
  const Expression k = symbol("k");
  const Expression x = symbol("x");
  const auto sem_hyp = series_sum(pow(x, mul({number(2), k})), k);
  const Assumptions banda_x{less(x, number(1)), greater(x, number(-1))};
  const auto inferencia = series_sum(pow(x, mul({number(2), k})), k, number(0), banda_x);
  check(sem_hyp.value.is_null() && sem_hyp.failure == FailureKind::NotSupported &&
            inferencia.value.is_null() && inferencia.failure == FailureKind::NotSupported,
        "[DEC-36 A2] x^{2k} sem hypothesis E com band apenas sobre x ⇒ AUSÊNCIA: a implicação "
        "|x|<1 ⇒ |x²|<1 é INFERÊNCIA, vedada pela política da casa ('só o declarado viaja') — a "
        "band precisa incidir sobre a razão EFETIVA x²");
  const Assumptions banda_x2{less(pow(x, number(2)), number(1)),
                             greater(pow(x, number(2)), number(-1))};
  const auto publicado = series_sum(pow(x, mul({number(2), k})), k, number(0), banda_x2);
  check(sersum_is_converged(publicado) && publicado.conditions.size() == 2,
        "[DEC-36 A2] x^{2k} sob band DECLARADA sobre x² ⇒ publica com as 2 condições viajando");
  // Valor independente da forma: substituição x=¼ dá 1/(1−1/16)=16/15 (oráculo dps60, delta 0).
  check_dump(publicado.value, "pow(add(1,mul(-1,pow(x,2))),-1)",
             "[DEC-36 A2] forma canônica (1−x²)^-1 — substituição x=¼ fecha em 16/15 contra oracle");
  check(!sersum_is_converged(inferencia),
        "[DEC-36 A2 controle] judicador REJEITA publicar a partir de band sobre a base crua — "
        "inferência entre expressões distintas permanece vedada");
}

void sersum_dec36_a2_split_convergente() {
  group("sersum_dec36_a2_split_convergente");
  const Expression k = symbol("k");
  // O split A1 herda a reindexação de graça: cada somando passa pelo MESMO leitor ampliado.
  const auto split =
      series_sum(add({pow(rational(1, 2), mul({number(2), k})), pow(rational(1, 3), k)}), k);
  check(sersum_value_is(split, Rational(17, 6)) && split.conditions.size() == 0,
        "[DEC-36 A2+A1] Σ(½)^{2k}+Σ(⅓)^k=4/3+3/2=17/6 EXATO com conditions VAZIAS-provadas "
        "(à mão; oráculo parcial dps60 delta 3.1e-61)");
  const auto wrapper_mul =
      series_sum(mul({pow(rational(1, 2), mul({number(2), k})), number(1)}), k);
  const auto wrapper_add =
      series_sum(add({pow(rational(1, 2), mul({number(2), k})), number(0)}), k);
  check(sersum_value_is(wrapper_mul, Rational(4, 3)) &&
            sersum_value_is(wrapper_add, Rational(4, 3)),
        "[DEC-36 A2] wrappers triviais ((e)*1 e e+0) publicam o MESMO 4/3 da forma limpa");
  // DISCRIMINANTE: publicação parcial de UMA parte cai vermelha.
  check(!sersum_value_is(split, Rational(4, 3)),
        "[DEC-36 A2 controle] judicador REJEITA 4/3 (só a parte reindexada) no lugar de 17/6");
}

void sersum_dec36_a2_split_recusas() {
  group("sersum_dec36_a2_split_recusas");
  const Expression k = symbol("k");
  const auto div_domina =
      series_sum(add({pow(rational(1, 2), mul({number(2), k})), pow(number(2), k)}), k);
  const auto contamina =
      series_sum(add({pow(rational(1, 2), mul({number(2), k})),
                      pow(rational(1, 4), mul({rational(1, 2), k}))}),
                  k);
  check(div_domina.value.is_null() && div_domina.status == SeriesSumStatus::RefusedDivergent &&
            contamina.value.is_null() &&
            contamina.failure == FailureKind::NotSupported,
        "[DEC-36 A2] parte divergente ⇒ RefusedDivergent do todo; parte de c fracionário ⇒ AUSÊNCIA "
        "do todo (fail-closed propagado pelo split existente)");
  const auto afim = series_sum(pow(rational(1, 2), add({k, number(1)})), k);
  check(afim.value.is_null() && afim.status == SeriesSumStatus::RefusedOutOfFamily,
        "[DEC-36 A2 fronteira] expoente AFIM k+1 PERMANECE fora-da-família: o lote fixado cobre só "
        "c·index, deslocamentos aditivos não entram (recusa pré-A2 intacta)");
  check(!sersum_is_converged(div_domina),
        "[DEC-36 A2 controle] judicador REJEITA convergência do split-divergente — falha sob "
        "perturbação do estado");
}

// Teto do eixo c [DEC-36 A2/S2 — correção de RESOURCE do QA]: RED medido antes do conserto —
// `timeout 30 red_s2.exe 1000000` saiu rc=124 sem saída (accumulation linear em rational_power
// é quadrático em bignum); GREEN medido: recusa tipada em 0.3 ms. O próprio tempo da suíte é
// evidência: um regresso ao travamento faria este grupo estourar o teto dos portões.
void sersum_dec36_a2_teto_escala() {
  group("sersum_dec36_a2_teto_escala");
  const Expression k = symbol("k");
  EXPECT_REJECT(series_sum(pow(rational(1, 2), mul({number(1000000), k})), k),
                "[DEC-36 A2/S2] escala c=1e6 acima do teto local ±2048 ⇒ reject_overflow nomeado "
                "e RÁPIDO (RED: travava >30 s; GREEN: 0.3 ms medidos) — jamais publicação parcial");
  EXPECT_REJECT(series_sum(pow(rational(1, 2), mul({number(-1000000), k})), k),
                "[DEC-36 A2/S2] escala negativa −1e6 cai no mesmo teto nomeado");
  // Borde LLONG_MIN: comparação em Q EXATO antes de qualquer conversão a long long —
  // -(-2^63) daria UB em rational_power (count negativo) e o ciclo nunca terminaria.
  EXPECT_REJECT(
      series_sum(pow(rational(1, 2), mul({rational(-9223372036854775807LL - 1, 1), k})), k),
      "[DEC-36 A2/S2] LLONG_MIN como escala ⇒ recusa nomeada, nunca trava nem publica");
  EXPECT_REJECT(series_sum(pow(rational(1, 2), mul({number(2049), k})), k),
                "[DEC-36 A2/S2] c=2049 (teto+1) também recusado — fronteira apertada nos dois lados");
  // Aceitação NO teto publica EXATO: esperado calculado por OUTRO MEIO — exponenciação binária
  // de Integer (caminho independente da multiplicação racional repetida do motor):
  // Σ(½)^{2048k} = q/(q−1) com q=2^2048 (à mão: a·s^L/(1−s) com s=2^-2048).
  const auto borda = series_sum(pow(rational(1, 2), mul({number(2048), k})), k);
  const Rational esperado(Integer{2}.pow(2048), Integer{2}.pow(2048) - Integer{1});
  check(sersum_value_is(borda, esperado) && borda.conditions.size() == 0,
        "[DEC-36 A2/S2] c=2048 (=teto) publica q/(q−1), q=2^2048, EXATO com conditions VAZIAS-"
        "provadas — o teto NÃO quebra capacidade legítima dentro do budget medido (<1 s)");
  check(!sersum_value_is(borda, Rational{2}),
        "[DEC-36 A2/S2 controle] judicador REJEITA 2 na borda (fórmula ingênua que esqueceu "
        "s=r^2048) — falha sob expectativa errada");
}

// --- [DEC-36 A3] FATIA ARITMÉTICO-GEOMÉTRICA Σ k·r^k (candidato registrado na DEC-36) -----------
// Esperados INDEPENDENTES: derivação por série formal em Fraction + prova de residual exato
// R_N = fechada - parcial(N) -> 0 (tmp/exec-series-kpoly/oracle_kpoly.py -> oracle_output.txt);
// cross-check numerico mpmath dps=80 (sem quad nem nsum cru): |delta| <= 2.1e-81 em todos.
// Rotulo [numeric-evidence]. Formula (a mao, series formais): soma_{k>=n} k*q^k =
// q^n*(q + n*(1-q))/(1-q)^2 para |q|<1. Identidade classica de confirmacao independente:
// soma k*x^k = x/(1-x)^2 e a derivada da geometrica - substituicao x=1/4 da 4/9 (oracle).
void sersum_dec36_a3_kpoly_convergida() {
  group("sersum_dec36_a3_kpoly_convergida");
  const Expression k = symbol("k");
  // M1 [numeric-evidence] oracle_output.txt: soma k*(1/2)^k=2, 2k*(1/3)^k=3/2, k*(-1/2)^k=-2/9,
  // 5k*(-2/5)^k=-50/49 - EXATOS por aritmetica rational; conditions VAZIAS-provadas.
  check(sersum_value_is(series_sum(mul({k, pow(rational(1, 2), k)}), k), Rational{2}) &&
            sersum_value_is(series_sum(mul({number(2), k, pow(rational(1, 3), k)}), k),
                            Rational(3, 2)),
        "[DEC-36 A3] soma k*(1/2)^k=2 e 2k*(1/3)^k=3/2 EXATOS com conditions VAZIAS-provadas "
        "(residuo exato em Q + mpmath dps80 delta<=2.1e-81)");
  check(sersum_value_is(series_sum(mul({k, pow(rational(-1, 2), k)}), k), Rational(-2, 9)) &&
            sersum_value_is(series_sum(mul({number(5), k, pow(rational(-2, 5), k)}), k),
                            Rational(-50, 49)),
        "[DEC-36 A3] razao negativa/fracionaria: k*(-1/2)^k=-2/9 e 5k*(-2/5)^k=-50/49 (a mao: "
        "q/(1-q)^2 com q=-1/2 e 5q/(1-q)^2 com q=-2/5; oracle confere os dois)");
  // DISCRIMINANTE: judicador REJEITA a formula ingenua q/(1-q)^2 SEM o peso k...
  check(!sersum_value_is(series_sum(mul({k, pow(rational(1, 3), k)}), k), Rational(3, 2)),
        "[DEC-36 A3 controle] judicador REJEITA 3/2 (formula SEM peso k = geometrica pura de "
        "q=1/3) no lugar de 3/4 - falha sob expectativa errada");
}

void sersum_dec36_a3_base_inferior_e_composicao() {
  group("sersum_dec36_a3_base_inferior_e_composicao");
  const Expression k = symbol("k");
  // Deslocamento pela formula completa: soma_{k>=1} k*(1/2)^k = 2 (termo k=0 e nulo) e
  // soma_{k>=-1} k*(1/2)^k = 0 (-1*(1/2)^(-1) = -2 cancela exatamente a cauda >=0). Oracle confirma.
  check(sersum_value_is(series_sum(mul({k, pow(rational(1, 2), k)}), k, number(1)), Rational{2}) &&
            sersum_value_is(series_sum(mul({k, pow(rational(1, 2), k)}), k, number(-1)),
                            Rational{0}),
        "[DEC-36 A3] base inferior: soma_{k>=1} k*(1/2)^k=2 e soma_{k>=-1}=0 EXATOS (formula "
        "q^n*(q+n*(1-q))/(1-q)^2; a mao -2+soma_{k>=0}=0; oraculo residuo-exato nos dois)");
  // Composicao com a reindexacao A2: k*(1/2)^{2k} tem razao EFETIVA s=1/4 => 4/9;
  // com start=-1 => -32/9 (oracle delta 0).
  const auto reidx = series_sum(mul({k, pow(rational(1, 2), mul({number(2), k}))}), k);
  const auto reidx_baixo =
      series_sum(mul({k, pow(rational(1, 2), mul({number(2), k}))}), k, number(-1));
  check(sersum_value_is(reidx, Rational(4, 9)) && sersum_value_is(reidx_baixo, Rational(-32, 9)) &&
            reidx.conditions.size() == 0,
        "[DEC-36 A3+A2] k*(1/2)^{2k}: s=1/4 => 4/9 e soma_{k>=-1} = -32/9 EXATOS (gate DEC-32 "
        "incide sobre s; a mao q=1/4: (1/4)/(9/16)=4/9 e 4*(1/4-3/4)*16/9=-32/9)");
  // Wrappers triviais e renomeacao: mesmo valor publicado da forma limpa.
  const Expression limpo = mul({k, pow(rational(1, 2), k)});
  const Expression n = symbol("n");
  check(sersum_value_is(series_sum(mul({limpo, number(1)}), k), Rational{2}) &&
            sersum_value_is(series_sum(add({limpo, number(0)}), k), Rational{2}) &&
            sersum_value_is(series_sum(mul({n, pow(rational(1, 2), n)}), n), Rational{2}),
        "[DEC-36 A3] wrappers ((e)*1, e+0) e indice renomeado k->n publicam o MESMO 2 (invariancia)");
  // DISCRIMINANTE: formulas parciais (esqueceram o termo n*(1-q) ou o shift) caem vermelhas.
  check(!sersum_value_is(reidx_baixo, Rational(4, 9)) && !sersum_value_is(reidx_baixo, Rational{2}),
        "[DEC-36 A3 controle] judicador REJEITA 4/9 e 2 no lugar de -32/9 (perda do shift "
        "negativo) - falha sob perturbacao");
}

void sersum_dec36_a3_divergentes_bordas() {
  group("sersum_dec36_a3_divergentes_bordas");
  const Expression k = symbol("k");
  // Termos k*r^k CRESCEM mais que r^k puro nas bordas: recusa DIVERGENTE nomeada sempre
  // (Abel/Cesaro 1/2 ou -1/4 jamais publicados; [numeric-evidence] termos sem limite medidos).
  const auto borda_um = series_sum(mul({k, pow(number(1), k)}), k);
  const auto borda_menos_um = series_sum(mul({k, pow(number(-1), k)}), k);
  check(borda_um.value.is_null() && borda_um.status == SeriesSumStatus::RefusedDivergent &&
            borda_menos_um.value.is_null() &&
            borda_menos_um.status == SeriesSumStatus::RefusedDivergent,
        "[DEC-36 A3] bordas k*1^k e k*(-1)^k => RefusedDivergent com value NULO - Abel nem "
        "Cesaro silencioso (termos +-299 em N=300 medidos pelo oracle)");
  const auto explode = series_sum(mul({k, pow(number(2), k)}), k);
  const auto oscila_explode = series_sum(mul({k, pow(number(-2), k)}), k);
  // Base 0 com limite inferior POSITIVO: todos os termos sao identicamente nulos (0^k=0 para
  // k>=1) - publica 0 por prova direta, mesma política do coeficiente nulo do mapeamento de header.
  const auto zero_pos = series_sum(mul({k, pow(number(0), k)}), k, number(1));
  check(sersum_value_is(zero_pos, Rational{0}) && sersum_is_converged(zero_pos),
        "[DEC-36 A3] soma_{k>=1} k*0^k = 0 CONVERGIDO (termos identicamente nulos; a recusa "
        "InvalidArgument vale apenas quando 0^0 cairia na base inferior <=0)");
  check(explode.value.is_null() && explode.status == SeriesSumStatus::RefusedDivergent &&
            oscila_explode.value.is_null() &&
            oscila_explode.status == SeriesSumStatus::RefusedDivergent,
        "[DEC-36 A3] r=+-2 (divergentes) => recusa DIVERGENTE nomeada, sem palpite");
  check(!sersum_is_converged(explode) && !sersum_is_converged(borda_um),
        "[DEC-36 A3 controle] judicador REJEITA classificar divergente/borda como convergido");
}

void sersum_dec36_a3_simbolicas_band() {
  group("sersum_dec36_a3_simbolicas_band");
  const Expression k = symbol("k");
  const Expression x = symbol("x");
  // DEC-32(ii) letra: ratio simbolico SEM hypothesis => AUSENCIA nomeada no canal existente;
  // meia band NAO publica; band completa sobre x => publica x/(1-x)^2 com as 2 condicoes viajando.
  const auto sem_hyp = series_sum(mul({k, pow(x, k)}), k);
  const auto meia = series_sum(mul({k, pow(x, k)}), k, number(0), Assumptions{less(x, number(1))});
  check(sem_hyp.value.is_null() && sem_hyp.status == SeriesSumStatus::ConvergedConditional &&
            sem_hyp.failure == FailureKind::NotSupported && meia.value.is_null() &&
            meia.failure == FailureKind::NotSupported,
        "[DEC-36 A3] soma k*x^k sem hypothesis (ou meia band) => AUSENCIA nomeada (mesmo canal "
        "de DEC-32(ii)) - nunca valor silencioso");
  const Assumptions banda{less(x, number(1)), greater(x, number(-1))};
  const auto publicado = series_sum(mul({k, pow(x, k)}), k, number(0), banda);
  check(sersum_is_converged(publicado) && publicado.conditions.size() == 2,
        "[DEC-36 A3] soma k*x^k sob band declarada => publicado com as 2 condicoes MESCLADAS");
  // Forma e contrato (D4): identidade classica x/(1-x)^2 (derivada da geometrica). Valor
  // independente por substituicao: x=1/4 => (1/4)/(9/16)=4/9 (oracle dps80, delta 0).
  check_dump(publicado.value, "mul(x,pow(add(1,mul(-1,x)),-2))",
             "[DEC-36 A3] forma canonica x*(1-x)^-2 - substituicao x=1/4 fecha em 4/9 contra oracle");
  check(!sersum_is_converged(meia),
        "[DEC-36 A3 controle] judicador REJEITA publicar a partir de band incompleta");
}

void sersum_dec36_a3_fora_da_familia_registrados() {
  group("sersum_dec36_a3_fora_da_familia_registrados");
  const Expression k = symbol("k");
  // k^2 sai da fatia linear: soma k^2*(1/2)^k = 6 E verdade matematica ([numeric-evidence]
  // oracle mediu 6.0) mas a fatia cobre so peso linear em k - AUSENCIA honesta, candidato
  // nomeado na DEC-36 com esperado medido. Grafia explicita k*k pinada junto (fold funde em k^2).
  const SeriesSumOutcome quadratica =
      series_sum(mul({pow(k, number(2)), pow(rational(1, 2), k)}), k);
  const SeriesSumOutcome qq_explicita = series_sum(mul({k, k, pow(rational(1, 2), k)}), k);
  check(quadratica.value.is_null() && qq_explicita.value.is_null() &&
            quadratica.status == SeriesSumStatus::RefusedOutOfFamily &&
            qq_explicita.status == SeriesSumStatus::RefusedOutOfFamily,
        "[DEC-36 A3 fronteira] k^2*(1/2)^k (k^2 e k*k explicito) => RefusedOutOfFamily - esperado "
        "6 MEDIDO pelo oracle mas NAO publicado (peso polinomial geral e candidato futuro nomeado)");
  // -ln2: harmonica alternada = ln2 ~ 0.693147 ([numeric-evidence] oracle dps80 delta 0); familia
  // COM 1/k fora da fatia e ln2 exigiria constante nova - gap registrado, ausencia pinada.
  const SeriesSumOutcome harmonica_alt =
      series_sum(mul({pow(number(-1), add({k, number(1)})), pow(k, number(-1))}), k);
  check(harmonica_alt.value.is_null(),
        "[DEC-36 A3 gap registrado] harmonica alternada (-ln2) => ausencia - familia com 1/k fora "
        "da fatia; esperado ln2 medido no oracle, publicacao exige lote proprio");
  // Regra de ramo SER-HANG: expoente fracionario c*k sobre base negativa NAO publica mesmo com
  // o fator linear presente (fail-closed de A2 intacto).
  const SeriesSumOutcome ramo =
      series_sum(mul({k, pow(rational(-1, 4), mul({rational(1, 2), k}))}), k);
  check(ramo.value.is_null() && ramo.status == SeriesSumStatus::ConvergedConditional &&
            ramo.failure == FailureKind::NotSupported,
        "[DEC-36 A3/SER-HANG] k*(-1/4)^{k/2} (c fracionario) => AUSENCIA nomeada - regra de "
        "ramo fail-closed nao contornada pelo fator polinomial");
  check(!sersum_is_converged(quadratica) && !sersum_is_converged(ramo),
        "[DEC-36 A3 controle] judicador REJEITA classificar as ausencias como convergidas");
}

void sersum_dec36_a3_split_interacao() {
  group("sersum_dec36_a3_split_interacao");
  const Expression k = symbol("k");
  // O split A1 herda a fatia A3 de graca: cada somando passa pelo MESMO leitor ampliado.
  const auto mixto =
      series_sum(add({mul({k, pow(rational(1, 2), k)}), pow(rational(1, 3), k)}), k);
  check(sersum_value_is(mixto, Rational(7, 2)) && mixto.conditions.size() == 0,
        "[DEC-36 A3+A1] soma[k*(1/2)^k+(1/3)^k]=2+3/2=7/2 EXATO com conditions VAZIAS-provadas "
        "(a mao; composicao pura dos gates DEC-32)");
  // Parte divergente domina o todo: cancelamento/plausibilidade NUNCA e calculado (DEC-36).
  const auto div_domina =
      series_sum(add({mul({k, pow(number(2), k)}), mul({k, pow(rational(1, 2), k)})}), k);
  check(div_domina.value.is_null() && div_domina.status == SeriesSumStatus::RefusedDivergent,
        "[DEC-36 A3+A1] k*2^k+k*(1/2)^k => RefusedDivergent do TODO - publicacao parcial vedada, "
        "nenhum Abel/Cesaro plausivel entre partes");
  check(!sersum_value_is(mixto, Rational{2}) && !sersum_is_converged(div_domina),
        "[DEC-36 A3 controle] judicador REJEITA 2 (so a parte A3) e convergencia do split "
        "divergente - falha sob perturbacao");
}

void cen_blocos_sersum_fatia_geometrica() {
  sersum_fatia_geometrica_convergida();
  sersum_wrappers_e_renomeada();
  sersum_divergentes_recusa_nomeada();
  sersum_fora_da_familia_recusa();
  sersum_hypotheses_simbolicas();
  sersum_coeff_symbolico_sem_hypothesis();
  sersum_coeficiente_nulo_e_rao_zero();
  sersum_dec36_split_par_trinario();
  sersum_dec36_split_sinal_e_base_inferior();
  sersum_dec36_split_divergente_domina();
  sersum_dec36_split_simbolico_fail_closed();
  sersum_dec36_split_misto_conditions_mescladas();
  sersum_dec36_a2_reindexacao_c_positiva();
  sersum_dec36_a2_reindexacao_c_negativa();
  sersum_dec36_a2_borda_e_degenerada();
  sersum_dec36_a2_c_nao_estrutural_absencia();
  sersum_dec36_a2_simbolico_band_na_razao_efetiva();
  sersum_dec36_a2_split_convergente();
  sersum_dec36_a2_split_recusas();
  sersum_dec36_a2_teto_escala();
  sersum_dec36_a3_kpoly_convergida();
  sersum_dec36_a3_base_inferior_e_composicao();
  sersum_dec36_a3_divergentes_bordas();
  sersum_dec36_a3_simbolicas_band();
  sersum_dec36_a3_fora_da_familia_registrados();
  sersum_dec36_a3_split_interacao();
}

void cen_blocos_series_limites_base() {
  cov_serie_transcendentais_profundas();
  cov_serie_racionais_e_inversas();
  cov_serie_gaps_capability();
  cov_serie_arcsin_resolvido();
  cov_serie_tiginv_controles();
  cov_notable_angulos_pio();
  cov_notable_inversas_padrao();
  cov_notable_controles_negativos();
  cov_notable_sextons_racionais_forward();   // [SHC-132] marcas sextos-racionais + coerência
  cov_serie_laurent_resolvido();
  cov_limite_formas_indeterminadas();
  cov_limite_ausencias_honras_dec25_osc();
  cov_derivadas_ordem_superior();
  cov_integral_primitiva_nao_elementar();
  cov_integral_termo_a_termo_gap();
  sercrossi_integracao_termo_a_termo();
  sercrossi_familias_e_recusas();
  sercrossi_ausencias_e_limites();
  sercoeff_acessor_nomeado();
}

void cen_blocos_colecao_potencias() {
  serhang_arcsin_arccos_ordens_altas();
  serhang_arccos_mesmo_mecanismo();
  serhang_irmaos_nao_arcsin();
  serhang_rota_laurent();
  serhang_argumentos_vizinhos();
  serhang_controles_discriminantes();
  serhang_ausencias_intactas();
  serhang_ramo_ninho_base_negativa();
  serhang_ramo_controles_positivos_colapsam();
  serhang_limites_residual_pinados();
  serhang_fronteira_base_nula_e_ramo();
  serhang_fronteira_base_irracional();
}

static int symmath_suite_calculus_coverage_series_limits() {
  std::cout << "SymMath " << symmath_version() << " — cobertura series/limites/integrais\n";
  cen_blocos_series_limites_base();
  cen_blocos_colecao_potencias();
  cov_numericos_contra_oraculo_externo();
  cen_blocos_sersum_fatia_geometrica();
  return report("cobertura-series-limites valida");
}

SYM_MATH_REGISTER("calculus_coverage_series_limits", "calculus",
                  symmath_suite_calculus_coverage_series_limits)
