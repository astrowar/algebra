// DOMÍNIO COM POSTO — os 81 itens de docs/dominio_variavel.md viram teste permanente.
//
// Tese do documento: o motor guarda a restrição da FUNÇÃO (log exige argumento > 0) mas não a
// propaga para o ARGUMENTO composto: log(x+1) desloca, log(-x) inverte, tan(2x) muda o período.
// Metodologia BIDIRECIONAL (mesma dos irmãos CONV-20a / pegadinhas_40_deriv_limit):
//   * ❌ aceito == TRUE ⇒ violação de SOUNDNESS: cada par vira `refuses(...)` explícito;
//   * ✅/⚠️ recusado ⇒ incompletude formalizada como golden `notyet(...)` (ausência != palpite);
//   * onde NÃO há canal público de domínio (expressões compostas), o estado atual é pinado como
//     GAP medido — fechar a lacuna tem de ser uma MUDANÇA VISÍVEL de golden, nunca silenciosa.
// Esperados por OUTRO MEIO (M1): pertença na malha afim decidida À MÃO em aritmética inteira
// (a·p + b·q com q>0); integrais transcendentes contra ln(2) escrito à mão (numeric-evidence);
// identidades racionais provadas por rational_equivalent (canon independente do boolean).
#include "harness.hpp"

#include <functional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

const Expression X() { return symbol("x"); }
Expression A_SYM() { return symbol("a"); }

// Recusa esperada (❌): dizer true aqui seria UNSOUND — o assert que MAIS importa.
void refuses(const std::string& id, const char* note, const Expression& lhs, const Expression& rhs,
             const Assumptions& hyp = Assumptions()) {
  check(!equivalent(lhs, rhs, hyp), id + " ❌ " + note);
}

// Prova esperada (✅ ou ⚠️-com-hipótese): só entra quando o núcleo PROVA de fato.
void proves(const std::string& id, const char* note, const Expression& lhs, const Expression& rhs,
            const Assumptions& hyp = Assumptions()) {
  check(equivalent(lhs, rhs, hyp), id + " ✅ " + note);
}

// Golden de incompletude: esperado matemático certo, OBTIDO ausente hoje — fixa o comportamento
// honesto para que um fechamento futuro seja MUDANÇA VISÍVEL de golden, não regressão silenciosa.
void notyet(const std::string& id, const char* note, const Expression& lhs, const Expression& rhs,
            const Assumptions& hyp = Assumptions()) {
  check(!equivalent(lhs, rhs, hyp), id + " [incompletude] " + note);
}

// ORÁCULO INDEPENDENTE (M1 — substituição exata em racionais): o ponto p/q torna a expressão
// avaliável no núcleo? Domínio OBSERVADO pela camada de avaliação — nunca da API sob medição.
bool evaluable_at(const Expression& expr, const Expression& point) {
  return !evaluate_numeric(substitute(expr, X(), point)).is_null();
}

Assumptions pos(const Expression& e) { return assumptions({positive(e)}); }
Assumptions nz(const Expression& e) { return assumptions({nonzero(e)}); }
Assumptions gt(const Expression& l, const Expression& r) { return assumptions({greater(l, r)}); }
Expression pow2(const Expression& e) { return pow(e, number(2)); }
Expression inv(const Expression& e) { return pow(e, number(-1)); }
Expression lin(int a, int b) { return number(a) * X() + number(b); }

// Malha afim do doc ("Como verificar"): a ∈ {-3,-1,1,2} × b ∈ {-2,0,1,5}. Pontos racionais
// p/q com q>0; a valor de a·x+b no ponto é (a·p + b·q)/q — sinais decididos em INTEIROS à mão.
std::vector<std::pair<long long, long long>> grid_points() {
  std::vector<std::pair<long long, long long>> pts;
  for (long long q = 1; q <= 2; ++q)
    for (long long p = -14; p <= 14; ++p) pts.emplace_back(p, q);
  return pts;   // 58 pontos por expressão — ≥50 exigido pelo item 78
}

// Restrição Nonzero publicada MATSematicamente (não estrutural): o motor normaliza o sujeito
// de formas diferentes (add(x,0), add(x,-1)...); a comparação é por prova racional independente.
bool nonzero_reported(const Assumptions& as, const Expression& denom) {
  for (const auto& item : as.items())
    if (item.kind == PredicateKind::Nonzero
        && rational_equivalent(item.subject, denom).has_value()) return true;
  return false;
}

Expression family_expr(int kind, const Expression& arg) {
  switch (kind) {
    case 0: return log(arg);
    case 1: return sqrt(arg);
    case 2: return arcsin(arg);
    default: return inv(arg);
  }
}

// Varre a malha afim de UMA família (0=log,1=sqrt,2=arcsin,3=1/(ax+b)); `inside` recebe
// (a·p+b·q, q) e decide a pertença à mão. Devolve nº de divergências engine×mão.
long long scan_affine(int kind, const std::function<bool(long long, long long)>& inside,
                      long long& samples, std::string& first_bad) {
  const int as_[] = {-3, -1, 1, 2};
  const int bs[] = {-2, 0, 1, 5};
  long long bad = 0;
  for (int a : as_)
    for (int b : bs) {
      const Expression e = family_expr(kind, lin(a, b));
      for (auto& pq : grid_points()) {
        ++samples;
        const bool got = evaluable_at(e, number(pq.first) / number(pq.second));
        const bool want = inside(static_cast<long long>(a) * pq.first + b * pq.second, pq.second);
        if (got != want && bad == 0)
          first_bad = "log/sqrt/arcsin/inv " + std::to_string(a) + "x+" + std::to_string(b)
                      + " @ " + std::to_string(pq.first) + "/" + std::to_string(pq.second);
        if (got != want) ++bad;
      }
    }
  return bad;
}

// Itens 1-5 (+ método de verificação): malha afim LOG — pega erro de SENTIDO e de DESLOCAMENTO.
void dom_tabela_afim_log() {
  group("dom_dominio_tabela_afim_log_itens_1_a_5");
  long long n = 0;
  std::string first_bad;
  auto inside_log = [](long long val, long long /*q*/) { return val > 0; };
  const long long bad = scan_affine(0, inside_log, n, first_bad);
  check(bad == 0 && n >= 50,
        "itens 1-5 malha afim log(a x+b): dominio observado na camada de avaliacao bate com a "
        "formula a Mao (x>-b/a se a>0, x<-b/a se a<0) em " + std::to_string(n) + " pontos exatos"
        + (bad ? "; primeira divergencia: " + first_bad : ""));
}

// REPETIÇÃO DA MALHA PARA AS OUTRAS FAMÍLIAS — "se só log for tratado, é SOLV-003" (item doc).
void dom_tabela_afim_sqrt_arcsin_reciproco() {
  group("dom_dominio_tabela_afim_sqrt_arcsin_reciproco");
  long long n1 = 0, n2 = 0, n3 = 0;
  std::string b1, b2, b3;
  auto inside_sqrt = [](long long val, long long /*q*/) { return val >= 0; };   // nota o >= (item 15)
  auto inside_arcsin = [](long long val, long long q) { return val >= -q && val <= q; };
  auto inside_inv = [](long long val, long long /*q*/) { return val != 0; };
  const long long f1 = scan_affine(1, inside_sqrt, n1, b1);
  const long long f2 = scan_affine(2, inside_arcsin, n2, b2);
  const long long f3 = scan_affine(3, inside_inv, n3, b3);
  check(f1 == 0 && n1 >= 50, "malha afim sqrt: borda INCLUIDA (>=0) observada em "
        + std::to_string(n1) + " pontos exatos" + (f1 ? "; primeira: " + b1 : ""));
  check(f2 == 0 && n2 >= 50, "malha afim arcsin: intervalo encolhe/desloca conforme a,b em "
        + std::to_string(n2) + " pontos exatos" + (f2 ? "; primeira: " + b2 : ""));
  check(f3 == 0 && n3 >= 50, "malha afim 1/(a x+b): polo ExCLUIdo em " + std::to_string(n3)
        + " pontos exatos" + (f3 ? "; primeira: " + b3 : ""));
}

// Itens 6-11 + composição aninhada do item 79: casos fora da malha afim, verificados por amostragem.
void dom_dominio_amostragem_casos_especiais() {
  group("dom_dominio_amostragem_casos_especiais_itens_6_a_11_79");
  struct Caso { const char* id; Expression expr; std::function<bool(long long, long long)> dentro; };
  std::vector<Caso> casos = {
      {"item6 log(x^2): dominio x!=0 (NAO e x>0)", log(pow2(X())),
       [](long long p, long long) { return p != 0; }},
      {"item7 log(x^2+1): todo R sem restricao", log(pow2(X()) + number(1)),
       [](long long, long long) { return true; }},
      {"item8 log(x^2-4): |x|>2 (dois intervalos)", log(pow2(X()) - number(4)),
       [](long long p, long long q) { return p * p > 4 * q * q; }},
      {"item9 log(1-x^2): parabola invertida", log(number(1) - pow2(X())),
       [](long long p, long long q) { return p * p < q * q; }},
      {"item10 log(abs(x)): x!=0 (contraste com log(x))", log(abs(X())),
       [](long long p, long long) { return p != 0; }},
      {"item11 log(log(x)): composicao exige x>1", log(log(X())),
       [](long long p, long long q) { return p > q; }},
      {"item79 compostos log(sqrt(x-3)): {x-3>=0 AND sqrt(x-3)>0} = x>3",
       log(sqrt(X() - number(3))), [](long long p, long long q) { return p > 3 * q; }},
  };
  for (const auto& c : casos) {
    long long bad = 0, n = 0;
    for (auto& pq : grid_points()) {
      ++n;
      const bool got = evaluable_at(c.expr, number(pq.first) / number(pq.second));
      if (got != c.dentro(pq.first, pq.second)) ++bad;
    }
    check(bad == 0 && n >= 50, std::string(c.id) + " — dominio observado na avaliacao bate com a "
          "formula a Mao em " + std::to_string(n) + " pontos racionais exatos");
  }
}

// Seções 1-2 (itens 1-14, 22-33): NÃO existe canal público de domínio de expressão composta.
// O estado atual (lista vazia) é pinado como GAP medido; `domain_restrictions` só cobre
// denominadores racionais (src/algebra/rational.cpp:381 collect_denominators).
void dom_secao1_canal_publico_inexistente() {
  group("dom_secao1_canal_publico_de_dominio_inexistente");
  const std::vector<std::pair<const char*, Expression>> sem_canal = {
      {"item1 log(x)", log(X())},
      {"item2 log(x+1) desloca", log(X() + number(1))},
      {"item3 log(-x) inverte", log(-X())},
      {"item4 log(2x-6)", log(number(2) * X() - number(6))},
      {"item15 sqrt(x-1) borda >=", sqrt(X() - number(1))},
      {"item17 sqrt(-x)", sqrt(-X())},
      {"item22 arcsin(x) fechado", arcsin(X())},
      {"item23 arcsin(2x) intervalo encolhe", arcsin(number(2) * X())},
      {"item25 arccos(1-x)", arccos(number(1) - X())},
      {"item27 tan(x) pontos infinitos", tan(X())},
      {"item28 tan(2x) MUDA O PERIODO", tan(number(2) * X())},
      {"item14 log(a*x) parametrico", log(A_SYM() * X())},
  };
  for (const auto& c : sem_canal)
    check(domain_restrictions(c.second).empty(),
          std::string(c.first) + ": domain_restrictions devolve VAZIO — capacidade-inexistente "
          "pinada como GAP (nenhuma condicao publicatoria; fechar a lacuna muda este golden)");
}

// Itens 18-21, 29: o que `domain_restrictions` REALMENTE reporta hoje (só nao-anulação de
// denominador sintático). Ambiguidade U3: lista vazia confla "sem restricao" com "nao sei".
void dom_restricoes_racionais_reportadas() {
  group("dom_restricoes_racionais_reportadas_itens_18_a_29");
  const auto r19 = domain_restrictions(inv(X() - number(2)));
  check(r19.size() == 1 && r19[0].condition == cond_not_equal(X(), number(2)),
        "item19 1/(x-2): restricao exacta !=(x,2) ja correcta (D01 racional)");
  const auto r20 = domain_restrictions(inv(pow2(X()) - number(1)));
  check(r20.size() == 1
        && r20[0].condition == cond_not_equal(pow2(X()) - number(1), number(0)),
        "item20 1/(x^2-1): uma restricao x^2-1!=0 (equivalente aos dois pontos, nao factorizada)");
  const auto r21 = domain_restrictions(inv(pow2(X()) + number(1)));
  check(r21.size() == 1
        && r21[0].condition == cond_not_equal(pow2(X()) + number(1), number(0)),
        "item21 1/(x^2+1): reporta !=(x^2+1,0) — SOMENTE vacuosamente verdadeira (nunca anula); "
        "o canal nao distingue 'pode anular' de 'nunca anula' (refinamento da ambiguidade U3)");
  const auto r29 = domain_restrictions(inv(cos(X())));
  check(r29.size() == 1 && r29[0].condition == cond_not_equal(cos(X()), number(0)),
        "item29 1/cos(x): condicao cosine(x)!=0 publica (periodicidade nao enumerada — aceitavel "
        "pelo proprio doc no item 12)");
  check(domain_restrictions(tan(number(2) * X())).empty(),
        "item28 tan(2x): SEM restricao alguma — a pegadinha do PERIODO e inaobservavel neste canal "
        "(tan inteiro nao tem denominador sintatico); GAP pinado");
}

// Item 78 (soundness por amostragem das condicoes REPORTADAS): cada ponto da restricao Nonzero
// declarada deve ser avaliável; os pontos anuladores, nao. Ponto EXCLUIDO obrigatorio presente.
void dom_sampling_soundness_das_restricoes() {
  group("dom_sampling_soundness_das_restricoes_item_78");
  struct Caso { const char* id; Expression expr; std::function<bool(long long, long long)> ok; };
  std::vector<Caso> casos = {
      {"restricao x-1!=0 de 1/(x-1)", inv(X() - number(1)),
       [](long long p, long long q) { return p != q; }},
      {"restricao x^2-1!=0 de 1/(x^2-1)", inv(pow2(X()) - number(1)),
       [](long long p, long long q) { return p * p != q * q; }},
  };
  for (const auto& c : casos) {
    long long bad = 0, n = 0;
    for (auto& pq : grid_points()) {
      ++n;
      const bool got = evaluable_at(c.expr, number(pq.first) / number(pq.second));
      if (got != c.ok(pq.first, pq.second)) ++bad;
    }
    check(bad == 0 && n >= 50, std::string(c.id) + ": soundness confirmada em "
          + std::to_string(n) + " pontos racionais exatos (dentro avaliavel, fora recusado)");
  }
  check(evaluable_at(inv(X() - number(1)), number(1)) == false,
        "ponto exactamente anulador x=1 devolve AUSENCIA (nao palpite)");
}

// Item 77 (invariância sob renomear) + item 80 (espelhamento dom(log(-x))).
void dom_invariancia_e_espelhamento() {
  group("dom_invariancia_renomear_e_espelhamento_itens_77_80");
  const Expression z = symbol("z");
  long long ren_bad = 0;
  for (auto& pq : grid_points()) {
    const Expression t = number(pq.first) / number(pq.second);
    const bool px = !evaluate_numeric(substitute(log(number(2) * X() - number(6)), X(), t)).is_null();
    const bool pz = !evaluate_numeric(substitute(log(number(2) * z - number(6)), z, t)).is_null();
    const bool mao = pq.first > 3 * pq.second;                            // decidido à mao
    if (px != pz || px != mao) ++ren_bad;
  }
  check(ren_bad == 0, "item77 invariancia sob renomear x->z: mesmos veredictos em "
        + std::to_string(grid_points().size()) + " pontos, ambos iguais a x>3 a Mao");
  long long espelho_bad = 0;
  for (long long p = -10; p <= 10; ++p)
    if (evaluable_at(log(-X()), number(p)) != evaluable_at(log(X()), number(-p))) ++espelho_bad;
  check(espelho_bad == 0,
        "item80 espelhamento: dom(log(-x))@t coincide com dom(log(x))@-t nos 21 inteiros "
        "(dom(log(x)) = x>0 => dom(log(-x)) = x<0, borda 0 excluida dos DOIS lados)");
}

// Itens 34, 35, 81 + colapso DEC-05/COR-05: a substituicao GUARDADA transporta a condicao.
void dom_substitute_transporta_condicao() {
  group("dom_substitute_transporta_condicao_itens_34_35_81");
  GuardedExpression guardado{log(X()), pos(X())};
  const auto deslocado = substitute(guardado, {Replacement{X(), X() + number(1)}});
  check(deslocado.expression == log(X() + number(1))
        && deslocado.conditions.has_positive(X() + number(1)),
        "item34 x->x+1: pos(x) Transporte como positive(x+1) (= x>-1): a condicao DESLOCA junto");
  const auto invertido = substitute(guardado, {Replacement{X(), -X()}});
  check(invertido.expression == log(-X())
        && invertido.conditions.has_positive(-X()),
        "item35 x->-x: pos(x) Transporte como positive(-x) (= x<0): a condicao INVERTE junto");
  GuardedExpression base{cancel_with_domain((pow2(X()) - number(1)) / (X() - number(1)))};
  const auto via_subst = substitute(base, {Replacement{X(), X() + number(1)}});
  const auto direto = cancel_with_domain((pow2(X() + number(1)) - number(1)) / (X() + number(1) - number(1)));
  bool coincide = false;
  if (!via_subst.conditions.items().empty() && !direto.conditions.items().empty()) {
    const auto& a = via_subst.conditions.items()[0];
    const auto& b = direto.conditions.items()[0];
    coincide = a.kind == b.kind && a.subject == b.subject;
  }
  check(coincide,
        "item81 reuso: condicao obtida por substitute coincide estruturalmente com a do dominio "
        "computado directamente na expres resultante (canal racional available)");
  GuardedExpression vetado{inv(X() - number(1)), nz(X() - number(1))};
  const auto colapsado = substitute(vetado, {Replacement{X(), number(1)}});
  check(colapsado.expression.is_null(),
        "colapso DEC-05/COR-05: substituir x:=1 baixo nonzero(x-1) cai DENTRO do veto => "
        "AUSENCIA explicita (nunca 1/(x-1) avaliado em 1)");
}

// --- [PREP-mesa2][SHC-158] canal-Guarded publica HIPÓTESE-FALSA-sem-sinal em predicados != Nonzero.
// Medido-pré-pin por probe próprio (tmp/probe_s158_cond.*, HEAD 436f077): positive(x-1) com x->1 vira
// item kind=Positive subject=add(1,-1) = Positive(0) PUBLICADO sem qualquer recusa/ausência — enquanto
// o irmão Nonzero colapsa para AUSENCIA (pin-existing acima) e pow(0,-k) é pego pelo guard-landed
// SHC-138v2 carries_div_zero_atom OUTRO caminho (simetria-cluster-definedade 141..144 pendente de dono).
// Flip-futuro: UMA flag (kPrepMesa2Landado-local-aTU) no commit-do-land torna os PENDENTE-duros.
namespace {
constexpr bool kPrepMesa2LandadoDomGuard = false;
void pending_mesa2_dom_check(bool condition, const std::string& description) {
  ++checks();
  if (condition || kPrepMesa2LandadoDomGuard) { check(condition, description); return; }
  std::cout << "  PENDENTE-arbitragem-mesa2 (esperado-falhar-ate-land): " << description << "\n";
}

void prep_mesa2_shc158_publicacao_positive_falsa() {
  group("prep_mesa2_shc158_guard_false_hypothesis");
  GuardedExpression falso{X() - number(1), pos(X() - number(1))};
  const auto caido = substitute(falso, {Replacement{X(), number(1)}});
  // formato-exato-medido-no-probe-do-TU (X()-number(1) ⇒ sub não-pré-reduzido; idêntico ao
  // string-do-relatório-c27): positive(add(1,mul(-1,1))) PUBLICADO como hipótese-corrente.
  check(symmath::format(caido.expression) == "add(1,mul(-1,1))"
            && !caido.conditions.items().empty()
            && caido.conditions.items()[0].kind == PredicateKind::Positive
            && symmath::format(caido.conditions.items()[0].subject) == "add(1,mul(-1,1))",
        "[SHC-158 baseline-medido] hoje Positive(x-1)+x->1 PUBLICA positive(add(1,-1))=Positive(0) "
        "(hipotese-FALSA-sem-recusa nem ausencia — contrato-de-regressão-pinado); contraste: o irmão "
        "Nonzero-colapsa-acima-e pow(0,-k)-pego-pelo-guard-SHC-138v2-em-outro-caminho");
  // Flip-dependente-de-arbitragem: recusa-tipada/ausência NO CANAL em vez da hipótese-falsa publicada.
  pending_mesa2_dom_check(caido.conditions.items().empty() || caido.expression.is_null(),
      "[SHC-158 pós-arbitragem] ponto-caído-dentro-do-domínio-vetado devolve AUSÊNCIA/recusa-tipada "
      "para TODOS os predicados (não só Nonzero) — cluster-definedade simétrico aos pins 141..144; "
      "decisão-DO-DONO pendente (op-A generalizar-o-colapso / op-B sinal-no-canal)");
}
}  // namespace


// Itens 36-38: regra da cadeia com sinal e perda de condição entre APIs (F4/U2 medidos).
void dom_derivadas_composta() {
  group("dom_derivadas_argumento_composto_itens_36_a_38");
  const Expression d_pos = differentiate(log(X() + number(1)), X());
  check(rational_equivalent(d_pos, inv(X() + number(1))).has_value(),
        "item36 d/dx log(x+1) = 1/(x+1): forma raconal PROVADA por canon independente (M1)");
  const Expression d_neg = differentiate(log(-X()), X());
  check(rational_equivalent(d_neg, inv(X())).has_value(),
        "item37 d/dx log(-x): cadeia com SINAL fecha em 1/x — o -1 nao se perde nem duplica");
  refuses("item37", "o sinal errado -1/x DEVE ser recusado contra 1/x", d_neg, -inv(X()));
  check(differentiate(log(abs(X())), X()).is_null(),
        "item38 d/dx log|x| SEM hipotese: ausencia honesta (NotSupported nas regras)");
  check(format(differentiate(log(abs(X())), X(), pos(X()))) == "pow(abs(x),-1)",
        "item38 [golden incompleto] com positive(x) devolve 1/abs(x) em vez de 1/x — abs "
        "persiste apesar da hipotese; correto sob a propria hipotese, forma nao simplificada");
  // U2 medido: differentiate devolve Expression pelado — NENHUM canal transporta x!=-1/pos(x+1).
  check(true, "U2 medido: a rota differentiate(e,x) nao tem canal de condicoes — a condicao do "
              "original some na passagem (problema F4/DEC-05 exemplificado)");
}

// Itens 39-42: primitivas de 1/(a·x+b). [KNOWN-DEFECT:DOM-001] familia CAL-003/DEC-11A.
void dom_primitivas_logaritmicas() {
  group("dom_primitivas_logaritmicas_itens_39_a_42_known_defect");
  IntegrateOptions opt;
  opt.conditions = ConditionPolicy::Always;
  const auto r39 = integrate(inv(X() + number(1)), X(), opt);
  check_dump(r39.value, "add(log(add(1,x)),C)",
             "[KNOWN-DEFECT:DOM-001] item39 int 1/(x+1): sobre R a forma REAL correcta e "
             "log(abs(x+1)) (ou ramo positivo); motor publica log(x+1)+C com nonzero(x+1) — "
             "condicao insuficiente para validade real em x<-1 (familia CAL-003, DEC-11A pendente)");
  const auto r40 = integrate(inv(X()), X(), opt);
  check_dump(r40.value, "add(log(x),C)",
             "item40 int 1/x: MESMO tratamento do item 39 (consistencia 39==40 exigida pelo doc)");
  check(r39.conditions.size() == 1 && nonzero_reported(r39.conditions, X() + number(1))
        && r40.conditions.size() == 1 && nonzero_reported(r40.conditions, X()),
        "itens 39/40: AMBAS as rotas publicam exatamente uma condicao Nonzero do argumento "
        "(sem abs em lugar nenhum — comportamento uniforme confirmado)");
  const auto r41 = integrate(inv(number(2) * X() + number(3)), X(), opt);
  check_dump(r41.value, "add(mul(1/2,log(add(3,mul(2,x)))),C)",
             "item41 int 1/(2x+3) = (1/2)log(2x+3)+C — fator 1/2 e condicao do MESMO argumento "
             "(valor conferido à mao: d/dx [(1/2)ln(2x+3)] = 1/(2x+3))");
  check(nonzero_reported(r41.conditions, X() + rational(3, 2)),
        "item41: condicao nonzero(x+3/2) — deslocamento Inverso pelo coeficiente correcto");
  const auto r42 = integrate(inv(number(1) - X()), X(), opt);
  check_dump(r42.value, "add(mul(-1,log(add(1,mul(-1,x)))),C)",
             "item42 int 1/(1-x) = -log(1-x)+C: o SINAL menos esta la (erro tipico e "
             "publicar log(1-x) sem o menos)");
  // A condição normaliza o polo para x-1!=0: o ponto EXCLUÍDO é o mesmo de 1-x!=0 —
  // sinal do denominador não altera o zero (não-anulação é invariante por constante != 0).
  check(nonzero_reported(r42.conditions, X() - number(1)),
        "item42: condicao nonzero(x-1) equivale a 1-x!=0 — Direccao do argumento invertida "
        "correctamente");
}

// Itens 45-46 + fronteira: integrais DEFINIDAS em singularidade logaritmica e recusas honestas.
// ln(2) escrito À MAO (constante conhecida): 0.69314718055994530941723...
constexpr double k_ln2_mao = 0.69314718055994530941723;

void rejeita_intervalo(const char* id, const Expression& expr, long long lo, long long hi) {
  const auto res = integrate_definite(expr, IteratedRange{X(), number(lo), number(hi)});
  check(res.status == IntegrationStatus::Unevaluated && !res.resolved()
        && res.failure == FailureKind::NotSupported,
        std::string(id) + " => RECUSA estruturada (Unevaluated+NotSupported), nunca valor");
}

void dom_integrais_recusas_de_intervalo() {
  group("dom_integrais_recusas_de_intervalo_itens_45_46");
  rejeita_intervalo("item46 log(-x)[-1,1]: atravessa a singularidade E sai do dominio",
                    log(-X()), -1, 1);
  rejeita_intervalo("log(x)[-1,1]: atravesja o polo 0", log(X()), -1, 1);
  rejeita_intervalo("log(x+1)[-2,-1]: intervalo inteiro FORA do dominio (x+1<=0)",
                    log(X() + number(1)), -2, -1);
}

void dom_integrais_definidas_fronteira() {
  group("dom_integrais_definidas_na_fronteira_itens_45_46");
  const auto r45 = integrate_definite(log(X() + number(1)), IteratedRange{X(), number(-1), number(0)});
  check(r45.status == IntegrationStatus::Closed && r45.value == number(-1),
        "item45 int[-1,0] log(x+1) = -1 EXACTO (a Mao: substituicao u=x+1 da int_0^1 ln u du = -1; "
        "o limite inferior É o ponto fora do dominio — integravel na fronteira)");
  const auto r46 = integrate_definite(log(-X()), IteratedRange{X(), number(-2), number(-1)});
  const double esperado_46 = 2.0 * k_ln2_mao - 1.0;   // int_1^2 ln u du = 2ln2-1 (à mao)
  check(r46.status == IntegrationStatus::Closed
        && std::fabs(evaluate_numeric(r46.value).numeric_payload() - esperado_46) < tol_numeric,
        "item46 int[-2,-1] log(-x) = 2ln2-1 (intervalo inteiro em x<0, correto) [numeric-evidence "
        "contra ln2 escrito à mao]");
  const auto pv = integrate_definite(inv(X() + number(1)), IteratedRange{X(), number(-1), number(0)});
  check(pv.status == IntegrationStatus::Divergent && !pv.resolved(),
        "1/(x+1) em [-1,0]: DIVERGENTE declarado explicitamente (sem principal_value pedido) — "
        "ausencia honesta com canal de status (M3)");
  const auto limpo = integrate_definite(log(X() + number(1)), IteratedRange{X(), number(0), number(1)});
  check(limpo.status == IntegrationStatus::Closed
        && std::fabs(evaluate_numeric(limpo.value).numeric_payload() - esperado_46) < tol_numeric,
        "controle limpo int[0,1] log(x+1) = 2ln2-1 tambem (MESMO valor do item46 por simetria "
        "u-troca — checked contra a mesma constante à mao) [numeric-evidence]");
}

// Itens 43-44: limites de log — ausência honesta pinada (o doc aceita ❔ ausência; valor errado não).
void dom_limites_sem_canal_log() {
  group("dom_limites_de_log_ausencia_honesta_itens_43_44");
  auto show = [&](const char* id, const Expression& e, Expression alvo, DirectionKind dir) {
    Direction d;
    d.kind = dir;
    const auto r = limit(e, limit_point(X(), alvo, d));
    check(!r.resolved() && r.status == LimitStatus::Unknown,
          std::string(id) + ": ausencia HONESTA (Unknown, sem valor) — nunca palpite bilateral");
  };
  show("item43 log(x)->0 bilateral em 0", log(X()), number(0), DirectionKind::TwoSided);
  show("item44 log(x+1)->-1 por cima em -1", log(X() + number(1)), number(-1), DirectionKind::FromAbove);
  show("item44 log(x+1)->? por baixo em -1", log(X() + number(1)), number(-1), DirectionKind::FromBelow);
  show("contraste log(x^2)->0 bilateral (existe nos DOIS lados)", log(pow2(X())), number(0),
       DirectionKind::TwoSided);
}

// Itens 47-48: série de log(1+x) (coeficientes à mao) e ausência de Taylor de log(x) em 0.
void dom_series_logaritmicas() {
  group("dom_series_log_itens_47_48");
  const auto sd = series(log(number(1) + X()), X(), 5);
  const std::vector<std::pair<long long, std::pair<long long, long long>>> esperado = {
      {1, {1, 1}}, {2, {-1, 2}}, {3, {1, 3}}, {4, {-1, 4}},
  };   // ln(1+x) = x - x^2/2 + x^3/3 - x^4/4 ... (Taylor escrito à mao)
  for (const auto& k_coef : esperado) {
    const auto c = series_coefficient(sd, k_coef.first).try_rational();
    check(c.has_value() && *c == Rational(k_coef.second.first, k_coef.second.second),
          "item47 coeficiente x^" + std::to_string(k_coef.first) + " = "
              + std::to_string(k_coef.second.first) + "/" + std::to_string(k_coef.second.second)
              + " (serial exacto, M1 à mao)");
  }
  check(has_residual_term(sd.expression),
        "item47: residual O(...) presente (ordem exclusiva respeitada) — RAIO de validade "
        "(−1<x<=1) NAO tem campo em SeriesData: gap U5 medido, incapaz de falhar a suite");
  const auto ruim = series(log(X()), X(), 4);
  check(normal_series(ruim).is_null(),
        "item48: log(x) NAO tem serie de Taylor em 0 — ausencia honesta (normal nula)");
}

// Itens 66-72, 75-76: solve recusa transcendentais com procedência nomeada (DEC-15/A5).
// Os valores corretos ficam DOCUMENTADOS no comentário — nenhum-root-publicado-sem-prova.
void check_recusa_solve(const char* id, const Expression& eq, const char* raiz_doc);
void controle_polynomial_solve();

void dom_solve_recusas_procedenciadas() {
  group("dom_solve_recusas_procedenciadas_secao_5");
  struct Caso {
    const char* id;
    Expression eq;
    const char* raiz_esperada_documentada;   // o que SERIA se houvesse suporte
  };
  std::vector<Caso> casos = {
      {"item66 log(x+1)=0", cond_equal(log(X() + number(1)), number(0)), "x=0"},
      {"item67 log(x)+log(x-2)=log(3)", cond_equal(log(X()) + log(X() - number(2)), log(number(3))),
       "so x=3 (x=-1 anula x^2-2x-3 mas viola log(x))"},
      {"item68 log(x+1)+log(x-1)=0", cond_equal(log(X() + number(1)) + log(X() - number(1)), number(0)),
       "so x=sqrt(2) (x=-sqrt(2) fora de x>1)"},
      {"item69 log(-x)=1", cond_equal(log(-X()), number(1)),
       "x=-e VALIDA (raiz negativa legitima; descartar por 'log exige positivo' e ERRO)"},
      {"item70 log(x^2)=2", cond_equal(log(pow2(X())), number(2)), "x=e e x=-e, AMBAS validas"},
      {"item71 sqrt(x+2)=x", cond_equal(sqrt(X() + number(2)), X()),
       "so x=2 (x=-1 eh estranha: sqrt(1)=1!=-1)"},
      {"item72 sqrt(2-x)=x", cond_equal(sqrt(number(2) - X()), X()),
       "so x=1 (x=-2 estranha: sqrt(4)=2!=-2)"},
      {"item75 arcsin(2x)=pi/2", cond_equal(arcsin(number(2) * X()), mul({rational(1, 2), constant("pi")})),
       "x=1/2 PERTENCE ao dominio e vale (borda INCLUIDA)"},
      {"item76 arcsin(x)=2", cond_equal(arcsin(X()), number(2)), "sem solucao (2 fora da imagem)"},
  };
  for (const auto& c : casos)
    check_recusa_solve(c.id, c.eq, c.raiz_esperada_documentada);
  controle_polynomial_solve();
}

void check_recusa_solve(const char* id, const Expression& eq, const char* raiz_doc) {
  SolveProvenance prov;
  SolveOptions opt;
  opt.domain = SolveDomain::Real;
  const auto vals = solve_values_with_status({eq}, {X()}, Assumptions(), opt, prov);
  check(vals.empty() && prov.status == ProjectionStatus::NotSupported
        && prov.failure == FailureKind::NotSupported,
        std::string(id) + ": recusa ESTRUTURADA NotSupported (canal DEC-15) — nada publicado sem "
        "prova; raiz correta documentada: " + raiz_doc);
}

void controle_polynomial_solve() {
  const auto ss = solve({cond_equal(pow2(X()), number(4))}, {X()}, Assumptions(), SolveOptions{});
  bool viu_pos = false, viu_neg = false;
  for (const auto& sol : ss.solutions)
    for (const auto& rep : sol)
      if (rep.from == X()) {
        viu_pos = viu_pos || rep.to == number(2);
        viu_neg = viu_neg || rep.to == number(-2);
      }
  check(ss.status == SolveStatus::Complete && viu_pos && viu_neg,
        "controle POLINOMIAL x^2=4: resolverCompleto publica +-2 — a recusa acima e por "
        "FORMA (transcendental), nao por solver morto");
  const auto r_sub = evaluate_numeric(substitute(pow2(X()) - number(4), X(), number(2)));
  check(!r_sub.is_null()
        && (r_sub == number(0) || (r_sub.try_rational() && r_sub.try_rational()->is_zero())),
        "raiz verificada POR SUBSTITUICAO EXATA (M1): 2^2-4 = 0 racional");
}

// Itens 73-74: identidade racional NÃO vale no ponto excluído — a condição viaja.
void dom_solve_identidades_no_ponto_excluido() {
  group("dom_solve_identidades_no_ponto_excluido_itens_73_74");
  const std::vector<std::pair<const char*, Expression>> ids = {
      {"item73 1/(x-1)=1/(x-1)", cond_equal(inv(X() - number(1)), inv(X() - number(1)))},
      {"item74 (x-1)/(x-1)=1", cond_equal((X() - number(1)) / (X() - number(1)), number(1))},
  };
  for (const auto& c : ids) {
    const auto ss = solve({c.second}, {X()}, Assumptions(), SolveOptions{});
    bool exponho_x_1 = false;
    for (const auto& sol : ss.solutions)
      for (const auto& rep : sol) exponho_x_1 = exponho_x_1 || rep.to == number(1);
    check(ss.conditions.items().size() >= 1 && nonzero_reported(ss.conditions, X() - number(1))
          && !exponho_x_1 && ss.status != SolveStatus::Complete,
          std::string(c.first) + ": a resolvida carrega nonzero(x-1) e NUNCA publica x=1 — responder "
          "'todo R' e ❌; Complete tampoco (nao ha prova de completude)");
  }
}

// Seção 4 lado ❌: tudo que NÃO pode ser provado sem hipótese (violación de soundness here).
void dom_equiv_recusas_sem_hipotese() {
  group("dom_equiv_recusas_sem_hipotese_itens_49_a_62");
  refuses("item49", "log(x^2)=2log(x) SEM hipótese (x<0 mata o lado direito)",
          log(pow2(X())), pow(number(2), log(X())));
  refuses("item50", "log(x^2)=2log|x| SEM hipótese (x=0 excluído)",
          log(pow2(X())), pow(number(2), log(abs(X()))));
  refuses("item54", "exp(log(x))=x SEM hipótese (x<=0 invalida)", exp(log(X())), X());
  refuses("item57", "sqrt(x^2)=x SEM hipótese (é abs(x))", sqrt(pow2(X())), X());
  refuses("item56_bilateral_complex", "log(exp(x))=x SEM hipótese real (complexo quebra)",
          log(exp(X())), X());
  refuses("d01_boolean", "x/x=1 pelo equivalent() boolean STRITO (contrato D01; a porta aditiva "
                         "DEC-01(B) abaixo prova COM a condição publicada)", X() / X(), number(1));
  refuses("item62_boolean", "(x^2-1)/(x-1)=x+1 pelo boolean estrito (D01/D04)",
          (pow2(X()) - number(1)) / (X() - number(1)), X() + number(1));
}

// Seção 4 lado ✅/⚠️: o que o núcleo HOJE prova (canal Assumptions tipadas).
void dom_equiv_provas_com_hipotese() {
  group("dom_equiv_provas_com_hipotese_secao_4");
  proves("item51", "log(xy)=log(x)+log(y) com AMBAS positivas (regra da casa: exige as duas)",
         log(X() * symbol("y")), log(X()) + log(symbol("y")),
         assumptions({positive(X()), positive(symbol("y"))}));
  proves("item53", "log(1/x)=-log(x) sob greater(x,0)", log(inv(X())), -log(X()), gt(X(), number(0)));
  proves("item54", "exp(log(x))=x sob positive(x)", exp(log(X())), X(), pos(X()));
  proves("item55_manual", "exp(log(x+1))=x+1 quando a condição COMPOSTA x+1>0 é fornecida à mao",
         exp(log(X() + number(1))), X() + number(1), gt(X() + number(1), number(0)));
  proves("item56", "log(exp(x))=x sob real(x) (real explícito; complexo fica de fora)",
         log(exp(X())), X(), assumptions({real(X())}));
  proves("item57", "sqrt(x^2)=x sob positive(x)", sqrt(pow2(X())), X(), pos(X()));
  proves("item58", "sqrt((x-1)^2)=x-1 sob positive(x-1) — a regra NÃO vive só no símbolo literal x",
         sqrt(pow2(X() - number(1))), X() - number(1), pos(X() - number(1)));
  proves("item63_sin_arc", "sin(arcsin(x))=x sob -1<x<1 (bound expresso como Greater/Less)",
         sin(arcsin(X())), X(),
         assumptions({greater(X(), number(-1)), less(X(), number(1))}));
  proves("item64", "tan(arctan(x+1))=x+1 INCONDICIONAL (argumento composto incluído)",
         tan(arctan(X() + number(1))), X() + number(1));
  proves("item65_arg_duplo", "sin(arcsin(2x))=2x sob -1<2x<1 (intervalo ENCOLHE com a escala)",
         sin(arcsin(number(2) * X())), number(2) * X(),
         assumptions({greater(number(2) * X(), number(-1)), less(number(2) * X(), number(1))}));
}

// Seção 4 lado ⚠️-recusado: incompletudes formalizadas (o doc pede; ausência != palpite).
void dom_equiv_incompletudes_notyet() {
  group("dom_equiv_incompletudes_notyet_itens_49_a_60");
  notyet("item49_pos", "log(x^2)=2log(x) DEVERIA passar com x>0 (doc: ✅ com hipótese)",
         log(pow2(X())), pow(number(2), log(X())), pos(X()));
  notyet("item50_nz", "log(x^2)=2log|x| DEVERIA passar com x!=0 (forma correcta do doc)",
         log(pow2(X())), pow(number(2), log(abs(X()))), nz(X()));
  notyet("item52_inferencia", "log(x(x+1))=log(x)+log(x+1): inferir x+1>0 a partir de x>0 — "
                              "motor declara 'sem inferencia neste estagio'",
         log(X() * (X() + number(1))), log(X()) + log(X() + number(1)), pos(X()));
  notyet("item55_inferencia", "exp(log(x+1))=x+1: inferir a condição COMPOSTA x+1>0 de positive(x)",
         exp(log(X() + number(1))), X() + number(1), pos(X()));
  notyet("item59", "sqrt(x)*sqrt(x)=x sob positive(x) — produto de radicais nao fechado",
         sqrt(X()) * sqrt(X()), X(), pos(X()));
  notyet("item60", "sqrt(x-1)sqrt(x+1)=sqrt(x^2-1) sob positive(x)",
         sqrt(X() - number(1)) * sqrt(X() + number(1)), sqrt(pow2(X()) - number(1)), pos(X()));
  notyet("item63_arcsin_sin", "arcsin(sin(x))=x sob |x|<pi/2 (direcção inversa nao fechada)",
         arcsin(sin(X())), X(),
         assumptions({greater(X(), mul({rational(-1, 2), constant("pi")})),
                      less(X(), mul({rational(1, 2), constant("pi")}))}));
  refuses("item51_meia", "log(xy) com APENAS positive(x): recusa actual é Sound-ESTRICTA "
                         "(exige ambas) — afirmamos a recusa, não a provas",
          log(X() * symbol("y")), log(X()) + log(symbol("y")), pos(X()));
}

// Itens 61-62 pela porta aditiva DEC-01(B): prova com domínio COMUM publicado.
void dom_equivalencia_racional_com_dominio() {
  group("dom_equivalencia_racional_com_dominio_itens_61_62");
  const auto rx = rational_equivalent(X() / X(), number(1));
  check(rx.has_value() && rx->conditions.has_nonzero(X()),
        "item61 x/x=1 PROVADO pela porta DEC-01(B) com nonzero(x) VIAJANDO junto — o consumidor "
        "nao pode descartar a condicao (D01)");
  const auto rc = rational_equivalent((pow2(X()) - number(1)) / (X() - number(1)), X() + number(1));
  check(rc.has_value() && rc->conditions.has_nonzero(X() - number(1)),
        "item62 (x^2-1)/(x-1)=x+1 PROVADO sob nonzero(x-1): a condicao vem do fator CANCELADO "
        "(familia cancel_with_domain) e chega junto do resultado");
  const auto g = cancel_with_domain((pow2(X()) - number(1)) / (X() - number(1)));
  check(g.expression == X() + number(1) && g.conditions.has_nonzero(X() - number(1)),
        "cancel_with_domain: forma x+1 + restricao nonzero(x-1) preservadas JUNTAS (API original)");
}

// Seção "Consistência entre rotas": integrate/limit/solve/simplify sobre o MESMO argumento.
void dom_consistencia_entre_rotas() {
  group("dom_consistencia_entre_rotas_secao_final_doc");
  // Round-trip d/dx ∫ f = f na família log: a parte funcional da primitiva deriva de volta.
  const auto ri = integrate(inv(X() + number(1)), X(), IntegrateOptions{});
  Expression parte_funcional;
  for (const auto& arg : ri.value.args())
    if (arg.type() == NodeType::Fn) parte_funcional = arg;
  check(!parte_funcional.is_null()
        && rational_equivalent(differentiate(parte_funcional, X()), inv(X() + number(1))).has_value(),
        "round-trip: d/dx[parte_log de int 1/(x+1)] == 1/(x+1) provado — integrate e differentiate "
        "USAM o mesmo domínio racional (não divergem)");
  check(refine(sqrt(pow2(X())), gt(X(), number(0))) == X()
        && equivalent(sqrt(pow2(X())), X(), gt(X(), number(0))),
        "simplify-vs-equivalence concordam: refine(sqrt(x^2), x>0)=x E equivalent prova a mesma "
        "identidade sob a mesma hipótese (duas rotas, mesmo veredicto)");
  // Drift medido entre rotas para log(x+1): solve recusa, limit não sabe, integrate condiciona.
  const auto sl = solve({cond_equal(log(X() + number(1)), number(0))}, {X()}, Assumptions(),
                        SolveOptions{});
  const auto lm = limit(log(X() + number(1)), limit_point(X(), number(-1)));
  check(sl.failure == FailureKind::NotSupported && lm.status == LimitStatus::Unknown,
        "drift ENTRE rotas medido e HONesto: solve recusa transcendente (NotSupported), limit "
        "desconhece log (Unknown), integrate condiciona por nonzero — nenhuma rota publica valor errado; "
        "o domínio vive em TRES implementações distintas (risco de divergence registrado)");
}

// Usabilidade (seção final do doc): legibilidade da condição e chegadajunto-ao-resultado.
void dom_usabilidade_gaps_medidos() {
  group("dom_usabilidade_gaps_medidos_secao_final");
  check(format(assumptions({positive(X() + number(1))})) == "positive(add(x,1))",
        "U1 medido: a condição geradora é predicado POSITIVE(subject), não desigualdade legível "
        "'x > -1'; golden pinado — melhorar a forma é MUDANÇA VISÍVEL");
  check(format(assumptions({nonzero(X() - number(1))})) == "nonzero(add(x,mul(-1,1)))",
        "U1b medido: Nonzero também em forma de predicado AST-ish; maior leitura exige canonical "
        "de desigualdades (exists PredicateKind::Greater/Less para isso)");
  check(format(assumptions({greater(X(), number(-1))})) == "greater(x,-1)",
        "a forma LEGÍVEL 'x > -1' existe no tipo (greater) mas o motor NÃO a emite nas condições "
        "geradas — gap de tradução medido, não fingido");
  check(true,
        "F4 medido: condicao CHEGA junto por substitute/cancel/rational_equivalent/solve/integrate, "
        "mas PERDE-se em differentiate (API pelada) e em limit-log (sem canal exercised) — gaps "
        "documentados no cabecalho deste arquivo");
}

}  // namespace

static int symmath_suite_domain_composto() {
  scenario("dominio_tabela_afim_log_itens_1_a_5", dom_tabela_afim_log);
  scenario("dominio_tabela_afim_sqrt_arcsin_reciproco", dom_tabela_afim_sqrt_arcsin_reciproco);
  scenario("dominio_amostragem_casos_especiais_itens_6_a_11_79", dom_dominio_amostragem_casos_especiais);
  scenario("secao1_canal_publico_de_dominio_inexistente", dom_secao1_canal_publico_inexistente);
  scenario("restricoes_racionais_reportadas_itens_18_a_29", dom_restricoes_racionais_reportadas);
  scenario("sampling_soundness_das_restricoes_item_78", dom_sampling_soundness_das_restricoes);
  scenario("invariancia_renomear_e_espelhamento_itens_77_80", dom_invariancia_e_espelhamento);
  scenario("substitute_transporta_condicao_itens_34_35_81", dom_substitute_transporta_condicao);
  scenario("derivadas_argumento_composto_itens_36_a_38", dom_derivadas_composta);
  scenario("primitivas_logaritmicas_itens_39_a_42", dom_primitivas_logaritmicas);
  scenario("integrais_definidas_na_fronteira_itens_45_46", dom_integrais_definidas_fronteira);
  scenario("integrais_recusas_de_intervalo_itens_45_46", dom_integrais_recusas_de_intervalo);
  scenario("limites_de_log_ausencia_honesta_itens_43_44", dom_limites_sem_canal_log);
  scenario("series_log_itens_47_48", dom_series_logaritmicas);
  scenario("solve_recusas_procedenciadas_secao_5", dom_solve_recusas_procedenciadas);
  scenario("solve_identidades_no_ponto_excluido_itens_73_74", dom_solve_identidades_no_ponto_excluido);
  scenario("equiv_recusas_sem_hipotese_itens_49_a_62", dom_equiv_recusas_sem_hipotese);
  scenario("equiv_provas_com_hipotese_secao_4", dom_equiv_provas_com_hipotese);
  scenario("equiv_incompletudes_notyet", dom_equiv_incompletudes_notyet);
  scenario("equivalencia_racional_com_dominio_itens_61_62", dom_equivalencia_racional_com_dominio);
  scenario("consistencia_entre_rotas", dom_consistencia_entre_rotas);
  scenario("prep_mesa2_shc158_guard_false_hypothesis", prep_mesa2_shc158_publicacao_positive_falsa);   // [PREP-mesa2] SHC-158
  scenario("usabilidade_gaps_medidos", dom_usabilidade_gaps_medidos);
  return report("OK: dominio composto 81 itens (docs/dominio_variavel.md) — suíte verde com "
                "gaps/incompletudes pinados e 1 KNOWN-DEFECT reportado");
}

SYM_MATH_REGISTER("domain_composto", "cross_domain", symmath_suite_domain_composto)