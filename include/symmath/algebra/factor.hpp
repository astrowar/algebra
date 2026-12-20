// Fatoracao REAL sobre Q (content + trinômio + diferença de quadrados). Cobre a superfície
// de Factor, FactorTerms, FactorList, FactorComplete e FactorContentAndPrimitive da referência.
// Contratos gerais: puramente funcional (C1); fora do domínio polinomial as funções escalares
// devolvem a PRÓPRIA ENTRADA como identidade honesta (ausência nomeada vive nos canais *_report);
// quem precisa distinguir "irredutível" de "recusado" usa factor_report() (DES12-F).
#pragma once
#include "symmath/core/api.hpp"

#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

/// Fatora o polinômio sobre Q (ou sob hipóteses que ampliam o domínio).
/// Ausência honesta: não-polinomial ou irredutível devolvem a entrada intacta —
/// para NOMEAR por que nada mudou use `factor_report()`.
/// Ex.: `factor(x^2 - 1)` produz a forma `(x - 1)·(x + 1)`.
SYMMATH_API Expression factor(const Expression& expression);
/// Variante sob hipóteses.
SYMMATH_API Expression factor(const Expression& expression, const Assumptions& assumptions);

/// Extrai os fatores que NÃO dependem da variável indicada (`factor_terms((x+y)*z, x)` -> z como fator livre).
/// Ausência honesta: fora do domínio polinomial devolve a entrada intacta.
SYMMATH_API Expression factor_terms(const Expression& expression, const Expression& variable);

// Um fator com sua multiplicidade: (x - 2)^1, (x + 3)^2, ...
struct FactorEntry {
  Expression base;
  long long exponent = 1;
};

/// Lista de fatores contentores/primitivos com multiplicidade (análogo de FactorList).
/// Ausência tipada por contêiner: entrada zero ou não-polinomial devolve vetor VAZIO
/// (contêiner vazio é a ausência declarada das funções que retornam lista).
/// Ex.: `factor_list(x^2 - 1)` tem duas entradas com exponent 1.
SYMMATH_API std::vector<FactorEntry> factor_list(const Expression& expression);

/// Fatoração completa SOBRE Q, hoje: extensões algébricas radicais (ex.: x²−2 em
/// (x−√2)(x+√2)) são GAP documentado em factor.cpp — esta face atualmente delega a
/// factor(expression, assumptions), sem alargar o domínio.
/// Ausência honesta: mesma disciplina de factor() (identidade quando não fatora);
/// para raízes explícitas acima do alcance daqui, o caminho é solver/solve.hpp.
SYMMATH_API Expression factor_complete(const Expression& expression);
/// Variante sob hipóteses.
SYMMATH_API Expression factor_complete(const Expression& expression, const Assumptions& assumptions);

// Conteudo (fator numerico/nao dependente) mais a parte primitiva restante.
// Sao duas expressoes com papeis distintos, logo nao se usa FactorEntry aqui.
struct FactorTermsResult {
  Expression content;
  Expression primitive_part;
};

/// Conteúdo (fator racional de Gauss, sempre positivo no conteúdo) + parte primitiva restante;
/// recomposição fecha exata (`content · primitive_part == entrada` como equivalência).
/// Ausência tipada por campos: fora do domínio, `content`/`primitive_part` ficam nulos.
/// Ex.: `factor_content_and_primitive(6*x + 9).content` carrega 3.
SYMMATH_API FactorTermsResult factor_content_and_primitive(const Expression& expression);

// [SHC-195] Report sibling of factor() following the DES12-F additive pattern: names scan
// interruptions instead of silently returning the input. FailureKind::ResourceLimit with a named
// reason when the rational-root scan was interrupted (budget exhaustion:
// "scan_interrupted_by_budget" or "divisor_enumeration_over_budget"; coefficient outside the
// long long range: "coefficient_outside_long_long"; root-candidate cap exceeded:
// "root_candidate_cap_exceeded"; degree ceiling exceeded: "degree_ceiling_exceeded");
// FailureKind::InvalidArgument ("outside_polynomial_domain") when the input is not
// polynomializable. Otherwise failure == None: an honest identity (fully scanned but
// irreducible over Q) is class-L, not a failure. On refusal `expression` echoes the received
// input per the D14 precedence rule; it must never be interpreted as a mathematical result.
SYMMATH_API FrontierReport factor_report(const Expression& expression);
SYMMATH_API FrontierReport factor_report(const Expression& expression,
                                         const Assumptions& assumptions);

}  // namespace symmath
