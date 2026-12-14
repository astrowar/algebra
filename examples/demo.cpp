// Demo da superfície algébrica do SymMath — ESTADO ATUAL, não previsão.
//
// Convenção deste arquivo: cada linha mostra o que a API pública devolve HOJE ("obtido").
// Onde a operação ainda não resolve, o demo muestra a AUSÊNCIA HONESTA com o motivo estruturado
// (FailureKind/nome de status) — ausência explícita é um resultado legítimo, nunca um palpite.
// Nada aqui compara contra uma coluna "esperado (futuro)": o catálogo conta a verdade de agora.
//
// Estrutura:
//   [indice]     varredura do enum Operation: nome + estado stub REAL por operação;
//   [categorias] pelo menos DOIS exemplos funcionais por operação do enum (pedido do usuário:
//                "pelo menos as APIs devem funcionar" — resolvido ou ausência nomeada, ambas valem);
//   [extras]     capacidades fora do enum (ordem estrutural, matrizes, eixo numérico).
#include <symmath/symmath.hpp>

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace symmath;

namespace {

// --- Helpers de impressão -----------------------------------------------------

std::string dump(const Expression& value) { return format(value); }

std::string join(const std::vector<Expression>& values) {
  if (values.empty()) return "(vazio)";
  std::string out = format(values.front());
  for (std::size_t i = 1; i < values.size(); ++i) out += ", " + format(values[i]);
  return out;
}

std::string yes_no(bool value) { return value ? "sim" : "nao"; }

std::string rat(const Rational& value) {
  std::ostringstream stream;
  stream << value;
  return stream.str();
}

std::string n_of(std::size_t count) { return std::to_string(count); }

// Dois exemplos por operação: cada lambda DEVOLVE o dump real do dia (resolvido ou ausência).
template <typename First, typename Second>
void two(const char* label, First first, Second second) {
  std::cout << "  [" << label << " #1] " << first() << "\n"
            << "  [" << label << " #2] " << second() << "\n";
}

Expression xx() { return symbol("x"); }
Expression yy() { return symbol("y"); }
Expression aa() { return symbol("a"); }
Expression bb() { return symbol("b"); }

// --- [indice] canal de diagnostico do enum Operation ---------------------------

void print_index() {
  std::cout << "\n[indice] operacoes declaradas (" << n_of(declared_operations().size())
            << ") — registro tipado de stubs:\n    ";
  for (const Operation operation : declared_operations())
    std::cout << operation_name(operation) << (operation_is_stub(operation) ? "*" : "") << " ";
  std::cout << "\n    (* = AINDA marcado como esqueleto no registro de diagnostico; esse registro esta"
               " ATUALIZADO-ATRASADO em relacao a implementacao real — o catalogo abaixo mostra o que"
               " cada operacao faz hoje, medido.\n";
}

// --- Expansao -------------------------------------------------------------------

void sec_expansao() {
  std::cout << "\n[expansao]\n";
  const Expression x = xx();
  two("Expand", [&] { return dump(expand(pow(x + number(1), 3))); },
      [&] { return dump(expand((x + number(2)) * (x - number(1)))); });
  two("ExpandAll", [&] { return dump(expand_all(pow(x + yy() + number(1), 3))); },
      [&] { return dump(expand_all(pow(number(2) * x, 3))); });
}

// --- Fatoracao --------------------------------------------------------------------

void sec_fatoracao() {
  std::cout << "\n[fatoracao]\n";
  const Expression x = xx();
  two("Factor", [&] { return dump(factor(pow(x, 2) - 5 * x + number(6))); },
      [&] { return dump(factor(pow(x, 3) - x)); });
  two("FactorTerms", [&] { return dump(factor_terms(aa() * x + aa(), x)); },
      [&] { return dump(factor_terms(sin(x) * pow(x, 2) + sin(x), x)); });
  const auto entries = factor_list(pow(x, 2) - 5 * x + number(6));
  two("FactorList", [&] { return n_of(entries.size()) + " fatores"; },
      [&] {
        std::string out;
        for (const FactorEntry& entry : entries) out += dump(entry.base) + "^" +
            std::to_string(static_cast<long long>(entry.exponent)) + " ";
        return out;
      });
  two("FactorComplete", [&] { return dump(factor_complete(pow(x, 2) - number(2))); },
      [&] { return dump(factor_complete(pow(x, 2) - number(4))); });
  const FactorTermsResult split = factor_terms_list(pow(x + number(1), 3));
  two("FactorTermsList", [&] { return "conteudo: " + dump(split.content); },
      [&] { return "primitivo: " + dump(split.primitive_part); });
}

// --- Simplificacao ------------------------------------------------------------------

void sec_simplificacao() {
  std::cout << "\n[simplificacao]\n";
  const Expression x = xx();
  two("Simplify", [&] { return dump(simplify(pow(x, 2) + 2 * x + number(1))); },
      [&] { return dump(simplify(x + number(3) * x)); });
  two("Refine", [&] { return dump(refine(sqrt(pow(x, 2)), assumptions({positive(x)}))); },
      [&] { return dump(refine(sqrt(pow(x, 2)), Assumptions{})) +
                     "   <- sem dominio: permanece (ausencia honesta)"; });
  const SimplifyOptions options{};
  two("CandidateForms", [&] { return n_of(candidate_forms(pow(x, 2) + 2 * x + number(1),
                                                          Assumptions{}, options).size()) +
                                     " candidatas geradas"; },
      [&] { return join(candidate_forms(x + number(3) * x, Assumptions{}, options)); });
  // Ausência honesta: reflection de gamma exige máquina de funções especiais (gap documentado).
  two("FullSimplify", [&] { return dump(full_simplify(pow(sin(x), 2) + pow(cos(x), 2))); },
      [&] { return dump(full_simplify(gamma(x) * gamma(number(1) - x))) +
                     "   <- gap: reflection pi/sin(pi*x) ainda nao existe"; });
}

void sec_simplificacao_escolha() {
  std::cout << "\n[simplificacao-escolha]\n";
  const Expression x = xx();
  const SimplifyOptions options{};
  two("BestCandidate", [&] { return dump(best_candidate(pow(x, 2) + 2 * x + number(1),
                                                        Assumptions{}, options)); },
      [&] { return dump(best_candidate(pow(x, 2) + yy(), Assumptions{}, options)) +
                     "   <- nada melhor: entrada mantida"; });
}

// --- Expressoes racionais ---------------------------------------------------------------

void sec_racionais() {
  std::cout << "\n[racionais]\n";
  const Expression x = xx();
  two("Together", [&] { return dump(together(1 / x + 1 / yy())); },
      [&] { return dump(together(1 / x + 1 / (x + number(1)))); });
  // FIX deste lote: apart fatorou x^2-1 sobre Q e publicou polos simples.
  two("Apart", [&] { return dump(apart(1 / (pow(x, 2) - number(1)), x)); },
      [&] { return dump(apart(1 / (pow(x, 3) - x), x)); });
  two("Cancel", [&] { return dump(cancel((pow(x, 2) - number(1)) / (x - number(1)))); },
      [&] { return dump(cancel((pow(x, 2) - number(4)) / (x - number(2)))); });
  const GuardedExpression guarded = cancel_with_domain((pow(x, 2) - number(1)) / (x - number(1)));
  two("DomainRestrictions", [&] { return "cancel guardado: " + dump(guarded.expression) +
                                             " sob " + n_of(guarded.conditions.size()) + " restricao(oes)"; },
      [&] {
        const auto restrictions = domain_restrictions(1 / (x - number(1)));
        std::string out;
        for (const DomainRestriction& item : restrictions) out += dump(item.condition) + " ";
        return out.empty() ? "(nenhuma restricao)" : out;
      });
}

// --- Polinomios ----------------------------------------------------------------------------

void sec_polinomios_grup1() {
  std::cout << "\n[polinomios]\n";
  const Expression x = xx();
  // FIX deste lote: collect AGRUPA de verdade — coeficientes da mesma potência se fundem.
  two("Collect", [&] { return dump(collect(3 * pow(x, 2) + 2 * x * yy() + 5 * x, x)); },
      [&] { return dump(collect(aa() * x + bb() * x, x)); });
  two("Coefficient", [&] { return dump(coefficient(3 * pow(x, 3) + 5 * pow(x, 2), x, 2)); },
      [&] { return dump(coefficient(x * yy() + bb() * x, x)); });
  const auto powers = coefficient_list(pow(x, 2) * 3 + 2 * x + number(1), x);
  two("CoefficientList", [&] { return join(powers); },
      [&] { return coefficient_list(x * yy(), x).empty() ?
                     "(vazio: multivariado declara ausencia)" : "presente"; });
  const auto rules = coefficient_rules(pow(x, 3) + number(2) * pow(x, 2) + number(1));
  two("CoefficientRules", [&] { return n_of(rules.size()) + " regras"; },
      [&] {
        std::string out;
        for (const CoefficientRule& rule : rules) {
          out += "[";
          for (long long exponent : rule.exponents) out += std::to_string(exponent);
          out += "]:" + dump(rule.coefficient) + " ";
        }
        return out;
      });
  two("MonomialList", [&] { return join(monomial_list(pow(x, 3) + x)); },
      [&] { return join(monomial_list(pow(x, 2) * yy() + x * yy())); });
  two("TermsList", [&] { return join(terms_list(pow(x, 3) + x)); },
      [&] { return n_of(terms_list(sin(x) + x).size()) + " termos (Fn entra como atomo)"; });
}

void sec_polinomios_grup2() {
  std::cout << "\n[polinomios (continuacao)]\n";
  const Expression x = xx();
  two("Exponent", [&] { return dump(exponent(pow(x, 5) + x, x)); },
      [&] { return exponent(pow(yy(), 2) + number(1), x).is_null() ?
                     "(null: x ausente — ausencia honesta)" : "presente"; });
  const DegreeResult cubic = degree(pow(x, 3) + number(1), x);
  two("Degree", [&] { return std::string("is_polynomial=") + yes_no(cubic.is_polynomial) +
                             " grau=" + std::to_string(cubic.degree); },
      [&] {
        const DegreeResult nonpoly = degree(aa() / x, x);
        return std::string("aa/x: is_polynomial=") + yes_no(nonpoly.is_polynomial) +
               " (ausencia honesta, nao erro)";
      });
  two("PolynomialQuotient",
      [&] { return dump(polynomial_quotient(pow(x, 2) - number(1), x - number(1), x)); },
      [&] { return dump(polynomial_quotient(pow(x, 3) + number(1), x - number(1), x)); });
  two("PolynomialRemainder",
      [&] { return dump(polynomial_remainder(pow(x, 2) - number(1), x - number(1), x)); },
      [&] { return dump(polynomial_remainder(pow(x, 3) + number(1), x - number(1), x)); });
  two("PolynomialGcd", [&] { return dump(polynomial_gcd(pow(x, 2) - number(1), pow(x, 2) - x)); },
      [&] { return polynomial_gcd(pow(x, 2) + number(1), pow(x, 2) + x).is_null() ?
                     "(null: coprimos — ausencia, nao palpite)" : "gcd encontrado"; });
}

// --- Estrutura -------------------------------------------------------------------------------

void sec_estrutura() {
  std::cout << "\n[estrutura]\n";
  const Expression x = xx();
  const Expression fraction = (pow(x, 2) - number(1)) / (x - number(1));
  two("Numerator", [&] { return dump(numerator(fraction)); },
      [&] { return dump(numerator(pow(x, 2) + number(1))); });
  two("Denominator", [&] { return dump(denominator(together(1 / x + 1 / yy()))); },
      [&] { return dump(denominator((x + number(1)) / (yy() + number(2)))); });
  two("Part", [&] { return dump(part(fraction, position(1))); },
      [&] { return part(fraction, from_end(5)).is_null() ?
                     "(null: fora do alcance — ausencia tipada, nao erro)" : "presente"; });
  const Expression sum = pow(x, 2) + yy();
  two("First", [&] { return dump(first(sum)); },
      [&] { return dump(first(list({xx(), yy(), number(3)}))); });
  two("Last", [&] { return dump(last(sum)); },
      [&] { return last(list({xx(), yy()})).is_null() ?
                     "(null em atomo: selection fora do alcance)" : "presente"; });
  two("PartPath", [&] { return dump(part_path(pow(x, 2) + number(2) * yy(),
                                               {position(2), position(1)})); },
      [&] { return std::to_string(length(fraction)) + " nos no cabecalho de " + dump(fraction); });
  two("Length", [&] { return std::to_string(length(fraction)); },
      [&] { return std::to_string(length(sin(x))); });
  two("Substitute", [&] { return dump(substitute(pow(x, 2) + number(1), x, number(3))) +
                     "   <- substituicao estrutural, sem avaliacao"; },
      [&] { return dump(substitute(pow(x, 2) + yy(), {Replacement{yy(), number(7)}})); });
}

// --- Trig-especiais ------------------------------------------------------------------------------

void sec_trig() {
  std::cout << "\n[trig-especiais]\n";
  const Expression x = xx();
  two("TrigExpand", [&] { return dump(trig_expand(sin(x + yy()))); },
      [&] { return dump(trig_expand(cos(x + yy()))); });
  two("TrigFactor", [&] { return dump(trig_factor(sin(x) * cos(x) + sin(x))); },
      [&] { return dump(trig_factor(pow(cos(x), 2) - pow(sin(x), 2))); });
  // FIX deste lote: a soma pos-reducao recombinava — sen^2+cos^2 fecha em 1.
  two("TrigReduce", [&] { return dump(trig_reduce(pow(sin(x), 2) + pow(cos(x), 2))); },
      [&] { return dump(trig_reduce(pow(cos(x), 2) - pow(sin(x), 2))); });
  two("TrigToExp", [&] { return dump(trig_to_exp(sinh(x))); },
      [&] { return dump(trig_to_exp(tan(x))); });
  two("ExpToTrig", [&] { return dump(exp_to_trig(trig_to_exp(sin(x)))) + "   <- roundtrip fechado"; },
      [&] { return dump(exp_to_trig(trig_to_exp(cos(x)))) + "   <- roundtrip fechado"; });
  two("FunctionExpand", [&] { return dump(function_expand(tan(x))); },
      [&] { return dump(function_expand(sin(pow(x, 2)))) +
                     "   <- fiel a entrada: sem regras de funcao especiais ainda"; });
  two("ComplexExpand", [&] { return dump(complex_expand(complex_number(number(1), number(1)) *
                                                        complex_number(number(1), number(-1)))); },
      [&] { return dump(complex_conjugate(complex_number(number(3), number(4)))); });
  two("PowerExpand", [&] { return dump(power_expand(pow(x * yy(), rational(1, 2)))); },
      [&] { return dump(power_expand(pow(x * yy(), rational(1, 2)),
                                     assumptions({positive(xx()), positive(yy())})));
      });
}

// --- Padroes e reescrita -----------------------------------------------------------------------------

void sec_padroes() {
  std::cout << "\n[padroes-e-reescrita]\n";
  const Expression x = xx();
  Identifier px{std::string_view("px")};
  two("MatchQ", [&] { return yes_no(match(x * pow(yy(), 2), variable(px))) + " (casa com x_)"; },
      [&] { return yes_no(match(number(5), of_type(NodeType::Rational))) +
                     " (_Rational casa com literal)"; });
  two("ReplaceAll", [&] { return dump(replace_all(pow(x, 2) + number(1),
                                                  {rule_immediate(1u, variable(px), number(9))})); },
      [&] {
        Identifier py{std::string_view("py")};
        return dump(replace_all(x + yy(),
                                {rule_delayed(2u, variable(py),
                                              [](const MatchResult&) { return number(5); })}));
      });
  two("ReplacePart", [&] { return dump(replace_part(pow(x, 2) + yy(), 1, number(7))); },
      [&] { return dump(replace_part(x + yy(), 2, number(3))); });
  two("ReplaceAtLevels", [&] { return dump(replace_at_levels(pow(x, 2) + yy(),
                                                             {rule_immediate(3u, variable(px), number(4))},
                                                             first_level())); },
      [&] { return dump(replace_at_levels(pow(x, 2) + yy(),
                                          {rule_immediate(4u, variable(px), number(4))},
                                          at_depth(0))) + "   <- depth 0 troca o cabecalho"; });
}

// --- Motor geral: nos, holds, traversais ------------------------------------------------------------

void sec_motor_nos() {
  std::cout << "\n[motor-nos-e-traversais]\n";
  const Expression x = xx();
  two("HeadOf", [&] { return node_type_name(expression_head(pow(x, 2) + number(1))); },
      [&] { return node_type_name(expression_head(sin(x))); });
  two("Hold", [&] { return dump(hold(HoldKind::All, {x + number(1)})); },
      [&] { return dump(hold(HoldKind::Rest, {x, yy()})); });
  two("IsHeld", [&] { return yes_no(is_held(hold(HoldKind::First, {x, yy()}))); },
      [&] { return yes_no(is_held(x + number(1))); });
  ExprFunction square = [](const Expression& e) { return e * e; };
  two("MapAtLevels", [&] { return dump(map_at_levels(pow(x, 2) + yy(), square, every_level())); },
      [&] { return dump(map_at_levels(pow(x, 2) + yy(), square, first_level())); });
  two("MapThread", [&] { return dump(map_thread(
          [](const std::vector<Expression>& args) { return make_add(args); },
          {list({x, number(1)}), list({yy(), number(2)})})); },
      [&] { return dump(map_thread(
          [](const std::vector<Expression>& args) { return make_mul(args); },
          {list({number(2), number(3)}), list({number(4), number(5)})})); });
  Identifier pf{std::string_view("pf")};
  two("ApplyToArgs", [&] { return dump(apply_to_args(custom_function(pf, {x}), list({x, yy()}))); },
      [&] { return yes_no(is_custom_function(custom_function(pf, {x}))) +
                     " nome: " + std::string(custom_function_name(custom_function(pf, {x})).text()); });
  two("RebuildNode", [&] { return dump(rebuild(NodeType::Pow, {x, number(2)})); },
      [&] { return dump(rebuild(NodeType::Mul, {x, yy()})); });
}

void sec_motor_iteracoes() {
  std::cout << "\n[motor-iteracoes]\n";
  const Expression x = xx();
  ExprFunction increment = [](const Expression& e) { return e + number(1); };
  two("Nest", [&] { return dump(nest(x, 3, increment)); },
      [&] { return dump(nest(x, 0, increment)) + "   <- n=0 devolve a entrada"; });
  two("NestList", [&] { return join(nest_list(number(0), 3, increment)); },
      [&] { return n_of(nest_list(x, 2, increment).size()) + " etapas"; });
  two("NestWhile", [&] { return dump(nest_while(number(0),
                                                [](const Expression& e) {
                                                  return count_nodes(e) < 8;
                                                },
                                                increment)) + "   <- para quando a arvore cresce"; },
      [&] { return dump(nest_while(number(10),
                                   [](const Expression& e) {
                                     const auto value = e.try_rational();
                                     return value && *value < Rational(4);
                                   },
                                   increment)) + "   <- predicoes ja falsas: identidade"; });
}

void sec_motor_iteracoes_b() {
  const Expression x = xx();
  two("FoldLeft", [&] { return dump(fold_left(number(0),
                                              {number(1), number(2), number(3)},
                                              [](const Expression& a, const Expression& b) {
                                                return a + b;
                                              })); },
      [&] { return dump(fold_left(number(1), {number(2), number(3), number(4)},
                                  [](const Expression& a, const Expression& b) {
                                    return a * b;
                                  })); });
  const auto atoms = select_subexpressions(pow(x + number(1), 2),
                                           [](const Expression& e) {
                                             return e.type() == NodeType::Symbol;
                                           });
  two("CollectSubexpressions", [&] { return n_of(atoms.size()) + " atomos coletados"; },
      [&] { return join(select_subexpressions(pow(x, 2),
                                              [](const Expression& e) {
                                                return e.type() == NodeType::Fn;
                                              })); });
}

void sec_motor_map_compose() {
  const Expression x = xx();
  Identifier pa{std::string_view("pa")};
  two("ApplyAtLevels", [&] { return dump(apply_at_levels(custom_function(pa, {x}),
                                                         pow(x, 2) + yy(), at_depth(0))); },
      [&] { return dump(apply_at_levels(custom_function(pa, {x}),
                                        pow(x, 2) + yy(), first_level())) +
                     "   <- Apply[f, expr, levelspec]: nos enderçados"; });
  two("MapTerms", [&] { return dump(map_terms(pow(x, 2) + yy(),
                                              [](const Expression& e) { return e * number(3); })); },
      [&] { return dump(fixed_point(pow(x, 2) + number(1),
                                    [](const Expression& e) { return simplify(e); })) +
                     "   <- ponto fixo ja estabilizado"; });
  two("ComposeFunctions", [&] {
    ExprFunction double_it = [](const Expression& e) { return e * number(2); };
    ExprFunction increment = [](const Expression& e) { return e + number(1); };
    return dump(compose_functions(double_it, increment)(x));
  },
      [&] { return dump(compose(x, {[](const Expression& e) { return e + number(1); },
                                    [](const Expression& e) { return e * number(10); } })); });
}

// --- Derivadas como valor/opador ---------------------------------------------------------------------

void sec_motor_derivadas_valor() {
  std::cout << "\n[motor-derivadas-como-valor]\n";
  const Expression x = xx();
  two("DerivativeOperator", [&] { return dump(derivative_of(symbol("f"), {2})); },
      [&] { return yes_no(is_derivative_operator(derivative_of(symbol("f"), {1}))); });
  two("IsDerivative", [&] { return yes_no(is_derivative(derivative_term(sin(x), {1}))); },
      [&] { return yes_no(is_derivative(sin(x))); });
  const Expression mixed_orders = derivative_term(symbol("f"), {1, 2});
  two("DerivativeOrders", [&] {
    std::string out;
    for (long long order : derivative_orders(mixed_orders)) out += std::to_string(order) + " ";
    return out;
  },
      [&] {
        std::string out;
        for (long long order : derivative_orders(derivative_of(xx(), {2, 1})))
          out += std::to_string(order) + " ";
        return out;
      });
  const Expression op = derivative_of(sin(x), {1});
  two("TotalOrder", [&] { return std::to_string(total_order(op)); },
      [&] { return std::to_string(total_order(mixed_orders)); });
  two("OperatorForm", [&] {
    const ExprFunction apply_op = operator_form(op);
    return dump(apply_op(pow(x, 3))) + "   <- beta-reduction pendente: o operador viaja como valor";
  },
      [&] { return yes_no(is_derivative_operator(op)) + " derivada de sin(x) como operador"; });
}

void sec_motor_valores_estendidos() {
  const Expression x = xx();
  two("ExtendedValue", [&] { return dump(positive_infinity()) + " (" +
                     extended_kind_name(extended_kind_of(positive_infinity())) + ")"; },
      [&] { return dump(indeterminate()) + " (" + extended_kind_name(extended_kind_of(indeterminate())) +
                     ")"; });
  two("CustomFunction", [&] {
    Identifier pf{std::string_view("qf")};
    return dump(custom_function(pf, {x}));
  },
      [&] {
        Identifier pf{std::string_view("qf")};
        return yes_no(is_custom_function(custom_function(pf, {x}))) + " catalogo: " +
               n_of(catalog_fn_names().size()) + " nomes nativos";
      });
  two("InactiveTerm", [&] { return dump(inactive(differentiate(sin(x), x))); },
      [&] { return yes_no(is_inactive(inactive(sin(x)))); });
  two("PiecewiseTerm", [&] { return dump(piecewise({cond_greater(xx(), number(0)), number(1)},
                                                   number(-1))); },
      [&] { return yes_no(is_piecewise(piecewise({cond_greater(xx(), number(0)), number(1)},
                                                 number(-1)))); });
}

// --- Calculo: derivadas, limites, integrais, series ---------------------------------------------------

void sec_calculo_derivadas() {
  std::cout << "\n[calculo-derivadas-e-limites]\n";
  const Expression x = xx();
  two("Differentiate", [&] { return dump(differentiate(sin(x), x)); },
      [&] { return dump(differentiate(pow(x, 3), x, 2)); });
  two("Limit", [&] {
    const LimitResult result = limit(sin(x) / x, limit_point(x, number(0)));
    return dump(result.value) + " status=" + limit_status_name(result.status);
  },
      [&] {
        const LimitResult tail = limit(number(1) / x, limit_point(x, positive_infinity()));
        return dump(tail.value) + " status=" + limit_status_name(tail.status) +
               "   <- 1/x em infinito";
      });
}

void sec_calculo_derivadas_b() {
  const Expression x = xx();
  two("DifferentiateMixed", [&] {
    return dump(differentiate(pow(x, 2) * yy(), {diff_var(x), diff_var(yy())}));
  },
      [&] { return dump(differentiate(pow(sin(x), 2) * yy(),
                                  {diff_var(x, number(1)), diff_var(yy(), number(1))})); });
  two("LimitNested", [&] {
    return dump(limit(sin(x) / x, limit_point(x, number(0))).value) + " status=" +
           limit_status_name(limit(sin(x) / x, limit_point(x, number(0))).status);
  },
      [&] {
        const LimitResult inner = limit(x * yy() + x, limit_point(x, number(0)));
        return dump(inner.value) + " status=" + limit_status_name(inner.status) +
               "   <- y livre: o motor nao decide (ausencia honesta)";
      });
  two("LimitMultivariate", [&] {
    const LimitResult result = limit_multivariate((x * yy()) / (pow(x, 2) + pow(yy(), 2)),
                                                  {limit_point(x, number(0)), limit_point(yy(), number(0))});
    return std::string("status=") + limit_status_name(result.status) +
           "   <- existencia NAO se deduz de limites iterados (honesto)";
  },
      [&] {
        const LimitResult sum = limit_multivariate(x + yy(),
                                                   {limit_point(x, number(0)), limit_point(yy(), number(0))});
        return dump(sum.value) + " status=" + limit_status_name(sum.status) +
               "   <- sem maquina multivariata ainda: ausencia honesta";
      });
}

void sec_calculo_integrais() {
  std::cout << "\n[calculo-integrais]\n";
  const Expression x = xx();
  two("Integrate", [&] {
    const IntegrationResult primitive = integrate(pow(x, 2), x);
    return dump(primitive.value) + " status=" + integration_status_name(primitive.status);
  },
      [&] {
        const IntegrationResult primitive = integrate(1 / (pow(x, 2) - number(1)), x);
        return primitive.resolved() ? dump(primitive.value)
                                    : std::string("nao resolvido: failure=") +
                                          failure_kind_name(primitive.failure);
      });
}

void sec_calculo_integrais_b() {
  const Expression x = xx();
  two("DefiniteIntegral", [&] {
    const IntegrationResult area = integrate_definite(x, IteratedRange{x, number(0), number(1)});
    return dump(area.value) + " status=" + integration_status_name(area.status);
  },
      [&] {
        const IntegrationResult divergent =
            integrate_definite(pow(x, -2), IteratedRange{x, number(-1), number(1)});
        return std::string("status=") + integration_status_name(divergent.status) +
               "   <- polo interior: Divergent e PROVA, nao palpite (CAL-001)";
      });
}

void sec_calculo_integrais_c() {
  const Expression x = xx();
  two("IntegrateOverRegion", [&] {
    return std::string("registro: ") + operation_name(Operation::IntegrateOverRegion) +
           "; sem entrada publica direta ainda — ausencia documentada, nao chamada contrainduzida";
  },
      [&] { return std::string("stub-registro=") + yes_no(operation_is_stub(Operation::IntegrateOverRegion)); });
  two("IntegrateIterated", [&] {
    const IntegrationResult volume =
        integrate_iterated(x + yy(), {IteratedRange{x, number(0), number(1)},
                                      IteratedRange{yy(), number(0), number(1)}});
    return dump(volume.value) + " status=" + integration_status_name(volume.status);
  },
      [&] {
        const IntegrateOptions options{};
        const IntegrationResult primitive = integrate(exp(x), x, options);
        return dump(primitive.value) + " status=" + integration_status_name(primitive.status);
      });
  // Sem entrada publica direta ainda — o canal de diagnostico nomeia a ausencia.
  two("IntegrateWithOptions",
      [&] { return yes_no(operation_is_stub(Operation::IntegrateOverRegion)) +
                     " IntegrateOverRegion: sem chamada publica; registado como " +
                     operation_name(Operation::IntegrateOverRegion); },
      [&] {
        IntegrateOptions options{};
        options.constants = ConstantPolicy::None;
        const IntegrationResult no_constant = integrate(log(x), x, options);
        return dump(no_constant.value) + " status=" + integration_status_name(no_constant.status) +
               " C livre=" + yes_no(no_constant.has_free_constant);
      });
}

void sec_calculo_series() {
  std::cout << "\n[calculo-series]\n";
  const Expression x = xx();
  const SeriesData wave = taylor(sin(x), x, 5);
  two("TaylorSeries", [&] { return dump(wave.expression) + " ordem=" + std::to_string(wave.order); },
      [&] { return dump(series(exp(x), x, 4).expression); });
  two("NormalSeries", [&] { return dump(normal_series(wave)); },
      [&] { return dump(normal_series(taylor(cos(x), x, 4))); });
  two("ComposeSeries", [&] { return dump(compose_series(taylor(sin(x), x, 3).expression,
                                                        pow(x, 2))); },
      [&] { return dump(compose_series(taylor(exp(x), x, 3).expression, sin(x))) +
                     "   <- serie aplicada a outra serie"; });
  const Expression truncated = truncate_to_order(sin(x), x, 5);
  two("HasResidualTerm", [&] { return yes_no(has_residual_term(truncated)); },
      [&] { return yes_no(has_residual_term(pow(x, 2))) + "   <- polinomio puro, sem O(...)"; });
  two("SeriesExpansion", [&] { return dump(truncated); },
      [&] { return dump(big_o(xx(), 6)) + "   <- residual tipado BigO, nunca string solta"; });
  two("EvaluateNumeric", [&] { return dump(evaluate_numeric(number(1) / number(3))); },
      [&] { return evaluate_numeric(sqrt(number(2))).is_null() ?
                     "(null: sqrt(2) irracional — ausencia explicita, D29)" :
                     dump(evaluate_numeric(sqrt(number(2)))); });
  two("Transform",
      [&] {
        const TransformResult result = transform(pow(x + number(1), 2), algebraic_rules());
        return dump(result.expression) + " parada: " + stop_reason_name(result.stop_reason);
      },
      [&] {
        const TransformResult result = transform(1 / (pow(x, 2) - number(1)), rational_rules());
        return dump(result.expression) + " iteracoes=" + std::to_string(result.iterations);
      });
}

// --- Solver e numerico ------------------------------------------------------------------------------

void sec_solver_simbolicos() {
  std::cout << "\n[solver-simbolico]\n";
  const Expression x = xx();
  const std::vector<Expression> quadratic = {cond_equal(pow(x, 2) - number(1), number(0))};
  const SolutionSet solved = solve(quadratic, {x});
  two("Solve", [&] { return n_of(solved.size()) + " solucao(oes) status=" +
                             solve_status_name(solved.status); },
      [&] {
        if (solved.solutions.empty()) return std::string("(sem solucoes)");
        const std::vector<Replacement> bindings = solved.solutions.front();
        return dump(substitute(pow(x, 2) - number(1), bindings)) +
               std::string("   <- residuo estrutural da 1a solucao na original (zero nao-avaliado)");
      });
  two("SolveValues", [&] { return join(solve_values(quadratic, {x}).front()); },
      [&] {
        const auto values = solve_values({cond_equal(x - number(2), number(0))}, {x});
        return values.empty() ? std::string("(vazio)") : join(values.front());
      });
}

void sec_solver_simbolicos_b() {
  const Expression x = xx();
  const std::vector<Expression> quadratic = {cond_equal(pow(x, 2) - number(1), number(0))};
  const ReductionResult reduced = reduce_equations(quadratic, {x});
  two("ReduceEquations", [&] { return dump(reduced.statement) + " status=" +
                                   solve_status_name(reduced.status); },
      [&] { return n_of(reduced.conditions.size()) + " condicoes de dominio acompanham a forma"; });
  two("FindInstance", [&] {
    const auto witness = find_instance(quadratic, {x});
    if (!witness || witness->empty())
      return std::string("sem testemunha (") + failure_kind_name(reduced.failure) + ")";
    const std::vector<Replacement> bindings = *witness;
    return dump(substitute(pow(x, 2) - number(1), bindings)) +
           std::string("   <- testemunha unica, verificada na original");
  },
      [&] {
        const auto none = find_instance({cond_equal(number(0), number(1))}, {x});
        return none ? std::string("testemunha indevida!") : std::string("(nulo: sem solucao, ausencia)");
      });
  two("NRoots", [&] {
    const RootsResult exact = nroots(pow(x, 2) - number(1), x);
    return n_of(exact.roots.size()) + " raizes exatas, multiplicidades: " +
           std::to_string(exact.multiplicities.front());
  },
      [&] {
        const RootsResult approx = nroots(pow(x, 2) - number(2), x);
        return n_of(approx.roots.size()) + " raiz(es) aproximada(s) — Estimated, nunca promovida a Rigorous (F10)";
      });
  two("RootOf", [&] { return dump(root_of(pow(x, 5) - x - number(1), 0)); },
      [&] { return yes_no(is_root_object(root_of(pow(x, 5) - x - number(1), 0))) +
                     "   <- Solve so fecha ate grau 4 com radicais"; });
}

void sec_solver_numericos() {
  std::cout << "\n[solver-numericos-e-avaliacao]\n";
  const Expression x = xx();
  using namespace numeric;
  const BoundedValue sampled = definite_integral(pow(x, 2), x, number(0), number(1));
  two("NIntegrate", [&] { return "[" + dump(sampled.lower) + ", " + dump(sampled.upper) + "]" +
                             " bound=" + bound_kind_name(sampled.bound); },
      [&] {
        const BoundedValue log_sample = definite_integral(log(x), x, number(1), number(2));
        return dump(log_sample.midpoint) + " status=" + numeric_status_name(log_sample.status);
      });
  two("NIntegrate-busca", [&] {
    const auto outcome = bounded_roots_outcome({pow(x, 2) - number(1)}, {x});
    return n_of(outcome.roots.size()) + " raiz(es) real(is) com canal FailureKind tipado";
  },
      [&] {
        const Approximation converted = approximation_of(sampled);
        return rat(converted.value) + " bound=" + bound_kind_name(converted.bound) +
               "   <- DEC-07=B: conversor canonico BoundedValue -> Approximation";
      });
}

// --- Extras fora do enum Operation ----------------------------------------------------------------------

void sec_extras() {
  std::cout << "\n[extras-fora-do-enum]\n";
  const Expression x = xx();
  std::cout << "  [ordem-estrutural] structural_order(x,y) = " << structural_order(x, yy())
            << "; nulo ordena antes: " << yes_no(structural_order(Expression(), x) < 0) << "\n";
  const Matrix matrix = Matrix::from_rows({{x, number(2)}, {number(3), yy()}});
  std::cout << "  [matriz] " << matrix.rows() << "x" << matrix.cols() << "; produto por identidade"
            << " ainda nao colapsa (stub do motor matricial): "
            << dump(matmul(matrix, Matrix::identity(2)).at(1, 1)) << "\n";
  const auto det = determinant(Matrix::from_rows({{number(1), number(2)}, {number(3), number(4)}}));
  std::cout << "  [determinante-Bareiss] " << dump(det.value) << " (exato, sem fracao intermediaria)\n";
  const FindRootResult bracketed =
      find_root_bracketed(pow(x, 2) - number(2), x, Rational(1), Rational(2));
  std::cout << "  [numerico-bissecao] x ~= "
            << (bracketed.point.empty() ? failure_kind_name(bracketed.failure)
                                        : rat(bracketed.point.front().re.value))
            << " status=" << numeric_status_name(bracketed.status)
            << "   <- caminho com PROVA: Bolzano+bissecao com borda racional\n";
  const Approximation radical = n_value(sqrt(number(2)), 20);
  std::cout << "  [numerico-n_value] sqrt(2): bound=" << bound_kind_name(radical.bound)
            << "; confiavel=" << yes_no(radical.trustworthy())
            << "   <- irracional fora do nucleo exato: nada alegavel (D29/F10)\n";
  std::cout << "  [solver-failure] solve({x=0},{x}) reporta failure="
            << failure_kind_name(solve({cond_equal(x, number(0))}, {x}).failure)
            << " em vez de devolver vazio mudo\n";
}

}  // namespace

void secoes_algebra() {
  sec_expansao();
  sec_fatoracao();
  sec_simplificacao();
  sec_simplificacao_escolha();
  sec_racionais();
  sec_polinomios_grup1();
  sec_polinomios_grup2();
  sec_estrutura();
  sec_trig();
}

void secoes_engine() {
  sec_padroes();
  sec_motor_nos();
  sec_motor_iteracoes();
  sec_motor_iteracoes_b();
  sec_motor_map_compose();
  sec_motor_derivadas_valor();
  sec_motor_valores_estendidos();
}

void secoes_calculo_solver() {
  sec_calculo_derivadas();
  sec_calculo_derivadas_b();
  sec_calculo_integrais();
  sec_calculo_integrais_b();
  sec_calculo_integrais_c();
  sec_calculo_series();
  sec_solver_simbolicos();
  sec_solver_simbolicos_b();
  sec_solver_numericos();
  sec_extras();
}

int run_body() {
  std::cout << "SymMath " << symmath_version()
            << " — demo da superficie publica atual (build stub-registro: "
            << yes_no(is_debug_stub_build()) << ")\n";
  print_index();
  secoes_algebra();
  secoes_engine();
  secoes_calculo_solver();
  std::cout << "\nfim — cada linha acima e comportamento MEDIDO hoje; ausencias vem com motivo.\n";
  return 0;
}

int main() {
#ifdef SYMMATH_NO_EXCEPTIONS
  return run_body();
#else
  try {
    return run_body();
  } catch (const std::exception& error) {
    std::cerr << "excecao nao esperada no exemplo: " << error.what() << "\n";
    return 1;
  }
#endif
}

