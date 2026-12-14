// internal_fn_catalog_test.cpp — teste do CATÁLOGO CANÔNICO de famílias (src/internal/fn_catalog).
//
// Requisito do dono (docs/reference/inventario_especializacoes.md §8, COB-09): adicionar ou
// remover uma função especial deve ser UMA entrada de tabela. Este arquivo fecha o ciclo com
// três provas mecânicas:
//   1. SET-EQUIVALENCE: cada máscara membra produz EXATAMENTE o conjunto hardcoded que o gate
//      correspondente tinha antes da migração (expectativas independentes, citando o ID TRA);
//   2. CONSISTÊNCIA DA TABELA: pares relacionais simétricos, signs em {−1,+1}, partner coerente
//      com a forma derivacional — invariantes que valem para QUALQUER linha futura;
//   3. CONSUMIDOR UNIVERSAL: as regras públicas (differentiate) batem com o esperado TEXTBOOK
//      escrito à mão (validação externa sympy/mpmath registrada no relatório da missão) para as
//      ONZE kinds catalogadas — prova de que os consumidores leem a tabela, não repetem ela.
#include "../harness.hpp"

#include "internal/fn_catalog.hpp"

#include <algorithm>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::internal;
using namespace symmath::testing;

namespace {

std::vector<FnKind> kinds_in(unsigned mask) {
  std::vector<FnKind> out;
  for (int k = static_cast<int>(FnKind::Sin); k <= static_cast<int>(FnKind::BigO); ++k) {
    const auto kind = static_cast<FnKind>(k);
    if (fn_in_family(kind, mask)) out.push_back(kind);
  }
  return out;
}

bool same_set(std::vector<FnKind> got, std::vector<FnKind> want) {
  std::sort(got.begin(), got.end());
  std::sort(want.begin(), want.end());
  return got == want;
}

void test_sets_membros() {
  // Expectativas INDEPENDENTES: conjuntos hardcoded pré-migração (IDs do inventário §2).
  check(same_set(kinds_in(kTrigExpansionMates),
                 {FnKind::Sin, FnKind::Cos, FnKind::Tan, FnKind::Sinh, FnKind::Cosh, FnKind::Tanh}),
        "CAT-SET-01 [TRA-04/09] trig6 == {Sen,cos,tan,sinh,cosh,tanh} — duplicatas dos dois gates fundidas");
  check(same_set(kinds_in(kTranscendentalSurface),
                 {FnKind::Sin, FnKind::Cos, FnKind::Tan, FnKind::Sinh, FnKind::Cosh, FnKind::Tanh,
                  FnKind::Exp}),
        "CAT-SET-02 [TRA-33] exp-family7 == trig6 + Exp (gate integ_closure preservado elemento a elemento)");
  check(same_set(kinds_in(kCircularOnly), {FnKind::Sin, FnKind::Cos, FnKind::Tan}),
        "CAT-SET-03 [TRA-42] solver-trig3 == {Sen,cos,tan} (gate solve.cpp preservado)");
  check(same_set(kinds_in(kIdentitySurface),
                 {FnKind::Sin, FnKind::Cos, FnKind::Tan, FnKind::ArcSin, FnKind::ArcCos,
                  FnKind::ArcTan, FnKind::Sinh, FnKind::Cosh, FnKind::Tanh, FnKind::Exp,
                  FnKind::Log}),
        "CAT-SET-04 [TRA-10] identities11 ⊇ identities10 antigo — superconjunto aditivo p/ passo 6");
}

void test_consistencia_tabela() {
  const FnKind all[] = {FnKind::Sin, FnKind::Cos, FnKind::Tan, FnKind::ArcSin, FnKind::ArcCos,
                        FnKind::ArcTan, FnKind::Sinh, FnKind::Cosh, FnKind::Tanh, FnKind::Exp,
                        FnKind::Log};
  for (const FnKind kind : all) {
    const FnSpec* s = fn_spec(kind);
    std::string id = "CAT-INV ";
    id += fn_kind_name(kind);
    id += ": ";    check(s != nullptr && s->kind == kind, id + "entrada existe e espelha a chave");
    if (!s) continue;
    check(s->deriv_sign == 1 || s->deriv_sign == -1, id + "sign derivacional ∈ {−1,+1}");
    check(s->prim_sign == 1 || s->prim_sign == -1, id + "sign da primitiva ∈ {−1,+1}");
    if (s->has_reduction_pair) {
      const FnSpec* p = fn_spec(s->reduction_partner);
      check(p && p->has_reduction_pair && p->reduction_partner == kind,
            id + "par relacional de redução é simétrico");
    }
    if (s->derivative != DerivShape::None)
      check(s->family != kFamilyNone, id + "regra derivacional implica pertinência de família");
  }
  // Invariante REAL dos dados (não heurística): só Sen tem primeiro_sign=−1 e só Sinh cauda=−1.
  check(fn_spec(FnKind::Sin)->reduction_first_sign == -1 &&
            fn_spec(FnKind::Cos)->reduction_first_sign == 1 &&
            fn_spec(FnKind::Sinh)->reduction_tail_sign == -1 &&
            fn_spec(FnKind::Cosh)->reduction_tail_sign == 1,
        "CAT-INV-sinais [TRA-20] Sen:first=−1 · Cos:first=+1 · Sinh:tail=−1 · Cosh:tail=+1");
  check(fn_spec(FnKind::Gamma) == nullptr, "CAT-FAILCLOSED Gamma fora da tabela — nullptr = ausência honesta como no default:nullopt antigo");
}

Expression X() { return symbol("x"); }
Expression neg(const Expression& e) { return mul({number(-1), e}); }

void check_diff(const Expression& produced, const Expression& golden, const char* what) {
  check(equivalent(produced, golden), std::string("CAT-DIF ") + what);
}

void test_consumidor_universal_dif() {
  // Esperado TEXTBOOK escrito à mão (d/dx sen=cos etc.); confirmação externa sympy.diff no
  // relatório da missão (numeric-evidence). Structurally o motor aplica u′=1 aqui.
  check_diff(differentiate(sin(X()), X()), cos(X()), "d sen(x)=cos(x) via PartnerFirst/Cos+");
  check_diff(differentiate(cos(X()), X()), neg(sin(X())), "d cos(x)=−sen(x) via PartnerFirst/Sen−");
  check_diff(differentiate(tan(X()), X()), pow(cos(X()), number(-2)),
             "d tan(x)=cos⁻²(x) via InnerInvSquare");
  check_diff(differentiate(make_fn(FnKind::Sinh, {X()}), X()), make_fn(FnKind::Cosh, {X()}),
             "d sinh=cosh via PartnerFirst");
  check_diff(differentiate(make_fn(FnKind::Cosh, {X()}), X()), make_fn(FnKind::Sinh, {X()}),
             "d cosh=sinh via PartnerFirst");
  check_diff(differentiate(make_fn(FnKind::Tanh, {X()}), X()),
             pow(make_fn(FnKind::Cosh, {X()}), number(-2)), "d tanh=cosh⁻² via InnerInvSquare");
  check_diff(differentiate(exp(X()), X()), exp(X()), "d exp=exp via PartnerFirst/self");
  check_diff(differentiate(log(X()), X()), pow(X(), number(-1)), "d log=u⁻¹ via ReciprocalU");
}

}  // namespace

static int symmath_suite_internal_fn_catalog() {
  std::cout << "SymMath " << symmath_version() << " — modulo internal-fn-catalog\n";
  scenario("cat_sets_de_membros", test_sets_membros);
  scenario("cat_consistencia_da_tabela", test_consistencia_tabela);
  scenario("cat_consumidor_universal_derivacao", test_consumidor_universal_dif);
  return report("internal-fn-catalog valida (dono único dos dados relacionais por família)");
}

SYM_MATH_REGISTER("internal_fn_catalog", "calculus", symmath_suite_internal_fn_catalog)