// Menor programa possível que consome a biblioteca — o número que importa no ESP32.
//
// Por que este arquivo existe e não o symmath_demo: os exemplos de desenvolvimento imprimem com
// std::cout, e iostream custa mais flash do que toda a biblioteca somada (medição: demo 198 KB,
// programinha abaixo ~20 KB em perfil embarcado). Firmware real escreve por UART/RTT, não por stream.
// Este alvo mostra o custo PRÓPRIO da surface: construir árvores, formatar em buffer fixo com
// format_into e escrever caractere a caractere — sem iostream, sem locale, sem exceção.
//
//   cmake --build build-prof --target embedded_min && ./build-prof/embedded_min.exe
#include <symmath/symmath.hpp>

#include <cstdio>

using namespace symmath;

namespace {

// Saída mínima: um ponto único de contato com a plataforma. Numa placa isso vira putchar sobre
// UART/RTT; aqui é fputs para continuar observável em host sem arrastar iostream.
void emit(const char* text) { std::fputs(text, stdout); }

// Sobrecarga para strings montadas: evita concatenar com literais escapados na hora de imprimir.
void emit(const std::string& text) { std::fputs(text.c_str(), stdout); }

void emit_line(const char* label, const Expression& value) {
  // Buffer fixo: nenhuma alocação no caminho de impressão. Capacidade insuficiente devolve o tamanho
  // exigido sem escrever parcial (contrato de format_into), então truncamento nunca passa por sucesso.
  char buffer[128];
  const std::size_t required = format_into(value, buffer, sizeof(buffer));
  if (required + 1 > sizeof(buffer)) {
    emit("[buffer pequeno] ");
    emit(label);
    emit("\n");
    return;
  }
  emit(label);
  emit(": ");
  emit(buffer);
  emit("\n");
}

}  // namespace

int main() {
  const Expression x = symbol("x");
  const Expression polynomial = pow(x + number(1), number(3));
  emit_line("polynomial", polynomial);
  emit_line("rationals", list({number(1), rational(1, 2)}));
  // Hipóteses saem por format(), que devolve string: o caminho é o mesmo do visor, sem Expression.
  // Impressão sem alocação: buffer fixo e o contrato de capacity do format_into.
  char hypotheses[64];
  const std::size_t written = format_into(Assumptions{positive(x)}, hypotheses, sizeof(hypotheses));
  emit("hypotheses: ");
  if (written + 1 <= sizeof(hypotheses)) emit(hypotheses);
  emit("\n");
  // Ordem estrutural: determinismo sem hash nem dump como chave.
  emit(structural_order(x, symbol("y")) < 0 ? "x antes de y\n" : "ordem inesperada\n");

  // Ausência declarada vale mais que lista vazia: motivo estruturado, nunca silêncio.
  const SolutionSet solutions = solve({cond_equal(pow(x, number(2)), number(1))}, {x});
  emit(solutions.proven_empty() ? "conjunto provadamente vazio\n"
                                : "ausencia sem prova (motivo estruturado)\n");

  const Approximation evaluation = n_value(sqrt(number(2)), 20);
  emit(std::string("bound do n_value: ") + bound_kind_name(evaluation.bound) + "\n");

  emit("embedded_min ok\n");
  return 0;
}
