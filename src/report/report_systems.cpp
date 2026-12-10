// ── Report layer (systems): Box::print and SystemResult::print_summary ─────────
// See src/report/report_equality.cpp for the layer's contract. Out-of-lined from
// <algebra/systems/systems.hpp>: they were inline there, so every TU including the
// header emitted its own copy into the archive.
#include <algebra/core/text_sink.hpp>
#include <algebra/systems/systems.hpp>

#include <string>

namespace algebra {

auto Box::print() const -> std::string {
    detail::text::Sink os;
    if (lo) { os.put('['); os.put_int(*lo); } else os.put("-inf");
    os.put(", ");
    if (hi) { os.put_int(*hi); os.put(']'); } else os.put("+inf");
    return os.str();
}

auto SystemResult::print_summary() const -> std::string {
        detail::text::Sink os;
        os.put(to_string(status));
        if (reason != SystemReason::None) {
            os.put(" (");
            os.put(to_string(reason));
            os.put(")");
        }
        if (!blocked_detail.empty()) {
            os.put(": ");
            os.put(blocked_detail);
        }
        os.put(" â€” ");
        os.put_size(solutions.size());
        os.put(" solution(s), ");
        os.put_int(search_states);
        os.put(" search states");
        if (budget_stop) os.put(" [budget stopped the search]");
        os.put("\n");
        for (auto& a : solutions) {
            os.put("  {");
            bool first = true;
            for (auto& [v, c] : a) {
                if (!first) os.put(", ");
                first = false;
                os.put(v);
                os.put(" = ");
                os.put_int(c);
            }
            os.put("}\n");
        }
        return os.str();
}

}  // namespace algebra
