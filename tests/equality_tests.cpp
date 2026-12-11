// Equality engine tests — driver.
//
// Holds the section table: one row per tier / policy concern in
// tests/equality_<topic>_tests.cpp. The shared harness lives in
// framework.hpp + equality_framework.hpp; test_sections.hpp adds the
// registry/selection layer that ctest drives (`--list`, id filter).
#include "test_sections.hpp"

namespace eq_tests {
auto run_structural() -> void;
auto run_canonical() -> void;
auto run_polynomial() -> void;
auto run_tier_boundary() -> void;
auto run_domain() -> void;
auto run_domain_contract() -> void;
auto run_rational() -> void;
auto run_policy_rp() -> void;
auto run_context_consistency() -> void;
auto run_other_numeric() -> void;
auto run_equals_wrapper() -> void;
auto run_budget() -> void;
auto run_explain() -> void;
auto run_trace() -> void;
auto run_certificate() -> void;
auto run_robustness() -> void;
auto run_adversarial_ps() -> void;
auto run_adversarial_ct() -> void;
auto run_adversarial_cw() -> void;
auto run_adversarial_cp() -> void;
auto run_adversarial_bg() -> void;
auto run_adversarial_ns() -> void;
auto run_adversarial_mt() -> void;
auto run_adversarial_rm() -> void;
}  // namespace eq_tests

// ── The section table ────────────────────────────────────────────────────────
// One row per concern, in run order; see tests/test_sections.hpp for why this is
// also the list ctest registers (CMake parses these SEC(...) lines).
#define SEC(symbol, tier)     { ::test::section_id(#symbol), &eq_tests::symbol, ::test::tier_##tier },

static const ::test::Section kSections[] = {
    SEC(run_structural, quick)
    SEC(run_canonical, quick)
    SEC(run_polynomial, quick)
    SEC(run_tier_boundary, quick)
    SEC(run_domain, quick)
    SEC(run_domain_contract, quick)
    SEC(run_rational, quick)
    SEC(run_policy_rp, quick)
    SEC(run_context_consistency, quick)
    SEC(run_other_numeric, quick)
    SEC(run_equals_wrapper, quick)
    SEC(run_budget, quick)
    SEC(run_explain, quick)
    SEC(run_trace, quick)
    SEC(run_certificate, quick)
    SEC(run_robustness, quick)
    SEC(run_adversarial_ps, quick)
    SEC(run_adversarial_ct, quick)
    SEC(run_adversarial_cw, quick)
    SEC(run_adversarial_cp, quick)
    SEC(run_adversarial_bg, quick)
    SEC(run_adversarial_ns, quick)
    SEC(run_adversarial_mt, quick)
    SEC(run_adversarial_rm, quick)
};

#undef SEC

int main(int argc, char** argv) {
    // The phase banner names what the binary covers; it belongs with the run, not
    // with a single selected section, so it is passed in rather than printed here.
    return ::test::run_suite("equality suite", kSections, argc, argv,
                             "Equality engine — Phase 1+2+3+4+5+6A+6B+6C+6D+6E "
                             "+ adversarial suite");
}
