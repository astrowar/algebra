#pragma once
// ── Structured error codes (core ↔ frontend contract) ────────────────────────
// TODO_PRIORITARIO.md P4/P5: the core never builds or parses error TEXT — it
// returns stable machine-readable codes; the frontend owns rendering (the
// precedent is UnknownReason / SystemReason in Phase 6A, which every test and
// UI already branches on). This header unifies those families under ONE
// interchange enum so a host application can handle any module's refusal
// without linking each module's string layer.
//
// Contract:
//   * no <string>, no containers, no exceptions — only standard facility headers;
//   * codes are STABLE identifiers: renumbering or renaming an existing value is
//     an API break, adding a new one is not;
//   * each module maps its own reason enums down to ErrorCode (dependency always
//     points at lower layers: equality/systems may include this header, this
//     header includes nothing from algebra);
//   * a code describes the CAUSE CLASS, never the message — the message belongs
//     to the frontend and may be localized.
#include <new>
#include <type_traits>
#include <utility>

namespace algebra {

// Stable cause classes across modules. Values mirror the widest union of the
// per-module reason enums (UnknownReason §18, SystemReason, IntegrationStopReason).
enum class ErrorCode : unsigned char {
    Ok = 0,                     // decisive success / no refusal
    InvalidContext,             // contradictory assumptions (PL-04 family)
    UnsupportedSemantics,       // IEEE-754 leaf in an exact tier (CT-03 family)
    UnsupportedExpression,      // outside the grammar of the enabled engine(s)
    UnprovenDomain,             // domain equivalence / non-emptiness unresolved
    UnprovenSideCondition,      // rewrite side condition unproved
    EmptyDomain,                // undefined everywhere: no comparison domain
    Unbounded,                  // search space provably infinite (no box exists)
    ResourceLimit,              // a budget bound stopped the reasoning/search
    ArithmeticLimit,            // exact-arithmetic range / overflow bound
    RefusedByMath,              // mathematically refused (e.g. zero divisor)
    InternalError               // invariant violation — a bug, never expected input
};

[[nodiscard]] inline constexpr auto ok(ErrorCode c) -> bool { return c == ErrorCode::Ok; }

// A verdict-free status: the minimal struct a void-returning entry point can
// adopt when it needs to report WHY nothing happened. Diagnostic fields that
// are result data stay in their owning module's types.
struct Status {
    ErrorCode code = ErrorCode::Ok;

    [[nodiscard]] auto ok() const -> bool { return code == ErrorCode::Ok; }
};

// Result<T>: value-or-reason, no exceptions. Works with move-only payloads
// (Expr): the storage is raw bytes engaged by explicit factories, the copy is
// deleted and the move swaps engagement — the same lifetime rule as Expr itself.
template <class T>
class Result {
    static_assert(!std::is_reference_v<T>, "Result must hold a value, not a reference");

    alignas(alignof(T)) unsigned char storage_[sizeof(T)];
    bool engaged_ = false;
    ErrorCode code_ = ErrorCode::Ok;

    template <class... Args>
    static void construct(void* p, Args&&... args) {
        ::new (static_cast<void*>(p)) T(static_cast<Args&&>(args)...);
    }

public:
    Result() noexcept = default;

    ~Result() { reset(); }

    Result(Result&& other) noexcept : code_(other.code_) {
        if (other.engaged_) {
            construct(storage_, std::move(*static_cast<T*>(static_cast<void*>(other.storage_))));
            other.reset();
        }
    }

    Result& operator=(Result&& other) noexcept {
        if (this != &other) {
            reset();
            code_ = other.code_;
            if (other.engaged_) {
                construct(storage_, std::move(*static_cast<T*>(static_cast<void*>(other.storage_))));
                other.reset();
            }
        }
        return *this;
    }

    Result(const Result&) = delete;
    Result& operator=(const Result&) = delete;

    [[nodiscard]] static Result success() {
        Result r;
        construct(r.storage_);
        r.engaged_ = true;
        r.code_ = ErrorCode::Ok;
        return r;
    }

    template <class... Args>
    [[nodiscard]] static Result emplace_success(Args&&... args) {
        Result r;
        construct(r.storage_, static_cast<Args&&>(args)...);
        r.engaged_ = true;
        r.code_ = ErrorCode::Ok;
        return r;
    }

    [[nodiscard]] static Result failure(ErrorCode c) noexcept {
        Result r;
        r.code_ = c;
        return r;
    }

    [[nodiscard]] auto has_value() const -> bool { return engaged_; }
    [[nodiscard]] auto code() const -> ErrorCode { return code_; }
    [[nodiscard]] auto ok() const -> bool { return code_ == ErrorCode::Ok && engaged_; }

    // Accessor pair mirroring optional's contract; the caller branches on
    // has_value()/code(), never on text.
    [[nodiscard]] auto value() const -> const T& {
        return *static_cast<const T*>(static_cast<const void*>(storage_));
    }
    [[nodiscard]] auto value() -> T& {
        return *static_cast<T*>(static_cast<void*>(storage_));
    }
    [[nodiscard]] auto operator->() const -> const T* { return value_ptr(); }
    [[nodiscard]] auto operator*() const -> const T& { return value(); }

private:
    [[nodiscard]] auto value_ptr() const -> const T* {
        return static_cast<const T*>(static_cast<const void*>(storage_));
    }
    void reset() noexcept {
        if (engaged_) {
            value_ptr()->~T();
            engaged_ = false;
        }
    }
};

}  // namespace algebra