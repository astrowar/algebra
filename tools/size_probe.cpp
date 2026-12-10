// ── Size probe: the minimum consumer used to measure what the library costs ──
// No iostream, no tests: parse + simplify + derivative + equals + factor. Linked
// against the static library with --gc-sections, it is the honest proxy for an
// embedded app (frontend-only code stays out). Its .text and its external
// runtime weight are the numbers quoted in TODO_TAMANHO_ESP32.md §S/§T:
//
//   g++ -O3 -DNDEBUG -ffunction-sections -fdata-sections -Iinclude //       -c tools/size_probe.cpp -o /tmp/size_probe.o
//   g++ -o /tmp/size_probe.exe /tmp/size_probe.o build-dir/libalgebra.a //       -Wl,-Map=/tmp/size_probe.map -Wl,--gc-sections //       -static-libstdc++ -static-libgcc
//   size /tmp/size_probe.exe ; python tools/link_map.py /tmp/size_probe.map
#include <algebra/algebra.hpp>

int main() {
    auto e = algebra::parse("sin(x)^2 + cos(x)^2");
    if (!e) return 1;
    auto s = algebra::simplify(e->clone());
    const algebra::Expr& c = *s;
    auto d = algebra::derivative(s->clone(), "x");
    auto r = algebra::equals(c, c);
    auto p2 = algebra::parse("(x^2 - 1)");
    auto f = p2 ? algebra::factor(p2->clone()) : algebra::FactorResult{};
    return (d ? 1 : 0) + (r.status == algebra::EqualityStatus::Equal ? 1 : 0) + (f.changed ? 1 : 0);
}
