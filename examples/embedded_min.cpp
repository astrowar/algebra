// Menor programa possível que consome a biblioteca — o número que importa no ESP32.
//
// Por que este arquivo existe e não um exemplo de desenvolvimento: os exemplos imprimem com
// std::cout, e iostream custa mais flash do que toda a biblioteca somada (medição: demo legada
// 198 KB, programinha abaixo ~20 KB em perfil embarcado). Firmware real escreve por UART/RTT, não
// por stream. (O antigo symmath_demo foi fundido em symmath_api_tour — ambos são host-only.)
// Este alvo mostra o custo PRÓPRIO da surface: construir árvores, formatar em buffer fixo com
// format_into e escrever caractere a caractere — sem iostream, sem locale, sem exceção.
//
// DECISÃO DE ESCOPO (registrada): solve()/n_value() NÃO são exercitados aqui — eram os únicos
// gatilhos da cadeia solver+canon+numeric (~101 KB medidos no binário vs ~44 KB sem eles).
// DECISÃO NOMINAL DO DONO (2026-12-15, pacote examples/forma-simplificada): a linha abaixo é
// INTENCIONALMENTE mantida na forma crua — este binário existe para MEDIR o consumo mínimo do
// caminho embarcado, e puxar simplify() cá dentro corromperia a própria medição.
// Evidência da decisão (medida, incremental-suposto Debug+exceções, build-dir evidence/exec-examples):
//   wrap aplicado -> embedded_min.stripped 438.286 B -> 664.078 B (+225.792 B),
//   comando: strip -s + stat -c %s, em 2026-12-15 09:21:31; identidade de saída confirmada por diff.
// Quem pensar em wrapped: leia o delta ANTES de decidir (regra do dono: mensurabilidade vence
// uniformidade cosmética; simplify(pow(x+1,3)) aqui é identidade — zero ganho de comunicação).
// O consumidor completo é medido separadamente por tools/embedded_size.sh (symmath_api_tour);
// se CAS-em-MCU virar requisito, criar alvo próprio em vez de inflar este portão.
//
//   cmake --build build-prof --target embedded_min && ./build-prof/embedded_min.exe
#include <symmath/symmath.hpp>

#include <cstdio>

using namespace symmath;

namespace {

// Saída mínima: um ponto único de contato com a plataforma. Numa placa isso vira putchar sobre
// UART/RTT; aqui é fputs para continuar observável em host sem arrastar iostream.
void emit(const char* text) { std::fputs(text, stdout); }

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
  // Forma crua DELIBERADA (decisão nominal registrada acima): simplificar aqui inflaria a medida.
  const Expression polynomial = pow(x + number(1), number(3));
  emit_line("polynomial (forma crua deliberada: este binario mede o consumo minimo do caminho "
            "embarcado; simplificar aqui inflaria a medida)", polynomial);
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

  emit("embedded_min ok\n");
  return 0;
}
