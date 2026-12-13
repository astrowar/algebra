// gr_probe.cpp — medidor da amostra G&R versionada (tools/gr_sample.tsv).
// Para cada caso: monta a AST com um mini-parser restrito à gramática da amostra, roda
// integrate() e verifica DUPLAMENTE (status + oráculo de derivação + forma esperada quando
// presente na coluna expected). Ferramenta de desenvolvimento: fora do build da biblioteca.
// Uso: g++ -std=c++17 -I include tools/gr_probe.cpp build-f3/libsymmath.a -o gr_probe.exe
//      ./gr_probe.exe tools/gr_sample.tsv   (TSV de saída no stdout; resumo em stderr)
#include "symmath/calculus/integrate.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/algebra/expand.hpp"
#include "calculus/calc_detail.hpp"

#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace symmath;

namespace {

Expression X() { return symbol("x"); }

struct Token {
  std::string text;
};

struct Parser {
  const std::string& src;
  std::size_t pos = 0;
  explicit Parser(const std::string& s) : src(s) {}

  void skip_spaces() {
    while (pos < src.size() && (src[pos] == ' ' || src[pos] == '\t')) ++pos;
  }
  bool peek(char c) {
    skip_spaces();
    return pos < src.size() && src[pos] == c;
  }
  bool eat(char c) {
    if (!peek(c)) return false;
    ++pos;
    return true;
  }
  std::optional<Expression> parse_number() {
    skip_spaces();
    const std::size_t start = pos;
    while (pos < src.size() && ((src[pos] >= '0' && src[pos] <= '9'))) ++pos;
    if (start == pos) return std::nullopt;
    return number(std::stoll(src.substr(start, pos - start)));
  }
  std::optional<Expression> identifier() {
    skip_spaces();
    const std::size_t start = pos;
    while (pos < src.size() &&
           ((src[pos] >= 'a' && src[pos] <= 'z') || (src[pos] >= 'A' && src[pos] <= 'Z')))
      ++pos;
    if (start == pos) return std::nullopt;
    const std::string name = src.substr(start, pos - start);
    if (name == "x") return X();
    if (name == "sqrt") {   // sqrt(u) ≡ u^{1/2} (mesma semântica dos testes dourados)
      if (!eat('(')) return std::nullopt;
      auto arg = expr();
      if (!arg || !eat(')')) return std::nullopt;
      return pow(*arg, rational(1, 2));
    }
    static const std::map<std::string, FnKind> functions = {
        {"sin", FnKind::Sin},       {"cos", FnKind::Cos},       {"tan", FnKind::Tan},
        {"sinh", FnKind::Sinh},     {"cosh", FnKind::Cosh},     {"tanh", FnKind::Tanh},
        {"exp", FnKind::Exp},       {"log", FnKind::Log},       {"arcsin", FnKind::ArcSin},
        {"arccos", FnKind::ArcCos}, {"arctan", FnKind::ArcTan}};
    const auto found = functions.find(name);
    if (found == functions.end()) return std::nullopt;
    if (!eat('(')) return std::nullopt;
    auto arg = expr();
    if (!arg || !eat(')')) return std::nullopt;
    return make_fn(found->second, {*arg});
  }
  std::optional<Expression> atom() {
    if (eat('(')) {
      auto inner = expr();
      if (!inner || !eat(')')) return std::nullopt;
      return inner;
    }
    if (peek('-')) {
      ++pos;
      auto inner = atom();
      if (!inner) return std::nullopt;
      return number(0) - *inner;
    }
    if (auto num = parse_number()) return num;
    return identifier();
  }
  std::optional<Expression> power() {
    auto base = atom();
    if (!base) return std::nullopt;
    if (!peek('^')) return base;
    ++pos;
    auto exponent = atom();
    if (!exponent) return std::nullopt;
    return pow(*base, *exponent);
  }
  std::optional<Expression> term() {
    auto value = power();
    while (true) {
      if (eat('*')) {
        auto rhs = power();
        if (!rhs) return std::nullopt;
        value = make_mul({*value, *rhs});
      } else if (eat('/')) {
        auto rhs = power();
        if (!rhs) return std::nullopt;
        value = *value / *rhs;
      } else {
        return value;
      }
    }
  }
  std::optional<Expression> expr() {
    auto value = term();
    while (true) {
      if (peek('+')) {
        ++pos;
        auto rhs = term();
        if (!rhs) return std::nullopt;
        value = make_add({*value, *rhs});
      } else if (peek('-')) {
        ++pos;
        auto rhs = term();
        if (!rhs) return std::nullopt;
        value = *value - *rhs;
      } else {
        return value;
      }
    }
  }
};

std::optional<Expression> parse_expr(const std::string& token) {
  Parser parser(token);
  auto parsed = parser.expr();
  if (!parsed || parser.pos != token.size()) return std::nullopt;
  return parsed;
}

std::vector<std::string> split_tsv(const std::string& line) {
  // Split manual preserva o campo VAZIO final (linhas sem nota teriam 6 campos no getline).
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (true) {
    const auto tab = line.find('\t', start);
    if (tab == std::string::npos) {
      fields.push_back(line.substr(start));
      return fields;
    }
    fields.push_back(line.substr(start, tab - start));
    start = tab + 1;
  }
}

IntegrateOptions antiderivative_only() {
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  return options;
}

bool oracle_passes(const Expression& integrand, const Expression& primitive) {
  const auto derived = calc_detail::fold_exact(expand(differentiate(primitive, X())));
  const auto target = calc_detail::fold_exact(expand(integrand));
  if (expr_equal(derived, target) || equivalent(derived, target)) return true;
  return calc_detail::confirms_antiderivative(integrand, primitive, X());
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr, "uso: gr_probe <gr_sample.tsv>\n");
    return 2;
  }
  std::ifstream file(argv[1]);
  if (!file) {
    std::fprintf(stderr, "não abriu %s\n", argv[1]);
    return 2;
  }
  std::map<std::string, std::pair<int, int>> tally;   // grupo -> (total, resolvidos)
  std::string line;
  bool first = true;
  while (std::getline(file, line)) {
    if (line.empty()) continue;
    const auto fields = split_tsv(line);
    if (fields.size() < 7) continue;
    if (first) { first = false; continue; }             // header
    auto integrand_opt = parse_expr(fields[4]);
    if (!integrand_opt) {
      std::printf("%s\t%s\t%s\tPARSE_FAIL\t\t\n", fields[0].c_str(), fields[3].c_str(),
                  fields[1].c_str());
      continue;
    }
    const Expression integrand = *integrand_opt;
    const IntegrationResult result = integrate(integrand, X(), antiderivative_only());
    const bool resolved = result.resolved();
    bool shape_match = false;
    auto expected_opt = fields[5].empty() ? std::optional<Expression>() : parse_expr(fields[5]);
    if (resolved && expected_opt) {
      // Forma canônica MESMA camada do oráculo antes da comparação (precedente golden_case).
      const Expression canon_expected = calc_detail::fold_exact(expand(*expected_opt));
      shape_match = equivalent(result.value, canon_expected) &&
                    oracle_passes(integrand, result.value);
    }
    tally[fields[3]].first += 1;
    if (resolved) tally[fields[3]].second += 1;
    std::printf("%s\t%s\t%s\t%s\t%d\t%s\n", fields[0].c_str(), fields[1].c_str(),
                fields[3].c_str(), resolved ? "RESOLVED" : "MISSING",
                fields[5].empty() ? -1 : (int)shape_match,
                resolved ? format(result.value).c_str() : "");
  }
  int total = 0;
  int done = 0;
  for (const auto& [group, counts] : tally) {
    total += counts.first;
    done += counts.second;
    std::fprintf(stderr, "%-18s %2d/%2d (%3d%%)\n", group.c_str(), counts.second, counts.first,
                 counts.first ? 100 * counts.second / counts.first : 0);
  }
  std::fprintf(stderr, "TOTAL %-16s %2d/%2d (%3d%%)\n", "", done, total,
               total ? 100 * done / total : 0);
  return 0;
}