// Oscilador quártico (secao 2.10 do livro) traduzida para a superficie do SymMath.
//
// A sessao original em Mathematica faz sete coisas: monta a base de Hermite, escreve os elementos
// da matriz de Hill h_{m,n}, corta a base em p estados, diagonaliza, estuda a convergencia com p,
// adiciona o termo PT i*alpha*x e resolve a equacao dependente do tempo. Este arquivo percorre as
// mesmas etapas NA API deste projeto e marca, em cada uma, se ela EXISTE ou se devolve a entrada.
//
// Regra do arquivo: nenhum numero matematico e impresso como se fosse calculado. O que o nucleo
// faz aqui e CONSTRUIR arvores exatas e contar nos; integral e autovalor pertencem a outra camada
// (solver/numeric.hpp) e se declaram nao-convergida.
//
//   cmake --build build --target quartic_oscillator && ./build/quartic_oscillator.exe
#include <symmath/symmath.hpp>
#include <symmath/localize/names.hpp>  // enum -> const char* (modulo symmath_localize)

#include <algorithm>
#include <cmath>
// stdout puro (sem iostream): mantém o exemplo leve no caminho de link estático do ESP32 —
// medição em docs/size_ledger.md. Doubles por %g = mesmo formato default de std::cout;
// saída byte-idêntica à versão std::cout.
#include <cstdio>
#include <string>
#include <vector>

using namespace symmath;

namespace {

void say(const std::string& line) { std::fwrite(line.data(), 1, line.size(), stdout); }

// Regra do dono (tests/CONVENTIONS.md §Forma simplificada): resultados calculados impressos saem
// na forma mais simplificada publicamente; dumps estruturais propositorios seguem crus com rotulo.
std::string simp(const Expression& e) { return format(simplify(e)); }

const Identifier z{"z"};
const Identifier alpha{"alpha"};

Expression symbol_z() { return symbol(z); }

// n! como ARVORE exata (Integer dentro de Rational): o nucleo tem inteiros arbitrarios (D7), entao
// o fatorial cabe sem ponto flutuante. Productoria real vive em src; aqui so se mostra o tipo.
Expression factorial_expression(long long n);

// phi_n(z) = c_n exp(-z^2/2) H_n(z), com c_n = (pi^(1/2) 2^n n!)^(-1/2).
// Exp esta no catalogo elementar; HermiteH NAO esta, logo entra como funcao de usuario — a mesma
// situacao do ChebyshevU da outra receita: identidade vem de Identifier, nunca de texto.
Expression hermite(long long n) {
  return custom_function(Identifier{"HermiteH"}, {number(n), symbol_z()});
}

Expression harmonic_eigenfunction(long long n) {
  // c_n escrito como potencia fracionaria exata: nenhuma aproximacao flutuante no nucleu.
  const Expression normalization =
      pow(mul({constant("pi"), pow(number(2), n), factorial_expression(n)}), rational(-1, 2));
  const Expression gaussian = exp(mul({rational(-1, 2), pow(symbol_z(), 2)}));
  return mul({normalization, gaussian, hermite(n)});
}

// n! como ARVORE exata (Integer dentro de Rational): o nucleo tem inteiros arbitrarios (D7), entao
// o fatorial cabe sem ponto flutuante. Productoria real vive em src; aqui so se mostra o tipo.
Expression factorial_expression(long long n) {
  Expression accumulator = number(1);
  for (long long factor = 2; factor <= n; ++factor) accumulator = accumulator * number(factor);
  return accumulator;
}

void step_basis() {
  say("== etapa 1: base de autofuncoes do oscilador harmônico\n");
  for (long long n = 0; n <= 3; ++n) {
    const Expression phi = harmonic_eigenfunction(n);
    say("  phi[" + std::to_string(n) + "]: " + std::to_string(count_nodes(phi)) +
        " nos; H_n eh funcao de usuario: " + (is_custom_function(hermite(n)) ? "sim" : "nao") + "\n");
  }
  // A relacao fundamental (-d^2/dx^2 + x^2) phi_n = (2n+1) phi_n precisa de derivada: existe como
  // operador tipado, mas a avaliacao é futura. Mostramos a forma, nao o resultado.
  const Expression phi_1 = harmonic_eigenfunction(1);
  const Expression laplacian_term = value_of(derivative_of(phi_1, {2}));
  say("  Derivative[2][phi_1] construida (AST cru do operador tipado, nao avaliado): " + format(laplacian_term) + "\n");
  say(std::string("    operacao declarada como esqueleto: ") +
      (operation_is_stub(Operation::Differentiate) ? "sim" : "nao") + "\n\n");
}

void step_matrix_elements() {
  say("== etapa 2: elementos da matriz h_{m,n}\n");
  // h_{m,n} = integral de phi_m (-phi_n'' + z^4 phi_n) dz. Integral sobre R eh caminho numerico:
  // fica FORA do nucleu exato e devolve intervalo com cota de erro.
  const Expression phi_m = harmonic_eigenfunction(2);
  const Expression phi_n = harmonic_eigenfunction(1);
  const numeric::BoundedValue element =
      numeric::definite_integral(mul({phi_m, add({pow(symbol_z(), 4), phi_n})}), symbol_z(),
                                 negative_infinity(), positive_infinity());
  say(std::string("  h[2,1] pedido a definite_integral: convergida=") +
      (element.converged ? "sim" : "nao") +
      ", cotas ausentes=" + (element.lower.is_null() ? "sim" : "nao") + "\n");

  // A rota por operadores evita a integral: h = (2n+1) delta_{mn} + <m|z^4 - z^2|n>.
  // delta_{mn} vira Piecewise condicional, e a linha da matriz vira List ordenada.
  const Expression m_index = number(2), n_index = number(1);
  const Expression delta = piecewise({{cond_equal(m_index, n_index), number(1)}}, number(0));
  say("  delta_{2,1} via piecewise (AST condicional cru, nao avaliado): " + format(delta) + "\n");
  std::vector<Expression> row;
  for (long long column = 0; column < 4; ++column)
    row.push_back(piecewise({{cond_equal(m_index, number(column)),
                              (number(2 * column + 1) * delta)}}));
  say("  linha da matriz como List (AST cruo, estrutura da demonstracao): " + format(list(row)) + "\n");
  say(std::string("    is_list=") + (is_list(list(row)) ? "true" : "false") +
      "; tamanho declarado pela arvore=" + std::to_string(length(list(row))) + "\n\n");
}

void step_truncation_and_growth() {
  say("== etapa 3: corte da base e crescimento exato das arvores\n");
  // O que DÁ para medir hoje: o custo simbólico do corte. A diagonalizacao não existe na API.
  ResourceLimits limits = default_limits();
  for (long long basis : {2L, 4L, 8L, 16L}) {
    Expression matrix = list({});
    for (long long row = 0; row < basis; ++row) {
      std::vector<Expression> entries;
      for (long long column = 0; column < basis; ++column)
        entries.push_back(mul({number(row == column ? 2 * row + 1 : 0), number(1)}));
      matrix = matrix + list(entries);
    }
    const std::size_t nodes = count_nodes(matrix);
    say("  p=" + std::to_string(basis) + ": matriz " + std::to_string(basis) + "x" +
        std::to_string(basis) + " tem " + std::to_string(nodes) +
        " nos, memoria ~" + std::to_string(estimate_footprint(matrix)) +
        " B, teto max_nodes=" + std::to_string(limits.max_nodes) +
        (limits.exceeds(nodes) ? "  [ESTOURA O TETO]" : "") + "\n");
  }
  say("  observação: o livro usa matriz auxiliar p+4 antes de X^4 para nao truncar contribuições\n"
      "  dos estados perto do limite superior; isso é decisão de base, nao de arvore.\n\n");
}

void step_operator_algebra() {
  say("== etapa 4: algebra dos operadores de criacao/aniquilacao\n");
  // x = (a + a†)/sqrt(2) e <m|x|n> = (1/sqrt2)( sqrt(n+1) delta_{m,n+1} + sqrt(n) delta_{m,n-1} ).
  // Cada entrada vira Expression exata; nada aqui depende de float.
  const Expression one_over_sqrt_two = pow(number(2), rational(-1, 2));
  for (long long n = 1; n <= 4; ++n) {
    const Expression entry = mul({one_over_sqrt_two, sqrt(number(n + 1))});
    say("  <" + std::to_string(n - 1) + "|x|" + std::to_string(n) + "> = " + simp(entry) + "\n");
  }
  // Potencias de X (X^2, X^4) sao composição iterada: nest_list expressa exatamente isso, e o
  // contrato publicado pede n+1 itens. Aqui mostramos a limitacao atual, sem fingir a lista.
  ExprFunction square = [](const Expression& value) { return pow(value, number(2)); };
  const std::vector<Expression> powers = nest_list(number(2), 2, square);
  say("  nest_list(x^2, 2, quadrado) devolve " + std::to_string(powers.size()) +
      " item(ns)   [contrato pede n+1 = 3]\n\n");
}

void step_pt_term() {
  say("== etapa 5: potencial PT-simétrico V(x) = x^4 + i*alpha*x\n");
  const Expression imaginary_alpha = complex_number(number(0), symbol(alpha));
  const Expression potential = add({pow(symbol_z(), 4), imaginary_alpha * symbol_z()});
  say("  potencial: " + simp(potential) + "\n");
  say(std::string("    eh complexo? ") + (is_complex_number(imaginary_alpha) ? "sim" : "nao") +
      "; parte real=" + format(complex_real_part(imaginary_alpha).value()) +
      ", imaginaria=" + format(complex_imaginary_part(imaginary_alpha).value()) + "\n");
  // Complexos NÃO têm ordem total: comparar autovalores aqui seria mentira silenciosa.
  const OrderResult order = compare_values(imaginary_alpha, symbol_z());
  say(std::string("  compare_values(i*alpha, z) -> ") + order_result_name(order) +
      "   (sem ordem total em complexos)\n");
  // Simetria PT pediria operator conjugacao parcial; a API ainda nao expoe, e isso aparece como
  // ausencia, nao como valor plausivel.
  say("  Hamiltoniano nao hermitiano => norma de psi nao precisa ser conservada;\n"
      "  essa afirmação é física, não verificável aqui.\n\n");
}

void step_time_dependent() {
  say("== etapa 6: evolucao temporal (NDSolve analogo)\n");
  // i dpsi/dt = -d^2psi/dx^2 + (x^4 + beta x) psi NAO tem equivalente nesta API: nao ha solver de
  // EDP. O mais proximo é declarar a equacao como objeto simbolico e mostrar que nada a resolve.
  const Expression psi = custom_function(Identifier{"psi"}, {symbol("x"), symbol("t")});
  const Expression equation =
      cond_equal(mul({complex_number(number(0), number(1)),
                      custom_function(Identifier{"D"}, {psi, symbol("t"), number(1)})}),
                 add({mul({number(-1),
                           custom_function(Identifier{"D"}, {psi, symbol("x"), number(2)})}),
                      mul({add({pow(symbol_z(), 4), symbol(alpha)}), psi})}));
  say("  equacao como arvore: " + format(equation) + "  (" + std::to_string(count_nodes(equation)) +
      " nos)\n");
  say(std::string("  condicao inicial psi(x,0)=exp(-8x^2): ") +
      simp(exp(mul({number(-8), pow(symbol("x"), 2)}))) + "\n");
  say("    solucao de EDP: FORA DO ESCOPO — nenhum solver de PDE existe.\n\n");
}

void step_reference_values() {
  say("== etapa 7: valores de referencia (NAO calculados aqui)\n");
  // O livro cita epsilon_0 ~= 1.06036209. Escrever isso como literal C++ seria presented-lo como
  // resultado do projeto; aqui entra como dado externo, rotulado.
  char ref_buf[32];
  std::snprintf(ref_buf, sizeof(ref_buf), "%.8f", 1.06036209);
  say(std::string("  epsilon_0 (literal do livro, externo a este programa): ~") +
      ref_buf + "\n");
  say("  solve sobre a equacao espectral devolve:\n");
  const SolutionSet spectral = solve({cond_equal(pow(symbol_z(), 4), number(1))}, {symbol_z()},
                                     assumptions({positive(symbol_z())}));
  say(std::string("    status=") + solve_status_name(spectral.status) +
      ", failure=" + failure_kind_name(spectral.failure) +
      ", proven_empty=" + (spectral.proven_empty() ? "sim" : "nao") + "\n");
  say("  Convergencia log10(delta) ~ -c*p exige referencia com mais algarismos que a\n"
      "  medida: com 9 digitos o erro visivel satura em ~1e-9, bem acima da curva citada.\n");
}

// Etapa extra (proposta pela revisão da seção): a matriz sai em FORMA FECHADA, pentadiagonal.
// Isso elimina o produto de matrizes e o truque da base p+4, porque X^4 tem banda 4:
//
//   <n|x^2|n>   = (2n+1)/2                     <n|x^2|n+2> = sqrt((n+1)(n+2))/2
//   <n|x^4|n>   = (6n^2+6n+3)/4                <n|x^4|n+2> = (2n+3) sqrt((n+1)(n+2))/2
//   <n|x^4|n+4> = sqrt((n+1)(n+2)(n+3)(n+4))/4
//
// Cada entrada abaixo é construída com RACIONAL/Integer e sqrt exato — sem ponto flutuante no
// núcleo. A conferência numérica é feita DEPOIS, por um produto de matrizes independente escrito
// neste arquivo em double: é a única forma honesta de verificar aqui, porque o SymMath não tem nem
// avaliação numérica (n_evaluate devolve a entrada) nem autovalor.
// Extrações do corpo de step_closed_form (portão de comprimento): impressão das bandas exatas
// em racionais por estado, e a verificação independente em double.
void print_pentadiagonal_bands(int n) {
  const Expression diagonal_x4 = rational(6 * n * n + 6 * n + 3, 4);
  const Expression diagonal_x2 = rational(2 * n + 1, 2);
  const Expression band2 = mul({rational(2 * n + 3, 2), sqrt(mul({number(n + 1), number(n + 2)}))});
  const Expression band4 =
      pow(mul({number(n + 1), number(n + 2), number(n + 3), number(n + 4)}), rational(1, 2)) /
      number(4);
  say("  n=" + std::to_string(n) + ": <x^4|n>=" + simp(diagonal_x4) +
      "  <x^2|n>=" + simp(diagonal_x2) +
      "  <x^4|n+2>=" + simp(band2) +
      "  <x^4|n+4>=" + simp(band4) + "\n");
  // O elemento H[n,n+2] simplifica de forma não obvia: (2n+3)s/2 - s/2 = (n+1)*s.
  say("      H[" + std::to_string(n) + "," + std::to_string(n + 2) +
      "] = (n+1) sqrt((n+1)(n+2)) = " +
      simp(mul({number(n + 1), sqrt(mul({number(n + 1), number(n + 2)}))})) + "\n");
}

// Verificação independente em double: mesma matriz do roteiro (X de dimensão width, X^2, X^4).
double closed_form_matrix_error(int width, int states) {
  std::vector<std::vector<double>> x(width, std::vector<double>(width, 0.0));
  for (int index = 0; index < width - 1; ++index) {
    x[index][index + 1] = std::sqrt((index + 1) / 2.0);
    x[index + 1][index] = x[index][index + 1];
  }
  const auto product = [](const std::vector<std::vector<double>>& left,
                          const std::vector<std::vector<double>>& right) {
    std::vector<std::vector<double>> result(left.size(), std::vector<double>(right.size(), 0.0));
    for (std::size_t i = 0; i < left.size(); ++i)
      for (std::size_t k = 0; k < right.size(); ++k) {
        const double factor = left[i][k];
        if (factor == 0.0) continue;
        for (std::size_t j = 0; j < right[0].size(); ++j) result[i][j] += factor * right[k][j];
      }
    return result;
  };
  const auto squared = product(x, x);
  const auto fourth = product(squared, squared);
  double worst_error = 0.0;
  for (int n = 0; n < states; ++n) {
    const double s = std::sqrt(static_cast<double>((n + 1) * (n + 2)));
    const double expected_diag = (6.0 * n * n + 6.0 * n + 3.0) / 4.0 - (2.0 * n + 1.0) / 2.0;
    const double expected_band2 = static_cast<double>(n + 1) * s;
    const double expected_band4 =
        std::sqrt(static_cast<double>((n + 1) * (n + 2) * (n + 3) * (n + 4))) / 4.0;
    worst_error = std::max(worst_error, std::abs(fourth[n][n] - squared[n][n] - expected_diag));
    worst_error = std::max(worst_error, std::abs(fourth[n][n + 2] - squared[n][n + 2] - expected_band2));
    worst_error = std::max(worst_error, std::abs(fourth[n][n + 4] - expected_band4));
  }
  return worst_error;
}

void step_closed_form() {
  say("== etapa extra: matriz pentadiagonal em forma fechada\n");
  const int p = 12;
  for (int n : {0, 1, 5}) print_pentadiagonal_bands(n);

  char erro_txt[40];
  std::snprintf(erro_txt, sizeof(erro_txt), "%g", closed_form_matrix_error(p + 8, p));
  say(std::string("  conferencia contra produto de matrizes (independente, em double): erro maximo = ") +
      erro_txt + "\n");
  say("  paridade: as bandas sao +-2 e +-4, entao so os estados pares se acoplam — vale\n"
      "  para V=x^4, mas o termo PT i*alpha*x eh IMPAR e quebra essa reducao.\n\n");
}

}  // namespace

int main() {
  say(std::string("SymMath ") + symmath_version() +
      " — oscilador quártico (secao 2.10) na API atual\n");
  say(std::string("build de stub: ") + (is_debug_stub_build() ? "sim" : "nao") + "\n\n");

  step_basis();
  step_matrix_elements();
  step_truncation_and_growth();
  step_operator_algebra();
  step_pt_term();
  step_time_dependent();
  step_reference_values();
  step_closed_form();

  say("\nResumo: base, integrais tipadas, piecewise, complexos e contagem de nos existem;\n"
      "diagonalizacao, autovalor e EDP NAO existem — e aparecem como ausencia explícita.\n");
  std::fflush(stdout);
  return 0;
}
