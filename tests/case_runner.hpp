// Runner de casos da rede de testes sobre TABELAS C++ (frentes 1–4 da missão "rede").
//
// Migração (missão "simplificar"): os casos viviam em tests/data/*.jsonl carregados em runtime
// via SYMMATH_NET_DATA_DIR; agora vivem em tests/net_corpus.hpp como tabelas estáticas
// tipadas dentro do próprio executável — sem caminho externo, sem parser de JSON, visíveis ao
// CTest e ao depurador. O formato dos CASOS (campos por categoria, DSL, política de GAP e
// KNOWN-DEFECT) é o documentado em docs/tests/runner_schema.md.
//
// O runner:
//   1. executa o motor e compara com o `esperado` declarado (verificável DENTRO do processo);
//   2. nada mais: o caminho de emissão JSON Lines (`--emit`) e o verificador externo que o consumia
//      foram APOSENTADOS por decisão do dono (o projeto não usa JSON em lugar nenhum). O que havia
//      de matematicamente portátil naquele verificador (discriminação de buracos de domínio D01/D04/
//      N1 + amostragem de testemunhas) foi MOVIDO para tests/core_domain_contracts_test.cpp e é
//      julgado no mesmo processo, pela API pública. Não reintroduzir emissor nem gate externo.
//
// KNOWN-DEFECT: campo known_defect marca um caso cujo esperado é o valor CORRETO mas o motor tem
// defeito provado catalogado. Quando o caso falha, entra como "[KNOWN-DEFECT:ID]" no log (não é
// falha dura, mas é REPORTADO sempre — nunca suprimido nem escondido). Se o defeito for corrigido,
// o caso passa a verificar direto. AUSÊNCIA nunca falha o teste: recusar sem palpite é
// comportamento legítimo da casa.
#pragma once

#include "harness.hpp"
#include "expr_parser.hpp"

#include <algorithm>
#include <functional>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace symmath::testing::net {

using S = std::string_view;   // campos de caso são literais estáticos: nada de alocação.

struct CaseMeta {
  S decisao;          // DEC-xx / N-x / IDs de auditoria que o caso exercita
  S verificador;      // nome do verificador independente responsável pela linha
  S nota;             // contexto humano (origem do achado, construção do caso)
  S known_defect;     // vazio = não marcado
  bool ausencia = false;   // documenta ausência esperada; nunca falha o teste
};

struct NetCase {
  S id;
  S categoria;
  CaseMeta meta;
  // entrada (view vazia = campo ausente no caso original)
  S lhs, rhs, expr, f, var, point, direction, lo, hi, eq, unk, hypotheses, premises;
  long long order = -1;       // taylor_eq: ordem (-1 = ausente, inválido para a categoria)
  long long want_count = -1;  // solve: contagem esperada (-1 = ausente)
  // esperado
  S want_value, want_status, contain_nonzero;
  bool want_proof = false;            // rat_eq: prova == "true"
  bool proves_under_hypotheses = false;  // eq_cond: com_hipotese == "true"
};

// --- fábricas por categoria: Expressions construídas a partir dos CAMPOS tipados ------------
// (C++17: sem inicialização designada — cada fábrica preenche os campos da sua categoria.)
inline NetCase base_case(S id, S categoria, CaseMeta meta) {
  NetCase net_case;
  net_case.id = id;
  net_case.categoria = categoria;
  net_case.meta = meta;
  return net_case;
}

inline NetCase make_eq(S id, S cat, CaseMeta meta, S lhs, S rhs) {
  NetCase c = base_case(id, cat, meta);
  c.lhs = lhs; c.rhs = rhs;
  return c;
}

inline NetCase make_eq_cond(S id, CaseMeta meta, S lhs, S rhs, S hypotheses, bool proves) {
  NetCase c = base_case(id, "eq_cond", meta);
  c.lhs = lhs; c.rhs = rhs; c.hypotheses = hypotheses; c.proves_under_hypotheses = proves;
  return c;
}

inline NetCase make_rat_eq(S id, CaseMeta meta, S lhs, S rhs, bool proof,
                           S premises = "", S contain_nonzero = "") {
  NetCase c = base_case(id, "rat_eq", meta);
  c.lhs = lhs; c.rhs = rhs; c.premises = premises;
  c.want_proof = proof; c.contain_nonzero = contain_nonzero;
  return c;
}

inline NetCase make_solve(S id, CaseMeta meta, S eq, S unk, S hypotheses,
                          S status = "", long long count = -1) {
  NetCase c = base_case(id, "solve", meta);
  c.eq = eq; c.unk = unk; c.hypotheses = hypotheses;
  c.want_status = status; c.want_count = count;
  return c;
}

inline NetCase make_limit(S id, CaseMeta meta, S f, S var, S point, S direction,
                          S hypotheses = "", S status = "", S value = "") {
  NetCase c = base_case(id, "limit", meta);
  c.f = f; c.var = var; c.point = point; c.direction = direction; c.hypotheses = hypotheses;
  c.want_status = status; c.want_value = value;
  return c;
}

inline NetCase make_integral(S id, CaseMeta meta, S f, S var, S lo, S hi, S hypotheses = "",
                             S status = "", S value = "") {
  NetCase c = base_case(id, "integral_definite", meta);
  c.f = f; c.var = var; c.lo = lo; c.hi = hi; c.hypotheses = hypotheses;
  c.want_status = status; c.want_value = value;
  return c;
}

inline NetCase make_derivative(S id, CaseMeta meta, S f, S var, S value) {
  NetCase c = base_case(id, "derivative_eq", meta);
  c.f = f; c.var = var; c.want_value = value;
  return c;
}

inline NetCase make_taylor(S id, CaseMeta meta, S f, S var, long long order, S value) {
  NetCase c = base_case(id, "taylor_eq", meta);
  c.f = f; c.var = var; c.order = order; c.want_value = value;
  return c;
}

inline NetCase make_op(S id, S categoria, CaseMeta meta, S expr) {
  NetCase c = base_case(id, categoria, meta);
  c.expr = expr;
  return c;
}

// --- hypothèse/direction/status parsers (inalterados da rede anterior) ----------------------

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

inline Assumptions parse_hypotheses(std::string_view view) {
  const std::string text{view};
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

inline Direction parse_direction(std::string_view name) {
  if (name.empty() || name == "two_sided") return Direction{DirectionKind::TwoSided, Expression()};
  if (name == "from_above") return Direction{DirectionKind::FromAbove, Expression()};
  if (name == "from_below") return Direction{DirectionKind::FromBelow, Expression()};
  symmath::reject("direction desconhecida: " + std::string(name));
}

inline LimitStatus limit_status_by_name(std::string_view name) {
  if (name == "exists") return LimitStatus::Exists;
  if (name == "does_not_exist") return LimitStatus::DoesNotExist;
  if (name == "bounded") return LimitStatus::Bounded;
  if (name == "unknown") return LimitStatus::Unknown;
  symmath::reject("limit status desconhecido: " + std::string(name));
}

inline IntegrationStatus integration_status_by_name(std::string_view name) {
  if (name == "closed") return IntegrationStatus::Closed;
  if (name == "unresolved") return IntegrationStatus::Unresolved;
  if (name == "conditional") return IntegrationStatus::Conditional;
  if (name == "conditional_unchecked") return IntegrationStatus::ConditionalUnchecked;
  if (name == "principal_value_only") return IntegrationStatus::PrincipalValueOnly;
  if (name == "divergent") return IntegrationStatus::Divergent;
  if (name == "proven_non_elementary") return IntegrationStatus::ProvenNonElementary;
  if (name == "unevaluated") return IntegrationStatus::Unevaluated;
  symmath::reject("integration status desconhecido: " + std::string(name));
}

inline SolveStatus solve_status_by_name(std::string_view name) {
  if (name == "complete") return SolveStatus::Complete;
  if (name == "generic") return SolveStatus::Generic;
  if (name == "branch_limited") return SolveStatus::BranchLimited;
  if (name == "unknown") return SolveStatus::Unknown;
  symmath::reject("solve status desconhecido: " + std::string(name));
}

// [GATE-EXTERNAL-RETIRED] aqui morava aserialização JSON Lines (escape_json/json_object/
// json_str/entrada_json/esperado_json) usada pelo gate aposentado net_external_verify. Removida:
// os casos são julgados apenas dentro do processo (run_case abaixo).

struct CaseOutcome {
  bool pass = true;                // divergência motor×esperado (excluindo known-defect hits)
  bool known_defect_hit = false;   // motor falhou o esperado correto sob marca [KNOWN-DEFECT]
  bool gap = false;                // ausência legítima aceita via ausencia:true
  std::string engine;              // resumo compacto (log)
};

// Veredito de UM assert: passa, vira [KNOWN-DEFECT] visível, GAP de completude ou falha dura.
class CaseVerdict {
 public:
  CaseVerdict(const NetCase& net_case, CaseOutcome& outcome)
      : net_case_(net_case), outcome_(outcome) {}

  void operator()(bool condition, const std::string& description,
                  const std::function<bool()>& absent = nullptr) const {
    if (condition) { check(true, description); return; }
    if (!net_case_.meta.known_defect.empty()) {
      outcome_.known_defect_hit = true;
      outcome_.pass = false;
      std::cout << "  [KNOWN-DEFECT:" << net_case_.meta.known_defect << "] " << description << "\n"
                << "    valor correto documentado; valida externamente via "
                << net_case_.meta.verificador << "\n";
      return;
    }
    if (net_case_.meta.ausencia && absent && absent()) {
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

// --- handlers por categoria (funções pequenas; dispatch em run_case abaixo) ---------------

inline void handle_equivalence(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  const bool want_true = (c.categoria == "eq_true");
  const Expression lhs = parse_expression(c.lhs);
  const Expression rhs = parse_expression(c.rhs);
  const bool got = equivalent(lhs, rhs);
  out.engine = got ? "true" : "false";
  verdict(got == want_true,
          "equivalent(" + std::string(c.lhs) + ", " + std::string(c.rhs) + ") == "
              + (want_true ? "true" : "false")
              + (c.meta.nota.empty() ? "" : " — " + std::string(c.meta.nota)),
          [&got]() { return !got; });
}

inline void handle_eq_cond(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  // DUPLA obrigatória: sem hipótese RECUSA; com hipótese segue `proves_under_hypotheses`.
  const Expression lhs = parse_expression(c.lhs);
  const Expression rhs = parse_expression(c.rhs);
  const Assumptions hypotheses = parse_hypotheses(c.hypotheses);
  const bool without = equivalent(lhs, rhs);
  const bool with = equivalent(lhs, rhs, hypotheses);
  const bool want_with = c.proves_under_hypotheses;
  out.engine = std::string("sem_hyp=") + (without ? "true" : "false")
             + ",com_hyp=" + (with ? "true" : "false");
  verdict(!without, "COND sem hipotese recusa: " + std::string(c.lhs) + " vs " + std::string(c.rhs));
  verdict(with == want_with,
          std::string("COND com hipotese[") + std::string(c.hypotheses) + "] espera "
              + (want_with ? "PROVA" : "RECUSA honesta (gap ausencia documentado)") + ": "
              + std::string(c.lhs),
          [want_with, with]() { return !want_with && !with; });
}

inline void handle_rat_eq(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  // DEC-01(B): equivalência como função racional com domínio comum publicado.
  const Expression lhs = parse_expression(c.lhs);
  const Expression rhs = parse_expression(c.rhs);
  const Assumptions premises = c.premises.empty() ? Assumptions{} : parse_hypotheses(c.premises);
  const auto proof = rational_equivalent(lhs, rhs, premises);
  const auto want_proof = c.want_proof;
  out.engine = proof ? ("provada, condicoes=" + std::to_string(proof->conditions.size()))
                     : "sem prova (nullopt)";
  verdict(static_cast<bool>(proof) == want_proof,
          "rational_equivalent(" + std::string(c.lhs) + ", " + std::string(c.rhs)
              + ") prova == " + (want_proof ? "true" : "false"));
  if (!proof || c.contain_nonzero.empty()) return;
  const Expression guard = parse_expression(c.contain_nonzero);
  out.engine += ",guard=" + std::string(proof->conditions.has_nonzero(guard) ? "presente" : "AUSENTE");
  verdict(proof->conditions.has_nonzero(guard),
          "prova carrega condicao nonzero(" + std::string(c.contain_nonzero)
              + ") — domínio comum não descartável");
}

inline Expression parse_point(const std::string& point_text) {
  if (point_text.empty()) return Expression();
  if (point_text == "infinity+") return positive_infinity();
  if (point_text == "infinity-") return negative_infinity();
  return parse_expression(point_text);
}

inline void handle_limit(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  const Expression f = parse_expression(c.f);
  const LimitPoint lp{parse_expression(c.var), parse_point(std::string(c.point)),
                      parse_direction(c.direction)};
  const Assumptions assumptions = c.hypotheses.empty()
                                      ? Assumptions{} : parse_hypotheses(c.hypotheses);
  const LimitResult result = limit(f, lp, assumptions);
  const LimitStatus want_status = limit_status_by_name(c.want_status);
  out.engine = std::string("status=") + limit_status_name(result.status) + ",value=" + format(result.value);
  verdict(result.status == want_status,
          "limit status de " + std::string(c.f) + " == " + std::string(c.want_status)
              + " (obtido " + std::string(limit_status_name(result.status)) + ")",
          [&result]() { return result.status == LimitStatus::Unknown || result.value.is_null(); });
  if (want_status != LimitStatus::Exists || c.want_value.empty() || !result.resolved()) return;
  const Expression expected = parse_expression(c.want_value);
  out.engine += ",value_match=" + std::string(equivalent(result.value, expected) ? "true" : "false");
  verdict(equivalent(result.value, expected), "valor do limite ≡ " + std::string(c.want_value),
          [&result]() { return result.value.is_null(); });
}

inline void handle_integral(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  // [A3-unificacao] assumptions seguem o canal POSICIONAL (antes de options), nunca dentro dele.
  const Assumptions hypotheses =
      c.hypotheses.empty() ? Assumptions{} : parse_hypotheses(c.hypotheses);
  const IntegrationResult result = integrate_definite(
      parse_expression(c.f),
      IteratedRange{parse_expression(c.var), parse_expression(c.lo), parse_expression(c.hi)},
      hypotheses, options);
  const IntegrationStatus want_status = integration_status_by_name(c.want_status);
  out.engine = std::string("status=") + integration_status_name(result.status) + ",value=" + format(result.value);
  verdict(result.status == want_status,
          "integrate_definite status de " + std::string(c.f) + " [" + std::string(c.lo) + ","
              + std::string(c.hi) + "] == " + std::string(c.want_status) + " (obtido "
              + std::string(integration_status_name(result.status)) + ")",
          [&result]() {
            return result.status == IntegrationStatus::Unevaluated
                || result.status == IntegrationStatus::Unresolved || result.value.is_null();
          });
  if (want_status != IntegrationStatus::Closed || c.want_value.empty() || !result.resolved()) return;
  const Expression expected = parse_expression(c.want_value);
  out.engine += ",value_match=" + std::string(equivalent(result.value, expected) ? "true" : "false");
  verdict(equivalent(result.value, expected), "valor ≡ " + std::string(c.want_value),
          [&result]() { return result.value.is_null(); });
}

inline void handle_derivative(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  const Expression got = differentiate(parse_expression(c.f), parse_expression(c.var));
  out.engine = "d/dx=" + format(got);
  verdict(equivalent(got, parse_expression(c.want_value)),
          "d/dx(" + std::string(c.f) + ") ≡ " + std::string(c.want_value),
          [&got]() { return is_derivative_operator(got); });
}

inline void handle_taylor(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  if (c.order < 0) symmath::reject("taylor_eq sem 'order': " + std::string(c.id));
  const Expression got = normal_series(taylor(parse_expression(c.f), parse_expression(c.var), c.order));
  out.engine = "taylor=" + format(got);
  verdict(equivalent(got, parse_expression(c.want_value)),
          "taylor(" + std::string(c.f) + ", o" + std::to_string(c.order) + ") ≡ "
              + std::string(c.want_value),
          [&got]() { return got.is_null() || has_residual_term(got); });
}

// Soundness in-process onde FECHA: raízes que substituem em residual exatamente-zero.
// Resíduos paramétricos não fecham aqui: ficam REGISTRADOS no resumo do caso, nunca suprimidos.
inline void note_unclosed_residuals(const SolutionSet& result, const Expression& equation,
                                    const Expression& unk, std::string& engine) {
  for (const auto& solution : result.solutions) {
    for (const Replacement& replacement : solution) {
      if (replacement.from != unk) continue;
      const Expression residual = full_simplify(substitute(equation, {{unk, replacement.to}}));
      const bool zero = residual.type() == identity_of(NumericNodeType::Rational) && residual.rational_value().is_zero();
      if (!zero) engine += ";residuo_nao_fecha_interno=" + format(replacement.to);
    }
  }
}

inline void handle_solve(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  const Expression equation = parse_expression(c.eq);
  const Expression unk = parse_expression(c.unk);
  const Assumptions assumptions = c.hypotheses.empty()
                                      ? Assumptions{} : parse_hypotheses(c.hypotheses);
  const SolutionSet result = solve({cond_equal(equation, number(0))}, {unk}, assumptions);
  out.engine = std::string("status=") + solve_status_name(result.status)
             + ",roots=" + std::to_string(result.size());
  if (!c.want_status.empty()) {
    verdict(std::string(solve_status_name(result.status)) == c.want_status,
            "solve status == " + std::string(c.want_status) + " (obtido "
                + std::string(solve_status_name(result.status)) + ")");
  }
  if (c.want_count >= 0) {
    verdict(static_cast<long long>(result.size()) == c.want_count,
            "solve devolve " + std::to_string(c.want_count) + " raiz(es) (obtido "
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
  
    
  if (is_kind(e.type(), NumericNodeType::Rational)) { return eval_rational_atom(e);
    
  }
  else if (is_kind(e.type(), AlgebraicNodeType::Add)) {      return eval_sum(e);
    
  }
  else if (is_kind(e.type(), AlgebraicNodeType::Mul)) {      return eval_product(e);
    
  }
  else if (is_kind(e.type(), AlgebraicNodeType::Pow)) {      return eval_pow_integral(e);
    
  } else {                 return std::nullopt;
  
  }
}

// ALG-001: decomposição completa exige Q(x) + somas K_i/(x-r_i) — o esperado CORRETO é que
// apart(f) reproduza f em TODOS os pontos onde ambas estão definidas. Medido por avaliação
// racional exata própria (equivalent() sozinho não fecha somas de Pow⁻¹ hoje — medição @HEAD);
// conferência independente de alta precisão ficou no gate externo, aposentado por decisão do dono:
// a evidência in-process continua sendo a avaliação racional exata deste teste.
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
  const Expression original = parse_expression(c.expr);
  const Expression decomposed = apart(original);
  out.engine = "apart=" + format(decomposed);
  std::string note;
  const ApartPointVerdict points_verdict = apart_check(original, decomposed, note);
  if (points_verdict == ApartPointVerdict::Mismatched) out.engine += ";diverge:" + note;
  if (points_verdict == ApartPointVerdict::NoEvidence) {
    out.engine += ";sem_ponto_exato_fechou:fallback_equivalent";
    verdict(equivalent(decomposed, original),
            "apart(" + std::string(c.expr) + ") preserva a função original (Q(x) incluído)",
            [&decomposed]() { return decomposed.is_null(); });
    return;
  }
  verdict(points_verdict == ApartPointVerdict::Matched,
          "apart(" + std::string(c.expr) + ") preserva a função original em pontos exatos"
              + (note.empty() ? "" : " — diverge em " + note),
          [&decomposed]() { return decomposed.is_null(); });
}

// ALG-003: reescritas "identidades seguras" não podem quebrar contratos de domínio do núcleo:
// após transform, o par (original, resultado) tem de CONTINUAR equivalente segundo equivalent()
// (D01/D04/N1) OU a regra tem de se recusar com motivo estruturado.
inline void handle_rule_guard(const NetCase& c, const CaseVerdict& verdict, CaseOutcome& out) {
  const Expression original = parse_expression(c.expr);
  const RuleSet rules = algebraic_rules();
  const TransformResult result = transform(original, rules);
  out.engine = std::string("after=") + format(result.expression) + ",failed="
             + std::string(result.failed() ? "true" : "false")
             + ",aplicadas=" + std::to_string(result.applied.size());
  verdict(result.failed() || equivalent(original, result.expression),
          "reescrita preserva contrato de domínio: " + std::string(c.expr) + " → "
              + format(result.expression) + " continua equivalent() ao original (ou recusa nomeada)");
}

inline CaseOutcome run_case(const NetCase& net_case) {
  CaseOutcome outcome;
  group(std::string(net_case.id)
            + (net_case.meta.decisao.empty() ? "" : " [" + std::string(net_case.meta.decisao) + "]"));
  const CaseVerdict verdict(net_case, outcome);
  const S categoria = net_case.categoria;
  if (categoria == "eq_true" || categoria == "eq_false") handle_equivalence(net_case, verdict, outcome);
  else if (categoria == "eq_cond") handle_eq_cond(net_case, verdict, outcome);
  else if (categoria == "rat_eq") handle_rat_eq(net_case, verdict, outcome);
  else if (categoria == "limit") handle_limit(net_case, verdict, outcome);
  else if (categoria == "integral_definite") handle_integral(net_case, verdict, outcome);
  else if (categoria == "derivative_eq") handle_derivative(net_case, verdict, outcome);
  else if (categoria == "taylor_eq") handle_taylor(net_case, verdict, outcome);
  else if (categoria == "solve") handle_solve(net_case, verdict, outcome);
  else if (categoria == "apart_eq") handle_apart(net_case, verdict, outcome);
  else if (categoria == "rule_domain_guard") handle_rule_guard(net_case, verdict, outcome);
  else symmath::reject(std::string("case_runner: categoria desconhecida '") + std::string(categoria)
                       + "' no caso " + std::string(net_case.id));
  return outcome;
}

struct NetRunSummary {
  std::size_t total = 0;
  std::size_t hard_failures = 0;
  std::size_t known_defect_hits = 0;
  std::size_t gaps = 0;
  std::vector<std::string> known_defect_ids;
};

inline NetRunSummary tally(const NetRunSummary& base, const NetCase& net_case,
                           const CaseOutcome& outcome) {
  NetRunSummary summary = base;
  ++summary.total;
  if (!outcome.pass && net_case.meta.known_defect.empty()) ++summary.hard_failures;
  if (outcome.gap) ++summary.gaps;
  if (outcome.known_defect_hit) {
    ++summary.known_defect_hits;
    summary.known_defect_ids.push_back(std::string(net_case.id) + "→"
                                       + std::string(net_case.meta.known_defect));
  }
  return summary;
}

inline NetRunSummary print_summary(const NetRunSummary& summary, const std::string& family) {
  std::cout << "\nRESUMO " << family << ": " << summary.total << " casos, "
            << summary.hard_failures << " falha(s) dura(s), "
            << summary.known_defect_hits << " hit(s) [KNOWN-DEFECT], "
            << summary.gaps << " gap(s) de completude\n";
  for (const std::string& hit : summary.known_defect_ids) {
    std::cout << "  [KNOWN-DEFECT] " << hit << "\n";
  }
  return summary;
}

}  // namespace symmath::testing::net