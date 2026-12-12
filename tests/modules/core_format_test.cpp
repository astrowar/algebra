// Módulo core-format: impressão canônica, format_into sem alocação e nomes de diagnóstico.
// Texto existe AQUI e em src/internal/text.cpp — a semântica nunca compara strings (D4).
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_formas_canonicas() {
  check_dump(add({X(), N(1)}), "add(x,1)", "soma impressa com cabeçalho tipado");
  check_dump(mul({X(), Y()}), "mul(x,y)", "produto impresso por identidade");
  check_dump(pow(X(), 3), "pow(x,3)", "potencia impressa com expoente");
  check_dump(rational(-1, 2), "-1/2", "fração negativa normalizada na impressão");
  check_dump(complex_number(number(3), number(-4)), "3-4i", "complexo legível com sinal menos");
}

void test_format_into_sem_alocacao() {
  const Expression expression = add({X(), mul({number(2), Y()})});
  const std::string reference = format(expression);
  // Buffer de pilha deliberado: o alvo embarcado chama exatamente esta forma.
  char buffer[64];                                            // NOLINT(cppcoreguidelines-pro-bounds-*)
  const std::size_t required = format_into(expression, buffer, sizeof(buffer));
  check(required == reference.size(), "tamanho devolvido bate com o formatador padrão");
  check(std::string(buffer) == reference && buffer[required] == '\0',
        "conteúdo idêntico ao dump canônico e terminado em NUL");
  check(format_into(expression, nullptr, 0) == required, "capacidade zero serve para sondar");
  char tight[4];                                              // NOLINT(cppcoreguidelines-pro-bounds-*)
  const std::size_t demanded = format_into(expression, tight, sizeof(tight));
  check(demanded > sizeof(tight), "capacity menor não produz output parcial silencioso");
}

void test_join_e_hipoteses() {
  check(join({X(), Y()}, ", ") == "x, y", "join separa dumps por delimitador declarado");
  check(!format(assumptions({positive(X())})).empty(), "impressão de hipóteses existe");
  check(format(approximate(Numeric{0.5})) == "~0.500000", "aproximado é marcado com '~'");
}

void test_nomes_de_diagnostico() {
  check(std::string(node_type_name(NodeType::Add)) == "add", "node_type_name estável");
  check(std::string(fn_kind_name(FnKind::Sin)) == "sin", "fn_kind_name estável");
  check(std::string(failure_kind_name(FailureKind::NotSupported)) != "", "failure tem diagnóstico");
  check(std::string(index_kind_name(IndexKind::Position)) != "", "index tem diagnóstico");
  check(std::string(order_result_name(OrderResult::Less)) != "", "order tem diagnóstico");
  check(symmath_version() != nullptr && *symmath_version() != '\0', "versão disponível para relatórios");
}

void test_ponteiros_estaveis() {
  // const char* de diagnóstico precisa ser válido além da chamada (static storage).
  const char* first = node_type_name(NodeType::Pow);
  const char* second = node_type_name(NodeType::Pow);
  check(first != nullptr && std::string(first) == std::string(second),
        "nomes são reconsultáveis sem realocação visível");
  check(fn_kind_of("NaoExiste") == FnKind::None, "nome fora do catálogo mapeia para None");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-format\n";
  scenario("formas-canonicas", test_formas_canonicas);
  scenario("format-into-sem-alocacao", test_format_into_sem_alocacao);
  scenario("join-e-hipoteses", test_join_e_hipoteses);
  scenario("nomes-de-diagnostico", test_nomes_de_diagnostico);
  scenario("ponteiros-estaveis", test_ponteiros_estaveis);
  return report("core-format valida");
}