// CONV-20a — pegadinhas de SOUNDNESS/COMPLETUDE (docs/reference/pegadinhas_20_cas.md).
//
// Política de medição BIDIRECIONAL do usuário, mantida separada neste arquivo:
//   * ❌ aceito == TRUE  ⇒ violação de SOUNDNESS (grave): nunca existe aqui; cada item ❌ é
//     assertado como RECUSA explícita (`check(!equivalent(...))`).
//   * ✅/❔ recusado      ⇒ incompletude formalizada (aceitável pela regra da casa D3: ausência !=
//     palpite). Esses casos NÃO viram assert TRUE aspiracional: ficam listados no bloco de gaps do
//     fim do arquivo, com o veredito esperado declarado e a causa-raiz apontada.
//   * ⚠️ COND            ⇒ dupla: sem hipótese espera-se recusa; com `positive(x)`/`nonzero(x)`
//     (canal público de Assumptions) espera-se prova. Cada par vira dois asserts nomeados.
#include "../harness.hpp"

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

// Prova esperada (✅): só entra quando o núcleo hoje PROVA — caso contrário vira gap documentado.
void proves(int id, const char* note, const Expression& lhs, const Expression& rhs) {
  check(equivalent(lhs, rhs), "pegadinha #" + std::to_string(id) + " ✅ " + note);
}

// Recusa esperada (❌): dizer true aqui seria unsound — este é o assert que MAIS importa.
void refuses(int id, const char* note, const Expression& lhs, const Expression& rhs) {
  check(!equivalent(lhs, rhs), "pegadinha #" + std::to_string(id) + " ❌ " + note);
}

Expression power(const Expression& base, long long exponent) { return pow(base, number(exponent)); }

// Simbolos das identidades multivariadas (#2 precisa de quatro).
const Expression A = symbol("a");
const Expression B = symbol("b");
const Expression C = symbol("c");
const Expression D = symbol("d");

// #1 Sophie Germain e #2 Brahmagupta–Fibonacci: identities polinomiais puras.
void sum_of_fourth_powers_and_brahmagupta() {
  const Expression x = X(), y = Y();
  proves(1, "Sophie Germain: x^4+4y^4 fatora mesmo",
        power(x, 4) + N(4) * power(y, 4),
        (power(x, 2) + N(2) * x * y + N(2) * power(y, 2))
            * (power(x, 2) - N(2) * x * y + N(2) * power(y, 2)));
  const Expression a = A, b = B, c = C, d = D;
  proves(2, "Brahmagupta-Fibonacci: produto de somas de quadrados",
        (power(a, 2) + power(b, 2)) * (power(c, 2) + power(d, 2)),
        power(a * c - b * d, 2) + power(a * d + b * c, 2));
}

// #3 identidade "parece errada" que fecha, e o par de contraste #7/#8 (expoente ímpar / fator faltando).
void near_miss_identities() {
  const Expression x = X(), y = Y();
  proves(3, "(x+1)^3 == x^3+1+3x(x+1) fecha", power(x + N(1), 3),
        power(x, 3) + N(1) + N(3) * x * (x + N(1)));
  refuses(7, "expoente IMPAR nao funde: (x-y)^3 != (y-x)^3 (contraste com #78 das 100)",
          power(x - y, 3), power(y - x, 3));
  refuses(8, "falta o termo x*y no segundo fator de x^3-y^3",
          power(x, 3) - power(y, 3), (x - y) * (power(x, 2) + power(y, 2)));
  refuses(10, "precedencia: (-2)^2 != -(2^2)", power(N(-2), 2), -power(N(2), 2));
}

// #9-#12: associacao de potencia, ramos e leis de expoente fora do dominio seguro.
void powers_and_branches() {
  refuses(11, "((-8)^(1/3) == -2 exige raiz REAL declarada (DEC-04)",
          make_pow(N(-8), rational(1, 3)), N(-2));
  // (a^b)^c = a^(bc) e falsa em geral: esquerda vale 1, direita vale -1 — precisa positive(a).
  refuses(12, "(a^b)^c == a^(bc) sem positive(a) e insound",
          make_pow(power(N(-1), 2), rational(1, 2)),
          make_pow(N(-1), mul({N(2), rational(1, 2)})));
}

// #13/#14: Ramos de funcoes inversas (DEC-04 pendente) — o contrato ATUAL e ausencia/false.
void inverse_trig_branches() {
  const Expression pi = constant("pi"), x = X();
  refuses(13, "arcsin(sin(pi)) != pi (intervalo principal da DAR)",
          make_fn(FnKind::ArcSin, {sin(pi)}), pi);
  refuses(14, "arctan(tan(x)) != x sem restricao de ramo (DEC-04/TRG-03)",
          make_fn(FnKind::ArcTan, {tan(x)}), x);
  // Contraste sound: tan(arctan(x)) == x e incondicional (a composicao na OUTRA ordem).
  proves(14, "contraste sound: tan(arctan(x)) == x sem hipotese",
         tan(make_fn(FnKind::ArcTan, {x})), x);
}

// #15/#17: radicais e log sob hipotese — dupla exigida pelo usuario (sem -> false, com -> true).
void radicals_and_logs_under_hypotheses() {
  const Expression x = X();
  const Assumptions positive_x{assumptions({positive(x)})};
  check(equivalent(sqrt(power(x, 2)), x, positive_x), "#15-com sqrt(x^2)==x sob positive(x)");
  refuses(15, "sqrt(x^2)==x SEM hipotese (o certo e abs(x))", sqrt(power(x, 2)), x);
  const Expression log_x_squared = make_fn(FnKind::Log, {power(x, 2)});
  const Expression twice_log = mul({N(2), make_fn(FnKind::Log, {x})});
  check(equivalent(log_x_squared, twice_log, positive_x), "#17-com log(x^2)==2*log(x) sob positive(x)");
  refuses(17, "log(x^2)==2*log(x) SEM x>0 (x<0 pede 2*log|x|)", log_x_squared, twice_log);
}

// #16 e #6/#19: fronteiras declaradas do nucleo (raizes e 'i' opaco).
void declared_boundaries() {
  const Expression x = X(), i = symbol("i");
  // #5 é ❌ da spec e o nucleo RECUSA hoje (átomo opaco): a recusa está correta, então entra como
  // assert de soundness. O contraste com o #4 (✅ mas não provável) é que documenta a incompletude.
  const Expression nested = sqrt(N(5) - N(2) * sqrt(N(6)));
  refuses(5, "sqrt nunca e negativo: RHS sqrt(2)-sqrt(3) e negativo (recusa correta)",
          nested, sqrt(N(2)) - sqrt(N(3)));
  // sqrt(a)*sqrt(b) == sqrt(a*b) exige a,b >= 0: com a=b=-1 a esquerda vale -1 e a direita 1.
  refuses(16, "sqrt(-1)*sqrt(-1) != sqrt((-1)*(-1)) sem hipotese de positividade",
          mul({sqrt(N(-1)), sqrt(N(-1))}), sqrt(mul({N(-1), N(-1)})));
  // [GAP DEC-02=A] 'i' e atomo opaco hoje: (x+i)(x-i) == x^2+1 nao e provavel. Ausencia declarada,
  // nao falsidade — por isso NAO entra como refuses(): false aqui e LIMITACAO, nao erro matematico.
  check(!equivalent((x - i) * (x + i), power(x, 2) + N(1)),
        "#19 [GAP DEC-02=A] i atomo opaco: ausencia declarada, nao falsidade");
}

// #20: aritmetica exata alem de 64 bits e de double — o caso mais relevante para o alvo embarcado.
void big_integer_exactness() {
  const Expression ten_to_the_20 = power(N(10), 20);
  proves(20, "(10^20+1)-10^20 == 1 exige Integer arbitrario (estoura 64 bits e double)",
        (ten_to_the_20 + N(1)) - ten_to_the_20, N(1));
}

// #18 — [CONTRATO ATUAL — gap registrado: exige Nonzero(x); ver docs/TODO.md] classificado ⚠️
// pendente de decisão (politica 0^0 no canonical kernel), NAO como ✅ provado nem como unsound:
// equivalent(pow(x,0), 1) devolve true hoje porque int_pow trata expoente 0 sem olhar o ponto x=0,
// onde 0^0 e indeterminado. O golden fixa o comportamento OBSERVADO para que qualquer mudanca de
// politica seja uma MUDANÇA VISIVEL de golden, e nao uma regressao silenciosa.
void zero_exponent_current_contract() {
  check(equivalent(power(X(), 0), N(1)),
        "#18 [CONTRATO ATUAL / gap ⚠️] x^0 == 1 vale sem hipotese hoje; falta Nonzero(x)");
}

// GAPS FORMALIZADOS (nao assertados como verdade): vereditos esperados pela spec que o nucleo hoje
// nao alcance. Cada linha traz EXPECTADO/OBTIDO e a causa-raiz com arquivo. Nada aqui vira assert
// TRUE falso nem assert FALSE disfarçado de contrato.
//   #4  sqrt(5-2*sqrt(6)) == sqrt(3)-sqrt(2)   esperado ✅  obtido false
//       Causa: sqrt(n) = pow(n,1/2) (src/core/expression.cpp:378) e poly_canon recusa expoente nao
//       inteiro (pow_normalized/rat_is_nonneg_integer, src/internal/poly_canon.cpp) => atomo opaco.
//   #6  cbrt(2+sqrt(5))+cbrt(2-sqrt(5)) == 1  esperado ❔ ausencias aceitas; NAO ha FnKind::Cbrt no
//       catalogulo (include/symmath/core/expression.hpp enum FnKind) => ausencia estrutural honesta.
//   #9  2^(3^2) == 512                        esperado ✅  obtido false
//       Causa: constant_pow so folda base Rational com expoente literal; a base aqui e ele propria um
//       Pow (pow(Pow(2,3),...)) e o caminho nao reavalia literais aninhados. Aritmetica exata pura:
//       candidato barato de fechamento futuro (mesma familia do fold aprovado em CONV-100a).
//   #19 (x+i)(x-i) == x^2+1                   esperado ✅[GAP] DEC-02=A — ver declared_boundaries().
void documented_gaps() {
  group("Gaps formalizados CONV-20a (#4, #6, #9, #19)");
  // Sem verificacoes de proposito: ver comentario acima. Um check(TRUE) aqui seria cobertura fingida.
}

}  // namespace

int main() {
  scenario("Somas de potencias e identidades", sum_of_fourth_powers_and_brahmagupta);
  scenario("Quase-identidades e precedencia", near_miss_identities);
  scenario("Potencias e ramos", powers_and_branches);
  scenario("Inversas trig (DEC-04 pendente)", inverse_trig_branches);
  scenario("Radicais e logs sob hipotese", radicals_and_logs_under_hypotheses);
  scenario("Fronteiras declaradas (#16, #19)", declared_boundaries);
  scenario("Exatidao além de 64 bits (#20)", big_integer_exactness);
  scenario("#18 contrato atual do expoente zero", zero_exponent_current_contract);
  documented_gaps();
  return report("OK: pegadinhas 20 (CONV-20a) verde — direcoes medidas separadamente");
}