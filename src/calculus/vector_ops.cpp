// Operacoes vetoriais de calculo multivariado — implementacao. Ver o header
// include/symmath/calculus/vector_ops.hpp para as decisoes de design (N1/N2/N10 do doc de
// propostas). COSTURA PURA: toda aritmetica passa pelas maquinas vigentes (diff_core via
// differentiate*, substitute/n_evaluate, equivalent/expand, determinant Bareiss) — nada aqui
// redistribui produtos nem reescreve formas; o papel de normalizacao continua sendo do
// poly_canon (mesma nota MAT-NOTA registrada em matrix.cpp/vector_geometry.cpp).
#include "symmath/calculus/vector_ops.hpp"

#include <string>

#include "internal/ast_args.hpp"
#include "calculus/diff_detail.hpp"          // classify_component_block (motivo tipado, item1)
#include "symmath/algebra/expand.hpp"        // expand — achata potencias antes da canonizacao
#include "symmath/algebra/structural.hpp"    // substitute + n_evaluate (avaliacao local T02/COR-03)
#include "symmath/core/equivalence.hpp"      // equivalent — prova, nunca palpite
#include "symmath/core/index.hpp"            // span — menores-lideres por block()
#include "symmath/core/rational_value.hpp"   // Rational::sign/is_zero — decisao exata em Q
#include "symmath/core/trap.hpp"             // reject — entrada invalida e trap de plataforma
#include "symmath/linalg/solve.hpp"          // determinant/Bareiss + LinalgOptions

namespace symmath {

namespace {

// Le das vars uma vez só: ordem inteira nao-negativa. Ordem negativa cai no reject nomeado
// das maes (differentiate); ordem fracionaria/simbolica é ausencia honesta do dominio das
// regras — aqui vira bloqueio nomeado do canal (componente), nunca crash silencioso.
std::vector<DiffVar> normalized_vars(const std::vector<DiffVar>& vars) {
  return vars;
}

// [ONDA-1/LIB item3] Ordem do DiffVar precisa ser inteiro NÃO-NEGATIVO: zero é identidade
// legítima (∂⁰f = f, contrato do differentiate escalar), negativo/fracionário/simbólico/nulo/
// fora-do-intervalo são entrada inválida. Nas portas multivariadas isso vira RECUSA NOMEADA
// 'diff_order_not_positive_int' (canal Calculus×InvalidArgument) ANTES de alcançar o
// differentiate — o caso negativo não atravessa mais a borda como domain_error cru (as portas
// escalares mantêm o reject() original; medido RED em evidence/onda1_red_measure.txt).
bool well_formed_order(const DiffVar& entry) {
  if (entry.variable.is_null() || entry.order.is_null()) return false;
  const auto order_value = entry.order.try_rational();
  if (!order_value || !order_value->is_integer()) return false;
  if (!order_value->numerator().fits_long_long()) return false;
  return order_value->sign() >= 0;
}

// D[e, vars] com motivo honesto: null => (ausência, kind, motivo opcional, causa tipada).
// REGRA 4 da matriz normativa: calculus é família de CANAL TIPADO — a ausência genérica das
// regras NÃO nasce literal novo em NotSupported (pin OAD-103 em core_failure_matrix_test):
// reason permanece nullptr e o consumidor reporta por kind + block_cause (enum diagnóstico
// append-only — OAD-103 intacta). Quando existe motivo próprio normatizado
// ('derivative_chain_undetermined', par InvalidArgument precedentado por DIFF-OP), ele propaga
// COM o kind do seu par na norma.
Expression diff_component(const Expression& expression, const DiffVar& entry,
                          FailureKind& kind, const char** reason,
                          ComponentBlockCause* cause) {
  if (!well_formed_order(entry)) {
    // [item3] recusa nomeada da ORDEM antes de qualquer derivação (ordem negativa deixava
    // lançar domain_error; fracionária/simbólica sumia em ausência silenciosa — ambos medidos).
    kind = FailureKind::InvalidArgument;
    *reason = "diff_order_not_positive_int";
    return Expression();
  }
  const auto diff = differentiate(expression, {entry});
  if (ok(diff) && !value_of(diff).is_null()) return value_of(diff);
  const char* specific = nullptr;
  // Segunda passada diagnostica: só roda quando a primeira devolve ausência (custo zero
  // no caminho feliz — contrato C1, sem estado global).
  (void)differentiate_with_reason(expression, entry.variable, Assumptions{}, &specific);
  if (specific) {
    kind = FailureKind::InvalidArgument;   // par (family, kind) já normatizado p/ este literal
    *reason = specific;
  } else {
    kind = FailureKind::NotSupported;      // canal tipado: ausência nomeada por.kind, sem literal
    *reason = nullptr;
    // [item1] motivo TIPADO estrutural (floor/gamma ⇒ OutsideDerivationRules; |u| sem hipótese
    // ⇒ SignHypothesisUndeclared) — diagnostico append-only; o par family×kind NÃO muda.
    *cause = classify_component_block(expression, entry.variable);
  }
  return Expression();
}

// Campos lidos de um nó List OU de expressao escalar unica (vira lista-de-1).
// saida: false quando a entrada nao e List nem escalar coberto (caller decide a recusa).
std::vector<Expression> field_elements(const Expression& field_or_list) {
  if (is_list(field_or_list)) return field_or_list.args();
  if (field_or_list.is_null()) return {};
  return {field_or_list};
}

// Hessiana no ponto: H[i][j] = ∂ⱼ(∂ᵢf) — diferenciacao APLICADA em sequencia (arvore
// avaliada, nao no sintetico), mesma convencao do mixed_partial aplicado das maes.
bool hessian_entries(const Expression& f, const std::vector<DiffVar>& vars, Matrix& out,
                     std::optional<std::size_t>& blocked, FailureKind& kind, const char** reason,
                     ComponentBlockCause* cause) {
  const auto elements = normalized_vars(vars);
  std::vector<Vector> rows(elements.size());
  for (std::size_t i = 0; i < elements.size(); ++i) {
    Vector row(elements.size());
    for (std::size_t j = 0; j < elements.size(); ++j) {
      // ∂ⱼ aplicada duas vezes: primeiro ∂ᵢ, depois ∂ⱼ (ordem literal da linha/coluna).
      const char* reason_i = nullptr;
      ComponentBlockCause cause_i = ComponentBlockCause::Unknown;
      const Expression fi = diff_component(f, elements[i], kind, &reason_i, &cause_i);
      if (fi.is_null()) {
        blocked = i * elements.size() + j;
        *reason = reason_i;
        *cause = cause_i;
        return false;
      }
      const char* reason_j = nullptr;
      ComponentBlockCause cause_j = ComponentBlockCause::Unknown;
      const Expression fij = diff_component(fi, elements[j], kind, &reason_j, &cause_j);
      if (fij.is_null()) {
        blocked = i * elements.size() + j;
        *reason = reason_j;
        *cause = cause_j;
        return false;
      }
      row[j] = fij;
    }
    rows[i] = row;
  }
  out = value_of(Matrix::from_rows(rows));
  return true;
}

// Menor-líder k-exato da matriz quadrada via Bareiss vigente (determinant()), lido como
// Rational EXATO. false quando qualquer entrada nao fecha em Q (simbolos opacos ao motor):
// ausencia de decisao — quem classifica trata como Unverified, jamais como sinal chutado.
bool leading_minor_rational(const Matrix& m, long long k, Rational& minor) {
  const Matrix sub = value_of(m.block(span(1, k), span(1, k)));
  const DetResult det = determinant(sub);
  if (det.failure != FailureKind::None || det.value.is_null()) return false;
  const auto value = det.value.try_rational();
  if (!value) return false;
  minor = *value;
  return true;
}

}  // namespace

const char* hessian_certainty_name(HessianCertainty certainty) {
  switch (certainty) {
    case HessianCertainty::VerifiedSymmetric: return "verified_symmetric";
    case HessianCertainty::ReportedUnverified: return "reported_unverified";
  }
  return "?";
}

// Implementacoes compartilhadas pelas DUAS portas publicas (initializer_list e vector) de cada
// operacao: um unico corpo, sem segunda verdade semantica.
namespace {

GradientResult gradient_impl(const Expression& f, const std::vector<DiffVar>& vars) {
  GradientResult result;
  if (vars.size() == 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "vector_ops_empty_vars";
    return result;
  }
  if (f.is_null() || is_list(f)) {
    // gradiente é de ESCALAR: List/nulo recebido aqui é confusão de chamada
    // (grad([x,y],[x]) do plano de testes N1.5) — recusa nomeada, nunca resultado mudo.
    result.failure = FailureKind::InvalidArgument;
    result.reason = "vector_field_not_a_list";
    return result;
  }
  const auto entries = normalized_vars(vars);
  for (std::size_t i = 0; i < entries.size(); ++i) {
    FailureKind kind = FailureKind::NotSupported;
    const char* reason = nullptr;
    ComponentBlockCause cause = ComponentBlockCause::Unknown;
    const Expression component = diff_component(f, entries[i], kind, &reason, &cause);
    if (component.is_null()) {
      result.blocked_at = i;
      result.failure = kind;
      result.reason = reason;
      result.block_cause = cause;   // [item1] canal tipado append-only (OAD-103 intacta)
      return result;   // prefixo calculado permanece (contrato DerivativeVectorResult)
    }
    result.components.push_back(component);
  }
  return result;
}

JacobianResult jacobian_impl(const Expression& field_or_list, const std::vector<DiffVar>& vars) {
  JacobianResult result;
  if (vars.size() == 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "vector_ops_empty_vars";
    return result;
  }
  const bool was_list = is_list(field_or_list);
  (void)was_list;   // escalar unico vira linha unica por convencao declarada no header
  const auto fields = field_elements(field_or_list);
  if (fields.empty()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "vector_field_not_a_list";
    return result;
  }
  const auto entries = normalized_vars(vars);
  std::vector<Vector> rows(fields.size());
  for (std::size_t i = 0; i < fields.size(); ++i) {
    Vector row(entries.size());
    for (std::size_t j = 0; j < entries.size(); ++j) {
      FailureKind kind = FailureKind::NotSupported;
      const char* reason = nullptr;
      ComponentBlockCause cause = ComponentBlockCause::Unknown;
      const Expression entry = diff_component(fields[i], entries[j], kind, &reason, &cause);
      if (entry.is_null()) {
        result.blocked_row = i;
        result.failure = kind;
        result.reason = reason;
        result.block_cause = cause;   // [item1] canal tipado append-only
        return result;
      }
      row[j] = entry;
    }
    rows[i] = row;
  }
  result.jacobian = value_of(Matrix::from_rows(rows));
  return result;
}

HessianResult hessian_impl(const Expression& f, const std::vector<DiffVar>& vars) {
  HessianResult result;
  if (vars.size() == 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "vector_ops_empty_vars";
    return result;
  }
  std::optional<std::size_t> blocked;
  Matrix matrix;
  FailureKind kind = FailureKind::NotSupported;
  const char* block_reason = nullptr;
  ComponentBlockCause block_cause = ComponentBlockCause::Unknown;
  if (!hessian_entries(f, vars, matrix, blocked, kind, &block_reason, &block_cause)) {
    result.failure = kind;
    result.reason = block_reason;   // canal tipado: pode ser nullptr sem literal novo (OAD-103)
    result.block_cause = block_cause;   // [item1] motivo estrutural append-only
    return result;
  }
  result.hessian = matrix;
  // Schwarz VISÍVEL: prova par a par por expand+equivalent (molde parity.hpp). Falha de prova
  // presented, jamais silenciada — pin Ex 6.7 vive deste caminho honesto.
  bool symmetric = true;
  const long long n = matrix.rows();
  for (long long i = 1; i <= n && symmetric; ++i) {
    for (long long j = i + 1; j <= n; ++j) {
      const Expression left = expand(value_of(matrix.at(i, j)));
      const Expression right = expand(value_of(matrix.at(j, i)));
      if (!equivalent(left, right)) {
        symmetric = false;
        break;
      }
    }
  }
  if (symmetric) {
    result.certainty = HessianCertainty::VerifiedSymmetric;
  } else {
    result.certainty = HessianCertainty::ReportedUnverified;
    result.reason = "hessian_symmetry_unchecked";   // marcador estrutural, failure=None
  }
  return result;
}

VectorFieldOutcome divergence_impl(const Expression& field, const std::vector<DiffVar>& vars) {
  VectorFieldOutcome outcome;
  if (vars.size() == 0) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = "vector_ops_empty_vars";
    return outcome;
  }
  if (!is_list(field)) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = "vector_field_not_a_list";
    return outcome;
  }
  const auto entries = normalized_vars(vars);
  if (ast_arg_count(field) != entries.size()) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = "vector_field_length_mismatch";
    return outcome;
  }
  Expression total;
  for (std::size_t i = 0; i < ast_arg_count(field); ++i) {
    FailureKind kind = FailureKind::NotSupported;
    const char* reason = nullptr;
    ComponentBlockCause cause = ComponentBlockCause::Unknown;
    const Expression partial = diff_component(ast_arg_at(field, i), entries[i], kind, &reason, &cause);
    if (partial.is_null()) {
      outcome.failure = kind;
      outcome.reason = reason;
      outcome.block_cause = cause;   // [item1] canal tipado append-only
      return outcome;
    }
    total = total.is_null() ? partial : make_add({total, partial});
  }
  outcome.value = {total};   // div publica ESCALAR como lista-de-1 (convenção do header)
  return outcome;
}

VectorFieldOutcome curl_impl(const Expression& field, const std::vector<DiffVar>& vars) {
  VectorFieldOutcome outcome;
  if (vars.size() == 0) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = "vector_ops_empty_vars";
    return outcome;
  }
  const auto entries = normalized_vars(vars);
  if (entries.size() != 3) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = "curl_needs_3_vars";
    return outcome;
  }
  if (!is_list(field)) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = "vector_field_not_a_list";
    return outcome;
  }
  if (ast_arg_count(field) != 3) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = "vector_field_not_a_list";
    return outcome;
  }
  // curl F = (∂ᵧF_z−∂_zFᵧ, ∂_zFₓ−∂ₓF_z, ∂ₓFᵧ−∂ᵧFₓ): para o par (a,b), componente =
  // ∂_{var_b} F_a − ∂_{var_a} F_b — pares ciclicos (z,y),(x,z),(y,x) na ordem literal.
  static const std::pair<std::size_t, std::size_t> kPairs[3] = {{2, 1}, {0, 2}, {1, 0}};
  for (const auto& pair : kPairs) {
    FailureKind kind_a = FailureKind::NotSupported;
    const char* reason_a = nullptr;
    ComponentBlockCause cause_a = ComponentBlockCause::Unknown;
    const Expression da = diff_component(ast_arg_at(field, pair.first), entries[pair.second], kind_a, &reason_a, &cause_a);
    if (da.is_null()) {
      outcome.failure = kind_a;
      outcome.reason = reason_a;
      outcome.block_cause = cause_a;   // [item1] canal tipado append-only
      return outcome;
    }
    FailureKind kind_b = FailureKind::NotSupported;
    const char* reason_b = nullptr;
    ComponentBlockCause cause_b = ComponentBlockCause::Unknown;
    const Expression db = diff_component(ast_arg_at(field, pair.second), entries[pair.first], kind_b, &reason_b, &cause_b);
    if (db.is_null()) {
      outcome.failure = kind_b;
      outcome.reason = reason_b;
      outcome.block_cause = cause_b;   // [item1] canal tipado append-only
      return outcome;
    }
    outcome.value.push_back(make_add({da, make_mul({number(-1), db})}));
  }
  return outcome;
}

}  // namespace

Expression scalar_curl_2d(const Expression& p, const Expression& q,
                          const Expression& x, const Expression& y) {
  // ∂ₓq − ∂ᵧp — composição pura; ausência em qualquer derivada contamina o TODO (nunca parte).
  const Expression dq_dx = differentiate(q, x);
  const Expression dp_dy = differentiate(p, y);
  if (dq_dx.is_null() || dp_dy.is_null()) return Expression();
  return make_add({dq_dx, make_mul({number(-1), dp_dy})});
}

const char* critical_point_class_name(CriticalPointClass klass) {
  switch (klass) {
    case CriticalPointClass::StrictMin: return "strict_min";
    case CriticalPointClass::StrictMax: return "strict_max";
    case CriticalPointClass::Saddle: return "saddle";
    case CriticalPointClass::Degenerate: return "degenerate";
    case CriticalPointClass::NotACriticalPoint: return "not_a_critical_point";
    case CriticalPointClass::Unverified: return "unverified";
  }
  return "?";
}

namespace {

CriticalPointReport classify_critical_point_impl(const Expression& f, const Vector& point,
                                                const std::vector<DiffVar>& vars) {
  CriticalPointReport report;
  const auto entries = normalized_vars(vars);
  if (entries.empty()) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "classify_critical_point: vars vazias";
    return report;
  }
  if (point.size() != entries.size()) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "classify_critical_point: dimensao do ponto != numero de variaveis";
    return report;
  }
  // Substituicao SIMULTÂNEA (finding F8): x->px e y->py de uma vez, sem reação em corrente.
  std::vector<Replacement> replacements;
  for (std::size_t i = 0; i < entries.size(); ++i) {
    replacements.push_back(Replacement{entries[i].variable, point[i]});
  }
  // f(p) avaliável: n_evaluate reduz o que for exatamente avaliável e preserva o restante.
  const Expression value = n_evaluate(substitute(f, replacements));
  report.value_at_point = value.is_null() ? Expression() : value;

  // Hessiana no ponto (auditoria pública mesmo sob Unverified/Degenerate).
  Matrix hessian_at_point;
  std::optional<std::size_t> blocked;
  FailureKind hessian_kind = FailureKind::NotSupported;
  const char* hessian_reason = nullptr;
  ComponentBlockCause hessian_cause = ComponentBlockCause::Unknown;   // [item1] não publicado aqui
  const bool hessian_ok = hessian_entries(f, vars, hessian_at_point, blocked, hessian_kind,
                                            &hessian_reason, &hessian_cause);
  if (hessian_ok) {
    // Avaliação pontual da árvore hessiana (linhas × colunas, ordem determinística).
    std::vector<Vector> rows(hessian_at_point.rows());
    for (long long i = 1; i <= hessian_at_point.rows(); ++i) {
      for (long long j = 1; j <= hessian_at_point.cols(); ++j) {
        rows[i - 1].push_back(n_evaluate(substitute(value_of(hessian_at_point.at(i, j)), replacements)));
      }
    }
    report.hessian_at_point = value_of(Matrix::from_rows(rows));
  }

  // ∇f(p)=0 por componente com DECISAO EXATA quando o ponto reduz:
  //   * racional nao-zero PROVADO ⇒ NotACriticalPoint (aritmética Q exata, sem palpite);
  //   * racional zero ⇒ critico neste componente, segue;
  //   * resíduo não-reducível/nulo (polo na origem, forma fora das regras) ⇒ Unverified —
  //     Ausência de decisão NÃO vira "não é crítico" (pin Ex 6.7 @0 medido no probe: o
  //     numerador simbólico contém pow(0,-1); o ponto TRUE é crítico, mas este caminho não prova).
  for (std::size_t i = 0; i < entries.size(); ++i) {
    FailureKind kind = FailureKind::NotSupported;
    const char* reason = nullptr;
    ComponentBlockCause cause = ComponentBlockCause::Unknown;   // classificador não expõe causa
    const Expression derivative = diff_component(f, entries[i], kind, &reason, &cause);
    if (derivative.is_null()) {
      report.klass = CriticalPointClass::Unverified;
      return report;
    }
    const Expression at_point = n_evaluate(substitute(derivative, replacements));
    if (!at_point.is_null()) {
      const std::optional<Rational> decided = at_point.try_rational();
      if (decided) {
        if (!decided->is_zero()) {
          report.klass = CriticalPointClass::NotACriticalPoint;
          return report;
        }
        continue;   // zero EXATO: componente crítico decidido, segue o próximo
      }
    }
    if (at_point.is_null() || !equivalent(at_point, number(0))) {
      report.klass = CriticalPointClass::Unverified;   // nem prova de zero, nem refutação
      return report;
    }
    // equivalent() PROVOU zero neste componente: continua.
  }

  if (!hessian_ok) {
    report.klass = CriticalPointClass::Unverified;   // componentes fora das regras: honestidade
    return report;
  }

  // Menores-líderes em aritmética Q exata (Bareiss vigente): Sylvester decidida por SINAL de
  // racional — sem epsilon, sem palpite. Símbolos opacos ⇒ Unverified (critério 7).
  const long long n = report.hessian_at_point.rows();
  std::vector<Rational> minors;
  minors.reserve(static_cast<std::size_t>(n));
  for (long long k = 1; k <= n; ++k) {
    Rational minor;
    if (!leading_minor_rational(report.hessian_at_point, k, minor)) {
      report.klass = CriticalPointClass::Unverified;
      return report;
    }
    minors.push_back(minor);
  }

  bool all_positive = true;
  // Negativa-definida (StrictMax): sinais alternados COMEÇANDO POR NEGATIVO — menor k com
  // sinal (-1)^k positivo (k=1 negativo, k=2 positivo, …). Bug RED medido no probe antes do
  // pin: fórmula trocada classificava diag(-6,-6) como saddle em vez de strict_max (Ex 7.3).
  bool alternating = true;
  for (long long k = 1; k <= n; ++k) {
    const int expected = (k % 2 == 0) ? 1 : -1;
    const int actual = minors[static_cast<std::size_t>(k - 1)].sign();
    if (actual != 1) all_positive = false;
    if (actual != expected) alternating = false;
  }
  if (all_positive) {
    report.klass = CriticalPointClass::StrictMin;
  } else if (alternating) {
    report.klass = CriticalPointClass::StrictMax;
  } else if (minors.back().is_zero()) {
    // Menor-líder final (det) nulo ⇒ teste quadrático NÃO DECIDE ("lines are not enough":
    // x⁴+y⁴ vs −x⁴−y⁴ vs x⁴−y⁴ compartilham H=0 — pin do trio nos testes).
    report.klass = CriticalPointClass::Degenerate;
  } else {
    report.klass = CriticalPointClass::Saddle;
  }
  return report;
}

}  // namespace

// Portas publicas: initializer_list (forma literal pequena da spec N1/N2/N10) e vector
// (variaveis dinamicas) — mesmo corpo por operacao, nenhuma diferenca semantica entre elas.
GradientResult gradient(const Expression& f, const std::initializer_list<DiffVar>& vars) {
  return gradient_impl(f, std::vector<DiffVar>(vars));
}
GradientResult gradient(const Expression& f, const std::vector<DiffVar>& vars) {
  return gradient_impl(f, vars);
}
JacobianResult jacobian(const Expression& field_or_list, const std::initializer_list<DiffVar>& vars) {
  return jacobian_impl(field_or_list, std::vector<DiffVar>(vars));
}
JacobianResult jacobian(const Expression& field_or_list, const std::vector<DiffVar>& vars) {
  return jacobian_impl(field_or_list, vars);
}
HessianResult hessian(const Expression& f, const std::initializer_list<DiffVar>& vars) {
  return hessian_impl(f, std::vector<DiffVar>(vars));
}
HessianResult hessian(const Expression& f, const std::vector<DiffVar>& vars) {
  return hessian_impl(f, vars);
}
VectorFieldOutcome divergence(const Expression& field, const std::initializer_list<DiffVar>& vars) {
  return divergence_impl(field, std::vector<DiffVar>(vars));
}
VectorFieldOutcome divergence(const Expression& field, const std::vector<DiffVar>& vars) {
  return divergence_impl(field, vars);
}
VectorFieldOutcome curl(const Expression& field, const std::initializer_list<DiffVar>& vars) {
  return curl_impl(field, std::vector<DiffVar>(vars));
}
VectorFieldOutcome curl(const Expression& field, const std::vector<DiffVar>& vars) {
  return curl_impl(field, vars);
}
CriticalPointReport classify_critical_point(const Expression& f, const Vector& point,
                                            const std::initializer_list<DiffVar>& vars) {
  return classify_critical_point_impl(f, point, std::vector<DiffVar>(vars));
}
CriticalPointReport classify_critical_point(const Expression& f, const Vector& point,
                                            const std::vector<DiffVar>& vars) {
  return classify_critical_point_impl(f, point, vars);
}

}  // namespace symmath