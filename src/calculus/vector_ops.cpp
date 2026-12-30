// Operacoes vetoriais de calculo multivariado — implementacao. Ver o header
// include/symmath/calculus/vector_ops.hpp para as decisoes de design (N1/N2/N10 do doc de
// propostas). COSTURA PURA: toda aritmetica passa pelas maquinas vigentes (diff_core via
// differentiate*, substitute/n_evaluate, equivalent/expand, determinant Bareiss) — nada aqui
// redistribui produtos nem reescreve formas; o papel de normalizacao continua sendo do
// poly_canon (mesma nota MAT-NOTA registrada em matrix.cpp/vector_geometry.cpp).
#include "symmath/calculus/vector_ops.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"            // canon_rat_* — aritmetica canonica em Q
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
#include "symmath/solver/solve.hpp"          // solve_one — eliminacao univariada exata (Lagrange quadratico)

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
  FailureDetail reason = FailureDetail::None;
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
                                FailureDetail::DiffOrderNotPositiveInt, ComponentBlockCause::Unknown};
  }
  const auto diff = differentiate(expression, {entry});
  if (ok(diff) && !value_of(diff).is_null())
    return DiffComponentOutcome{value_of(diff), FailureKind::None, FailureDetail::None,
                                ComponentBlockCause::Unknown};
  FailureDetail specific = FailureDetail::None;
  // Segunda passada diagnostica: só roda quando a primeira devolve ausência (custo zero
  // no caminho feliz — contrato C1, sem estado global).
  (void)differentiate_with_reason(expression, entry.variable, Assumptions{}, &specific);
  if (specific != FailureDetail::None)
    return DiffComponentOutcome{Expression(), FailureKind::InvalidArgument, specific,
                                ComponentBlockCause::Unknown};
  // Canal tipado: ausência nomeada por kind, sem literal. [item1] motivo TIPADO estrutural
  // (floor/gamma ⇒ OutsideDerivationRules; |u| sem hipótese ⇒ SignHypothesisUndeclared) —
  // diagnostico append-only; o par family×kind NÃO muda.
  return DiffComponentOutcome{Expression(), FailureKind::NotSupported, FailureDetail::None,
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
  FailureDetail reason = FailureDetail::None;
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
                        FailureDetail::None, ComponentBlockCause::Unknown};
}

/**
 * @details Menor-líder k-exato da matriz quadrada via Bareiss vigente (determinant()), lido como Rational EXATO. std::nullopt quando qualquer entrada nao fecha em Q (simbolos opacos ao motor): ausencia de decisao — quem classifica trata como Unverified, jamais como sinal chutado.
 * @return Menor-líder como Rational quando decidível em Q; std::nullopt caso contrário.
 */
std::optional<Rational> leading_minor_rational(const Matrix& m, long long k) {
  const Matrix sub = value_of(m.block(span(1, k), span(1, k)));
  const DetResult det = determinant(sub);
  if (det.failure != FailureKind::None || det.value.is_null()) return std::nullopt;
  return det.value.try_rational();
}

}  // namespace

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
    result.reason = FailureDetail::VectorOpsEmptyVars;
    return result;
  }
  if (f.is_null() || is_list(f)) {
    // gradiente é de ESCALAR: List/nulo recebido aqui é confusão de chamada
    // (grad([x,y],[x]) do plano de testes N1.5) — recusa nomeada, nunca resultado mudo.
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::VectorFieldNotAList;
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
    result.reason = FailureDetail::VectorOpsEmptyVars;
    return result;
  }
  const bool was_list = is_list(field_or_list);
  (void)was_list;   // escalar unico vira linha unica por convencao declarada no header
  const auto fields = field_elements(field_or_list);
  if (fields.empty()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::VectorFieldNotAList;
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
    result.reason = FailureDetail::VectorOpsEmptyVars;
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
    result.reason = FailureDetail::HessianSymmetryUnchecked;   // marcador estrutural, failure=None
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
    outcome.reason = FailureDetail::VectorOpsEmptyVars;
    return outcome;
  }
  if (!is_list(field)) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::VectorFieldNotAList;
    return outcome;
  }
  const auto entries = normalized_vars(vars);
  if (ast_arg_count(field) != entries.size()) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::VectorFieldLengthMismatch;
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
    outcome.reason = FailureDetail::VectorOpsEmptyVars;
    return outcome;
  }
  const auto entries = normalized_vars(vars);
  if (entries.size() != 3) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::CurlNeeds3Vars;
    return outcome;
  }
  if (!is_list(field)) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::VectorFieldNotAList;
    return outcome;
  }
  if (ast_arg_count(field) != 3) {
    outcome.failure = FailureKind::InvalidArgument;
    outcome.reason = FailureDetail::VectorFieldNotAList;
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

Result<Expression> scalar_curl_2d_checked(const Expression& p, const Expression& q,
                                          const Expression& x, const Expression& y) {
  const Expression dq_dx = differentiate(q, x);
  const Expression dp_dy = differentiate(p, y);
  if (dq_dx.is_null() || dp_dy.is_null())
    return Error{FailureKind::NotSupported, FailureDetail::DifferentiateOutsideRules};
  return make_add({dq_dx, make_mul({number(-1), dp_dy})});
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
    report.reason = FailureDetail::ClassifyCriticalPointVarsVazias;
    return report;
  }
  if (point.size() != entries.size()) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = FailureDetail::ClassifyCriticalPointDimensaoDoPontoNumeroDeVariaveis;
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
    const auto minor = leading_minor_rational(report.hessian_at_point, k);
    if (!minor) {
      report.klass = CriticalPointClass::Unverified;
      return report;
    }
    minors.push_back(*minor);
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

QuadraticFormReport classify_quadratic_form(const Matrix& a) {
  QuadraticFormReport report;
  if (a.rows() != a.cols() || a.rows() == 0) {
    report.failure = FailureKind::InvalidArgument;
    report.reason = FailureDetail::QuadraticFormNotSquare;
    return report;
  }
  const long long n = a.rows();
  for (long long i = 1; i <= n; ++i)
    for (long long j = i + 1; j <= n; ++j)
      if (!equivalent(value_of(a.at(i, j)), value_of(a.at(j, i)))) {
        report.failure = FailureKind::InvalidArgument;
        report.reason = FailureDetail::QuadraticFormNonSymmetricInput;
        return report;
      }
  // Menores-líderes: reutiliza leading_minor_rational (block + determinant Bareiss).
  std::vector<Rational> leading;
  for (long long k = 1; k <= n; ++k) {
    const auto minor = leading_minor_rational(a, k);
    if (!minor) {
      report.reason = FailureDetail::QuadraticFormMinorUndecided;
      return report;   // Undecided: menor não racional, sem palpite
    }
    leading.push_back(*minor);
    report.leading_minors_ok.push_back(minor->sign());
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
  // REVIEW(defect)[LIKELY]: classify_quadratic_form on n>=32 -> (1u << n) is UB, and the 2^n principal-minor loop is unbounded (n=20 already 1M determinants).
  // Cap n (e.g. reject/return Undecided above a named bound) before the shift and the exponential scan.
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
    if (!ok(sub)) { report.reason = FailureDetail::QuadraticFormMinorUndecided; return report; }
    const DetResult det = determinant(value_of(sub));
    if (det.failure != FailureKind::None || det.value.is_null() || !det.value.try_rational()) {
      report.reason = FailureDetail::QuadraticFormMinorUndecided;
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

/// True quando DiffVar é primeira ordem: variável não-nula e ordem exatamente 1.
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

/// Núcleo de change_of_variables_2d: Jacobiano, determinante e |det| (formal Abs quando o sinal não é provado).
static ChangeOfVariables2dResult change_of_variables_2d_impl(
    const Expression& substitution, const std::vector<DiffVar>& vars) {
  ChangeOfVariables2dResult result;
  if (vars.size() != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::ChangeOfVariablesNeedsTwoVars;
    return result;
  }
  if (!is_list(substitution) || ast_arg_count(substitution) != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::ChangeOfVariablesNeedsTwoComponents;
    return result;
  }
  for (const DiffVar& entry : vars) {
    if (!is_first_order_var(entry)) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::ChangeOfVariablesNeedsFirstOrderVars;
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
    result.reason = FailureDetail::ChangeOfVariablesSingularJacobian;  // Phi degenerada: recusada, nao |det|=0 silencioso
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
    result.reason = FailureDetail::LineIntegralVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 2 || !is_list(curve) ||
      ast_arg_count(curve) != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LineIntegralNeedsTwoComponents;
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
    result.reason = FailureDetail::LineIntegralVariableNull;
    return result;
  }
  if (x0.is_null() || x1.is_null() || y0.is_null() || y1.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GreenTheoremBoundNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LineIntegralNeedsTwoComponents;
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

// --- L-COV residual (a): Stokes 2D no disco -----------------------------------------
StokesTheoremDiskResult stokes_theorem_disk(const Expression& field, const Expression& x,
                                            const Expression& y, const Expression& radius,
                                            const Expression& r_var,
                                            const Expression& theta_var,
                                            const Expression& parameter) {
  StokesTheoremDiskResult result;
  if (x.is_null() || y.is_null() || r_var.is_null() || theta_var.is_null() ||
      parameter.is_null() || expr_equal(x, y) || expr_equal(x, r_var) || expr_equal(x, theta_var) ||
      expr_equal(x, parameter) || expr_equal(y, r_var) || expr_equal(y, theta_var) ||
      expr_equal(y, parameter) || expr_equal(r_var, theta_var) ||
      expr_equal(r_var, parameter) || expr_equal(theta_var, parameter)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LineIntegralVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LineIntegralNeedsTwoComponents;
    return result;
  }
  const auto radius_value = radius.try_rational();
  if (!radius_value || radius_value->sign() <= 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremDiskRadiusNotPositive;
    return result;
  }
  const Expression curl = scalar_curl_2d(ast_arg_at(field, 0), ast_arg_at(field, 1), x, y);
  if (curl.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  result.scalar_curl_value = curl;
  // Polares via change_of_variables_2d: det J deve PROVAR-se igual a r (fator |det J| = r
  // para r in [0,R]); qualquer outra forma e recusa — nunca supor o sinal do jacobiano.
  const Expression polar = list({
      make_mul({r_var, make_fn(FnKind::Cos, {theta_var})}),
      make_mul({r_var, make_fn(FnKind::Sin, {theta_var})})});
  const ChangeOfVariables2dResult cov =
      change_of_variables_2d(polar, {diff_var(r_var), diff_var(theta_var)});
  if (!cov.complete()) {
    result.failure = cov.failure;
    result.reason = cov.reason;
    return result;
  }
  if (!equivalent(expand(cov.det_jacobian), r_var)) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  const std::vector<Replacement> polar_replacements{
      {x, make_mul({r_var, make_fn(FnKind::Cos, {theta_var})})},
      {y, make_mul({r_var, make_fn(FnKind::Sin, {theta_var})})}};
  const Expression curl_polar = substitute(curl, polar_replacements);
  if (curl_polar.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const Expression area_integrand = make_mul({curl_polar, cov.det_jacobian});
  const IntegrationResult area = integrate_iterated(
      area_integrand,
      std::vector<IteratedRange>{{r_var, number(0), radius},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (area.failure != FailureKind::None || area.value.is_null()) {
    result.failure = area.failure;
    return result;
  }
  result.area_integral = area.value;
  const Expression boundary_curve = list({
      make_mul({radius, make_fn(FnKind::Cos, {parameter})}),
      make_mul({radius, make_fn(FnKind::Sin, {parameter})})});
  const LineIntegralResult boundary = line_integral(
      field, boundary_curve, x, y, parameter, number(0), make_mul({number(2), constant("pi")}));
  if (!boundary.ok()) {
    result.failure = boundary.failure != FailureKind::None ? boundary.failure
                                                            : boundary.integral.failure;
    result.reason = boundary.reason;
    return result;
  }
  result.boundary_integral = boundary.integral.value;
  result.verified = equivalent(expand(result.area_integral), expand(result.boundary_integral));
  return result;
}

// --- L-COV residual (b): Gauss no cubo -------------------------------------------------
GaussTheoremCubeResult gauss_theorem_cube(const Expression& field, const Expression& x,
                                          const Expression& y, const Expression& z,
                                          const Expression& x0, const Expression& x1,
                                          const Expression& y0, const Expression& y1,
                                          const Expression& z0, const Expression& z1) {
  GaussTheoremCubeResult result;
  if (x.is_null() || y.is_null() || z.is_null() || expr_equal(x, y) || expr_equal(x, z) ||
      expr_equal(y, z)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremCubeVariableNull;
    return result;
  }
  if (x0.is_null() || x1.is_null() || y0.is_null() || y1.is_null() || z0.is_null() ||
      z1.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremCubeBoundNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremCubeNeedsThreeComponents;
    return result;
  }
  const VectorFieldOutcome div = divergence(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!div.ok()) {
    result.failure = div.failure;
    result.reason = div.reason;
    return result;
  }
  result.divergence_value = div.value[0];
  const IntegrationResult volume = integrate_iterated(
      result.divergence_value,
      std::vector<IteratedRange>{{x, x0, x1}, {y, y0, y1}, {z, z0, z1}});
  if (volume.failure != FailureKind::None || volume.value.is_null()) {
    result.failure = volume.failure;
    return result;
  }
  result.volume_integral = volume.value;
  // Fluxo: 6 faces, uma por (eixo, limite). Normal exterior: +1 superior, -1 inferior;
  // coordenada da face fixada por substituicao e as outras duas integradas em ordem.
  const Expression vars[3] = {x, y, z};
  const std::pair<const Expression*, const Expression*> bounds[3] = {
      {&x0, &x1}, {&y0, &y1}, {&z0, &z1}};
  Expression flux;
  for (std::size_t axis = 0; axis < 3; ++axis) {
    for (std::size_t side = 0; side < 2; ++side) {
      const Expression bound_expr = (side == 0) ? *bounds[axis].first : *bounds[axis].second;
      const Expression face_integrand =
          substitute(ast_arg_at(field, axis),
                     std::vector<Replacement>{{vars[axis], bound_expr}});
      if (face_integrand.is_null()) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
      const Expression signed_integrand =
          side == 0 ? make_mul({number(-1), face_integrand}) : face_integrand;
      std::vector<IteratedRange> ranges;
      for (std::size_t other = 0; other < 3; ++other) {
        if (other == axis) continue;
        ranges.push_back(IteratedRange{vars[other], *bounds[other].first,
                                       *bounds[other].second});
      }
      const IntegrationResult face = integrate_iterated(signed_integrand, ranges);
      if (face.failure != FailureKind::None || face.value.is_null()) {
        result.failure = face.failure;
        return result;
      }
      flux = flux.is_null() ? face.value : make_add({flux, face.value});
    }
  }
  result.flux = flux;
  result.verified = equivalent(expand(result.volume_integral), expand(result.flux));
  return result;
}

// --- L-COV residual (c): Lagrange — helpers da fatia afim/quadratica ------------------
namespace {

/// Rational como Expression (numerador/denominador literais).
Expression rational_expr(const Rational& value) {
  return rational(value.numerator(), value.denominator());
}

/// Rational negado como Expression.
Expression negated_rational_expr(const Rational& value) {
  return rational(-value.numerator(), value.denominator());
}

struct AffineCoefficients {
  Rational constant_term;
  Rational x_coefficient;
  Rational y_coefficient;
};

/// Valor racional de expr em (x,y)=(xv,yv) por substituição + avaliação; nullopt se não for racional.
std::optional<Rational> rational_at(const Expression& expr, const Expression& x,
                                    const Expression& y, const Expression& xv,
                                    const Expression& yv) {
  const Expression evaluated =
      n_evaluate(substitute(expr, std::vector<Replacement>{{x, xv}, {y, yv}}));
  if (evaluated.is_null()) return std::nullopt;
  return evaluated.try_rational();
}

/// Diferença racional a−b por avaliação; nullopt se não for racional.
std::optional<Rational> rational_difference(const Expression& a, const Expression& b) {
  const Expression difference = n_evaluate(make_add({a, make_mul({number(-1), b})}));
  if (difference.is_null()) return std::nullopt;
  return difference.try_rational();
}

// Coeficientes afins por avaliacao nos pontos (0,0), (1,0), (0,1) + PROVA de que a
// forma reconstruida e equivalente a expr (expand+equivalent): avaliacao so nao
// basta — x^2 avaliada nos mesmos pontos projetaria x, e a prova rejeita.
std::optional<AffineCoefficients> affine_coefficients(const Expression& expr,
                                                      const Expression& x,
                                                      const Expression& y) {
  const auto at_00 = rational_at(expr, x, y, number(0), number(0));
  const auto at_10 = rational_at(expr, x, y, number(1), number(0));
  const auto at_01 = rational_at(expr, x, y, number(0), number(1));
  if (!at_00 || !at_10 || !at_01) return std::nullopt;
  const auto x_coeff = rational_difference(rational_expr(*at_10), rational_expr(*at_00));
  const auto y_coeff = rational_difference(rational_expr(*at_01), rational_expr(*at_00));
  if (!x_coeff || !y_coeff) return std::nullopt;
  std::vector<Expression> terms;
  if (!at_00->is_zero()) terms.push_back(rational_expr(*at_00));
  if (!x_coeff->is_zero()) terms.push_back(make_mul({rational_expr(*x_coeff), x}));
  if (!y_coeff->is_zero()) terms.push_back(make_mul({rational_expr(*y_coeff), y}));
  const Expression reconstructed = terms.empty() ? number(0) : make_add(terms);
  if (!equivalent(expand(reconstructed), expand(expr))) return std::nullopt;
  return AffineCoefficients{*at_00, *x_coeff, *y_coeff};
}

/// True quando expr, após substituição, avalia a zero exato (ou expande a 0).
bool proven_zero(const Expression& expr, const std::vector<Replacement>& replacements) {
  const Expression substituted = substitute(expr, replacements);
  if (substituted.is_null()) return false;
  const Expression evaluated = n_evaluate(substituted);
  if (!evaluated.is_null()) {
    if (const auto value = evaluated.try_rational()) return value->is_zero();
  }
  return equivalent(expand(substituted), number(0));
}

// --- Lagrange exato em n variaveis (helpers generalizados) ---
struct AffineCoefficientsN {
  Rational constant_term;
  std::vector<Rational> coefficients;  // um por variavel
};

/// Valor racional de expr no ponto dado (vetor de Rationals), por substituicao + avaliacao.
std::optional<Rational> rational_at_n(const Expression& expr,
                                      const std::vector<Expression>& vars,
                                      const std::vector<Rational>& point) {
  if (vars.size() != point.size()) return std::nullopt;
  std::vector<Replacement> replacements;
  for (std::size_t i = 0; i < vars.size(); ++i)
    replacements.push_back({vars[i], rational_expr(point[i])});
  const Expression evaluated = n_evaluate(substitute(expr, replacements));
  if (evaluated.is_null()) return std::nullopt;
  return evaluated.try_rational();
}

// Coeficientes afins em n variaveis por avaliacao no zero e nos vetores unitarios,
// com PROVA de que a forma reconstruida e equivalente a expr (expand+equivalent).
std::optional<AffineCoefficientsN> affine_coefficients_n(
    const Expression& expr, const std::vector<Expression>& vars) {
  if (vars.empty()) return std::nullopt;
  const std::vector<Rational> zero(vars.size(), Rational(0));
  const auto at_zero = rational_at_n(expr, vars, zero);
  if (!at_zero) return std::nullopt;
  std::vector<Rational> coefficients;
  for (std::size_t j = 0; j < vars.size(); ++j) {
    std::vector<Rational> unit(vars.size(), Rational(0));
    unit[j] = Rational(1);
    const auto at_unit = rational_at_n(expr, vars, unit);
    if (!at_unit) return std::nullopt;
    const auto diff = rational_difference(rational_expr(*at_unit), rational_expr(*at_zero));
    if (!diff) return std::nullopt;
    coefficients.push_back(*diff);
  }
  std::vector<Expression> terms;
  if (!at_zero->is_zero()) terms.push_back(rational_expr(*at_zero));
  for (std::size_t j = 0; j < vars.size(); ++j)
    if (!coefficients[j].is_zero())
      terms.push_back(make_mul({rational_expr(coefficients[j]), vars[j]}));
  const Expression reconstructed = terms.empty() ? number(0) : make_add(terms);
  if (!equivalent(expand(reconstructed), expand(expr))) return std::nullopt;
  return AffineCoefficientsN{*at_zero, coefficients};
}

/// True quando expr, apos substituicao pelo ponto (Expressoes), avalia a zero exato.
bool proven_zero_n(const Expression& expr, const std::vector<Expression>& vars,
                   const Vector& point) {
  if (vars.size() != point.size()) return false;
  std::vector<Replacement> replacements;
  for (std::size_t i = 0; i < vars.size(); ++i) replacements.push_back({vars[i], point[i]});
  return proven_zero(expr, replacements);
}

}  // namespace

LagrangeMultiplierResult lagrange_multiplier(const Expression& objective,
                                             const Expression& constraint,
                                             const Expression& constraint_value,
                                             const Expression& x, const Expression& y) {
  LagrangeMultiplierResult result;
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() ||
      x.is_null() || y.is_null() || expr_equal(x, y)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNeedsTwoVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierConstraintValueNotRational;
    return result;
  }
  const GradientResult grad_f = gradient(objective, {diff_var(x), diff_var(y)});
  if (!grad_f.complete()) {
    result.failure = grad_f.failure;
    result.reason = grad_f.reason;
    return result;
  }
  const GradientResult grad_g = gradient(constraint, {diff_var(x), diff_var(y)});
  if (!grad_g.complete()) {
    result.failure = grad_g.failure;
    result.reason = grad_g.reason;
    return result;
  }
  std::optional<AffineCoefficients> fx = affine_coefficients(grad_f.components[0], x, y);
  std::optional<AffineCoefficients> fy = affine_coefficients(grad_f.components[1], x, y);
  std::optional<AffineCoefficients> gx = affine_coefficients(grad_g.components[0], x, y);
  std::optional<AffineCoefficients> gy = affine_coefficients(grad_g.components[1], x, y);
  if (!fx || !fy || !gx || !gy) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  // ∇g constante <=> g afim: sem isso o sistema ∇f = λ·∇g nao e linear em (x, y, λ).
  if (!gx->x_coefficient.is_zero() || !gx->y_coefficient.is_zero() ||
      !gy->x_coefficient.is_zero() || !gy->y_coefficient.is_zero()) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  const auto constraint_affine = affine_coefficients(constraint, x, y);
  if (!constraint_affine) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  if (constraint_affine->x_coefficient.is_zero() && constraint_affine->y_coefficient.is_zero()) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  // Sistema linear: fx - λ·gx_const = 0, fy - λ·gy_const = 0, p·x + q·y = c - r.
  const auto matrix_result = Matrix::from_rows({
      {rational_expr(fx->x_coefficient), rational_expr(fx->y_coefficient),
       negated_rational_expr(gx->constant_term)},
      {rational_expr(fy->x_coefficient), rational_expr(fy->y_coefficient),
       negated_rational_expr(gy->constant_term)},
      {rational_expr(constraint_affine->x_coefficient),
       rational_expr(constraint_affine->y_coefficient), number(0)}});
  if (!ok(matrix_result)) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  const Expression constraint_rhs = n_evaluate(make_add(
      {constraint_value, make_mul({number(-1), rational_expr(constraint_affine->constant_term)})}));
  const auto rhs_value = constraint_rhs.is_null() ? std::nullopt : constraint_rhs.try_rational();
  if (!rhs_value) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  const LinearSolution solution = linear_solve(
      value_of(matrix_result),
      Vector{negated_rational_expr(fx->constant_term), negated_rational_expr(fy->constant_term),
             rational_expr(*rhs_value)});
  if (!solution.unique() || solution.particular.size() != 3) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  const Vector point{solution.particular[0], solution.particular[1]};
  const Expression multiplier = solution.particular[2];
  const std::vector<Replacement> point_replacements{{x, point[0]}, {y, point[1]}};
  // Reprova independente: condicao de gradiente e restricao nos ORIGINAIS f e g.
  const bool grad_x_ok = proven_zero(
      make_add({grad_f.components[0], make_mul({number(-1), multiplier, grad_g.components[0]})}),
      point_replacements);
  const bool grad_y_ok = proven_zero(
      make_add({grad_f.components[1], make_mul({number(-1), multiplier, grad_g.components[1]})}),
      point_replacements);
  const bool constraint_ok = proven_zero(
      make_add({constraint, make_mul({number(-1), constraint_value})}), point_replacements);
  const Expression objective_at_point = n_evaluate(substitute(objective, point_replacements));
  if (!grad_x_ok || !grad_y_ok || !constraint_ok || objective_at_point.is_null()) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  // Segunda ordem reduzida: v ⊥ ∇g com v = (-q, p); H do gradiente afim de f.
  LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
  if (fx->y_coefficient == fy->x_coefficient) {  // H simetrica: h_xy = h_yx
    const Expression vx = negated_rational_expr(constraint_affine->y_coefficient);
    const Expression vy = rational_expr(constraint_affine->x_coefficient);
    const Expression second = n_evaluate(make_add({
        make_mul({rational_expr(fx->x_coefficient), pow(vx, number(2))}),
        make_mul({make_mul({number(2), rational_expr(fx->y_coefficient)}), vx, vy}),
        make_mul({rational_expr(fy->y_coefficient), pow(vy, number(2))})}));
    if (!second.is_null()) {
      if (const auto second_value = second.try_rational()) {
        if (second_value->sign() < 0) extremum = LagrangeExtremumKind::LocalMaximum;
        else if (second_value->sign() > 0) extremum = LagrangeExtremumKind::LocalMinimum;
      }
    }
  }
  result.point = point;
  result.multiplier = multiplier;
  result.objective_value = objective_at_point;
  result.extremum = extremum;
  result.verified = true;
  return result;
}

// --- L-COV residual: Lagrange exato em n variaveis (KKT linear) ----------------------
// Generalizacao exata do lagrange_multiplier de 2 variaveis: gradiente de f
// afim (f quadratica), gradiente de g constante (g afim), UMA restricao
// g(x)=c racional. O sistema KKT (n+1 equacoes) e linear em (x, lambda) e
// resolvido por linear_solve; a solucao so e publicada se unica E se a
// condicao de gradiente e a restricao forem reprovadas por substituicao
// nos ORIGINAIS. Segunda ordem: H de f deve ser simetrica e a forma
// reduzida b^T H b sobre a base racional do nucleo de (nabla g)^T decide
// minimo/maximo por menores-lideres de Sylvester exatos (determinant());
// nao-simétrica, semidefinida ou menores mistos => StationaryOnly.
// Multiplas restricoes e desigualdades (KKT com multiplos lambdas /
// complementaridade) seguem residuais: aqui ha exatamente uma restricao
// de igualdade.
LagrangeMultiplierNResult lagrange_multiplier_n(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const std::vector<Expression>& vars) {
  LagrangeMultiplierNResult result;
  bool distinct = vars.size() >= 2;
  for (std::size_t i = 0; i < vars.size(); ++i) {
    if (vars[i].is_null()) distinct = false;
    for (std::size_t j = i + 1; j < vars.size(); ++j)
      if (expr_equal(vars[i], vars[j])) distinct = false;
  }
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() || !distinct) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNNeedsVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNConstraintValueNotRational;
    return result;
  }
  std::vector<DiffVar> dv;
  for (const Expression& v : vars) dv.push_back(diff_var(v));
  const GradientResult grad_f = gradient(objective, dv);
  if (!grad_f.complete()) {
    result.failure = grad_f.failure;
    result.reason = grad_f.reason;
    return result;
  }
  const GradientResult grad_g = gradient(constraint, dv);
  if (!grad_g.complete()) {
    result.failure = grad_g.failure;
    result.reason = grad_g.reason;
    return result;
  }
  const std::size_t n = vars.size();
  std::vector<std::optional<AffineCoefficientsN>> fx(n), gx(n);
  for (std::size_t i = 0; i < n; ++i) {
    fx[i] = affine_coefficients_n(grad_f.components[i], vars);
    gx[i] = affine_coefficients_n(grad_g.components[i], vars);
    if (!fx[i] || !gx[i]) {
      result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103)
      return result;
    }
  }
  // nabla g constante <=> g afim.
  for (const std::optional<AffineCoefficientsN>& g_opt : gx)
    for (const Rational& coeff : g_opt->coefficients)
      if (!coeff.is_zero()) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
  const auto constraint_affine = affine_coefficients_n(constraint, vars);
  if (!constraint_affine) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  bool any_constraint_coeff = false;
  for (const Rational& coeff : constraint_affine->coefficients)
    if (!coeff.is_zero()) any_constraint_coeff = true;
  if (!any_constraint_coeff) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  // KKT linear: sum_j H[i][j] x_j - lambda * g_const[i] = -const_i (i<n);
  // sum_j g_j x_j = c - g_const (linha da restricao).
  std::vector<Vector> rows;
  Vector rhs;
  for (std::size_t i = 0; i < n; ++i) {
    Vector row;
    for (std::size_t j = 0; j < n; ++j) row.push_back(rational_expr(fx[i]->coefficients[j]));
    row.push_back(negated_rational_expr(gx[i]->constant_term));
    rows.push_back(row);
    rhs.push_back(negated_rational_expr(fx[i]->constant_term));
  }
  Vector last_row;
  for (const Rational& coeff : constraint_affine->coefficients)
    last_row.push_back(rational_expr(coeff));
  last_row.push_back(number(0));
  rows.push_back(last_row);
  const Expression constraint_rhs = n_evaluate(make_add(
      {constraint_value, make_mul({number(-1), rational_expr(constraint_affine->constant_term)})}));
  const auto rhs_value = constraint_rhs.is_null() ? std::nullopt : constraint_rhs.try_rational();
  if (!rhs_value) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  rhs.push_back(rational_expr(*rhs_value));
  const auto matrix_result = Matrix::from_rows(rows);
  if (!ok(matrix_result)) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const LinearSolution solution = linear_solve(value_of(matrix_result), rhs);
  if (!solution.unique() || solution.particular.size() != n + 1) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  Vector point(solution.particular.begin(), solution.particular.begin() + static_cast<long long>(n));
  const Expression multiplier = solution.particular[n];
  bool verified_ok = true;
  for (std::size_t i = 0; i < n; ++i)
    verified_ok = verified_ok && proven_zero_n(
        make_add({grad_f.components[i],
                  make_mul({number(-1), multiplier, grad_g.components[i]})}),
        vars, point);
  verified_ok = verified_ok && proven_zero_n(
      make_add({constraint, make_mul({number(-1), constraint_value})}), vars, point);
  std::vector<Replacement> point_replacements;
  for (std::size_t i = 0; i < n; ++i) point_replacements.push_back({vars[i], point[i]});
  const Expression objective_at_point = n_evaluate(substitute(objective, point_replacements));
  if (!verified_ok || objective_at_point.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  // Segunda ordem reduzida sobre o nucleo de (nabla g)^T.
  LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
  bool symmetric = true;
  for (std::size_t i = 0; i < n && symmetric; ++i)
    for (std::size_t j = 0; j < n; ++j)
      if (fx[i]->coefficients[j] != fx[j]->coefficients[i]) symmetric = false;
  if (symmetric) {
    std::size_t pivot = n;
    for (std::size_t i = 0; i < n; ++i)
      if (!constraint_affine->coefficients[i].is_zero()) { pivot = i; break; }
    if (pivot < n && n >= 2) {
      // Base do nucleo: para j != pivot, e_j - (g_j/g_pivot) e_pivot.
      std::vector<std::vector<Rational>> basis;
      for (std::size_t j = 0; j < n; ++j) {
        if (j == pivot) continue;
        std::vector<Rational> vec(n, Rational(0));
        vec[j] = Rational(1);
        const Rational& gj = constraint_affine->coefficients[j];
        const Rational& gk = constraint_affine->coefficients[pivot];
        vec[pivot] = Rational(-gj.numerator() * gk.denominator(),
                              gj.denominator() * gk.numerator());
        basis.push_back(std::move(vec));
      }
      const std::size_t m = basis.size();
      std::vector<std::vector<Rational>> reduced(m, std::vector<Rational>(m, Rational(0)));
      bool reduced_ok = true;
      for (std::size_t a = 0; a < m && reduced_ok; ++a) {
        for (std::size_t b = 0; b < m && reduced_ok; ++b) {
          Expression sum;
          for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = 0; j < n; ++j) {
              if (basis[a][i].is_zero() || basis[b][j].is_zero() ||
                  fx[i]->coefficients[j].is_zero())
                continue;
              const Expression term = make_mul({rational_expr(fx[i]->coefficients[j]),
                                                rational_expr(basis[a][i]),
                                                rational_expr(basis[b][j])});
              sum = sum.is_null() ? term : make_add({sum, term});
            }
          }
          const Expression evaluated = sum.is_null() ? number(0) : n_evaluate(sum);
          if (evaluated.is_null()) { reduced_ok = false; break; }
          const auto value = evaluated.try_rational();
          if (!value) { reduced_ok = false; break; }
          reduced[a][b] = *value;
        }
      }
      if (reduced_ok) {
        bool all_positive = true, all_alternating = true;
        for (std::size_t k = 1; k <= m; ++k) {
          std::vector<Vector> sub_rows;
          for (std::size_t i = 0; i < k; ++i) {
            Vector row;
            for (std::size_t j = 0; j < k; ++j) row.push_back(rational_expr(reduced[i][j]));
            sub_rows.push_back(row);
          }
          const auto sub = Matrix::from_rows(sub_rows);
          if (!ok(sub)) { all_positive = all_alternating = false; break; }
          const DetResult det = determinant(value_of(sub));
          if (det.failure != FailureKind::None || det.value.is_null() ||
              !det.value.try_rational()) {
            all_positive = all_alternating = false;
            break;
          }
          const int sign = det.value.try_rational()->sign();
          if (sign <= 0) all_positive = false;
          const int expected = (k % 2 == 0) ? 1 : -1;
          if (sign != expected) all_alternating = false;
        }
        if (all_positive) extremum = LagrangeExtremumKind::LocalMinimum;
        else if (all_alternating) extremum = LagrangeExtremumKind::LocalMaximum;
      }
    }
  }
  result.point = point;
  result.multiplier = multiplier;
  result.objective_value = objective_at_point;
  result.extremum = extremum;
  result.verified = true;
  return result;
}

// --- L-COV residual: Lagrange exato quadratico nao-afim (helpers) ---
namespace {

struct QuadraticCoefficients {
  Rational constant_term;
  Rational x_coefficient;
  Rational y_coefficient;
  Rational xx_coefficient;
  Rational xy_coefficient;
  Rational yy_coefficient;
  bool has_quadratic_term() const {
    return !xx_coefficient.is_zero() || !xy_coefficient.is_zero() || !yy_coefficient.is_zero();
  }
  bool is_zero() const {
    return constant_term.is_zero() && x_coefficient.is_zero() && y_coefficient.is_zero() &&
           xx_coefficient.is_zero() && xy_coefficient.is_zero() && yy_coefficient.is_zero();
  }
};

// Coeficientes quadraticos por avaliacao nos pontos (0,0), (±1,0), (0,±1),
// (1,1) + PROVA de que a forma reconstruida e equivalente a expr
// (expand+equivalent) — como affine_coefficients, avaliacao so nao basta:
// um termo cubico ou transcendente projeta nos mesmos pontos e a prova rejeita.
// Os pares (±1) separam linear de quadratico: v(1,0)=c+xc+xx e
// v(-1,0)=c-xc+xx (idem em y); usar so (1,0) misturaria xc com xx.
std::optional<QuadraticCoefficients> quadratic_coefficients(const Expression& expr,
                                                            const Expression& x,
                                                            const Expression& y) {
  const auto at = [&](long long xv, long long yv) {
    return rational_at(expr, x, y, number(xv), number(yv));
  };
  const auto v00 = at(0, 0);
  const auto v10 = at(1, 0);
  const auto vm10 = at(-1, 0);
  const auto v01 = at(0, 1);
  const auto v0m1 = at(0, -1);
  const auto v11 = at(1, 1);
  if (!v00 || !v10 || !vm10 || !v01 || !v0m1 || !v11) return std::nullopt;
  const Rational constant = *v00;
  const auto xc = canon_rat_div(canon_rat_sub(*v10, *vm10), Rational(2));
  const auto yc = canon_rat_div(canon_rat_sub(*v01, *v0m1), Rational(2));
  const auto xx = canon_rat_div(canon_rat_add(*v10, *vm10), Rational(2));
  const auto yy = canon_rat_div(canon_rat_add(*v01, *v0m1), Rational(2));
  if (!xc || !yc || !xx || !yy) return std::nullopt;
  // (v(1,0)+v(-1,0))/2 = c + xx, logo xx = essa media - c (idem yy).
  const Rational xc_v = *xc;
  const Rational yc_v = *yc;
  const Rational xx_v = canon_rat_sub(*xx, constant);
  const Rational yy_v = canon_rat_sub(*yy, constant);
  Rational xy = canon_rat_sub(*v11, constant);
  xy = canon_rat_sub(xy, xc_v);
  xy = canon_rat_sub(xy, yc_v);
  xy = canon_rat_sub(xy, xx_v);
  xy = canon_rat_sub(xy, yy_v);
  std::vector<Expression> terms;
  if (!constant.is_zero()) terms.push_back(rational_expr(constant));
  if (!xc_v.is_zero()) terms.push_back(make_mul({rational_expr(xc_v), x}));
  if (!yc_v.is_zero()) terms.push_back(make_mul({rational_expr(yc_v), y}));
  if (!xx_v.is_zero()) terms.push_back(make_mul({rational_expr(xx_v), pow(x, number(2))}));
  if (!xy.is_zero()) terms.push_back(make_mul({rational_expr(xy), x, y}));
  if (!yy_v.is_zero()) terms.push_back(make_mul({rational_expr(yy_v), pow(y, number(2))}));
  const Expression reconstructed = terms.empty() ? number(0) : make_add(terms);
  if (!equivalent(expand(reconstructed), expand(expr))) return std::nullopt;
  return QuadraticCoefficients{constant, xc_v, yc_v, xx_v, xy, yy_v};
}

Expression quadratic_to_expression(const QuadraticCoefficients& q, const Expression& x,
                                   const Expression& y) {
  std::vector<Expression> terms;
  if (!q.constant_term.is_zero()) terms.push_back(rational_expr(q.constant_term));
  if (!q.x_coefficient.is_zero()) terms.push_back(make_mul({rational_expr(q.x_coefficient), x}));
  if (!q.y_coefficient.is_zero()) terms.push_back(make_mul({rational_expr(q.y_coefficient), y}));
  if (!q.xx_coefficient.is_zero())
    terms.push_back(make_mul({rational_expr(q.xx_coefficient), pow(x, number(2))}));
  if (!q.xy_coefficient.is_zero())
    terms.push_back(make_mul({rational_expr(q.xy_coefficient), x, y}));
  if (!q.yy_coefficient.is_zero())
    terms.push_back(make_mul({rational_expr(q.yy_coefficient), pow(y, number(2))}));
  return terms.empty() ? number(0) : make_add(terms);
}

struct AffineCoefficientsQuad {
  Rational constant_term;
  Rational x_coefficient;
  Rational y_coefficient;
};

Rational affine_at(const AffineCoefficientsQuad& a, const Rational& xv, const Rational& yv) {
  return canon_rat_add(canon_rat_add(a.constant_term, canon_rat_mul(a.x_coefficient, xv)),
                       canon_rat_mul(a.y_coefficient, yv));
}

QuadraticCoefficients affine_product(const AffineCoefficientsQuad& a,
                                     const AffineCoefficientsQuad& b) {
  return QuadraticCoefficients{
      canon_rat_mul(a.constant_term, b.constant_term),
      canon_rat_add(canon_rat_mul(a.constant_term, b.x_coefficient),
                    canon_rat_mul(a.x_coefficient, b.constant_term)),
      canon_rat_add(canon_rat_mul(a.constant_term, b.y_coefficient),
                    canon_rat_mul(a.y_coefficient, b.constant_term)),
      canon_rat_mul(a.x_coefficient, b.x_coefficient),
      canon_rat_add(canon_rat_mul(a.x_coefficient, b.y_coefficient),
                    canon_rat_mul(a.y_coefficient, b.x_coefficient)),
      canon_rat_mul(a.y_coefficient, b.y_coefficient)};
}

QuadraticCoefficients quadratic_difference(const QuadraticCoefficients& a,
                                           const QuadraticCoefficients& b) {
  return QuadraticCoefficients{canon_rat_sub(a.constant_term, b.constant_term),
                              canon_rat_sub(a.x_coefficient, b.x_coefficient),
                              canon_rat_sub(a.y_coefficient, b.y_coefficient),
                              canon_rat_sub(a.xx_coefficient, b.xx_coefficient),
                              canon_rat_sub(a.xy_coefficient, b.xy_coefficient),
                              canon_rat_sub(a.yy_coefficient, b.yy_coefficient)};
}

// Polinomio univariado em Q, coeficientes em grau CRESCENTE; vetor vazio = zero.
using RatPoly = std::vector<Rational>;

RatPoly trim_poly(RatPoly poly) {
  while (!poly.empty() && poly.back().is_zero()) poly.pop_back();
  return poly;
}
bool poly_is_zero(const RatPoly& poly) { return trim_poly(poly).empty(); }
RatPoly poly_add(const RatPoly& a, const RatPoly& b) {
  RatPoly out(std::max(a.size(), b.size()), Rational(0));
  for (std::size_t i = 0; i < a.size(); ++i) out[i] = canon_rat_add(out[i], a[i]);
  for (std::size_t i = 0; i < b.size(); ++i) out[i] = canon_rat_add(out[i], b[i]);
  return trim_poly(out);
}
RatPoly poly_mul(const RatPoly& a, const RatPoly& b) {
  if (poly_is_zero(a) || poly_is_zero(b)) return {};
  RatPoly out(a.size() + b.size() - 1, Rational(0));
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j)
      out[i + j] = canon_rat_add(out[i + j], canon_rat_mul(a[i], b[j]));
  return trim_poly(out);
}
Expression poly_to_expression(const RatPoly& poly, const Expression& var) {
  const RatPoly trimmed = trim_poly(poly);
  if (trimmed.empty()) return number(0);
  std::vector<Expression> terms;
  for (std::size_t k = 0; k < trimmed.size(); ++k) {
    if (trimmed[k].is_zero()) continue;
    if (k == 0) terms.push_back(rational_expr(trimmed[k]));
    else if (k == 1) terms.push_back(make_mul({rational_expr(trimmed[k]), var}));
    else terms.push_back(make_mul({rational_expr(trimmed[k]), pow(var, number(static_cast<long long>(k)))}));
  }
  return terms.empty() ? number(0) : make_add(terms);
}
bool expression_is_zero_proven(const Expression& expr) {
  return !expr.is_null() && equivalent(expand(expr), number(0));
}

// Resultante em y de duas quadraticas: matriz de Sylvester de tamanho
// (grau_y(p) + grau_y(q)) sobre Q[x], determinante por permutacoes com
// sinal. O tamanho usa o grau REAL em y (coeficiente-lider identicamente
// nulo em Q[x] reduz o grau): um Sylvester 4x4 fixo daria 0 identico
// quando ambas sao afins em y (ex.: 2x-4xy e x^2+y-2, ambas grau 1 em y).
// Coeficientes sao polinomios em x de grau <= 2. Graus (0,0) sao
// degenerados (ambas independentes de y) e recusados pelo chamador.
RatPoly resultant_y(const QuadraticCoefficients& p, const QuadraticCoefficients& q) {
  const auto in_y = [](const QuadraticCoefficients& quad) {
    // Indice = grau em y: [2]=yy, [1]=y+xy*x, [0]=const+x*x+xx*x^2.
    return std::array<RatPoly, 3>{trim_poly(RatPoly{quad.constant_term, quad.x_coefficient,
                                                    quad.xx_coefficient}),
                                  trim_poly(RatPoly{quad.y_coefficient, quad.xy_coefficient}),
                                  trim_poly(RatPoly{quad.yy_coefficient})};
  };
  const std::array<RatPoly, 3> a = in_y(p);
  const std::array<RatPoly, 3> b = in_y(q);
  const auto degree_in_y = [](const std::array<RatPoly, 3>& coeffs) {
    int deg = -1;
    for (int d = 0; d <= 2; ++d)
      if (!poly_is_zero(coeffs[d])) deg = d;
    return deg;
  };
  const int m = degree_in_y(a);  // grau_y(p)
  const int n = degree_in_y(b);  // grau_y(q)
  if (m < 0 || n < 0) return {};  // um dos dois identicamente nulo
  const int size = m + n;
  if (size == 0) return RatPoly{Rational(1)};  // determinante 0x0 (chamador recusa)
  std::vector<std::vector<RatPoly>> sylvester(static_cast<std::size_t>(size),
                                              std::vector<RatPoly>(static_cast<std::size_t>(size)));
  for (int row = 0; row < size; ++row) {
    const std::array<RatPoly, 3>& coeffs = (row < n) ? a : b;
    const int deg = (row < n) ? m : n;
    const int shift = (row < n) ? row : row - n;
    for (int col = 0; col < size; ++col) {
      const int exponent = deg - (col - shift);
      sylvester[row][col] =
          (exponent >= 0 && exponent <= deg) ? coeffs[exponent] : RatPoly{};
    }
  }
  std::vector<int> perm(static_cast<std::size_t>(size));
  for (int i = 0; i < size; ++i) perm[i] = i;
  RatPoly total;
  do {
    int inversions = 0;
    for (int i = 0; i < size; ++i)
      for (int j = i + 1; j < size; ++j)
        if (perm[i] > perm[j]) ++inversions;
    RatPoly product{Rational(1)};
    for (int row = 0; row < size; ++row)
      product = poly_mul(product, sylvester[row][perm[row]]);
    if ((inversions % 2) != 0)
      for (Rational& coeff : product) coeff = canon_rat_neg(coeff);
    total = poly_add(total, product);
  } while (std::next_permutation(perm.begin(), perm.end()));
  return total;
}

// Grau em y de uma quadratica (indice do maior coeficiente em y nao-nulo
// como polinomio em x); -1 se identicamente nula.
int degree_in_y_quad(const QuadraticCoefficients& quad) {
  if (!quad.yy_coefficient.is_zero()) return 2;
  if (!quad.y_coefficient.is_zero() || !quad.xy_coefficient.is_zero()) return 1;
  if (!quad.constant_term.is_zero() || !quad.x_coefficient.is_zero() || !quad.xx_coefficient.is_zero())
    return 0;
  return -1;
}

// Candidatos racionais y para um x racional fixo: solve_one em UMA das
// quadraticas substituidas (rota principal) e na outra (rota de reserva,
// cobre grau-lider que some), filtrando cada raiz por substituicao nas DUAS.
std::vector<Rational> y_candidates_for_x(const Expression& p_expr, const Expression& q_expr,
                                         const Rational& x0, const Expression& x,
                                         const Expression& y) {
  const Expression p_at = substitute(p_expr, std::vector<Replacement>{{x, rational_expr(x0)}});
  const Expression q_at = substitute(q_expr, std::vector<Replacement>{{x, rational_expr(x0)}});
  if (p_at.is_null() || q_at.is_null()) return {};
  if (expression_is_zero_proven(p_at) && expression_is_zero_proven(q_at)) return {};
  std::vector<Rational> out;
  const auto collect_from = [&](const Expression& primary, const Expression& other) {
    (void)other;
    if (expression_is_zero_proven(primary)) return;  // rota sem informacao: a outra cobre
    const SolutionSet solved = solve_one({cond_equal(primary, number(0))}, y);
    if (solved.failure != FailureKind::None) return;
    for (const std::vector<Replacement>& sol : solved.solutions) {
      const auto y_value = substitute(y, sol).try_rational();
      if (!y_value) continue;
      bool duplicate = false;
      for (const Rational& seen : out)
        if (seen == *y_value) duplicate = true;
      if (duplicate) continue;
      const std::vector<Replacement> replacements{{x, rational_expr(x0)},
                                                  {y, rational_expr(*y_value)}};
      if (!proven_zero(p_expr, replacements) || !proven_zero(q_expr, replacements)) continue;
      out.push_back(*y_value);
    }
  };
  collect_from(p_at, q_at);
  collect_from(q_at, p_at);
  return out;
}
}  // namespace

LagrangeMultiplierQuadResult lagrange_multiplier_quad(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const Expression& x, const Expression& y) {
  LagrangeMultiplierQuadResult result;
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() ||
      x.is_null() || y.is_null() || expr_equal(x, y)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierQuadNeedsTwoVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierQuadConstraintValueNotRational;
    return result;
  }
  const GradientResult grad_f = gradient(objective, {diff_var(x), diff_var(y)});
  if (!grad_f.complete()) {
    result.failure = grad_f.failure;
    result.reason = grad_f.reason;
    return result;
  }
  const GradientResult grad_g = gradient(constraint, {diff_var(x), diff_var(y)});
  if (!grad_g.complete()) {
    result.failure = grad_g.failure;
    result.reason = grad_g.reason;
    return result;
  }
  const auto f_quad = quadratic_coefficients(objective, x, y);
  const auto g_quad = quadratic_coefficients(constraint, x, y);
  if (!f_quad || !g_quad || !f_quad->has_quadratic_term() || !g_quad->has_quadratic_term()) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  // Gradientes afins a partir das formas quadraticas provadas.
  const AffineCoefficientsQuad fx{f_quad->x_coefficient, canon_rat_mul(Rational(2), f_quad->xx_coefficient),
                                  f_quad->xy_coefficient};
  const AffineCoefficientsQuad fy{f_quad->y_coefficient, f_quad->xy_coefficient,
                                  canon_rat_mul(Rational(2), f_quad->yy_coefficient)};
  const AffineCoefficientsQuad gx{g_quad->x_coefficient, canon_rat_mul(Rational(2), g_quad->xx_coefficient),
                                  g_quad->xy_coefficient};
  const AffineCoefficientsQuad gy{g_quad->y_coefficient, g_quad->xy_coefficient,
                                  canon_rat_mul(Rational(2), g_quad->yy_coefficient)};
  // Eliminacao de lambda por cross-multiplicacao: fx*gy - fy*gx = 0.
  const QuadraticCoefficients cross =
      quadratic_difference(affine_product(fx, gy), affine_product(fy, gx));
  if (cross.is_zero()) {
    result.failure = FailureKind::NotSupported;  // gradientes sempre paralelos: sem fatia
    return result;
  }
  QuadraticCoefficients constraint_quad = *g_quad;
  constraint_quad.constant_term = canon_rat_sub(g_quad->constant_term, *target);
  if (constraint_quad.is_zero()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  if (degree_in_y_quad(cross) == 0 && degree_in_y_quad(constraint_quad) == 0) {
    result.failure = FailureKind::NotSupported;  // ambas independentes de y: degenerado
    return result;
  }
  const RatPoly resultant = resultant_y(cross, constraint_quad);
  if (poly_is_zero(resultant)) {
    result.failure = FailureKind::NotSupported;  // sistemas dependentes: infinito/degenerado
    return result;
  }
  const SolutionSet solved =
      solve_one({cond_equal(poly_to_expression(resultant, x), number(0))}, x);
  if (solved.failure != FailureKind::None) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const Expression cross_expr = quadratic_to_expression(cross, x, y);
  const Expression constraint_expr = quadratic_to_expression(constraint_quad, x, y);
  struct VerifiedCandidate {
    Rational xv;
    Rational yv;
    Rational lambda;
    Expression objective_value;
    LagrangeExtremumKind extremum;
  };
  std::vector<VerifiedCandidate> candidates;
  for (const std::vector<Replacement>& sol : solved.solutions) {
    const auto x_value = substitute(x, sol).try_rational();
    if (!x_value) continue;  // so a fatia racional e publicada
    for (const Rational& y_value : y_candidates_for_x(cross_expr, constraint_expr, *x_value, x, y)) {
      const Rational fxv = affine_at(fx, *x_value, y_value);
      const Rational fyv = affine_at(fy, *x_value, y_value);
      const Rational gxv = affine_at(gx, *x_value, y_value);
      const Rational gyv = affine_at(gy, *x_value, y_value);
      if (gxv.is_zero() && gyv.is_zero()) continue;  // singular: lambda nao unico
      const auto lambda = !gxv.is_zero() ? canon_rat_div(fxv, gxv) : canon_rat_div(fyv, gyv);
      if (!lambda) continue;
      if (!canon_rat_sub(fxv, canon_rat_mul(*lambda, gxv)).is_zero() ||
          !canon_rat_sub(fyv, canon_rat_mul(*lambda, gyv)).is_zero())
        continue;
      const std::vector<Replacement> replacements{{x, rational_expr(*x_value)},
                                                  {y, rational_expr(y_value)}};
      // Reprova independente nos ORIGINAIS (gradientes de f/g e restricao).
      const bool grad_x_ok = proven_zero(
          make_add({grad_f.components[0],
                    make_mul({number(-1), rational_expr(*lambda), grad_g.components[0]})}),
          replacements);
      const bool grad_y_ok = proven_zero(
          make_add({grad_f.components[1],
                    make_mul({number(-1), rational_expr(*lambda), grad_g.components[1]})}),
          replacements);
      const bool constraint_ok = proven_zero(
          make_add({constraint, make_mul({number(-1), constraint_value})}), replacements);
      const Expression objective_at_point = n_evaluate(substitute(objective, replacements));
      if (!grad_x_ok || !grad_y_ok || !constraint_ok || objective_at_point.is_null() ||
          !objective_at_point.try_rational())
        continue;
      // Segunda ordem reduzida: tangente v = (-gy, gx) (perp. a nabla g);
      // menor-lider de Sylvester 1x1 da forma reduzida v^T H_f v.
      LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
      const Rational vx = canon_rat_neg(gyv);
      const Rational vy = gxv;
      const Rational hxx = canon_rat_mul(Rational(2), f_quad->xx_coefficient);
      const Rational hxy = f_quad->xy_coefficient;
      const Rational hyy = canon_rat_mul(Rational(2), f_quad->yy_coefficient);
      Rational second = canon_rat_mul(hxx, canon_rat_mul(vx, vx));
      second = canon_rat_add(second, canon_rat_mul(canon_rat_mul(Rational(2), hxy),
                                                  canon_rat_mul(vx, vy)));
      second = canon_rat_add(second, canon_rat_mul(hyy, canon_rat_mul(vy, vy)));
      if (second.sign() > 0) extremum = LagrangeExtremumKind::LocalMinimum;
      else if (second.sign() < 0) extremum = LagrangeExtremumKind::LocalMaximum;
      candidates.push_back(VerifiedCandidate{*x_value, y_value, *lambda, objective_at_point, extremum});
    }
  }
  if (candidates.empty()) {
    result.failure = FailureKind::NotSupported;  // sem candidato racional verificado
    return result;
  }
  std::sort(candidates.begin(), candidates.end(), [](const VerifiedCandidate& a,
                                                      const VerifiedCandidate& b) {
    if (a.xv != b.xv) return a.xv > b.xv;
    return a.yv > b.yv;
  });
  const VerifiedCandidate& chosen = candidates.front();
  result.point = Vector{rational_expr(chosen.xv), rational_expr(chosen.yv)};
  result.multiplier = rational_expr(chosen.lambda);
  result.objective_value = chosen.objective_value;
  result.extremum = chosen.extremum;
  result.verified = true;
  return result;
}

// --- L-COV residual: Lagrange exato cubico (helpers) ---
namespace {

// Coeficientes de um polinomio bivariado de grau total <= 3, na ordem
// (1, x, y, x^2, xy, y^2, x^3, x^2 y, x y^2, y^3).
struct CubicCoefficients {
  Rational constant_term;
  Rational x_coefficient;
  Rational y_coefficient;
  Rational xx_coefficient;
  Rational xy_coefficient;
  Rational yy_coefficient;
  Rational xxx_coefficient;
  Rational xxy_coefficient;
  Rational xyy_coefficient;
  Rational yyy_coefficient;
  bool has_cubic_term() const {
    return !xxx_coefficient.is_zero() || !xxy_coefficient.is_zero() ||
           !xyy_coefficient.is_zero() || !yyy_coefficient.is_zero();
  }
  bool has_quadratic_term() const {
    return !xx_coefficient.is_zero() || !xy_coefficient.is_zero() || !yy_coefficient.is_zero();
  }
  bool is_zero() const {
    return constant_term.is_zero() && x_coefficient.is_zero() && y_coefficient.is_zero() &&
           xx_coefficient.is_zero() && xy_coefficient.is_zero() && yy_coefficient.is_zero() &&
           xxx_coefficient.is_zero() && xxy_coefficient.is_zero() && xyy_coefficient.is_zero() &&
           yyy_coefficient.is_zero();
  }
};

Expression cubic_to_expression(const CubicCoefficients& c, const Expression& x,
                               const Expression& y) {
  std::vector<Expression> terms;
  const auto add_term = [&](const Rational& coeff, Expression term) {
    if (!coeff.is_zero())
      terms.push_back(make_mul({rational_expr(coeff), term}));
  };
  if (!c.constant_term.is_zero()) terms.push_back(rational_expr(c.constant_term));
  if (!c.x_coefficient.is_zero()) terms.push_back(make_mul({rational_expr(c.x_coefficient), x}));
  if (!c.y_coefficient.is_zero()) terms.push_back(make_mul({rational_expr(c.y_coefficient), y}));
  add_term(c.xx_coefficient, pow(x, number(2)));
  if (!c.xy_coefficient.is_zero()) terms.push_back(make_mul({rational_expr(c.xy_coefficient), x, y}));
  add_term(c.yy_coefficient, pow(y, number(2)));
  add_term(c.xxx_coefficient, pow(x, number(3)));
  add_term(c.xxy_coefficient, make_mul({pow(x, number(2)), y}));
  add_term(c.xyy_coefficient, make_mul({x, pow(y, number(2))}));
  add_term(c.yyy_coefficient, pow(y, number(3)));
  return terms.empty() ? number(0) : make_add(terms);
}

// Sistema quadrado exato em Q por Gauss-Jordan com canon_rat_*; nullopt
// quando algum pivote falta (matriz singular) ou a divisao por pivote falha.
std::optional<std::vector<Rational>> solve_rational_system(
    const std::vector<std::vector<Rational>>& a, const std::vector<Rational>& b) {
  const std::size_t n = a.size();
  if (n == 0 || b.size() != n) return std::nullopt;
  std::vector<std::vector<Rational>> m(n, std::vector<Rational>(n + 1, Rational(0)));
  for (std::size_t i = 0; i < n; ++i) {
    if (a[i].size() != n) return std::nullopt;
    for (std::size_t j = 0; j < n; ++j) m[i][j] = a[i][j];
    m[i][n] = b[i];
  }
  for (std::size_t col = 0; col < n; ++col) {
    std::size_t pivot = n;
    for (std::size_t row = col; row < n; ++row)
      if (!m[row][col].is_zero()) { pivot = row; break; }
    if (pivot == n) return std::nullopt;
    if (pivot != col) std::swap(m[pivot], m[col]);
    const auto inv = canon_rat_div(Rational(1), m[col][col]);
    if (!inv) return std::nullopt;
    for (std::size_t j = 0; j <= n; ++j) m[col][j] = canon_rat_mul(m[col][j], *inv);
    for (std::size_t row = 0; row < n; ++row) {
      if (row == col || m[row][col].is_zero()) continue;
      const Rational factor = m[row][col];
      for (std::size_t j = 0; j <= n; ++j)
        m[row][j] = canon_rat_sub(m[row][j], canon_rat_mul(factor, m[col][j]));
    }
  }
  std::vector<Rational> solution(n, Rational(0));
  for (std::size_t i = 0; i < n; ++i) solution[i] = m[i][n];
  return solution;
}

// Coeficientes cubicos por avaliacao nos 10 pontos com sinal
// (0,0),(1,0),(-1,0),(2,0),(0,1),(0,-1),(0,2),(1,1),(1,-1),(-1,1) —
// Vandermonde dos monomios de grau <= 3 verificada invertivel — e PROVA de
// que a forma reconstruida e equivalente a expr (expand+equivalent), como
// quadratic_coefficients: avaliacao so nao basta (grau > 3 ou transcendente
// projeta nos mesmos pontos e a prova rejeita). Resolve o sistema em Q.
std::optional<CubicCoefficients> cubic_coefficients(const Expression& expr,
                                                    const Expression& x,
                                                    const Expression& y) {
  const std::array<std::pair<int, int>, 10> monomials = {{
      {0, 0}, {1, 0}, {0, 1}, {2, 0}, {1, 1}, {0, 2}, {3, 0}, {2, 1}, {1, 2}, {0, 3}}};
  const std::array<std::pair<long long, long long>, 10> points = {{
      {0, 0}, {1, 0}, {-1, 0}, {2, 0}, {0, 1}, {0, -1}, {0, 2}, {1, 1}, {1, -1}, {-1, 1}}};
  const auto int_pow = [](long long base, int exponent) {
    Rational value(1);
    for (int k = 0; k < exponent; ++k) value = canon_rat_mul(value, Rational(base));
    return value;
  };
  std::vector<std::vector<Rational>> matrix;
  std::vector<Rational> rhs;
  for (const auto& point : points) {
    const auto value = rational_at(expr, x, y, number(point.first), number(point.second));
    if (!value) return std::nullopt;
    std::vector<Rational> row;
    for (const auto& monomial : monomials)
      row.push_back(canon_rat_mul(int_pow(point.first, monomial.first),
                                  int_pow(point.second, monomial.second)));
    matrix.push_back(std::move(row));
    rhs.push_back(*value);
  }
  const auto solution = solve_rational_system(matrix, rhs);
  if (!solution) return std::nullopt;
  const CubicCoefficients coeffs{(*solution)[0], (*solution)[1], (*solution)[2], (*solution)[3],
                                 (*solution)[4], (*solution)[5], (*solution)[6], (*solution)[7],
                                 (*solution)[8], (*solution)[9]};
  if (!equivalent(expand(cubic_to_expression(coeffs, x, y)), expand(expr)))
    return std::nullopt;
  return coeffs;
}

// Valor racional de uma quadratica em (xv, yv) por aritmetica canonica em Q.
Rational quadratic_at(const QuadraticCoefficients& q, const Rational& xv, const Rational& yv) {
  Rational value = q.constant_term;
  value = canon_rat_add(value, canon_rat_mul(q.x_coefficient, xv));
  value = canon_rat_add(value, canon_rat_mul(q.y_coefficient, yv));
  value = canon_rat_add(value, canon_rat_mul(q.xx_coefficient, canon_rat_mul(xv, xv)));
  value = canon_rat_add(value, canon_rat_mul(q.xy_coefficient, canon_rat_mul(xv, yv)));
  value = canon_rat_add(value, canon_rat_mul(q.yy_coefficient, canon_rat_mul(yv, yv)));
  return value;
}

// (afim) x (quadratica) -> cubica, por soma de expoentes monomial a monomial.
CubicCoefficients affine_times_quadratic(const AffineCoefficientsQuad& a,
                                         const QuadraticCoefficients& q) {
  return CubicCoefficients{
      canon_rat_mul(a.constant_term, q.constant_term),
      canon_rat_add(canon_rat_mul(a.constant_term, q.x_coefficient),
                    canon_rat_mul(a.x_coefficient, q.constant_term)),
      canon_rat_add(canon_rat_mul(a.constant_term, q.y_coefficient),
                    canon_rat_mul(a.y_coefficient, q.constant_term)),
      canon_rat_add(canon_rat_mul(a.constant_term, q.xx_coefficient),
                    canon_rat_mul(a.x_coefficient, q.x_coefficient)),
      canon_rat_add(canon_rat_add(canon_rat_mul(a.constant_term, q.xy_coefficient),
                                  canon_rat_mul(a.x_coefficient, q.y_coefficient)),
                    canon_rat_mul(a.y_coefficient, q.x_coefficient)),
      canon_rat_add(canon_rat_mul(a.constant_term, q.yy_coefficient),
                    canon_rat_mul(a.y_coefficient, q.y_coefficient)),
      canon_rat_mul(a.x_coefficient, q.xx_coefficient),
      canon_rat_add(canon_rat_mul(a.x_coefficient, q.xy_coefficient),
                    canon_rat_mul(a.y_coefficient, q.xx_coefficient)),
      canon_rat_add(canon_rat_mul(a.x_coefficient, q.yy_coefficient),
                    canon_rat_mul(a.y_coefficient, q.xy_coefficient)),
      canon_rat_mul(a.y_coefficient, q.yy_coefficient)};
}

CubicCoefficients cubic_difference(const CubicCoefficients& a, const CubicCoefficients& b) {
  return CubicCoefficients{canon_rat_sub(a.constant_term, b.constant_term),
                           canon_rat_sub(a.x_coefficient, b.x_coefficient),
                           canon_rat_sub(a.y_coefficient, b.y_coefficient),
                           canon_rat_sub(a.xx_coefficient, b.xx_coefficient),
                           canon_rat_sub(a.xy_coefficient, b.xy_coefficient),
                           canon_rat_sub(a.yy_coefficient, b.yy_coefficient),
                           canon_rat_sub(a.xxx_coefficient, b.xxx_coefficient),
                           canon_rat_sub(a.xxy_coefficient, b.xxy_coefficient),
                           canon_rat_sub(a.xyy_coefficient, b.xyy_coefficient),
                           canon_rat_sub(a.yyy_coefficient, b.yyy_coefficient)};
}

// Derivadas parciais de uma cubica: quadraticas em Q.
QuadraticCoefficients cubic_derivative_x(const CubicCoefficients& c) {
  return QuadraticCoefficients{c.x_coefficient, canon_rat_mul(Rational(2), c.xx_coefficient),
                              c.xy_coefficient, canon_rat_mul(Rational(3), c.xxx_coefficient),
                              canon_rat_mul(Rational(2), c.xxy_coefficient), c.xyy_coefficient};
}
QuadraticCoefficients cubic_derivative_y(const CubicCoefficients& c) {
  return QuadraticCoefficients{c.y_coefficient, c.xy_coefficient,
                              canon_rat_mul(Rational(2), c.yy_coefficient),
                              c.xxy_coefficient, canon_rat_mul(Rational(2), c.xyy_coefficient),
                              canon_rat_mul(Rational(3), c.yyy_coefficient)};
}

// Coeficientes em y de uma cubica: indice = grau em y, cada entrada um
// RatPoly em x (grau crescente, grau <= 3).
std::array<RatPoly, 4> cubic_in_y(const CubicCoefficients& c) {
  return std::array<RatPoly, 4>{
      trim_poly(RatPoly{c.constant_term, c.x_coefficient, c.xx_coefficient, c.xxx_coefficient}),
      trim_poly(RatPoly{c.y_coefficient, c.xy_coefficient, c.xxy_coefficient}),
      trim_poly(RatPoly{c.yy_coefficient, c.xyy_coefficient}),
      trim_poly(RatPoly{c.yyy_coefficient})};
}

// Grau em y de uma cubica; -1 se identicamente nula.
int degree_in_y_cubic(const CubicCoefficients& c) {
  if (!c.yyy_coefficient.is_zero()) return 3;
  if (!c.yy_coefficient.is_zero() || !c.xyy_coefficient.is_zero()) return 2;
  if (!c.y_coefficient.is_zero() || !c.xy_coefficient.is_zero()) return 1;
  if (!c.constant_term.is_zero() || !c.x_coefficient.is_zero() || !c.xx_coefficient.is_zero() ||
      !c.xxx_coefficient.is_zero())
    return 0;
  return -1;
}

// Resultante em y de duas cubicas: matriz de Sylvester de tamanho
// (grau_y(p) + grau_y(q)) sobre Q[x], determinante por permutacoes com
// sinal — generalizacao de resultant_y (que fica restrita a quadraticas).
// O tamanho usa o grau REAL em y (coeficiente-lider identicamente nulo em
// Q[x] reduz o grau). Coeficientes sao polinomios em x de grau <= 3;
// graus (0,0) sao degenerados (ambas independentes de y) e recusados pelo
// chamador. Tamanho maximo aqui 3+3=6 (720 permutacoes, trivial em Q).
RatPoly resultant_y_cubic(const CubicCoefficients& p, const CubicCoefficients& q) {
  const std::array<RatPoly, 4> a = cubic_in_y(p);
  const std::array<RatPoly, 4> b = cubic_in_y(q);
  const auto degree_in_y = [](const std::array<RatPoly, 4>& coeffs) {
    int deg = -1;
    for (int d = 0; d <= 3; ++d)
      if (!poly_is_zero(coeffs[d])) deg = d;
    return deg;
  };
  const int m = degree_in_y(a);
  const int n = degree_in_y(b);
  if (m < 0 || n < 0) return {};
  const int size = m + n;
  if (size == 0) return RatPoly{Rational(1)};
  std::vector<std::vector<RatPoly>> sylvester(static_cast<std::size_t>(size),
                                              std::vector<RatPoly>(static_cast<std::size_t>(size)));
  for (int row = 0; row < size; ++row) {
    const std::array<RatPoly, 4>& coeffs = (row < n) ? a : b;
    const int deg = (row < n) ? m : n;
    const int shift = (row < n) ? row : row - n;
    for (int col = 0; col < size; ++col) {
      const int exponent = deg - (col - shift);
      sylvester[row][col] =
          (exponent >= 0 && exponent <= deg) ? coeffs[exponent] : RatPoly{};
    }
  }
  std::vector<int> perm(static_cast<std::size_t>(size));
  for (int i = 0; i < size; ++i) perm[i] = i;
  RatPoly total;
  do {
    int inversions = 0;
    for (int i = 0; i < size; ++i)
      for (int j = i + 1; j < size; ++j)
        if (perm[i] > perm[j]) ++inversions;
    RatPoly product{Rational(1)};
    for (int row = 0; row < size; ++row)
      product = poly_mul(product, sylvester[row][perm[row]]);
    if ((inversions % 2) != 0)
      for (Rational& coeff : product) coeff = canon_rat_neg(coeff);
    total = poly_add(total, product);
  } while (std::next_permutation(perm.begin(), perm.end()));
  return total;
}
}  // namespace

LagrangeMultiplierCubicResult lagrange_multiplier_cubic(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const Expression& x, const Expression& y) {
  LagrangeMultiplierCubicResult result;
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() ||
      x.is_null() || y.is_null() || expr_equal(x, y)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierCubicNeedsTwoVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierCubicConstraintValueNotRational;
    return result;
  }
  const GradientResult grad_f = gradient(objective, {diff_var(x), diff_var(y)});
  if (!grad_f.complete()) {
    result.failure = grad_f.failure;
    result.reason = grad_f.reason;
    return result;
  }
  const GradientResult grad_g = gradient(constraint, {diff_var(x), diff_var(y)});
  if (!grad_g.complete()) {
    result.failure = grad_g.failure;
    result.reason = grad_g.reason;
    return result;
  }
  const auto f_cubic = cubic_coefficients(objective, x, y);
  const auto h_cubic = cubic_coefficients(constraint, x, y);
  if (!f_cubic || !h_cubic || f_cubic->has_cubic_term() || !f_cubic->has_quadratic_term() ||
      !h_cubic->has_cubic_term()) {
    result.failure = FailureKind::NotSupported;  // canal tipado (OAD-103): sem literal
    return result;
  }
  // Objetivo provado quadratico: forma quadratica para o gradiente afim e H_f.
  const QuadraticCoefficients f_quad{f_cubic->constant_term, f_cubic->x_coefficient,
                                     f_cubic->y_coefficient, f_cubic->xx_coefficient,
                                     f_cubic->xy_coefficient, f_cubic->yy_coefficient};
  // Gradientes afins de f e quadratico de h a partir das formas provadas.
  const AffineCoefficientsQuad fx{f_quad.x_coefficient, canon_rat_mul(Rational(2), f_quad.xx_coefficient),
                                  f_quad.xy_coefficient};
  const AffineCoefficientsQuad fy{f_quad.y_coefficient, f_quad.xy_coefficient,
                                  canon_rat_mul(Rational(2), f_quad.yy_coefficient)};
  const QuadraticCoefficients hx = cubic_derivative_x(*h_cubic);
  const QuadraticCoefficients hy = cubic_derivative_y(*h_cubic);
  // Eliminacao de lambda por cross-multiplicacao: fx*hy - fy*hx = 0.
  const CubicCoefficients cross =
      cubic_difference(affine_times_quadratic(fx, hy), affine_times_quadratic(fy, hx));
  if (cross.is_zero()) {
    result.failure = FailureKind::NotSupported;  // gradientes sempre paralelos: sem fatia
    return result;
  }
  CubicCoefficients constraint_cubic = *h_cubic;
  constraint_cubic.constant_term = canon_rat_sub(h_cubic->constant_term, *target);
  if (constraint_cubic.is_zero()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  if (degree_in_y_cubic(cross) == 0 && degree_in_y_cubic(constraint_cubic) == 0) {
    result.failure = FailureKind::NotSupported;  // ambas independentes de y: degenerado
    return result;
  }
  const RatPoly resultant = resultant_y_cubic(cross, constraint_cubic);
  if (poly_is_zero(resultant)) {
    result.failure = FailureKind::NotSupported;  // sistemas dependentes: infinito/degenerado
    return result;
  }
  const SolutionSet solved =
      solve_one({cond_equal(poly_to_expression(resultant, x), number(0))}, x);
  if (solved.failure != FailureKind::None) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const Expression cross_expr = cubic_to_expression(cross, x, y);
  const Expression constraint_expr = cubic_to_expression(constraint_cubic, x, y);
  struct VerifiedCandidate {
    Rational xv;
    Rational yv;
    Rational lambda;
    Expression objective_value;
    LagrangeExtremumKind extremum;
  };
  std::vector<VerifiedCandidate> candidates;
  for (const std::vector<Replacement>& sol : solved.solutions) {
    const auto x_value = substitute(x, sol).try_rational();
    if (!x_value) continue;  // so a fatia racional e publicada
    for (const Rational& y_value : y_candidates_for_x(cross_expr, constraint_expr, *x_value, x, y)) {
      const Rational fxv = affine_at(fx, *x_value, y_value);
      const Rational fyv = affine_at(fy, *x_value, y_value);
      const Rational gxv = quadratic_at(hx, *x_value, y_value);
      const Rational gyv = quadratic_at(hy, *x_value, y_value);
      if (gxv.is_zero() && gyv.is_zero()) continue;  // singular: lambda nao unico
      const auto lambda = !gxv.is_zero() ? canon_rat_div(fxv, gxv) : canon_rat_div(fyv, gyv);
      if (!lambda) continue;
      if (!canon_rat_sub(fxv, canon_rat_mul(*lambda, gxv)).is_zero() ||
          !canon_rat_sub(fyv, canon_rat_mul(*lambda, gyv)).is_zero())
        continue;
      const std::vector<Replacement> replacements{{x, rational_expr(*x_value)},
                                                  {y, rational_expr(y_value)}};
      // Reprova independente nos ORIGINAIS (gradientes de f/h e restricao).
      const bool grad_x_ok = proven_zero(
          make_add({grad_f.components[0],
                    make_mul({number(-1), rational_expr(*lambda), grad_g.components[0]})}),
          replacements);
      const bool grad_y_ok = proven_zero(
          make_add({grad_f.components[1],
                    make_mul({number(-1), rational_expr(*lambda), grad_g.components[1]})}),
          replacements);
      const bool constraint_ok = proven_zero(
          make_add({constraint, make_mul({number(-1), constraint_value})}), replacements);
      const Expression objective_at_point = n_evaluate(substitute(objective, replacements));
      if (!grad_x_ok || !grad_y_ok || !constraint_ok || objective_at_point.is_null() ||
          !objective_at_point.try_rational())
        continue;
      // Segunda ordem reduzida: tangente v = (-gy, gx) (perp. a nabla h);
      // menor-lider de Sylvester 1x1 da forma reduzida v^T H_f v.
      LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
      const Rational vx = canon_rat_neg(gyv);
      const Rational vy = gxv;
      const Rational hxx = canon_rat_mul(Rational(2), f_quad.xx_coefficient);
      const Rational hxy = f_quad.xy_coefficient;
      const Rational hyy = canon_rat_mul(Rational(2), f_quad.yy_coefficient);
      Rational second = canon_rat_mul(hxx, canon_rat_mul(vx, vx));
      second = canon_rat_add(second, canon_rat_mul(canon_rat_mul(Rational(2), hxy),
                                                  canon_rat_mul(vx, vy)));
      second = canon_rat_add(second, canon_rat_mul(hyy, canon_rat_mul(vy, vy)));
      if (second.sign() > 0) extremum = LagrangeExtremumKind::LocalMinimum;
      else if (second.sign() < 0) extremum = LagrangeExtremumKind::LocalMaximum;
      candidates.push_back(VerifiedCandidate{*x_value, y_value, *lambda, objective_at_point, extremum});
    }
  }
  if (candidates.empty()) {
    result.failure = FailureKind::NotSupported;  // sem candidato racional verificado
    return result;
  }
  std::sort(candidates.begin(), candidates.end(), [](const VerifiedCandidate& a,
                                                      const VerifiedCandidate& b) {
    if (a.xv != b.xv) return a.xv > b.xv;
    return a.yv > b.yv;
  });
  const VerifiedCandidate& chosen = candidates.front();
  result.point = Vector{rational_expr(chosen.xv), rational_expr(chosen.yv)};
  result.multiplier = rational_expr(chosen.lambda);
  result.objective_value = chosen.objective_value;
  result.extremum = chosen.extremum;
  result.verified = true;
  return result;
}

// --- L-COV residual: Lagrange multiplas restricoes / KKT de desigualdade ---
namespace {
// Base racional do nucleo de A (m x n) por RREF exato em Q (canon_rat_*).
// Cada vetor de base tem 1 nas coordenadas livres e -RREF[i][livre] nas pivote.
std::vector<std::vector<Rational>> nullspace_basis_rational(
    const std::vector<std::vector<Rational>>& a) {
  const std::size_t m = a.size();
  if (m == 0) return {};
  const std::size_t n = a.front().size();
  std::vector<std::vector<Rational>> rref = a;
  std::vector<std::size_t> pivot_cols;
  std::size_t row = 0;
  for (std::size_t col = 0; col < n && row < m; ++col) {
    std::size_t pivot = m;
    for (std::size_t i = row; i < m; ++i)
      if (!rref[i][col].is_zero()) { pivot = i; break; }
    if (pivot == m) continue;
    if (pivot != row) std::swap(rref[pivot], rref[row]);
    const auto inv = canon_rat_div(Rational(1), rref[row][col]);
    if (!inv) return {};
    for (std::size_t j = 0; j < n; ++j) rref[row][j] = canon_rat_mul(rref[row][j], *inv);
    for (std::size_t i = 0; i < m; ++i) {
      if (i == row || rref[i][col].is_zero()) continue;
      const Rational factor = rref[i][col];
      for (std::size_t j = 0; j < n; ++j)
        rref[i][j] = canon_rat_sub(rref[i][j], canon_rat_mul(factor, rref[row][j]));
    }
    pivot_cols.push_back(col);
    ++row;
  }
  std::vector<bool> is_pivot(n, false);
  for (std::size_t c : pivot_cols) is_pivot[c] = true;
  std::vector<std::vector<Rational>> basis;
  for (std::size_t free_col = 0; free_col < n; ++free_col) {
    if (is_pivot[free_col]) continue;
    std::vector<Rational> vec(n, Rational(0));
    vec[free_col] = Rational(1);
    for (std::size_t i = 0; i < pivot_cols.size(); ++i)
      vec[pivot_cols[i]] = canon_rat_neg(rref[i][free_col]);
    basis.push_back(std::move(vec));
  }
  return basis;
}
// Segunda ordem reduzida B^T H B sobre a base dada (H = coeficientes de
// fx afins). Menores-lideres de Sylvester de B^T H B: todos >0 => minimo,
// sinais alternando a partir de <0 => maximo; resto (incl. H nao-sim.,
// base vazia) => StationaryOnly.
LagrangeExtremumKind reduced_extremum_from_basis(
    const std::vector<std::optional<AffineCoefficientsN>>& fx,
    const std::vector<std::vector<Rational>>& basis) {
  const std::size_t n = fx.size();
  bool symmetric = n > 0;
  for (std::size_t i = 0; i < n && symmetric; ++i)
    for (std::size_t j = 0; j < n; ++j)
      if (!fx[i] || !fx[j] || fx[i]->coefficients[j] != fx[j]->coefficients[i]) symmetric = false;
  if (!symmetric || basis.empty()) return LagrangeExtremumKind::StationaryOnly;
  const std::size_t mm = basis.size();
  std::vector<std::vector<Rational>> reduced(mm, std::vector<Rational>(mm, Rational(0)));
  for (std::size_t a = 0; a < mm; ++a)
    for (std::size_t b = 0; b < mm; ++b) {
      Rational sum(Rational(0));
      for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < n; ++j) {
          if (basis[a][i].is_zero() || basis[b][j].is_zero() ||
              fx[i]->coefficients[j].is_zero())
            continue;
          sum = canon_rat_add(sum, canon_rat_mul(canon_rat_mul(basis[a][i], fx[i]->coefficients[j]),
                                                 basis[b][j]));
        }
      reduced[a][b] = sum;
    }
  bool all_positive = true, all_alternating = true;
  for (std::size_t k = 1; k <= mm; ++k) {
    std::vector<Vector> sub_rows;
    for (std::size_t i = 0; i < k; ++i) {
      Vector rrow;
      for (std::size_t j = 0; j < k; ++j) rrow.push_back(rational_expr(reduced[i][j]));
      sub_rows.push_back(std::move(rrow));
    }
    const auto sub = Matrix::from_rows(sub_rows);
    if (!ok(sub)) return LagrangeExtremumKind::StationaryOnly;
    const DetResult det = determinant(value_of(sub));
    if (det.failure != FailureKind::None || det.value.is_null() || !det.value.try_rational())
      return LagrangeExtremumKind::StationaryOnly;
    const int sign = det.value.try_rational()->sign();
    if (sign <= 0) all_positive = false;
    if (sign != ((k % 2 == 0) ? 1 : -1)) all_alternating = false;
  }
  if (all_positive) return LagrangeExtremumKind::LocalMinimum;
  if (all_alternating) return LagrangeExtremumKind::LocalMaximum;
  return LagrangeExtremumKind::StationaryOnly;
}
}  // namespace

LagrangeMultiplierMultiResult lagrange_multiplier_multi(
    const Expression& objective, const std::vector<Expression>& constraints,
    const std::vector<Expression>& constraint_values,
    const std::vector<Expression>& vars) {
  LagrangeMultiplierMultiResult result;
  bool distinct = vars.size() >= 2 && constraints.size() >= 2 &&
                  constraints.size() == constraint_values.size();
  for (std::size_t i = 0; i < vars.size(); ++i) {
    if (vars[i].is_null()) distinct = false;
    for (std::size_t j = i + 1; j < vars.size(); ++j)
      if (expr_equal(vars[i], vars[j])) distinct = false;
  }
  for (std::size_t i = 0; i < constraints.size(); ++i)
    if (constraints[i].is_null() || constraint_values[i].is_null()) distinct = false;
  if (objective.is_null() || !distinct) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierMultiNeedsConstraints;
    return result;
  }
  for (const Expression& cv : constraint_values)
    if (!cv.try_rational()) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::LagrangeMultiplierMultiConstraintValueNotRational;
      return result;
    }
  std::vector<DiffVar> dv;
  for (const Expression& v : vars) dv.push_back(diff_var(v));
  const GradientResult grad_f = gradient(objective, dv);
  if (!grad_f.complete()) {
    result.failure = grad_f.failure;
    result.reason = grad_f.reason;
    return result;
  }
  const std::size_t n = vars.size();
  const std::size_t m = constraints.size();
  std::vector<GradientResult> grad_gs(m);
  std::vector<std::optional<AffineCoefficientsN>> fx(n);
  std::vector<std::vector<std::optional<AffineCoefficientsN>>> gx(m);
  for (std::size_t i = 0; i < n; ++i) {
    fx[i] = affine_coefficients_n(grad_f.components[i], vars);
    if (!fx[i]) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
  }
  std::vector<std::optional<AffineCoefficientsN>> constraint_affine(m);
  for (std::size_t j = 0; j < m; ++j) {
    grad_gs[j] = gradient(constraints[j], dv);
    if (!grad_gs[j].complete()) {
      result.failure = grad_gs[j].failure;
      result.reason = grad_gs[j].reason;
      return result;
    }
    gx[j].assign(n, std::nullopt);
    for (std::size_t i = 0; i < n; ++i) {
      gx[j][i] = affine_coefficients_n(grad_gs[j].components[i], vars);
      if (!gx[j][i]) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
      for (const Rational& coeff : gx[j][i]->coefficients)
        if (!coeff.is_zero()) {
          result.failure = FailureKind::NotSupported;  // nabla g_j nao constante
          return result;
        }
    }
    constraint_affine[j] = affine_coefficients_n(constraints[j], vars);
    if (!constraint_affine[j]) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    bool any = false;
    for (const Rational& coeff : constraint_affine[j]->coefficients)
      if (!coeff.is_zero()) any = true;
    if (!any) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
  }
  // KKT linear: H x - sum_j lambda_j * g_j_const = -const_f (i<n);
  // g_j^T x = c_j - const_j (linha de cada restricao).
  std::vector<Vector> rows;
  Vector rhs;
  for (std::size_t i = 0; i < n; ++i) {
    Vector row;
    for (std::size_t j = 0; j < n; ++j) row.push_back(rational_expr(fx[i]->coefficients[j]));
    for (std::size_t j = 0; j < m; ++j) row.push_back(negated_rational_expr(gx[j][i]->constant_term));
    rows.push_back(std::move(row));
    rhs.push_back(negated_rational_expr(fx[i]->constant_term));
  }
  for (std::size_t j = 0; j < m; ++j) {
    Vector row;
    for (const Rational& coeff : constraint_affine[j]->coefficients)
      row.push_back(rational_expr(coeff));
    for (std::size_t t = 0; t < m; ++t) row.push_back(number(0));  // lambdas nao entram
    rows.push_back(std::move(row));
    const Expression crhs = n_evaluate(make_add({constraint_values[j],
                                                 make_mul({number(-1),
                                                           rational_expr(constraint_affine[j]->constant_term)})}));
    const auto rhs_value = crhs.is_null() ? std::nullopt : crhs.try_rational();
    if (!rhs_value) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    rhs.push_back(rational_expr(*rhs_value));
  }
  const auto matrix_result = Matrix::from_rows(rows);
  if (!ok(matrix_result)) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const LinearSolution solution = linear_solve(value_of(matrix_result), rhs);
  if (!solution.unique() || solution.particular.size() != n + m) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  Vector point(solution.particular.begin(), solution.particular.begin() + static_cast<long long>(n));
  Vector multipliers(solution.particular.begin() + static_cast<long long>(n),
                     solution.particular.end());
  std::vector<Replacement> point_replacements;
  for (std::size_t i = 0; i < n; ++i) point_replacements.push_back({vars[i], point[i]});
  bool verified_ok = true;
  for (std::size_t i = 0; i < n && verified_ok; ++i) {
    Expression expr = grad_f.components[i];
    for (std::size_t j = 0; j < m; ++j)
      expr = make_add({expr, make_mul({number(-1), multipliers[j], grad_gs[j].components[i]})});
    verified_ok = proven_zero_n(expr, vars, point);
  }
  for (std::size_t j = 0; j < m && verified_ok; ++j)
    verified_ok = proven_zero_n(make_add({constraints[j], make_mul({number(-1), constraint_values[j]})}),
                                vars, point);
  const Expression objective_at_point = n_evaluate(substitute(objective, point_replacements));
  if (!verified_ok || objective_at_point.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  std::vector<std::vector<Rational>> jacobian(m, std::vector<Rational>(n));
  for (std::size_t j = 0; j < m; ++j)
    for (std::size_t i = 0; i < n; ++i) jacobian[j][i] = constraint_affine[j]->coefficients[i];
  result.point = point;
  result.multipliers = multipliers;
  result.objective_value = objective_at_point;
  result.extremum = reduced_extremum_from_basis(fx, nullspace_basis_rational(jacobian));
  result.verified = true;
  return result;
}

LagrangeInequalityResult lagrange_kkt_inequality(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const std::vector<Expression>& vars, bool maximize) {
  LagrangeInequalityResult result;
  bool distinct = vars.size() >= 2;
  for (std::size_t i = 0; i < vars.size(); ++i) {
    if (vars[i].is_null()) distinct = false;
    for (std::size_t j = i + 1; j < vars.size(); ++j)
      if (expr_equal(vars[i], vars[j])) distinct = false;
  }
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() || !distinct) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeKktInequalityNeedsVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeKktInequalityConstraintValueNotRational;
    return result;
  }
  std::vector<DiffVar> dv;
  for (const Expression& v : vars) dv.push_back(diff_var(v));
  const GradientResult grad_f = gradient(objective, dv);
  if (!grad_f.complete()) {
    result.failure = grad_f.failure;
    result.reason = grad_f.reason;
    return result;
  }
  const GradientResult grad_g = gradient(constraint, dv);
  if (!grad_g.complete()) {
    result.failure = grad_g.failure;
    result.reason = grad_g.reason;
    return result;
  }
  const std::size_t n = vars.size();
  std::vector<std::optional<AffineCoefficientsN>> fx(n), gx(n);
  for (std::size_t i = 0; i < n; ++i) {
    fx[i] = affine_coefficients_n(grad_f.components[i], vars);
    gx[i] = affine_coefficients_n(grad_g.components[i], vars);
    if (!fx[i] || !gx[i]) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    for (const Rational& coeff : gx[i]->coefficients)
      if (!coeff.is_zero()) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
  }
  const auto constraint_affine = affine_coefficients_n(constraint, vars);
  if (!constraint_affine) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  bool any_coeff = false;
  for (const Rational& coeff : constraint_affine->coefficients)
    if (!coeff.is_zero()) any_coeff = true;
  if (!any_coeff) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const auto matches_direction = [](LagrangeExtremumKind kind, bool maximize) {
    return maximize ? kind == LagrangeExtremumKind::LocalMaximum
                    : kind == LagrangeExtremumKind::LocalMinimum;
  };
  // Candidato ATIVO: KKT de igualdade g=c (sistema linear n+1).
  {
    std::vector<Vector> rows;
    Vector rhs;
    for (std::size_t i = 0; i < n; ++i) {
      Vector row;
      for (std::size_t j = 0; j < n; ++j) row.push_back(rational_expr(fx[i]->coefficients[j]));
      row.push_back(negated_rational_expr(gx[i]->constant_term));
      rows.push_back(std::move(row));
      rhs.push_back(negated_rational_expr(fx[i]->constant_term));
    }
    Vector last_row;
    for (const Rational& coeff : constraint_affine->coefficients)
      last_row.push_back(rational_expr(coeff));
    last_row.push_back(number(0));
    rows.push_back(std::move(last_row));
    const Expression crhs = n_evaluate(make_add({constraint_value,
                                                 make_mul({number(-1),
                                                           rational_expr(constraint_affine->constant_term)})}));
    const auto rhs_value = crhs.is_null() ? std::nullopt : crhs.try_rational();
    if (rhs_value) {
      rhs.push_back(rational_expr(*rhs_value));
      const auto matrix_result = Matrix::from_rows(rows);
      if (ok(matrix_result)) {
        const LinearSolution solution = linear_solve(value_of(matrix_result), rhs);
        if (solution.unique() && solution.particular.size() == n + 1) {
          Vector point(solution.particular.begin(),
                       solution.particular.begin() + static_cast<long long>(n));
          const Expression multiplier = solution.particular[n];
          const auto lambda = multiplier.try_rational();
          bool verified_ok = lambda.has_value();
          if (lambda) verified_ok = verified_ok && ((maximize && lambda->sign() >= 0) ||
                                                    (!maximize && lambda->sign() <= 0));
          for (std::size_t i = 0; i < n && verified_ok; ++i)
            verified_ok = proven_zero_n(
                make_add({grad_f.components[i],
                          make_mul({number(-1), multiplier, grad_g.components[i]})}),
                vars, point);
          verified_ok = verified_ok && proven_zero_n(
              make_add({constraint, make_mul({number(-1), constraint_value})}), vars, point);
          std::vector<Replacement> reps;
          for (std::size_t i = 0; i < n; ++i) reps.push_back({vars[i], point[i]});
          const Expression objective_at_point = n_evaluate(substitute(objective, reps));
          const LagrangeExtremumKind extremum = reduced_extremum_from_basis(
              fx, nullspace_basis_rational({constraint_affine->coefficients}));
          if (verified_ok && !objective_at_point.is_null() && matches_direction(extremum, maximize)) {
            result.point = point;
            result.multiplier = multiplier;
            result.objective_value = objective_at_point;
            result.extremum = extremum;
            result.constraint_active = true;
            result.verified = true;
            return result;
          }
        }
      }
    }
  }
  // Candidato INATIVO: nabla f = 0, lambda = 0, g(ponto) < c estrito.
  {
    std::vector<Vector> rows;
    Vector rhs;
    for (std::size_t i = 0; i < n; ++i) {
      Vector row;
      for (std::size_t j = 0; j < n; ++j) row.push_back(rational_expr(fx[i]->coefficients[j]));
      rows.push_back(std::move(row));
      rhs.push_back(negated_rational_expr(fx[i]->constant_term));
    }
    const auto matrix_result = Matrix::from_rows(rows);
    if (ok(matrix_result)) {
      const LinearSolution solution = linear_solve(value_of(matrix_result), rhs);
      if (solution.unique() && solution.particular.size() == n) {
        const Vector& point = solution.particular;
        bool verified_ok = true;
        for (std::size_t i = 0; i < n && verified_ok; ++i)
          verified_ok = proven_zero_n(grad_f.components[i], vars, point);
        std::vector<Replacement> reps;
        for (std::size_t i = 0; i < n; ++i) reps.push_back({vars[i], point[i]});
        const Expression g_at_point = n_evaluate(substitute(constraint, reps));
        const auto g_value = g_at_point.is_null() ? std::nullopt : g_at_point.try_rational();
        const Expression objective_at_point = n_evaluate(substitute(objective, reps));
        const std::optional<Rational> diff =
            g_value ? std::optional<Rational>(canon_rat_sub(*g_value, *target))
                    : std::nullopt;
        std::vector<std::vector<Rational>> identity(n, std::vector<Rational>(n, Rational(0)));
        for (std::size_t i = 0; i < n; ++i) identity[i][i] = Rational(1);
        const LagrangeExtremumKind extremum = reduced_extremum_from_basis(fx, identity);
        if (verified_ok && g_value && diff && diff->sign() < 0 && !objective_at_point.is_null() &&
            matches_direction(extremum, maximize)) {
          result.point = point;
          result.multiplier = number(0);
          result.objective_value = objective_at_point;
          result.extremum = extremum;
          result.constraint_active = false;
          result.verified = true;
          return result;
        }
      }
    }
  }
  result.failure = FailureKind::NotSupported;
  return result;
}

// --- L-COV residual: KKT de desigualdade com m>=2 restricoes afins ------------------
// Enumeracao de todos os subconjuntos de restricoes ativas (2^m, m<=6).
// Cada subconjunto resolve o sistema KKT linear de igualdade; a
// verificacao reusa proven_zero_n/substituicao nos originais e a
// segunda ordem de reduced_extremum_from_basis sobre o nucleo dos
// gradientes ativos. Nucleos vazios com restricoes ativas (posto n)
// sao aceitos por primeira ordem: deslocamentos viaveis satisfazem
// nabla g_j . d <= 0 e, com sinais KKT, nabla f . d <= 0 (max) ou
// >= 0 (min). Entre candidatos verificados, o de melhor valor em Q.
LagrangeInequalitiesResult lagrange_kkt_inequalities(
    const Expression& objective, const std::vector<Expression>& constraints,
    const std::vector<Expression>& constraint_values,
    const std::vector<Expression>& vars, bool maximize) {
  LagrangeInequalitiesResult result;
  bool vars_ok = vars.size() >= 2;
  for (std::size_t i = 0; i < vars.size(); ++i) {
    if (vars[i].is_null()) vars_ok = false;
    for (std::size_t j = i + 1; j < vars.size(); ++j)
      if (expr_equal(vars[i], vars[j])) vars_ok = false;
  }
  if (!vars_ok) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeKktInequalitiesNeedsVars;
    return result;
  }
  bool constraints_ok = constraints.size() >= 2 && constraints.size() == constraint_values.size();
  for (std::size_t i = 0; i < constraints.size(); ++i)
    if (constraints[i].is_null() || constraint_values[i].is_null()) constraints_ok = false;
  if (objective.is_null() || !constraints_ok) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeKktInequalitiesNeedsConstraints;
    return result;
  }
  for (const Expression& cv : constraint_values) {
    if (!cv.try_rational()) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::LagrangeKktInequalitiesConstraintValueNotRational;
      return result;
    }
  }
  const std::size_t n = vars.size();
  const std::size_t m = constraints.size();
  if (m > 6) {  // teto de enumeracao 2^m declarado no header
    result.failure = FailureKind::NotSupported;
    return result;
  }
  std::vector<DiffVar> dv;
  for (const Expression& v : vars) dv.push_back(diff_var(v));
  const GradientResult grad_f = gradient(objective, dv);
  if (!grad_f.complete()) {
    result.failure = grad_f.failure;
    result.reason = grad_f.reason;
    return result;
  }
  std::vector<std::optional<AffineCoefficientsN>> fx(n);
  for (std::size_t i = 0; i < n; ++i) {
    fx[i] = affine_coefficients_n(grad_f.components[i], vars);
    if (!fx[i]) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
  }
  std::vector<GradientResult> grad_gs(m);
  std::vector<std::vector<std::optional<AffineCoefficientsN>>> gx(m);
  std::vector<std::optional<AffineCoefficientsN>> constraint_affine(m);
  for (std::size_t j = 0; j < m; ++j) {
    grad_gs[j] = gradient(constraints[j], dv);
    if (!grad_gs[j].complete()) {
      result.failure = grad_gs[j].failure;
      result.reason = grad_gs[j].reason;
      return result;
    }
    gx[j].assign(n, std::nullopt);
    for (std::size_t i = 0; i < n; ++i) {
      gx[j][i] = affine_coefficients_n(grad_gs[j].components[i], vars);
      if (!gx[j][i]) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
      for (const Rational& coeff : gx[j][i]->coefficients)
        if (!coeff.is_zero()) {
          result.failure = FailureKind::NotSupported;  // nabla g_j nao constante
          return result;
        }
    }
    constraint_affine[j] = affine_coefficients_n(constraints[j], vars);
    if (!constraint_affine[j]) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    bool any = false;
    for (const Rational& coeff : constraint_affine[j]->coefficients)
      if (!coeff.is_zero()) any = true;
    if (!any) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
  }
  struct Candidate {
    Vector point;
    Vector multipliers;
    Expression objective_value;
    LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
    std::vector<bool> active;
  };
  std::vector<Candidate> candidates;
  const std::size_t total_masks = std::size_t(1) << m;
  for (std::size_t mask = 0; mask < total_masks; ++mask) {
    std::vector<std::size_t> active_idx;
    for (std::size_t j = 0; j < m; ++j)
      if ((mask & (std::size_t(1) << j)) != 0) active_idx.push_back(j);
    const std::size_t s = active_idx.size();
    std::vector<Vector> rows;
    Vector rhs;
    for (std::size_t i = 0; i < n; ++i) {
      Vector row;
      for (std::size_t j = 0; j < n; ++j) row.push_back(rational_expr(fx[i]->coefficients[j]));
      for (const std::size_t j : active_idx)
        row.push_back(negated_rational_expr(gx[j][i]->constant_term));
      rows.push_back(std::move(row));
      rhs.push_back(negated_rational_expr(fx[i]->constant_term));
    }
    bool rhs_ok = true;
    for (const std::size_t j : active_idx) {
      Vector row;
      for (const Rational& coeff : constraint_affine[j]->coefficients)
        row.push_back(rational_expr(coeff));
      for (std::size_t t = 0; t < s; ++t) row.push_back(number(0));
      rows.push_back(std::move(row));
      const Expression crhs = n_evaluate(make_add({constraint_values[j],
                                                   make_mul({number(-1),
                                                             rational_expr(constraint_affine[j]->constant_term)})}));
      const auto rhs_value = crhs.is_null() ? std::nullopt : crhs.try_rational();
      if (!rhs_value) {
        rhs_ok = false;
        break;
      }
      rhs.push_back(rational_expr(*rhs_value));
    }
    if (!rhs_ok) continue;
    const auto matrix_result = Matrix::from_rows(rows);
    if (!ok(matrix_result)) continue;
    const LinearSolution solution = linear_solve(value_of(matrix_result), rhs);
    if (!solution.unique() || solution.particular.size() != n + s) continue;
    Vector point(solution.particular.begin(), solution.particular.begin() + static_cast<long long>(n));
    std::vector<Expression> active_lambdas(solution.particular.begin() + static_cast<long long>(n),
                                           solution.particular.end());
    bool sign_ok = true;
    for (const Expression& lam_expr : active_lambdas) {
      const auto lam = lam_expr.try_rational();
      if (!lam || (maximize && lam->sign() < 0) || (!maximize && lam->sign() > 0)) sign_ok = false;
    }
    if (!sign_ok) continue;
    std::vector<Replacement> reps;
    for (std::size_t i = 0; i < n; ++i) reps.push_back({vars[i], point[i]});
    bool verified_ok = true;
    for (std::size_t i = 0; i < n && verified_ok; ++i) {
      Expression expr = grad_f.components[i];
      for (std::size_t t = 0; t < s && verified_ok; ++t)
        expr = make_add({expr, make_mul({number(-1), active_lambdas[t], grad_gs[active_idx[t]].components[i]})});
      verified_ok = proven_zero_n(expr, vars, point);
    }
    for (std::size_t t = 0; t < s && verified_ok; ++t) {
      const std::size_t j = active_idx[t];
      verified_ok = proven_zero_n(make_add({constraints[j], make_mul({number(-1), constraint_values[j]})}),
                                  vars, point);
    }
    if (!verified_ok) continue;
    bool inactive_ok = true;
    for (std::size_t j = 0; j < m && inactive_ok; ++j) {
      if ((mask & (std::size_t(1) << j)) != 0) continue;
      const Expression g_at = n_evaluate(substitute(constraints[j], reps));
      const auto g_value = g_at.is_null() ? std::nullopt : g_at.try_rational();
      const auto target = constraint_values[j].try_rational();
      if (!g_value || !target || canon_rat_sub(*g_value, *target).sign() >= 0) inactive_ok = false;
    }
    if (!inactive_ok) continue;
    const Expression objective_at_point = n_evaluate(substitute(objective, reps));
    if (objective_at_point.is_null()) continue;
    std::vector<std::vector<Rational>> jacobian;
    for (const std::size_t j : active_idx) jacobian.push_back(constraint_affine[j]->coefficients);
    auto basis = nullspace_basis_rational(jacobian);
    if (s == 0) {  // sem restricoes ativas: Hessiana plena (base identidade)
      basis.assign(n, std::vector<Rational>(n, Rational(0)));
      for (std::size_t i = 0; i < n; ++i) basis[i][i] = Rational(1);
    }
    LagrangeExtremumKind extremum = LagrangeExtremumKind::StationaryOnly;
    if (s > 0 && basis.empty()) {
      // Posto n: o ponto e isolado pelas restricoes ativas; primeira ordem basta.
      extremum = maximize ? LagrangeExtremumKind::LocalMaximum
                          : LagrangeExtremumKind::LocalMinimum;
    } else {
      extremum = reduced_extremum_from_basis(fx, basis);
      if (maximize ? extremum != LagrangeExtremumKind::LocalMaximum
                   : extremum != LagrangeExtremumKind::LocalMinimum)
        continue;
    }
    Candidate candidate;
    candidate.point = point;
    candidate.multipliers.assign(m, number(0));
    for (std::size_t t = 0; t < s; ++t) candidate.multipliers[active_idx[t]] = active_lambdas[t];
    candidate.objective_value = objective_at_point;
    candidate.extremum = extremum;
    candidate.active.assign(m, false);
    for (const std::size_t j : active_idx) candidate.active[j] = true;
    candidates.push_back(std::move(candidate));
  }
  if (candidates.empty()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  // Melhor valor objetivo em Q quando todos fecham em Q; senão, primeiro da enumeracao.
  std::size_t best = 0;
  bool all_rational = true;
  for (const Candidate& cand : candidates)
    if (!cand.objective_value.try_rational()) all_rational = false;
  if (all_rational && candidates.size() > 1) {
    for (std::size_t i = 1; i < candidates.size(); ++i) {
      const auto value = candidates[i].objective_value.try_rational();
      const auto best_value = candidates[best].objective_value.try_rational();
      if (value && best_value &&
          ((maximize && canon_rat_sub(*value, *best_value).sign() > 0) ||
           (!maximize && canon_rat_sub(*value, *best_value).sign() < 0)))
        best = i;
    }
  }
  result.point = candidates[best].point;
  result.multipliers = candidates[best].multipliers;
  result.objective_value = candidates[best].objective_value;
  result.extremum = candidates[best].extremum;
  result.active = candidates[best].active;
  result.verified = true;
  return result;
}

// --- L-COV residual: Gauss na esfera -------------------------------------------------
GaussTheoremSphereResult gauss_theorem_sphere(const Expression& field, const Expression& x,
                                              const Expression& y, const Expression& z,
                                              const Expression& radius, const Expression& r_var,
                                              const Expression& phi_var,
                                              const Expression& theta_var) {
  GaussTheoremSphereResult result;
  if (x.is_null() || y.is_null() || z.is_null() || r_var.is_null() || phi_var.is_null() ||
      theta_var.is_null() || expr_equal(x, y) || expr_equal(x, z) || expr_equal(y, z) ||
      expr_equal(x, r_var) || expr_equal(x, phi_var) || expr_equal(x, theta_var) ||
      expr_equal(y, r_var) || expr_equal(y, phi_var) || expr_equal(y, theta_var) ||
      expr_equal(z, r_var) || expr_equal(z, phi_var) || expr_equal(z, theta_var) ||
      expr_equal(r_var, phi_var) || expr_equal(r_var, theta_var) ||
      expr_equal(phi_var, theta_var)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremSphereVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremSphereNeedsThreeComponents;
    return result;
  }
  const auto radius_value = radius.try_rational();
  if (!radius_value || radius_value->sign() <= 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremSphereRadiusNotPositive;
    return result;
  }
  const VectorFieldOutcome div = divergence(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!div.ok()) {
    result.failure = div.failure;
    result.reason = div.reason;
    return result;
  }
  result.divergence_value = div.value[0];
  const Expression sin_phi = make_fn(FnKind::Sin, {phi_var});
  const Expression cos_phi = make_fn(FnKind::Cos, {phi_var});
  const Expression cos_theta = make_fn(FnKind::Cos, {theta_var});
  const Expression sin_theta = make_fn(FnKind::Sin, {theta_var});
  const std::vector<Expression> spherical{
      make_mul({r_var, sin_phi, cos_theta}), make_mul({r_var, sin_phi, sin_theta}),
      make_mul({r_var, cos_phi})};
  const Expression spherical_list = list(spherical);
  const JacobianResult jac =
      jacobian(spherical_list, {diff_var(r_var), diff_var(phi_var), diff_var(theta_var)});
  if (!jac.complete()) {
    result.failure = jac.failure;
    result.reason = jac.reason;
    return result;
  }
  const DetResult det = determinant(jac.jacobian);
  if (det.failure != FailureKind::None || det.value.is_null()) {
    result.failure = det.failure;
    return result;
  }
  // Prova do fator de volume: det J = r^2*sin(phi) por expand+equivalent.
  const Expression volume_factor = make_mul({make_pow(r_var, number(2)), sin_phi});
  if (!equivalent(expand(det.value), expand(volume_factor))) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Replacement> polar_replacements{{x, spherical[0]}, {y, spherical[1]},
                                                    {z, spherical[2]}};
  const Expression div_polar = substitute(result.divergence_value, polar_replacements);
  if (div_polar.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const IntegrationResult volume = integrate_iterated(
      make_mul({div_polar, volume_factor}),
      std::vector<IteratedRange>{{r_var, number(0), radius}, {phi_var, number(0), constant("pi")},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (volume.failure != FailureKind::None || volume.value.is_null()) {
    result.failure = volume.failure;
    return result;
  }
  result.volume_integral = volume.value;
  // Fluxo: elemento de area = d_phi X x d_theta X avaliado em r=R, por derivadas
  // formais (produto vetorial construido abaixo), sem fator pre-assumido.
  std::vector<Expression> d_phi, d_theta;
  for (const Expression& component : spherical) {
    const DiffComponentOutcome dp = diff_component(component, DiffVar{phi_var, number(1)});
    const DiffComponentOutcome dt = diff_component(component, DiffVar{theta_var, number(1)});
    if (dp.value.is_null() || dt.value.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    d_phi.push_back(dp.value);
    d_theta.push_back(dt.value);
  }
  const auto cross_component = [](const Expression& a, const Expression& b,
                                  const Expression& c, const Expression& d) {
    return make_add({make_mul({a, b}), make_mul({number(-1), c, d})});
  };
  const std::vector<Expression> cross{
      cross_component(d_phi[1], d_theta[2], d_phi[2], d_theta[1]),
      cross_component(d_phi[2], d_theta[0], d_phi[0], d_theta[2]),
      cross_component(d_phi[0], d_theta[1], d_phi[1], d_theta[0])};
  const std::vector<Replacement> at_radius{{r_var, radius}};
  Expression flux_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression f_on = substitute(ast_arg_at(field, static_cast<long long>(i)),
                                       polar_replacements);
    const Expression cross_on = substitute(cross[i], at_radius);
    if (f_on.is_null() || cross_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    // F esta em coordenadas cartesianas; o elemento de area ja esta em r=R,
    // mas F precisa ser avaliado na esfera (r=R) e nao em r generico.
    const Expression f_on_sphere = substitute(f_on, at_radius);
    if (f_on_sphere.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({f_on_sphere, cross_on});
    flux_integrand = flux_integrand.is_null() ? term : make_add({flux_integrand, term});
  }
  const IntegrationResult flux = integrate_iterated(
      flux_integrand,
      std::vector<IteratedRange>{{phi_var, number(0), constant("pi")},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (flux.failure != FailureKind::None || flux.value.is_null()) {
    result.failure = flux.failure;
    return result;
  }
  result.flux = flux.value;
  result.verified = equivalent(expand(result.volume_integral), expand(result.flux));
  return result;
}

// --- L-COV residual: Gauss num elipsoide ------------------------------------
GaussTheoremEllipsoidResult gauss_theorem_ellipsoid(const Expression& field, const Expression& x,
                                                    const Expression& y, const Expression& z,
                                                    const Expression& a, const Expression& b,
                                                    const Expression& c, const Expression& r_var,
                                                    const Expression& phi_var,
                                                    const Expression& theta_var) {
  GaussTheoremEllipsoidResult result;
  if (x.is_null() || y.is_null() || z.is_null() || r_var.is_null() || phi_var.is_null() ||
      theta_var.is_null() || expr_equal(x, y) || expr_equal(x, z) || expr_equal(y, z) ||
      expr_equal(x, r_var) || expr_equal(x, phi_var) || expr_equal(x, theta_var) ||
      expr_equal(y, r_var) || expr_equal(y, phi_var) || expr_equal(y, theta_var) ||
      expr_equal(z, r_var) || expr_equal(z, phi_var) || expr_equal(z, theta_var) ||
      expr_equal(r_var, phi_var) || expr_equal(r_var, theta_var) || expr_equal(phi_var, theta_var)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremEllipsoidVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremEllipsoidNeedsThreeComponents;
    return result;
  }
  for (const Expression& semi_axis : {a, b, c}) {
    const auto value = semi_axis.try_rational();
    if (!value || value->sign() <= 0) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::GaussTheoremEllipsoidRadiusNotPositive;
      return result;
    }
  }
  const VectorFieldOutcome div = divergence(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!div.ok()) {
    result.failure = div.failure;
    result.reason = div.reason;
    return result;
  }
  result.divergence_value = div.value[0];
  const Expression sin_phi = make_fn(FnKind::Sin, {phi_var});
  const Expression cos_phi = make_fn(FnKind::Cos, {phi_var});
  const Expression cos_theta = make_fn(FnKind::Cos, {theta_var});
  const Expression sin_theta = make_fn(FnKind::Sin, {theta_var});
  // Mudanca de variaveis da esfera unitaria: (r,phi,theta) ->
  // (a*r*sin(phi)*cos(theta), b*r*sin(phi)*sin(theta), c*r*cos(phi)).
  const std::vector<Expression> ellipsoid{
      make_mul({a, r_var, sin_phi, cos_theta}), make_mul({b, r_var, sin_phi, sin_theta}),
      make_mul({c, r_var, cos_phi})};
  const JacobianResult jac =
      jacobian(list(ellipsoid), {diff_var(r_var), diff_var(phi_var), diff_var(theta_var)});
  if (!jac.complete()) {
    result.failure = jac.failure;
    result.reason = jac.reason;
    return result;
  }
  const DetResult det = determinant(jac.jacobian);
  if (det.failure != FailureKind::None || det.value.is_null()) {
    result.failure = det.failure;
    return result;
  }
  const Expression volume_factor =
      make_mul({a, b, c, make_pow(r_var, number(2)), sin_phi});
  if (!equivalent(expand(det.value), expand(volume_factor))) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Replacement> ellipsoid_replacements{{x, ellipsoid[0]}, {y, ellipsoid[1]},
                                                       {z, ellipsoid[2]}};
  const Expression div_ellipsoid = substitute(result.divergence_value, ellipsoid_replacements);
  if (div_ellipsoid.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const IntegrationResult volume = integrate_iterated(
      make_mul({div_ellipsoid, volume_factor}),
      std::vector<IteratedRange>{{r_var, number(0), number(1)}, {phi_var, number(0), constant("pi")},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (volume.failure != FailureKind::None || volume.value.is_null()) {
    result.failure = volume.failure;
    return result;
  }
  result.volume_integral = volume.value;
  // Fluxo: elemento de area = d_phi X x d_theta X avaliado em r=1.
  std::vector<Expression> d_phi, d_theta;
  for (const Expression& component : ellipsoid) {
    const DiffComponentOutcome dp = diff_component(component, DiffVar{phi_var, number(1)});
    const DiffComponentOutcome dt = diff_component(component, DiffVar{theta_var, number(1)});
    if (dp.value.is_null() || dt.value.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    d_phi.push_back(dp.value);
    d_theta.push_back(dt.value);
  }
  const auto cross_component = [](const Expression& aa, const Expression& bb,
                                  const Expression& cc, const Expression& dd) {
    return make_add({make_mul({aa, bb}), make_mul({number(-1), cc, dd})});
  };
  const std::vector<Expression> cross{
      cross_component(d_phi[1], d_theta[2], d_phi[2], d_theta[1]),
      cross_component(d_phi[2], d_theta[0], d_phi[0], d_theta[2]),
      cross_component(d_phi[0], d_theta[1], d_phi[1], d_theta[0])};
  const std::vector<Replacement> at_unit{{r_var, number(1)}};
  Expression flux_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression f_on = substitute(ast_arg_at(field, static_cast<long long>(i)),
                                       ellipsoid_replacements);
    const Expression cross_on = substitute(cross[i], at_unit);
    if (f_on.is_null() || cross_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression f_on_surface = substitute(f_on, at_unit);
    if (f_on_surface.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({f_on_surface, cross_on});
    flux_integrand = flux_integrand.is_null() ? term : make_add({flux_integrand, term});
  }
  const IntegrationResult flux = integrate_iterated(
      flux_integrand,
      std::vector<IteratedRange>{{phi_var, number(0), constant("pi")},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (flux.failure != FailureKind::None || flux.value.is_null()) {
    result.failure = flux.failure;
    return result;
  }
  result.flux = flux.value;
  result.verified = equivalent(expand(result.volume_integral), expand(result.flux));
  return result;
}

// --- L-COV residual: Gauss num elipsoide deslocado --------------------
// Parametrizacao (cx + a*r*sin(phi)*cos(theta), cy + b*r*sin(phi)*sin(theta),
// cz + c*r*cos(phi)): a translacao nao altera o Jacobiano (det J provado
// igual ao do elipsoide centrado) nem as derivadas parciais, mas entra na
// avaliacao de F/divergencia na superficie e no volume.
GaussTheoremEllipsoidOffsetResult gauss_theorem_ellipsoid_offset(
    const Expression& field, const Expression& x, const Expression& y,
    const Expression& z, const Expression& cx, const Expression& cy,
    const Expression& cz, const Expression& a, const Expression& b,
    const Expression& c, const Expression& r_var, const Expression& phi_var,
    const Expression& theta_var) {
  GaussTheoremEllipsoidOffsetResult result;
  if (x.is_null() || y.is_null() || z.is_null() || r_var.is_null() || phi_var.is_null() ||
      theta_var.is_null() || cx.is_null() || cy.is_null() || cz.is_null() ||
      expr_equal(x, y) || expr_equal(x, z) || expr_equal(y, z) || expr_equal(x, r_var) ||
      expr_equal(x, phi_var) || expr_equal(x, theta_var) || expr_equal(y, r_var) ||
      expr_equal(y, phi_var) || expr_equal(y, theta_var) || expr_equal(z, r_var) ||
      expr_equal(z, phi_var) || expr_equal(z, theta_var) || expr_equal(r_var, phi_var) ||
      expr_equal(r_var, theta_var) || expr_equal(phi_var, theta_var)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremEllipsoidOffsetVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremEllipsoidOffsetNeedsThreeComponents;
    return result;
  }
  for (const Expression& center : {cx, cy, cz}) {
    if (!center.try_rational()) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::GaussTheoremEllipsoidOffsetCenterNotRational;
      return result;
    }
  }
  for (const Expression& semi_axis : {a, b, c}) {
    const auto value = semi_axis.try_rational();
    if (!value || value->sign() <= 0) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::GaussTheoremEllipsoidOffsetRadiusNotPositive;
      return result;
    }
  }
  const VectorFieldOutcome div = divergence(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!div.ok()) {
    result.failure = div.failure;
    result.reason = div.reason;
    return result;
  }
  result.divergence_value = div.value[0];
  const Expression sin_phi = make_fn(FnKind::Sin, {phi_var});
  const Expression cos_phi = make_fn(FnKind::Cos, {phi_var});
  const Expression cos_theta = make_fn(FnKind::Cos, {theta_var});
  const Expression sin_theta = make_fn(FnKind::Sin, {theta_var});
  const std::vector<Expression> ellipsoid{
      make_add({cx, make_mul({a, r_var, sin_phi, cos_theta})}),
      make_add({cy, make_mul({b, r_var, sin_phi, sin_theta})}),
      make_add({cz, make_mul({c, r_var, cos_phi})})};
  const JacobianResult jac =
      jacobian(list(ellipsoid), {diff_var(r_var), diff_var(phi_var), diff_var(theta_var)});
  if (!jac.complete()) {
    result.failure = jac.failure;
    result.reason = jac.reason;
    return result;
  }
  const DetResult det = determinant(jac.jacobian);
  if (det.failure != FailureKind::None || det.value.is_null()) {
    result.failure = det.failure;
    return result;
  }
  const Expression volume_factor =
      make_mul({a, b, c, make_pow(r_var, number(2)), sin_phi});
  if (!equivalent(expand(det.value), expand(volume_factor))) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Replacement> ellipsoid_replacements{{x, ellipsoid[0]}, {y, ellipsoid[1]},
                                                       {z, ellipsoid[2]}};
  const Expression div_ellipsoid = substitute(result.divergence_value, ellipsoid_replacements);
  if (div_ellipsoid.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const IntegrationResult volume = integrate_iterated(
      make_mul({div_ellipsoid, volume_factor}),
      std::vector<IteratedRange>{{r_var, number(0), number(1)}, {phi_var, number(0), constant("pi")},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (volume.failure != FailureKind::None || volume.value.is_null()) {
    result.failure = volume.failure;
    return result;
  }
  result.volume_integral = volume.value;
  std::vector<Expression> d_phi, d_theta;
  for (const Expression& component : ellipsoid) {
    const DiffComponentOutcome dp = diff_component(component, DiffVar{phi_var, number(1)});
    const DiffComponentOutcome dt = diff_component(component, DiffVar{theta_var, number(1)});
    if (dp.value.is_null() || dt.value.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    d_phi.push_back(dp.value);
    d_theta.push_back(dt.value);
  }
  const auto cross_component = [](const Expression& aa, const Expression& bb,
                                  const Expression& cc, const Expression& dd) {
    return make_add({make_mul({aa, bb}), make_mul({number(-1), cc, dd})});
  };
  const std::vector<Expression> cross{
      cross_component(d_phi[1], d_theta[2], d_phi[2], d_theta[1]),
      cross_component(d_phi[2], d_theta[0], d_phi[0], d_theta[2]),
      cross_component(d_phi[0], d_theta[1], d_phi[1], d_theta[0])};
  const std::vector<Replacement> at_unit{{r_var, number(1)}};
  Expression flux_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression f_on = substitute(ast_arg_at(field, static_cast<long long>(i)),
                                       ellipsoid_replacements);
    const Expression cross_on = substitute(cross[i], at_unit);
    if (f_on.is_null() || cross_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression f_on_surface = substitute(f_on, at_unit);
    if (f_on_surface.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({f_on_surface, cross_on});
    flux_integrand = flux_integrand.is_null() ? term : make_add({flux_integrand, term});
  }
  const IntegrationResult flux = integrate_iterated(
      flux_integrand,
      std::vector<IteratedRange>{{phi_var, number(0), constant("pi")},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (flux.failure != FailureKind::None || flux.value.is_null()) {
    result.failure = flux.failure;
    return result;
  }
  result.flux = flux.value;
  result.verified = equivalent(expand(result.volume_integral), expand(result.flux));
  return result;
}

// --- L-COV residual: Gauss num paraboloides z=x^2+y^2 ------------------------
// Volume em polares (det J provado igual a r) vs fluxo pelas TRES faces
// da fronteira: paraboloide X(r,theta)=(r*cos, r*sin, r^2) via
// X_r x X_theta, base z=0 via normal (0,0,-1), e parede cilindrica
// r=R via X(theta,z) com elemento X_theta x X_z (normal radial
// exterior). Omitir o cilindro quebraria o teorema para a regiao
// definida pelo conjunto (ver o header).
GaussTheoremParaboloidResult gauss_theorem_paraboloid(const Expression& field,
                                                      const Expression& x,
                                                      const Expression& y,
                                                      const Expression& z,
                                                      const Expression& radius,
                                                      const Expression& r_var,
                                                      const Expression& theta_var) {
  GaussTheoremParaboloidResult result;
  if (x.is_null() || y.is_null() || z.is_null() || r_var.is_null() || theta_var.is_null() ||
      expr_equal(x, y) || expr_equal(x, z) || expr_equal(y, z) || expr_equal(x, r_var) ||
      expr_equal(x, theta_var) || expr_equal(y, r_var) || expr_equal(y, theta_var) ||
      expr_equal(z, r_var) || expr_equal(z, theta_var) || expr_equal(r_var, theta_var)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremParaboloidVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremParaboloidNeedsThreeComponents;
    return result;
  }
  const auto radius_value = radius.try_rational();
  if (!radius_value || radius_value->sign() <= 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::GaussTheoremParaboloidRadiusNotPositive;
    return result;
  }
  const VectorFieldOutcome div = divergence(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!div.ok()) {
    result.failure = div.failure;
    result.reason = div.reason;
    return result;
  }
  result.divergence_value = div.value[0];
  const Expression cos_theta = make_fn(FnKind::Cos, {theta_var});
  const Expression sin_theta = make_fn(FnKind::Sin, {theta_var});
  const Expression two_pi = make_mul({number(2), constant("pi")});
  // Volume: (r,theta,z) -> (r*cos, r*sin, z); det J provado igual a r.
  const std::vector<Expression> polar{
      make_mul({r_var, cos_theta}), make_mul({r_var, sin_theta}), z};
  const JacobianResult jac =
      jacobian(list(polar), {diff_var(r_var), diff_var(theta_var), diff_var(z)});
  if (!jac.complete()) {
    result.failure = jac.failure;
    result.reason = jac.reason;
    return result;
  }
  const DetResult det = determinant(jac.jacobian);
  if (det.failure != FailureKind::None || det.value.is_null()) {
    result.failure = det.failure;
    return result;
  }
  const Expression volume_factor = r_var;
  const Expression expanded_det = expand(det.value);
  if (!equivalent(expanded_det, volume_factor) &&
      !equivalent(trig_reduce(expanded_det), volume_factor)) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Replacement> polar_replacements{{x, polar[0]}, {y, polar[1]}};
  const Expression div_polar = substitute(result.divergence_value, polar_replacements);
  if (div_polar.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const IntegrationResult volume = integrate_iterated(
      make_mul({div_polar, volume_factor}),
      std::vector<IteratedRange>{{theta_var, number(0), two_pi},
                                 {r_var, number(0), radius},
                                 {z, number(0), make_pow(r_var, number(2))}});
  if (volume.failure != FailureKind::None || volume.value.is_null()) {
    result.failure = volume.failure;
    return result;
  }
  result.volume_integral = volume.value;
  const auto cross_component = [](const Expression& a, const Expression& b,
                                  const Expression& c, const Expression& d) {
    return make_add({make_mul({a, b}), make_mul({number(-1), c, d})});
  };
  const auto cross_of = [&](const std::vector<Expression>& first,
                           const std::vector<Expression>& second) {
    return std::vector<Expression>{
        cross_component(first[1], second[2], first[2], second[1]),
        cross_component(first[2], second[0], first[0], second[2]),
        cross_component(first[0], second[1], first[1], second[0])};
  };
  const auto partials = [&](const std::vector<Expression>& surface,
                            const Expression& var) -> std::optional<std::vector<Expression>> {
    std::vector<Expression> out;
    for (const Expression& component : surface) {
      const DiffComponentOutcome d = diff_component(component, DiffVar{var, number(1)});
      if (d.value.is_null()) return std::nullopt;
      out.push_back(d.value);
    }
    return out;
  };
  // Fluxo no paraboloides: X(r,theta) = (r*cos, r*sin, r^2), X_r x X_theta
  // (componente z = r > 0: normal exterior, para fora da regiao abaixo).
  const std::vector<Expression> paraboloid{
      make_mul({r_var, cos_theta}), make_mul({r_var, sin_theta}), make_pow(r_var, number(2))};
  const auto d_r = partials(paraboloid, r_var);
  if (!d_r) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const auto d_theta = partials(paraboloid, theta_var);
  if (!d_theta) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Expression> cross_para = cross_of(*d_r, *d_theta);
  const std::vector<Replacement> on_paraboloid{{x, paraboloid[0]}, {y, paraboloid[1]},
                                              {z, paraboloid[2]}};
  Expression flux_paraboloid_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression f_on = substitute(ast_arg_at(field, static_cast<long long>(i)), on_paraboloid);
    if (f_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({f_on, cross_para[i]});
    flux_paraboloid_integrand =
        flux_paraboloid_integrand.is_null() ? term : make_add({flux_paraboloid_integrand, term});
  }
  const IntegrationResult flux_paraboloid = integrate_iterated(
      flux_paraboloid_integrand,
      std::vector<IteratedRange>{{theta_var, number(0), two_pi}, {r_var, number(0), radius}});
  if (flux_paraboloid.failure != FailureKind::None || flux_paraboloid.value.is_null()) {
    result.failure = flux_paraboloid.failure;
    return result;
  }
  // Fluxo na base z=0: normal (0,0,-1) => -F_z(x,y,0) * r em polares.
  const Expression fz_on_base = substitute(
      ast_arg_at(field, 2),
      std::vector<Replacement>{{x, polar[0]}, {y, polar[1]}, {z, number(0)}});
  if (fz_on_base.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const IntegrationResult flux_base = integrate_iterated(
      make_mul({number(-1), fz_on_base, r_var}),
      std::vector<IteratedRange>{{theta_var, number(0), two_pi}, {r_var, number(0), radius}});
  if (flux_base.failure != FailureKind::None || flux_base.value.is_null()) {
    result.failure = flux_base.failure;
    return result;
  }
  // Fluxo na parede cilindrica r=R: X(theta,z) = (R*cos, R*sin, z),
  // elemento X_theta x X_z (radial para fora).
  const std::vector<Expression> cylinder{
      make_mul({radius, cos_theta}), make_mul({radius, sin_theta}), z};
  const auto d_theta_cyl = partials(cylinder, theta_var);
  if (!d_theta_cyl) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const auto d_z_cyl = partials(cylinder, z);
  if (!d_z_cyl) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Expression> cross_cyl = cross_of(*d_theta_cyl, *d_z_cyl);
  const std::vector<Replacement> on_cylinder{{x, cylinder[0]}, {y, cylinder[1]}};
  Expression flux_cylinder_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression f_on = substitute(ast_arg_at(field, static_cast<long long>(i)), on_cylinder);
    if (f_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({f_on, cross_cyl[i]});
    flux_cylinder_integrand =
        flux_cylinder_integrand.is_null() ? term : make_add({flux_cylinder_integrand, term});
  }
  const IntegrationResult flux_cylinder = integrate_iterated(
      flux_cylinder_integrand,
      std::vector<IteratedRange>{{theta_var, number(0), two_pi},
                                 {z, number(0), make_pow(radius, number(2))}});
  if (flux_cylinder.failure != FailureKind::None || flux_cylinder.value.is_null()) {
    result.failure = flux_cylinder.failure;
    return result;
  }
  result.flux = make_add({flux_paraboloid.value, flux_base.value, flux_cylinder.value});
  result.verified = equivalent(expand(result.volume_integral), expand(result.flux));
  return result;
}

namespace {

// Integral de linha 3D: F.(dr/ds) sobre curva parametrizada (integrate_definite 1-D).
IntegrationResult line_integral_3d(const Expression& field, const Expression& curve,
                                   const Expression& x, const Expression& y,
                                   const Expression& z, const Expression& parameter,
                                   const Expression& lower, const Expression& upper) {
  Expression integrand;
  const std::vector<Expression> vars{x, y, z};
  for (std::size_t i = 0; i < 3; ++i) {
    const DiffComponentOutcome d = diff_component(ast_arg_at(curve, static_cast<long long>(i)),
                                                  DiffVar{parameter, number(1)});
    if (d.value.is_null()) return IntegrationResult{};
    const std::vector<Replacement> replacements{{x, ast_arg_at(curve, 0)},
                                                {y, ast_arg_at(curve, 1)},
                                                {z, ast_arg_at(curve, 2)}};
    const Expression f_on = substitute(ast_arg_at(field, static_cast<long long>(i)), replacements);
    if (f_on.is_null()) return IntegrationResult{};
    const Expression term = make_mul({f_on, d.value});
    integrand = integrand.is_null() ? term : make_add({integrand, term});
  }
  return integrate_definite(integrand, IteratedRange{parameter, lower, upper});
}

}  // namespace

// --- L-COV residual: Stokes 3D num triangulo plano -----------------------------------
StokesTheoremTriangleResult stokes_theorem_triangle(const Expression& field,
                                                     const Expression& x, const Expression& y,
                                                     const Expression& z,
                                                     const Expression& parameter) {
  StokesTheoremTriangleResult result;
  if (x.is_null() || y.is_null() || z.is_null() || parameter.is_null() || expr_equal(x, y) ||
      expr_equal(x, z) || expr_equal(y, z) || expr_equal(x, parameter) ||
      expr_equal(y, parameter) || expr_equal(z, parameter)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremTriangleVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremTriangleNeedsThreeComponents;
    return result;
  }
  const VectorFieldOutcome curl_out =
      curl(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!curl_out.ok()) {
    result.failure = curl_out.failure;
    result.reason = curl_out.reason;
    return result;
  }
  result.curl_value = curl_out.value;
  const Expression one_minus_x =
      make_add({number(1), make_mul({number(-1), x})});
  const IntegrationResult surface = integrate_iterated(
      curl_out.value[2],
      std::vector<IteratedRange>{{x, number(0), number(1)}, {y, number(0), one_minus_x}});
  if (surface.failure != FailureKind::None || surface.value.is_null()) {
    result.failure = surface.failure;
    return result;
  }
  result.surface_integral = surface.value;
  const Expression zero = number(0), one = number(1);
  const std::vector<Expression> sides{
      list({parameter, zero, zero}),
      list({make_add({one, make_mul({number(-1), parameter})}), parameter, zero}),
      list({zero, make_add({one, make_mul({number(-1), parameter})}), zero})};
  Expression circulation;
  for (const Expression& side : sides) {
    const IntegrationResult part =
        line_integral_3d(field, side, x, y, z, parameter, zero, one);
    if (part.failure != FailureKind::None || part.value.is_null()) {
      result.failure = part.failure;
      return result;
    }
    circulation = circulation.is_null() ? part.value : make_add({circulation, part.value});
  }
  result.circulation = circulation;
  result.verified = equivalent(expand(result.surface_integral), expand(result.circulation));
  return result;
}

// --- L-COV residual: Stokes num hemiesferio ---------------------------------
StokesTheoremHemisphereResult stokes_theorem_hemisphere(const Expression& field,
                                                         const Expression& x, const Expression& y,
                                                         const Expression& z, const Expression& radius,
                                                         const Expression& phi_var,
                                                         const Expression& theta_var,
                                                         const Expression& parameter) {
  StokesTheoremHemisphereResult result;
  if (x.is_null() || y.is_null() || z.is_null() || phi_var.is_null() || theta_var.is_null() ||
      parameter.is_null() || expr_equal(x, y) || expr_equal(x, z) || expr_equal(y, z) ||
      expr_equal(x, phi_var) || expr_equal(x, theta_var) || expr_equal(x, parameter) ||
      expr_equal(y, phi_var) || expr_equal(y, theta_var) || expr_equal(y, parameter) ||
      expr_equal(z, phi_var) || expr_equal(z, theta_var) || expr_equal(z, parameter) ||
      expr_equal(phi_var, theta_var) || expr_equal(phi_var, parameter) ||
      expr_equal(theta_var, parameter)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremHemisphereVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremHemisphereNeedsThreeComponents;
    return result;
  }
  const auto radius_value = radius.try_rational();
  if (!radius_value || radius_value->sign() <= 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremHemisphereRadiusNotPositive;
    return result;
  }
  const VectorFieldOutcome curl_out = curl(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!curl_out.ok()) {
    result.failure = curl_out.failure;
    result.reason = curl_out.reason;
    return result;
  }
  result.curl_value = curl_out.value;
  const Expression sin_phi = make_fn(FnKind::Sin, {phi_var});
  const Expression cos_phi = make_fn(FnKind::Cos, {phi_var});
  const Expression cos_theta = make_fn(FnKind::Cos, {theta_var});
  const Expression sin_theta = make_fn(FnKind::Sin, {theta_var});
  const std::vector<Expression> surface{
      make_mul({radius, sin_phi, cos_theta}), make_mul({radius, sin_phi, sin_theta}),
      make_mul({radius, cos_phi})};
  std::vector<Expression> d_phi, d_theta;
  for (const Expression& component : surface) {
    const DiffComponentOutcome dp = diff_component(component, DiffVar{phi_var, number(1)});
    const DiffComponentOutcome dt = diff_component(component, DiffVar{theta_var, number(1)});
    if (dp.value.is_null() || dt.value.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    d_phi.push_back(dp.value);
    d_theta.push_back(dt.value);
  }
  const auto cross_component = [](const Expression& aa, const Expression& bb,
                                  const Expression& cc, const Expression& dd) {
    return make_add({make_mul({aa, bb}), make_mul({number(-1), cc, dd})});
  };
  const std::vector<Expression> cross{
      cross_component(d_phi[1], d_theta[2], d_phi[2], d_theta[1]),
      cross_component(d_phi[2], d_theta[0], d_phi[0], d_theta[2]),
      cross_component(d_phi[0], d_theta[1], d_phi[1], d_theta[0])};
  const std::vector<Replacement> surface_replacements{{x, surface[0]}, {y, surface[1]},
                                                     {z, surface[2]}};
  Expression surface_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression curl_on = substitute(result.curl_value[i], surface_replacements);
    if (curl_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({curl_on, cross[i]});
    surface_integrand = surface_integrand.is_null() ? term : make_add({surface_integrand, term});
  }
  const IntegrationResult surface_integral = integrate_iterated(
      surface_integrand,
      std::vector<IteratedRange>{{phi_var, number(0), make_mul({rational(1, 2), constant("pi")})},
                                 {theta_var, number(0), make_mul({number(2), constant("pi")})}});
  if (surface_integral.failure != FailureKind::None || surface_integral.value.is_null()) {
    result.failure = surface_integral.failure;
    return result;
  }
  result.surface_integral = surface_integral.value;
  // Fronteira: circulo grande z=0 (phi=pi/2), CCW.
  const Expression boundary = list({make_mul({radius, make_fn(FnKind::Cos, {parameter})}),
                                    make_mul({radius, make_fn(FnKind::Sin, {parameter})}),
                                    number(0)});
  const IntegrationResult circulation = line_integral_3d(
      field, boundary, x, y, z, parameter, number(0), make_mul({number(2), constant("pi")}));
  if (circulation.failure != FailureKind::None || circulation.value.is_null()) {
    result.failure = circulation.failure;
    return result;
  }
  result.circulation = circulation.value;
  result.verified = equivalent(expand(result.surface_integral), expand(result.circulation));
  return result;
}

// --- L-COV residual: Stokes numa superficie grafica z = f(x, y) ----------------
StokesTheoremGraphResult stokes_theorem_graph(const Expression& field, const Expression& x,
                                              const Expression& y, const Expression& z,
                                              const Expression& surface_function,
                                              const Expression& x0, const Expression& x1,
                                              const Expression& y0, const Expression& y1,
                                              const Expression& parameter) {
  StokesTheoremGraphResult result;
  if (x.is_null() || y.is_null() || z.is_null() || parameter.is_null() ||
      surface_function.is_null() || expr_equal(x, y) || expr_equal(x, z) ||
      expr_equal(y, z) || expr_equal(x, parameter) || expr_equal(y, parameter) ||
      expr_equal(z, parameter)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremGraphVariableNull;
    return result;
  }
  if (x0.is_null() || x1.is_null() || y0.is_null() || y1.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremGraphBoundNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremGraphNeedsThreeComponents;
    return result;
  }
  const VectorFieldOutcome curl_out = curl(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!curl_out.ok()) {
    result.failure = curl_out.failure;
    result.reason = curl_out.reason;
    return result;
  }
  result.curl_value = curl_out.value;
  // X(x,y) = (x, y, f(x,y)): X_x x X_y = (-f_x, -f_y, 1) por derivadas formais.
  const DiffComponentOutcome fx = diff_component(surface_function, DiffVar{x, number(1)});
  const DiffComponentOutcome fy = diff_component(surface_function, DiffVar{y, number(1)});
  if (fx.value.is_null() || fy.value.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Expression> cross{make_mul({number(-1), fx.value}),
                                      make_mul({number(-1), fy.value}), number(1)};
  Expression surface_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression curl_on = substitute(curl_out.value[i],
                                          std::vector<Replacement>{{z, surface_function}});
    if (curl_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({curl_on, cross[i]});
    surface_integrand = surface_integrand.is_null() ? term : make_add({surface_integrand, term});
  }
  const IntegrationResult surface = integrate_iterated(
      surface_integrand,
      std::vector<IteratedRange>{{x, x0, x1}, {y, y0, y1}});
  if (surface.failure != FailureKind::None || surface.value.is_null()) {
    result.failure = surface.failure;
    return result;
  }
  result.surface_integral = surface.value;
  // Fronteira CCW: inferior (x0->x1), direita (y0->y1), superior (x1->x0),
  // esquerda (y1->y0), sempre com z = f nos pontos do lado.
  auto f_at = [&](const Expression& xv, const Expression& yv) {
    return substitute(surface_function, std::vector<Replacement>{{x, xv}, {y, yv}});
  };
  const Expression f_bottom = f_at(parameter, y0);
  const Expression f_right = f_at(x1, parameter);
  const Expression f_top = f_at(parameter, y1);
  const Expression f_left = f_at(x0, parameter);
  if (f_bottom.is_null() || f_right.is_null() || f_top.is_null() || f_left.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Expression> sides{
      list({parameter, y0, f_bottom}), list({x1, parameter, f_right}),
      list({parameter, y1, f_top}), list({x0, parameter, f_left})};
  const Expression lowers[4] = {x0, y0, x1, y1};
  const Expression uppers[4] = {x1, y1, x0, y0};
  Expression circulation;
  for (std::size_t i = 0; i < sides.size(); ++i) {
    const IntegrationResult part =
        line_integral_3d(field, sides[i], x, y, z, parameter, lowers[i], uppers[i]);
    if (part.failure != FailureKind::None || part.value.is_null()) {
      result.failure = part.failure;
      return result;
    }
    circulation = circulation.is_null() ? part.value : make_add({circulation, part.value});
  }
  result.circulation = circulation;
  result.verified = equivalent(expand(result.surface_integral), expand(result.circulation));
  return result;
}

// --- L-COV residual: Stokes num paraboloides z = x^2+y^2 ----------------
// Superficie X(r,theta) = (r*cos, r*sin, r^2) por X_r x X_theta via
// derivadas formais (sem normal pre-assumida) vs circulacao no circulo
// r=R, z=R^2 CCW via line_integral_3d. Mesma disciplina de
// stokes_theorem_graph/gauss_theorem_paraboloid: recusas InvalidArgument
// nomeadas para variaveis nulas/repetidas, campo sem 3 componentes e R
// nao-racional/nao-positivo; integracao que nao fecha propaga o canal
// tipado (NotSupported), nunca valor palpitado.
StokesTheoremParaboloidResult stokes_theorem_paraboloid(const Expression& field,
                                                        const Expression& x,
                                                        const Expression& y,
                                                        const Expression& z,
                                                        const Expression& radius,
                                                        const Expression& r_var,
                                                        const Expression& theta_var,
                                                        const Expression& parameter) {
  StokesTheoremParaboloidResult result;
  if (x.is_null() || y.is_null() || z.is_null() || r_var.is_null() || theta_var.is_null() ||
      parameter.is_null() || expr_equal(x, y) || expr_equal(x, z) || expr_equal(y, z) ||
      expr_equal(x, r_var) || expr_equal(x, theta_var) || expr_equal(x, parameter) ||
      expr_equal(y, r_var) || expr_equal(y, theta_var) || expr_equal(y, parameter) ||
      expr_equal(z, r_var) || expr_equal(z, theta_var) || expr_equal(z, parameter) ||
      expr_equal(r_var, theta_var) || expr_equal(r_var, parameter) ||
      expr_equal(theta_var, parameter)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremParaboloidVariableNull;
    return result;
  }
  if (!is_list(field) || ast_arg_count(field) != 3) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremParaboloidNeedsThreeComponents;
    return result;
  }
  const auto radius_value = radius.try_rational();
  if (!radius_value || radius_value->sign() <= 0) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::StokesTheoremParaboloidRadiusNotPositive;
    return result;
  }
  const VectorFieldOutcome curl_out = curl(field, {diff_var(x), diff_var(y), diff_var(z)});
  if (!curl_out.ok()) {
    result.failure = curl_out.failure;
    result.reason = curl_out.reason;
    return result;
  }
  result.curl_value = curl_out.value;
  const Expression cos_theta = make_fn(FnKind::Cos, {theta_var});
  const Expression sin_theta = make_fn(FnKind::Sin, {theta_var});
  const Expression two_pi = make_mul({number(2), constant("pi")});
  const auto cross_component = [](const Expression& a, const Expression& b,
                                  const Expression& c, const Expression& d) {
    return make_add({make_mul({a, b}), make_mul({number(-1), c, d})});
  };
  const auto cross_of = [&](const std::vector<Expression>& first,
                            const std::vector<Expression>& second) {
    return std::vector<Expression>{
        cross_component(first[1], second[2], first[2], second[1]),
        cross_component(first[2], second[0], first[0], second[2]),
        cross_component(first[0], second[1], first[1], second[0])};
  };
  const auto partials = [&](const std::vector<Expression>& surface, const Expression& var)
      -> std::optional<std::vector<Expression>> {
    std::vector<Expression> out;
    for (const Expression& component : surface) {
      const DiffComponentOutcome d = diff_component(component, DiffVar{var, number(1)});
      if (d.value.is_null()) return std::nullopt;
      out.push_back(d.value);
    }
    return out;
  };
  // Superficie: X(r,theta) = (r*cos, r*sin, r^2); X_r x X_theta por
  // derivadas formais (componente z = r > 0: orientacao compatavel com a
  // fronteira CCW vista de cima, sem normal pre-assumida).
  const std::vector<Expression> surface{
      make_mul({r_var, cos_theta}), make_mul({r_var, sin_theta}), make_pow(r_var, number(2))};
  const auto d_r = partials(surface, r_var);
  if (!d_r) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const auto d_theta = partials(surface, theta_var);
  if (!d_theta) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::vector<Expression> cross = cross_of(*d_r, *d_theta);
  const std::vector<Replacement> on_surface{{x, surface[0]}, {y, surface[1]}, {z, surface[2]}};
  Expression surface_integrand;
  for (std::size_t i = 0; i < 3; ++i) {
    const Expression curl_on = substitute(result.curl_value[i], on_surface);
    if (curl_on.is_null()) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const Expression term = make_mul({curl_on, cross[i]});
    surface_integrand = surface_integrand.is_null() ? term : make_add({surface_integrand, term});
  }
  const IntegrationResult surface_integral = integrate_iterated(
      surface_integrand,
      std::vector<IteratedRange>{{theta_var, number(0), two_pi}, {r_var, number(0), radius}});
  if (surface_integral.failure != FailureKind::None || surface_integral.value.is_null()) {
    result.failure = surface_integral.failure;
    return result;
  }
  result.surface_integral = surface_integral.value;
  // Fronteira: circulo r=R, z=R^2, CCW visto de cima.
  const Expression boundary = list({make_mul({radius, make_fn(FnKind::Cos, {parameter})}),
                                    make_mul({radius, make_fn(FnKind::Sin, {parameter})}),
                                    make_pow(radius, number(2))});
  const IntegrationResult boundary_integral = line_integral_3d(
      field, boundary, x, y, z, parameter, number(0), two_pi);
  if (boundary_integral.failure != FailureKind::None || boundary_integral.value.is_null()) {
    result.failure = boundary_integral.failure;
    return result;
  }
  result.boundary_integral = boundary_integral.value;
  result.verified = equivalent(expand(result.surface_integral), expand(result.boundary_integral));
  return result;
}

namespace {

std::optional<double> rational_to_double(const Rational& value) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long())
    return std::nullopt;
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

// Avalia expressao em (px,py) por substituicao com approximate + n_evaluate.
std::optional<double> eval_double_at(const Expression& expr, const Expression& x,
                                     const Expression& y, double px, double py) {
  const Expression evaluated = n_evaluate(substitute(
      expr, std::vector<Replacement>{{x, approximate(Numeric{px})},
                                     {y, approximate(Numeric{py})}}));
  if (evaluated.is_null()) return std::nullopt;
  if (const auto payload = evaluated.try_numeric_payload()) return payload;
  if (const auto rat = evaluated.try_rational()) return rational_to_double(*rat);
  return std::nullopt;
}

// Resolve A*d = rhs (3x3) por eliminacao gaussiana com pivoteo parcial.
// std::nullopt quando um pivô é (numericamente) nulo.
std::optional<std::array<double, 3>> solve_3x3(const double a[3][3], const double rhs[3]) {
  double m[3][4];
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) m[i][j] = a[i][j];
    m[i][3] = rhs[i];
  }
  for (int col = 0; col < 3; ++col) {
    int pivot = col;
    for (int r = col + 1; r < 3; ++r)
      if (std::fabs(m[r][col]) > std::fabs(m[pivot][col])) pivot = r;
    if (std::fabs(m[pivot][col]) < 1e-14) return std::nullopt;
    if (pivot != col)
      for (int j = col; j < 4; ++j) std::swap(m[pivot][j], m[col][j]);
    for (int r = col + 1; r < 3; ++r) {
      const double factor = m[r][col] / m[col][col];
      for (int j = col; j < 4; ++j) m[r][j] -= factor * m[col][j];
    }
  }
  std::array<double, 3> out{};
  for (int r = 2; r >= 0; --r) {
    double sum = m[r][3];
    for (int j = r + 1; j < 3; ++j) sum -= m[r][j] * out[j];
    out[r] = sum / m[r][r];
  }
  return out;
}

}  // namespace

// --- L-COV residual: Lagrange nao-linear por Newton ----------------------------------
LagrangeNewtonResult lagrange_multiplier_newton(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const Expression& x, const Expression& y,
    const Vector& initial_point, const Expression& initial_multiplier) {
  LagrangeNewtonResult result;
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() ||
      x.is_null() || y.is_null() || expr_equal(x, y) || initial_point.size() != 2 ||
      initial_multiplier.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonNeedsTwoVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  const auto lam0 = initial_multiplier.try_rational();
  const auto x0 = initial_point[0].try_rational();
  const auto y0 = initial_point[1].try_rational();
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonConstraintValueNotRational;
    return result;
  }
  if (!lam0 || !x0 || !y0 || !rational_to_double(*target) || !rational_to_double(*lam0) ||
      !rational_to_double(*x0) || !rational_to_double(*y0)) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonInitialPointNotRational;
    return result;
  }
  const GradientResult grad_f = gradient(objective, {diff_var(x), diff_var(y)});
  const GradientResult grad_g = gradient(constraint, {diff_var(x), diff_var(y)});
  if (!grad_f.complete()) {
    result.failure = grad_f.failure;
    result.reason = grad_f.reason;
    return result;
  }
  if (!grad_g.complete()) {
    result.failure = grad_g.failure;
    result.reason = grad_g.reason;
    return result;
  }
  const HessianResult hess_f = hessian(objective, {diff_var(x), diff_var(y)});
  const HessianResult hess_g = hessian(constraint, {diff_var(x), diff_var(y)});
  if (hess_f.failure != FailureKind::None || hess_g.failure != FailureKind::None) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const Expression fx = grad_f.components[0], fy = grad_f.components[1];
  const Expression gx = grad_g.components[0], gy = grad_g.components[1];
  const Expression fxx = value_of(hess_f.hessian.at(1, 1)), fxy = value_of(hess_f.hessian.at(1, 2));
  const Expression fyy = value_of(hess_f.hessian.at(2, 2));
  const Expression gxx = value_of(hess_g.hessian.at(1, 1)), gxy = value_of(hess_g.hessian.at(1, 2));
  const Expression gyy = value_of(hess_g.hessian.at(2, 2));
  double px = *rational_to_double(*x0), py = *rational_to_double(*y0);
  double lam = *rational_to_double(*lam0);
  const double c = *rational_to_double(*target);
  bool converged = false;
  for (long long iteration = 1; iteration <= 50; ++iteration) {
    const auto fxv = eval_double_at(fx, x, y, px, py);
    const auto fyv = eval_double_at(fy, x, y, px, py);
    const auto gxv = eval_double_at(gx, x, y, px, py);
    const auto gyv = eval_double_at(gy, x, y, px, py);
    const auto gv = eval_double_at(constraint, x, y, px, py);
    if (!fxv || !fyv || !gxv || !gyv || !gv) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const double residual[3] = {*fxv - lam * *gxv, *fyv - lam * *gyv, *gv - c};
    if (std::fabs(residual[0]) < 1e-12 && std::fabs(residual[1]) < 1e-12 &&
        std::fabs(residual[2]) < 1e-12) {
      converged = true;
      result.iterations = iteration - 1;
      break;
    }
    const auto fxxv = eval_double_at(fxx, x, y, px, py);
    const auto fxyv = eval_double_at(fxy, x, y, px, py);
    const auto fyyv = eval_double_at(fyy, x, y, px, py);
    const auto gxxv = eval_double_at(gxx, x, y, px, py);
    const auto gxyv = eval_double_at(gxy, x, y, px, py);
    const auto gyyv = eval_double_at(gyy, x, y, px, py);
    if (!fxxv || !fxyv || !fyyv || !gxxv || !gxyv || !gyyv) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    const double jac[3][3] = {{*fxxv - lam * *gxxv, *fxyv - lam * *gxyv, -*gxv},
                              {*fxyv - lam * *gxyv, *fyyv - lam * *gyyv, -*gyv},
                              {*gxv, *gyv, 0.0}};
    const double rhs[3] = {-residual[0], -residual[1], -residual[2]};
    const auto step = solve_3x3(jac, rhs);
    if (!step) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    px += (*step)[0];
    py += (*step)[1];
    lam += (*step)[2];
    if (iteration == 50) result.iterations = 50;
  }
  if (!converged) {
    // Ultima chance: o passo 50 pode ter aterrissado no residuo (loop saiu sem
    // reavaliar). Reavalia abaixo; se nao for < 1e-12, a verificacao final
    // (tolerancia 1e-9) decide.
    result.iterations = 50;
  }
  // Verificacao INDEPENDENTE por substituicao nas equacoes originais.
  const auto fxv = eval_double_at(fx, x, y, px, py);
  const auto fyv = eval_double_at(fy, x, y, px, py);
  const auto gxv = eval_double_at(gx, x, y, px, py);
  const auto gyv = eval_double_at(gy, x, y, px, py);
  const auto gv = eval_double_at(constraint, x, y, px, py);
  const auto obj = eval_double_at(objective, x, y, px, py);
  if (!fxv || !fyv || !gxv || !gyv || !gv || !obj) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const double max_residual = std::max({std::fabs(*fxv - lam * *gxv),
                                        std::fabs(*fyv - lam * *gyv), std::fabs(*gv - c)});
  result.max_residual = approximate(Numeric{max_residual});
  if (max_residual > 1e-9) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  result.point = Vector{approximate(Numeric{px}), approximate(Numeric{py})};
  result.multiplier = approximate(Numeric{lam});
  result.objective_value = approximate(Numeric{*obj});
  result.verified = true;
  return result;
}

namespace {

std::optional<double> eval_double_at_n(const Expression& expr,
                                       const std::vector<Expression>& vars,
                                       const std::vector<double>& point) {
  std::vector<Replacement> replacements;
  for (std::size_t i = 0; i < vars.size(); ++i)
    replacements.push_back({vars[i], approximate(Numeric{point[i]})});
  const Expression evaluated = n_evaluate(substitute(expr, replacements));
  if (evaluated.is_null()) return std::nullopt;
  if (const auto payload = evaluated.try_numeric_payload()) return payload;
  if (const auto rat = evaluated.try_rational()) return rational_to_double(*rat);
  return std::nullopt;
}

// Resolve A*d = rhs por eliminacao gaussiana com pivoteo parcial (quadrada m x m).
// std::nullopt quando o sistema não é quadrado ou um pivô é (numericamente) nulo.
std::optional<std::vector<double>> solve_square_system(
    std::vector<std::vector<double>> a, std::vector<double> rhs) {
  const std::size_t m = rhs.size();
  if (a.size() != m) return std::nullopt;
  for (std::size_t i = 0; i < m; ++i) {
    std::size_t pivot = i;
    for (std::size_t r = i + 1; r < m; ++r)
      if (std::fabs(a[r][i]) > std::fabs(a[pivot][i])) pivot = r;
    if (std::fabs(a[pivot][i]) < 1e-14) return std::nullopt;
    if (pivot != i) {
      std::swap(a[pivot], a[i]);
      std::swap(rhs[pivot], rhs[i]);
    }
    for (std::size_t r = i + 1; r < m; ++r) {
      const double factor = a[r][i] / a[i][i];
      for (std::size_t col = i; col < m; ++col) a[r][col] -= factor * a[i][col];
      rhs[r] -= factor * rhs[i];
    }
  }
  std::vector<double> out(m, 0.0);
  for (std::size_t r = m; r-- > 0;) {
    double sum = rhs[r];
    for (std::size_t col = r + 1; col < m; ++col) sum -= a[r][col] * out[col];
    out[r] = sum / a[r][r];
  }
  return out;
}

}  // namespace

// --- L-COV residual: Lagrange por Newton em n variaveis -----------------------
LagrangeNewtonNResult lagrange_multiplier_newton_n(
    const Expression& objective, const Expression& constraint,
    const Expression& constraint_value, const std::vector<Expression>& vars,
    const Vector& initial_point, const Expression& initial_multiplier) {
  LagrangeNewtonNResult result;
  bool distinct = true;
  for (std::size_t i = 0; i < vars.size(); ++i) {
    if (vars[i].is_null()) distinct = false;
    for (std::size_t j = i + 1; j < vars.size(); ++j)
      if (expr_equal(vars[i], vars[j])) distinct = false;
  }
  if (objective.is_null() || constraint.is_null() || constraint_value.is_null() ||
      vars.size() < 2 || !distinct || initial_point.size() != vars.size() ||
      initial_multiplier.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonNNeedsVars;
    return result;
  }
  const auto target = constraint_value.try_rational();
  const auto lam0 = initial_multiplier.try_rational();
  std::vector<double> point;
  bool point_rational = lam0.has_value();
  for (const Expression& component : initial_point) {
    const auto value = component.try_rational();
    const auto as_double = value ? rational_to_double(*value) : std::nullopt;
    if (!as_double) point_rational = false;
    else point.push_back(*as_double);
  }
  if (!target) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonNConstraintValueNotRational;
    return result;
  }
  const auto target_double = rational_to_double(*target);
  const auto lam_double = lam0 ? rational_to_double(*lam0) : std::nullopt;
  if (!point_rational || !target_double || !lam_double) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonNInitialPointNotRational;
    return result;
  }
  std::vector<DiffVar> dv;
  for (const Expression& v : vars) dv.push_back(diff_var(v));
  const GradientResult grad_f = gradient(objective, dv);
  const GradientResult grad_g = gradient(constraint, dv);
  if (!grad_f.complete() || !grad_g.complete()) {
    result.failure = grad_f.complete() ? grad_g.failure : grad_f.failure;
    result.reason = grad_f.complete() ? grad_g.reason : grad_f.reason;
    return result;
  }
  const HessianResult hess_f = hessian(objective, dv);
  const HessianResult hess_g = hessian(constraint, dv);
  if (hess_f.failure != FailureKind::None || hess_g.failure != FailureKind::None) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  const std::size_t n = vars.size();
  std::vector<std::vector<Expression>> hf(n, std::vector<Expression>(n)), hg(n, std::vector<Expression>(n));
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) {
      hf[i][j] = value_of(hess_f.hessian.at(static_cast<long long>(i + 1), static_cast<long long>(j + 1)));
      hg[i][j] = value_of(hess_g.hessian.at(static_cast<long long>(i + 1), static_cast<long long>(j + 1)));
      if (hf[i][j].is_null() || hg[i][j].is_null()) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
    }
  double lam = *lam_double;
  const double c = *target_double;
  bool converged = false;
  for (long long iteration = 1; iteration <= 50; ++iteration) {
    std::vector<double> grad_f_vals(n), grad_g_vals(n);
    bool ok_eval = true;
    for (std::size_t i = 0; i < n; ++i) {
      grad_f_vals[i] = eval_double_at_n(grad_f.components[i], vars, point).value_or(0.0);
      grad_g_vals[i] = eval_double_at_n(grad_g.components[i], vars, point).value_or(0.0);
      if (!eval_double_at_n(grad_f.components[i], vars, point) ||
          !eval_double_at_n(grad_g.components[i], vars, point))
        ok_eval = false;
    }
    const auto constraint_value_at = eval_double_at_n(constraint, vars, point);
    if (!ok_eval || !constraint_value_at) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    std::vector<double> residual(n + 1);
    for (std::size_t i = 0; i < n; ++i) residual[i] = grad_f_vals[i] - lam * grad_g_vals[i];
    residual[n] = *constraint_value_at - c;
    bool small = true;
    for (double value : residual)
      if (std::fabs(value) >= 1e-12) small = false;
    if (small) {
      converged = true;
      result.iterations = iteration - 1;
      break;
    }
    std::vector<std::vector<double>> jac(n + 1, std::vector<double>(n + 1, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j) {
        const auto hfv = eval_double_at_n(hf[i][j], vars, point);
        const auto hgv = eval_double_at_n(hg[i][j], vars, point);
        if (!hfv || !hgv) {
          result.failure = FailureKind::NotSupported;
          return result;
        }
        jac[i][j] = *hfv - lam * *hgv;
      }
      jac[i][n] = -grad_g_vals[i];
      jac[n][i] = grad_g_vals[i];
    }
    std::vector<double> rhs(n + 1);
    for (std::size_t i = 0; i <= n; ++i) rhs[i] = -residual[i];
    const auto step = solve_square_system(jac, rhs);
    if (!step) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    for (std::size_t i = 0; i < n; ++i) point[i] += (*step)[i];
    lam += (*step)[n];
    if (iteration == 50) result.iterations = 50;
  }
  if (!converged) result.iterations = 50;
  // Verificacao INDEPENDENTE por substituicao nas equacoes originais.
  double max_residual = 0.0;
  bool ok_eval = true;
  for (std::size_t i = 0; i < n; ++i) {
    const auto fxv = eval_double_at_n(grad_f.components[i], vars, point);
    const auto gxv = eval_double_at_n(grad_g.components[i], vars, point);
    if (!fxv || !gxv) ok_eval = false;
    else max_residual = std::max(max_residual, std::fabs(*fxv - lam * *gxv));
  }
  const auto gv = eval_double_at_n(constraint, vars, point);
  const auto obj = eval_double_at_n(objective, vars, point);
  if (!ok_eval || !gv || !obj) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  max_residual = std::max(max_residual, std::fabs(*gv - c));
  result.max_residual = approximate(Numeric{max_residual});
  if (max_residual > 1e-9) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  Vector result_point;
  for (double value : point) result_point.push_back(approximate(Numeric{value}));
  result.point = result_point;
  result.multiplier = approximate(Numeric{lam});
  result.objective_value = approximate(Numeric{*obj});
  result.verified = true;
  return result;
}

// --- L-COV residual: Lagrange por Newton com multiplas restricoes nao-afins ---
// Newton no sistema KKT (n+m equacoes em x e lambdas): residuo
// (grad f - sum_j lambda_j grad g_j, g_j - c_j) e Jacobiano com
// Hessianas de f e de cada g_j. Verificacao final independente por
// substituicao nas equacoes originais (tolerancia 1e-9, como os
// Newtons de uma restricao).
LagrangeNewtonMultiResult lagrange_multiplier_newton_multi(
    const Expression& objective, const std::vector<Expression>& constraints,
    const std::vector<Expression>& constraint_values,
    const std::vector<Expression>& vars, const Vector& initial_point,
    const Vector& initial_multipliers) {
  LagrangeNewtonMultiResult result;
  bool structural = vars.size() >= 2 && constraints.size() >= 1 &&
                    constraints.size() == constraint_values.size() &&
                    initial_point.size() == vars.size() &&
                    initial_multipliers.size() == constraints.size();
  for (std::size_t i = 0; i < vars.size(); ++i) {
    if (vars[i].is_null()) structural = false;
    for (std::size_t j = i + 1; j < vars.size(); ++j)
      if (expr_equal(vars[i], vars[j])) structural = false;
  }
  for (std::size_t i = 0; i < constraints.size(); ++i)
    if (constraints[i].is_null() || constraint_values[i].is_null()) structural = false;
  if (objective.is_null() || !structural) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonMultiNeedsVars;
    return result;
  }
  std::vector<double> targets;
  for (const Expression& cv : constraint_values) {
    const auto value = cv.try_rational();
    const auto as_double = value ? rational_to_double(*value) : std::nullopt;
    if (!as_double) {
      result.failure = FailureKind::InvalidArgument;
      result.reason = FailureDetail::LagrangeMultiplierNewtonMultiConstraintValueNotRational;
      return result;
    }
    targets.push_back(*as_double);
  }
  std::vector<double> point;
  std::vector<double> lam;
  bool initial_ok = true;
  for (const Expression& component : initial_point) {
    const auto as_double = component.try_rational() ? rational_to_double(*component.try_rational()) : std::nullopt;
    if (!as_double) initial_ok = false;
    else point.push_back(*as_double);
  }
  for (const Expression& component : initial_multipliers) {
    const auto as_double = component.try_rational() ? rational_to_double(*component.try_rational()) : std::nullopt;
    if (!as_double) initial_ok = false;
    else lam.push_back(*as_double);
  }
  if (!initial_ok) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::LagrangeMultiplierNewtonMultiInitialPointNotRational;
    return result;
  }
  std::vector<DiffVar> dv;
  for (const Expression& v : vars) dv.push_back(diff_var(v));
  const GradientResult grad_f = gradient(objective, dv);
  if (!grad_f.complete()) {
    result.failure = grad_f.failure;
    result.reason = grad_f.reason;
    return result;
  }
  const std::size_t n = vars.size();
  const std::size_t m = constraints.size();
  std::vector<GradientResult> grad_gs(m);
  for (std::size_t j = 0; j < m; ++j) {
    grad_gs[j] = gradient(constraints[j], dv);
    if (!grad_gs[j].complete()) {
      result.failure = grad_gs[j].failure;
      result.reason = grad_gs[j].reason;
      return result;
    }
  }
  const HessianResult hess_f = hessian(objective, dv);
  if (hess_f.failure != FailureKind::None) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  std::vector<std::vector<Expression>> hf(n, std::vector<Expression>(n));
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) {
      hf[i][j] = value_of(hess_f.hessian.at(static_cast<long long>(i + 1), static_cast<long long>(j + 1)));
      if (hf[i][j].is_null()) {
        result.failure = FailureKind::NotSupported;
        return result;
      }
    }
  std::vector<std::vector<std::vector<Expression>>> hg(m);
  for (std::size_t j = 0; j < m; ++j) {
    const HessianResult hess_g = hessian(constraints[j], dv);
    if (hess_g.failure != FailureKind::None) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    hg[j].assign(n, std::vector<Expression>(n));
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t k = 0; k < n; ++k) {
        hg[j][i][k] = value_of(hess_g.hessian.at(static_cast<long long>(i + 1), static_cast<long long>(k + 1)));
        if (hg[j][i][k].is_null()) {
          result.failure = FailureKind::NotSupported;
          return result;
        }
      }
  }
  const auto residuals_at = [&](const std::vector<double>& px, const std::vector<double>& pl)
      -> std::optional<std::vector<double>> {
    std::vector<double> gf(n), gg(m, 0.0);
    std::vector<std::vector<double>> ggv(m, std::vector<double>(n, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
      const auto value = eval_double_at_n(grad_f.components[i], vars, px);
      if (!value) return std::nullopt;
      gf[i] = *value;
    }
    for (std::size_t j = 0; j < m; ++j) {
      for (std::size_t i = 0; i < n; ++i) {
        const auto value = eval_double_at_n(grad_gs[j].components[i], vars, px);
        if (!value) return std::nullopt;
        ggv[j][i] = *value;
      }
      const auto g_value = eval_double_at_n(constraints[j], vars, px);
      if (!g_value) return std::nullopt;
      gg[j] = *g_value;
    }
    std::vector<double> residual(n + m, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
      double value = gf[i];
      for (std::size_t j = 0; j < m; ++j) value -= pl[j] * ggv[j][i];
      residual[i] = value;
    }
    for (std::size_t j = 0; j < m; ++j) residual[n + j] = gg[j] - targets[j];
    return residual;
  };
  bool converged = false;
  for (long long iteration = 1; iteration <= 50; ++iteration) {
    const auto residual = residuals_at(point, lam);
    if (!residual) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    bool small = true;
    for (double value : *residual)
      if (std::fabs(value) >= 1e-12) small = false;
    if (small) {
      converged = true;
      result.iterations = iteration - 1;
      break;
    }
    std::vector<std::vector<double>> jac(n + m, std::vector<double>(n + m, 0.0));
    bool jac_ok = true;
    for (std::size_t i = 0; i < n && jac_ok; ++i) {
      for (std::size_t k = 0; k < n; ++k) {
        const auto hfv = eval_double_at_n(hf[i][k], vars, point);
        if (!hfv) { jac_ok = false; break; }
        double value = *hfv;
        for (std::size_t j = 0; j < m; ++j) {
          const auto hgv = eval_double_at_n(hg[j][i][k], vars, point);
          if (!hgv) { jac_ok = false; break; }
          value -= lam[j] * *hgv;
        }
        if (!jac_ok) break;
        jac[i][k] = value;
      }
      if (!jac_ok) break;
      for (std::size_t j = 0; j < m; ++j) {
        const auto g_value = eval_double_at_n(grad_gs[j].components[i], vars, point);
        if (!g_value) { jac_ok = false; break; }
        jac[i][n + j] = -*g_value;
      }
    }
    if (!jac_ok) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    for (std::size_t j = 0; j < m; ++j)
      for (std::size_t k = 0; k < n; ++k) {
        const auto g_value = eval_double_at_n(grad_gs[j].components[k], vars, point);
        if (!g_value) {
          result.failure = FailureKind::NotSupported;
          return result;
        }
        jac[n + j][k] = *g_value;
      }
    std::vector<double> rhs(n + m);
    for (std::size_t i = 0; i < n + m; ++i) rhs[i] = -(*residual)[i];
    const auto step = solve_square_system(jac, rhs);
    if (!step) {
      result.failure = FailureKind::NotSupported;
      return result;
    }
    for (std::size_t i = 0; i < n; ++i) point[i] += (*step)[i];
    for (std::size_t j = 0; j < m; ++j) lam[j] += (*step)[n + j];
    if (iteration == 50) result.iterations = 50;
  }
  if (!converged) result.iterations = 50;
  // Verificacao INDEPENDENTE por substituicao nas equacoes originais.
  const auto residual = residuals_at(point, lam);
  const auto obj = eval_double_at_n(objective, vars, point);
  if (!residual || !obj) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  double max_residual = 0.0;
  for (double value : *residual) max_residual = std::max(max_residual, std::fabs(value));
  result.max_residual = approximate(Numeric{max_residual});
  if (max_residual > 1e-9) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  Vector result_point;
  for (double value : point) result_point.push_back(approximate(Numeric{value}));
  Vector result_multipliers;
  for (double value : lam) result_multipliers.push_back(approximate(Numeric{value}));
  result.point = result_point;
  result.multipliers = result_multipliers;
  result.objective_value = approximate(Numeric{*obj});
  result.verified = true;
  return result;
}

// --- L-COV residual: integrate_iterated_with_change_of_variables ------------------------
ChangeOfVariablesIntegralResult integrate_iterated_with_change_of_variables(
    const Expression& integrand, const Expression& x, const Expression& y,
    const Expression& substitution, const Expression& u, const Expression& v,
    const std::vector<IteratedRange>& original_ranges,
    const std::vector<IteratedRange>& new_ranges,
    const Assumptions& assumptions, const IntegrateOptions& options) {
  ChangeOfVariablesIntegralResult result;
  const auto reject_variable = [&]() {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::IntegrateIteratedWithChangeOfVariablesVariableNull;
    return result;
  };
  if (integrand.is_null() || x.is_null() || y.is_null() || u.is_null() || v.is_null() ||
      expr_equal(x, y) || expr_equal(x, u) || expr_equal(x, v) || expr_equal(y, u) ||
      expr_equal(y, v) || expr_equal(u, v))
    return reject_variable();
  if (original_ranges.size() != 2u || new_ranges.size() != 2u) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::IntegrateIteratedWithChangeOfVariablesNeedsTwoRanges;
    return result;
  }
  const auto ranges_cover = [](const std::vector<IteratedRange>& ranges, const Expression& a,
                               const Expression& b) {
    return (expr_equal(ranges[0].variable, a) && expr_equal(ranges[1].variable, b)) ||
           (expr_equal(ranges[0].variable, b) && expr_equal(ranges[1].variable, a));
  };
  if (!ranges_cover(original_ranges, x, y) || !ranges_cover(new_ranges, u, v))
    return reject_variable();
  // Jacobiano via change_of_variables_2d: singular (det provado zero) e
  // demais recusas estruturais propagam o literal/kind ja normatizado.
  const ChangeOfVariables2dResult cov =
      change_of_variables_2d(substitution, {diff_var(u), diff_var(v)});
  if (!cov.complete()) {
    result.failure = cov.failure;
    result.reason = cov.reason;
    return result;
  }
  if (!cov.abs_decided) {
    // |det J| formal (Abs nao decidido em Q, ex.: polares): o fator nao
    // fecha exatamente -- canal tipado, sem literal novo (OAD-103).
    result.failure = FailureKind::NotSupported;
    return result;
  }
  if (!is_list(substitution) || ast_arg_count(substitution) != 2) {
    result.failure = FailureKind::InvalidArgument;
    result.reason = FailureDetail::ChangeOfVariablesNeedsTwoComponents;
    return result;
  }
  const std::vector<Replacement> replacements{
      {x, ast_arg_at(substitution, 0)}, {y, ast_arg_at(substitution, 1)}};
  const Expression transformed = substitute(integrand, replacements);
  if (transformed.is_null()) {
    result.failure = FailureKind::NotSupported;
    return result;
  }
  result.transformed_integrand = make_mul({transformed, cov.abs_det_jacobian});
  result.integral = integrate_iterated(result.transformed_integrand, new_ranges, assumptions, options);
  if (result.integral.failure != FailureKind::None || !result.integral.resolved()) {
    result.failure = result.integral.failure != FailureKind::None ? result.integral.failure
                                                                  : FailureKind::NotSupported;
    return result;
  }
  const IntegrationResult direct =
      integrate_iterated(integrand, original_ranges, assumptions, options);
  if (direct.failure != FailureKind::None || !direct.resolved()) {
    result.failure = direct.failure != FailureKind::None ? direct.failure
                                                         : FailureKind::NotSupported;
    return result;
  }
  result.direct_value = direct.value;
  // A igualdade das duas rotas (integracao transformada vs direta) e o
  // certificado da transformacao de fronteira: sem prova, verified=false.
  result.verified = equivalent(expand(result.integral.value), expand(direct.value));
  return result;
}

}  // namespace symmath