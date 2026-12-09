#pragma once
// ── Lazy sequences: a minimal C++20 coroutine generator ───────────────────────
// algebra::lazy::generator<T> is a forward-only, move-only view over a coroutine
// that produces T values with co_yield. Consumers iterate it with range-for and
// may stop early -- whatever the producer has not yielded yet is never computed.
// That is the entire point: multi-answer producers (pair enumeration, root-style
// lists) stay exact while consumers pay only for the answers they read.
//
// House rules honoured:
//   * no exceptions cross this boundary -- unhandled_exception aborts, matching
//     the library's guarded-degradation contract, and staying valid under the
//     embedded -fno-exceptions builds where an escaping error is already fatal;
//   * the coroutine handle is destroyed exactly once (the type is move-only);
//   * templates: nothing is instantiated, and nothing is paid for, in a TU that
//     never names a generator.
//
// Usage:
//   generator<int> seq(int n) { for (int i = 0; i < n; ++i) co_yield i; }
//   for (int v : seq(1000000)) { use(v); break; }   // stops after the first
//
// Iteration model: forward iterator over the promise's value slot (mutable
// reference so producers can forward yielded values onward with std::move);
// the sentinel end compares "handle null or done"; an exhausted or moved-from
// generator simply iterates zero times.

#include <coroutine>
#include <cstddef>
#include <cstdlib>
#include <iterator>
#include <utility>

namespace algebra {
namespace lazy {

template <typename T>
class generator {
public:
    struct promise_type {
        T value{};

        auto get_return_object() -> generator;
        auto initial_suspend() noexcept -> std::suspend_always { return {}; }
        auto final_suspend() noexcept -> std::suspend_always { return {}; }
        auto yield_value(T v) -> std::suspend_always {
            value = std::move(v);
            return {};
        }
        void return_void() {}
        void unhandled_exception() noexcept { std::abort(); }
    };

    struct sentinel {};

    class iterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using reference = T&;
        using pointer = T*;

        iterator() = default;

        [[nodiscard]] auto operator*() const -> T& { return handle_.promise().value; }
        [[nodiscard]] auto operator->() const -> T* { return &handle_.promise().value; }

        auto operator++() -> iterator& {
            handle_.resume();
            return *this;
        }
        auto operator++(int) -> iterator {
            auto previous = *this;
            handle_.resume();
            return previous;
        }

        friend auto operator==(const iterator& lhs, sentinel) -> bool {
            return !lhs.handle_ || lhs.handle_.done();
        }
        friend auto operator!=(const iterator& lhs, sentinel rhs) -> bool { return !(lhs == rhs); }

    private:
        friend class generator<T>;
        explicit iterator(std::coroutine_handle<promise_type> h) : handle_(h) {}
        std::coroutine_handle<promise_type> handle_{};
    };

    generator() = default;
    generator(const generator&) = delete;
    auto operator=(const generator&) -> generator& = delete;
    generator(generator&& other) noexcept : handle_(std::exchange(other.handle_, nullptr)) {}
    auto operator=(generator&& other) noexcept -> generator& {
        if (this != &other) {
            if (handle_) handle_.destroy();
            handle_ = std::exchange(other.handle_, nullptr);
        }
        return *this;
    }
    ~generator() {
        if (handle_) handle_.destroy();
    }

    // Runs to the first yield (or to completion for an empty sequence).
    [[nodiscard]] auto begin() -> iterator {
        if (handle_ && !handle_.done()) handle_.resume();
        return iterator{handle_};
    }
    [[nodiscard]] auto end() const -> sentinel { return {}; }

private:
    friend struct generator<T>::promise_type;
    explicit generator(std::coroutine_handle<promise_type> h) : handle_(h) {}
    std::coroutine_handle<promise_type> handle_{};
};

template <typename T>
auto generator<T>::promise_type::get_return_object() -> generator<T> {
    return generator<T>{std::coroutine_handle<promise_type>::from_promise(*this)};
}

}  // namespace lazy
}  // namespace algebra