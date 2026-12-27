// Operacoes vetoriais de calculo multivariado — implementacao. Ver o header
// include/symmath/calculus/vector_ops.hpp para as decisoes de design (N1/N2/N10 do doc de
// propostas). COSTURA PURA: toda aritmetica passa pelas maquinas vigentes (diff_core via
// differentiate*, substitute/n_evaluate, equivalent/expand, determinant Bareiss) — nada aqui
// redistribui produtos nem reescreve formas; o papel de normalizacao continua sendo do
// poly_canon (mesma nota MAT-NOTA registrada em matrix.cpp/vector_geometry.cpp).
#include "symmath/calculus/vector_ops.hpp"

#include <algorithm>
#include <string>

#include "internal/ast_args.hpp"
#include "calculus/diff_detail.hpp"          // classify_component_block (motivo tipado, item1)
#include "symmath/algebra/expand.hpp"        // expand — achata potencias antes da canonizacao
#include "symmath/algebra/trigonometric.hpp" // trig_reduce (L-COV: det J de polares r*sin²+r*cos² -> r)
#include "symmath/algebra/structural.hpp"    // substitute + n_evaluate (avaliacao local T02/COR-03)
#include "symmath/core/equivalence.hpp"      // equivalent — prova, nunca palpite
#include "symmath/core/index.hpp"            // span — menores-lideres por block()
#include "symmath/core/rational_value.hpp"   // Rational::sign/is_zero — decisao exata em Q
#include "symmath/core/trap.hpp"             // reject — entrada invalida e trap de plataforma
#include "symmath/linalg/eigen.hpp"         // eigensystem — assinatura de Indefinite (autovalores racionais)
#include "symmath/linalg/solve.hpp"          // determinant/Bareiss + LinalgOptions

namespace symmath {

namespace {

/**
 * @details Le das vars uma vez só: ordem inteira nao-negativa.
 * @return Vetor produzido pela operação.
 * @note Ordem negativa cai no reject nomeado das maes (differentiate); ordem fracionaria/simbolica é ausencia honesta do dominio das regras — aqui vira bloqueio nomeado do canal (componente), nunca crash silencioso.
 */
std::vector<DiffVar> normalized_vars(const std::vector<DiffVar>& vars) {
  return vars;
}

/**
 * @details [ONDA-1/LIB item3] Ordem do DiffVar precisa ser inteiro NÃO-NEGATIVO: zero é identidade legítima (∂⁰f = f, contrato do differentiate escalar), negativo/fracionário/simbólico/nulo/ fora-do-intervalo são entrada inválida.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Nas portas multivariadas isso vira RECUSA NOMEADA 'diff_order_not_positive_int' (canal Calculus×InvalidArgument) ANTES de alcançar o differentiate — o caso negativo não atravessa mais a borda como domain_error cru (as portas escalares mantêm o reject() original; medido RED em evidence/onda1_red_measure.txt).
 */
bool well_formed_order(const DiffVar& entry) {
  if (entry.variable.is_null() || entry.order.is_null()) return false;
  const auto order_value = entry.order.try_rational();
  if (!order_value || !order_value->is_integer()) return false;
  if (!order_value->numerator().fits_long_long()) return false;
  return order_value->sign() >= 0;
}

// Desfecho de UMA derivada de componente: valor (nulo quando bloqueado) + canal de
// diagnóstico (kind, motivo opcional, causa tipada).
struct DiffComponentOutcome {
  Expression value;
  FailureKind kind = FailureKind::None;
  const char* reason = nullptr;
  ComponentBlockCause cause = ComponentBlockCause::Unknown;
};

/**
 * @details D[e, vars] com motivo honesto.
 * @return DiffComponentOutcome produzido pela operação.
 * @note REGRA 4 da matriz normativa: calculus é família de CANAL TIPADO — a ausência genérica das regras NÃO nasce literal novo em NotSupported (pin OAD-103 em core_failure_matrix_test): reason permanece nullptr e o consumidor reporta por kind + block_cause (enum diagnóstico append-only — OAD-103 intacta).
 * Quando existe motivo próprio normatizado ('derivative_chain_undetermined', par
 * InvalidArgument precedentado por DIFF-OP), ele propaga COM o kind do seu par na norma.
 */
DiffComponentOutcome diff_component(const Expression& expression, const DiffVar& entry) {
  if (!well_formed_order(entry)) {
    // [item3] recusa nomeada da ORDEM antes de qualquer derivação (ordem negativa deixava
    // lançar domain_error; fracionária/simbólica sumia em ausência silenciosa — ambos medidos).
    return DiffComponentOutcome{Expression(), FailureKind::InvalidArgument,
                                "diff_order_not_positive_int", ComponentBlockCause::Unknown};
  }
  const auto diff = differentiate(expression, {entry});
  if (ok(diff) && !value_of(diff).is_null())
    return DiffComponentOutcome{value_of(diff), FailureKind::None, nullptr,
                                ComponentBlockCause::Unknown};
  const char* specific = nullptr;
  // Segunda passada diagnostica: só roda quando a primeira devolve ausência (custo zero
  // no caminho feliz — contrato C1, sem estado global).
  (void)differentiate_with_reason(expression, entry.variable, Assumptions{}, &specific);
  if (specific)
    return DiffComponentOutcome{Expression(), FailureKind::InvalidArgument, specific,
                                ComponentBlockCause::Unknown};
  // Canal tipado: ausência nomeada por kind, sem literal. [item1] motivo TIPADO estrutural
  // (floor/gamma ⇒ OutsideDerivationRules; |u| sem hipótese ⇒ SignHypothesisUndeclared) —
  // diagnostico append-only; o par family×kind NÃO muda.
  return DiffComponentOutcome{Expression(), FailureKind::NotSupported, nullptr,
                              classify_component_block(expression, entry.variable)};
}

/**
 * @details Campos lidos de um nó List OU de expressao escalar unica (vira lista-de-1).
 * @return Vetor produzido pela operação.
 * @note saida: false quando a entrada nao e List nem escalar coberto (caller decide a recusa).
 */
std::vector<Expression> field_elements(const Expression& field_or_list) {
  if (is_list(field_or_list)) return field_or_list.args();
  if (field_or_list.is_null()) return {};
  return {field_or_list};
}

// Hessiana no ponto: H[i][j] = ∂ⱼ(∂ᵢf) — diferenciacao APLICADA em sequencia (arvore
// avaliada, nao no sintetico), mesma convencao do mixed_partial aplicado das maes.
struct HessianOutcome {
  std::optional<Matrix> matrix;   // presente quando completo
  std::optional<std::size_t> blocked;
  FailureKind kind = FailureKind::None;
  const char* reason = nullptr;
  ComponentBlockCause cause = ComponentBlockCause::Unknown;
};

/**
 * @details Calcula as entradas da Hessiana por diferenciação aplicada em sequência, devolvendo a matriz quando completa ou o primeiro bloqueio.
 * @param f função escalar.
 * @param vars variáveis de diferenciação.
 * @return Matriz [i][j] = ∂ⱼ(∂ᵢf) com índice de bloqueio, falha e causa tipada quando houver bloqueio.
 */
HessianOutcome hessian_entries(const Expression& f, const std::vector<DiffVar>& vars) {
  const auto elements = normalized_vars(vars);
  std::vector<Vector> rows(elements.size());
  for (std::size_t i = 0; i < elements.size(); ++i) {
    Vector row(elements.size());
    for (std::size_t j = 0; j < elements.size(); ++j) {
      // ∂ⱼ aplicada duas vezes: primeiro ∂ᵢ, depois ∂ⱼ (ordem literal da linha/coluna).
      const auto fi = diff_component(f, elements[i]);
      if (fi.value.is_null())
        return HessianOutcome{std::nullopt, i * elements.size() + j, fi.kind, fi.reason, fi.cause};
      const auto fij = diff_component(fi.value, elements[j]);
      if (fij.value.is_null())
        return HessianOutcome{std::nullopt, i * elements.size() + j, fij.kind, fij.reason, fij.cause};
      row[j] = fij.value;
    }
    rows[i] = row;
  }
  return HessianOutcome{value_of(Matrix::from_rows(rows)), std::nullopt, FailureKind::None,
                        nullptr, ComponentBlockCause::Unknown};
}

/**
 * @details Menor-líder k-exato da matriz quadrada via Bareiss vigente (determinant()), lido como Rational EXATO. false quando qualquer entrada nao fecha em Q (simbolos opacos ao motor): ausencia de decisao — quem classifica trata como Unverified, jamais como sinal chutado.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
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

/**
 * @details Calcula o gradiente de uma função escalar em relação a variáveis dinâmicas, preservando o prefixo calculado até o primeiro bloqueio.
 * @param f função escalar.
 * @param vars variáveis de diferenciação.
 * @return Componentes calculados e, quando houver, índice bloqueado com falha e causa tipada.
 */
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
    const auto component = diff_component(f, entries[i]);
    if (component.value.is_null()) {
      result.blocked_at = i;
      result.failure = component.kind;
      result.reason = component.reason;
      result.block_cause = component.cause;   // [item1] canal tipado append-only (OAD-103 intacta)
      return result;   // prefixo calculado permanece (contrato DerivativeVectorResult)
    }
    result.components.push_back(component.value);
  }
  return result;
}

/**
 * @details Calcula a jacobiana de um campo (ou escalar) em relação a variáveis dinâmicas, devolvendo a matriz linha-major.
 * @param field_or_list campo como List de componentes ou escalar único.
 * @param vars variáveis de diferenciação.
 * @return Matriz J[i][j] = ∂ⱼFᵢ e, quando houver, a primeira linha bloqueada nomeada.
 */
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
      const auto entry = diff_component(fields[i], entries[j]);
      if (entry.value.is_null()) {
        result.blocked_row = i;
        result.failure = entry.kind;
        result.reason = entry.reason;
        result.block_cause = entry.cause;   // [item1] canal tipado append-only
        return result;
      }
      row[j] = entry.value;
    }
    rows[i] = row;
  }
  result.jacobian = value_of(Matrix::from_rows(rows));
  return result;
}

/**
 * @details Calcula a Hessiana de uma função escalar e verifica sua simetria par a par por expansão e equivalência.
 * @param f função escalar.
 * @param vars variáveis de diferenciação.
 * @return Hessiana e certeza VerifiedSymmetric somente sob prova, caso contrário ReportedUnverified.
 */
HessianResult hessian_impl(const Expression& f, const std::vector<DiffVar>& vars) {
  HessianResult result;
  if (vars.size() == 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "vector_ops_empty_vars";
    return result;
  }
  const auto hessian = hessian_entries(f, vars);
  if (!hessian.matrix) {
    result.failure = hessian.kind;
    result.reason = hessian.reason;   // canal tipado: pode ser nullptr sem literal novo (OAD-103)
    result.block_cause = hessian.cause;   // [item1] motivo estrutural append-only
    return result;
  }
  const Matrix& matrix = *hessian.matrix;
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

/**
 * @details Calcula a divergência de um campo vetorial como soma das derivadas diagonais, publicando o escalar como lista de um elemento.
 * @param field campo como List de componentes.
 * @param vars variáveis de diferenciação.
 * @return Lista com div F = Σ ∂ᵢFᵢ, ou recusa nomeada de entrada inválida/bloqueio.
 */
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
    const auto partial = diff_component(ast_arg_at(field, i), entries[i]);
    if (partial.value.is_null()) {
      outcome.failure = partial.kind;
      outcome.reason = partial.reason;
      outcome.block_cause = partial.cause;   // [item1] canal tipado append-only
      return outcome;
    }
    total = total.is_null() ? partial.value : make_add({total, partial.value});
  }
  outcome.value = {total};   // div publica ESCALAR como lista-de-1 (convenção do header)
  return outcome;
}

/**
 * @details Calcula o rotacional de um campo de três componentes por pares cíclicos de derivadas parciais.
 * @param field campo como List de três componentes.
 * @param vars exatamente três variáveis de diferenciação.
 * @return curl F com três componentes, ou recusa nomeada de entrada inválida/bloqueio.
 */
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
    const auto da = diff_component(ast_arg_at(field, pair.first), entries[pair.second]);
    if (da.value.is_null()) {
      outcome.failure = da.kind;
      outcome.reason = da.reason;
      outcome.block_cause = da.cause;   // [item1] canal tipado append-only
      return outcome;
    }
    const auto db = diff_component(ast_arg_at(field, pair.second), entries[pair.first]);
    if (db.value.is_null()) {
      outcome.failure = db.kind;
      outcome.reason = db.reason;
      outcome.block_cause = db.cause;   // [item1] canal tipado append-only
      return outcome;
    }
    outcome.value.push_back(make_add({da.value, make_mul({number(-1), db.value})}));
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

/**
 * @details Classifica um ponto crítico avaliando f(p), a Hessiana no ponto e os menores-líderes exatos, decidindo mínimo, máximo, ponto de sela, degenerado ou ausência.
 * @param f função escalar.
 * @param point ponto candidato, com dimensão igual ao número de variáveis.
 * @param vars variáveis de diferenciação.
 * @return Classe decidida, Hessiana no ponto para auditoria e ausência nomeada quando a decisão não é provável.
 */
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
  const auto hessian = hessian_entries(f, vars);
  if (hessian.matrix) {
    const Matrix& hessian_at_point = *hessian.matrix;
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
    const auto derivative = diff_component(f, entries[i]);
    if (derivative.value.is_null()) {
      report.klass = CriticalPointClass::Unverified;
      return report;
    }
    const Expression at_point = n_evaluate(substitute(derivative.value, replacements));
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

  if (!hessian.matrix) {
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

const char* definiteness_name(Definiteness kind) {
  switch (kind) {
    case Definiteness::PositiveDefinite: return "positive_definite";
    case Definiteness::NegativeDefinite: return "negative_definite";
    case Definiteness::PositiveSemidefinite: return "positive_semidefinite";
    case Definiteness::NegativeSemidefinite: return "negative_semidefinite";
    case Definiteness::Indefinite: return "indefinite";
    case Definiteness::Undecided: return "undecided";
  }
  return "?";
}

QuadraticFormReport classify_quadratic_form(const Matrix& a) {
  QuadraticFormReport report;
  if (a.rows() != a.cols() || a.rows() == 0) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = "quadratic_form_not_square";
    return report;
  }
  const long long n = a.rows();
  for (long long i = 1; i <= n; ++i)
    for (long long j = i + 1; j <= n; ++j)
      if (!equivalent(value_of(a.at(i, j)), value_of(a.at(j, i)))) {
        report.failure = FailureKind::InvalidArgument;
        report.reason = "quadratic_form_non_symmetric_input";
        return report;
      }
  // Menores-líderes: reutiliza leading_minor_rational (block + determinant Bareiss).
  std::vector<Rational> leading;
  for (long long k = 1; k <= n; ++k) {
    Rational minor;
    if (!leading_minor_rational(a, k, minor)) {
      report.reason = "quadratic_form_minor_undecided";
      return report;   // Undecided: menor não racional, sem palpite
    }
    leading.push_back(minor);
    report.leading_minors_ok.push_back(minor.sign());
  }
  bool all_positive = true;
  bool alternating = true;
  for (long long k = 1; k <= n; ++k) {
    const int actual = leading[static_cast<std::size_t>(k - 1)].sign();
    if (actual != 1) all_positive = false;
    if (actual != (k % 2 == 0 ? 1 : -1)) alternating = false;
  }
  if (all_positive) {
    report.kind = Definiteness::PositiveDefinite;
    report.signature_pos = n; report.signature_neg = 0;
    return report;
  }
  if (alternating) {
    report.kind = Definiteness::NegativeDefinite;
    report.signature_pos = 0; report.signature_neg = n;
    return report;
  }
  // Menor-líder nulo (ou sinal misto): todos os menores principais decidem PSD/NSD
  // (teorema: PSD iff todos os menores principais >= 0; NSD iff det_k tem sinal (-1)^k ou 0).
  bool psd = true, nsd = true;
  long long rank = 0;
  for (unsigned mask = 1; mask < (1u << static_cast<unsigned>(n)); ++mask) {
    std::vector<long long> rows, cols;
    for (long long i = 0; i < n; ++i)
      if (mask & (1u << static_cast<unsigned>(i))) { rows.push_back(i + 1); cols.push_back(i + 1); }
    std::vector<Vector> sub_rows;
    for (const long long row : rows) {
      Vector line;
      for (const long long col : cols) line.push_back(value_of(a.at(row, col)));
      sub_rows.push_back(std::move(line));
    }
    const auto sub = Matrix::from_rows(sub_rows);
    if (!ok(sub)) { report.reason = "quadratic_form_minor_undecided"; return report; }
    const DetResult det = determinant(value_of(sub));
    if (det.failure != FailureKind::None || det.value.is_null() || !det.value.try_rational()) {
      report.reason = "quadratic_form_minor_undecided";
      return report;
    }
    const Rational value = *det.value.try_rational();
    const long long k = static_cast<long long>(rows.size());
    if (!value.is_zero()) rank = std::max(rank, k);
    if (value.sign() < 0) psd = false;
    if (value.sign() != 0 && value.sign() != (k % 2 == 0 ? 1 : -1)) nsd = false;
  }
  if (psd) {
    report.kind = Definiteness::PositiveSemidefinite;
    report.signature_pos = rank; report.signature_neg = 0;
    return report;
  }
  if (nsd) {
    report.kind = Definiteness::NegativeSemidefinite;
    report.signature_pos = 0; report.signature_neg = rank;
    return report;
  }
  report.kind = Definiteness::Indefinite;
  // Assinatura por autovalores racionais quando disponíveis (eigensystem); senão -1 honesto.
  const EigenResult eigen = eigensystem(a);
  if (!eigen.failed()) {
    bool all_rational = true;
    long long pos = 0, neg = 0;
    for (const Eigenpair& pair : eigen.pairs) {
      const auto value = pair.value.try_rational();
      if (!value) { all_rational = false; break; }
      if (value->sign() > 0) pos += pair.algebraic_multiplicity;
      else if (value->sign() < 0) neg += pair.algebraic_multiplicity;
    }
    if (all_rational) { report.signature_pos = pos; report.signature_neg = neg; }
  }
  return report;
}

// --- L-COV: change_of_variables_2d / line_integral / green_theorem_2d ------------------------
namespace {

bool is_first_order_var(const DiffVar& entry) {
  if (entry.variable.is_null() || entry.order.is_null()) return false;
  const auto order = entry.order.try_rational();
  return order && order->is_integer() && order->numerator() == Integer{1} &&
         order->denominator() == Integer{1};
}

// base + (end - base) * s — interpolacao afim de um lado do retangulo (Green).
Expression affine_interp(const Expression& base, const Expression& end,
                         const Expression& parameter) {
  return make_add({base,
                   make_mul({make_add({end, make_mul({number(-1), base})}), parameter})});
}

}  // namespace

static ChangeOfVariables2dResult change_of_variables_2d_impl(
    const Expression& substitution, const std::vector<DiffVar>& vars) {
  ChangeOfVariables2dResult result;
  if (vars.size() != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "change_of_variables_needs_two_vars";
    return result;
  }
  if (!is_list(substitution) || ast_arg_count(substitution) != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "change_of_variables_needs_two_components";
    return result;
  }
  for (const DiffVar& entry : vars) {
    if (!is_first_order_var(entry)) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = "change_of_variables_needs_first_order_vars";
      return result;
    }
  }
  const std::vector<DiffVar> first_order{{vars[0].variable, number(1)},
                                         {vars[1].variable, number(1)}};
  const JacobianResult jac = jacobian(substitution, first_order);
  if (!jac.complete()) {
    result.failure = jac.failure;
    result.reason = jac.reason;
    return result;
  }
  const DetResult det = determinant(jac.jacobian);
  if (det.failure != FailureKind::None || det.value.is_null()) {
    result.failure = det.failure;
    return result;  // canal tipado: kind propaga sem literal novo
  }
  const Expression expanded = expand(det.value);
  // trig_reduce sobre expand (polares: r*sin²θ + r*cos²θ -> r) — adotado SO quando
  // equivalent() prova que a reducao preserva o valor; caso contrario fica expand.
  const Expression reduced = trig_reduce(expanded);
  const Expression signed_det = equivalent(reduced, expanded) ? reduced : expanded;
  result.det_jacobian = signed_det;
  if (equivalent(expand(signed_det), number(0))) {
    result.det_is_zero = true;
    result.failure = FailureKind::InvalidArgument;
    result.reason = "change_of_variables_singular_jacobian";  // Phi degenerada: recusada, nao |det|=0 silencioso
    return result;
  }
  if (const auto rat = signed_det.try_rational()) {
    result.abs_det_jacobian =
        rat->sign() < 0 ? rational(-rat->numerator(), rat->denominator())
                        : rational(rat->numerator(), rat->denominator());
    result.abs_decided = true;
  } else {
    result.abs_det_jacobian = make_fn(FnKind::Abs, {signed_det});  // sinal nao provado: formal, sinalizado
  }
  return result;
}

ChangeOfVariables2dResult change_of_variables_2d(
    const Expression& substitution, const std::initializer_list<DiffVar>& vars) {
  return change_of_variables_2d_impl(substitution, std::vector<DiffVar>(vars));
}
ChangeOfVariables2dResult change_of_variables_2d(
    const Expression& substitution, const std::vector<DiffVar>& vars) {
  return change_of_variables_2d_impl(substitution, vars);
}

LineIntegralResult line_integral(const Expression& field, const Expression& curve,
                                 const Expression& x, const Expression& y,
                                 const Expression& parameter, const Expression& lower,
                                 const Expression& upper) {
  LineIntegralResult result;
  if (x.is_null() || y.is_null() || parameter.is_null() || lower.is_null() ||
      upper.is_null() || expr_equal(x, y)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "line_integral_variable_null";
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 2 || !is_list(curve) ||
      ast_arg_count(curve) != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "line_integral_needs_two_components";
    return result;
  }
  const Expression curve_x = ast_arg_at(curve, 0);
  const Expression curve_y = ast_arg_at(curve, 1);
  const DiffComponentOutcome dx = diff_component(curve_x, DiffVar{parameter, number(1)});
  if (dx.value.is_null()) {
    result.failure = dx.kind;
    result.reason = dx.reason;
    return result;
  }
  const DiffComponentOutcome dy = diff_component(curve_y, DiffVar{parameter, number(1)});
  if (dy.value.is_null()) {
    result.failure = dy.kind;
    result.reason = dy.reason;
    return result;
  }
  const std::vector<Replacement> replacements{{x, curve_x}, {y, curve_y}};
  const Expression p_on_curve = substitute(ast_arg_at(field, 0), replacements);
  const Expression q_on_curve = substitute(ast_arg_at(field, 1), replacements);
  if (p_on_curve.is_null() || q_on_curve.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  result.integrand = make_add({make_mul({p_on_curve, dx.value}), make_mul({q_on_curve, dy.value})});
  result.integral = integrate_definite(result.integrand, IteratedRange{parameter, lower, upper});
  return result;
}

GreenTheoremResult green_theorem_2d(const Expression& field, const Expression& x,
                                    const Expression& y, const Expression& x0,
                                    const Expression& x1, const Expression& y0,
                                    const Expression& y1, const Expression& parameter) {
  GreenTheoremResult result;
  if (x.is_null() || y.is_null() || parameter.is_null() || expr_equal(x, y)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "line_integral_variable_null";
    return result;
  }
  if (x0.is_null() || x1.is_null() || y0.is_null() || y1.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "green_theorem_bound_null";
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = "line_integral_needs_two_components";
    return result;
  }
  const Expression curl = scalar_curl_2d(ast_arg_at(field, 0), ast_arg_at(field, 1), x, y);
  if (curl.is_null()) {
    result.failure = FailureKind::NotSupported;  // derivada fora das regras: ausencia, sem literal
    return result;
  }
  result.scalar_curl_value = curl;
  const IntegrationResult area = integrate_iterated(
      curl, std::vector<IteratedRange>{{x, x0, x1}, {y, y0, y1}});
  if (area.failure != FailureKind::None || area.value.is_null()) {
    result.failure = area.failure;
    return result;
  }
  result.area_integral = area.value;
  // Circulacao CCW sobre 4 lados interpolados, s in [0,1] (ordem: base, direita, topo, esquerda).
  const std::vector<Expression> sides{
      list({affine_interp(x0, x1, parameter), y0}),
      list({x1, affine_interp(y0, y1, parameter)}),
      list({affine_interp(x1, x0, parameter), y1}),
      list({x0, affine_interp(y1, y0, parameter)}),
  };
  Expression circulation;
  for (const Expression& side : sides) {
    const LineIntegralResult part =
        line_integral(field, side, x, y, parameter, number(0), number(1));
    if (!part.ok()) {
      result.failure = part.failure != FailureKind::None ? part.failure : part.integral.failure;
      result.reason = part.reason;
      return result;
    }
    circulation = circulation.is_null() ? part.integral.value
                                        : make_add({circulation, part.integral.value});
  }
  result.circulation = circulation;
  result.verified = equivalent(expand(result.area_integral), expand(circulation));
  return result;
}

}  // namespace symmath