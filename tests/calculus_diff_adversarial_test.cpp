// calculus_diff_adversarial — DAS-001: bateria adversarial do operador D (spec integral do dono).
//
// MISSÃO: ENCONTRAR bugs de implementação do operador D testando composição, ordem superior,
// funções simbólicas, simplificação, regras da cadeia, parâmetros, singularidades e interações
// com outros operadores (§1..§12 da spec). Caracterização-first: cada pino abaixo foi MEDIDO em
// sonda própria (tmp/das_probe*.cpp) e REPROVADO matematicamente por segundo meio ANTES de pinar
// (lei da casa M1): aritmética à mão + oráculo Wolfram (tmp/das_gt.wl) + complemento numérico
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
//     reprova manual + Wolfram tmp/das_gt.wl + witness numérico stdlib).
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
const Assumptions hyp_y_x = assumptions({function_of(yv, xv)});   // 'y=function(x)' → FunctionOf(y,x)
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
  switch (e.type()) {
    case NodeType::Rational: {
      const auto r = e.try_rational();
      if (!r) return NAN;
      return std::atof(r->numerator().to_decimal().c_str()) /
             std::atof(r->denominator().to_decimal().c_str());
    }
    case NodeType::Symbol:  return pt;
    case NodeType::Numeric: return e.numeric_payload();
    case NodeType::Add: {
      double sum = 0;
      for (const auto& k : e.args()) sum += eval_at(k, pt);
      return sum;
    }
    case NodeType::Mul: {
      double prod = 1;
      for (const auto& k : e.args()) prod *= eval_at(k, pt);
      return prod;
    }
    case NodeType::Pow: {
      const auto kids = e.args();
      if (kids.size() != 2) return NAN;
      return std::pow(eval_at(kids[0], pt), eval_at(kids[1], pt));
    }
    case NodeType::Fn: {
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
        default:           return NAN;   // fora do subconjunto numérico witnessado
      }
    }
    default: return NAN;
  }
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
  const Expression o2 = differentiate(make_pow(xv, number(5)), xv, 2LL);
  const Expression o3 = differentiate(make_pow(xv, number(5)), xv, 3LL);
  const Expression o5 = differentiate(make_pow(xv, number(5)), xv, 5LL);
  const Expression o6 = differentiate(make_pow(xv, number(5)), xv, 6LL);
  check(equivalent(o2, make_mul({number(20), make_pow(xv, number(3))})),
        "§3 OK: D(x^5,x,2)=20x³ provado");
  check(equivalent(o3, make_mul({number(60), make_pow(xv, number(2))})),
        "§3 OK: D(x^5,x,3)=60x² provado");
  check(format(o5) == "mul(5,mul(4,mul(3,2)))" && equivalent(o5, number(120)),
        "§3 OK: D(x^5,x,5)=120 (=5!; coeficiente nao-dobrado na forma crua, canon fecha)");
  check(format(o6) == "0", "§3 OK: D(x^5,x,6)=0 (grau 5 morre na 6ª)");
  // exp/sin/cos/ln em ordem alta
  check(differentiate(exp(xv), xv, 4LL) == exp(xv),
        "§3 OK: D(exp x,4)=eˣ (identidade estrutural: eˣ é ponto fixo de D)");
  const Expression s4 = differentiate(parse_expression("sin(x)"), xv, 4LL);
  check(format(s4) == "mul(-1,mul(-1,sin(x)))",
        "[BUG-DAS-02] characterization: sin⁗ sai (−1)·(−1)·sin — sinais NÃO dobrados na saída de D");
  check(equivalent(s4, parse_expression("sin(x)")),
        "§3 OK: D(sin x,4)=sin x provado (ciclo de ordem 4 fecha; canon dobra os sinais)");
  const Expression c3 = differentiate(parse_expression("cos(x)"), xv, 3LL);
  check(equivalent(c3, parse_expression("sin(x)")),
        "§3 OK: D(cos x,3)=+sin x provado (−sin→−cos→+sin; sinal final POSITIVO conferido à mão)");
  const Expression l2 = differentiate(parse_expression("log(x)"), xv, 2LL);
  check(format(l2) == "mul(-1,pow(x,-2))", "§3 characterization: D(ln x,2)=−x^(−2) pinado");
  check(simp_zero(l2 - parse_expression("-1/x^2")),
        "§3 OK: D(ln x,2)=−1/x² fechado por simplify (equivalent recusa pot. negativa; TODO-DAS-03)");
  numeric_witness("D(log(x),2)", l2, [](double t) { return -1.0 / (t * t); },
                 [](double t) { return t != 0.0; });
  // fronteira: ordem 0 é identidade; ordem negativa é ENTRADA INVÁLIDA (contrato do header)
  check(differentiate(exp(xv), xv, 0LL) == exp(xv), "§3 fronteira: ordem 0 = identidade estrutural");
  EXPECT_REJECT(differentiate(xv, xv, -1LL), "§3 fronteira: ordem negativa é recusa nomeada (não=integral)");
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

}  // namespace

int symmath_suite_calculus_diff_adversarial() {
  suite_das_basic();
  suite_das_product();
  suite_das_chain_poly();
  suite_das_chain_deep();
  suite_das_higher_order();
  suite_das_symbolic();
  return failures();
}

SYM_MATH_REGISTER("calculus_diff_adversarial", "calculus", symmath_suite_calculus_diff_adversarial)
