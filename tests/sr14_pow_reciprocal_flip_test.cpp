// sr14_pow_reciprocal_flip_test.cpp — [SR-14/INT-11] flip-autorizado-do-dono(2026-12-16) do
// roteamento-genérico Pow(base,−k) em split_reciprocal (src/calculus/integrate.cpp), família ctest
// math_calculus. JUSTIFICATIVA-MATEMÁTICA(registro-vinculante docs/decisoes_dono Bônus-SR-14):
//   Pow(b,−k) = 1/b^k  para b≠0 (identidade de expoentes em Q) ⇒ o denominador vira b^k e as famílias
// existentes (parciais/quadrática/log-ratio) consomem SEM segunda verdade derivativa. HIPÓTESE base≠0
// EXPLÍCITA-obrigatória-pelo-canal-Assumptions(nonzero) DEC-S2-style (precedente gate-int-PAR(c)); k=1
// permanece idêntico-byte-a-byte (contrato-legado D01/D04/2.173 intocado — aditivo-na-fronteira).
// NÃO-mira-métrica: os pins abaixo fixam IDENTIDADES matemáticas conferidas-vs-sympy-INDEPENDENTE
// (+oracle-de-derivação-da-casa confirms_antiderivative gateia toda publicação Closed).
//
// §7 ativa: TODOS os valores re-medidos pré-pin contra lib PRISTINA-com-o-patch-ISOLADO
// (tmp/exec-sr14/{build-lib,pm-build}; probes probe..probe6). Transições-measured RED→green:
// ∫dx/(x²+1)²-em-forma-POW e ∫(x²+3)/(x²+1)² eram st=7-absent pre-flip-base → resolve-pos-flip-hyp.
// DRIFT-ZERO-provado-corpus-wide: todos os casos-já-resolvidos (incl. vizinhos anti-SOLV-003: base
// negativa-literal (−x)^(−2/−3), radical (√x)^(−3/−4), frac-k (x+1)^(−3/2)) IDÊNTICOS-byte-a-byte
// entre pristine-base e patch-isolado-sem-hipótese (probes; diff vazio medido).
//
// RULAGEM-DIRECTIVE-2(primeiro-uso-no-repo; registrado-no-frag docs/sr14_flip_pow_reciprocal.md):
// cada pin rotulado [CONTRACT] (promessa-ao-usuário) ou [CHARACTERIZATION] (retrato-do-estado-atual;
// derrubável-por-correção-de-sonoridade-com-justificativa-documentada).
//
// Label promotion recorded here (qa-sr14 adversarial verdict, finding N-2): the hypothesis-gate
// non-vacuity pin carries [CONTRACT], not [CHARACTERIZATION]. Its failure mode is unsound silent
// publication rather than benign portrait drift — sabotage S1 in that verdict makes it fail loudly —
// so treating it as droppable under a soundness justification would weaken the guarantee that protects
// the core promise of the flip. The two remaining honest-absence pins in the same group keep their
// [CHARACTERIZATION] label.
#include "harness.hpp"

#include <string>

#include "symmath/calculus/integrate.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }

IntegrationResult integrar(const Expression& f, const Assumptions& a = {}) {
  IntegrateOptions opcoes;
  opcoes.assumptions = a;
  return integrate(f, X(), opcoes);
}

Expression quadrado_soma() { return make_add({pow(X(), number(2)), number(1)}); }

const std::string PRIMITIVA_2173 = "add(add(mul(1/2,x,pow(add(1,pow(x,2)),-1)),mul(1/2,arctan(x))),C)";

// [CONTRACT] G&R 2.173-1-class na forma POW: sob nonzero(base) explícita a identidade
// Pow(b,−2)=1/b² abre a rota — primitiva BYTE-IDÊNTICA à porta-inv-controle (medido) e derivada
// confirma no oráculo-da-casa (+ sympy independentePACKAGE: d/dx[x/(2q)+atan(x)/2]=1/q² ✓).
void contract_pow_form_classico_2173() {
  group("sr14_contract_pow_form_2173");
  const Assumptions nao_nula{nonzero(quadrado_soma())};
  const IntegrationResult pow_form = integrar(make_pow(quadrado_soma(), number(-2)), nao_nula);
  check(pow_form.resolved() && format(pow_form.value) == PRIMITIVA_2173,
        "[CONTRACT] ∫dx/(x²+1)²-em-forma-POW +nonzero(x²+1): x/(2(x²+1))+½·arctan(x) (flip SR-14)");
  const IntegrationResult inv_controle = integrar(pow(make_mul({quadrado_soma(), quadrado_soma()}), number(-1)));
  check(inv_controle.resolved() && format(inv_controle.value) == PRIMITIVA_2173,
        "[CONTRACT] controle porta-inv JÁ-resolvida-idêntica (paridade-de-formas-do-flip)");
  const Expression numerador_misto = make_add({pow(X(), number(2)), number(3)});
  const IntegrationResult misto = integrar(make_mul({numerador_misto, make_pow(quadrado_soma(), number(-2))}), nao_nula);
  check(misto.resolved() &&
            format(misto.value) == "add(add(mul(2,add(mul(1/2,x,pow(add(1,pow(x,2)),-1)),"
                                   "mul(1/2,arctan(x)))),arctan(x)),C)",
        "[CONTRACT] ∫(x²+3)/(x²+1)² = 2·[2.173-class]+arctan(x) ((x²+3)/q² = 1/q + 2/q² sympy ✓)");
}

// [CONTRACT] Afim-simbólico k≥2 sob nonzero(a+x): log-form exata quando numerador ≡ base.
void contract_afim_simbolico_log_form() {
  group("sr14_contract_afim_log_form");
  const Expression base = make_add({symbol("a"), X()});
  const Assumptions nao_nula{nonzero(base)};
  const IntegrationResult simplifica = integrar(make_mul({make_add({X(), symbol("a")}),
                                                          make_pow(base, number(-2))}), nao_nula);
  check(simplifica.resolved() && format(simplifica.value) == "add(mul(1/2,log(pow(add(a,x),2))),C)",
        "[CONTRACT] ∫(x+a)/(a+x)² = ½·log((a+x)²) (=log|a+x|; d/dx sympy ✓ — base≠0 gateada)");
  const IntegrationResult cubo_afim = integrar(make_pow(make_add({make_mul({number(2), X()}), number(1)}),
                                                        number(-3)),
                                               Assumptions{nonzero(make_add({make_mul({number(2), X()}), number(1)}))});
  check(cubo_afim.resolved() &&
            format(cubo_afim.value) == "add(mul(-1/16,pow(add(1/2,x),-2)),C)",
        "[CONTRACT] ∫(2x+1)^(−3) hip.: −1/(16(x+½)²) ≡ −1/(4(2x+1)²) legado (equivalência-exata sympy ✓)");
}

// [CHARACTERIZATION] Retratos-do-estado-atual-medido-pré/pós-flip (derrubáveis-sonoramente-com-
// justificativa; drift-visíveis): portas-LEGADAS-intactas-byte-a-byte e AUSÊNCIAS-honestas-permanentes.
void characterization_portas_legadas_intactas() {
  group("sr14_characterization_legados");
  const IntegrationResult dx_x = integrar(pow(X(), number(-1)));
  check(dx_x.resolved() && format(dx_x.value) == "add(log(x),C)",
        "[CHARACTERIZATION] k=1 LEGADO ∫dx/x=log(x) byte-idêntico-pré/pós-flip (D01/D04 intactos)");
  const IntegrationResult afim_k1 = integrar(pow(make_add({X(), number(1)}), number(-1)));
  check(afim_k1.resolved() && format(afim_k1.value) == "add(log(add(1,x)),C)",
        "[CHARACTERIZATION] k=1 LEGADO ∫dx/(x+1)=log(x+1) byte-idêntico (contrato-legado-preservado)");
}

// [CHARACTERIZATION] Vizinhos anti-SOLV-003 (card INT-11): bases negativa-literal/radical/fracionária-k
// seguem resolvidos pelas ROTAS-LEGADAS com valores IDÊNTICOS (drift-zero-medido-probe6).
void characterization_vizinhos_anti_solv003() {
  group("sr14_characterization_vizinhos");
  const IntegrationResult base_negativa = integrar(make_pow(make_mul({number(-1), X()}), number(-2)));
  check(base_negativa.resolved() && format(base_negativa.value) == "add(mul(-1,pow(x,-1)),C)",
        "[CHARACTERIZATION] (−x)^(−2): −1/x via rota-legada (idêntico-pré/pós-flip; base-negativa-ok)");
  const IntegrationResult radical = integrar(pow(sqrt(X()), number(-3)));
  check(radical.resolved() && format(radical.value) == "add(mul(-2,pow(x,-1/2)),C)",
        "[CHARACTERIZATION] (√x)^(−3): −2/√x via rota-legada (radical-se-representável-consome)");
  const IntegrationResult fracionario = integrar(make_pow(make_add({X(), number(1)}), rational(-3, 2)),
                                                 Assumptions{nonzero(make_add({X(), number(1)}))});
  check(fracionario.resolved() && format(fracionario.value) == "add(mul(-2,pow(add(1,x),-1/2)),C)",
        "[CHARACTERIZATION] (x+1)^(−3/2): rota-legada-independente-do-flip (frac-k fora-do-escopo-SR-14)");
}

// Mixed-label group: the hypothesis gate is a CONTRACT promise (see header note, qa-sr14 N-2); the two
// remaining honest absences are portraits of the measured state and stay droppable with justification.
void characterization_gate_e_ausencias_honestas() {
  group("sr14_characterization_gate");
  const IntegrationResult sem_hipotese = integrar(make_pow(quadrado_soma(), number(-2)));
  check(!sem_hipotese.resolved(),
        "[CONTRACT] forma-POW SEM nonzero(base): permanece-AUSÊNCIA (gate-obrigatório-DEC-S2; "
        "discriminador-de-não-vacuidade-do-flip)");
  const Expression base_cubica = make_add({pow(X(), number(3)), number(1)});
  const IntegrationResult nao_afim = integrar(make_mul({X(), make_pow(base_cubica, number(-2))}),
                                              Assumptions{nonzero(base_cubica)});
  check(!nao_afim.resolved(),
        "[CHARACTERIZATION] ∫x/(x³+1)² mesmo-com-nonzero: ausência-honesta (parciais-plenos-p/átomos-"
        "livres-generalização-póstera; gap-registrado-no-frag)");
  const Expression base_parametrica = make_add({symbol("a"), X()});
  const IntegrationResult dois_polos = integrar(make_mul({pow(make_add({X(), number(1)}), number(-1)),
                                                          pow(make_add({X(), number(2)}), number(-1))}));
  check(!dois_polos.resolved(),
        "[CHARACTERIZATION] dois-polos-distintos (x+1)⁻¹(x+2)⁻¹: fora-do-escopo-permanece-recusado");
}

}  // namespace

static int symmath_suite_sr14_pow_reciprocal_flip() {
  std::cout << std::unitbuf;
  std::cout << "SymMath " << symmath_version() << " — suite sr14-pow-reciprocal-flip\n";
  contract_pow_form_classico_2173();
  contract_afim_simbolico_log_form();
  characterization_portas_legadas_intactas();
  characterization_vizinhos_anti_solv003();
  characterization_gate_e_ausencias_honestas();
  return report("sr14 flip valido");
}

SYM_MATH_REGISTER("sr14_pow_reciprocal_flip", "calculus", symmath_suite_sr14_pow_reciprocal_flip)