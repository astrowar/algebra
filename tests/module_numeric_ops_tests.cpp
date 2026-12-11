// Numeric module — ISOLATED suite, part 2 (NM-R/S/X/T series).
//
// Same isolation contract as module_numeric_tests.cpp: linked against ONE archive
// (`algebra_numeric`) and nothing else. Split out because the driver file carries
// the harness plus its own sections and must stay under the 200-line gate
// (PLANO_DIVISAO_ARQUIVOS.md / check_line_limits.sh).
//
// These sections close the dead-code gate's findings: every function they touch
// was reachable from other modules (expr_print, solve, simplify…) but never entered
// by THIS module's own suite — the suites' job is to exercise the module standalone.
#include "framework.hpp"

#include <algebra/core/text_sink.hpp>   // detail::text::format_real — this module owns it
#include <algebra/numeric/num_value.hpp>
#include <algebra/numeric/rational_number.hpp>
#include <cmath>
#include <cstdint>
#include <limits>
#include <sstream>
#include <string>

namespace num_tests {

using algebra::NumValue;
using algebra::Rational;

auto run_rational_ops() -> void {
    test::section("Rational compound/binary ops, sign, order (NM-R)");
    auto sub = Rational{2, 3}; sub -= Rational{1, 6};
    test::check("NM-R01 2/3 -= 1/6 is 1/2 exactly", sub == Rational{1, 2}, "<lost exactness>");
    auto mul = Rational{2, 3}; mul *= Rational{3, 4};
    test::check("NM-R02 2/3 *= 3/4 reduces to 1/2", mul == Rational{1, 2}, "<not reduced>");
    auto div = Rational{1, 2}; div /= Rational{2, 3};
    test::check("NM-R03 1/2 /= 2/3 is 3/4", div == Rational{3, 4}, "<wrong>");
    test::check("NM-R04 binary - : 1/3 - 1/6 = 1/6",
                Rational{1, 3} - Rational{1, 6} == Rational{1, 6}, "<wrong>");
    test::check("NM-R05 binary * : 2/3 * 3/4 = 1/2",
                Rational{2, 3} * Rational{3, 4} == Rational{1, 2}, "<wrong>");
    test::check("NM-R06 binary / : 1/2 / 2/3 = 3/4",
                Rational{1, 2} / Rational{2, 3} == Rational{3, 4}, "<wrong>");
    const Rational neg = -Rational{2, 3};
    test::check("NM-R07 unary - moves the sign into the numerator",
                neg.numerator() == -2 && neg.denominator() == 3, "<sign misplaced>");
    test::check("NM-R08 poison stays poison through /= (no silent 0)",
                ([]{ auto p = Rational{1, 2}; p /= Rational{1, 0}; return !p.ok(); })(),
               "<resurrected>");
    test::check("NM-R09 order crosses forms: 2/4 < 3/5 but != 1/2",
                Rational{2, 4} < Rational{3, 5} && !(Rational{2, 4} < Rational{1, 2}),
               "<cross-multiply wrong>");
}

auto run_numvalue_order_neg() -> void {
    test::section("NumValue binary -, negation, ok(), order (NM-S)");
    const auto s = NumValue{5} - NumValue{3};
    test::check("NM-S01 5 - 3 stays Int and equals 2", s.is_int() && s == NumValue{2},
               "<promoted or wrong>");
    test::check("NM-S02 3/2 - 1 is 1/2 exactly (Rational promotion in -)",
                (NumValue{Rational{3, 2}} - NumValue{1}).to_rational() == Rational{1, 2},
               "<rounded>");
    test::check("NM-S03 2.5 - 0.25 stays approximate Real",
                (NumValue{2.5} - NumValue{0.25}).is_real(), "<claimed exact>");
    const NumValue kMin{std::numeric_limits<std::int64_t>::min()};
    test::check("NM-S04 INT64_MIN - 1 is poison, not a wrapped positive",
                (kMin - NumValue{1}).bad, "<wrapped silently>");
    test::check("NM-S05 -5 negates within Int", -NumValue{5} == NumValue{-5}, "<wrong>");
    test::check("NM-S06 -(INT64_MIN) is poison (cannot represent +2^63)",
                (-kMin).bad, "<wrapped silently>");
    test::check("NM-S07 poison negates to poison", (-NumValue::invalid()).bad, "<resurrected>");
    test::check("NM-S08 ok() reports validity, poison is not ok",
                NumValue{2}.ok() && !NumValue::invalid().ok(), "<inverted>");
    test::check("NM-S09 scalar order: 2 < 3, poison compares false",
                NumValue{2} < NumValue{3} && !(NumValue::invalid() < NumValue{3}),
               "<ordered wrongly>");
    test::check("NM-S10 kind-agnostic order: 1/2 < 0.6",
                NumValue{Rational{1, 2}} < NumValue{0.6}, "<kind barrier leaked>");
    const auto prod = NumValue{6} * NumValue{7};
    test::check("NM-S11 6 * 7 stays Int and equals 42", prod.is_int() && prod == NumValue{42},
               "<promoted or wrong>");
    test::check("NM-S12 INT64_MAX * 2 is poison, not a wrapped negative",
                (NumValue{std::numeric_limits<std::int64_t>::max()} * NumValue{2}).bad,
               "<wrapped silently>");
    test::check("NM-S13 -2.5 negates within Real",
                (-NumValue{2.5}).is_real() && (-NumValue{2.5}).to_real() == -2.5, "<wrong>");
    test::check("NM-S14 complex + adds component-wise",
                NumValue{NumValue{1}, NumValue{2}} + NumValue{NumValue{3}, NumValue{4}}
                    == NumValue{NumValue{4}, NumValue{6}}, "<formula wrong>");
    test::check("NM-S15 complex - subtracts component-wise",
                NumValue{NumValue{5}, NumValue{7}} - NumValue{NumValue{2}, NumValue{3}}
                    == NumValue{NumValue{3}, NumValue{4}}, "<formula wrong>");
    test::check("NM-S16 a Real leaf has no exact rational form: to_rational poisons",
                !NumValue{1.5}.to_rational().ok(), "<invented an exact form>");
    test::check("NM-S17 real * real stays approximate: 1.5 * 2 = 3.0 Real",
                (NumValue{1.5} * NumValue{2}).is_real()
                    && (NumValue{1.5} * NumValue{2}).to_real() == 3.0,
               "<promoted or wrong>");
}

auto run_complex_parts() -> void {
    test::section("Complex views: parts, mixed arithmetic, no order (NM-X)");
    const NumValue c = NumValue{NumValue{2}, NumValue{3}};   // 2 + 3i, exact parts
    test::check("NM-X01 re_value/im_value return the scalar components",
                c.re_value() == NumValue{2} && c.im_value() == NumValue{3}, "<mixed up>");
    test::check("NM-X02 complex_re/im of a SCALAR is (itself, 0) — promote-safe view",
                NumValue{5}.complex_re() == NumValue{5} && NumValue{5}.complex_im() == NumValue{0},
               "<silent zero leaked>");
    test::check("NM-X03 2 * (2+3i) = 4+6i keeps exact complex components",
                NumValue{2} * c == NumValue{NumValue{4}, NumValue{6}}, "<formula wrong>");
    test::check("NM-X04 -(2+3i) negates both parts component-wise",
                -c == NumValue{NumValue{-2}, NumValue{-3}}, "<sign lost>");
    test::check("NM-X05 complex equality is component-wise and kind-agnostic",
                NumValue{NumValue{Rational{1, 2}}, NumValue{0.75}}
                    == NumValue{0.5, 0.75}, "<component compare wrong>");
    test::check("NM-X06 complex numbers are NOT ordered: both directions false",
                !(c < NumValue{2}) && !(NumValue{2} < c), "<invented an order>");
    test::check("NM-X07 a poison part poisons the whole complex value",
                NumValue{NumValue{2}, NumValue::invalid()}.bad, "<nested poison escaped>");
    test::check("NM-X08 as_int refuses a complex (never an integer)",
                !NumValue{NumValue{2}, NumValue{3}}.as_int().has_value(), "<guessed>");
    test::check("NM-X09 to_real of a complex is NaN — the honest 'no value'",
                std::isnan(NumValue{NumValue{2}, NumValue{3}}.to_real()), "<silent zero leaked>");
}

auto run_division() -> void {
    test::section("Division: exactness kept, faults poisoned (NM-D)");
    const auto even = NumValue{8} / NumValue{2};
    test::check("NM-D01 8/2 divides evenly: stays Int, equals 4",
                even.is_int() && even == NumValue{4}, "<promoted or truncated>");
    test::check("NM-D02 5/2 promotes to exact Rational 5/2 (no silent truncation)",
                (NumValue{5} / NumValue{2}).to_rational() == Rational{5, 2}, "<truncated>");
    test::check("NM-D03 INT64_MIN / -1 is poison (idiv would fault before any modulo)",
                (NumValue{std::numeric_limits<std::int64_t>::min()} / NumValue{-1}).bad,
               "<UB path taken>");
    test::check("NM-D04 rational / int stays exact: (1/2)/2 = 1/4",
                (NumValue{Rational{1, 2}} / NumValue{2}).to_rational() == Rational{1, 4},
               "<rounded>");
    test::check("NM-D05 real / real stays approximate",
                (NumValue{1.0} / NumValue{4.0}).is_real(), "<claimed exact>");
    // (2+3i)/2 — REAL divisor: component-wise, must NOT square the divisor
    // (1/(-2^50 + 0i) computing 2^100 is the failure mode the branch exists for).
    const NumValue zi = NumValue{NumValue{2}, NumValue{3}}
                      / NumValue{NumValue{2}, NumValue{0}};
    test::check("NM-D06 (2+3i)/(2+0i) is component-wise: 1 + 3/2 i",
                zi.re_value() == NumValue{1} && zi.im_value() == Rational{3, 2},
               "<formula wrong>");
    // General divisor with an imaginary part: (2+3i)/(1+1i) = 5/2 + 1/2 i.
    const NumValue zg = NumValue{NumValue{2}, NumValue{3}}
                      / NumValue{NumValue{1}, NumValue{1}};
    test::check("NM-D07 (2+3i)/(1+1i) = 5/2 + 1/2 i exactly",
                zg.re_value() == Rational{5, 2} && zg.im_value() == Rational{1, 2},
               "<formula wrong>");
}

auto run_text_output() -> void {
    test::section("Text form: to_string + format_real (NM-T)");
    // Verification boundary: the lib renders into caller buffers, never text.
    const auto text_of = [](const NumValue& v) -> std::string {
        char buf[96]; const std::size_t n = algebra::to_string(v, buf, sizeof buf);
        return std::string(buf, n < sizeof buf ? n : sizeof buf - 1);
    };
    test::check("NM-T01 integral kinds print as integers (Int/Rational/Real alike)",
                text_of(NumValue{7}) == "7"
                    && text_of(NumValue{Rational{4, 2}}) == "2"
                    && text_of(NumValue{3.0}) == "3", "<form drift>");
    test::check("NM-T02 non-integral rational prints p/q",
                text_of(NumValue{Rational{3, 2}}) == "3/2", "<wrong>");
    test::check("NM-T03 Real leaf prints %g defaultfloat",
                text_of(NumValue{1.5}) == "1.5", "<wrong>");
    test::check("NM-T04 poison prints as poison, never as an invented number",
                text_of(NumValue::invalid()) == "poison", "<fabricated a value>");
    const NumValue z{NumValue{3}, NumValue{2}};
    test::check("NM-T05 complex forms pin down exactly",
                text_of(z) == "3 + 2i"
                    && text_of(NumValue{NumValue{3}, NumValue{-2}}) == "3 - 2i"
                    && text_of(NumValue{NumValue{0}, NumValue{2}}) == "2i"
                    && text_of(NumValue{NumValue{0}, NumValue{1}}) == "i"
                    && text_of(NumValue{NumValue{0}, NumValue{-1}}) == "-i"
                    && text_of(NumValue{NumValue{5}, NumValue{0}}) == "5",
               "<form drift>");
    test::check("NM-T09 buffer contract: snprintf-style length + NUL termination",
                [] {
                    char small[4];
                    const std::size_t n = algebra::to_string(NumValue{NumValue{123456789},
                                                                 NumValue{987654321}},
                                                            small, sizeof small);
                    return n > sizeof small && small[3] == '\0';
                }(),
               "<length or termination wrong>");
    // The documented contract: byte-identical to `os.precision(max_digits10); os << d`.
    std::ostringstream os;
    os.precision(std::numeric_limits<double>::max_digits10);
    os << 0.1;
    char b[48];
    const std::size_t bn = algebra::detail::text::format_real(0.1, b, sizeof b);
    test::check("NM-T07 format_real matches the stream form it replaced",
                std::string(b, bn) == os.str(), "<diverged>");
    test::check("NM-T08 explicit precision reaches the formatter",
                algebra::detail::text::format_real(0.123456, 3, b, sizeof b) <= sizeof b
                    && std::string(b) == "0.123", "<ignored prec>");
}

}  // namespace num_tests