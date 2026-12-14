// Módulo core-symbols: Identifier sem heap, gerador alfa, símbolos e constantes nomeadas.
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_identifier_limites() {
  const Expression fits = symbol(std::string(Identifier::max_length, 'a'));
  check(fits.symbol_identity().length() == Identifier::max_length, "nome no limite exato é aceito inteiro");
  EXPECT_REJECT(symbol(std::string(Identifier::max_length + 1, 'b')),
                "nome acima do limite é recusado, nunca truncado");
  const Identifier id{Identifier{"x"}};
  check(id.data()[id.length()] == '\0', "data() é sempre terminada em NUL (uso em C seguro)");
  check(identifier_text(id) == "x", "identifier_text expõe o texto sem cópia");
}

void test_origens_e_ordenacao() {
  const Identifier user{Identifier{"f"}};
  const Identifier generated = IdentifierGenerator{user}.generate();
  check(!user.generated() && generated.generated(), "origem User/Generated distinguível no tipo");
  check(user < Identifier{"g"}, "ordenação por texto é determinística");
  check(user == Identifier{"f"} && user != Identifier{"g"}, "igualdade é textual-exata, não por ponteiro");
}

void test_gerador_alfa() {
  const IdentifierGenerator generator{Identifier{"x"}, 0};
  check(generator.generate().text() == "x#0", "primeiro token gerado segue o marcador documentado");
  check(generator.advance().generate().text() == "x#1", "advance é puro: devolve valor novo");
  check(generator.generate() == IdentifierGenerator{Identifier{"x"}}.generate(),
        "dois geradores iguais produzem o mesmo token (sem estado global)");
  EXPECT_REJECT(symbol("x#1"), "usuário não consegue escrever o marcador do gerador");
}

void test_simbolos() {
  check(is_symbol(X()), "symbol() cria nó Symbol");
  check(expr_equal(symbol("x"), symbol("x")), "igualdade estrutural por identidade");
  check(!expr_equal(symbol("xy"), mul({symbol("x"), symbol("y")})),
        "\"xy\" e x*y permanecem distintos — sem ambiguidade de parser");
  check(X().args().empty(), "símbolo atômico não tem operandos");
  check(node_invariants_hold(X()), "símbolo satisfaz invariantes estruturais");
}

void test_constantes_e_catalogo() {
  const Expression pi = constant("pi");
  check(pi.type() == NodeType::Constant, "constante é nó próprio, com identidade");
  check(is_constant_named(pi, "pi") && !is_constant_named(pi, "e"),
        "consulta por nome só casa a identidade correta");
  check(fn_kind_of("sin") == FnKind::Sin, "borda de parsing externo reconhece nomes do catálogo");
  check(fn_kind_name(FnKind::Cos) == "cos", "nome do catálogo é estável para diagnóstico");
  check(!catalog_fn_names().empty(), "catálogo exposto para cobertura de ferramentas");
}

void test_funcao_indefinida() {
  const Identifier f{Identifier{"f"}};
  const Expression custom = custom_function(f, {X()});
  check(is_custom_function(custom) && custom_function_name(custom) == f,
        "identidade viaja no nó, nunca em string solta");
  EXPECT_REJECT(custom_function(Identifier{"sin"}, {X()}), "nome reservado do catálogo é recusado");
  EXPECT_REJECT(custom_function(Identifier{"complex"}, {X()}), "nome de tipo nativo é recusado");
}

// [ABSTRACT] Fase 1 (DEC-A=A1, docs/TODO.md §DEC QV2-7..10): fábrica aditiva da função
// abstrata — assento Fn+fn_identity sem argumentos, delegando no MESMO gate de nomes.
void test_abstract_function_fase1() {
  const Identifier f{"F"};
  const Expression fsym = abstract_function(f);
  check(is_custom_function(fsym) && fsym.args().empty() && custom_function_name(fsym) == f,
        "[ABSTRACT] Fábrica: Fn com identidade e zero args; detecção = is_custom_function");
  EXPECT_REJECT(abstract_function(Identifier{"sin"}),
                "[ABSTRACT] V2: abstract_function('sin') RECUSADA com motivo nomeado");
  EXPECT_REJECT(abstract_function(Identifier{"add"}),
                "[ABSTRACT] V2: nome estrutural reservado também é recusado");
}

// F11: gates simétricos — após renomeação alfa, o token pode continuar como símbolo E
// receber/ser alvo de definição (o pipeline renomear→definir não é beco sem saída).
void test_gr_f11_gates_simetricos_pos_renomeacao() {
  const Identifier renamed_x = IdentifierGenerator{Identifier{"x"}}.generate();   // x#0
  check(symbol(renamed_x).type() == NodeType::Symbol,
        "gr-F11: symbol(token gerado) é aceito (portão de texto não se aplica ao token)");
  const Identifier renamed_f = IdentifierGenerator{Identifier{"f"}}.generate();   // f#0
  const Expression defined = custom_function(renamed_f, {X()});
  check(is_custom_function(defined) && custom_function_name(defined) == renamed_f,
        "gr-F11: custom_function(token gerado) também é aceito — gates simétricos");
  check(defined.node()->fn_identity.origin() == Identifier::Origin::Generated,
        "gr-F11: procedência do token sobrevive à construção");
  // Texto escrito à mão continua barrado nos dois portões (a assimetria era só para tokens gerados).
  EXPECT_REJECT(Identifier{"h#9"}, "texto User com '#' continua recusado na fábrica do Identifier");
  EXPECT_REJECT(custom_function(Identifier{"h#9"}, {X()}), "e também na definição de função");
  // Token gerado sobre nome de catálogo NÃO colide com o nativo: a identidade é "sin#0", não "sin".
  const Identifier cat_like = IdentifierGenerator{Identifier{"sin"}}.generate();
  check(custom_function(cat_like, {X()}) != sin(X()),
        "gr-F11: f[sin#0] permanece distinto de sin(x) — identidade, não texto");
}

}  // namespace

static int symmath_suite_core_symbols() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-symbols\n";
  scenario("identifier_limites", test_identifier_limites);
  scenario("origens_e_ordenacao", test_origens_e_ordenacao);
  scenario("gerador_alfa", test_gerador_alfa);
  scenario("simbolos", test_simbolos);
  scenario("constantes_e_catalogo", test_constantes_e_catalogo);
  scenario("funcao_indefinida", test_funcao_indefinida);
  scenario("abstract_function_fase1", test_abstract_function_fase1);
  scenario("gr_f11_gates_simetricos_pos_renomacao", test_gr_f11_gates_simetricos_pos_renomeacao);
  return report("core-symbols valida");
}

SYM_MATH_REGISTER("core_symbols", "core", symmath_suite_core_symbols)
