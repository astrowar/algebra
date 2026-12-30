// core_bound_variables — docs/nodes_passo2.md Fase 8: variáveis ligadas em
// Lambda, Sum/Product, Integral e Series. Pins: alfa-equivalência separada de
// expr_equal, substitute sem captura, ligantes invisíveis para free-symbol
// analysis, e limites/ponto de expansão tratados como livres.
#include "harness.hpp"
#include "symmath/core/free_symbols.hpp"
#include "symmath/engine/status.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression lam(const char* param, const Expression& body) {
  return lambda({Identifier{param}}, body);
}

// REVIEW(unhandled)[likely]: Product is never alpha-tested (Sum, Integral, Series and Lambda are);
// expected a make_product bound-index rename case mirroring the Sum case.
void test_alpha_equivalence() {
  check(alpha_equivalent(lam("x", X()), lam("y", Y())), "λ(x).x ≡α λ(y).y");
  check(!expr_equal(lam("x", X()), lam("y", Y())), "alfa-equivalentes não são expr_equal");
  check(alpha_equivalent(lam("x", add({X(), Y()})), lam("z", add({symbol("z"), Y()}))),
        "renomeação preserva variável livre y");
  check(!alpha_equivalent(lam("x", add({X(), Y()})), lam("z", add({symbol("z"), symbol("w")}))),
        "variável livre distinta quebra alfa-equivalência");
  check(alpha_equivalent(make_sum(pow(symbol("k"), N(2)), symbol("k"), N(0), N(10)),
                         make_sum(pow(symbol("j"), N(2)), symbol("j"), N(0), N(10))),
        "Sum com índice renomeado é alfa-equivalente");
  check(!alpha_equivalent(make_sum(symbol("k"), symbol("k"), N(0), N(10)),
                          make_sum(symbol("k"), symbol("k"), N(0), N(11))),
        "limite superior livre diferente quebra equivalência");
  check(alpha_equivalent(integral_term(pow(X(), N(2)), X()), integral_term(pow(Y(), N(2)), Y())),
        "Integral com variável renomeada é alfa-equivalente");
  check(alpha_equivalent(series_term(X(), X(), N(0), 3), series_term(Y(), Y(), N(0), 3)),
        "Series com variável renomeada é alfa-equivalente");
  check(!alpha_equivalent(add({X(), Y()}), add({Y(), X()})), "ordem de filhos importa (não comuta)");
  check(alpha_equivalent(lam("x", lam("y", add({X(), Y()}))), lam("a", lam("b", add({symbol("a"), symbol("b")})))) ,
        "Lambdas aninhados renomeáveis");
}

void test_substitute_sem_captura() {
  const Expression lambda_xy = lam("x", add({X(), Y()}));
  const Expression substituted = substitute(lambda_xy, Y(), X());
  // y→x em λ(x).x+y: o x introduzido é livre; o parâmetro deve ser renomeado.
  check(substituted.type() == identity_of(FunctionalNodeType::Lambda), "resultado continua Lambda");
  check(substituted.args().size() == 2, "Lambda mantém um parâmetro + corpo");
  const Expression renamed_param = substituted.args()[0];
  check(renamed_param.type() == identity_of(AtomicNodeType::Symbol) &&
            renamed_param.symbol_identity() != Identifier{"x"},
        "parâmetro renomeado para evitar captura");
  check(alpha_equivalent(substituted, lam("z", add({symbol("z"), X()}))),
        "resultado alfa-equivalente a λ(z).z+x (semântica preservada)");
  // Sem risco de captura: parâmetro intacto.
  const Expression plain = substitute(lam("x", add({X(), Y()})), Y(), N(3));
  check(alpha_equivalent(plain, lam("x", add({X(), N(3)}))), "substituição livre não renomeia");
  // Ligante do Sum: substituir o índice não toca o corpo.
  const Expression sum_k = make_sum(pow(symbol("k"), N(2)), symbol("k"), N(0), N(10));
  const Expression sum_sub = substitute(sum_k, symbol("k"), N(5));
  check(expr_equal(sum_sub, sum_k), "substituição do índice ligado é identidade");
  // Limite superior livre é substituído.
  const Expression sum_n = substitute(make_sum(symbol("k"), symbol("k"), N(0), symbol("n")),
                                       symbol("n"), N(10));
  check(expr_equal(sum_n, make_sum(symbol("k"), symbol("k"), N(0), N(10))),
        "limite superior (livre) é substituído");
  // Integral: variável ligada preservada, integrando livre substituído.
  const Expression integral = substitute(integral_term(add({pow(X(), N(2)), Y()}), X()), Y(), N(2));
  check(expr_equal(integral, integral_term(add({pow(X(), N(2)), N(2)}), X())),
        "Integral: variável ligada intacta, livre substituída");
}

void test_analise_de_simbolos_ligados() {
  check(!mentions_symbol(make_sum(pow(symbol("k"), N(2)), symbol("k"), N(0), N(10)), symbol("k")),
        "índice de Sum não é menção livre");
  check(mentions_symbol(make_sum(symbol("k"), symbol("k"), N(0), symbol("k")), symbol("k")),
        "limite superior (livre) conta como menção");
  check(!mentions_symbol(integral_term(pow(X(), N(2)), X()), X()),
        "variável de integração não é menção livre");
  check(mentions_symbol(integral_term(Y(), X()), Y()), "símbolo livre no integrando conta");
  check(!has_free_symbol(make_sum(pow(symbol("k"), N(2)), symbol("k"), N(0), N(10))),
        "Sum só com índice ligado não tem símbolo livre");
  check(has_free_symbol(make_sum(symbol("k"), symbol("k"), N(0), symbol("n"))),
        "Sum com limite livre tem símbolo livre");
  check(!has_free_symbol(lam("x", X())) && has_free_symbol(lam("x", add({X(), Y()}))),
        "Lambda: só o corpo com variável livre conta");
  check(!has_free_symbol(series_term(pow(X(), N(2)), X(), N(0), 3)) &&
            has_free_symbol(series_term(X(), X(), Y(), 3)),
        "Series: variável ligada; ponto de expansão livre conta");
}

}  // namespace

static int symmath_suite_core_bound_variables() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-bound-variables\n";
  scenario("alpha_equivalence", test_alpha_equivalence);
  scenario("substitute_sem_captura", test_substitute_sem_captura);
  scenario("analise_de_simbolos_ligados", test_analise_de_simbolos_ligados);
  return report("core-bound-variables valida");
}

SYM_MATH_REGISTER("core_bound_variables", "core", symmath_suite_core_bound_variables)
