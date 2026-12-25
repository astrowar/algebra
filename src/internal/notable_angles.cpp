// notable_angles.cpp — tabela CANÔNICA de valores exatos em ângulos notáveis fora-de-zero.
// [GAP-AX/SHC-088] Dados extraídos SEM mudança semântica de:
//   * trig_identities.cpp  pi_special_value_rule (marcas TRG-03 de sen/cos/tan);
//   * calc_detail.cpp      trig_pi_value + arc_row + linhas cruas de arccos negativo.
// O comportamento-publicado é preservado byte-a-byte: mesmas marcas, mesmos valores inteiros,
// mesmas chaves expressivas construídas na MESMA forma canônica que os sítios originais usavam
// (number/rational/make_mul/sqrt + canon_rat_expr). Quem foge das tabelas segue AUSENTE.
#include "internal/notable_angles.hpp"

#include "internal/poly_canon.hpp"

namespace symmath {
namespace internal {

namespace {

/**
 * @details Devolve as marcas de quarto de período (0, ½, 1, ³⁄₂) para sen/cos.
 * @return Tabela estática de marcas, construída no primeiro uso.
 * @note Tabela de função-local para evitar ctors globais não triviais no embarcado.
 */
const Rational* kQuarterMarks() { static const Rational v[] = {Rational(0), Rational(1, 2), Rational(1), Rational(3, 2)}; return v; }
const int kSinValues[] = {0, 1, 0, -1};    // sen(u·π), u ≡ 0,½,1,³⁄₂ (mod 2)
const int kCosValues[] = {1, 0, -1, 0};    // cos(u·π), mesmos marcas
/**
 * @details Devolve as marcas de quarto de período (0, ¼, ¾) para tan.
 * @return Tabela estática de marcas, construída no primeiro uso.
 */
const Rational* kTanMarks() { static const Rational v[] = {Rational(0), Rational(1, 4), Rational(3, 4)}; return v; }
const int kTanValues[] = {0, 1, -1};       // tan(u·π), u ≡ 0,¼,¾ (mod 1); polo = AUSÊNCIA

/**
 * @details Busca linear do resíduo nas marcas, devolvendo o valor inteiro tabelado.
 * @param residue Resíduo a buscar.
 * @param marks Marcas racionais.
 * @param values Valores inteiros associados a cada marca.
 * @param count Número de marcas.
 * @return Valor da marca encontrada, ou std::nullopt quando o resíduo não está tabelado.
 */
std::optional<Expression> mark_hit(const Rational& residue, const Rational* marks,
                                   const int* values, int count) {
  for (int slot = 0; slot < count; ++slot)
    if (residue == marks[slot]) return number(values[slot]);
  return std::nullopt;
}

// --- [SHC-132] Fechamento-paramétrico-de-lattice: SEXTOS RACIONAIS ---------------------------
// Marcas SOMENTE onde sen/cos em u·π (u=k/6 mod 2) é RACIONAL — os pares racionais do lattice
// que a metade-INVERSA já codificava (arcsin(½)=π/6, arccos(½)=π/3) fecha o ciclo forward.
// ⚠ SEXTOS-RADICAIS (cos π/6=√3/2, sin π/3=√3/2, tan ±π/6=±√3/3...) PERMANEM em AUSÊNCIA
// nomeada: publicá-los tocaria a pré-negativa DEC-65(Q2)/DEC-63(opção-a)-NÃO-arbitrada — o
// guard-existente (miss⇒nullopt) É o canal nomeado desta recusa; nada aqui os approxima.
// tan não ganha marcas sextas: TODO sextos-nonzero tem tan irracional (lattice fechado por prova).
struct SixthMark { Rational residue; long long num; long long den; };

/**
 * @details Devolve as marcas de sexto racionais para sen, onde o valor é racional.
 * @return Tabela estática de marcas de sexto, construída no primeiro uso.
 */
const SixthMark* kSixthSin() { static const SixthMark v[] = {{Rational(1, 6), 1, 2}, {Rational(5, 6), 1, 2},
                               {Rational(7, 6), -1, 2}, {Rational(11, 6), -1, 2}}; return v; }
/**
 * @details Devolve as marcas de sexto racionais para cos, onde o valor é racional.
 * @return Tabela estática de marcas de sexto, construída no primeiro uso.
 */
const SixthMark* kSixthCos() { static const SixthMark v[] = {{Rational(1, 3), 1, 2}, {Rational(2, 3), -1, 2},
                               {Rational(4, 3), -1, 2}, {Rational(5, 3), 1, 2}}; return v; }

/**
 * @details Busca linear do resíduo nas marcas de sexto, devolvendo o valor racional tabelado.
 * @return Valor racional da marca encontrada, ou std::nullopt quando o resíduo não está tabelado.
 */
std::optional<Expression> sixth_mark_hit(const Rational& residue, const SixthMark* marks,
                                         int count) {
  for (int slot = 0; slot < count; ++slot)
    if (residue == marks[slot].residue)
      return canon_rat_expr(Rational(marks[slot].num, marks[slot].den));
  return std::nullopt;
}

// --- Linhas das inversas no ramo principal --------------------------------------------------
struct MagRow {
  FnKind kind;               // ArcSin | ArcCos | ArcTan
  Rational coeff;            // coeficiente racional da chave (1 ⇒ radindo nu quando radicand>0)
  unsigned radicand;         // 0 = chave racional pura; 2|3 = sqrt(number(radicand))
  long long num, den;        // valor = (num/den)·π  (0/1 ⇒ numeral zero)
};

/**
 * @details Constrói a chave canônica coeff·√radicand de uma linha de inversa.
 * @param coeff Coeficiente racional da chave.
 * @param radicand Radicando (0 para chave racional pura).
 * @return Chave na forma canônica da casa.
 */
Expression mag_key(const Rational& coeff, unsigned radicand) {
  if (radicand == 0) return canon_rat_expr(coeff);
  const Expression root = sqrt(number(static_cast<long long>(radicand)));
  if (coeff.is_one()) return root;
  return make_mul({canon_rat_expr(coeff), root});
}

const MagRow kMagRows[] = {
    // kind          coeff    radicand   valor·π   comentário (SymPy-exatos, pinados nos testes)
    {FnKind::ArcSin, Rational(1),     0, 1, 2},   // arcsin(1)     = π/2
    {FnKind::ArcSin, Rational(1, 2),  0, 1, 6},   // arcsin(1/2)   = π/6
    {FnKind::ArcSin, Rational(1, 2),  2, 1, 4},   // arcsin(√2/2)  = π/4
    {FnKind::ArcCos, Rational(0),     0, 1, 2},   // arccos(0)     = π/2
    {FnKind::ArcCos, Rational(1),     0, 0, 1},   // arccos(1)     = 0
    {FnKind::ArcCos, Rational(1, 2),  0, 1, 3},   // arccos(1/2)   = π/3
    {FnKind::ArcCos, Rational(1, 2),  2, 1, 4},   // arccos(√2/2)  = π/4
    {FnKind::ArcTan, Rational(1),     3, 1, 3},   // arctan(√3)    = π/3
    {FnKind::ArcTan, Rational(1, 3),  3, 1, 6},   // arctan(√3/3)  = π/6
    {FnKind::ArcTan, Rational(1),     0, 1, 4},   // arctan(1)     = π/4 (flip: -π/4)
};

struct RawRow {
  FnKind kind;
  Rational coeff;            // argumento RACIONAL negativo explícito (arccos não é ímpar)
  long long num, den;
};

// Linhas cruas: casam o ARGUMENTO ORIGINAL (antes de qualquer flip). Só ArcCos tem destas —
// arccos(-x) = π − arccos(x) exigiria dois ramos; por isso as duas linhas são explícitas e
// fechadas (nada aqui autoriza novas publicações: escopo GAP-AX é donor-consolidation only).
const RawRow kRawRows[] = {
    {FnKind::ArcCos, Rational(-1),    1, 1},      // arccos(-1)   = π
    {FnKind::ArcCos, Rational(-1, 2), 2, 3},      // arccos(-1/2) = 2π/3
};

}  // namespace

/**
 * @details Devolve o valor exato de sen, cos ou tan num múltiplo racional de π, quando a marca é tabelada.
 * @param residue Resíduo u já reduzido ao período, em unidades de π.
 * @return Valor exato da função, ou std::nullopt fora das marcas (polos e ângulos não tabelados).
 */
std::optional<Expression> pi_special_at(FnKind kind, const Rational& residue) {
  if (kind == FnKind::Sin) {
    if (const auto quarto = mark_hit(residue, kQuarterMarks(), kSinValues, 4)) return quarto;
    return sixth_mark_hit(residue, kSixthSin(), 4);   // [SHC-132] lattice sextos-racional
  }
  if (kind == FnKind::Cos) {
    if (const auto quarto = mark_hit(residue, kQuarterMarks(), kCosValues, 4)) return quarto;
    return sixth_mark_hit(residue, kSixthCos(), 4);   // [SHC-132] lattice sextos-racional
  }
  if (kind == FnKind::Tan)
    return mark_hit(residue, kTanMarks(), kTanValues, 3);
  return std::nullopt;   // kinds sem linha TRG-03: fail-closed idêntico ao default antigo
}

/**
 * @details Busca a linha crua de uma função inversa sobre o argumento original, sem flip de ramo.
 * @param arg Argumento original a consultar.
 * @return Múltiplo racional (num, den) de π, ou std::nullopt quando não há linha crua.
 */
std::optional<std::pair<long long, long long>> inverse_raw_row(FnKind kind,
                                                               const Expression& arg) {
  for (const RawRow& row : kRawRows)
    if (row.kind == kind && arg == canon_rat_expr(row.coeff))
      return std::pair{row.num, row.den};
  return std::nullopt;
}

/**
 * @details Busca a linha do ramo principal de uma função inversa pela magnitude positiva do argumento.
 * @param magnitude Magnitude positiva, na forma canônica coeff·√radicand.
 * @return Múltiplo racional (num, den) de π, ou std::nullopt quando a magnitude está fora das linhas.
 */
std::optional<std::pair<long long, long long>> inverse_mag_row(FnKind kind,
                                                               const Expression& magnitude) {
  for (const MagRow& row : kMagRows)
    if (row.kind == kind && magnitude == mag_key(row.coeff, row.radicand))
      return std::pair{row.num, row.den};
  return std::nullopt;
}

}  // namespace internal
}  // namespace symmath
