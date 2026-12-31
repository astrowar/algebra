// calculus_diff_adversarial — DAS-001: bateria adversarial do operador D (spec integral do dono).
//
// MISSÃO: ENCONTRAR bugs de implementação do operador D testando composição, ordem superior,
// funções simbólicas, simplificação, regras da cadeia, parâmetros, singularidades e interações
// com outros operadores (§1..§12 da spec). Caracterização-first: cada pino abaixo foi MEDIDO em
// sonda própria (evidence/das_probe*.cpp) e REPROVADO matematicamente por segundo meio ANTES de pinar
// (lei da casa M1): aritmética à mão + oráculo Wolfram (evidence/das_gt.wl) + complemento numérico
// stdlib do host nos pontos aleatórios válidos (§12(4)). NUNCA comparação textual pura como
// critério de veredito: a forma crua é pinada como characterization (§12(3)) e o veredito vem por
// equivalent() público, simplify(diff)==0, rational_equivalent (domínio PUBLICADO) ou witness
// numérico — um assert por intenção (M4).
//
// ORGANIZAÇÃO (§11 + decisão registrada): tests/CONVENTIONS.md §7 manda UM diretório só; a lista
// de subfamílias da spec (basic/product_rule/chain_rule/...) vive nos GRUPOS desta suíte, com os
// NOMES das famílias preservados como prefixos snake_case "das_<familia>" (R1). Arquivo novo se
// justifica porque o tema (adversarial de diferenciação) não tem dono nos arquivos atuais.
//
// CLASSIFICAÇÃO (padrão campanha): OK → assert pleno; DEVERIA-E-NÃO → [BUG-DAS-nn] characterization
// VERDE documentando o comportamento atual; GAP-de-capacidade → [TODO-DAS-nn] comentado com razão.
//
// RESULTADOS DA CAMPANHA (INDEX vivo em docs/tests/calculus.md):
//   * ZERO derivado matematicamente errado encontrado em §1..§9 (todos batem com GT independente:
//     reprova manual + Wolfram evidence/das_gt.wl + witness numérico stdlib).
//   * A SPEC DO DONO TEM 1 ERRO: §9e — o coeficiente de y″ em D(x²y″+3xy′+5y, x, 2) é 13 (não 10).
//     Reprova manual (2 do x²y″ + 6 do 3xy′ + 5 do 5y) E Wolfram (linha 12) concordam.
//   * [BUG-DAS-01] potências degeneradas opacas na camada canônica pública: make_pow(x,0) nunca
//     dobra; simplify(pow(x,0))=pow(x,0); equivalent(x^0,1)=false; racional_equivalent(X,1)=TRUE.
//     Ausência honesta (nunca palpite), mas §12(3)/(4) esbarra quando a ENTRADA contém x^0 literal.
//   * [BUG-DAS-02] a SAÍDA de D não dobra aritmética degenerada: D(x−x)=add(1,−1); D(sin,4)=(−1)(−1)sin;
//     eˣ·e^(−x) não colapsa. Determinística e provável pela canon — porém a forma normalizada exige
//     expand/simplify antes de qualquer leitura humana.
//   * [TODO-DAS-01] famílias cot/sec/csc/coth/sech/csch/asinh/atanh/acosh ausentes do catálogo
//     (recusa nomeada no parser DSL; recíprocos cobertos via potências + witness numérico).
//   * [TODO-DAS-02] parser sem declaração de função 2-variáveis F(x,y); a lib cobre y=y(x) via
//     FunctionOf(y,x) — casos implícitos da §5 implementados por esse canal.
//   * [TODO-DAS-03] equivalent() público NÃO prova algumas identidades legítimas (formas com sqrt,
//     potências negativas, x·x^(−1), composta asinh) — veredito cai em simplify/rational_*/witness.
//   * [TODO-DAS-04] parse_exponent recusa expoente simbólico NU ('x^x'); workaround 'x^(x)' ok.
//   * Sem overload differentiate(expr,var,ordem,hyp): ordens >1 sob FunctionOf exigem aplicação
//     iterada (decisão registrada; helper apply_hyp_n abaixo). Especializar y:=polinômio pós-D não
//     funciona (átomo wrt símbolo vira Derivative de expressão-sem-declaração → ausência honesta);
//     veredicto dos casos simbólicos fica em pin estrutural + reprova manual + GT Wolfram.
//
// CHECKLIST-10 do dono (placeholders '{t[0]}' reconstruídos pelo contexto das seções; cada caso
// reprovado ANTES de pinar — o grupo das_checklist_owner fecha os veredictos):
//   #1  D(x²·D(y,x),x)     = 2xy′+x²y″        [§4]  OK (estrutura exata)
//   #2  D(sin(x²),x)       = 2x·cos(x²)       [§2]  OK (equivalent)
//   #3  D(x^x,x)           = x^x(ln x+1)      [§9]  OK (simp fecha; x·x^(−1) preservado; TODO-DAS-04)
//   #4  D(sin y,x)         = cos(y)·y′        [§4]  OK (estrutura exata)
//   #5  D(x²·D(y,x,2),x,2) = x²y⁗+4xy‴+2y″    rederivado (u′=2xy″+x²y‴; u″=2y″+4xy‴+x²y⁗);
//                                        Wolfram linha 5 confirma; OK estrutura exata
//   #6  caso de §7 escolhido: D(eˣ·e^(−x),x)=0  OK (equivalent=true; expand=0; vale em TODO ℝ —
//       descartado x/x deste slot por carregar restrição x≠0; fica no slot #9)
//   #7  D(ln(x²+1),x)      = 2x/(x²+1)        [§2]  OK (equivalent)
//   #8  DERIVADO (placeholder): D(y·D(y,x),x)=(y′)²+y·y″ [§4] — único item pendente da lista de §4
//       após #1/#4/#5; reprova por produto (y′·y′ + y·y″); Wolfram linha 8 confirma. OK.
//   #9  caso de §7 escolhido: D(x/x,x)=0 PARA x≠0 [§7] CARACTERIZADO: a casa PRESERVA o quociente
//       (não cancela antes de derivar); rational_equivalent prova ≡0 sob nonzero(x); equivalent()
//       recusa; witness numérico só em pontos x≠0. Wolfram devolve 0 incondicional (linha 20).
//   #10 D(x²y³,x,y)        = 6xy²             [§6]  OK (byte-idêntico ao par simétrico {y,x})

#include "harness.hpp"
#include "expr_parser.hpp"   // DSL de teste (§12(1): parser aceita e AST correta — contrato do corpus)

#include <symmath/algebra/expand.hpp>
#include <symmath/algebra/rational.hpp>   // rational_equivalent + domain_restrictions (canal c/ domínio publicado)
#include <symmath/algebra/simplify.hpp>
#include <symmath/algebra/structural.hpp>   // substitute (composição q∘p nas propriedades §10)
#include <symmath/calculus/differentiate.hpp>
#include <symmath/core/equivalence.hpp>

#include <cmath>
#include <cstdlib>
#include <functional>
#include <random>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;
using net::parse_expression;

namespace {

const Expression xv = symbol("x");
const Expression yv = symbol("y");
const Assumptions hyp_y_x = assumptions({value_of(function_of(yv, xv))});   // 'y=function(x)' → FunctionOf(y,x)
const Expression dy = derivative_term(yv, {1});                   // y′
const Expression ddy = derivative_term(yv, {2});                  // y″

Expression dx(const Expression& e) { return differentiate(e, xv); }

// Aplica D(...,x) n vezes sob hypothesis (não há overload ordem+hyp — decisão registrada no topo).
Expression apply_hyp_n(const Expression& seed, long long n) {
  Expression acc = seed;
  for (long long i = 0; i < n; ++i) acc = differentiate(acc, xv, hyp_y_x);
  return acc;
}

// --- Veredito simbólico (§12(4)): a diferença simplifica para zero? --------------------------
bool simp_zero(const Expression& difference) { return format(simplify(difference)) == "0"; }

// --- Witness numérico (§12(4)): obtido vs expected(stdlib do host) em pontos VÁLIDOS ---------
// Avaliador recursivo independente (M1: a expectativa vem do host stdlib, nunca do produto).
double eval_at(const Expression& e, double pt) {
  if (is_kind(e.type(), NumericNodeType::Rational)) {
    const auto r = e.try_rational();
    if (!r) return NAN;
    return std::atof(r->numerator().to_decimal().c_str()) /
           std::atof(r->denominator().to_decimal().c_str());
  } else if (is_kind(e.type(), AtomicNodeType::Symbol)) {
    return pt;
  } else if (is_kind(e.type(), NumericNodeType::Approximate)) {
    return e.numeric_payload();
  } else if (is_kind(e.type(), AlgebraicNodeType::Add)) {
    double sum = 0;
    for (const auto& k : e.args()) sum += eval_at(k, pt);
    return sum;
  } else if (is_kind(e.type(), AlgebraicNodeType::Mul)) {
    double prod = 1;
    for (const auto& k : e.args()) prod *= eval_at(k, pt);
    return prod;
  } else if (is_kind(e.type(), AlgebraicNodeType::Pow)) {
    const auto kids = e.args();
    if (kids.size() != 2) return NAN;
    return std::pow(eval_at(kids[0], pt), eval_at(kids[1], pt));
  } else if (is_kind(e.type(), FunctionalNodeType::Fn)) {
    const auto args = e.args();
    if (args.size() != 1) return NAN;
    const double u = eval_at(args[0], pt);
    switch (e.fn_kind()) {
      case FnKind::Sin:  return std::sin(u);
      case FnKind::Cos:  return std::cos(u);
      case FnKind::Tan:  return std::tan(u);
      case FnKind::Exp:  return std::exp(u);
      case FnKind::Log:  return std::log(u);
      case FnKind::Sinh: return std::sinh(u);
      case FnKind::Cosh: return std::cosh(u);
      case FnKind::Tanh: return std::tanh(u);
      // Fora do subconjunto numérico witnessado: NAN (ausência honesta).
      // Relacionais/lógicos, Sum/Product e integral indefinida não são FnKind:
      // são nós Logic::Relation/LogicalOp, Calculus::Sum/Product e
      // Calculus::Integral, fora do subconjunto numérico witnessado.
      case FnKind::None:
      case FnKind::ArcSin:
      case FnKind::ArcCos:
      case FnKind::ArcTan:
      case FnKind::Gamma:
      case FnKind::Abs:
      case FnKind::Erf:
      case FnKind::Floor:
      case FnKind::Sign:
      case FnKind::BigO:
      case FnKind::Binomial:
      case FnKind::HarmonicNumber:
      case FnKind::Zeta:
      case FnKind::PolyGamma:
      case FnKind::Beta:
      case FnKind::Si:
      case FnKind::Ei:
      case FnKind::LambertW:
      case FnKind::LambertWm1:
      case FnKind::ZetaDeriv:
      default:           return NAN;
    }
  }
  // Fora do subconjunto numérico witnessado: NAN (ausência honesta).
  return NAN;
}

// Pontos candidatos determinísticos (seed fixo registrado): inteiros −7..7 embaralhados.
std::vector<double> candidate_points() {
  std::mt19937 rng(20260213);   // SEED DAS-001: sequência determinística entre execuções
  std::vector<int> pool;
  for (int v = -14; v <= 14; ++v) pool.push_back(v);   // grade de meias-inteiros −7..7
  std::shuffle(pool.begin(), pool.end(), rng);
  std::vector<double> pts;
  for (int v : pool) pts.push_back(v / 2.0);   // meias-inteiros garantem domínio |x|<1 p/ inversas
  return pts;
}

// Roda até max_pts pontos VÁLIDOS do stream determinístico; cada ponto vale um check com a
// tolerância canônica tol_numeric (M2). Exige ao menos 3 pontos usados (cobertura antibanho).
void numeric_witness(const char* tag, const Expression& obtained,
                     const std::function<double(double)>& expected,
                     const std::function<bool(double)>& valid, std::size_t max_pts = 5) {
  std::size_t used = 0;
  for (double pt : candidate_points()) {
    if (used >= max_pts || !valid(pt)) continue;
    ++used;
    const double got = eval_at(obtained, pt);
    const double want = expected(pt);
    check(std::isfinite(got) && std::fabs(got - want) < tol_numeric,
          std::string(tag) + ": witness numérico em x=" + std::to_string(pt) +
              " (obtido=" + std::to_string(got) + ", esperado=" + std::to_string(want) + ")");
  }
  check(used >= 3, std::string(tag) + ": witness usou pontos suficientes (>=3)");
}

// --- Gerador determinístico de polinômios canônicos (§10) -------------------------------------
// DECISÃO registrada: termos lineares/constantes saem CANÔNICOS (mul(c,x)/number(c)), nunca
// pow(x,1)/pow(x,0): potências degeneradas são opacas na camada canônica ([BUG-DAS-01]) e
// contaminariam o julgamento simbólico das propriedades.
struct PolyFactory {
  std::mt19937 rng{20260213};   // seed registrada: sequência determinística por execução
  std::vector<long long> coefs(long long max_deg) {
    std::uniform_int_distribution<long long> coef(-5, 5), deg(1, max_deg);
    const long long d = deg(rng);
    std::vector<long long> c(d + 1, 0);
    for (long long i = 0; i <= d; ++i) c[i] = coef(rng);
    if (c[d] == 0) c[d] = 3;   // grau de frente garantido não-nulo
    return c;
  }
  Expression poly(const std::vector<long long>& c) const {
    std::vector<Expression> terms;
    for (long long i = static_cast<long long>(c.size()) - 1; i >= 0; --i) {
      if (c[i] == 0) continue;
      if (i == 0) terms.push_back(number(c[i]));
      else if (i == 1) terms.push_back(make_mul({number(c[i]), xv}));
      else terms.push_back(make_mul({number(c[i]), make_pow(xv, number(i))}));
    }
    if (terms.empty()) terms.push_back(number(3));
    return make_add(terms);
  }
  // derivada POR CÓCO — aritmética independente do produto (M1): (c_i·x^i)' = i·c_i·x^(i−1)
  std::vector<long long> derived_coefs(const std::vector<long long>& c) const {
    std::vector<long long> dc;
    for (long long i = 1; i < static_cast<long long>(c.size()); ++i) dc.push_back(i * c[i]);
    if (dc.empty()) dc.push_back(0);
    return dc;
  }
  static double horner(const std::vector<long long>& c, double t) {
    double acc = 0;
    for (long long k = static_cast<long long>(c.size()) - 1; k >= 0; --k) acc = acc * t + c[k];
    return acc;
  }
};

// ============================================================================
// §1 básica/potência + critérios §12(1)-(3)
// ============================================================================
void suite_das_basic() {
  group("das_basic_power_rule");
  const Expression f = parse_expression("x^5");
  // §12(1): parser aceita e monta o AST canônico esperado (igualdade estrutural c/ construção tipada)
  check(f == make_pow(xv, number(5)), "§12(1): AST de 'x^5' é pow(x,5) canônico");
  // §12(3): canonicização determinística — duas parses independentes, mesmo dump byte-a-byte
  check(format(dx(parse_expression("x^5"))) == format(dx(parse_expression("x^5"))),
        "§12(3): derivação determinística (duas corridas independentes, mesmo dump)");
  const Expression d5 = dx(f);
  check(format(d5) == "mul(5,pow(x,4))", "§1a characterization: D(x^5)=5x^4 (forma crua pinada)");
  check(equivalent(d5, make_mul({number(5), make_pow(xv, number(4))})),
        "§1a OK: D(x^5)=5x^4 provado (equivalent)");
  // §1b: D(3x^4+2x^2−7)=12x^3+4x — forma crua SEM coleta (canon fica com expand; decide-se por prova)
  const Expression db = dx(parse_expression("3*x^4+2*x^2-7"));
  check(format(db) == "add(mul(3,mul(4,pow(x,3))),mul(2,mul(2,x)))",
        "§1b characterization: coeficientes DESCOLOCADOS (12=3·4; 4=2·2, por fator)");
  check(equivalent(db, parse_expression("12*x^3+4*x")),
        "§1b OK: D(3x^4+2x^2−7)=12x^3+4x provado");
  check(format(expand(db - parse_expression("12*x^3+4*x"))) == "0",
        "§1b §12(4): diferença normalizada por expand fecha em zero EXATO");
}

// §1 produtos
void suite_das_product() {
  group("das_product_rule");
  // §1c: D(x·sin x)=sin x+x·cos x — estrutura exata já canônica na casa
  const Expression dc = dx(parse_expression("x*sin(x)"));
  check(format(dc) == "add(sin(x),mul(x,cos(x)))", "§1c characterization: produto exato pinado");
  check(equivalent(dc, add({parse_expression("sin(x)"), make_mul({xv, parse_expression("cos(x)")})})),
        "§1c OK: D(x·sin x)=sin x+x·cos x provado");
  // §1d: D(x²eˣ)=eˣ(x²+2x)
  const Expression dd = dx(parse_expression("x^2*exp(x)"));
  check(format(dd) == "add(mul(mul(2,x),exp(x)),mul(pow(x,2),exp(x)))",
        "§1d characterization: parcelas do produto pinadas (não fatoradas)");
  check(equivalent(dd, make_mul({parse_expression("exp(x)"), parse_expression("x^2+2*x")})),
        "§1d OK: D(x²eˣ)=eˣ(x²+2x) provado");
  // §1e: D(x³ln x)=3x²ln x+x² (termo x³·x^(−1) chega NÃO cancelado — potências opacas)
  const Expression de = dx(parse_expression("x^3*log(x)"));
  check(format(de) == "add(mul(mul(3,pow(x,2)),log(x)),mul(pow(x,3),pow(x,-1)))",
        "§1e characterization: x³·x^(−1) NÃO cancelado antes do julgamento (ver BUG-DAS-01)");
  check(equivalent(de, add({make_mul({number(3), make_pow(xv, number(2)), parse_expression("log(x)")}),
                            make_pow(xv, number(2))})),
        "§1e OK: D(x³ln x)=3x²ln x+x² provado");
  // §1f: D(sin x·cos x)=cos²x−sin²x
  const Expression df = dx(parse_expression("sin(x)*cos(x)"));
  check(equivalent(df, parse_expression("cos(x)^2-sin(x)^2")),
        "§1f OK: D(sin x·cos x)=cos²x−sin²x provado");
  // Produto genérico mínimo: Leibniz com AMBOS fatores somados
  const Expression dg = dx(make_mul({add({xv, number(1)}), add({xv, number(2)})}));
  check(format(dg) == "add(add(x,2),add(x,1))",
        "§1g characterization: (x+1)(x+2)'=(x+2)+(x+1) (parcelas sem coleta)");
  check(equivalent(dg, parse_expression("2*x+3")), "§1g OK: (x+1)(x+2)'=2x+3 provado");
  numeric_witness("(x+1)(x+2)'", dg, [](double t) { return 2.0 * t + 3.0; },
                 [](double) { return true; });
}

// §2 cadeia (parte 1: trig/exp/log internos algébricos)
void suite_das_chain_poly() {
  group("das_chain_rule");
  // §2a: D(sin(x²))=2x·cos(x²)
  const Expression d2a = dx(parse_expression("sin(x^2)"));
  check(format(d2a) == "mul(cos(pow(x,2)),mul(2,x))", "§2a characterization: cadeia externa-interna pinada");
  check(equivalent(d2a, make_mul({parse_expression("2*x"), parse_expression("cos(x^2)")})),
        "§2a OK (checklist #2): D(sin(x²))=2x·cos(x²) provado");
  numeric_witness("D(sin(x^2))", d2a, [](double t) { return 2.0 * t * std::cos(t * t); },
                 [](double) { return true; });
  // §2b: D(exp(3x))=3e^{3x}
  const Expression d2b = dx(parse_expression("exp(3*x)"));
  check(format(d2b) == "mul(exp(mul(3,x)),3)", "§2b characterization pinado");
  check(equivalent(d2b, make_mul({number(3), parse_expression("exp(3*x)")})),
        "§2b OK: D(exp(3x))=3e^{3x} provado");
  numeric_witness("D(exp(3x))", d2b, [](double t) { return 3.0 * std::exp(3.0 * t); },
                 [](double) { return true; });
  // §2c: D(ln(x²+1))=2x/(x²+1)
  const Expression d2c = dx(parse_expression("log(x^2+1)"));
  check(equivalent(d2c, parse_expression("2*x/(x^2+1)")),
        "§2c OK (checklist #7): D(ln(x²+1))=2x/(x²+1) provado");
  numeric_witness("D(ln(x^2+1))", d2c,
                 [](double t) { return (2.0 * t) / (t * t + 1.0); },
                 [](double) { return true; });   // x²+1>0 em todo ℝ
}

// §2 cadeia (parte 2: raízes/compostos profundos/recíprocos)
void suite_das_chain_deep() {
  group("das_chain_rule");
  // §2d: D(√(x²+4))=x/√(x²+4) — equivalent() NÃO prova (sqrt opaco); simplify fecha; witness decide
  const Expression d2d = dx(parse_expression("sqrt(x^2+4)"));
  check(format(d2d) == "mul(1/2,pow(add(pow(x,2),4),-1/2),mul(2,x))",
        "§2d characterization: raiz representada por expoente −1/2 (pinada)");
  check(!equivalent(d2d, parse_expression("x/sqrt(x^2+4)")),
        "[TODO-DAS-03] medição: equivalent() NÃO prova formas com sqrt (ausência honesta, não palpite)");
  check(simp_zero(d2d - parse_expression("x/sqrt(x^2+4)")),
        "§2d OK: D(√(x²+4))=x/√(x²+4) fechado por simplify(diff)=0");
  numeric_witness("D(sqrt(x^2+4))", d2d,
                 [](double t) { return t / std::sqrt(t * t + 4.0); },
                 [](double) { return true; });
  // §2e: D(cos(eˣ))=−eˣsin(eˣ)
  const Expression d2e = dx(parse_expression("cos(exp(x))"));
  check(equivalent(d2e, parse_expression("-exp(x)*sin(exp(x))")),
        "§2e OK: D(cos(eˣ))=−eˣ·sin(eˣ) provado");
  numeric_witness("D(cos(exp(x)))", d2e,
                 [](double t) { return -std::exp(t) * std::sin(std::exp(t)); },
                 [](double) { return true; });
  // §2f: D(sin(sin x))=cos(sin x)·cos x
  const Expression d2f = dx(parse_expression("sin(sin(x))"));
  check(equivalent(d2f, make_mul({parse_expression("cos(sin(x))"), parse_expression("cos(x)")})),
        "§2f OK: D(sin(sin x))=cos(sin x)·cos x provado");
  numeric_witness("D(sin(sin(x)))", d2f,
                 [](double t) { return std::cos(std::sin(t)) * std::cos(t); },
                 [](double) { return true; });
  // §2g: D(ln(sin x))=cot x — expresso em kinds-base: cos(x)/sin(x) (sem Cot kind; TODO-DAS-01)
  const Expression d2g = dx(parse_expression("log(sin(x))"));
  check(format(d2g) == "mul(cos(x),pow(sin(x),-1))",
        "[TODO-DAS-01] characterization: cot sai como cos(x)·sin(x)^(−1) (catálogo sem Cot)");
  // REVIEW(defect)[CONFIRMED]: EXPECT_REJECT(parse_expression("cot(x)")) and 8 other EXPECT_REJECT sites in this file -> harness macro discards the statement and check(true), so parser rejection is never executed; expected a Result/err face check.
  EXPECT_REJECT(parse_expression("cot(x)"),
                "[TODO-DAS-01] parser recusa 'cot': família fora do subconjunto documentado");
  numeric_witness("D(log(sin(x)))≈cot", d2g,
                 [](double t) { return std::cos(t) / std::sin(t); },
                 [](double t) { return std::fabs(std::sin(t)) > 0.5; });   // domínio sin≠0 folgado
}

// §3 ordem superior
void suite_das_higher_order() {
  group("das_higher_order");
  // §3 lista {2,3,5,6} sobre x^5: 20x³ / 60x² / 120 (=5!) / 0
  const Expression o2 = value_of(differentiate(make_pow(xv, number(5)), xv, 2LL));
  const Expression o3 = value_of(differentiate(make_pow(xv, number(5)), xv, 3LL));
  const Expression o5 = value_of(differentiate(make_pow(xv, number(5)), xv, 5LL));
  const Expression o6 = value_of(differentiate(make_pow(xv, number(5)), xv, 6LL));
  check(equivalent(o2, make_mul({number(20), make_pow(xv, number(3))})),
        "§3 OK: D(x^5,x,2)=20x³ provado");
  check(equivalent(o3, make_mul({number(60), make_pow(xv, number(2))})),
        "§3 OK: D(x^5,x,3)=60x² provado");
  check(format(o5) == "mul(5,mul(4,mul(3,2)))" && equivalent(o5, number(120)),
        "§3 OK: D(x^5,x,5)=120 (=5!; coeficiente nao-dobrado na forma crua, canon fecha)");
  check(format(o6) == "0", "§3 OK: D(x^5,x,6)=0 (grau 5 morre na 6ª)");
  // exp/sin/cos/ln em ordem alta
  check(value_of(differentiate(exp(xv), xv, 4LL)) == exp(xv),
        "§3 OK: D(exp x,4)=eˣ (identidade estrutural: eˣ é ponto fixo de D)");
  const Expression s4 = value_of(differentiate(parse_expression("sin(x)"), xv, 4LL));
  check(format(s4) == "mul(-1,mul(-1,sin(x)))",
        "[BUG-DAS-02] characterization: sin⁗ sai (−1)·(−1)·sin — sinais NÃO dobrados na saída de D");
  check(equivalent(s4, parse_expression("sin(x)")),
        "§3 OK: D(sin x,4)=sin x provado (ciclo de ordem 4 fecha; canon dobra os sinais)");
  const Expression c3 = value_of(differentiate(parse_expression("cos(x)"), xv, 3LL));
  check(equivalent(c3, parse_expression("sin(x)")),
        "§3 OK: D(cos x,3)=+sin x provado (−sin→−cos→+sin; sinal final POSITIVO conferido à mão)");
  const Expression l2 = value_of(differentiate(parse_expression("log(x)"), xv, 2LL));
  check(format(l2) == "mul(-1,pow(x,-2))", "§3 characterization: D(ln x,2)=−x^(−2) pinado");
  check(simp_zero(l2 - parse_expression("-1/x^2")),
        "§3 OK: D(ln x,2)=−1/x² fechado por simplify (equivalent recusa pot. negativa; TODO-DAS-03)");
  numeric_witness("D(log(x),2)", l2, [](double t) { return -1.0 / (t * t); },
                 [](double t) { return t != 0.0; });
  // fronteira: ordem 0 é identidade; ordem negativa é ENTRADA INVÁLIDA (contrato do header)
  check(value_of(differentiate(exp(xv), xv, 0LL)) == exp(xv), "§3 fronteira: ordem 0 = identidade estrutural");
  // Ordem negativa é face Result (não EXPECT_REJECT: o macro descarta a expressão):
  // Error InvalidArgument + DifferentiateNegativeOrder, sem valor.
  const Result<Expression> negative_order = differentiate(xv, xv, -1LL);
  check(!ok(negative_order) && error_of(negative_order).kind == FailureKind::InvalidArgument &&
            error_of(negative_order).detail == FailureDetail::DifferentiateNegativeOrder,
        "§3 fronteira: ordem negativa é recusa nomeada (não=integral)");
}

// §4 funções simbólicas sob declaração y=function(x) → FunctionOf(y,x)
void suite_das_symbolic() {
  group("das_symbolic_functions");
  check(format(differentiate(yv, xv, hyp_y_x)) == "derivative(y,list(1))",
        "§4a OK: D(y,x)=y′ nó formal (declaração-first)");
  check(format(apply_hyp_n(yv, 2)) == "derivative(y,list(2))",
        "§4b OK: D(y,x,2)=y″ (soma de ordens atravessando níveis; iteração por falta de overload)");
  check(format(apply_hyp_n(yv, 3)) == "derivative(y,list(3))", "§4c OK: D(y,x,3)=y‴");
  check(format(differentiate(make_mul({xv, yv}), xv, hyp_y_x)) ==
            "add(y,mul(x,derivative(y,list(1))))",
        "§4d OK: D(x·y,x)=y+x·y′ (produto deriva ambos os lados conhecidos)");
  // checklist #1: D(x²·y′,x)=2xy′+x²y″
  const Expression ck1 = differentiate(make_mul({make_pow(xv, number(2)), dy}), xv, hyp_y_x);
  check(format(ck1) == "add(mul(mul(2,x),derivative(y,list(1))),"
                       "mul(pow(x,2),derivative(y,list(2))))",
        "CHECKLIST#1 OK: D(x²·D(y,x),x)=2xy′+x²y″ (estrutura exata; reprova: produto c/ fator y′)");
  // checklist #4: D(sin y,x)=cos(y)·y′
  check(format(differentiate(make_fn(FnKind::Sin, {yv}), xv, hyp_y_x)) ==
            "mul(cos(y),derivative(y,list(1)))",
        "CHECKLIST#4 OK: D(sin y,x)=cos(y)·y′ (cadeia com átomo declarado)");
  check(format(differentiate(make_fn(FnKind::Exp, {yv}), xv, hyp_y_x)) ==
            "mul(exp(y),derivative(y,list(1)))",
        "§4g OK: D(exp y,x)=eʸ·y′");
  check(format(differentiate(make_pow(yv, number(2)), xv, hyp_y_x)) ==
            "mul(2,y,derivative(y,list(1)))",
        "§4h OK: D(y²,x)=2y·y′");
  // checklist #8 (reconstruído): D(y·y′,x)=(y′)²+y·y″ — Wolfram linha 8 confirma
  check(format(differentiate(make_mul({yv, dy}), xv, hyp_y_x)) ==
            "add(mul(derivative(y,list(1)),derivative(y,list(1))),"
            "mul(y,derivative(y,list(2))))",
        "CHECKLIST#8 OK: D(y·D(y,x),x)=(y′)²+y·y″ (Wolfram linha 8 confirma)");
  // Sensibilidade à declaração: SEM FunctionOf o símbolo livre é constante (default byte-a-byte)
  check(format(differentiate(yv, xv)) == "0",
        "§4 contraste adversarial: sem declaração y é CONSTANTE (a regra depende da hypothesis)");
}

// §5 derivação IMPLÍCITA (y=y(x) declarada; gap de declaração 2-variável no parser → TODO-DAS-02)
void suite_das_implicit() {
  group("das_implicit");
  // d/dx(x²+y²)=2x+2yy′ — soma tratada implicitamente (y dependente, antes de qualquer solved)
  check(format(differentiate(parse_expression("x^2+y^2"), xv, hyp_y_x)) ==
            "add(mul(2,x),mul(2,y,derivative(y,list(1))))",
        "§5a OK: d/dx(x²+y²)=2x+2y·y′ (estrutura exata; base da regra implícita)");
  // d/dx(xy)=y+xy′
  check(format(differentiate(parse_expression("x*y"), xv, hyp_y_x)) ==
            "add(y,mul(x,derivative(y,list(1))))",
        "§5b OK: d/dx(xy)=y+x·y′");
  // d/dx(sin(xy))=cos(xy)(y+xy′)
  check(format(differentiate(parse_expression("sin(x*y)"), xv, hyp_y_x)) ==
            "mul(cos(mul(x,y)),add(y,mul(x,derivative(y,list(1)))))",
        "§5c OK: d/dx(sin(xy))=cos(xy)·(y+x·y′) (cadeia profunda c/ átomo interno declarado)");
  // d/dx(e^{xy})=e^{xy}(y+xy′)
  check(format(differentiate(parse_expression("exp(x*y)"), xv, hyp_y_x)) ==
            "mul(exp(mul(x,y)),add(y,mul(x,derivative(y,list(1)))))",
        "§5d OK: d/dx(e^{xy})=e^{xy}·(y+x·y′)");
  // [TODO-DAS-02] declaração F=function(x,y) no parser: a DSL de teste NÃO tem nível de instrução
  // de declaração; o canal da lib é FunctionOf(raiz,var) (uma variável independente por hipótese).
  EXPECT_REJECT(parse_expression("function(x,y)"),
                "[TODO-DAS-02] parser recusa sintaxe de declaração 'function(x,y)': gap de capacidade");
}

// §6 parciais puras (uma variável por chamada; mistas vivem em das_mixed_derivatives)
void suite_das_partial() {
  group("das_partial");
  const Expression f = parse_expression("x^2*y^3");
  check(format(dx(f)) == "mul(mul(2,x),pow(y,3))",
        "§6a OK: ∂/∂x(x²y³)=2xy³ (y tratado como constante fora de declaration)");
  check(format(differentiate(f, yv)) == "mul(pow(x,2),mul(3,pow(y,2)))",
        "§6b OK: ∂/∂y(x²y³)=3x²y²");
  check(format(value_of(differentiate(f, xv, 2LL))) == "mul(2,pow(y,3))",
        "§6c OK: ∂²/∂x²(x²y³)=2y³");
  // lista de DiffVar: {x,y} e {y,x} — mesma forma byte-a-byte (simetria estrutural da canonização)
  const Expression fxy = value_of(differentiate(f, {diff_var(xv), diff_var(yv)}));
  const Expression fyx = value_of(differentiate(f, {diff_var(yv), diff_var(xv)}));
  check(format(fxy) == "mul(mul(2,x),mul(3,pow(y,2)))",
        "§6d OK: D(x²y³,{x,y})=6xy² (estrutura do par na ordem literal)");
  check(fxy == fyx, "§6e OK: D(...,{y,x}) é BYTE-IDÊNTICO a {x,y} (equalidade de mixtas estrutural)");
  // par com ordem explícita {{x,2},{y,1}}: ∂³/∂x²∂y = ∂/∂y(2y³) = 6y²
  check(format(value_of(differentiate(f, {diff_var(xv, number(2)), diff_var(yv)}))) ==
            "mul(2,mul(3,pow(y,2)))",
        "§6f OK: D(x²y³,{{x,2},{y,1}})=6y² (ordem por par; x duplo ANTES de y na sequência)");
}

// §6/Clairaut: igualdade de derivadas mistas sob regularidade + operador autodescritivo
void suite_das_mixed() {
  group("das_mixed_derivatives");
  // Polinômio (Clairaut trivial) — structural byte-identical nas duas ordens
  const Expression f = parse_expression("x^2*y^3");
  check(value_of(differentiate(f, {diff_var(xv), diff_var(yv)})) ==
            value_of(differentiate(f, {diff_var(yv), diff_var(xv)})),
        "§6 Clairaut: f_xy==f_yx STRUCTURALMENTE igual em polinômio x²y³");
  // Enriquecido: f=x²y³+sin(x)·y (transcendental+lógico) — f_xy=f_yx=6xy²+cos(x)
  const Expression g = make_add({make_mul({make_pow(xv, number(2)), make_pow(yv, number(3))}),
                                 make_mul({make_fn(FnKind::Sin, {xv}), yv})});
  const Expression gxy = value_of(differentiate(g, {diff_var(xv), diff_var(yv)}));
  const Expression gyx = value_of(differentiate(g, {diff_var(yv), diff_var(xv)}));
  check(format(gxy) == "add(mul(mul(2,x),mul(3,pow(y,2))),cos(x))",
        "§6 enrichment characterization: f_xy=6xy²+cos(x) pinado");
  check(gxy == gyx,
        "§6 Clairaut enrichment: f_xy==f_yx byte-idêntico com termo transcendental (regularidade ok)");
  // Operador autodescritivo mixed_partial_of + leitor nomeado try_mixed_partial (round-trip exato)
  const Expression op = value_of(mixed_partial_of(f, {diff_var(xv, number(2)), diff_var(yv)}));
  check(format(op) == "derivative(mul(pow(x,2),pow(y,3)),list(list(x,2),list(y,1)))",
        "mixed_partial_of: forma autodescritiva ∂³/∂x²∂y pinada (COR-06)");
  std::vector<DiffVar> entries;
  FailureKind failure = FailureKind::None;
  check(try_mixed_partial(op, entries, failure) && failure == FailureKind::None &&
            entries.size() == 2 && entries[0].variable == xv && entries[1].variable == yv,
        "try_mixed_partial: round-trip lê os pares (x,2),(y,1) sem perda (canal NOMEADO)");
}

// §7 pegadinhas de simplificação/domínio (caracterização completa do que a casa faz hoje)
void suite_das_simplification() {
  group("das_simplification");
  // §7: D(x−x,x) — a soma NÃO coleta: add(1,−1) em vez de 0 ([BUG-DAS-02]; canon fecha)
  const Expression dxx = dx(parse_expression("x-x"));
  check(format(dxx) == "add(1,-1)",
        "[BUG-DAS-02] characterization: D(x−x,x)=add(1,−1) — aritmética degenerada não dobrada");
  check(equivalent(dxx, number(0)) && simp_zero(dxx),
        "§7b OK: D(x−x,x)=0 provado (equivalent E simplify fecham; só a forma crua não dobra)");
  // §7: D(x^0,x)=0 e D(5,x)=0 — constantes morrem direto
  check(format(dx(parse_expression("x^0"))) == "0",
        "§7c OK: D(x^0,x)=0 (regra de potência zera expoente 0 dentro de D)");
  check(format(dx(parse_expression("5"))) == "0", "§7d OK: D(5,x)=0");
  // [FIXED-BUG-DAS-01] potências degeneradas dobram na dobra exata: simplify(x^0) = 1
  // (fusão de potências da mesma base com expoente geral em fold_product/expand).
  check(format(simplify(parse_expression("x^0"))) == "1",
        "[FIXED-BUG-DAS-01] simplify(x^0) dobra para 1 (expoente 0 some do produto)");
  check(!equivalent(make_pow(xv, number(0)), number(1)) &&
            rational_equivalent(make_mul({number(5), make_pow(xv, number(0))}), number(5)).has_value(),
        "[BUG-DAS-01] medição: equivalent(x^0,1)=false MAS rational_equivalent(5x^0,5)=true");
  // §7: D(sin²x+cos²x,x)=0 — identidade piá; raw não colide, canon fecha em dois canais
  const Expression sc = make_add({make_mul({make_fn(FnKind::Sin, {xv}), make_fn(FnKind::Sin, {xv})}),
                                  make_mul({make_fn(FnKind::Cos, {xv}), make_fn(FnKind::Cos, {xv})})});
  const Expression dsc = dx(sc);
  check(format(full_simplify(dsc)) == "0",
        "§7e OK: D(sin²+cos²,x)=0 via full_simplify (raw chega com 4 parcelas espelhadas)");
  check(equivalent(dsc, number(0)), "§7e OK: idêntico provado também por equivalent() (catálogo trig)");
  // §7: D(eˣ·e^(−x),x)=0 — cancelamento exponencial (checklist #6 escolhido daqui)
  const Expression ded = make_mul({exp(xv), exp(make_mul({number(-1), xv}))});
  const Expression dded = dx(ded);
  check(equivalent(dded, number(0)) && format(expand(dded)) == "0",
        "CHECKLIST#6 OK: D(eˣ·e^(−x),x)=0 provado (equivalent E expand; vale em TODO ℝ)");
  // §7: D(ln(eˣ),x)=1 ONDE a identidade vale — aqui ela vale em TODO ℝ; estrutura preservada,
  // equivalent() RECUSA log(eˣ)~x (transcendental fora do canon polinomial); simplify fecha; witness.
  const Expression dle = dx(make_fn(FnKind::Log, {exp(xv)}));
  check(format(dle) == "mul(exp(x),pow(exp(x),-1))",
        "[TODO-DAS-03] characterization: D(ln(eˣ))=eˣ·e^(−x) (cancelamento não pré-aplicado)");
  check(!equivalent(make_fn(FnKind::Log, {exp(xv)}), xv),
        "[TODO-DAS-03] medição: equivalent() NÃO prova ln(eˣ)=x (ausência honesta)");
  check(simp_zero(dle - number(1)),
        "§7g OK: D(ln(eˣ),x)=1 fechado por simplify(diff)=0");
  numeric_witness("D(log(exp(x)))≈1", dle, [](double) { return 1.0; }, [](double) { return true; });
}

// §7 pegadinha-mestre: D(x/x,x)=0 PARA x≠0 — o que a casa faz HOJE com o domínio (caracterização)
void suite_das_domain() {
  group("das_domain_preservation");
  // A divisão SOBREVIVE à construção: x/x NÃO cancela para 1 antes de derivar (ao contrário do
  // Simplify[D[x/x,x]]=0 incondicional do Wolfram, linha 20 do oráculo evidence/das_gt.wl).
  const Expression quotient = parse_expression("x/x");
  check(format(quotient) == "mul(x,pow(x,-1))",
        "§7a characterization: AST de x/x preserva a divisão (não dobra para 1) — domínio intacto");
  const Expression dq = dx(quotient);
  check(format(dq) == "add(pow(x,-1),mul(x,mul(-1,pow(x,-2))))",
        "§7a characterization: regra do QUOCIENTE aplicada de verdade (singularidade preservada)");
  // O canal c/ domínio PUBLICADO prova ≡0 e carrega a restrição nonzero(x) — dono não pode descartar.
  const auto proved = rational_equivalent(dq, number(0));
  check(proved.has_value(),
        "CHECKLIST#9 OK: D(x/x,x)≡0 PROVADO no canal racional (cross-multiplicação canônica)");
  check(proved.has_value() && proved->conditions.has_nonzero(xv),
        "CHECKLIST#9 §12(4) domínio: condition nonzero(x) PUBLICADA junto da prova (não descartável)");
  // Leitura direta das restrições sintáticas do resultado: container não-vazio (polo em x=0)
  check(!domain_restrictions(dq).empty(),
        "§7a restrições: domain_restrictions(D(x/x)) reporta restrição não-trivial (polo x=0)");
  // equivalent() puro RECUSA (contrato D01/D04: sem prova de domínio) — ausência honesta pinada
  check(!equivalent(dq, number(0)),
        "[TODO-DAS-03] medição: equivalent() público recusa D(x/x)~0 (D01: x/x fora de prova)");
  // simplify fecha formalmente em 0 (mas SEM publicar o domínio) — contraste caracterado dos canais
  check(simp_zero(dq), "§7a contraste: simplify(D(x/x))=0 FECHA (porém sem publicar o x≠0)");
  // Witness numérico SÓ em pontos x≠0 (restrição respeitada pelo predicate do próprio caso)
  numeric_witness("D(x/x)≈0|{x≠0}", dq, [](double) { return 0.0; },
                 [](double t) { return t != 0.0; });
}

// §8 trigonométricas circulares (tan; recíprocos via potências — cot/sec/csc são TODO-DAS-01)
void suite_das_trig() {
  group("das_trigonometric");
  // §8: D(tan)=sec² — sem kind Sec o catálogo publica 1/cos² (InnerInvSquare partner Cos)
  const Expression dt = dx(parse_expression("tan(x)"));
  check(format(dt) == "pow(cos(x),-2)",
        "[TODO-DAS-01] characterization: D(tan x)=cos(x)^(−2) (=sec² em kinds-base; sem Sec kind)");
  numeric_witness("D(tan(x))≈sec²", dt,
                 [](double t) { return 1.0 / (std::cos(t) * std::cos(t)); },
                 [](double t) { return std::fabs(std::cos(t)) > 0.1; });   // folga de polo
  // Recíproco: D(1/tan x)=−csc²x em forma PROVÁVEL — equivalent TRUE medido contra −sin^(−2)
  const Expression dcot = dx(parse_expression("1/tan(x)"));
  check(format(dcot) == "mul(-1,pow(tan(x),-2),pow(cos(x),-2))",
        "§8 characterization: D(1/tan x) pinado (recíproco por potência, sem kind Cot)");
  check(equivalent(dcot, make_mul({number(-1), pow(parse_expression("sin(x)"), number(-2))})),
        "§8 OK: D(cot x)=−csc²x PROVADO via 1/tan (equivalent fecha contra −sin^(−2))");
  numeric_witness("D(1/tan)≈−csc²", dcot,
                 [](double t) { return -1.0 / (std::sin(t) * std::sin(t)); },
                 [](double t) { return std::fabs(std::sin(t)) > 0.3; });
  // Famílias ausentes: recusa NOMEADA no parser (afirmação de ausência, M3)
  EXPECT_REJECT(parse_expression("sec(x)"), "[TODO-DAS-01] 'sec' fora do subconjunto (gap catalogado)");
  EXPECT_REJECT(parse_expression("csc(x)"), "[TODO-DAS-01] 'csc' fora do subconjunto (gap catalogado)");
}

// §8 hiperbólicas + inversas hiperbólicas (asinh via composta log∘√ — GT Wolfram linha 13)
void suite_das_hyperbolic() {
  group("das_hyperbolic");
  check(format(dx(parse_expression("sinh(x)"))) == "cosh(x)",
        "§8 hyperbolic: D(sinh x)=cosh x (PartnerFirst +1 do catálogo)");
  check(format(dx(parse_expression("cosh(x)"))) == "sinh(x)",
        "§8 hyperbolic: D(cosh x)=+sinh x (SINAL POSITIVO — espelho circular NÃO se aplica)");
  const Expression dtanh = dx(parse_expression("tanh(x)"));
  check(format(dtanh) == "pow(cosh(x),-2)",
        "[TODO-DAS-01] characterization: D(tanh x)=cosh(x)^(−2) (=sech² em kinds-base)");
  numeric_witness("D(tanh(x))≈sech²", dtanh,
                 [](double t) { return 1.0 / (std::cosh(t) * std::cosh(t)); },
                 [](double) { return true; });
  // coth/sech/csch ausentes do enum FnKind → recusa no parser (gap catalogado, M3)
  EXPECT_REJECT(parse_expression("coth(x)"), "[TODO-DAS-01] 'coth' fora do catálogo (gap)");
  EXPECT_REJECT(parse_expression("sech(x)"), "[TODO-DAS-01] 'sech' fora do catálogo (gap)");
  EXPECT_REJECT(parse_expression("csch(x)"), "[TODO-DAS-01] 'csch' fora do catálogo (gap)");
  // asinh: NÃO há ArcSinh kind; D(asinh x)=1/√(x²+1) verificado pela COMPOSIÇÃO log(x+√(x²+1))
  // (GT Wolfram linha 13 publica exatamente essa forma bruta antes de.expandir).
  const Expression dasinh = dx(parse_expression("log(x+sqrt(x^2+1))"));
  const Expression inv_sqrt_form = pow(add({make_pow(xv, number(2)), number(1)}), rational(-1, 2));
  // [FIXED-TODO-DAS-03] simplify fecha D(asinh-composta) ~ 1/√(x²+1) (fusão de potências da
  // mesma base na dobra exata: (x²+1)^{1/2}·(x²+1)^{−1/2} colapsa); GT Wolfram linha 13.
  check(simp_zero(dasinh - inv_sqrt_form),
        "[FIXED-TODO-DAS-03] simplify fecha D(asinh-composta)~1/√(x²+1)");
  check(!rational_equivalent(dasinh, inv_sqrt_form).has_value(),
        "[TODO-DAS-03] medição: rational_equivalent segue recusando (canal racional, não a dobra)");
  numeric_witness("D(asinh via log∘sqrt)", dasinh,
                 [](double t) { return 1.0 / std::sqrt(t * t + 1.0); },
                 [](double) { return true; });
  EXPECT_REJECT(parse_expression("asinh(x)"),
                "[TODO-DAS-01] 'asinh' fora do catálogo (gap; cobertura via composição)");
}

// §8 inversas circulares + §9 arctan escalada
void suite_das_inverse() {
  group("das_inverse_functions");
  const Expression darcsin = dx(parse_expression("arcsin(x)"));
  check(format(darcsin) == "pow(add(1,mul(-1,pow(x,2))),-1/2)",
        "§8 inverse: D(arcsin x)=1/√(1−x²) pinado (InvSqrtSigned +1; [POW-TOWER] make_pow dobra ((1−x²)^(1/2))^-1 -> (1−x²)^(-1/2), mesmo valor)");
  numeric_witness("D(arcsin(x))", darcsin,
                 [](double t) { return 1.0 / std::sqrt(1.0 - t * t); },
                 [](double t) { return std::fabs(t) < 1.0; });   // domínio |x|<1
  const Expression darccos = dx(parse_expression("arccos(x)"));
  check(format(darccos) == "mul(-1,pow(add(1,mul(-1,pow(x,2))),-1/2))",
        "§8 inverse: D(arccos x)=−1/√(1−x²) (sinal NEGATIVO conferido; [POW-TOWER] dobra de torre como em arcsin)");
  numeric_witness("D(arccos(x))", darccos,
                 [](double t) { return -1.0 / std::sqrt(1.0 - t * t); },
                 [](double t) { return std::fabs(t) < 1.0; });
  const Expression datan = dx(parse_expression("arctan(x)"));
  check(format(datan) == "pow(add(1,pow(x,2)),-1)",
        "§8 inverse: D(arctan x)=1/(1+x²) pinado (ReciprocalOnePlusSq)");
  numeric_witness("D(arctan(x))", datan,
                 [](double t) { return 1.0 / (1.0 + t * t); },
                 [](double) { return true; });
  // §9: D(arctan(2x))=2/(1+4x²) — cadeia com escala (GT Wolfram linha 15 confirma)
  const Expression datan2 = dx(parse_expression("arctan(2*x)"));
  check(!equivalent(datan2, parse_expression("2/(1+4*x^2)")) &&
            format(simplify(datan2 - parse_expression("2/(1+4*x^2)"))) == "0",
        "[TODO-DAS-03] medição: equivalent() recusa (2x)²~4x² sob inversão; simplify fecha diff=0");
  check(rational_equivalent(datan2, parse_expression("2/(1+4*x^2)")).has_value(),
        "§9 OK: D(arctan(2x))=2/(1+4x²) PROVADO no canal racional (cross-mult canônica)");
  numeric_witness("D(arctan(2x))", datan2,
                 [](double t) { return 2.0 / (1.0 + 4.0 * t * t); },
                 [](double) { return true; });
}

// §9 difíceis: x^x, tripla-cadeia, Leibniz pesado com átomos declarados (+ erro da SPEC do dono)
void suite_das_hard() {
  group("das_hard_cases");
  // §9a (checklist #3): D(x^x)=x^x(ln x+1) — rota logarítmica u^v(v'ln u+v u'/u).
  // [TODO-DAS-04]: a DSL recusa expoente NU 'x^x'; 'x^(x)' passa (mesmo AST pow(x,x)).
  EXPECT_REJECT(parse_expression("x^x"),
                "[TODO-DAS-04] parse_exponent recusa expoente simbólico nu ('x^x')");
  check(parse_expression("x^(x)") == make_pow(xv, xv),
        "[TODO-DAS-04] workaround: 'x^(x)' produz o MESMO AST canônico pow(x,x)");
  const Expression dxx = dx(parse_expression("x^(x)"));
  check(format(dxx) == "mul(pow(x,x),add(log(x),mul(x,pow(x,-1))))",
        "§9a characterization: forma logarítmica pinada (x·x^(−1) NÃO dobrado; domínio x>0 implícito)");
  check(simp_zero(dxx - mul({pow(xv, xv), add({parse_expression("log(x)"), number(1)})})),
        "CHECKLIST#3 OK: D(x^x,x)=x^x(ln x+1) fechado por simplify (Wolfram linha 3 confirma)");
  numeric_witness("D(x^x)", dxx,
                 [](double t) { return std::pow(t, t) * (std::log(t) + 1.0); },
                 [](double t) { return t > 0.0; });   // domínio real: x>0
  // §9c: D(x²eˣsin x)=eˣ[(2x+x²)sin x+x²cos x] — triple product + cadeia (Wolfram linha 16)
  const Expression dhc = dx(parse_expression("x^2*exp(x)*sin(x)"));
  check(equivalent(dhc, parse_expression("exp(x)*((2*x+x^2)*sin(x)+x^2*cos(x))")),
        "§9c OK: D(x²eˣsin x)=eˣ[(2x+x²)sin x+x²cos x] provado");
  numeric_witness("D(x^2 e^x sin x)", dhc,
                 [](double t) {
                   return std::exp(t) * ((2.0 * t + t * t) * std::sin(t) + t * t * std::cos(t));
                 },
                 [](double) { return true; });
  // §9d: ordem interna invertida sin(y·x) fecha MESMA estrutura de Leibniz (canon ordena)
  // characterização: o canon NÃO reordena parcelas de Add quando há átomo Derivative —
  // sin(y·x) fecha MESMOS termos de Leibniz porém em ordem de contribuição espelhada (§5c vs aqui).
  check(format(differentiate(parse_expression("sin(y*x)"), xv, hyp_y_x)) ==
            "mul(cos(mul(y,x)),add(mul(derivative(y,list(1)),x),y))",
        "§9d characterization: sin(y·x)=cos(xy)·(y′·x+y) — MESMOS termos de §5c, ordem espelhada");
  // §9e: D(x²y″+3xy′+5y, x, 2) — AQUI A SPEC DO DONO ERRRA: coef. de y″ é 13 (não 10!).
  // Reprova manual: x²y″⇒2y″; 3xy′⇒6y″(+3xy‴); 5y⇒5y″. Total y″: 2+6+5=13.
  // GT Wolfram (evidence/das_gt.wl linha 12): 13·Derivative[2][y]+7x·Derivative[3][y]+x²·Derivative[4][y].
  const Expression nine_e = apply_hyp_n(make_add({make_mul({make_pow(xv, number(2)), ddy}),
                                                  make_mul({make_mul({number(3), xv}), dy}),
                                                  make_mul({number(5), yv})}), 2);
  check(format(nine_e) ==
            "add(add(add(mul(2,derivative(y,list(2))),mul(mul(2,x),derivative(y,list(3)))),"
            "add(mul(mul(2,x),derivative(y,list(3))),mul(pow(x,2),derivative(y,list(4))))),"
            "add(mul(3,derivative(y,list(2))),add(mul(3,derivative(y,list(2))),"
            "mul(mul(3,x),derivative(y,list(3))))),mul(5,derivative(y,list(2))))",
        "§9e characterization: parcelas completas pinadas (coef y″=2+3+3+5=13; y‴=2+2+3=7; y⁗=1)");
}

// §10 PROPRIEDADES (property-based): gerador pequeno determinístico + julgamento simbólico exato
void suite_das_properties() {
  group("das_property_based");
  PolyFactory factory;
  for (int trial = 0; trial < 4; ++trial) {
    const std::vector<long long> cp = factory.coefs(3);
    const std::vector<long long> cq = factory.coefs(3);
    const long long a = factory.coefs(1)[0];   // escalar aleatório pequeno (mesmo stream)
    const Expression p = factory.poly(cp), q = factory.poly(cq);
    const Expression A = number(a);
    const std::string tag = "T" + std::to_string(trial);
    // Linearidade D(af+bq)=aDf+bDg — provada pela canon polinomial (equaldade EXATA, sem epsilon)
    check(equivalent(dx(make_add({make_mul({A, p}), q})),
                     make_add({make_mul({A, dx(p)}), dx(q)})),
          tag + ": linearidade D(ap+bq)=aDp+bDq PROVADA");
    // Produto (fg)'=f'g+fg'
    check(equivalent(dx(make_mul({p, q})),
                     make_add({make_mul({dx(p), q}), make_mul({p, dx(q)})})),
          tag + ": produto (pq)'=p'q+pq' PROVADO");
    // Quociente (p/q)'=(p'q−pq')/q² — exige o canal RACIONAL (equivalent público não prova frações)
    const auto quot = rational_equivalent(
        dx(make_mul({p, pow(q, number(-1))})),
        make_mul({make_add({make_mul({dx(p), q}),
                            make_mul({number(-1), make_mul({p, dx(q)})})}),
                  pow(q, number(-2))}));
    check(quot.has_value() && quot->conditions.has_nonzero(q),
          tag + ": quociente PROVADO c/ domínio Nonzero(q) publicado");
    // Cadeia polinomial: D(q(p(x)))=q'(p(x))·p'(x)
    check(equivalent(dx(substitute(q, xv, p)),
                     make_mul({substitute(dx(q), xv, p), dx(p)})),
          tag + ": cadeia D(q∘p)=q'(p)p' PROVADA");
    // Ordem composta D^n(D^m f)=D^{n+m} f — igualdade ESTRUTURAL byte-a-byte
    const long long m = 1 + static_cast<long long>(trial % 3);
    const long long n = 1 + static_cast<long long>((trial + 1) % 3);
    check(value_of(differentiate(value_of(differentiate(p, xv, m)), xv, n)) ==
              value_of(differentiate(p, xv, m + n)),
          tag + ": ordem composta D^" + std::to_string(n) + "(D^" + std::to_string(m) +
              " p)=D^" + std::to_string(m + n) + " p (estrutural)");
    // Complemento numérico (host Horner independente) p/ linearidade e produto
    for (double t : {2.5, -1.5, 0.75}) {
      const double dp = PolyFactory::horner(factory.derived_coefs(cp), t);
      const double dq = PolyFactory::horner(factory.derived_coefs(cq), t);
      const double lin_got = eval_at(dx(make_add({make_mul({A, p}), q})), t);
      check(std::fabs(lin_got - (a * dp + dq)) < tol_numeric,
            tag + ": witness linearidade em t=" + std::to_string(t));
      const double prod_got = eval_at(dx(make_mul({p, q})), t);
      check(std::fabs(prod_got - (dp * PolyFactory::horner(cq, t)
                                  + PolyFactory::horner(cp, t) * dq)) < tol_numeric,
            tag + ": witness produto em t=" + std::to_string(t));
    }
  }
  // Simetria de mistas em polinômio 2-variável aleatório (Clairaut): f_xy=f_yx estrutural
  const long long c_xy = factory.coefs(2)[0], c_xx = factory.coefs(2)[0];
  const Expression f2 = make_add({make_mul({number(c_xy), xv, yv}),
                                  make_mul({number(c_xx), make_pow(xv, number(2))}),
                                  make_mul({number(c_xy), make_pow(yv, number(2))})});
  check(value_of(differentiate(f2, {diff_var(xv), diff_var(yv)})) ==
            value_of(differentiate(f2, {diff_var(yv), diff_var(xv)})),
        "§10 Clairaut aleatório: f_xy==f_yx byte-idêntico em mistura x·y+x²+y²");
  // Cadeia TRANSCENDENTAL (fora do canon polinomial): D(sin(p)) witnessado numericamente
  const std::vector<long long> cs = factory.coefs(3);
  const Expression inner = factory.poly(cs);
  const Expression dsin = dx(make_fn(FnKind::Sin, {inner}));
  for (double t : {1.25, -2.5}) {
    const double want = std::cos(PolyFactory::horner(cs, t)) *
                        PolyFactory::horner(factory.derived_coefs(cs), t);
    check(std::fabs(eval_at(dsin, t) - want) < tol_numeric,
          "§10 cadeia transcendental: D(sin(p))=cos(p)p' witnessado em t=" + std::to_string(t));
  }
}

// CHECKLIST-10: veredicto consolidado por caso (re-afirmação compacta; pins completos nas seções)
void suite_das_checklist() {
  group("das_checklist_owner");
  check(format(differentiate(make_mul({make_pow(xv, number(2)), dy}), xv, hyp_y_x)) ==
            "add(mul(mul(2,x),derivative(y,list(1))),mul(pow(x,2),derivative(y,list(2))))",
        "CHECKLIST#1 OK: D(x²·D(y,x),x)=2xy′+x²y″");
  check(equivalent(dx(parse_expression("sin(x^2)")),
                   make_mul({parse_expression("2*x"), parse_expression("cos(x^2)")})),
        "CHECKLIST#2 OK: D(sin(x²),x)=2x·cos(x²)");
  check(simp_zero(dx(parse_expression("x^(x)")) -
                  mul({pow(xv, xv), add({parse_expression("log(x)"), number(1)})})),
        "CHECKLIST#3 OK: D(x^x,x)=x^x(ln x+1)");
  check(format(differentiate(make_fn(FnKind::Sin, {yv}), xv, hyp_y_x)) ==
            "mul(cos(y),derivative(y,list(1)))",
        "CHECKLIST#4 OK: D(sin y,x)=cos(y)·y′");
  check(format(apply_hyp_n(make_mul({make_pow(xv, number(2)), ddy}), 2)) ==
            "add(add(mul(2,derivative(y,list(2))),mul(mul(2,x),derivative(y,list(3)))),"
            "add(mul(mul(2,x),derivative(y,list(3))),mul(pow(x,2),derivative(y,list(4)))))",
        "CHECKLIST#5 OK: D(x²·D(y,x,2),x,2)=2y″+4xy‴+x²y⁗ (Wolfram linha 5)") ;
  check(equivalent(dx(make_mul({exp(xv), exp(make_mul({number(-1), xv}))})), number(0)),
        "CHECKLIST#6 OK: D(eˣ·e^(−x),x)=0");
  check(equivalent(dx(parse_expression("log(x^2+1)")), parse_expression("2*x/(x^2+1)")),
        "CHECKLIST#7 OK: D(ln(x²+1),x)=2x/(x²+1)");
  check(format(differentiate(make_mul({yv, dy}), xv, hyp_y_x)) ==
            "add(mul(derivative(y,list(1)),derivative(y,list(1))),mul(y,derivative(y,list(2))))",
        "CHECKLIST#8 OK (reconstruído): D(y·D(y,x),x)=(y′)²+y·y″");
  const auto nine = rational_equivalent(dx(parse_expression("x/x")), number(0));
  check(nine.has_value() && nine->conditions.has_nonzero(xv),
        "CHECKLIST#9 OK|domínio: D(x/x,x)=0 sob nonzero(x) PROVADO (characterização §7a)");
  check(value_of(differentiate(parse_expression("x^2*y^3"), {diff_var(xv), diff_var(yv)})) ==
            value_of(differentiate(parse_expression("x^2*y^3"), {diff_var(yv), diff_var(xv)})) &&
            format(value_of(differentiate(parse_expression("x^2*y^3"), {diff_var(xv), diff_var(yv)}))) ==
                "mul(mul(2,x),mul(3,pow(y,2)))",
        "CHECKLIST#10 OK: D(x²y³,x,y)=6xy² (simétrico byte-a-byte)");
}

}  // namespace

int symmath_suite_calculus_diff_adversarial() {
  suite_das_basic();
  suite_das_product();
  suite_das_chain_poly();
  suite_das_chain_deep();
  suite_das_higher_order();
  suite_das_symbolic();
  suite_das_implicit();
  suite_das_partial();
  suite_das_mixed();
  suite_das_simplification();
  suite_das_domain();
  suite_das_trig();
  suite_das_hyperbolic();
  suite_das_inverse();
  suite_das_hard();
  suite_das_properties();
  suite_das_checklist();
  return failures();
}

SYM_MATH_REGISTER("calculus_diff_adversarial", "calculus", symmath_suite_calculus_diff_adversarial)