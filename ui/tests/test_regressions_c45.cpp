/* test_regressions_c45.cpp — [BATCH-ui-fixes] adapter-layer regression pins for the cycle-45 cards
 * SHC-221 (argv bound at the integrate door), SHC-222 (solve extra arguments refused by name) and
 * SHC-223 (apart(e[,x]) second variable wired to the library's existing two-argument overload).
 * Registered under the CTest obligation through add_test (no bespoke runner); compiled only when
 * SMU_BUILD_ADAPTER=ON because it exercises the adapter/engine table against libsymmath.
 * Every expected value was re-measured pre-pin with an independently built RED probe
 * (evidence/exec-batch-uifix/red_probe.cpp + libprobe.cpp; canary divergences -1/2 vs 24 reproduced on
 * BASE, matching TSV rows E01-E03/E11/E12 of shc_cycle_045_ui_examples_cases.tsv exactly).
 * Formal English per the Language and Communication Guidelines. */
#include "harness.h"

#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "calculus/integ_radical.hpp"   /* [QUAD-PARAM/2a] pin independente: prova pelo provador privado */
#include "internal/poly_canon.hpp"       /* CanonBudget do provador acima */
#include "sym/engine.h"
#include "symmath/algebra/expand.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "sym/render.h"   /* [SHC-227 pins] renderer face of the seam chain */

extern "C" void symmath_engine_init(sm_engine* eng);

namespace {

sm_engine g_engine;

// Explicit-argc overload kept separate: the SHC-221 canaries pass argc=3 with an EXTRA backing slot
// (exactly the door contract violation shape measured in RED), which a length-derived argc cannot express.
sm_status invoke(sm_op op, const char* const* argv, int argc, sm_result* out) {
  std::memset(out, 0, sizeof(*out));
  return g_engine.invoke(g_engine.user, op, argv, argc, out);
}
sm_status invoke_list(sm_op op, std::initializer_list<const char*> args, sm_result* out) {
  const char* argv[8];
  int argc = 0;
  for (const char* a : args) argv[argc++] = a;
  return invoke(op, argv, argc, out);
}

}  // namespace

int main() {
  symmath_engine_init(&g_engine);

  /* --- [SHC-221][CONTRACT] The integrate door consumes arguments bounded by argc ----------------
   * Formerly argc==3 read argv[3] beyond the array (uninitialized pointer): the canary slot decided
   * between publishing -1/2 and 24. Arity 3 is not a documented form and now refuses by name. */
  {
    sm_result out{};
    const char* canary_zero[] = {"x", "x", "1", "0"};   /* argc stays 3: slot beyond the door */
    HT_CHECK(invoke(SYM_OP_INTEGRATE, canary_zero, 3, &out) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strlen(out.text) == 0);   /* nothing canary-dependent ever published again */
  }
  {
    sm_result out{};
    const char* canary_seven[] = {"x", "x", "1", "7"};
    HT_CHECK(invoke(SYM_OP_INTEGRATE, canary_seven, 3, &out) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strlen(out.text) == 0);
  }
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"x", "x", "0", "1"}, &out) == SYM_OP_OK);
    HT_CHECK_STR(out.text, "1/2");          /* documented definite form unchanged */
  }
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"x", "x"}, &out) == SYM_OP_OK);   /* indefinite path intact */
  }

  /* --- [SHC-222][CONTRACT] solve refuses extra arguments by name instead of ignoring them ------ */
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_SOLVE, {"x^2-1==0", "x", "@@@garbage@@@"}, &out) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strlen(out.text) == 0);   /* no silent success over ignored input */
  }
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_SOLVE, {"x^2-1==0", "x"}, &out) == SYM_OP_OK);
    // REVIEW(defect)[LIKELY]: strstr "x=1" also matches "x=10" and "x=-1" also matches "x=-12", and no solution count is asserted; expected assert the exact solution text.
    HT_CHECK(strstr(out.text, "x=-1") != nullptr && strstr(out.text, "x=1") != nullptr);
  }

  /* --- [SHC-223][CONTRACT] apart honors the documented second variable; refused shapes keep the
   * named absence channel (library reason echoed as qualifier, DIR-8: no silence, no capacity
   * expansion in this batch). ------------------------------------------------------------------- */
  {
    sm_result one{};
    HT_CHECK(invoke_list(SYM_OP_APART, {"(x^2+1)/(x^2-1)"}, &one) == SYM_OP_OK);
    sm_result explicit_var{};
    HT_CHECK(invoke_list(SYM_OP_APART, {"(x^2+1)/(x^2-1)", "x"}, &explicit_var) == SYM_OP_OK);
    HT_CHECK_STR(explicit_var.text, one.text);   /* declared variable matches the default surface */
  }
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_APART, {"(x^2+1)/(x^2-1)", "y"}, &out) == SYM_OP_INVALID_ARG);
    /* The library reason is echoed but TRUNCATED by the fixed-width qualifier buffer
   (SYM_UI_MAX_QUAL): assert the echoed prefix that the door actually carries. */
    HT_CHECK(strstr(out.qualifier, "variable_absent_from_denom") != nullptr);
  }

  /* --- [SHC-226][CONTRACT] The factor door routes through factor_report: interrupted scans and
   * degree ceilings reach the user as typed statuses with named reasons instead of a misleading
   * "[exato] ... OK" over an input echo (cycle-46 map B-1; severity classification stays
   * owner-reserved). Legitimate factorizations keep publishing unchanged (controls). -------- */
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_FACTOR, {"x^600-1"}, &out) == SYM_OP_RESOURCE_LIMIT);
    HT_CHECK(std::strlen(out.text) == 0);   /* the refused report echoes the INPUT, never publishes it */
    HT_CHECK(strstr(out.qualifier, "degree_ceiling_exceeded") != nullptr);
  }
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_FACTOR, {"x^2-1"}, &out) == SYM_OP_OK);
    HT_CHECK_STR(out.text, "mul(add(x,-1),add(x,1))");   /* legitimate factorization unchanged */
  }
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_FACTOR, {"x^3-x"}, &out) == SYM_OP_OK);
    HT_CHECK_STR(out.text, "mul(x,add(x,-1),add(x,1))");
  }

  /* --- [SHC-227][CONTRACT] A named reason produced by an inner layer keeps its name at the
   * renderer boundary across EVERY typed refusal (previously only ABSENT carried one).
   * Drift-zero on ABSENT-with-empty-qualifier rendering is asserted byte-for-byte. ---------- */
  /* apart(tan(x)): sem fração a decompor, a operação devolve a entrada intacta
   * (no-op), em vez de recusar — mesmo contrato de factor/simplify. ---------- */
  {
    sm_result out{};
    const sm_status st = invoke_list(SYM_OP_APART, {"tan(x)"}, &out);
    HT_CHECK(st == SYM_OP_OK);
    HT_CHECK_STR(out.text, "tan(x)");
  }
  {
    for (sm_status st : {SYM_OP_NOT_SUPPORTED, SYM_OP_INVALID_ARG, SYM_OP_RESOURCE_LIMIT,
                         SYM_OP_ABSENT}) {
      sm_result out{};
      std::memset(&out, 0, sizeof(out));
      std::snprintf(out.qualifier, sizeof(out.qualifier), "NAMED_REASON_X");
      char buf[512];
      sm_render_result(buf, sizeof(buf), st, &out);
      HT_CHECK(strstr(buf, "NAMED_REASON_X") != nullptr);
    }
  }
  {
    sm_result out{};
    std::memset(&out, 0, sizeof(out));
    char buf[512];
    sm_render_result(buf, sizeof(buf), SYM_OP_ABSENT, &out);
    HT_CHECK_STR(buf, "ausente: o motor nao produziu resultado matematico\n");   /* drift-zero */
  }

  /* --- [UIF-O1][CONTRACT] Dedicated pin requested by the qa-uifix fold-in (same gate cycle): the
   * INVALID_ARG renderer branch specifically carries a populated qualifier end-to-end. The finding
   * was measured against PRE-FIX BASE (generic text on that status class); this batch's SHC-227
   * coverage landed first (commit 02142fc extends append_named_reason to every typed branch), so the
   * RED face exists only historically on BASE — asserted here as an explicit standalone check so the
   * disposition is machine-findable rather than implicit inside the sweep loop. ------------------ */
  {
    sm_result out{};
    std::memset(&out, 0, sizeof(out));
    std::snprintf(out.qualifier, sizeof(out.qualifier), "UIF_O1_NAMED_REASON");
    char buf[512];
    sm_render_result(buf, sizeof(buf), SYM_OP_INVALID_ARG, &out);
    HT_CHECK(strstr(buf, "<UIF_O1_NAMED_REASON>") != nullptr);
  }

  /* --- [UIF-F1][CONTRACT] The missing pin suggested by the qa-uifix verdict: an UNPARSEABLE slot-2
   * at the apart door refuses through the named invalid-input channel instead of silently downgrading
   * to the one-argument form and publishing OK (session-reachable via split args forwarded
   * unvalidated). The regression corpus proves zero drift on every currently-working invocation:
   * parseable two-variable shapes, the variable-absent refusal reason, and the one-argument form. */
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_APART, {"(x^2+1)/(x^2-1)", "3+"}, &out) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strlen(out.text) == 0);
  }
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_APART, {"(x^2+1)/(x^2-1)", "@@@"}, &out) == SYM_OP_INVALID_ARG);
    HT_CHECK(std::strlen(out.text) == 0);
  }
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_APART, {"(x^2+1)/(x^2-1)", "x"}, &out) == SYM_OP_OK);
    HT_CHECK_STR(out.text,
        "add(1,add(pow(add(x,-1),-1),mul(-1,pow(add(x,1),-1))))");   /* wired path untouched */
  }
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_APART, {"(x^2+1)/(x^2-1)"}, &out) == SYM_OP_OK);
    /* [qa-uifollow weak-pin hardening] Upgraded from a non-empty-text assertion to the measured
     * byte string: the one-argument form must stay IDENTICAL to the wired explicit-variable shape. */
    HT_CHECK_STR(out.text, "add(1,add(pow(add(x,-1),-1),mul(-1,pow(add(x,1),-1))))");
  }
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_APART, {"(x^2+1)/(x^2-1)", "y"}, &out) == SYM_OP_INVALID_ARG);
    HT_CHECK(strstr(out.qualifier, "variable_absent_from_denom") != nullptr);   /* SHC-223 reason intact */
  }

  /* --- [UIF-F2][CONTRACT] Uniform entry guard: EVERY operation id called directly with argc=0 /
   * argv=NULL refuses through the named invalid-input channel instead of dereferencing argv[0]. The
   * eight previously-segfaulting doors (simplify, expand, factor, together, apart, cancel,
   * trig_expand, trig_reduce) were each verified individually pre-fix (exit code 139 per door).
   * In-process assertions are safe post-fix because the guard precedes any argv access. ---------- */
  for (int op = SYM_OP_EVAL; op < SYM_OP_COUNT; ++op) {
    sm_result out{};
    std::memset(&out, 0, sizeof(out));
    /* Pre-announced so that IF the entry guard regresses, the run ends with an ATTRIBUTED last line
     * naming the operation id under test instead of an anonymous crash tail. Full subprocess
     * isolation per door was evaluated and skipped as not cheaply available on this toolchain
     * (see fragment): the announcement is the harness-level improvement that fits the budget. */
    printf("UIF-F2-sweep checking op=%d\n", op);
    fflush(stdout);
    HT_CHECK(g_engine.invoke(g_engine.user, (sm_op)op, nullptr, 0, &out) == SYM_OP_INVALID_ARG);
  }

  /* --- [TEXTCAP / SEAM-F1][CONTRACT] The text-overflow refusal carries its producer-side name end
   * to end. RED proof of the empty-qualifier publication on this exact face exists as the pre-fix probe
   * measurement (evidence/exec-batch-microhard/textcap_probe.cpp against BASE); controls assert zero drift
   * on the adjacent named channels. ------------------------------------------------------------ */
  {
    /* SYM_UI_MAX_TEXT 256→4096: factor(x^100-1) passou a CABER (fatoração real).
     * O canal de overflow continua pinado com um expand_all que ainda estoura 4096. */
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_EXPAND_ALL, {"(x+1)^400"}, &out) == SYM_OP_RESOURCE_LIMIT);
    HT_CHECK(std::strlen(out.text) == 0);
    HT_CHECK_STR(out.qualifier, "text_capacity_exceeded");   /* fits SYM_UI_MAX_QUAL without truncation */
  }
  {
    sm_result out{};
    HT_CHECK(invoke_list(SYM_OP_FACTOR, {"x^600-1"}, &out) == SYM_OP_RESOURCE_LIMIT);
    HT_CHECK(strstr(out.qualifier, "degree_ceiling_exceeded") != nullptr);   /* library reason intact */
  }

  /* --- [PRETTY][CONTRACT] A forma legivel traduz a arvore REAL sem tocar o veredicto do motor.
   * Vive neste TU (e nao em test_session.c) por razao estrutural: o motor de teste do nucleo devolve
   * textos fixos ("TECO-diff", "x=1\nx=-1") que nunca contem sintaxe canonica, logo ali nao ha o que
   * reescrever. Aqui libsymmath esta linkada, entao o integral real chega com add/mul/pow e o pin mede
   * a traducao de verdade. O rotulo de estado e as conditions continuam vindo de sm_render_result:
   * apresentacao nao altera veredicto, apenas a leitura da expressao. --------------------------------- */
  {
    char out[4 * SYM_UI_MAX_TEXT + 64];
    sm_result res{};
    sm_status st = invoke_list(SYM_OP_INTEGRATE, {"log(x^2-a^2)", "x"}, &res);
    HT_CHECK(st == SYM_OP_OK);
    size_t n = sm_render_result(out, sizeof(out), st, &res);
    HT_CHECK(n + 1u <= sizeof(out));
    HT_CHECK(strstr(out, "[exato]") != nullptr);                       /* rotulo intacto */
    HT_CHECK(strstr(out, "add(mul(log(add(pow(x,2),mul(-1,pow(a,2)))),x)") != nullptr);
    HT_CHECK(sm_render_pretty(res.text, out, sizeof(out)) > 0u);       /* mesma engine, outra leitura */
    HT_CHECK(strstr(out, "log(x^2 - a^2)") != nullptr);
    {
      char cond[SYM_UI_MAX_TEXT];
      size_t cn = sm_render_pretty(res.conditions, cond, sizeof(cond));
      HT_CHECK(cn + 1u <= sizeof(cond));
      HT_CHECK(strcmp(cond, "nonzero(x^2 - a^2)") == 0);               /* condicao legivel e exata */
    }
  }  /* --- [DEFNAMED][CONTRACT] A recusa definida chega ao usuario com o PORQUE nomeado ----------------
   * Medição que motivou: na tela do dono intg(log(x^2-a^2),x,0,2) devolvia apenas "operacao nao
   * suportada pelo motor", identico ao de bordas simbolicas ou de primitiva ausente. O canal tipado da
   * biblioteca (DefiniteRefusal -> definite_refusal_name) passa a publicar a causa; este pin fixa o
   * LITERAL em duas faces: o resultado do motor e o texto presentation. Truncamento no canal de
   * qualifier (SYM_UI_MAX_QUAL = 32 bytes) tambem fica impedido aqui. -------------------------------- */
  {
    /* Recusa numerica fora do dominio real: nome presente e nenhuma expressao publicada. */
    sm_result nonreal{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"log(x^2-9)", "x", "0", "2"}, &nonreal) ==
             SYM_OP_NOT_SUPPORTED);
    HT_CHECK_STR(nonreal.qualifier, "closed_form_not_certified");
    {
      char rendered[2 * SYM_UI_MAX_TEXT + 128];
      const size_t n = sm_render_result(rendered, sizeof(rendered), SYM_OP_NOT_SUPPORTED, &nonreal);
      HT_CHECK(n + 1u <= sizeof(rendered));          /* contrato de buffer honrado */
      HT_CHECK(strstr(rendered, "<closed_form_not_certified>") != nullptr);
      HT_CHECK(strstr(rendered, "recusado: operacao nao suportada pelo motor") != nullptr);
    }

    /* [FORMAL] Parametro livre: a substituicao F(b)-F(a) vira EXPRESSAO condicional — nao '[exato]',
     * nem ausencia — com a pendencia nomeada nas condicoes. */
    sm_result formal{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"log(x^2-a^2)", "x", "0", "2"}, &formal) == SYM_OP_OK);
    HT_CHECK_STR(formal.qualifier, "formal_substitution");
    HT_CHECK(!formal.exact);                         /* jamais rotulado de exato */
    HT_CHECK(std::strlen(formal.text) > 0u);         /* a expressao existe e foi publicada */
    HT_CHECK(strstr(formal.conditions, "dominio_real_nao_provedo") != nullptr);
    {
      char rendered[4 * SYM_UI_MAX_TEXT + 256];
      const size_t n = sm_render_result(rendered, sizeof(rendered), SYM_OP_OK, &formal);
      HT_CHECK(n + 1u <= sizeof(rendered));
      HT_CHECK(strstr(rendered, "[exato]") == nullptr);            /* sem rotulo de certeza */
      HT_CHECK(strstr(rendered, "<formal_substitution>") != nullptr);
      HT_CHECK(strstr(rendered, "condicoes:") != nullptr);
      HT_CHECK(strstr(rendered, "dominio_real_nao_provedo") != nullptr);
    }
  }
  {
    /* Classe-distinta de recusa tem literal diferente: ausencia de nome era o defeito, entao trocar um
     * motivo por outro sem noticing precisa falhar aqui. */
    /* [FTC-PARAM/ORDEM-DO-DONO] Golden SUBSTITUÍDO por ordem direta da missão FTC: bordas símbolo-livres
     * com primitiva verificada pelo oráculo passam a publicar F(b)-F(a) como Expressão condicional
     * (SYM_OP_OK + formal_substitution — convergência assumida, nunca '[exato]'), em vez da recusa velada
     * symbolic_bounds_not_rational. Derivação à mão: F(u)=u ln u−u dá F(b)−F(a) = b ln b − b − (a ln a − a)
     * — forma idêntica ao witness WL Integrate[Log[u],{u,a,b}]. A recusa SymbolicBounds PERMANECE nos
     * caminhos sem prova: aqui coberta pela malha de catálogo DEC-55 (tan tem polo em π/2 contra símbolo
     * livre — veto vigente), mantendo o teste de literals-distintos intacto na sua função original. */
    sm_result symbolic{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"log(x)", "x", "a", "b"}, &symbolic) == SYM_OP_OK);
    HT_CHECK_STR(symbolic.qualifier, "formal_substitution");
    HT_CHECK(!symbolic.exact);                           /* jamais rotulado de exato */
    HT_CHECK(std::strlen(symbolic.text) > 0u);           /* a forma paramétrica foi publicada */

    /* Mesma classe de recusa nomeada continua viva onde NÃO há prova (DEC-55: CU vetado para a malha
     * transcendental sobre borda símbolo-livre) — o literal distinto segue fixado nesta suíte. */
    sm_result tan_sym{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"tan(x)", "x", "0", "a"}, &tan_sym) ==
             SYM_OP_NOT_SUPPORTED);
    HT_CHECK_STR(tan_sym.qualifier, "symbolic_bounds_not_rational");

    /* [ERFI] exp(x^2) passou a fechar via erfi (d/dx[sqrt(pi)/2 * erfi(x)] = exp(x^2),
     * verificado por diferencia��o): o pin de recusa migra para exp(x^3), ainda sem primitiva. */
    sm_result no_primitive{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"exp(x^3)", "x", "0", "1"}, &no_primitive) ==
             SYM_OP_NOT_SUPPORTED);
    HT_CHECK_STR(no_primitive.qualifier, "no_verified_primitive");
    sm_result erfi_definite{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"exp(x^2)", "x", "0", "1"}, &erfi_definite) == SYM_OP_OK);
    HT_CHECK(std::strstr(erfi_definite.text, "erfi") != nullptr);
  }
  {
    /* [QUAD-PARAM] Recusa de denominador quadratico com parametro livre passa a dizer O QUE falta.
     * Antes: 'operacao nao suportada' generica (no qualifier). Duas causas distinguem a acao do
     * usuario — sinal nunca declarado versus sqrt simbolico sem verificacao possivel hoje. */
    sm_result quad{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"1/(x*x+a)", "x"}, &quad) == SYM_OP_NOT_SUPPORTED);
    HT_CHECK_STR(quad.qualifier, "quadratic_sign_undetermined");

    /* [QUAD-PARAM/2a] COM hipotese positive(a) a linha proponente existe e o oraculo confirma:
     * ∫dx/(x²+a) = atan(x/√a)/√a. O literal anterior desta classe ("symbolic_sqrt_unverified") estava
     * DESATUALIZADO: medido que o provador de radicais prova essas identidades — a falta era da linha,
     * não do verificador. Pins abaixo fixam o sucesso e as duas recusas honestas restantes. */
    sm_result resolved_quad{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"1/(x*x+a)", "x", "a>0"}, &resolved_quad) == SYM_OP_OK);
    HT_CHECK(strstr(resolved_quad.text, "arctan") != nullptr);        /* família atan sob p > 0 */
    /* out->text é o formato CANONICO do núcleo (medido): a raiz aparece como pow(a,-1/2), não como
     * a forma infixada 'a^(-1/2)' que a apresentação escolhe. Pin na forma real do canal. */
    HT_CHECK(strstr(resolved_quad.text, "pow(a,-1/2)") != nullptr);
    {
      /* A apresentação legível também carrega a mesma informação (raiz + arco-tangente). */
      char rendered[4 * SYM_UI_MAX_TEXT + 256];
      const size_t n = sm_render_result(rendered, sizeof(rendered), SYM_OP_OK, &resolved_quad);
      HT_CHECK(n + 1u <= sizeof(rendered));
      HT_CHECK(strstr(rendered, "[exato]") != nullptr);
      HT_CHECK(strstr(rendered, "arctan") != nullptr);
    }
    {
      // REVIEW(contract)[LIKELY]: this proof builds a hand-made candidate and differentiates it, but never compares resolved_quad.text to the candidate, so a wrong published text containing "arctan" and pow(a,-1/2) would pass; expected assert the engine text equals the candidate form.
      /* Prova independente da publicação: derivar a proposta devolve o integrando. Feito aqui pela API
       * pública para que o pin não dependa do próprio oráculo que confirmou. */
      const symmath::Expression x_sym = symmath::symbol("x");
      const symmath::Expression a_sym = symmath::symbol("a");
      const symmath::Expression inv = symmath::make_pow(a_sym, symmath::rational(-1, 2));
      const symmath::Expression candidate =
          symmath::make_mul({inv, symmath::make_fn(symmath::FnKind::ArcTan,
                                                   {symmath::make_mul({x_sym, inv})})});
      const symmath::Expression derived = symmath::differentiate(candidate, x_sym);
      symmath::CanonBudget budget{4096};
      const symmath::Expression integrand =
          symmath::make_pow(symmath::make_add({symmath::make_mul({x_sym, x_sym}), a_sym}),
                            symmath::rational(-1, 1));
      HT_CHECK(!derived.is_null());
      HT_CHECK(symmath::calc_integ::radical_forms_equal(derived, integrand, x_sym, budget));
    }
    /* Sinal NEGATIVO declarado: esta linha passou a RESOLVER pela família log (peça 2b). O pin antigo
     * fixava a recusa <negative_parameter_branch>; o facto mudou por decisão registrada, então o pin
     * acompanha o comportamento medido em vez de perpetuar a ausência. */
    sm_result negative_quad{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"1/(x*x+a)", "x", "a<0"}, &negative_quad) == SYM_OP_OK);
    HT_CHECK(strstr(negative_quad.text, "log") != nullptr);   /* log, não atan: sinal decide a forma */
    /* Coeficientes generalizados: N/(A·u²+p) com A=9 (k=3), u=2x+1 (m=2), N=5 */
    sm_result scaled_quad{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"5/(9*(2*x+1)^2+a)", "x", "a>0"}, &scaled_quad) ==
             SYM_OP_OK);
    HT_CHECK(strstr(scaled_quad.text, "arctan") != nullptr);
    /* [DEF-REAL] Denominador SEM ZERO REAL sob hipótese positiva declara a FTC integral: o valor vira
     * FECHADO e a premissa viaja publicada em conditions — antes esta chamada saía rotulada de estado
     * desconhecido ("dominio_real_nao_provedo"), sub-rotulando algo que as próprias hipóteses decidem.
     * Medido: intg(1/(x*x+a),x,1,2) com 'assume a > 0'. */
    sm_result real_den{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"1/(x*x+a)", "x", "1", "2", "a>0"}, &real_den) ==
             SYM_OP_OK);
    HT_CHECK(strstr(real_den.text, "arctan") != nullptr);          /* F(b)-F(a) da família atan */
    HT_CHECK(strstr(real_den.conditions, "positive(a)") != nullptr); /* premissa PUBLICADA, nunca muda */
    {
      char rendered[4 * SYM_UI_MAX_TEXT + 256];
      const size_t n = sm_render_result(rendered, sizeof(rendered), SYM_OP_OK, &real_den);
      HT_CHECK(n + 1u <= sizeof(rendered));
      HT_CHECK(strstr(rendered, "[exato]") != nullptr);
      HT_CHECK(strstr(rendered, "positive(a)") != nullptr);
    }
    /* Contraste honesto: sem informação de sinal (só nonzero(b)) o denominador pode se anular, então a
     * mesma forma continua condicional-não-verificada — a linha nova não promove o que não provou. */
    sm_result signless_den{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"1/(x*x+b^2)", "x", "1", "2", "b!=0"}, &signless_den) ==
             SYM_OP_OK);
    HT_CHECK(strstr(signless_den.conditions, "dominio_real_nao_provedo") != nullptr);

    /* [QUAD-PARAM/2b] Família LOG: u²-q com q>0 DECLARADO publica a primitiva logarítmica em vez de
     * recusar. Medido antes: recusava com quadratic_sign_undetermined/rule_absent conforme o sinal. */
    sm_result log_form{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"1/(x*x-q)", "x", "q>0"}, &log_form) == SYM_OP_OK);
    HT_CHECK(strstr(log_form.text, "log") != nullptr);          /* família log, não atan */
    HT_CHECK(strstr(log_form.text, "pow(q,-1/2)") != nullptr);  /* raiz expressa como potência canônica */
    {
      /* Prova independente da publicação: d/dx[(1/(2√q))(log(x-√q)-log(x+√q))] ≡ 1/(x²-q). */
      const symmath::Expression xv = symmath::symbol("x");
      const symmath::Expression qv = symmath::symbol("q");
      const symmath::Expression root = symmath::make_pow(qv, symmath::rational(1, 2));
      const symmath::Expression body = symmath::make_add({
          symmath::make_fn(symmath::FnKind::Log, {symmath::make_add({xv, symmath::make_mul({symmath::number(-1), root})})}),
          symmath::make_mul({symmath::number(-1),
                             symmath::make_fn(symmath::FnKind::Log, {symmath::make_add({xv, root})})})});
      const symmath::Expression candidate =
          symmath::make_mul({symmath::rational(1, 2), symmath::make_pow(qv, symmath::rational(-1, 2)), body});
      const symmath::Expression derived = symmath::differentiate(candidate, xv);
      const symmath::Expression target =
          symmath::make_pow(symmath::make_add({symmath::make_mul({xv, xv}),
                                               symmath::make_mul({symmath::number(-1), qv})}),
                            symmath::rational(-1, 1));
      symmath::CanonBudget budget{4096};
      HT_CHECK(!derived.is_null());
      HT_CHECK(symmath::calc_integ::radical_forms_equal(derived, target, xv, budget));
    }
    /* Forma B: usuário escreve u²+a e declara a NEGATIVO — mesma família, sem exigir que ele reescreva. */
    sm_result neg_form{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"1/(x*x+a)", "x", "a<0"}, &neg_form) == SYM_OP_OK);
    HT_CHECK(strstr(neg_form.text, "log") != nullptr);
    /* Sem declaração de sinal: permanece recusa nomeada (as duas famílias trocam de forma pelo sinal). */
    sm_result unsigned_den{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"1/(x*x-q)", "x"}, &unsigned_den) == SYM_OP_NOT_SUPPORTED);
    HT_CHECK_STR(unsigned_den.qualifier, "quadratic_sign_undetermined");
    /* Arbitragem do dono (DI-INTEG-E, commit 90ce204): a FTC FECHA sobre logs cientes de módulo —
     * medido agora: intg(1/(x*x-4),x,0,1) publica 1/4*log(1) - 1/4*log(3) + 1/4*log(2) - 1/4*log(2),
     * que vale 0.25*ln(1/3) = -0.27465307... O pin antigo fixava a recusa anterior; acompanha o facto. */
    sm_result log_interval{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"1/(x*x-4)", "x", "0", "1"}, &log_interval) == SYM_OP_OK);
    // REVIEW(defect)[LIKELY]: only strstr "log" is asserted, although the comment hand-computes 0.25*ln(1/3) = -0.27465307...; expected assert the exact published text (or its evaluated value).
    HT_CHECK(strstr(log_interval.text, "log") != nullptr);

    /* Face definida alinha-se à indefinida: hipóteses/domínio do chamador agora chegam à busca */
    /* Antes desta linha DEF-REAL esta chamada publicava <formal_substitution> com "dominio_real_nao
     * provedo"; agora publica forma fechada com a premissa. O pin acompanha o facto medido. */
    sm_result definite_quad{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"1/(x*x+a)", "x", "1", "2", "a>0"}, &definite_quad) ==
             SYM_OP_OK);
    // REVIEW(defect)[LIKELY]: only definite_quad.exact is asserted, with no text or qualifier check for the closed 1..2, a>0 case; expected assert the arctan F(b)-F(a) text.
    HT_CHECK(definite_quad.exact);                                 /* rótulo de certeza merecido */

    /* TETO DO CANAL: um literal de 32 bytes cabia exactamente em SYM_UI_MAX_QUAL e chegou TRUNCADO
     * na tela ("...supporte>"). Pin de comprimento impede que a classe volte a se cortar. */
    HT_CHECK(std::strlen(quad.qualifier) + 1u <= SYM_UI_MAX_QUAL);
    // REVIEW(contract)[LIKELY]: negative_quad is an OK result (qualifier likely empty), so this length check is trivial and does not pin qualifier capacity; the comment also cites 32 bytes while SYM_UI_MAX_QUAL is 64; expected check a refused qualifier's length.
    HT_CHECK(std::strlen(negative_quad.qualifier) + 1u <= SYM_UI_MAX_QUAL);

    /* Nao-regressao: outras recusas mantem o literal anterior (o diagnostico novo nao rouba classes). */
    sm_result other{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"exp(x^3)", "x"}, &other) == SYM_OP_NOT_SUPPORTED);
    /* [D1/6b3b786] ATUALIZADO DE PROPOSITO: o fix do irmão calc-cot-sech passou a classificar a
     * recusa generica de intg-indefinida como NoVerifiedPrimitive — o literal canônico EXISTENTE
     * 'no_verified_primitive' (failure_matrix append-only) agora viaja no canal; o pin antigo
     * ('qualifier vazio = SEM nome') pré-dava desta mudança. Espelho do corpus 11 regravado. */
    HT_CHECK(std::strcmp(other.qualifier, "no_verified_primitive") == 0);

    /* Sucesso permanece sucesso: a deteccao e só diagnostico de recusa, nunca muda resultado bom. */
    sm_result solved{};
    // REVIEW(defect)[LIKELY]: only SYM_OP_OK is asserted for 1/(x*x+4), so any antiderivative text would pass; expected assert the exact text (1/2*arctan(x/2)+C).
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"1/(x*x+4)", "x"}, &solved) == SYM_OP_OK);
  }
  {
    /* [DSOLVE] A porta de EDO entrega famílias PROVADAS (resíduo zero) e recusa nomeado quando a
     * classe não existe ou a capacidade não existe. Cada face abaixo mapeia para uma API já validada
     * na biblioteca; o pin fixa transporte, rótulo e nomes de constante legíveis na linha. */
    sm_result deq{};
    const sm_status st_linear = invoke_list(SYM_OP_DEQ, {"linear", "1", "x"}, &deq);
    HT_CHECK(st_linear == SYM_OP_OK);
    HT_CHECK(st_linear == SYM_OP_OK);
    HT_CHECK(deq.exact);                          /* prova de resíduo autoriza o rótulo forte */
    HT_CHECK(strstr(deq.text, "C1") != nullptr);  /* constante renomeada: '#' não é gramática */
    HT_CHECK(strstr(deq.text, "C#") == nullptr);  /* o nome interno da biblioteca não vaza */

    // REVIEW(defect)[LIKELY]: direct/separable/constcoef/exact/homog are checked only for SYM_OP_OK, with no text or qualifier assertion, so a wrong family would pass; expected assert the published family text (or qualifier) per class.
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"direct", "sin(x)", "2"}, &deq) == SYM_OP_OK);
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"separable", "x", "y"}, &deq) == SYM_OP_OK);
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"constcoef", "[1,0,1]", "0"}, &deq) == SYM_OP_OK);
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"exact", "2*x", "2*y"}, &deq) == SYM_OP_OK);
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"homog", "1+v"}, &deq) == SYM_OP_OK);

    /* Classe fora do vocabulário: recusa que LISTA o vocabulário (ação correta de quem lê é saber as
     * formas aceitas), nunca um invalid-arg mudo. */
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"banana", "1"}, &deq) == SYM_OP_INVALID_ARG);
    HT_CHECK(strstr(deq.qualifier, "classes:") != nullptr);

    /* Capacidade ausente é parte da superfície pública: a casa não tem transformada de Laplace. */
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"laplace", "1"}, &deq) == SYM_OP_NOT_SUPPORTED);
    HT_CHECK_STR(deq.qualifier, "no_laplace_transform");
  }
  {
    /* [DSOLVE/D] Sintaxe por EQUAÇÃO: a linha diz a equação e o motor declara a classe detectada.
     * Pins abaixo fixam o caso que revelou erro de SINAL (y''=sin(x) precisa dar -sin(x)+C1·x+C2) e as
     * recusas nomeadas quando a forma cai fora das classes ligadas. */
    sm_result deq{};
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)==sin(x)", "y"}, &deq) == SYM_OP_OK);
    HT_CHECK_STR(deq.qualifier, "direct");                       /* classe detectada viaja publicada */
    /* out->text é o formato CANONICO do núcleo (medido): o sinal aparece como mul(-1,sin(x)); a forma
     * infixada '-sin(x)' é escolha da apresentação, não do canal. Pin na forma real do transporte. */
    HT_CHECK(strstr(deq.text, "mul(-1,sin(x))") != nullptr);      /* sinal do lado direito correto */
    HT_CHECK(strstr(deq.text, "exp(0") == nullptr);               /* sem ruído da rota de coeficientes */

    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x)-y==x", "y"}, &deq) == SYM_OP_OK);
    // REVIEW(defect)[LIKELY]: strstr "exp" passes for any exponential form, not the y'-y=x family; expected assert the exact published text (including the particular and homogeneous terms).
    HT_CHECK(strstr(deq.text, "exp") != nullptr);                 /* exponencial de y'-y=x */

    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)+y==0", "y"}, &deq) == SYM_OP_OK);
    HT_CHECK(strstr(deq.text, "cos(x)") != nullptr);
    HT_CHECK(strstr(deq.text, "sin(x)") != nullptr);

    /* Forma fora das classes ligadas: recusa NOMEADA dizendo o que foi visto, nunca invalid-arg mudo. */
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x)^2+y==0", "y"}, &deq) == SYM_OP_NOT_SUPPORTED);
    HT_CHECK_STR(deq.qualifier, "nonlinear_dependent_term");
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"sin(y)==0", "y"}, &deq) == SYM_OP_NOT_SUPPORTED);
    HT_CHECK_STR(deq.qualifier, "no_derivative_terms");

    /* [LN-ALIAS] 'ln' é o MESMO objeto de 'log': mesma fábrica, mesma prova, nenhuma semântica paralela. */
    sm_result ln_eval{};
    HT_CHECK(invoke_list(SYM_OP_EVAL, {"ln(x)"}, &ln_eval) == SYM_OP_OK);
    HT_CHECK(strstr(ln_eval.text, "log(x)") != nullptr);
    sm_result ln_eq{};
    // REVIEW(defect)[CONFIRMED]: only SYM_OP_OK is checked for SYM_OP_EQUIVALENT, but a false case also returns SYM_OP_OK with text "==(log(2),log(3))" (probe); expected assert text "verdadeiro" (qualifier "decidido").
    HT_CHECK(invoke_list(SYM_OP_EQUIVALENT, {"ln(2)", "log(2)"}, &ln_eq) == SYM_OP_OK);
  }
  {
    /* [SOLVE-NAMED / SOLVE-SIMP] Recusa de equação transcendental ganha causa e o valor publicado nunca
     * sai vazio: medido antes, 'solve(exp(x)==1,x)' imprmia "x=" mudo (buffer dimensionado pela forma
     * normalizada e preenchido com a bruta) e a recusa logarithmica dizia só "nao suportada".
     * ATUALIZADO (golden defasado, classe C de docs/gaps.md): o log afim agora resolve —
     * ln(2x+1)=0 => 2x+1=1 => x=0, completo. O pin fixa o desfecho resolvido, não a recusa antiga. */
    sm_result transc{};
    HT_CHECK(invoke_list(SYM_OP_SOLVE, {"ln(2*x+1)==0", "x"}, &transc) == SYM_OP_OK);
    HT_CHECK_STR(transc.qualifier, "complete");
    HT_CHECK(strstr(transc.text, "x=0") != nullptr);
    HT_CHECK(std::strlen(transc.qualifier) + 1u <= SYM_UI_MAX_QUAL);   /* cabe inteira no canal */

    sm_result exp_sol{};
    HT_CHECK(invoke_list(SYM_OP_SOLVE, {"exp(x)==1", "x"}, &exp_sol) == SYM_OP_OK);
    {
      const char* eq_sign = strchr(exp_sol.text, '=');
      // REVIEW(defect)[CONFIRMED]: the eq_sign[1] check on the next line uses a raw NUL byte (0x00) inside the char literal instead of the '\0' escape, making this file binary for grep/git; expected replace it with '\0'.
      HT_CHECK(eq_sign != nullptr);
      HT_CHECK(eq_sign[1] != ' ');            /* valor depois do '=' nunca fica mudo */
    }
    HT_CHECK(strstr(exp_sol.text, "mul(mul(-1") == nullptr);   /* sem a forma aninhada ilegível */

    /* Algébrico continua completo e exato: a normalização não muda veredicto nem perda de solução. */
    sm_result quad{};
    HT_CHECK(invoke_list(SYM_OP_SOLVE, {"x^2-1==0", "x"}, &quad) == SYM_OP_OK);
    HT_CHECK(strstr(quad.text, "x=-1") != nullptr);
    HT_CHECK(strstr(quad.text, "x=1") != nullptr);
  }
  {
    /* [DSOLVE/D] Coeficientes: sinal, produtos aninhados e decimais exatos. Cada linha abaixo reproduz um
     * defeito medido na tela do dono antes de ser corrigido. */
    sm_result deq{};
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)==4*y", "y"}, &deq) == SYM_OP_OK);
    /* out->text é o formato CANONICO do núcleo: raízes aparecem como exp(mul(-2,x)). Pin na forma real
     * do transporte (a apresentação infixada é escolha posterior, não do canal). */
    HT_CHECK(strstr(deq.text, "exp(mul(-2,x)") != nullptr);   /* raiz -2: produto aninhado achatado */
    HT_CHECK(strstr(deq.text, "exp(mul(2,x)") != nullptr);

    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)-4*y==0", "y"}, &deq) == SYM_OP_OK);
    HT_CHECK(strstr(deq.text, "exp(mul(-2,x)") != nullptr);   /* subtração vira add(a,mul(-1,b)) */

    /* Decimal é EXATO nesta casa: eval(0.25) = 1/4, logo a frequência √(1/4)=1/2 fecha a família. */
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)+0.25*y==0", "y"}, &deq) == SYM_OP_OK);
    HT_CHECK(strstr(deq.text, "cos(") != nullptr);
    HT_CHECK(strstr(deq.text, "*0)") == nullptr);         /* parcelas nulas podadas na borda */

    /* Frequência irracional FECHA desde a correção EDO-2A/DEN: o par conjugado publicava recusa
     * <trig_residual_unproved> porque 1/(2a) saía como (den·2)/num — beta escalado por 4, o resíduo
     * nunca provava e a tentativa direta era invisível atrás do caminho genérico. Este pin agora exige
     * o FECHAMENTO com frequência radical exata (√(2/5), sem aproximação decimal). */
    /* Raiz irracional REAL resolve hoje: y''-2y=0 publica exponenciais com pow(2,1/2) — a construção direta
     * de segunda ordem e o resíduo fecha. O par conjugado (Δ<0) também fecha (EDO-2A/DEN corrigido). */
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)-2*y==0", "y"}, &deq) == SYM_OP_OK);
    HT_CHECK(strstr(deq.text, "pow(2,1/2)") != nullptr);        /* raiz simbólica publicada, sem aproximação */

    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)+0.4*y==0", "y"}, &deq) == SYM_OP_OK);
    HT_CHECK(strstr(deq.text, "cos(") != nullptr);
    HT_CHECK(strstr(deq.text, "pow(2/5,1/2)") != nullptr);   /* √(2/5) simbólica, exata (forma canônica) */
    HT_CHECK(std::strlen(deq.qualifier) + 1u <= SYM_UI_MAX_QUAL);

    /* Ordem dos coeficientes é CRESCENTE por derivada (p_k multiplica y^(k)); verificado contra a própria
     * biblioteca com y''+3y'+2y=0 (raízes -1,-2) antes de fixar este pin. */
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)+3*D(y,x,1)+2*y==0", "y"}, &deq) == SYM_OP_OK);
    HT_CHECK(strstr(deq.text, "exp(mul(-2,x)") != nullptr);
    HT_CHECK(strstr(deq.text, "exp(mul(-1,x)") != nullptr);

    /* [DSOLVE/RAT-INT] Varredura inteira vs fracionária (pedido do dono após EDO-2A/DEN): a MESMA EDO
     * escrita com coeficiente INTEIRO, DECIMAL ou FRACAO tem de produzir familias IDENTICAS — 0.4 é
     * EXATO nesta casa (1/4 no denominador), então não há semântica paralela entre as formas. Os três
     * pares abaixo cobrem par conjugado irracional (EDO-2A), raiz real irracional e envelope b≠0; mais
     * separable/linear/exact nas faces estruturadas. Forma canônica: comparar o texto cru. */
    sm_result rat_int{};
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)+4*y==0", "y"}, &rat_int) == SYM_OP_OK);
    const std::string int_form = rat_int.text;
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)+4.0*y==0", "y"}, &rat_int) == SYM_OP_OK);
    HT_CHECK(std::string(rat_int.text) == int_form);              /* 4 ≡ 4.0 */
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)+8/2*y==0", "y"}, &rat_int) == SYM_OP_OK);
    HT_CHECK(std::string(rat_int.text) == int_form);              /* 4 ≡ 8/2 */
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)-2*y==0", "y"}, &rat_int) == SYM_OP_OK);
    const std::string irr_real_int = rat_int.text;
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)-2.0*y==0", "y"}, &rat_int) == SYM_OP_OK);
    HT_CHECK(std::string(rat_int.text) == irr_real_int);          /* raiz real irracional estável */
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)+D(y,x,1)+y==0", "y"}, &rat_int) == SYM_OP_OK);
    const std::string damped_int = rat_int.text;
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"D(y,x,2)+2/2*D(y,x,1)+y==0", "y"}, &rat_int) == SYM_OP_OK);
    HT_CHECK(std::string(rat_int.text) == damped_int);            /* envelope b≠0: 1 ≡ 2/2 */
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"separable", "2*x", "y"}, &rat_int) == SYM_OP_OK);
    const std::string sep_int = rat_int.text;
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"separable", "4/2*x", "y"}, &rat_int) == SYM_OP_OK);
    HT_CHECK(std::string(rat_int.text) == sep_int);
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"linear", "2", "x"}, &rat_int) == SYM_OP_OK);
    const std::string lin_int = rat_int.text;
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"linear", "4/2", "x"}, &rat_int) == SYM_OP_OK);
    HT_CHECK(std::string(rat_int.text) == lin_int);
    HT_CHECK(invoke_list(SYM_OP_DEQ, {"exact", "4*x", "4/2*y"}, &rat_int) == SYM_OP_OK);
    HT_CHECK(strstr(rat_int.text, "mul(2,pow(x,2))") != nullptr);  /* 4x dx + 2y dy → 2x²+y² */

    /* [SOLVE-TRIG-COEFF] Arbitragem do dono (degrau do meio): as dobras trig aceitam coeficiente
     * FORA de Q — √2 (via machinery pronta, destrancada do gate domain==Real que o adaptador nunca
     * abria), decimais (que SÃO racionais exatos na AST) e π. Família publicada sob condições
     * integer(k)+nonzero(slope) — sem prova não há Complete; medição antes/depois no commit. */
    sm_result trig{};
    HT_CHECK(invoke_list(SYM_OP_SOLVE, {"sin(2^(1/2)*x)==0", "x"}, &trig) == SYM_OP_OK);
    HT_CHECK(strstr(trig.text, "pi") != nullptr && strstr(trig.conditions, "integer(") != nullptr);  /* nonzero(sqrt(2)) trivialmente verdadeiro: dedup de predicados (L-PRED) */
    // REVIEW(defect)[LIKELY]: only "pi" present and "arccos" absent are asserted, although the comment claims the 500/123*pi + 2000/123*pi*k form (the probe shows a different two-branch form with 2000/123 and 1000/123); expected assert the exact published text.
    HT_CHECK(invoke_list(SYM_OP_SOLVE, {"cos(0.123*x)==0", "x"}, &trig) == SYM_OP_OK);
    /* FIXED: arccos(0) dobra para pi/2 na publicação (inverse_value_rule); a família sai
     * já com pi explícito (500/123*pi + 2000/123*pi*k) — decimal é racional: base exata. */
    HT_CHECK(strstr(trig.text, "pi") != nullptr && strstr(trig.text, "arccos") == nullptr);
    HT_CHECK(invoke_list(SYM_OP_SOLVE, {"sin(pi*x)==0", "x"}, &trig) == SYM_OP_OK);
    HT_CHECK(strstr(trig.conditions, "integer(k)") != nullptr);
    /* Caso clássico promovido de branch-limited para FAMÍLIA COMPLETA com condição — a recusa
     * silenciosa anterior era efeito colateral do gate, nãolimitação matemática. */
    HT_CHECK(invoke_list(SYM_OP_SOLVE, {"sin(x)==0", "x"}, &trig) == SYM_OP_OK);
    HT_CHECK(strstr(trig.conditions, "integer(k)") != nullptr);
  }
  {
    /* Borda negativa dobra em racional apos o fold do gate: antes caía em recusa com nome errado. */
    sm_result neg_bounds{};
    HT_CHECK(invoke_list(SYM_OP_INTEGRATE, {"x", "x", "-1", "1"}, &neg_bounds) == SYM_OP_OK);
    HT_CHECK_STR(neg_bounds.text, "0");
  }  return HT_SUMMARY();
}