// output_serialization_c36_test.cpp — [cases-c36] permanent regression pins converted from the
// cycle-36 audit of the output/serialization layer (format()/operator<</to_string/to_decimal x all
// node types; cross-type round-trip honesty). Source: tmp/briefs/reports/shc_cycle_036_cases.tsv
// (96 measured cases) and shc_cycle_036_serialization_layer_map.md. Series pattern absorbed from
// f1d5eec / 2d767b0 / f13e8eb / ee65a50 (additive new TU, no existing suite modified).
//
// Every pin below was RE-MEASURED pre-conversion against the pristine HEAD library
// (git archive HEAD | tar -x -C tmp/exec-cases-c36/pristine; probe probe_c36_conv.cpp,
// output out_c36_conv.txt). Pins assert the MEASURED behaviour, labelled per Directive 2:
//   CONTRACT        — a contract promise of the library (exact emission, magnitude honesty after
//                     the SHC-186 scale guard fixed in 47ae900, channel parity, named refusals).
//   CHARACTERIZATION — currently measured behaviour with no contractual promise; each carries a
//                     TRIPWIRE comment stating what a flip would mean.
//
// Exclusions (full list with reasons in tmp/orch-integration/frag-cases-c36.md): cases whose raw
// identifier emission is owned by OPEN bug B-10 (SHC-187; owner arbitration mesa D17 / DEC-56 open)
// are NOT pinned here, because encoding that surface as correct is forbidden while the fix direction
// is undecided; duplicate-of-existing-suite cases are skipped with file:line matches recorded.
#include "harness.hpp"

#include <sstream>
#include <string>
#include <vector>

#include "symmath/algebra/structural.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/integer.hpp"
#include "symmath/core/numeric_value.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

// Asserts format(e) equals an expected byte-exact string.
void check_dump_exact(const Expression& e, const char* expected, const std::string& description) {
  check(!e.is_null() && format(e) == expected, description);
}

Expression build_depth(int wraps) {
  Expression deep = number(1);
  for (int i = 0; i < wraps; ++i) deep = make_add({deep, number(1)});
  return deep;
}

// CASES R01-R09 (CONTRACT): exact Integer/Rational emission never truncates; arbitrary-precision
// digits publish verbatim (audit class item 5: no truncation in this class ever).
void test_rational_integer_exact_emission() {
  group("c36_rational_integer_exact_emission");
  check_dump_exact(number(0), "0", "R01: zero emits as canonical '0'");
  check_dump_exact(number(-7), "-7", "R02: negative integer emits sign plus magnitude");
  check_dump_exact(rational(3, 2), "3/2", "R03: rational literal preserves numerator/denominator");
  check_dump_exact(rational(-7, 3), "-7/3", "R04: negative rational keeps sign on the fraction");
  check_dump_exact(rational(1, -4), "-1/4",
                   "R05: constructor normalizes the sign into the numerator (-1/4 not 1/-4)");
  check_dump_exact(number(2147483647LL), "2147483647",
                   "R06: LONG_MAX native integer boundary emits full digits");
  const Integer nine_e17 = Integer::from_decimal("900000000000000000");
  check_dump_exact(rational(nine_e17, Integer::from_decimal("7")), "900000000000000000/7",
                   "R07: bignum rational publishes both operands verbatim (no truncation)");
  const Integer pow80 = Integer::from_decimal("1208925819614629174706176");
  check_dump_exact(number(pow80), "1208925819614629174706176",
                   "R08: 2^80 emits all 25 digits verbatim (complements core_numbers_test which only "
                   "asserted non-emptiness)");
  check_dump_exact(number(Integer::from_decimal("-1208925819614629174706176")),
                   "-1208925819614629174706176", "R09: negative 2^80 keeps sign plus verbatim digits");
}

// CASES N02/N04-N12 (CONTRACT): Numeric display magnitudes under the SHC-186 scale guard
// (fix 47ae900, permanent since a5c4358). The pre-fix lying band (~0.000000 for 1.9e13..1e18) is
// dead at the source; these magnitudes complement the pins already in core_format_test.cpp
// (1e15, -2.5e13, ceiling borders, d=18 face) without duplicating their inputs.
void test_numeric_magnitudes_post_shc186() {
  group("c36_numeric_magnitudes_pos_guard");
  struct Case { double value; const char* dumped; const char* label; };
  const Case cases[] = {
      {3.141592653589793, "~3.141593", "N02"},
      {1e12, "~1000000000000.000000", "N04"},
      {1.8e13, "~18000000000000.000000", "N05"},
      {1.9e13, "~19000000000000.000000", "N06"},
      {1e17, "~100000000000000000.000000", "N08"},
      {1e18, "~1000000000000000000.000000", "N09"},
      {9.99e17, "~999000000000000000.000000", "N10"},
      {-1e15, "~-1000000000000000.000000", "N11"},
      {1e19, "~10000000000000000000.000000", "N12"},
  };
  for (const Case& c : cases) {
    check(format(approximate(Numeric{c.value})) == c.dumped,
          std::string(c.label) + ": Numeric dumps true decimal digits under the '~' marker");
  }
  // TRIPWIRE: N06/N08/N09/N10/N11 fail if the u64 scale collapse of SHC-186 ever returns
  // (any of them reverting to '~0.000000' is a silent-lies-about-value regression, BUGS.md Section 3).
}

// CASES N13-N17/O18 (mixed): honest labels and absences on extreme values and the null node.
void test_honest_labels_and_null() {
  group("c36_labels_absences_null");
  check(format(approximate(Numeric{1e60})) == "<numeric-fora-de-range>",
        "N13: beyond any representation the dump publishes the named absence label, never a digit");
  check(format(approximate(Numeric{std::numeric_limits<double>::quiet_NaN()})) == "~nan",
        "N14: NaN keeps its label under the approximation marker (dump face; api_shape pins the "
        "to_string face)");
  check(format(approximate(Numeric{std::numeric_limits<double>::infinity()})) == "~inf",
        "N15: +Infinity keeps its label under the marker");
  check(format(approximate(Numeric{-std::numeric_limits<double>::infinity()})) == "~-inf",
        "N16: -Infinity keeps its label with the sign under the marker");
  // CHARACTERIZATION (OBS novo-c36): the sign of negative zero is not preserved (~0.000000 for -0.0).
  // Mathematically insignificant; registered as an observation, not a defect.
  // TRIPWIRE: a flip here means the sign handling of zero changed; revisit the OBS note, not the math.
  check(format(approximate(Numeric{-0.0})) == "~0.000000",
        "N17: negative zero prints '~0.000000' (sign loss observed and registered, c36-OBS)");
  check(format(Expression()) == "<null>",
        "O18: the null expression formats as the visible label '<null>' (never an invented number)");
}

// CASES BND1/BND2/E2E1 (mixed): exact u64 ceiling neighbourhood and end-to-end reachability of the
// SHC-186 honest path through the public evaluate_numeric() API.
void test_u64_ceiling_and_e2e() {
  group("c36_u64_ceiling_e2e");
  // CHARACTERIZATION: below the exact-path ceiling the double multiplication leaves a relative ulp
  // artifact (~5e-17); measured honestly as representation noise, NOT part of any zero-collapse band.
  check(Numeric{18446744072999.999488}.to_string(6) == "18446744072999.999488",
        "BND1: exact path near the ceiling keeps its true digits (ulp artifact registered, rel~5e-17)");
  // TRIPWIRE: pre-fix this input collapsed to '0.000000' silently (SHC-186 B-registered defect).
  check(Numeric{18446744074000.0}.to_string(6) == "18446744074000.000000",
        "BND2: above the u64 ceiling the documented reservation prints true digits (zero-collapse dead)");
  const Expression folded = evaluate_numeric(make_fn(FnKind::Exp, {number(35)}));
  check(folded.type() == NodeType::Numeric &&
            format(folded) == "~1586013452313430.750000",
        "E2E1: evaluate_numeric(exp(35)) publishes the true magnitude (~1.586e15) end to end via the "
        "public API; truth prefix 1586013452313430 asserted byte-exact (mpmath cross-check .17g = "
        "1586013452313430.8; the binary double expands to ...430.75 at 6 decimals)");
}

// CASES PAR1-PAR4 (CONTRACT): internal channel parity — one numeric rule source, four channels.
void test_internal_channel_parity() {
  group("c36_internal_channel_parity");
  const Expression e = make_add({X(), make_mul({number(2), Y()})});
  std::ostringstream stream_expression;
  stream_expression << e;
  check(stream_expression.str() == format(e),
        "PAR1: operator<<(Expression) delegates to format() byte-identically");
  const Integer big = Integer::from_decimal("1208925819614629174706176");
  std::ostringstream stream_integer;
  stream_integer << big;
  check(stream_integer.str() == big.to_decimal(),
        "PAR2: Integer stream equals to_decimal (single source integer.cpp)");
  const Expression rational_node = rational(3, 2);
  std::ostringstream stream_rational;
  stream_rational << rational_node.rational_value();
  check(stream_rational.str() == format(rational_node),
        "PAR3: Rational stream equals the node format (single source rational_value.cpp)");
  const std::string dumped = format(approximate(Numeric{0.5}));
  check(!dumped.empty() && dumped[0] == '~' && dumped.substr(1) == Numeric{0.5}.to_string(6),
        "PAR4: Numeric.to_string(6) equals format(approximate) minus the '~' marker (shared core)");
}

// CASES D100/D1000 (CONTRACT): the defensive AST depth budget refuses deep construction by name
// before any formatter runs (stack_budget guard; measured stable at 1000/5000/.../100000 by the
// audit harness; here the two flanking depths are pinned).
void test_defensive_depth_limit() {
  group("c36_defensive_depth_limit");
  const std::string shallow = format(build_depth(99));
  check(shallow.size() == 694 && shallow.compare(0, 12, "add(add(add(") == 0,
        "D100: nesting depth ~100 formats successfully (byte length 694 for this construction)");
  EXPECT_REJECT(build_depth(1000),
                "D1000: depth 1000 is refused by name (std::overflow_error, defensive AST limit) "
                "before reaching the formatter");
}

// CASES O06/O07/O10/O15/O16/O17 (CHARACTERIZATION): canonical library-side dumps of composite
// operator nodes that the ui text grammar cannot express (the audit's O-family refusals happened at
// the consumer; here the emission side is pinned so any label change is drift-visible).
void test_canonical_operator_dumps() {
  group("c36_canonical_operator_dumps");
  // TRIPWIRE: these six strings are house labels with no reparse contract (DEC-50: dump is not a
  // language); a flip means the emission vocabulary changed — update deliberately, not silently.
  check_dump_exact(cond_equal(X(), Y()), "==(x,y)",
                   "O06: relational equality dumps as the '==' prefixed form (text-unreachable, c31-OBS-a)");
  check_dump_exact(cond_and({X(), Y()}), "and(x,y)",
                   "O07: logical conjunction dumps with the 'and' label (unreachable via ui, c31-sec-3-b)");
  // hold mode publishes as the bare numeral 1 (HoldAll); known observation c21-A5-OBS.
  check_dump_exact(hold(HoldKind::All, {X(), Y()}), "hold(1,x,y)",
                   "O10: hold mode travels as the bare numeral inside the dump (A5 observation)");
  check_dump_exact(piecewise({cond_greater(X(), number(0)), number(1),
                              cond_less(make_mul({number(-1), X()}), number(0)), number(-1)},
                             number(0)),
                   "piecewise(>(x,0),1,<(mul(-1,x),0),-1,0)",
                   "O15: piecewise pairs dump with operator-prefixed relational heads (c21-D13 class)");
  check_dump_exact(lambda({Identifier{"t"}}, make_add({X(), Y()})), "lambda(t,add(x,y))",
                   "O16: lambda dumps parameter list plus body under the 'lambda' label");
  check_dump_exact(apply_function(make_fn(FnKind::Sin, {X()}), {number(1), number(2)}),
                   "apply(sin(x),1,2)",
                   "O17: apply dumps head plus arguments under the 'apply' label");
}

// CASES X03/X05/X07/X11 (CONTRACT complements): Complex emission forms not yet pinned anywhere.
// X01/X02/X04/X06/X08/X10 are duplicates of core_format_test.cpp CPL-07 pins (see fragment).
void test_complex_emission_complements() {
  group("c36_complex_emission_complements");
  check_dump_exact(complex_number(number(0), number(4)), "0+4i",
                   "X03: zero real part keeps the leading zero in complex notation");
  check_dump_exact(complex_number(number(-3), number(4)), "-3+4i",
                   "X05: negative real part with positive imaginary part");
  check_dump_exact(complex_number(number(3), rational(-3, 4)), "3-3/4i",
                   "X07: negative fractional imaginary part preserves the denominator (CPL-07 family, "
                   "new byte shape)");
  const Integer big30 = Integer::from_decimal("41152263004115226300411522630");
  check_dump_exact(complex_number(number(0), rational(big30, Integer::from_decimal("1"))),
                   "0+41152263004115226300411522630i",
                   "X11: 30-digit bignum imaginary part dumps verbatim (no truncation in Complex)");
}

// Cases S01/S05/C01/C02 (CONTRACT controls): grammar-safe bare-name emission stays stable; the
// constant keeps its identity through emission (no value fabrication). These names are immune to
// any pending B-10/D17 escaping decision, which makes them valid positive controls.
void test_safe_names_and_constants() {
  group("c36_safe_names_constants");
  check(symbol("x").type() == NodeType::Symbol && format(symbol("x")) == "x",
        "S01: plain symbol emits its name verbatim");
  check(symbol("sin").type() == NodeType::Symbol && format(symbol("sin")) == "sin",
        "S05: a bare catalog name held as Symbol emits consistently (does not become Fn)");
  check(constant("pi").type() == NodeType::Constant && format(constant("pi")) == "pi",
        "C01: constant pi emits its identity name; no numeric value is fabricated on emission");
  check(constant("i").type() == NodeType::Constant && format(constant("i")) == "i",
        "C02: constant i emits its identity name (type distinction readable from the API)");
}

}  // namespace

static int symmath_suite_output_serialization_c36() {
  std::cout << std::unitbuf;
  std::cout << "SymMath " << symmath_version() << " — suite output-serialization-c36\n";
  test_rational_integer_exact_emission();
  test_numeric_magnitudes_post_shc186();
  test_honest_labels_and_null();
  test_u64_ceiling_and_e2e();
  test_internal_channel_parity();
  test_defensive_depth_limit();
  test_canonical_operator_dumps();
  test_complex_emission_complements();
  test_safe_names_and_constants();
  return report("output-serialization c36 valido");
}

SYM_MATH_REGISTER("output_serialization_c36", "core", symmath_suite_output_serialization_c36)