// onda1-lib RED probe: motivo tipado p/ componentes bloqueados (grad/jac/hess/div/curl)
// + literal diff_order_not_positive_int. Medicao ANTES de qualquer edicao.
#include <cstdio>
#include <string>
#include "symmath/calculus/vector_ops.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/failure_matrix.hpp"
using namespace symmath;

static Expression X() { return symbol("x"); }
static Expression Y() { return symbol("y"); }

static const char* kind_str(FailureKind k) { return failure_kind_name(k); }

static void show_grad(const char* label, GradientResult& r) {
  printf("grad %-28s blocked_at=%zu kind=%s reason=%s\n", label,
         r.blocked_at.value_or(999), kind_str(r.failure),
         r.reason ? r.reason : "<nullptr>");
}
static void show_jac(const char* label, JacobianResult& r) {
  printf("jac  %-28s blocked_row=%zu kind=%s reason=%s\n", label,
         r.blocked_row.value_or(999), kind_str(r.failure),
         r.reason ? r.reason : "<nullptr>");
}
static void show_hess(const char* label, HessianResult& r) {
  printf("hess %-28s kind=%s reason=%s certainty=%s\n", label, kind_str(r.failure),
         r.reason ? r.reason : "<nullptr>", hessian_certainty_name(r.certainty));
}
static void show_out(const char* label, VectorFieldOutcome& r) {
  printf("div  %-28s kind=%s reason=%s\n", label, kind_str(r.failure),
         r.reason ? r.reason : "<nullptr>");
}

int main() {
  const Expression x = X(), y = Y();
  const std::vector<DiffVar> xy{diff_var(x), diff_var(y)};

  // --- P1: componentes bloqueados SEM reason hoje ---------------------------------
  {
    auto r = gradient(make_fn(FnKind::Abs, {make_mul({x, y})}), xy);
    show_grad("abs sem hypothesis", r);
    auto m = failure_matrix_lookup(r.reason);
    printf("       lookup(reason)=%s\n", m ? "na-norma" : "FORA-da-norma/null");
  }
  {
    auto r = gradient(make_fn(FnKind::Floor, {x}), xy);
    show_grad("floor fora das regras", r);
  }
  {
    auto j = jacobian(list({make_fn(FnKind::Floor, {x}), y}), xy);
    show_jac("jac floor(linha0)", j);
  }
  {
    auto h = hessian(make_add({make_fn(FnKind::Floor, {x}), make_pow(y, number(2))}), xy);
    show_hess("hess floor+yy", h);
  }
  {
    auto d = divergence(list({make_fn(FnKind::Floor, {x}), y}), xy);
    show_out("div floor", d);
  }
  // controle: gap de átomo Derivative JA tem literal normatizado e propaga?
  {
    Expression dy = rebuild(NodeType::Derivative, {y, list({number(1)})});
    auto r = gradient(make_mul({dy, x}), xy);
    show_grad("controle D(y,1)*x wrt-x?", r);
  }

  // --- P3: ordem nao positiva-inteira em DiffVar -----------------------------------
  {
    DiffVar half{x, rational(1, 2)};
    try {
      auto r = gradient(make_pow(x, x), {half});
      show_grad("ordem 1/2 (fracionaria)", r);
    } catch (const std::exception& e) { printf("grad ordem 1/2: EXCECAO %s\n", e.what()); }
  }
  {
    DiffVar neg{x, number(-2)};
    try {
      auto r = gradient(make_pow(x, number(2)), {neg});
      show_grad("ordem -2 (negativa)", r);
    } catch (const std::exception& e) { printf("grad ordem -2: EXCECAO [domain_error] %s\n", e.what()); }
  }
  {
    DiffVar zero{x, number(0)};
    try {
      auto r = gradient(make_pow(x, number(2)), {zero});
      show_grad("ordem 0 (identidade legitima?)", r);
      printf("       components=%zu complete=%d\n", r.components.size(), (int)r.complete());
    } catch (const std::exception& e) { printf("grad ordem 0: EXCECAO %s\n", e.what()); }
  }
  {
    DiffVar symv{x, symbol("n")};
    try {
      auto r = gradient(make_pow(x, number(2)), {symv});
      show_grad("ordem simbolica n", r);
    } catch (const std::exception& e) { printf("grad ordem simbo: EXCECAO %s\n", e.what()); }
  }
  // literal existe na norma publica?
  {
    const FailureMatrixEntry* e = failure_matrix_lookup("diff_order_not_positive_int");
    printf("norma diff_order_not_positive_int: %s\n", e ? "PRESENT" : "AUSENTE");
  }
  return 0;
}