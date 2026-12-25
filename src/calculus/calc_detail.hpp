// calc_detail.hpp — helpers privados do módulo calculus-integral-series (FASE 4b).
//
// NÃO é API pública: vive sob src/calculus/ e pertence à linha calculus-integral-series do
// manifesto. Concentra a mecânica que integrate.cpp e series.cpp compartilham, sem criar uma
// segunda verdade sobre nada:
//   * aritmética exata de racionais → internal/poly_canon (canon_rat_*);
//   * normalização polinomial/leitura de forma afim → internal/poly_canon;
//   * verificação de primitiva → differentiate() PÚBLICO + expand() + equivalent() do core
//     (critério oficial COB-06: derivar o resultado e conferir
//     com o integrando). Nada daqui reimplementa derivação ou normalização.
//
// Dobra numérica: proibida. fold_exact/eval_at só produzem formas quando o resultado é EXATO
// (aritmética racional, potências inteiras exatas, pontos notáveis {sin 0, cos 0, exp 0, log 1});
// o que não reduz exatamente permanece como estrutura — ausência honesta, nunca palpite.
//
// Os folds por cabeça (Add/Mul/Pow) são funções de USO GERAL do calculus — declaradas aqui
// (antes viviam no namespace anônimo de calc_detail.cpp, só alcançáveis via fold_exact):
// fold_sum funde termos semelhantes (x+x → 2x); fold_product funde potências da mesma base e
// fatores e^t; fold_pow dobra potências de base literal. fold_fn permanece local (identidades
// trigonométricas do calculus).
#pragma once

#include <functional>
#include <optional>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

#include "algebra/arith_fold.hpp"   // núcleo de dobra exata (aritmética básica)

namespace symmath {
namespace calc_detail {

/**
 * @details |ratio|<1 declarado pelo chamador? Exige o PAR completo less(ratio,1) ∧ greater(ratio,−1) com igualdade estrutural — meia hipótese não publica nada.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Antes vivia como cópia idêntica em series.cpp e sum_product.cpp.
 */
bool band_declared(const Expression& ratio, const Assumptions& hypotheses);

/**
 * @details [ROM-08] Shared pre-order log scan for the duplicate-literal-invalid-log refusal family.
 * @return long long produzido pela operação.
 * @note Counts logarithm nodes whose argument folds to a negative rational (outside the real domain).
 * ONE traversal owner for the integration and limit sites, which previously carried verbatim
 * copies of the same closure. Series keeps its own predicate (it evaluates at an expansion point)
 * and therefore does not consume this helper. The counter is a plain reference: no std::function
 * allocation or type-erasure table is instantiated for a recursion that only reads the tree.
 * Returns the number of occurrences found; callers decide the refusal threshold.
 */
long long count_literal_invalid_log_nodes(const Expression& root);

/**
 * @details Normalizador de PROVA (não-canônico): combina potências da MESMA base somando os expoentes — b^e1·b^e2 → b^(e1+e2) e (b^e)^m → b^(e·m) para m inteiro.
 * @return Expression produzido pela operação.
 * @note Sob a convenção log-principal da casa (pow(b,z) = exp(z·ln b)) a soma de expoentes vale sem restrição de ramo; a torre só colapsa com expoente externo inteiro (produto iterado). expand()/fold_exact só combinam expoentes INTEIROS — esta função existe para código de PROVA (confirms_antiderivative e demais verificadores), nunca para formas publicadas: aplicar em expand/simplify mudaria ortografia canônica e quebraria a disciplina de domínio D01/D04 (x/x ≠ 1 sem nonzero(x)).
 */
Expression combine_same_base_powers(const Expression& expression);

/**
 * @details Verificação independente de primitiva (critério oficial da spec): deriva o candidato com o differentiate() PÚBLICO e compara com o integrando via expand()+equivalent().
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Sem isso passar, nenhum chamador publica Closed — a tabela propõe, a derivação confirma.
 */
bool confirms_antiderivative(const Expression& integrand, const Expression& primitive,
                             const Expression& var);

// Forma u = a·x + b (a racional exato ≠ 0, b numérico) lida pela camada canônica compartilhada.
struct AffineShape {
  Rational slope;
  Expression intercept;
};
/**
 * @details Lê uma expressão como forma afim u = a·x + b em `var`, com inclinação racional exata diferente de zero.
 * @param expr expressão candidata
 * @param var variável da forma afim
 * @return Forma afim lida, ou nullopt quando há grau maior que 1, átomo estranho, inclinação zero ou termo linear duplicado.
 */
std::optional<AffineShape> affine_shape(const Expression& expr, const Expression& var);

/**
 * @details numer ≟ c · den': mesma base de monômios com coeficientes estritamente proporcionais.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note ÚNICA regra de proporção do módulo, lida pela camada canônica compartilhada (poly_canon).
 * Vive aqui (e não no namespace anônimo de integrate.cpp) para que o PROVADOR DE RADICAIS
 * (integ_radical.cpp) consuma a MESMA verdade de proporção na absorção de bases escaladas —
 * sem segunda verdade (disciplina da casa). Comportamento idêntico ao anterior: budget interno
 * CanonBudget{512}, comparação monomial a monomial via canon_rat_div.
 */
std::optional<Rational> proportional_scale(const Expression& numer, const Expression& den_prime);

/**
 * @details Valor FECHADO bem-definido em R: sem simbolo livre, sem log/potencia fora do dominio real (log(q<=0), q^(-k) com q=0, 0^0, base negativa com expoente fracionario).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Constantes como e, pi ou e^1 NAO colapsam — permanecem estrutura EXATA; o predicado so responde "esta definido?".
 * Consumidores: publicacao DEF-EVAL de integrais definidas e coeficientes TRG-03d de series.
 */
bool is_closed_form(const Expression& value);

}  // namespace calc_detail
}  // namespace symmath