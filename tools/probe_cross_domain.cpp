// probe_cross_domain.cpp — auditoria DOMÍNIOS CRUZADOS da SymMath: onde UM domínio consome
// OUTRO dentro da estrutura (derivada de vetores/matrizes, matrizes com integrais dentro,
// complexos em solve, integrais aninhados em integrais, séries compostas, limites sobre List,
// numérico sobre simbólico, otimização/LP sobre integrais, matrizes paramétricas).
//
// Ferramenta de desenvolvimento: fora do build da biblioteca (estilo tools/probe_audit.cpp).
// Uso: g++ -std=c++17 -I include -I src tools/probe_cross_domain.cpp build-xdo/libsymmath.a -o probe_xdo.exe
// REGRAS DE OUTPUT: cada caso imprime UMA linha estruturada; sem try/catch — apenas superfícies
// que DEVOLVERAM estruturado (sucesso ou ausência). Sem chamada de entrada potencialmente inválida.
#include "symmath/symmath.hpp"

#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

using namespace symmath;

namespace {

Expression X() { return symbol("x"); }

void line(const char* id, const std::string& body) { std::printf("%-7s | %s\n", id, body.c_str()); }

std::string fmt(const Expression& e) { return e.is_null() ? "<null>" : format(e); }

std::string rat(const Rational& r) {
  std::ostringstream os;
  os << r;
  return os.str();
}

IntegrateOptions no_const() {
  IntegrateOptions o;
  o.constants = ConstantPolicy::None;
  return o;
}

Matrix derivative_matrix(const Matrix& m, const Expression& var) {
  std::vector<Vector> rows(m.rows());
  for (long long r = 1; r <= m.rows(); ++r)
    for (long long c = 1; c <= m.cols(); ++c) rows[r - 1].push_back(differentiate(m.at(r, c), var));
  return Matrix::from_rows(rows);
}

}  // namespace

int main() {
  const Expression x = X();
  const Expression t = symbol("t");

  // ================= CASO 1: DIFFERENTIVE × LINALG =========================
  {
    const Vector v{make_pow(x, number(2)), sin(x), make_add({x, number(1)})};
    bool all_ok = true;
    std::string forms;
    for (const auto& comp : v) {
      const Expression d = differentiate(comp, x);
      all_ok = all_ok && !d.is_null();
      forms += fmt(d) + "; ";
    }
    line("XD1a", "componentwise vector derivada não-nula? " + std::to_string(all_ok) + " formas=" + forms);

    const Expression d1 = differentiate(make_pow(x, number(2)), x);
    line("XD1b", "d/dx x^2 = " + fmt(d1) + " equal(2*x)? " + (d1 == mul({number(2), x}) ? "1" : "0"));
    const Expression d2 = differentiate(sin(x), x);
    line("XD1c", "d/dx sen x = " + fmt(d2) + " equal(cos x)? " + (d2 == cos(x) ? "1" : "0"));
    line("XD1d", "differentiate(list(x^2,x)) = " + fmt(differentiate(list({make_pow(x, number(2)), x}), x)));

    const Matrix m = Matrix::from_rows({{sin(x), make_pow(x, number(2))}, {exp(x), x}});
    const Matrix dm = derivative_matrix(m, x);
    line("XD1e", "matriz(funcoes) d/dx componente-a-componente to_expression = " + fmt(to_expression(dm)));

    // identidade cruzada: d/dtt[dot(matvec(M,v),w)] == dot(matvec(dM/dtt,v),w)?
    const Expression tt = symbol("tt");
    const Matrix mt = Matrix::from_rows({{make_pow(tt, number(2)), sin(tt)},
                                         {number(3), make_mul({tt, exp(tt)})}});
    const Vector vv{tt, number(1)};
    const Vector ww{number(1), tt};
    const Expression lhs = differentiate(dot(matvec(mt, vv), ww), tt);
    const Expression rhs = dot(matvec(derivative_matrix(mt, tt), vv), ww);
    line("XD1f", "leibniz matricial: lhs=" + fmt(lhs) + " rhs=" + fmt(rhs) +
             " equivalent? " + (equivalent(lhs, rhs) ? "1" : "0") +
             " expr_equal(expand ambos)? " +
             std::to_string(expr_equal(expand(lhs), expand(rhs))));
  }

  // ================= CASO 2: INTEGRAL × LINALG =============================
  {
    // matriz cujas entradas SAEM de integrate(): M(t) = [[∫t² dt, ∫cos t dt],[∫sen t dt, ∫3 dt]]
    const IntegrationResult i_t2 = integrate(make_pow(t, number(2)), t, no_const());
    const IntegrationResult i_cos = integrate(cos(t), t, no_const());
    const IntegrationResult i_sin = integrate(sin(t), t, no_const());
    const IntegrationResult i_3 = integrate(number(3), t, no_const());
    line("XD2a", "entradas integradas: t^2->" + fmt(i_t2.value) + " cos->" + fmt(i_cos.value) +
                 " sin->" + fmt(i_sin.value) + " 3->" + fmt(i_3.value));
    if (i_t2.resolved() && i_cos.resolved() && i_sin.resolved() && i_3.resolved()) {
      const Matrix m = Matrix::from_rows({{i_t2.value, i_cos.value}, {i_sin.value, i_3.value}});
      const Vector v{t, number(1)};
      const Vector w{number(1), t};
      const Expression product = dot(matvec(m, v), w);
      line("XD2b", "dot(matvec(M(t),v),w) = " + fmt(product));
      const Expression derived = differentiate(product, t);
      line("XD2c", "d/dt produto = " + fmt(derived) + " (deveria ser o integrando original combinado)");
    }
    // ponte AST: matriz construída de integrais → to_expression → try_matrix roundtrip
    const IntegrationResult one_third = integrate(make_pow(t, number(2)), t, no_const());
    if (one_third.resolved()) {
      const Matrix m = Matrix::from_rows({{one_third.value}});
      line("XD2d", std::string("roundtrip 1x1 via to_expression/try_matrix? ") +
               (try_matrix(to_expression(m)).has_value() ? "1" : "0"));
    }
    // cadeia EXATA: integrais DEFINIDAS racionais alimentam matriz → det/inverse exatos
    const IntegrationResult d1 = integrate_definite(make_pow(x, number(2)), IteratedRange{x, number(0), number(1)});
    const IntegrationResult d2 = integrate_definite(make_add({make_mul({number(2), x}), number(1)}),
                                                    IteratedRange{x, number(0), number(2)});
    line("XD2e", "definidas: int0^1 x^2 = " + fmt(d1.value) + " status=" + integration_status_name(d1.status) +
                 " | int0^2 2x+1 = " + fmt(d2.value) + " status=" + integration_status_name(d2.status));
    if (d1.resolved() && d2.resolved()) {
      const Matrix sm = Matrix::from_rows({{d1.value, number(2)}, {number(4), d2.value}});
      const auto det = determinant(sm);
      line("XD2f", "det([[1/3,2],[4,5]])... valor=" + fmt(det.value) + " failure=" + failure_kind_name(det.failure));
    }
  }

  // ================= CASO 3: SOLVE × COMPLEX ===============================
  {
    const SolutionSet sol = solve({cond_equal(make_add({make_pow(x, number(2)), number(1)}), number(0))},
                                  {x});
    std::string roots;
    for (const auto& assignment : sol.solutions)
      for (const auto& rep : assignment) roots += fmt(rep.to) + " ";
    line("XD3a", "solve(x^2+1=0): size=" + std::to_string(sol.size()) + " status=" + solve_status_name(sol.status) +
                 " raizes=[" + roots + "]");
    // substituir as raízes na equação via substitute + complex_expand deve zerar EXATO em Q(i)
    for (const auto& assignment : sol.solutions) {
      const Expression eq = cond_equal(make_add({make_pow(x, number(2)), number(1)}), number(0));
      Expression applied = eq;
      for (const auto& rep : assignment) applied = substitute(applied, rep.from, rep.to);
      const Expression closed = complex_expand(applied);
      line("XD3b", "substitute+complex_expand -> " + fmt(closed));
    }
    // identidade |raiz|^2 = z*z̄ via complex_abs / complex_conjugate
    for (const auto& assignment : sol.solutions) {
      const Expression z = assignment.front().to;
      line("XD3c", "|z| = " + fmt(complex_abs(z)) + " conj(z) = " + fmt(complex_conjugate(z)));
      if (!complex_abs(z).is_null() && !complex_conjugate(z).is_null()) {
        const Expression sq = complex_expand(make_mul({complex_abs(z), complex_abs(z)}));
        const Expression prod = complex_expand(make_mul({z, complex_conjugate(z)}));
        line("XD3d", "|z|^2 = " + fmt(sq) + " z*conj = " + fmt(prod) + " iguais? " + (sq == prod ? "1" : "0"));
      }
    }
  }

  // ================= CASO 4: INTEGRAL × INTEGRAL (aninhamento) =============
  {
    // pipeline manual hoje disponível: interno ∫t dt = t²/2; substitui t:=x; externa FTC 0..1 → 1/6?
    const IntegrationResult inner = integrate(t, t, no_const());
    line("XD4a", "interno ∫t dt = " + fmt(inner.value) + " status=" + integration_status_name(inner.status));
    if (inner.resolved()) {
      const Expression g = substitute(inner.value, t, x);
      const IntegrationResult outer = integrate_definite(g, IteratedRange{x, number(0), number(1)});
      line("XD4b", "externa ∫0^1 [x^2/2] dx = " + fmt(outer.value) + " status=" + integration_status_name(outer.status) +
                   " failure=" + failure_kind_name(outer.failure));
    }
    // integrate_iterated com ranges aninhadas (upper dependente da variável externa)
    const std::vector<IteratedRange> nested{{x, number(0), number(1)}, {t, number(0), x}};
    const IntegrationResult it = integrate_iterated(t, nested);
    line("XD4c", "integrate_iterated ∫0^1[∫0^x t dt]dx = " + fmt(it.value) +
                 " status=" + integration_status_name(it.status) + " failure=" + failure_kind_name(it.failure));
    // limite simbólico na definida
    const IntegrationResult sym_bound = integrate_definite(make_pow(t, number(2)), IteratedRange{t, number(0), x});
    line("XD4d", "integrate_definite ∫0^x t^2 dt = " + fmt(sym_bound.value) +
                 " status=" + integration_status_name(sym_bound.status) + " failure=" + failure_kind_name(sym_bound.failure));
  }

  // ================= CASO 5: SERIES × TRANSCENDENTAIS ======================
  {
    const SeriesData s_sin_sq = taylor(sin(make_pow(x, number(2))), x, 7);
    line("XD5a", "taylor sen(x^2) ordem 7: expression=" + fmt(s_sin_sq.expression) +
                 " residual_order=" + (s_sin_sq.expression.is_null() ? "?" : "ver O") +
                 " has_residual=" + (s_sin_sq.expression.is_null() ? "?" :
                                     std::to_string(has_residual_term(s_sin_sq.expression))));
    const SeriesData s_prod = taylor(make_mul({x, log(make_add({number(1), x}))}), x, 5);
    line("XD5b", "taylor x*log(1+x) ordem 5: " + fmt(s_prod.expression));
    const SeriesData s_sine = taylor(sin(x), x, 5);
    line("XD5c", "taylor sen x ordem 5: " + fmt(s_sine.expression));
    if (!s_sine.expression.is_null()) {
      const Expression trunc = truncate_to_order(sin(x), x, 5);
      line("XD5d", "truncate_to_order(sen x,5) = " + fmt(trunc) + " has_residual=" +
               std::to_string(has_residual_term(trunc)));
      // O(...) atravessa componentes de vetor?
      const Vector comps{trunc, truncate_to_order(cos(x), x, 4)};
      bool all_residual = true;
      for (const auto& c : comps) all_residual = all_residual && has_residual_term(c);
      line("XD5e", "vetor de truncados: todos têm O(...)? " + std::to_string(all_residual));
    }
    // consistência derivação×série: d/dx(series truncada de sen) ≈ series de cos
    if (!s_sine.expression.is_null()) {
      const Expression normal = normal_series(s_sine);
      const Expression d = differentiate(normal, x);
      const SeriesData s_cos = taylor(cos(x), x, 4);
      line("XD5f", "d/dx Normal(sen) = " + fmt(d) + " vs series(cos,4) = " + fmt(s_cos.expression));
    }
    // compose_series
    if (!s_sine.expression.is_null())
      line("XD5g", "compose_series(sen, x^2) = " + fmt(compose_series(s_sine.expression, make_pow(x, number(2)))));
    // série em ponto arbitrário com transcendente
    const SeriesData at_one = taylor(log(make_add({number(1), x})), x, 3);
    line("XD5h", "taylor log(1+x) em 0 ordem 3 = " + fmt(at_one.expression));
  }

  // ================= CASO 6: LIMIT × ESTRUTURAS (List) =====================
  {
    const LimitResult on_list = limit(list({make_pow(x, number(2)), sin(x)}), limit_point(x, number(1)));
    line("XD6a", "limit(List) = " + fmt(on_list.value) + " status=" + limit_status_name(on_list.status) +
                 " failure=" + failure_kind_name(on_list.failure));
    // controle: limit em expressão real funciona
    const LimitResult ok = limit(make_pow(x, number(2)), limit_point(x, number(3)));
    line("XD6b", "controle limit(x^2,x->3) = " + fmt(ok.value) + " status=" + limit_status_name(ok.status));
  }

  // ================= CASO 7: NUMÉRICO × SIMBÓLICO ==========================
  {
    const Approximation cz = n_value(complex_number(number(3), number(4)), 16);
    line("XD7a", "n_value(3+4i): trustworthy=" + std::to_string(cz.trustworthy()) + " bound=" +
             bound_kind_name(cz.bound) + " value=" + rat(cz.value));
    const Approximation ci = n_value(complex_number(number(0), number(1)), 16);
    line("XD7b", "n_value(i): trustworthy=" + std::to_string(ci.trustworthy()));
    const RootsResult r = nroots(make_add({make_pow(x, number(2)), number(1)}), x);
    line("XD7c", "nroots(x^2+1): roots=" + std::to_string(r.roots.size()) + " complete=" +
             std::to_string(r.complete) + " status=" + numeric_status_name(r.status) +
             " failure=" + failure_kind_name(r.failure));
    // n_value sobre resultado de integrate com símbolo livre
    const IntegrationResult with_sym = integrate(make_pow(x, number(2)), x, no_const());
    if (with_sym.resolved()) {
      const Approximation nv = n_value(with_sym.value, 16);
      line("XD7d", "n_value(x^3/3): trustworthy=" + std::to_string(nv.trustworthy()) +
               " bound=" + bound_kind_name(nv.bound));
    }
    // bisseção exige amostrável: função contendo complex_number em [0,2]
    const FindRootResult br = find_root_bracketed(make_add({complex_number(number(0), number(1)), x}), x,
                                                  Rational{-2}, Rational{2});
    line("XD7e", std::string("find_root_bracketed(complex+x): status=") + numeric_status_name(br.status) +
             std::string(" failure=") + failure_kind_name(br.failure));
    // validação cruzada simbólico→numérico: nintegrate do polinômio saindo de integrate ≈ FTC exato
    const IntegrationResult prim = integrate(make_pow(x, number(2)), x, no_const());
    if (prim.resolved()) {
      const NIntegrationResult ni = nintegrate(prim.value, {IteratedRange{x, number(0), number(1)}});
      line("XD7f", "nintegrate(x^3/3,[0,1]) = " + rat(ni.value.value) +
               " status=" + numeric_status_name(ni.status) + " bound=" + bound_kind_name(ni.value.bound));
    }
  }

  // ================= CASO 8: OPTIMIZE/LP × INTEGRAIS =======================
  {
    // objetivo CONSTRUÍDO de integrais (polinômio resultante): minimizar x³/3 - ... usamos
    // resultado exato de integrate como parte do objetivo
    const IntegrationResult f = integrate(make_add({x, make_mul({number(-1), number(2)})}), x, no_const());  // x²/2 - 2x
    if (f.resolved()) {
      const OptimizationResult opt = n_minimize(f.value, {x});
      line("XD8a", std::string("n_minimize(integrate(x-2)): status=") + numeric_status_name(opt.status) +
               std::string(" failure=") + failure_kind_name(opt.failure) +
               (opt.point.empty() ? "" : " point0=" + rat(opt.point[0].re.value)));
    }
    // LP com objetivo/saídas vindas de integrais mas CONTENDO símbolo → contrato NotSupported?
    LinearProgram prog;
    const IntegrationResult with_free = integrate(make_pow(x, number(2)), x, no_const());
    if (with_free.resolved()) {
      prog.cost = {with_free.value, number(1)};
      prog.constraints = Matrix::from_rows({{number(1), number(1)}});
      prog.rhs = {number(2)};
      prog.senses = {ConstraintSense::AtLeast};
      const LpResult lp = linear_programming(prog);
      line("XD8b", std::string("LP com objetivo-symbolo (resultado de integrate): status=") + lp_status_name(lp.status) +
               std::string(" failure=") + failure_kind_name(lp.failure));
    }
    // controle: LP puramente racional resolve
    LinearProgram clean;
    clean.cost = {number(1), number(1)};
    clean.constraints = Matrix::from_rows({{number(1), number(1)}});
    clean.rhs = {number(2)};
    clean.senses = {ConstraintSense::AtLeast};
    const LpResult lpc = linear_programming(clean);
    line("XD8c", std::string("controle LP racional: status=") + lp_status_name(lpc.status) +
             std::string(" obj=") + fmt(lpc.objective));
  }

  // ================= CASO 9: MATRIZES × PARAMÉTRICOS =======================
  {
    const Matrix pm = Matrix::from_rows({{symbol("a"), number(1)}, {number(0), symbol("b")}});
    const EigenResult eig = eigensystem(pm);
    line("XD9a", "eigensystem([[a,1],[0,b]]): pairs=" + std::to_string(eig.pairs.size()) +
             " failure=" + failure_kind_name(eig.failure));
    const auto cp = characteristic_polynomial(pm, x);
    line("XD9b", "charpoly([[a,1],[0,b]]) = " + fmt(cp));
    // caminho racional-exato end-to-end: charpoly/eigen de matriz RACIONAL
    const Matrix rm = Matrix::from_rows({{number(7), number(0)}, {number(0), number(3)}});
    line("XD9c", "charpoly diag(7,3) = " + fmt(characteristic_polynomial(rm, x)));
    const EigenResult re = eigensystem(rm);
    std::string vals;
    for (const auto& p : re.pairs) vals += fmt(p.value) + "(m" + std::to_string(p.algebraic_multiplicity) + ") ";
    line("XD9d", "eigensystem diag(7,3): " + vals + "failure=" + failure_kind_name(re.failure));
    // sistema linear com entrada de integrate que REDUZ a racional (definida) → Gauss exato
    const IntegrationResult dd = integrate_definite(make_pow(x, number(3)), IteratedRange{x, number(0), number(2)});
    if (dd.resolved()) {
      const Matrix am = Matrix::from_rows({{dd.value, number(1)}, {number(1), number(2)}});
      const LinearSolution lsol = linear_solve(am, {number(5), number(3)});
      line("XD9e", "linear_solve com entrada=∫0^2 x^3 (=4): rank=" + std::to_string(lsol.rank) +
               " consistency=" + consistency_name(lsol.consistency) + " failure=" + failure_kind_name(lsol.failure));
    }
  }

  std::printf("\nprobe concluído\n");
  return 0;
}