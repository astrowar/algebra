/* test_regressions_c45.cpp — [BATCH-ui-fixes] adapter-layer regression pins for the cycle-45 cards
 * SHC-221 (argv bound at the integrate door), SHC-222 (solve extra arguments refused by name) and
 * SHC-223 (apart(e[,x]) second variable wired to the library's existing two-argument overload).
 * Registered under the CTest obligation through add_test (no bespoke runner); compiled only when
 * SMU_BUILD_ADAPTER=ON because it exercises the adapter/engine table against libsymmath.
 * Every expected value was re-measured pre-pin with an independently built RED probe
 * (tmp/exec-batch-uifix/red_probe.cpp + libprobe.cpp; canary divergences -1/2 vs 24 reproduced on
 * BASE, matching TSV rows E01-E03/E11/E12 of shc_cycle_045_ui_examples_cases.tsv exactly).
 * Formal English per the Language and Communication Guidelines. */
#include "harness.h"

#include <cstring>
#include <initializer_list>

#include "sym/engine.h"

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

  return HT_SUMMARY();
}