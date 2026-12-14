// Implementação da fachada das famílias de corpus + registro das suítes no harness.
// Cada área histórica (run_<area>_net) vira UMA suíte registrada sob o id net_<area>, família
// "corpus": o ctest invoca o grupo inteiro com `symmath_net_regression corpus`.
#include "corpus_suites.hpp"

#include "net_corpus.hpp"

#include <iostream>
#include <vector>

namespace symmath::testing::net {

namespace {

// Stream de descarte (estático: ofstream não é copiável e tally pede referência estável).
std::ofstream& null_stream() { static std::ofstream closed; return closed; }

bool family_matches(const CorpusFamily& family, std::string_view filter) {
  return filter.empty() || filter == family.name;
}

NetRunSummary run_family_into(const CorpusFamily& family, std::ofstream* emitted) {
  NetRunSummary summary;
  for (std::size_t i = 0; i < family.count; ++i) {
    const CaseOutcome outcome = run_case(family.cases[i]);
    summary = tally(summary, family.cases[i], outcome, emitted ? *emitted : null_stream());
  }
  return print_summary(summary, family.name);
}

}  // namespace

NetRunSummary run_corpus_family(std::string_view family, std::ofstream* emitted) {
  NetRunSummary total;
  for (const CorpusFamily& f : kCorpusFamilies) {
    if (!family_matches(f, family)) continue;
    const NetRunSummary one = run_family_into(f, emitted);
    total.total += one.total;
    total.hard_failures += one.hard_failures;
    total.known_defect_hits += one.known_defect_hits;
    total.gaps += one.gaps;
    total.known_defect_ids.insert(total.known_defect_ids.end(),
                                  one.known_defect_ids.begin(), one.known_defect_ids.end());
  }
  return total;
}

std::size_t corpus_total_cases() {
  std::size_t total = 0;
  for (const CorpusFamily& family : kCorpusFamilies) total += family.count;
  return total;
}

int emit_all_corpus(const std::string& path) {
  std::ofstream emitted(path);
  if (!emitted) {
    std::cerr << "ERRO FATAL: não consigo escrever " << path << "\n";
    return 2;
  }
  const auto body = [&]() -> int {
    const NetRunSummary summary = run_corpus_family("", &emitted);
    std::cout << "checks=" << checks() << " failures=" << failures()
              << " casos=" << summary.total << "\n";
    return summary.hard_failures == 0 ? 0 : 1;
  };
#ifndef SYMMATH_NO_EXCEPTIONS
  try {
    return body();
  } catch (const std::exception& error) {
    std::cerr << "ERRO FATAL: " << error.what() << "\n";
    return 2;
  }
#else
  return body();   // modo embarcado: erro de caso é trap nomeado, não capturável
#endif
}

}  // namespace symmath::testing::net

namespace {

int corpus_family_main(const char* family) {
  using symmath::testing::net::run_corpus_family;
  const auto summary = run_corpus_family(family);
  return summary.hard_failures == 0 ? 0 : 1;
}

}  // namespace

#define SYM_MATH_CORPUS(area)                                               \
  static int symmath_suite_net_##area() { return corpus_family_main(#area); } \
  SYM_MATH_REGISTER("net_" #area, "corpus", symmath_suite_net_##area)

SYM_MATH_CORPUS(equivalence)
SYM_MATH_CORPUS(solve)
SYM_MATH_CORPUS(calculus)
SYM_MATH_CORPUS(series)
SYM_MATH_CORPUS(algebra)
SYM_MATH_CORPUS(holdout)