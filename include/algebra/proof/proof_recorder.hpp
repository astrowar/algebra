#pragma once
// ── Equality engine — detailed proof recorder (Phase 6C, internal) ───────────
// ProofRecorder: ordered event capture with stable expression IDs (§12).
// Tiers push ACTUAL events as the pipeline runs; the recorder assigns stable
// step IDs, interns expression snapshots (printed form — no Expr* into
// temporaries, §12.3), and applies the max_trace_events budget: truncation
// marks the trace, it never changes the verdict (§11.2).
//
// Zero-cost when disabled: constructed with max_events = 0 (evidence modes
// Off/Summary) and every call is a no-op — no allocation, no printing
// (RB-23).
//
// Responsibilities that stay OUTSIDE the recorder (§12.2): choosing tiers,
// deciding side conditions, rewriting, turning failed attempts into
// NotEqual, changing policy or semantics. The recorder only listens.

#include <algebra/equality/equality_types.hpp>

#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra::detail::proof {

class ProofRecorder {
public:
    explicit ProofRecorder(int max_events)
        : max_events_{max_events > 0 ? max_events : 0} {}

    [[nodiscard]] auto enabled() const -> bool { return max_events_ > 0; }
    [[nodiscard]] auto truncated() const -> bool { return truncated_; }

    // Intern a snapshot of e; -1 when disabled. The same printed form maps
    // to the same stable ID (content-addressed interning).
    auto intern(const Expr& e) -> int {
        if (!enabled()) return -1;
        const std::string s = e.print();
        for (int i = 0; i < static_cast<int>(exprs_.size()); ++i)
            if (exprs_[i] == s) return i;
        const int id = static_cast<int>(exprs_.size());
        exprs_.push_back(s);   // `s` is const: the move never happens
        return id;
    }

    // Record one event. `decisive` marks evidence that actually supports the
    // verdict (§12.4); everything else is exploration or a diagnostic.
    //
    // The note is a VIEW, not a value: most call sites pass a literal, and a
    // std::string parameter used to construct (and free) one string per call even
    // with max_events = 0 — i.e. RB-23's "zero cost when disabled" was true for
    // this function but false at its call sites. Views make it true end to end;
    // a COMPOSED note (one that prints subexpressions) goes through record_built
    // below instead, so the formatting itself stays behind the enabled() test.
    auto record(TraceStepKind kind, std::string_view note, bool decisive = false,
                std::initializer_list<const Expr*> exprs = {}) -> void {
        if (!enabled()) return;
        if (static_cast<int>(events_.size()) >= max_events_) {
            truncated_ = true;   // keep recording nothing; mark once
            return;
        }
        TraceEvent ev;
        ev.step_id = next_id_++;
        ev.kind = kind;
        ev.note.assign(note.data(), note.size());
        ev.decisive = decisive;
        for (const auto* e : exprs)
            if (e) {
                const int id = intern(*e);
                if (id >= 0) ev.expr_refs.push_back(id);
            }
        events_.push_back(std::move(ev));
    }

    // Composed note: build it ONLY when recording is on. Use this wherever the
    // note would print a tree or concatenate diagnostics (the expensive kind).
    template <class NoteBuilder>
    auto record_built(TraceStepKind kind, bool decisive, NoteBuilder&& build,
                      std::initializer_list<const Expr*> exprs = {}) -> void {
        if (!enabled()) return;
        record(kind, build(), decisive, exprs);
    }

    // Seal the recording. `complete` (from the caller) means a decisive
    // verdict was reached; the trace is complete when that argument was
    // fully recorded and not cut short by the event budget.
    auto finish(bool decisive_reached) -> Trace {
        Trace t;
        t.expressions = std::move(exprs_);
        t.events = std::move(events_);
        t.truncated = truncated_;
        t.complete = enabled() && decisive_reached && !truncated_;
        return t;
    }

private:
    int max_events_;
    int next_id_ = 1;
    bool truncated_ = false;
    std::vector<std::string> exprs_;
    std::vector<TraceEvent> events_;
};

}  // namespace algebra::detail::proof
