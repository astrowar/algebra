#include "symmath/numeric/sum.hpp"

namespace symmath {

const char* sum_method_name(SumMethod method) {
  switch (method) {
    case SumMethod::Auto: return "auto";
    case SumMethod::Direct: return "direct";
    case SumMethod::EulerMaclaurin: return "euler-maclaurin";
    case SumMethod::WynnEpsilon: return "wynn-epsilon";
    case SumMethod::AlternatingSigns: return "alternating-signs";
  }
  return "?";
}

NSumResult nsum(const Expression&, const Expression&, const Expression&, const Expression&,
                const Expression&, const NSumOptions&) {
  return NSumResult{};
}

NSumResult nproduct(const Expression&, const Expression&, const Expression&, const Expression&,
                    const Expression&, const NSumOptions&) {
  return NSumResult{};
}

}  // namespace symmath
