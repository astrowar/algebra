// algebra_cli — minimal stdin->stdout frontend for the algebra library.
//
// Reads one command per line on stdin, computes, prints the result on stdout.
// Exists to measure the *real* footprint of a linked-in solution (code + RAM),
// not to be a fancy REPL. Kept small on purpose: the size we care about is the
// library it links, and this file should add almost nothing next to it.
//
// Commands (case-insensitive first token):
//   <expr>              parse and print the canonical parse tree
//   s  <expr>           simplify
//   d  <expr> [var]     derivative   (var defaults to x)
//   i  <expr> [var]     integrate
//   solve <expr> [var]
//   eval                exit
// Parse/compute failures print a reason instead of aborting.

#include <algebra/algebra.hpp>
#include <algebra/integration_engine/engine.hpp>
#ifdef ALGEBRA_POOL_ALLOC
#include <algebra/memory/pool_alloc.hpp>
#endif

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>

using namespace algebra;

namespace {

std::string_view trim(std::string_view s) {
    while (!s.empty() && std::isspace((unsigned char)s.front())) s.remove_prefix(1);
    while (!s.empty() && std::isspace((unsigned char)s.back()))  s.remove_suffix(1);
    return s;
}

// Split "cmd  body" into the first token (lowercased) and the trimmed rest.
// Returns false when the line has no leading token.
bool split_cmd(const std::string& line, std::string& cmd, std::string_view& body) {
    auto sp = line.find_first_of(" \t");
    if (sp == std::string::npos) return false;
    cmd.reserve(sp);
    for (std::size_t i = 0; i < sp; ++i)
        cmd += (char)std::tolower((unsigned char)line[i]);
    body = trim(std::string_view(line).substr(sp + 1));
    return true;
}

// Split "expr  var" the same way: first token is the expression, the rest (if
// any) is the variable. expr and var are set; var is empty when absent.
void split_var(const std::string_view& body, std::string_view& expr, std::string_view& var) {
    auto sp = body.find_first_of(" \t");
    if (sp == std::string_view::npos) { expr = body; var = std::string_view{}; }
    else { expr = body.substr(0, sp); var = trim(body.substr(sp + 1)); }
}

}  // namespace

// parse() with the default variable set and nesting, capturing the error.
UExpr parse_err(std::string_view s, std::string& err) {
    return parse(s, default_variable_names(), kMaxParseDepth, &err);
}

void do_parse(std::string_view body) {
    std::string err;
    auto e = parse_err(body, err);
    if (!e) std::printf("parse: %s\n", err.c_str());
    else    std::printf("parse: %s\n", e->print().c_str());
}

void do_simplify(std::string_view body) {
    std::string err;
    auto e = parse_err(body, err);
    if (!e) { std::printf("simplify: parse: %s\n", err.c_str()); return; }
    auto s = simplify(UExpr(e->clone()));
    if (!s) std::printf("simplify: no result\n");
    else    std::printf("simplify: %s  ->  %s\n", e->print().c_str(), s->print().c_str());
}

void do_derivative(std::string_view body) {
    std::string_view expr, var; split_var(body, expr, var);
    if (var.empty()) var = std::string_view("x");
    std::string err;
    auto e = parse_err(expr, err);
    if (!e) { std::printf("diff: parse: %s\n", err.c_str()); return; }
    auto d = derivative(UExpr(e->clone()), var);
    if (!d) std::printf("diff: %s\n", err.empty() ? "no result" : err.c_str());
    else    std::printf("diff: d/d%s (%s) = %s\n",
                        var.data(), e->print().c_str(), d->print().c_str());
}

// Engine v2 (the only integration path since the legacy table module was deleted).
// The result carries no validity-condition list — verification is a boolean
// (dF/dx checked against the integrand), so it is printed instead.
namespace {
auto status_text(engine::Status s) -> const char* {
    switch (s) {
    case engine::Status::Success:       return "success";
    case engine::Status::Unevaluated:   return "no strategy applied";
    case engine::Status::Unsupported:   return "outside the supported fragment";
    case engine::Status::ResourceLimit: return "firing budget exhausted";
    }
    return "unknown";
}
} // namespace

void do_integrate(std::string_view body) {
    std::string_view expr, var; split_var(body, expr, var);
    if (var.empty()) var = std::string_view("x");
    std::string err;
    auto e = parse_err(expr, err);
    if (!e) { std::printf("int: parse: %s\n", err.c_str()); return; }
    const auto r = engine::integrate(*e, var);
    if (!r.antiderivative) {
        std::printf("int: %s\n", status_text(r.status));
        return;
    }
    std::printf("int: integral of %s d%s = %s   [%s, %d firings]\n",
                e->print().c_str(), var.data(), r.antiderivative->print().c_str(),
                r.verified ? "verified" : "unverified", r.firings);
}

void do_solve(std::string_view body) {
    std::string_view expr, var; split_var(body, expr, var);
    if (var.empty()) var = std::string_view("x");
    std::string err;
    auto e = parse_err(expr, err);
    if (!e) { std::printf("solve: parse: %s\n", err.c_str()); return; }
    auto r = solve(UExpr(e->clone()), var);
    if (!solve_is_solved(r)) { std::printf("solve: no closed form for %s = 0\n", e->print().c_str()); return; }
    std::printf("solve: %s = 0\n", e->print().c_str());
    for (std::size_t ri = 0; ri < solve_root_count(r); ++ri)   // pointer+len interface
        std::printf("  %s = %s\n", var.data(), solve_root_at(r, ri)->print().c_str());
}
int main() {
    std::fputs("algebra> ", stdout);
    std::fflush(stdout);
    char buf[4096];
    for (;;) {
        if (!std::fgets(buf, sizeof buf, stdin)) break;
        std::string line(trim(std::string_view(buf)));
        if (line.empty()) { std::fputs("algebra> ", stdout); std::fflush(stdout); continue; }
        // bare quit words (no body): "eval", "quit", "exit", "q"
        if (line == "eval" || line == "quit" || line == "exit" || line == "q") break;
#ifdef ALGEBRA_POOL_ALLOC
        algebra_pool_reset();   // each command starts from a clean pool
#endif
        std::string cmd;
        std::string_view body;
        bool has_cmd = split_cmd(line, cmd, body);
        if (has_cmd && (cmd == "eval" || cmd == "quit" || cmd == "exit" || cmd == "q")) break;
        if (has_cmd && cmd == "help") {
            std::printf("commands: <expr> | s <expr> | d <expr> [var] | i <expr> [var] | solve <expr> [var] | eval\n");
        } else if (has_cmd && (cmd == "s" || cmd == "simp" || cmd == "simplify")) {
            do_simplify(body);
        } else if (has_cmd && (cmd == "d" || cmd == "diff" || cmd == "derivative")) {
            do_derivative(body);
        } else if (has_cmd && (cmd == "i" || cmd == "int" || cmd == "integrate")) {
            do_integrate(body);
        } else if (has_cmd && cmd == "solve") {
            do_solve(body);
        } else {
            do_parse(has_cmd ? body : line);
        }
#ifdef ALGEBRA_POOL_ALLOC
        long long of = algebra_heap_overflow();
        if (!algebra_pool_verify()) { std::fprintf(stderr, "[algebra_cli] partition corrupted\n"); std::exit(3); }
        std::printf("  [heap peak %lld KB%s]%s\n", algebra_peak_heap() / 1024,
                    of ? ", OVERFLOW" : "", of ? "  (pool too small)" : "");
#endif
        std::fputs("algebra> ", stdout);
        std::fflush(stdout);
    }
    return 0;
}
