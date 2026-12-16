// algebra_part_substitute_c27_test.cpp — [cases-c27] conversão-a-regressão das linhas
// machine-readable de tmp/briefs/reports/shc_cycle_027_cases.tsv (+ mapa
// shc_cycle_027_structural_part_substitute_map.md) para a família algebra.
//
// Regra da missão §8 (precedente-canônico c7ec028/[cases-c16]): cada linha foi MEDIDA
// LOCALMENTE pré-conversão contra a lib PRISTINA (git archive HEAD em base/, probes
// tmp/exec-cases-c2731/probe_c31.*) — os pins asserts o MEDIDO, nunca o assumido.
// Recusas-honestas/gaps pinados como AUSÊNCIA-DOCUMENTADA-do-estado-medido-hoje:
// expansão-legítima-futura exige repin deliberado (padrão da casa).
//
// NÃO-convertidas-com-motivo (também no PACKAGE/frag docs/regressoes_cases_c27_c31.md):
// - V2_pod-position/fromend/-neg (CRASH exit=127): chamar select_part com Index POD inválido
//   ABORTA o processo nos dois perfis — nenhum cenário ctest-safe existe até o land do guard
//   SHC-154 (mesma postura de c7ec028 para B01/B03/B04 do SHC-105).
// - V1_P1b/P1c (replace_part posicional/D-index no DAG): unicidade-posicional já pinada em
//   engine_rewriting_test.cpp:373-440 (pins shc150_* vivos, re-confirmados no HEAD); não-duplicar.
// - V1_P5 parcial: part_path intermediário-nulo já pinado em api_shape_test.cpp:767-768.
// - V3_replace_all-chain: zona-paralela SHC-152 (referência-comparativa apenas no relatório;
//   nada interferido — e os pins fixpoint-da-casa já vivem na zona do engine).
#include "harness.hpp"

#include <string>
#include <vector>

#include "symmath/algebra/rational.hpp"
#include "symmath/algebra/structural.hpp"

namespace {

using symmath::testing::X;
using symmath::testing::Y;
using symmath::testing::check;
using symmath::testing::group;
using symmath::testing::report;
using symmath::number;
using symmath::Assumption;
using symmath::Assumptions;
using symmath::Expression;
using symmath::GuardedExpression;
using symmath::Replacement;
using symmath::format;
using symmath::make_add;
using symmath::make_mul;
using symmath::make_pow;
using symmath::nonzero;
using symmath::positive;
using symmath::part;
using symmath::position;
using symmath::span;
using symmath::substitute;

// --- V1_P1/V1_P8/V1_P7: match-por-CONTEÚDO é sonoro; imutabilidade e payloads ok ----------
void cases_c27_ponto_conteudo_sonoro() {
  group("cases_c27_ponto_conteudo");
  const Expression xy = make_mul({X(), Y()});
  const Expression dag = make_add({xy, make_pow(xy, number(1))});
  // V1_P1: TODAS-as-ocorrências trocadas (ReplaceAll coerente; a mecânica-defeito-SHC-150
  // de endereçamento-ponteiro NÃO vive nesta fronteira — medido, mapa §Técnica-0).
  check(symmath::format(substitute(dag, X(), symmath::symbol("z"))) ==
            "add(mul(z,y),pow(mul(z,y),1))",
        "[cases-c27/V1_P1] substitute troca TODAS as ocorrências por conteúdo (irmã-mecânica-"
        "SHC-150 não vive aqui — generalização-exata-encontra-fronteira-sonora)");
  // V1_P8: entrada-imutável + fast-path changed-flag devolve a MESMA forma quando nada muda.
  const Expression antes = dag;
  substitute(dag, X(), symmath::symbol("z"));
  check(format(antes) == format(dag),
        "[cases-c27/V1_P8a] substituição NÃO muta a entrada (imutável-compartilhado)");
  check(format(substitute(dag, symmath::symbol("w"), Y())) == format(dag),
        "[cases-c27/V1_P8b] substituto-sem-ocorrência devolve a mesma árvore (fast-path)");
}

// --- V1_P7: igualdade-estrutural-COMPLETA com payloads discriminantes -----------------------
void cases_c27_payloads_discriminantes() {
  group("cases_c27_payloads");
  const Expression qf = symmath::custom_function(symmath::Identifier{"q"}, {X()});
  check(!symmath::expr_equal(qf, symmath::make_fn(symmath::FnKind::Sin, {X()})),
        "[cases-c27/V1_P7a] custom-function q(x) ≠ builtin sin(x): fn_identity discrimina");
  check(!symmath::expr_equal(symmath::approximate(symmath::Numeric{0.5}),
                             symmath::approximate(symmath::Numeric{0.25})),
        "[cases-c27/V1_P7b] approx compara por BITS bit-a-bit (payload discriminator completo)");
  // Consequência na fronteira: trocar x→z atinge AMBOS os nós mas preserva identidades.
  check(format(substitute(make_add({qf, symmath::make_fn(symmath::FnKind::Sin, {X()})}),
                          X(), symmath::symbol("z"))) == "add(q(z),sin(z))",
        "[cases-c27/V1_P7c] rebuild preserva payload (corrabora card ABSTRATAS-S2b fechado)");
}

// --- V1_P2/V1_P3/V1_P4: semântica-single-pass documentada-AUSENTE na fronteira (SHC-160) ----
void cases_c27_single_pass_sem_declaracao() {
  group("cases_c27_single_pass");
  // V1_P2 (GAP-DOC SHC-160): ponte-vetorial é single-pass first-match-wins; duas-chamadas
  // sequenciais convergem. Ausência-de-declaração-no-header é o gap (OBS §11, NÃO inflado).
  const std::vector<Replacement> par{{X(), Y()}, {Y(), symmath::symbol("z")}};
  check(format(substitute(make_add({X(), number(1)}), par)) == "add(y,1)",
        "[cases-c27/V1_P2·SHC-160] substitute PONTE-VETORIAL É single-pass: add(y,1) — símbolo-"
        "reinserido permanece STALE; header NÃO declara (gap-informacional pinado como estado-"
        "medido-hoje; declaração-additiva ou normalização = decisão-do-dono)");
  check(format(substitute(substitute(make_add({X(), number(1)}), X(), Y()), Y(),
                          symmath::symbol("z"))) == "add(z,1)",
        "[cases-c27/V1_P2-controle] chamadas-SEQUENCIAIS convergem p/ ponto-fixo (contraste "
        "medido na mesma execução — divergência-de-família determinística)");
  // V1_P3: 'to' nunca é re-descido contra as próprias regras (documentado-em-comentario).
  check(format(substitute(make_add({X(), number(1)}), X(),
                          make_mul({X(), Y()}))) == "add(mul(x,y),1)",
        "[cases-c27/V1_P3] to NÃO é re-escrito contra as próprias regras (comportamento-"
        "documentado-em-comentario-interno structural.cpp:50-52; sonoro)");
  // V1_P4 (OBS SHC-159): from-nulo é identidade-silenciosa SEM canal (gap de paridade-de-recusa).
  check(format(substitute(make_add({X(), number(1)}),
                          std::vector<Replacement>{Replacement{Expression{}, Y()}})) == "add(x,1)",
        "[cases-c27/V1_P4·SHC-159] Replacement.from nulo = identidade-SILENCIOSA sem canal — "
        "pinado como estado-medido-hoje (recusa-nomeada-upfront seria a paridade-da-casa; "
        "expansão exige repin deliberado)");
}

// --- V2 canais-nulos da família-substituição (SHC-159; ME-mode registra limitação) ---------
void cases_c27_canais_nulos_shc159() {
  group("cases_c27_canais_nulos");
  // V2_null-to-inner: reject-do-núcleo VAZA pela face-pura (host domain_error nomeado;
  // NO_EXCEPTIONS = ABORT-do-processo exit=127 medido nos DOIS cycles c27+c29 — fora de
  // ctest por design; EXPECT_REJECT registra a limitação no perfil embarcado sem fingir).
  EXPECT_REJECT(substitute(make_add({X(), Y()}), X(), Expression{}),
                "[cases-c27/V2_null-to-inner·SHC-159] to-nulo-dentro-da-árvore: reject-do-núcleo"
                " ('construção inválida: operando nulo em substitute') atravessa a face-PURA — "
                "face-pura deveria recusar-nomeada-upfront como replace_part(:424/:431)");
  // V2_null-to-top: nulo-SILENCIOSO indistinguível-de-resposta-legítima (AMBOS os perfis
  // medidos idênticos — probe NE tmp/exec-cases-c2731/ne_probe.*).
  check(substitute(X(), X(), Expression{}).is_null(),
        "[cases-c27/V2_null-to-top·SHC-159] substitute(x,x,NULL) devolve Expression() nulo "
        "SILENCIOSO — ausencias-indistinguiveis-de-resposta-legitima; replace_part RECUSA-"
        "nomeada o input equivalente (paridade-de-canais é o gap registrado)");
}

// --- V1_P6 canal-GUARDED: colapso-Nonzero ✓ / denominador ✓ / malformado ✓ ----------------
Expression x_plus_one_guarded() { return make_add({X(), number(1)}); }
// A hipótese usa o MESMO operador-do-caso-tsv ('x-1' na forma-canônica-medida
// add(x,mul(-1,1)) — constructores-planos-dariam-outro-nó; pins asserts o MEDIDO).
Expression x_minus_one() { return X() - number(1); }

void cases_c27_guarded_sonoro() {
  group("cases_c27_guarded_sonoro");
  const GuardedExpression g_nonzero{x_plus_one_guarded(), Assumptions({nonzero(x_minus_one())})};
  // V1_P6a: ponto-caído-DENTRO-do-domínio-vetado (Nonzero) ⇒ AUSÊNCIA explicita (DEC-05).
  const GuardedExpression r_nonzero = substitute(g_nonzero, X(), number(1));
  check(r_nonzero.expression.is_null() && r_nonzero.conditions.empty(),
        "[cases-c27/V1_P6a] Nonzero(x-1)+x→1 ⇒ Guarded{nulo,vazio}: AUSENCIA explicita — "
        "canon_polynomial base correta (header DEC-05 honrado no caminho-Nonzero)");
  // V1_P6c: denominadores novos registrados como Nonzero adicionais.
  const GuardedExpression r_den =
      substitute(g_nonzero, X(), number(1) / symmath::testing::Y());
  bool tem_nonzero_y = false;
  for (const Assumption& a : r_den.conditions.items())
    if (a.kind == symmath::PredicateKind::Nonzero && !a.subject.is_null() &&
        symmath::expr_equal(a.subject, Y()))
      tem_nonzero_y = true;
  check(!r_den.expression.is_null() && tem_nonzero_y,
        "[cases-c27/V1_P6c] x→1/y sobre Guarded registra Nonzero(y) como condição adicional — "
        "cobertor-de-denominadores sonoro (quem entra com dominio sai com dominio)");
  // V1_P6e: guarded-malformado ⇒ ausência honesta.
  const GuardedExpression r_nulo = substitute(GuardedExpression{}, X(), Y());
  check(r_nulo.expression.is_null() && r_nulo.conditions.empty(),
        "[cases-c27/V1_P6e] Guarded{nulo,vazio} + substituição ⇒ permanece AUSENÇA (malformado "
        "entra ausente, sai ausente — sem canal inventado)");
}

// --- V1_P6b canal-GUARDED Positive: S2-MASKING SHC-158 aguarda arbitragem-do-dono ----------
// Padrão-canônico ESPERADO-FALHAR-ATE-LAND (ba34044/kClusterDefinedLandado + prep-mesa2):
// (a) baseline-DURO do comportamento-MEDIDO-hoje (drift-visível); (b) propriedade-pós-arbitragem
// imprime PENDENTE e NUNCA falha enquanto kShc158ColapsoLandado==false. Flips possíveis (decisão
// do dono, mapa §Técnica-1): generalizar condition_collapsed via canon_para TODOS os predicados
// OU estreitar o texto-do-header ("p.ej." ⇒ Nonzero-only). Ambos transformam a publicação-atual.
constexpr bool kShc158ColapsoLandado = false;

void pending_shc158_check(bool condition, const std::string& description) {
  ++symmath::testing::checks();
  if (condition || kShc158ColapsoLandado) {
    check(condition, description);
    return;
  }
  std::cout << "  PENDENTE-SHC-158 (esperado-falhar-ate-land; arbitragem generalizar-vs-estreitar"
               " pendente): "
            << description << "\n";
}

bool predicado_insatisfativel_no_ponto(const GuardedExpression& g) {
  return g.conditions.size() == 1 &&
         g.conditions.items()[0].kind == symmath::PredicateKind::Positive &&
         !g.conditions.items()[0].subject.is_null() &&
         format(g.conditions.items()[0].subject) == "add(1,mul(-1,1))";
}

void cases_c27_guarded_positive_s2() {
  group("cases_c27_guarded_positive");
  const GuardedExpression g_pos{x_plus_one_guarded(), Assumptions({positive(x_minus_one())})};
  const GuardedExpression r_pos = substitute(g_pos, X(), number(1));
  // (a) BASELINE-DURO do MEDIDO-HOJE: publica expr=add(1,1) E condição Positive(add(1,mul(-1,1)))
  // (=Positive(0), hipótese-FALSA no ponto) SEM qualquer sinal — regressão visível se o site mudar.
  check(!r_pos.expression.is_null() && format(r_pos.expression) == "add(1,1)" &&
            r_pos.conditions.size() == 1 &&
            r_pos.conditions.items()[0].kind == symmath::PredicateKind::Positive &&
            !r_pos.conditions.items()[0].subject.is_null() &&
            format(r_pos.conditions.items()[0].subject) == "add(1,mul(-1,1))",
        "[cases-c27/V1_P6b·SHC-158] MEDIDO-HOJE (baseline-drift-visível): Positive(x-1)+x→1 "
        "PUBLICA add(1,1) com hipótese-positiva-FALSA positive(add(1,mul(-1,1))) sem canal — "
        "S2-MASKING aguarda arbitragem (generalizar-colapso OU estreitar-header)");
  // (b) Propriedade COMUM aos vencedores: sob QUALQUER decisão, consumidor gateando por condições
  // nunca recebe domínio-insatisfatível-silencioso: ou AUSÊNCIA (colapso-generalizado) ou condição
  // coerente-com-o-ponto (re-avaliada) — hoje nenhuma das duas vale (gap pinado acima).
  pending_shc158_check(r_pos.expression.is_null() || !predicado_insatisfativel_no_ponto(r_pos),
      "[cases-c27/V1_P6b pós-arbitragem] ponto-caído-dentro-do-domínio-vetado NÃO publica "
      "hipótese contradizendo-o-próprio-ponto: AUSÊNCIA (colapso-generalizado-via-canon) ou "
      "condição-re-consistente; flip = kShc158ColapsoLandado=true no commit-da-arbitragem");
}

// --- V1_P5 bordas-de-part conformes-ao-contrato-index.hpp ----------------------------------
void cases_c27_bordas_part() {
  group("cases_c27_bordas_part");
  const Expression tres = X() + Y() + symmath::symbol("z");   // forma-MEDIDA-no-probe
  check(part(tres, position(9)).is_null(),
        "[cases-c27/V1_P5a] posição-fora-alcance ⇒ ausência estruturada (contrato index.hpp)");
  check(format(part(tres, span(2, 1))) == "list()",
        "[cases-c27/V1_P5b] span com stop<start ⇒ lista-VAZIA estruturada (guard local start<1/"
        "stop>size pega negativos também — face part SONORO onde o POD-literal aborta; ver "
        "omissões do cabeçalho)");
  check(format(part(tres, span(1, 2))) == "list(add(x,y),z)",
        "[cases-c27/V1_P5c] span válido devuelve os nós ENDEREÇADOS compartilhados (leitura pura; "
        "forma-medida-na-mesma-árvore-aninhada-do-probe)");
}

static int symmath_suite_algebra_cases_c27() {
  std::cout << "SymMath — [cases-c27] regressões da fronteira Part/Substitute (tsv ciclo-27)\n";
  cases_c27_ponto_conteudo_sonoro();
  cases_c27_payloads_discriminantes();
  cases_c27_single_pass_sem_declaracao();
  cases_c27_canais_nulos_shc159();
  cases_c27_guarded_sonoro();
  cases_c27_guarded_positive_s2();
  cases_c27_bordas_part();
  return report("[cases-c27] parte/substituto tsv-27 verde (PENDENTES impressos, nunca falham)");
}

}  // namespace

SYM_MATH_REGISTER("algebra_cases_c27", "algebra", symmath_suite_algebra_cases_c27)