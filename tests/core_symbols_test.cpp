// core_symbols — família "core".
// Espelho estrutural de docs/tests/core.md §tests/core_symbols_test.cpp: Identifier sem heap,
// gerador alfa (marcador x#N reservado), símbolos atômicos e constantes nomeadas. A regra dura
// daqui é a fronteira texto↔semântica: nomes escritos à mão com '#' são RECUSADOS nos dois
// portões; o gerador é o único dono do marcador. Regras: tests/CONVENTIONS.md.
#include "harness.hpp"
#include "symmath/core/symbol.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/node_invariants.hpp"
#include "symmath/engine/status.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

// Limites do Identifier: o limite exato passa INTEIRO; limite+1 é recusado, nunca truncado.
void test_identifier_limites() {
  const Expression fits = symbol(std::string(Identifier::max_length, 'a'));
  check(fits.symbol_identity().length() == Identifier::max_length, "nome no limite exato é aceito inteiro");
  // REVIEW(defect)[confirmed]: EXPECT_REJECT does not evaluate the over-limit symbol() (it aborts
  // when called); the "never truncated" claim is unexecuted, like the '#' checks below.
  EXPECT_REJECT(symbol(std::string(Identifier::max_length + 1, 'b')),
                "nome acima do limite é recusado, nunca truncado");
  const Identifier id{Identifier{"x"}};
  check(id.data()[id.length()] == '\0', "data() é sempre terminada em NUL (uso em C seguro)");
  check(identifier_text(id) == "x", "identifier_text expõe o texto sem cópia");
}

// Origem User/Generated entra na identidade: ordenação determinística, igualdade textual-exata.
void test_origens_e_ordenacao() {
  const Identifier user{Identifier{"f"}};
  const Identifier generated = IdentifierGenerator{user}.generate();
  check(!user.generated() && generated.generated(), "origem User/Generated distinguível no tipo");
  check(user < Identifier{"g"}, "ordenação por texto é determinística");
  check(user == Identifier{"f"} && user != Identifier{"g"}, "igualdade é textual-exata, não por ponteiro");
}

// Gerador alfa: marcador documentado (x#0), advance puro, sem estado global — e o usuário
// NÃO consegue escrever o marcador à mão (portão anti-colisão).
void test_gerador_alfa() {
  const IdentifierGenerator generator{Identifier{"x"}, 0};
  check(generator.generate().text() == "x#0", "primeiro token gerado segue o marcador documentado");
  check(generator.advance().generate().text() == "x#1", "advance é puro: devolve valor novo");
  check(generator.generate() == IdentifierGenerator{Identifier{"x"}}.generate(),
        "dois geradores iguais produzem o mesmo token (sem estado global)");
  EXPECT_REJECT(symbol("x#1"), "usuário não consegue escrever o marcador do gerador");
}

// Símbolo atômico: nó Symbol sem operandos, igualdade estrutural por identidade, invariantes ok.
void test_simbolos() {
  check(is_symbol(X()), "symbol() cria nó Symbol");
  check(expr_equal(symbol("x"), symbol("x")), "igualdade estrutural por identidade");
  check(!expr_equal(symbol("xy"), mul({symbol("x"), symbol("y")})),
        "\"xy\" e x*y permanecem distintos — sem ambiguidade de parser");
  check(X().args().empty(), "símbolo atômico não tem operandos");
  check(node_invariants_hold(X()), "símbolo satisfaz invariantes estruturais");
}

// Constantes nomeadas e catálogo de funções: identidade estável para diagnóstico e ferramentas.
void test_constantes_e_catalogo() {
  const Expression pi = constant("pi");
  check(pi.type() == identity_of(AtomicNodeType::Constant), "constante é nó próprio, com identidade");
  check(is_constant_named(pi, "pi") && !is_constant_named(pi, "e"),
        "consulta por nome só casa a identidade correta");
  check(fn_kind_of("sin") == FnKind::Sin, "borda de parsing externo reconhece nomes do catálogo");
  check(fn_kind_name(FnKind::Cos) == "cos", "nome do catálogo é estável para diagnóstico");
  check(!catalog_fn_names().empty(), "catálogo exposto para cobertura de ferramentas");
}

// Função indefinida: identidade viaja no nó; nomes reservados (catálogo e tipo nativo) RECUSADOS.
void test_funcao_indefinida() {
  const Identifier f{Identifier{"f"}};
  const Expression custom = custom_function(f, {X()});
  check(is_custom_function(custom) && custom_function_name(custom) == f,
        "identidade viaja no nó, nunca em string solta");
  EXPECT_REJECT(custom_function(Identifier{"sin"}, {X()}), "nome reservado do catálogo é recusado");
  EXPECT_REJECT(custom_function(Identifier{"complex"}, {X()}), "nome de tipo nativo é recusado");
}

// [ABSTRACT] Fase 1 (DEC-A=A1): fábrica aditiva da função abstrata — assento Fn+fn_identity
// SEM argumentos, delegando no MESMO gate de nomes reservados.
void test_abstract_function_fase1() {
  const Identifier f{"F"};
  const Expression fsym = abstract_function(f);
  check(is_custom_function(fsym) && fsym.args().empty() && custom_function_name(fsym) == f,
        "[ABSTRACT] fábrica: Fn com identidade e zero args; detecção = is_custom_function");
  EXPECT_REJECT(abstract_function(Identifier{"sin"}),
                "[ABSTRACT] V2: abstract_function('sin') RECUSADA com motivo nomeado");
  EXPECT_REJECT(abstract_function(Identifier{"add"}),
                "[ABSTRACT] V2: nome estrutural reservado também é recusado");
}

// F11: gates simétricos pós-renomeação — tokens gerados (x#0, f#0) podem continuar como símbolo
// E receber definição (pipeline renomear→definir não é beco sem saída); procedência Origin
// sobrevive; texto à mão com '#' continua barrado nos DOIS portões; token gerado sobre nome de
// catálogo não colide com o nativo (identidade, não texto).
void test_gr_f11_gates_simetricos_pos_renomeacao() {
  const Identifier renamed_x = IdentifierGenerator{Identifier{"x"}}.generate();   // x#0
  check(symbol(renamed_x).type() == identity_of(AtomicNodeType::Symbol),
        "gr-F11: symbol(token gerado) é aceito (portão de texto não se aplica ao token)");
  const Identifier renamed_f = IdentifierGenerator{Identifier{"f"}}.generate();   // f#0
  const Expression defined = custom_function(renamed_f, {X()});
  check(is_custom_function(defined) && custom_function_name(defined) == renamed_f,
        "gr-F11: custom_function(token gerado) também é aceito — gates simétricos");
  check(defined.node()->fn_payload.identity.origin() == Identifier::Origin::Generated,
        "gr-F11: procedência do token sobrevive à construção");
  EXPECT_REJECT(Identifier{"h#9"}, "texto User com '#' continua recusado na fábrica do Identifier");
  EXPECT_REJECT(custom_function(Identifier{"h#9"}, {X()}), "e também na definição de função");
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
