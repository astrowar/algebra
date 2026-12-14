// Runner de casos JSON Lines para a rede de testes (frentes 1–4 da missão "rede de testes").
//
// Um binário por área (equivalence / solve / calculus / series / algebra / holdout) consome
// este runner; os CASOS vivem em tests/data/*.jsonl. O runner:
//   1. executa o motor e compara com o `esperado` declarado (verificável DENTRO do processo);
//   2. com --emit <arquivo>, imprime uma linha JSON por caso com a serialização s-expression
//      do que o motor produziu, para o verificador EXTERNO tools/audit/verify_net_cases.py
//      julgar com mpmath/SymPy >= 50 dígitos (padrão dos probes de auditoria).
//
// KNOWN-DEFECT: campo "known_defect":"ID" marca um caso cujo esperado é o valor CORRETO mas o
// motor tem defeito provado (docs/audit/failures.jsonl ou shortcut_failures.jsonl). Quando o
// caso falha, entra como "[KNOWN-DEFECT:ID]" no log (não é falha dura, mas é REPORTADO sempre —
// nunca suprimido nem escondido). Se o defeito for corrigido, o caso passa a verificar direto.
// AUSÊNCIA nunca falha o teste: recusar sem palpite é comportamento legítimo da casa.
#pragma once

#include "../harness.hpp"
#include "expr_parser.hpp"
#include "json_mini.hpp"

#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace symmath::testing::net {

struct NetCase {
  std::string id;
  std::string categoria;
  std::string decisao;          // DEC-xx / N-x / IDs de auditoria que o caso exercita
  std::string verificador;      // nome do verificador independente responsável pela linha
  std::string nota;
  std::string known_defect;     // vazio = não marcado
  bool ausencia = false;        // documenta ausência esperada; nunca falha o teste
  JsonValue entrada;            // objeto "entrada"
  JsonValue esperado;           // objeto "esperado"
};

inline NetCase case_from_json(const JsonValue& value) {
  NetCase net_case;
  net_case.id = value.get("id");
  net_case.categoria = value.get("categoria");
  net_case.decisao = value.get("decisao");
  net_case.verificador = value.get("verificador");
  net_case.nota = value.get("nota");
  net_case.known_defect = value.get("known_defect");
  net_case.ausencia = value.flag("ausencia");
  auto entrada_it = value.object.find("entrada");
  if (entrada_it != value.object.end()) net_case.entrada = entrada_it->second;
  auto esperado_it = value.object.find("esperado");
  if (esperado_it != value.object.end()) net_case.esperado = esperado_it->second;
  if (net_case.id.empty()) symmath::reject("caso sem 'id'");
  if (net_case.categoria.empty()) symmath::reject("caso sem 'categoria'");
  return net_case;
}

inline std::vector<NetCase> load_cases(const std::string& path) {
  std::ifstream file(path);
  if (!file) symmath::reject("case_runner: não consigo abrir " + path);
  std::vector<NetCase> cases;
  std::string line;
  while (std::getline(file, line)) {
    const auto first_non_space = line.find_first_not_of(" \t\r");
    if (first_non_space == std::string::npos || line[first_non_space] == '#') continue;
    // Erro de linha malformada passa pelo ponto único da casa (core/trap.hpp): com exceções
    // vira domain_error capturável no main; sem exceções vira trap nomeado (abort visível).
    cases.push_back(case_from_json(JsonLineParser::parse_line(line)));
  }
  return cases;
}

// "positive(x); nonzero(a)" → Assumptions tipadas pela MESMA fábrica pública da API.
inline std::vector<Assumption> hypothesis_items(const std::string& trimmed) {
  const std::size_t paren = trimmed.find('(');
  if (paren == std::string::npos) symmath::reject("hipotese sem parenteses: " + trimmed);
  const std::string kind = trimmed.substr(0, paren);
  const Expression arg = parse_expression(trimmed.substr(paren + 1, trimmed.size() - paren - 2));
  if (kind == "positive") return {positive(arg)};
  if (kind == "nonzero") return {nonzero(arg)};
  if (kind == "real") return {real(arg)};
  if (kind == "integer") return {integer(arg)};
  if (kind == "even") return {even(arg)};
  if (kind == "odd") return {odd(arg)};
  symmath::reject("hipotese desconhecida: " + kind);
}

inline Assumptions parse_hypotheses(const std::string& text) {
  std::vector<Assumption> items;
  std::size_t start = 0;
  while (start <= text.size()) {
    const std::size_t end = text.find(';', start);
    const std::string item = text.substr(start, end == std::string::npos ? std::string::npos : end - start);
    const auto lo = item.find_first_not_of(" \t");
    if (lo != std::string::npos) {
      const std::string trimmed = item.substr(lo, item.find_last_not_of(" \t") - lo + 1);
      for (const Assumption& assumption : hypothesis_items(trimmed)) items.push_back(assumption);
    }
    if (end == std::string::npos) break;
    start = end + 1;
  }
  return Assumptions{items};
}

inline Direction parse_direction(const std::string& name) {
  if (name.empty() || name == "two_sided") return Direction{DirectionKind::TwoSided, Expression()};
  if (name == "from_above") return Direction{DirectionKind::FromAbove, Expression()};
  if (name == "from_below") return Direction{DirectionKind::FromBelow, Expression()};
  symmath::reject("direction desconhecida: " + name);
}

inline LimitStatus limit_status_by_name(const std::string& name) {
  if (name == "exists") return LimitStatus::Exists;
  if (name == "does_not_exist") return LimitStatus::DoesNotExist;
  if (name == "bounded") return LimitStatus::Bounded;
  if (name == "unknown") return LimitStatus::Unknown;
  symmath::reject("limit status desconhecido: " + name);
}

inline IntegrationStatus integration_status_by_name(const std::string& name) {
  if (name == "closed") return IntegrationStatus::Closed;
  if (name == "unresolved") return IntegrationStatus::Unresolved;
  if (name == "conditional") return IntegrationStatus::Conditional;
  if (name == "conditional_unchecked") return IntegrationStatus::ConditionalUnchecked;
  if (name == "principal_value_only") return IntegrationStatus::PrincipalValueOnly;
  if (name == "divergent") return IntegrationStatus::Divergent;
  if (name == "proven_non_elementary") return IntegrationStatus::ProvenNonElementary;
  if (name == "unevaluated") return IntegrationStatus::Unevaluated;
  symmath::reject("integration status desconhecido: " + name);
}

inline SolveStatus solve_status_by_name(const std::string& name) {
  if (name == "complete") return SolveStatus::Complete;
  if (name == "generic") return SolveStatus::Generic;
  if (name == "branch_limited") return SolveStatus::BranchLimited;
  if (name == "unknown") return SolveStatus::Unknown;
  symmath::reject("solve status desconhecido: " + name);
}

// ---------------------------------------------------------------------------
// Saída JSONL para o verificador externo (re-emite a linha do caso + o veredito do motor).
inline std::string escape_json(const std::string& text) {
  std::string out;
  for (const char c : text) {
    if (c == '"' || c == '\\') out += '\\';
    out += c;
  }
  return out;
}

inline std::string dump_json(const JsonValue& value) {
  switch (value.kind) {
    case JsonValue::Kind::Null: return "null";
    case JsonValue::Kind::Bool: return value.boolean ? "true" : "false";
    case JsonValue::Kind::Number: return value.text;
    case JsonValue::Kind::String: return "\"" + escape_json(value.text) + "\"";
    case JsonValue::Kind::Array: {
      std::string out = "[";
      for (std::size_t i = 0; i < value.array.size(); ++i) {
        if (i) out += ",";
        out += dump_json(value.array[i]);
      }
      return out + "]";
    }
    case JsonValue::Kind::Object: {
      std::string out = "{";
      bool first = true;
      for (const auto& [key, item] : value.object) {
        if (!first) out += ",";
        first = false;
        out += "\"" + escape_json(key) + "\":" + dump_json(item);
      }
      return out + "}";
    }
  }
  return "null";
}

struct CaseOutcome {
  bool pass = true;                // divergência motor×esperado (excluindo known-defect hits)
  bool known_defect_hit = false;   // motor falhou o esperado correto sob marca [KNOWN-DEFECT]
  bool gap = false;                // ausência legítima aceita via "ausencia":true
  std::string engine;              // resumo compacto (log/emit)
  std::string engine_ser;          // s-expression do resultado (para verify_net_cases.py)
};

// Veredito de UM assert: passa, vira [KNOWN-DEFECT] visível, GAP de completude ou falha dura.
class CaseVerdict {
 public:
  CaseVerdict(const NetCase& net_case, CaseOutcome& outcome)
      : net_case_(net_case), outcome_(outcome) {}

  void operator()(bool condition, const std::string& description,
                  const std::function<bool()>& absent = nullptr) const {
    if (condition) { check(true, description); return; }
    if (!net_case_.known_defect.empty()) {
      outcome_.known_defect_hit = true;
      outcome_.pass = false;
      std::cout << "  [KNOWN-DEFECT:" << net_case_.known_defect << "] " << description << "\n"
                << "    valor correto documentado; valida externamente via "
                << net_case_.verificador << "\n";
      return;
    }
    if (net_case_.ausencia && absent && absent()) {
      outcome_.gap = true;
      std::cout << "  GAP (completude): " << description
                << "\n    ausência aceita pela casa; registrada para o coverage_map\n";
      check(true, description + " [GAP de completude: ausência aceita, registrado no coverage_map]");
      return;
    }
    outcome_.pass = false;
    check(false, description);
  }

 private:
  const NetCase& net_case_;
  CaseOutcome& outcome_;
};

// --- handlers por categoria (funções pequenas; dispatch em run_case abaixo) -------------

inline void handle_equivalence(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  const bool want_true = (c.categoria == "eq_true");
  const Expression lhs = parse_expression(c.entrada.get("lhs"));
  const Expression rhs = parse_expression(c.entrada.get("rhs"));
  const bool got = equivalent(lhs, rhs);
  out.engine = got ? "true" : "false";
  out.engine_ser = "{\"lhs\":" + ser(lhs) + ",\"rhs\":" + ser(rhs) + "}";
  verdict(got == want_true,
          "equivalent(" + c.entrada.get("lhs") + ", " + c.entrada.get("rhs") + ") == "
              + (want_true ? "true" : "false") + (c.nota.empty() ? "" : " — " + c.nota),
          [&got]() { return !got; });
}

inline void handle_eq_cond(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  // DUPLA obrigatória: sem hipótese RECUSA; com hipótese segue `com_hipotese` (true|refuse).
  const Expression lhs = parse_expression(c.entrada.get("lhs"));
  const Expression rhs = parse_expression(c.entrada.get("rhs"));
  const Assumptions hypotheses = parse_hypotheses(c.entrada.get("hipotese"));
  const bool without = equivalent(lhs, rhs);
  const bool with = equivalent(lhs, rhs, hypotheses);
  const bool want_with = (c.esperado.get("com_hipotese") == "true");
  out.engine = std::string("sem_hyp=") + (without ? "true" : "false")
             + ",com_hyp=" + (with ? "true" : "false");
  out.engine_ser = "{\"lhs\":" + ser(lhs) + ",\"rhs\":" + ser(rhs) + "}";
  verdict(!without, "COND sem hipotese recusa: " + c.entrada.get("lhs") + " vs " + c.entrada.get("rhs"));
  verdict(with == want_with,
          std::string("COND com hipotese[") + c.entrada.get("hipotese") + "] espera "
              + (want_with ? "PROVA" : "RECUSA honesta (gap ausencia documentado)") + ": "
              + c.entrada.get("lhs"),
          [want_with, with]() { return !want_with && !with; });
}

inline void handle_rat_eq(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  // DEC-01(B): equivalência como função racional com domínio comum publicado.
  const Expression lhs = parse_expression(c.entrada.get("lhs"));
  const Expression rhs = parse_expression(c.entrada.get("rhs"));
  const Assumptions premises = c.entrada.has("premissas")
                                   ? parse_hypotheses(c.entrada.get("premissas"))
                                   : Assumptions{};
  const auto proof = rational_equivalent(lhs, rhs, premises);
  const bool want_proof = (c.esperado.get("prova") == "true");
  out.engine = proof ? ("provada, condicoes=" + std::to_string(proof->conditions.size()))
                     : "sem prova (nullopt)";
  verdict(static_cast<bool>(proof) == want_proof,
          "rational_equivalent(" + c.entrada.get("lhs") + ", " + c.entrada.get("rhs")
              + ") prova == " + (want_proof ? "true" : "false"));
  if (!proof || !c.esperado.has("contem_nonzero")) return;
  const Expression guard = parse_expression(c.esperado.get("contem_nonzero"));
  out.engine += ",guard=" + std::string(proof->conditions.has_nonzero(guard) ? "presente" : "AUSENTE");
  verdict(proof->conditions.has_nonzero(guard),
          "prova carrega condicao nonzero(" + c.esperado.get("contem_nonzero")
              + ") — domínio comum não descartável");
}

inline Expression parse_point(const std::string& point_text) {
  if (point_text.empty()) return Expression();
  if (point_text == "infinity+") return positive_infinity();
  if (point_text == "infinity-") return negative_infinity();
  return parse_expression(point_text);
}

inline void handle_limit(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  const Expression f = parse_expression(c.entrada.get("f"));
  const LimitPoint lp{parse_expression(c.entrada.get("var")), parse_point(c.entrada.get("point")),
                      parse_direction(c.entrada.get("direction"))};
  const Assumptions assumptions = c.entrada.has("hipotese")
                                      ? parse_hypotheses(c.entrada.get("hipotese"))
                                      : Assumptions{};
  const LimitResult result = limit(f, lp, assumptions);
  const LimitStatus want_status = limit_status_by_name(c.esperado.get("status"));
  out.engine = std::string("status=") + limit_status_name(result.status) + ",value=" + format(result.value);
  out.engine_ser = ser(result.value);
  verdict(result.status == want_status,
          "limit status de " + c.entrada.get("f") + " == " + c.esperado.get("status")
              + " (obtido " + std::string(limit_status_name(result.status)) + ")",
          [&result]() { return result.status == LimitStatus::Unknown || result.value.is_null(); });
  if (want_status != LimitStatus::Exists || !c.esperado.has("value") || !result.resolved()) return;
  const Expression expected = parse_expression(c.esperado.get("value"));
  out.engine += ",value_match=" + std::string(equivalent(result.value, expected) ? "true" : "false");
  verdict(equivalent(result.value, expected), "valor do limite ≡ " + c.esperado.get("value"),
          [&result]() { return result.value.is_null(); });
}

inline void handle_integral(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  if (c.entrada.has("hipotese")) options.assumptions = parse_hypotheses(c.entrada.get("hipotese"));
  const IntegrationResult result = integrate_definite(
      parse_expression(c.entrada.get("f")),
      IteratedRange{parse_expression(c.entrada.get("var")), parse_expression(c.entrada.get("lo")),
                    parse_expression(c.entrada.get("hi"))},
      options);
  const IntegrationStatus want_status = integration_status_by_name(c.esperado.get("status"));
  out.engine = std::string("status=") + integration_status_name(result.status) + ",value=" + format(result.value);
  out.engine_ser = ser(result.value);
  verdict(result.status == want_status,
          "integrate_definite status de " + c.entrada.get("f") + " [" + c.entrada.get("lo") + ","
              + c.entrada.get("hi") + "] == " + c.esperado.get("status") + " (obtido "
              + std::string(integration_status_name(result.status)) + ")",
          [&result]() {
            return result.status == IntegrationStatus::Unevaluated
                || result.status == IntegrationStatus::Unresolved || result.value.is_null();
          });
  if (want_status != IntegrationStatus::Closed || !c.esperado.has("value") || !result.resolved()) return;
  const Expression expected = parse_expression(c.esperado.get("value"));
  out.engine += ",value_match=" + std::string(equivalent(result.value, expected) ? "true" : "false");
  verdict(equivalent(result.value, expected), "valor ≡ " + c.esperado.get("value"),
          [&result]() { return result.value.is_null(); });
}

inline void handle_derivative(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  const Expression got = differentiate(parse_expression(c.entrada.get("f")),
                                       parse_expression(c.entrada.get("var")));
  out.engine = "d/dx=" + format(got);
  out.engine_ser = ser(got);
  verdict(equivalent(got, parse_expression(c.esperado.get("value"))),
          "d/dx(" + c.entrada.get("f") + ") ≡ " + c.esperado.get("value"),
          [&got]() { return is_derivative_operator(got); });
}

inline void handle_taylor(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  const long long order = c.entrada.object.at("order").integer;
  const Expression got = normal_series(taylor(parse_expression(c.entrada.get("f")),
                                              parse_expression(c.entrada.get("var")), order));
  out.engine = "taylor=" + format(got);
  out.engine_ser = ser(got);
  verdict(equivalent(got, parse_expression(c.esperado.get("value"))),
          "taylor(" + c.entrada.get("f") + ", o" + std::to_string(order) + ") ≡ "
              + c.esperado.get("value"),
          [&got]() { return got.is_null() || has_residual_term(got); });
}

inline std::string solve_roots_ser(const SolutionSet& result, const Expression& unk) {
  std::string out = "[";
  for (std::size_t i = 0; i < result.solutions.size(); ++i) {
    for (const Replacement& replacement : result.solutions[i]) {
      if (replacement.from == unk) out += (i ? "," : "") + ser(replacement.to);
    }
  }
  return out + "]";
}

// Soundness in-process onde FECHA: raízes que substituem em residual exatamente-zero.
// Resíduos paramétricos ficam para o verificador externo — registrados, nunca suprimidos.
inline void note_unclosed_residuals(const SolutionSet& result, const Expression& equation,
                                    const Expression& unk, std::string& engine) {
  for (const auto& solution : result.solutions) {
    for (const Replacement& replacement : solution) {
      if (replacement.from != unk) continue;
      const Expression residual = full_simplify(substitute(equation, {{unk, replacement.to}}));
      const bool zero = residual.type() == NodeType::Rational && residual.rational_value().is_zero();
      if (!zero) engine += ";residuo_nao_fecha_interno=" + format(replacement.to);
    }
  }
}

inline void handle_solve(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  const Expression equation = parse_expression(c.entrada.get("eq"));
  const Expression unk = parse_expression(c.entrada.get("unk"));
  const Assumptions assumptions = c.entrada.has("hipotese")
                                      ? parse_hypotheses(c.entrada.get("hipotese"))
                                      : Assumptions{};
  const SolutionSet result = solve({cond_equal(equation, number(0))}, {unk}, assumptions);
  out.engine = std::string("status=") + solve_status_name(result.status)
             + ",roots=" + std::to_string(result.size());
  out.engine_ser = solve_roots_ser(result, unk);
  const std::string want_status = c.esperado.get("status");
  if (!want_status.empty()) {
    verdict(std::string(solve_status_name(result.status)) == want_status,
            "solve status == " + want_status + " (obtido " + std::string(solve_status_name(result.status)) + ")");
  }
  if (c.esperado.has("count")) {
    const long long want_count = c.esperado.object.at("count").integer;
    verdict(static_cast<long long>(result.size()) == want_count,
            "solve devolve " + std::to_string(want_count) + " raiz(es) (obtido "
                + std::to_string(result.size()) + ")",
            [&result]() { return result.empty() || result.status == SolveStatus::Unknown; });
  }
  note_unclosed_residuals(result, equation, unk, out.engine);
}

// Avaliador RACIONAL EXATO próprio do teste (independente do motor): só números —
// Rational/Add/Mul/Pow de expoente inteiro. Serve para julgar igualdade ponto-a-ponto
// quando equivalent() não fecha somas de Pow⁻¹ hoje (COR-04; medição @HEAD).
struct ExactRat {
  long long num = 0;
  long long den = 1;
};

inline bool exact_mul(ExactRat a, ExactRat b, ExactRat& out) {
  const long long n = a.num * b.num, d = a.den * b.den;
  if (n > 4e18 || d > 4e18 || n < -4e18) return false;   // fora do alcance deste host-test
  out.num = n;
  out.den = d;
  return true;
}

inline bool exact_add(ExactRat a, ExactRat b, ExactRat& out) {
  const long long n = a.num * b.den + b.num * a.den, d = a.den * b.den;
  if (n > 4e18 || d > 4e18 || n < -4e18) return false;
  out.num = n;
  out.den = d;
  return true;
}

inline bool exact_equal(const ExactRat& a, const ExactRat& b) {
  return a.num * b.den == b.num * a.den;   // magnitudes pequenas nos casos da casa
}

inline std::optional<ExactRat> eval_exact(const Expression& e);

inline std::optional<ExactRat> eval_rational_atom(const Expression& e) {
  const Rational r = e.rational_value();
  ExactRat out{std::atoll(r.numerator().to_decimal().c_str()),
               std::atoll(r.denominator().to_decimal().c_str())};
  return out;
}

inline std::optional<ExactRat> eval_sum(const Expression& e) {
  ExactRat acc{0, 1};
  for (const Expression& term : e.args()) {
    const auto value = eval_exact(term);
    if (!value || !exact_add(acc, *value, acc)) return std::nullopt;
  }
  return acc;
}

inline std::optional<ExactRat> eval_product(const Expression& e) {
  ExactRat acc{1, 1};
  for (const Expression& factor : e.args()) {
    const auto value = eval_exact(factor);
    if (!value || !exact_mul(acc, *value, acc)) return std::nullopt;
  }
  return acc;
}

inline std::optional<ExactRat> eval_pow_integral(const Expression& e) {
  const auto base = eval_exact(e.args()[0]);
  const auto exp = eval_exact(e.args()[1]);
  if (!base || !exp || exp->den != 1 || exp->num < -32 || exp->num > 32) return std::nullopt;
  ExactRat acc{1, 1};
  for (long long i = 0; i < (exp->num < 0 ? -exp->num : exp->num); ++i) {
    ExactRat step = exp->num < 0 ? ExactRat{base->den, base->num} : *base;
    if (step.num == 0 && exp->num < 0) return std::nullopt;   // polo exato
    if (!exact_mul(acc, step, acc)) return std::nullopt;
  }
  return acc;
}

inline std::optional<ExactRat> eval_exact(const Expression& e) {
  if (e.is_null()) return std::nullopt;
  switch (e.type()) {
    case NodeType::Rational: return eval_rational_atom(e);
    case NodeType::Add:      return eval_sum(e);
    case NodeType::Mul:      return eval_product(e);
    case NodeType::Pow:      return eval_pow_integral(e);
    default:                 return std::nullopt;
  }
}

// ALG-001: decomposição completa exige Q(x) + somas K_i/(x-r_i) — o esperado CORRETO é que
// apart(f) reproduza f em TODOS os pontos onde ambas estão definidas. Medido por avaliação
// racional exata própria (equivalent() sozinho não fecha somas de Pow⁻¹ hoje — medição @HEAD;
// o verificador externo confirma com mpmath dps=60).
enum class ApartPointVerdict { Matched, Mismatched, NoEvidence };

inline ApartPointVerdict apart_check(const Expression& original, const Expression& decomposed,
                                     std::string& note) {
  static const long long sample_points[] = {2, 3, 5, 7};
  bool any_compared = false;
  for (const long long point : sample_points) {
    const auto before = eval_exact(full_simplify(substitute(original, {{symbol("x"), number(point)}})));
    const auto after = eval_exact(full_simplify(substitute(decomposed, {{symbol("x"), number(point)}})));
    if (!before || !after) continue;   // ponto fora do alcance/PolO: pula honestamente
    any_compared = true;
    if (!exact_equal(*before, *after)) {
      note = "x=" + std::to_string(point) + ": original=" + std::to_string(before->num) + "/" + std::to_string(before->den)
           + " decomposta=" + std::to_string(after->num) + "/" + std::to_string(after->den);
      return ApartPointVerdict::Mismatched;
    }
  }
  return any_compared ? ApartPointVerdict::Matched : ApartPointVerdict::NoEvidence;
}

inline void handle_apart(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  const Expression original = parse_expression(c.entrada.get("expr"));
  const Expression decomposed = apart(original);
  out.engine = "apart=" + format(decomposed);
  out.engine_ser = ser(decomposed);
  std::string note;
  const ApartPointVerdict points_verdict = apart_check(original, decomposed, note);
  if (points_verdict == ApartPointVerdict::Mismatched) out.engine += ";diverge:" + note;
  if (points_verdict == ApartPointVerdict::NoEvidence) {
    out.engine += ";sem_ponto_exato_fechou:fallback_equivalent";
    verdict(equivalent(decomposed, original),
            "apart(" + c.entrada.get("expr") + ") preserva a função original (Q(x) incluído)",
            [&decomposed]() { return decomposed.is_null(); });
    return;
  }
  verdict(points_verdict == ApartPointVerdict::Matched,
          "apart(" + c.entrada.get("expr") + ") preserva a função original em pontos exatos"
              + (note.empty() ? "" : " — diverge em " + note),
          [&decomposed]() { return decomposed.is_null(); });
}

// ALG-003: reescritas "identidades seguras" não podem quebrar contratos de domínio do núcleo:
// após transform, o par (original, resultado) tem de CONTINUAR equivalente segundo equivalent()
// (D01/D04/N1) OU a regra tem de se recusar com motivo estruturado.
inline void handle_rule_guard(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  const Expression original = parse_expression(c.entrada.get("expr"));
  const RuleSet rules = algebraic_rules();
  const TransformResult result = transform(original, rules);
  out.engine = std::string("after=") + format(result.expression) + ",failed="
             + std::string(result.failed() ? "true" : "false")
             + ",aplicadas=" + std::to_string(result.applied.size());
  out.engine_ser = "{\"before\":" + ser(original) + ",\"after\":" + ser(result.expression) + "}";
  verdict(result.failed() || equivalent(original, result.expression),
          "reescrita preserva contrato de domínio: " + c.entrada.get("expr") + " → "
              + format(result.expression) + " continua equivalent() ao original (ou recusa nomeada)");
}

template <typename CheckFn>
CaseOutcome run_case(const NetCase& net_case, const CheckFn& /*report_check*/, bool /*verbose*/) {
  CaseOutcome outcome;
  group(net_case.id + (net_case.decisao.empty() ? "" : " [" + net_case.decisao + "]"));
  const CaseVerdict verdict(net_case, outcome);
  const std::string& cat = net_case.categoria;
  if (cat == "eq_true" || cat == "eq_false") handle_equivalence(net_case, verdict, outcome);
  else if (cat == "eq_cond") handle_eq_cond(net_case, verdict, outcome);
  else if (cat == "rat_eq") handle_rat_eq(net_case, verdict, outcome);
  else if (cat == "limit") handle_limit(net_case, verdict, outcome);
  else if (cat == "integral_definite") handle_integral(net_case, verdict, outcome);
  else if (cat == "derivative_eq") handle_derivative(net_case, verdict, outcome);
  else if (cat == "taylor_eq") handle_taylor(net_case, verdict, outcome);
  else if (cat == "solve") handle_solve(net_case, verdict, outcome);
  else if (cat == "apart_eq") handle_apart(net_case, verdict, outcome);
  else if (cat == "rule_domain_guard") handle_rule_guard(net_case, verdict, outcome);
  else symmath::reject("case_runner: categoria desconhecida '" + cat + "' no caso " + net_case.id);
  return outcome;
}

struct NetRunSummary {
  std::size_t total = 0;
  std::size_t hard_failures = 0;
  std::size_t known_defect_hits = 0;
  std::size_t gaps = 0;
  std::vector<std::string> known_defect_ids;
};

inline std::string emit_line(const NetCase& net_case, const CaseOutcome& outcome) {
  std::ostringstream line;
  line << "{\"id\":\"" << net_case.id << "\",\"categoria\":\"" << net_case.categoria << "\""
       << ",\"decisao\":\"" << escape_json(net_case.decisao) << "\""
       << ",\"known_defect\":\"" << escape_json(net_case.known_defect) << "\""
       << ",\"entrada\":" << dump_json(net_case.entrada)
       << ",\"esperado\":" << dump_json(net_case.esperado)
       << ",\"engine\":\"" << escape_json(outcome.engine) << "\""
       << ",\"engine_ser\":" << (outcome.engine_ser.empty() ? "{}" : outcome.engine_ser)
       << ",\"pass\":" << (outcome.pass ? "true" : "false")
       << ",\"gap\":" << (outcome.gap ? "true" : "false") << "}";
  return line.str();
}

inline NetRunSummary tally(const NetRunSummary& base, const NetCase& net_case,
                           const CaseOutcome& outcome, std::ofstream& emitted) {
  NetRunSummary summary = base;
  ++summary.total;
  if (!outcome.pass && net_case.known_defect.empty()) ++summary.hard_failures;
  if (outcome.gap) ++summary.gaps;
  if (outcome.known_defect_hit) {
    ++summary.known_defect_hits;
    summary.known_defect_ids.push_back(net_case.id + "→" + net_case.known_defect);
  }
  if (emitted.is_open()) emitted << emit_line(net_case, outcome) << "\n";
  return summary;
}

inline void print_summary(const NetRunSummary& summary, const std::string& path) {
  std::cout << "\nRESUMO " << path << ": " << summary.total << " casos, "
            << summary.hard_failures << " falha(s) dura(s), "
            << summary.known_defect_hits << " hit(s) [KNOWN-DEFECT], "
            << summary.gaps << " gap(s) de completude\n";
  for (const std::string& hit : summary.known_defect_ids) {
    std::cout << "  [KNOWN-DEFECT] " << hit << "\n";
  }
}

// Driver completo. `emit_path` vazio ⇒ só ctest; senão grava JSONL p/ verify_net_cases.py.
inline NetRunSummary run_file(const std::string& path, const std::string& emit_path) {
  const std::vector<NetCase> cases = load_cases(path);
  std::ofstream emitted;
  if (!emit_path.empty()) {
    emitted.open(emit_path);
    if (!emitted) symmath::reject("case_runner: não consigo escrever " + emit_path);
  }
  NetRunSummary summary;
  for (const NetCase& net_case : cases) {
    const CaseOutcome outcome = run_case(net_case, &check, true);
    summary = tally(summary, net_case, outcome, emitted);
  }
  print_summary(summary, path);
  return summary;
}

}  // namespace symmath::testing::net

// Conveniência para os mains: retorna EXIT_FAILURE se houver falha dura.
// Dois #define separados pelo #ifdef: diretivas preprocessadas não podem viver DENTRO de
// um corpo de macro.
#define SYMMATH_NET_MAIN_HEAD(cases_file_name)                                    \
  int main(int argc, char** argv) {                                               \
    using namespace symmath::testing::net;                                        \
    std::string data_path = SYMMATH_NET_DATA_DIR "/";                            \
    data_path += cases_file_name;                                                 \
    std::string emit_path;                                                        \
    for (int i = 1; i < argc; ++i) {                                              \
      if (std::string(argv[i]) == "--emit" && i + 1 < argc) emit_path = argv[++i]; \
    }

#ifdef SYMMATH_NO_EXCEPTIONS
// Sem exceções: erro de caso/dados é PROGRAMMING BUG — vira trap nomeado (abort visível),
// exatamente como o produto trata entrada inválida (core/trap.hpp).
#define SYMMATH_NET_MAIN_BODY(cases_file_name)                                   \
  SYMMATH_NET_MAIN_HEAD(cases_file_name)                                         \
  const NetRunSummary summary = run_file(data_path, emit_path);                  \
  std::cout << "checks=" << symmath::testing::checks()                          \
            << " failures=" << symmath::testing::failures() << "\n";             \
  return summary.hard_failures == 0 ? 0 : 1;                                    \
  }                                                                              // NOLINT
#else
#define SYMMATH_NET_MAIN_BODY(cases_file_name)                                   \
  SYMMATH_NET_MAIN_HEAD(cases_file_name)                                         \
  try {                                                                          \
    const NetRunSummary summary = run_file(data_path, emit_path);                \
    std::cout << "checks=" << symmath::testing::checks()                        \
              << " failures=" << symmath::testing::failures() << "\n";          \
    return summary.hard_failures == 0 ? 0 : 1;                                  \
  } catch (const std::exception& error) {                                       \
    std::cerr << "ERRO FATAL: " << error.what() << "\n";                        \
    return 2;                                                                   \
  }                                                                              \
  }                                                                              // NOLINT
#endif
// (fim do arquivo — sem backslash pendurado)