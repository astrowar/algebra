// ESQUELETO: hipoteses sao comparadas por igualdade estrutural. A impressao vive
// no formatador (core/format.hpp), nunca aqui.
#include "internal/unreachable.hpp"
#include "symmath/core/assumptions.hpp"

#include "symmath/core/trap.hpp"   // [ABSTRACT-S2F] reject() nas fabricas de paridade/periodicidade

#include <algorithm>
#include <vector>

namespace symmath {

const char* predicate_kind_name(PredicateKind kind) {
  switch (kind) {
    case PredicateKind::Real: return "real";
    case PredicateKind::Integer: return "integer";
    case PredicateKind::Positive: return "positive";
    case PredicateKind::Nonzero: return "nonzero";
    case PredicateKind::Greater: return "greater";
    case PredicateKind::Less: return "less";
    case PredicateKind::Equal: return "equal";
    case PredicateKind::Even: return "even";
    case PredicateKind::Odd: return "odd";
    case PredicateKind::Periodic: return "periodic";
    // [DEC-33 O1] Append-only: nomes seguem a convenção dos existentes.
    case PredicateKind::Injective: return "injective";
    case PredicateKind::Increasing: return "increasing";
    case PredicateKind::Decreasing: return "decreasing";
    // [DIFF-OP] append-only no fim do enum (valores estáveis bit-a-bit).
    case PredicateKind::FunctionOf: return "function_of";
    case PredicateKind::Complex: return "complex";
    case PredicateKind::Imaginary: return "imaginary";
  }
  // [ABSTRACT-S2F P3] Enumerador novo sem nome aqui dispara -Wswitch/-Wreturn-type em TODOS
  // os modos da casa (fail-loud) e só é alcançável num bug — nunca uma impressao silenciosa '?'.
  SYMMATH_UNREACHABLE("assumption_predicate_name");
}

Assumptions Assumptions::with(const Assumption& item) const {
  std::vector<Assumption> merged = items_;
  merged.push_back(item);
  return Assumptions(std::move(merged));
}

bool Assumptions::has_real(const Expression& x) const {
  // Literal racional é real por aritmética (sem declaração) — sem isto, log(exp(2))
  // não dobrava: a regra de composição exigia has_real(2).
  if (x.try_rational()) return true;
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    return a.kind == PredicateKind::Real && expr_equal(a.subject, x);
  });
}

bool Assumptions::has_integer(const Expression& n) const {
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    return a.kind == PredicateKind::Integer && expr_equal(a.subject, n);
  });
}

// COR-07: inferencia Sound e trivial embutida na consulta — greater(x, c) com c racional
// nao-negativo prova x > 0, logo has_positive responde por declaracao OU por essa unica regra.
// Literal racional positivo é positivo por aritmética (abs(1) -> 1, sqrt(2^2) -> 2).
bool Assumptions::has_positive(const Expression& x) const {
  if (const auto literal = x.try_rational()) return literal->sign() > 0;
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    if (a.kind == PredicateKind::Positive && expr_equal(a.subject, x)) return true;
    if (a.kind != PredicateKind::Greater || !expr_equal(a.lhs, x)) return false;
    const auto bound = a.rhs.try_rational();
    return bound && !bound->is_negative();   // x > c >= 0 => x > 0; c < 0 nada prova
  });
}

bool Assumptions::has_negative(const Expression& x) const {
  // Semântica EXATA do scan local que este método substitui (T11/SC-03): somente a
  // declaração explícita x < 0 (item Less com rhs zero). x < c com c < 0 NÃO conta
  // (DI-INTEG/BUG-C: sinal negativo não declarado explicitamente fica INDETERMINADO,
  // nunca nomeado). Literais racionais também ficam fora: os chamadores passam
  // parâmetros simbólicos e a generalização mudaria o veredito publicado.
  const Expression zero = number(0);
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    return a.kind == PredicateKind::Less && !a.lhs.is_null() && expr_equal(a.lhs, x) &&
           !a.rhs.is_null() && expr_equal(a.rhs, zero);
  });
}

bool Assumptions::has_nonzero(const Expression& x) const {
  // Só declaração: literal racional é decidido pelo ramo exato dos chamadores
  // (ex.: sign_from_hypotheses -> Rational), e responder true aqui desviaria
  // sign(-3) de Negative para NonZero (medido em inequalities_test).
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    return a.kind == PredicateKind::Nonzero && expr_equal(a.subject, x);
  });
}

/**
 * @details Retorna o token de identidade de uma função custom, ou Identifier() vazio.
 * @param e Expressão examinada.
 * @return Nome da função custom quando aplicável; vazio caso contrário.
 * @note Símbolos comuns e funções nativas não produzem token.
 */
Identifier function_token_of(const Expression& e) {
  if (is_custom_function(e)) return custom_function_name(e);
  return Identifier();
}

/**
 * @details Testa se um item casa com a espécie de paridade procurada por token ou igualdade estrutural.
 * @param a Item examinado.
 * @param kind Espécie procurada.
 * @param f Função consultada.
 * @return true quando a espécie coincide e o sujeito casa.
 */
bool parity_item_matches(const Assumption& a, PredicateKind kind, const Expression& f) {
  if (a.kind != kind) return false;
  if (expr_equal(a.subject, f)) return true;
  const Identifier declared = function_token_of(a.subject);
  return !declared.empty() && declared == function_token_of(f);
}

bool Assumptions::has_even(const Expression& f) const {
  return std::any_of(items_.begin(), items_.end(),
                     [&](const Assumption& a) { return parity_item_matches(a, PredicateKind::Even, f); });
}

bool Assumptions::has_odd(const Expression& f) const {
  return std::any_of(items_.begin(), items_.end(),
                     [&](const Assumption& a) { return parity_item_matches(a, PredicateKind::Odd, f); });
}

// [DEC-33 O1] Consultas no MESMO padrão de has_even/has_odd (matching por token fn_identity ou
// igualdade estrutural via parity_item_matches): puras, imutáveis, sem inferência.
bool Assumptions::has_injective(const Expression& f) const {
  return std::any_of(items_.begin(), items_.end(),
                     [&](const Assumption& a) { return parity_item_matches(a, PredicateKind::Injective, f); });
}

bool Assumptions::has_increasing(const Expression& f) const {
  return std::any_of(items_.begin(), items_.end(),
                     [&](const Assumption& a) { return parity_item_matches(a, PredicateKind::Increasing, f); });
}

bool Assumptions::has_decreasing(const Expression& f) const {
  return std::any_of(items_.begin(), items_.end(),
                     [&](const Assumption& a) { return parity_item_matches(a, PredicateKind::Decreasing, f); });
}

// [DIFF-OP] Canal de dependência DECLARADA ('y=function(x)' da ponte sessão→lib cai aqui via
// function_of). Matching espelho das irmãs: sujeito por token fn OU igualdade estrutural;
// variável exige igualdade estrutural (é um símbolo/lvalue concreto, não identidade abstrata).
bool Assumptions::has_function_of(const Expression& f, const Expression& variable) const {
  if (variable.is_null()) return false;   // consulta sem variável declarada nunca casa
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    if (a.kind != PredicateKind::FunctionOf || !expr_equal(a.lhs, variable)) return false;
    if (expr_equal(a.subject, f)) return true;
    const Identifier declared = function_token_of(a.subject);
    return !declared.empty() && declared == function_token_of(f);
  });
}

// [C-F05] Reticulado sound: Integer ⇒ Real ⇒ Complex; Positive ⇒ Real; x<0 ⇒ Real.
// Declaração direta tem precedência; has_real/has_integer/has_positive já cobrem
// literais racionais. Complex não implica Real — nenhuma consulta reversa aqui.
bool Assumptions::has_complex(const Expression& x) const {
  if (is_complex_number(x)) return true;
  if (std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
        return a.kind == PredicateKind::Complex && expr_equal(a.subject, x);
      }))
    return true;
  return has_real(x) || has_integer(x) || has_positive(x) || has_negative(x);
}

bool Assumptions::has_imaginary(const Expression& x) const {
  if (std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
        return a.kind == PredicateKind::Imaginary && expr_equal(a.subject, x);
      }))
    return true;
  if (is_complex_number(x))
    if (const auto imag = complex_imaginary_part(x))
      if (const auto literal = imag->try_rational()) return !literal->is_zero();
  return false;
}

// Sem motor generalizado: apenas declaracao direta + a unica regra sound de COR-07.
bool Assumptions::implies_positive(const Expression& x) const { return has_positive(x); }

bool Assumptions::has_equal(const Expression& lhs, const Expression& rhs) const {
  return std::any_of(items_.begin(), items_.end(), [&](const Assumption& a) {
    return a.kind == PredicateKind::Equal && expr_equal(a.lhs, lhs) &&
           expr_equal(a.rhs, rhs);
  });
}

Assumptions conjunction(const Assumptions& a, const Assumptions& b) {
  std::vector<Assumption> merged = a.items();
  merged.insert(merged.end(), b.items().begin(), b.items().end());
  return Assumptions(std::move(merged));
}

Assumptions operator&&(const Assumptions& a, const Assumptions& b) {
  return conjunction(a, b);
}

#define SYMMATH_PREDICATE(fname, k)   \
  Assumption fname(const Expression& x) { \
    Assumption a;                      \
    a.kind = k;                        \
    a.subject = x;                     \
    return a;                          \
  }

SYMMATH_PREDICATE(real, PredicateKind::Real)
SYMMATH_PREDICATE(complex, PredicateKind::Complex)
SYMMATH_PREDICATE(imaginary, PredicateKind::Imaginary)
SYMMATH_PREDICATE(integer, PredicateKind::Integer)
SYMMATH_PREDICATE(positive, PredicateKind::Positive)
SYMMATH_PREDICATE(nonzero, PredicateKind::Nonzero)
/**
 * @details Fabrica uma hipótese de paridade para uma função abstrata.
 * @param kind Even ou Odd.
 * @param f Função declarada.
 * @return A hipótese em sucesso; erro InvalidArgument quando f não é função abstrata.
 */
Result<Assumption> make_function_parity(PredicateKind kind, const Expression& f) {
  // [ABSTRACT-S2F P1/P4] Só função ABSTRATA é sujeito legítimo de paridade: fn_identity
  // presente. Símbolo comum fica FORA ("n par" de INTEIRO é outra propriedade — sem canal
  // próprio hoje, recusado com motivo nomeado em vez deAmbiguidade silenciosa); função do
  // catálogo tem identidade CONHECIDA pelo motor (sin ímpar etc.) e um predicado que a
  // contradiz nunca entra calado — mesma classe do bug collapse_hit, barrada na entrada.
  if (!is_custom_function(f))
    return Error{FailureKind::InvalidArgument,
                 "even/odd: sujeito precisa ser funcao abstrata (Fn com identidade)"};
  Assumption a;
  a.kind = kind;
  a.subject = f;
  return a;
}

Result<Assumption> even(const Expression& f) { return make_function_parity(PredicateKind::Even, f); }
Result<Assumption> odd(const Expression& f) { return make_function_parity(PredicateKind::Odd, f); }

// [DEC-33 O1] Escopo OBRIGATÓRIO validado na fábrica: sujeito e escopo nulos => reject() nomeado
// (canal da casa; nunca exceção, nunca valor silencioso). Claim global sem escopo é S1 esperando
// acontecer — sin não é injetora em R, exp não é injetora em C — logo o escopo é condição de
// existência do item. Sujeito NATIVO é permitido AQUI (ao contrário da paridade): propriedade com
// escopo declarado é axioma legítimo do usuário (sin é injetora em qualquer intervalo monótono).
Result<Assumption> injective(const Expression& f, const Expression& domain) {
  if (f.is_null()) return Error{FailureKind::InvalidArgument, "injective: sujeito nulo"};
  if (domain.is_null())
    return Error{FailureKind::InvalidArgument,
                 "injective: dominio explicito obrigatorio (claim global sem escopo recusada)"};
  Assumption a;
  a.kind = PredicateKind::Injective;
  a.subject = f;
  a.lhs = domain;   // escopo no campo lhs existente — zero mudança de struct (padrão periodic)
  return a;
}

/**
 * @details Fabrica uma hipótese de monotonicidade exigindo os dois limites.
 * @param kind Increasing ou Decreasing.
 * @param nome Nome usado nos motivos de recusa.
 * @param f Função declarada.
 * @param lo Limite inferior.
 * @param hi Limite superior.
 * @return A hipótese em sucesso; erro InvalidArgument quando sujeito ou limites são nulos.
 */
Result<Assumption> make_monotone(PredicateKind kind, const char* /*nome*/, const Expression& f,
                         const Expression& lo, const Expression& hi) {
  // reason é literal estático (Error.reason é const char*): distingue as duas fábricas.
  const bool increasing = kind == PredicateKind::Increasing;
  if (f.is_null())
    return Error{FailureKind::InvalidArgument,
                 increasing ? "increasing_on: sujeito nulo" : "decreasing_on: sujeito nulo"};
  if (lo.is_null() || hi.is_null())
    return Error{FailureKind::InvalidArgument,
                 increasing ? "increasing_on: intervalo exige os dois limites nao-nulos"
                            : "decreasing_on: intervalo exige os dois limites nao-nulos"};
  Assumption a;
  a.kind = kind;
  a.subject = f;
  a.lhs = lo;
  a.rhs = hi;
  return a;
}

Result<Assumption> increasing_on(const Expression& f, const Expression& lo, const Expression& hi) {
  return make_monotone(PredicateKind::Increasing, "increasing", f, lo, hi);
}
Result<Assumption> decreasing_on(const Expression& f, const Expression& lo, const Expression& hi) {
  return make_monotone(PredicateKind::Decreasing, "decreasing", f, lo, hi);
}

// [DIFF-OP] Fábrica da dependência declarada: escopo OBRIGATÓRIO validado na fábrica (mesma
// disciplina de injective — claim de dependência sem sujeito/variável é recusa NOMEADA,
// jamais item silencioso). Variável viaja em lhs (campo existente; padrão periodic/injective).
Result<Assumption> function_of(const Expression& f, const Expression& variable) {
  if (f.is_null()) return Error{FailureKind::InvalidArgument, "function_of: sujeito nulo"};
  if (variable.is_null())
    return Error{FailureKind::InvalidArgument,
                 "function_of: variavel obrigatoria (dependencia sem alvo eh claim vazio)"};
  Assumption a;
  a.kind = PredicateKind::FunctionOf;
  a.subject = f;
  a.lhs = variable;
  return a;
}

#undef SYMMATH_PREDICATE

// [ABSTRACT] QV2-8: período no campo lhs existente — zero mudança na struct pública.
// [ABSTRACT-S2F P2] T racional precisa ser POSITIVO (período <=0 não é período; T=0 colapsaria
// todo argumento). T Simbólico (pi etc.) é permitido sem prova aqui — o consumidor futuro valida.
Result<Assumption> periodic(const Expression& f, const Expression& period) {
  if (!is_custom_function(f))
    return Error{FailureKind::InvalidArgument,
                 "periodic: sujeito precisa ser funcao abstrata (Fn com identidade)"};
  if (const auto t = period.try_rational())
    if (t->is_negative() || t->is_zero())
      return Error{FailureKind::InvalidArgument, "periodic: periodo racional precisa ser positivo"};
  Assumption a;
  a.kind = PredicateKind::Periodic;
  a.subject = f;
  a.lhs = period;
  return a;
}

Assumption greater(const Expression& lhs, const Expression& rhs) {
  Assumption a;
  a.kind = PredicateKind::Greater;
  a.lhs = lhs;
  a.rhs = rhs;
  return a;
}

Assumption less(const Expression& lhs, const Expression& rhs) {
  Assumption a;
  a.kind = PredicateKind::Less;
  a.lhs = lhs;
  a.rhs = rhs;
  return a;
}

Assumption equal(const Expression& lhs, const Expression& rhs) {
  Assumption a;
  a.kind = PredicateKind::Equal;
  a.lhs = lhs;
  a.rhs = rhs;
  return a;
}

Assumptions assumptions(std::initializer_list<Assumption> items) { return Assumptions(items); }

const char* condition_policy_name(ConditionPolicy policy) {
  switch (policy) {
    case ConditionPolicy::Automatic: return "automatic";
    case ConditionPolicy::Always: return "always";
    case ConditionPolicy::Never: return "never";
    case ConditionPolicy::RejectConditional: return "reject-conditional";
  }
  return "?";
}

// --- construtores inline extraídos do header (declarações ficam no .hpp) ---
Assumptions::Assumptions(std::vector<Assumption> items) : items_(std::move(items)) {}

Assumptions::Assumptions(std::initializer_list<Assumption> items) : items_(items) {}

}  // namespace symmath

template class std::vector<symmath::Assumption>;
