// engine_map_apply — pins RED-first de MAP e APPLY sobre listas (missao do dono).
//
// O que esta camada JA tinha: map_terms (Map sobre a AST inteira), map_thread (zip de
// listas), apply_to_args (no core: troca de cabeca estrutural) e apply_term/term_apply
// (beta de termo funcional). O que FALTAVA e fixado aqui:
//   * Map sobre os ELEMENTOS de um no List — Map[f,{a,b,c}] -> {f(a),f(b),f(c)}
//     (medido no oráculo: evidence/map_apply_probe.wl M1={f[a], f[b], f[c]});
//   * Map com TERMO funcional simbolico (Lambda) como funcao — beta por elemento;
//   * Apply com porta nomeada — Apply[f,{a,b,c}] -> f[a,b,c] (M3) com recusas CANONICAS
//     (nao-lista / funcao incapaz) no canal try_*, nunca ausencia silenciosa.
//
// Expectativas derivadas À MÃO (M1) a partir das regras de formatação canônica da casa
// (node_type_name(args,...)); nenhum valor foi lido de volta da saída sob teste.
#include "harness.hpp"

#include "symmath/core/failure_matrix.hpp"
#include "symmath/engine/composition.hpp"

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression A() { return symbol("a"); }
Expression B() { return symbol("b"); }

// Motivo observado (FailureDetail) precisa estar na tabula normativa ([B1]/core_failure_matrix.hpp).
void check_normed(const char* face, FailureDetail reason, FailureKind expected) {
  check(reason != FailureDetail::None, std::string(face) + ": recusa carrega motivo nomeado");
  const FailureMatrixEntry* entry = failure_matrix_lookup(reason);
  check(entry != nullptr, std::string(face) + ": motivo normatizado em core/failure_matrix.hpp");
  if (entry == nullptr) return;
  check(entry->kind == expected, std::string(face) + ": FailureKind coincide com a norma");
}

// --- map_list: M1 medido no oráculo (Map[f,{a,b,c}]={f[a],f[b],f[c]}) ---------------
void test_map_list_sobre_elementos() {
  group("map_list_elementos");
  const ExprFunction f = [](const Expression& e) { return make_fn(FnKind::Sin, {e}); };
  const Expression seq = list({A(), B(), X()});
  const Expression mapped = map_list(f, seq).value();
  // Ordem LITERAL preservada (determinismo de ordem é contrato da casa): a[i] segue a entrada.
  check(mapped == list({make_fn(FnKind::Sin, {A()}), make_fn(FnKind::Sin, {B()}),
                        make_fn(FnKind::Sin, {X()})}),
        "map_list aplica f elemento a elemento na ordem literal");
  check_dump(mapped, "list(sin(a),sin(b),sin(x))",
             "forma canonica conferida a mao (M1 traduzido para o dump da casa)");
  // Lista vazia = caso DETERMINISTICAMENTE definido (precedente derive_vector/limit_vector):
  // sucesso completo com zero componentes — M7={} medido no oráculo.
  const Expression empty = map_list(f, list({})).value();
  check(is_list(empty) && empty.args().empty(),
        "map_list de lista vazia devolve list() (sucesso classe-L, paridade M7)");
  // Pureza construtiva: a origem permanece byte-idêntica após a operação.
  const std::string before = format(seq);
  map_list(f, seq);
  check(format(seq) == before, "map_list nao muta a lista de origem (contrato C1)");
}

// --- recusas NOMEADAS do canal try_map_list ------------------------------------------
void test_map_list_recusas_nomeadas() {
  group("map_list_recusas");
  const ExprFunction f = [](const Expression& e) { return make_fn(FnKind::Cos, {e}); };
  std::vector<Expression> results;
  FrontierReport report;

  // Não-lista => recusa nomeada (ausência ≠ palpite; M8 mostra que Apply/Map fora de
  // lista tem semântica própria — fora do escopo desta fatia, PORTA declarada).
  check(!try_map_list(f, add({X(), Y()}), results, report),
        "try_map_list recusa alvo que nao e List");
  check(report.failed() && report.failure == FailureKind::InvalidArgument,
        "recusa nao-lista reporta InvalidArgument");
  check_normed("try_map_list(nao-lista)", report.reason, FailureKind::InvalidArgument);
  check(report.reason == FailureDetail::MapListOperandNotAList,
        "literal canonico do alvo nao-lista");
  check(results.empty(), "results fica limpo em recusa");

  // Funcao incapaz (std::function vazio) => recusa nomeada propria.
  // REVIEW(defect)[likely]: results/report are reused without clearing between cases and the empty-functor case has no results.empty() check; expected results.clear() before each call and an empty check here.
  check(!try_map_list(ExprFunction(), list({A()}), results, report),
        "try_map_list recusa functor vazio");
  check(report.failed() && report.failure == FailureKind::InvalidArgument,
        "recusa functor-vazio reporta InvalidArgument");
  check(report.reason == FailureDetail::MapListNullFunctor,
        "literal canonico do functor vazio");

  // Elemento que devolve ausencia => ausencia HONESTA da rota inteira (DIR-8:
  // recusa vence publicacao; paridade semantica com map_terms [SHC-234]).
  const ExprFunction ausente = [](const Expression&) { return Expression(); };
  check(!try_map_list(ausente, list({A(), B()}), results, report),
        "try_map_list propaga ausencia de elemento para a rota inteira");
  check(report.failed() && report.failure == FailureKind::InvalidArgument,
        "ausencia de elemento reporta InvalidArgument");
  check(report.reason == FailureDetail::MapListElementReturnsAbsence,
        "literal canonico da ausencia de elemento");
  check(results.empty(), "results nao publica vizinhos mapas como se completos");

  // Paridade da face pura: cada recusa acima devolve Expression nula.
  check(!map_list(ExprFunction(), list({A()})).has_value(), "face pura: functor vazio => ausencia");
  check(!map_list(f, add({X(), Y()})).has_value(), "face pura: nao-lista => ausencia");
  check(!map_list(ausente, list({A()})).has_value(), "face pura: elemento ausente => ausencia");
}

// --- map_term: Lambda dentro de map (beta por elemento via term_apply) --------------
void test_map_term_lambda_por_elemento() {
  group("map_term_lambda");
  const Expression lam = lambda({Identifier{"t"}}, add({symbol(Identifier{"t"}), N(1)}));
  const Expression seq = list({X(), Y()});
  const Expression mapped = map_term(lam, seq).value();
  // Beta local: t|x => x+1; t|y => y+1 (regra unica da casa — engine/term_apply).
  check_dump(mapped, "list(add(x,1),add(y,1))",
             "lambda reduzida elemento a elemento na ordem literal");
  // Termo nulo => ausencia honesta (porta nomeada espelha a do mapa puro).
  check(!map_term(Expression(), seq).has_value(), "map_term com termo nulo devolve ausencia");
  // Alvo nao-lista => ausencia (mesmo literal canonico do mapa: sem alias redundante, DEC-35).
  check(!map_term(lam, mul({X(), Y()})).has_value(), "map_term com alvo nao-lista devolve ausencia");
}

// --- apply_fn: troca de cabeca com porta nomeada (M3 medido no oráculo) -------------
void test_apply_fn_troca_de_cabeca() {
  group("apply_fn_cabeca");
  const Identifier f{Identifier{"f"}};
  const Expression head = abstract_function(f);
  const Expression args = list({A(), B(), X()});
  const Expression applied = apply_fn(head, args).value();
  check(!applied.is_null() && applied.type() == identity_of(FunctionalNodeType::Apply),
        "apply_fn produz no Apply com a lista como ARGUMENTOS (M3: f[a,b,c])");
  // REVIEW(defect)[likely]: only args size and args[0]==head are checked; expected args[1..3] == a,b,x in literal order (probe confirms order, test does not pin it).
  check(applied.args().size() == 4u && applied.args()[0] == head,
        "cabeca preservada + um argumento por elemento da lista");
  // Nada e reduzido nesta etapa (paridade com apply_to_args): a forma residual e publicada.
  check(applied == apply_to_args(head, args),
        "apply_fn tem a MESMA forma estrutural de apply_to_args (sem segunda verdade)");

  // Recusas nomeadas: termo nulo e alvo nao-lista (escopo desta fatia: LISTAS).
  FrontierReport report;
  std::vector<Expression> unused;
  (void)unused;
  check(try_apply_fn(Expression(), args, report) == false,
        "try_apply_fn recusa termo nulo");
  check_normed("try_apply_fn(termo-nulo)", report.reason, FailureKind::InvalidArgument);
  check(report.reason == FailureDetail::ApplyFnNullTerm,
        "literal canonico do termo nulo");
  check(try_apply_fn(head, add({X(), Y()}), report) == false,
        "try_apply_fn recusa alvo que nao e List");
  check(report.failed() && report.failure == FailureKind::InvalidArgument,
        "recusa nao-lista reporta InvalidArgument");
  check(report.reason == FailureDetail::ApplyFnTargetNotAList,
        "literal canonico do alvo nao-lista");
  // Face pura espelha: ausencia em ambas as recusas.
  check(!apply_fn(Expression(), args).has_value(), "face pura: termo nulo => ausencia");
  check(!apply_fn(head, add({X(), Y()})).has_value(), "face pura: nao-lista => ausencia");

  // Composicao de alto valor pinada: custom_function aplicada aos argumentos de uma lista
  // (cabeça identificada pelo usuário; identidade viaja no no, nunca texto solto).
  const Expression custom = custom_function(f, {A()});
  const Expression via_custom = apply_fn(custom, list({X(), Y()})).value();
  // REVIEW(defect)[likely]: only the Apply node type is checked for the custom_function head; expected head and args (x,y) asserted like the abstract_function case.
  check(via_custom.type() == identity_of(FunctionalNodeType::Apply),
        "custom_function como cabeca de apply_fn funciona (composicao lambda/custom)");
}

}  // namespace

int symmath_suite_engine_map_apply() {
  run(test_map_list_sobre_elementos);
  run(test_map_list_recusas_nomeadas);
  run(test_map_term_lambda_por_elemento);
  run(test_apply_fn_troca_de_cabeca);
  return report("engine_map_apply OK");
}

SYM_MATH_REGISTER("engine_map_apply", "core", symmath_suite_engine_map_apply)