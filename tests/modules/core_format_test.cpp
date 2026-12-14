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

// --- CPL-07 · fix de sonoridade do formatador Complex + AUSÊNCIA do parser de literal ---------
// [CPL-07] Antes só o NUMERADOR da parte imaginária negativa racional era impresso:
// format(complex_number(1/2, −3/4)) devolvia "1/2-3i" — denominador perdido, forma lossy.
// Agora a magnitude sai exata em ℚ via o sink existente (src/core/format.cpp,
// dump_negative_imaginary): inteiros pelo caminho histórico, frações com denominador real.
void cpl07_case_denominador_preservado() {
  check_dump(complex_number(rational(1, 2), rational(-3, 4)), "1/2-3/4i",
             "CPL-07/fix: parte imaginária fracionária NEGATIVA preserva o denominador");
  // PROVA POR ROUND-TRIP em ℚ exato (não só string): as partes reconstruídas batem com os
  // literais de entrada — sem aproximação decimal (ilha Numeric intocada, D29).
  const Expression z = complex_number(rational(1, 2), rational(-3, 4));
  check(complex_real_part(z) == rational(1, 2) && complex_imaginary_part(z) == rational(-3, 4),
        "CPL-07/fix: round-trip de partes ℚ (1/2, −3/4) bate com os literais de entrada");
  // Adversariais dos caminhos vizinhos (INTACTOS pelo fix):
  check_dump(complex_number(number(3), rational(3, 4)), "3+3/4i",
             "CPL-07/adversarial: imaginária positiva fracionária segue exata");
  check_dump(complex_number(number(3), number(-4)), "3-4i",
             "CPL-07/adversarial: imaginária inteira negativa mantém o caminho histórico");
  check_dump(complex_number(number(3), number(0)), "3",
             "CPL-07/adversarial: im=0 colapsa pela via im_literal_zero (intocado)");
  check_dump(complex_number(number(3), X()), "3+xi",
             "CPL-07/adversarial: im NÃO-literal não colapsa nem inventa forma (D28)");
}

// AUSÊNCIA HONESTA do parser de literal complexo (D-complex-9, docs/TODO.md §CPL:230):
// a AST NÃO carrega strings (contrato expression.hpp:7-9); a borda externa é somente
// programática (fábricas complex_number/imaginary_unit + este formatador). NÃO existe leitor
// textual string→AST na biblioteca — o único parser do repo vive FORA do build
// (tools/gr_probe.cpp, dev-tool da amostra G&R). Pins: onde "3+4i" cairia hoje (Símbolo opaco,
// nunca colapsado em Complex — ausência > palpite; dependência formal DES/parser).
void cpl07_case_borda_sem_leitor() {
  const Expression handwritten = symbol("3+4i");
  check(handwritten.type() == NodeType::Symbol &&
            handwritten != complex_number(number(3), number(4)),
        "CPL-07/D-complex-9: symbol(\"3+4i\") permanece Símbolo opaco (não fabrica Complex)");
  check(!equivalent(handwritten, complex_number(number(3), number(4))),
        "CPL-07: equivalent() recusa a ponte símbolo-literal → Complex (ausência honesta)");
  check(symbol("3+4 i").type() == NodeType::Symbol,
        "CPL-07/adversarial: literal malformado \"3+4 i\" permanece opaco");
  const Expression symbolic_z = complex_number(X(), Y());
  check(complex_real_part(symbolic_z) == X() && complex_imaginary_part(symbolic_z) == Y(),
        "CPL-07: x+yi com SÍMBOLOS não colapsa — partes exatas round-trip");
  // O ESCRITOR existe e é exato; o leitor NÃO (assimetria registrada p/ CPL-03/parser futuro).
  check_dump(complex_number(number(3), number(4)), "3+4i",
             "CPL-07: writer-side 3+4i (NÃO há reader-side na library — D-complex-9)");
}

// Controles negativos vivos da fronteira DEC-02=A / D-complex-6 enquanto o lote está na área.
void cpl07_case_controles_i_opaco() {
  check(imaginary_unit().type() == NodeType::Constant && symbol("i") != imaginary_unit(),
        "CPL-07/DEC-02: i tipada ≠ symbol(\"i\") opaco — política de átomos preservada");
  const Expression x = X();
  check(!equivalent(make_mul({make_add({x, imaginary_unit()}),
                              make_add({x, mul({number(-1), imaginary_unit()})})}),
                    make_add({pow(x, number(2)), number(1)})),
        "CPL-07/controle-negativo D-complex-6: (x+i)(x−i)≢x²+1 em equivalent() (registrado)");
  check(complex_number(number(3), number(0)).type() == NodeType::Complex,
        "CPL-07: complex_number(3,0) permanece Nó Complex (colapso = transform, não fábrica)");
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

static int symmath_suite_core_format() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-format\n";
  scenario("formas-canonicas", test_formas_canonicas);
  scenario("format-into-sem-alocacao", test_format_into_sem_alocacao);
  scenario("join-e-hipoteses", test_join_e_hipoteses);
  scenario("nomes-de-diagnostico", test_nomes_de_diagnostico);
  scenario("ponteiros-estaveis", test_ponteiros_estaveis);
  scenario("cpl07-denominador-preservado", cpl07_case_denominador_preservado);
  scenario("cpl07-borda-sem-leitor", cpl07_case_borda_sem_leitor);
  scenario("cpl07-controles-i-opaco", cpl07_case_controles_i_opaco);
  return report("core-format valida");
}

SYM_MATH_REGISTER("core_format", "core", symmath_suite_core_format)
