// probe_series76.cpp — MATRIZ DE SÉRIES 76 (básicos + pegadinhas), spec do usuário.
// Worker 'matrizes-cruzadas' (posse única: tools/audit/, docs/reference/*).
// Uso: probe_series76.exe <series_76.jsonl> [--only ID]
// Verificação independente dos coeficientes vive em tools/audit/verify_series76.py (sympy/mpmath)
// e no teste de resíduo |f(h)−P(h)| — NUNCA na própria differentiate do CAS.
#include "symmath/symmath.hpp"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

using namespace symmath;

namespace {

Expression X() { return symbol("x"); }
Expression H() { return symbol("h"); }
Expression A() { return symbol("a"); }
Expression T() { return symbol("t"); }
Expression one_over(const Expression& e) { return number(1) / e; }

// Casos §7–§8 (sufixos 42..62): não há canal público de somas/convergência na API.
bool api_absent_case(const std::string& id) {
  const size_t pos = id.find('-');
  if (pos == std::string::npos) return false;
  const long num = std::strtol(id.c_str() + pos + 1, nullptr, 10);
  return num >= 42 && num <= 62;
}

std::string field(const std::string& line, const std::string& key) {
  const std::string token = "\"" + key + "\":\"";
  const size_t start = line.find(token);
  if (start == std::string::npos) return "";
  const size_t from = start + token.size();
  const size_t end = line.find('"', from);
  return line.substr(from, end - from);
}

std::string val(const Expression& e) { return e.is_null() ? "<null>" : format(e); }

void emit_taylor(const std::string& id, const std::string& expected, const Expression& f,
                 long long order, const Expression& point = Expression()) {
  const SeriesData data = series(f, X(), order, point);
  std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"series\","
              "\"order\":%lld,\"point\":\"%s\",\"body\":\"%s\"}\n",
              id.c_str(), expected.c_str(), data.order, val(data.expansion_point).c_str(),
              val(data.expression).c_str());
}

// Série DIRETA da diferença vs DIFERENÇA das séries (teste real do fold_sum/absorção BigO).
void emit_diff_route(const std::string& id, const std::string& expected, const Expression& f,
                     const Expression& g, long long order) {
  const SeriesData direct = series(make_add({f, make_mul({number(-1), g})}), X(), order);
  const SeriesData sa = series(f, X(), order);
  const SeriesData sb = series(g, X(), order);
  std::string via_diff = "<não-resolvida>";
  if (!sa.expression.is_null() && !sb.expression.is_null())
    via_diff = val(expand(make_add({normal_series(sa), normal_series(sb)})));
  std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"cancelamento\","
              "\"direta_order\":%lld,\"direta\":\"%s\",\"via-diferenca\":\"%s\"}\n",
              id.c_str(), expected.c_str(), direct.order, val(direct.expression).c_str(),
              via_diff.c_str());
}

Expression normalize_diff(const Expression& poly);
void properties_block(const std::string& id, const std::string& expected);

// Somas infinitas e raios (§7–§8): NÃO existe canal público de Sum/convergência na API.
void emit_api_absent(const std::string& id, const std::string& expected) {
  std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"sum/radius\","
              "\"measured\":\"API_ABSENT (sem canal público de somas/convergência)\"}\n",
              id.c_str(), expected.c_str());
}

void run(const std::string& id, const std::string& expected) {
  // §1 Maclaurin básicas (pedidas com ordem = primeiro expoente OMITIDO, convenção O exclusivo).
  if (id == "series76-01") emit_taylor(id, expected, exp(X()), 5);
  else if (id == "series76-02") emit_taylor(id, expected, sin(X()), 7);
  else if (id == "series76-03") emit_taylor(id, expected, cos(X()), 6);
  else if (id == "series76-04") emit_taylor(id, expected, log(make_add({number(1), X()})), 5);
  else if (id == "series76-05")
    emit_taylor(id, expected, one_over(make_add({number(1), make_mul({number(-1), X()})})), 4);
  else if (id == "series76-06")
    emit_taylor(id, expected, one_over(make_add({number(1), pow(X(), 2)})), 8);
  else if (id == "series76-07") emit_taylor(id, expected, sqrt(make_add({number(1), X()})), 5);
  else if (id == "series76-08")
    emit_taylor(id, expected, make_fn(FnKind::ArcTan, {X()}), 7);
  else if (id == "series76-09")
    emit_taylor(id, expected, make_fn(FnKind::ArcSin, {X()}), 7);
  else if (id == "series76-10") emit_taylor(id, expected, tan(X()), 7);
  else if (id == "series76-11a") emit_taylor(id, expected, sinh(X()), 7);
  else if (id == "series76-11b") emit_taylor(id, expected, cosh(X()), 6);
  else if (id == "series76-12")
    emit_taylor(id, expected, pow(make_add({number(1), X()}), A()), 4);
  // §2 Centro ≠ zero.
  else if (id == "series76-13") emit_taylor(id, expected, exp(X()), 4, number(1));
  else if (id == "series76-14") emit_taylor(id, expected, log(X()), 4, number(1));
  else if (id == "series76-15") emit_taylor(id, expected, sqrt(X()), 4, number(4));
  else if (id == "series76-16")
    emit_taylor(id, expected, sin(X()), 5, make_mul({pi(), rational(1, 2)}));
  else if (id == "series76-17") emit_taylor(id, expected, one_over(X()), 4, number(2));
  // §3 Cancelamento e ordem (rotas dupla: direta vs diferença).
  else if (id == "series76-18") emit_diff_route(id, expected, tan(X()), sin(X()), 7);
  else if (id == "series76-19") emit_diff_route(id, expected, sin(X()), X(), 7);
  else if (id == "series76-20")
    emit_diff_route(id, expected, exp(X()), make_add({number(1), X()}), 5);
  else if (id == "series76-21") {
    // Divisão por x²: rota DIRETA sobre o quociente (o denominador abaixa a ordem em 2).
    const SeriesData direto =
        series((number(1) - cos(X())) / pow(X(), number(2)), X(), 6);
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"divisao-ordem-baixa\","
                "\"direta_order\":%lld,\"direta\":\"%s\"}\n",
                id.c_str(), expected.c_str(), direto.order, val(direto.expression).c_str());
  } else if (id == "series76-22") {
    const SeriesData direto = series(sin(X()) / X(), X(), 6);
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"divisao-removivel\","
                "\"direta_order\":%lld,\"direta\":\"%s\"}\n",
                id.c_str(), expected.c_str(), direto.order, val(direto.expression).c_str());
  }
  else if (id == "series76-23")
    emit_taylor(id, expected,
                make_add({make_pow(sin(X()), number(2)), make_pow(cos(X()), number(2))}), 5);
  else if (id == "series76-24")
    emit_taylor(id, expected, sin(X()) / make_add({X(), make_mul({number(-1), sin(X())})}), 5);
  // §4 Composição.
  else if (id == "series76-25") emit_taylor(id, expected, exp(sin(X())), 5);
  else if (id == "series76-26") emit_taylor(id, expected, log(cos(X())), 8);
  else if (id == "series76-27a") emit_taylor(id, expected, sin(make_pow(X(), number(2))), 7);
  else if (id == "series76-27b") emit_taylor(id, expected, make_pow(sin(X()), number(2)), 7);
  else if (id == "series76-28") emit_taylor(id, expected, sqrt(make_add({number(1), pow(X(), 2)})), 6);
  else if (id == "series76-29") {
    // x^x em x=1 com h=x−1: medimos a série de exp(x*log(x)) centrada em 1 (rota honesta sem nó x^x).
    emit_taylor(id, expected, exp(make_mul({X(), log(X())})), 4, number(1));
  } else if (id == "series76-30") emit_taylor(id, expected, sin(make_mul({A(), X()})), 7);
  // §5 Laurent/polos.
  else if (id == "series76-31") emit_taylor(id, expected, one_over(X()), 3);
  else if (id == "series76-32") emit_taylor(id, expected, one_over(tan(X())), 6);
  else if (id == "series76-33") emit_taylor(id, expected, one_over(sin(X())), 6);
  else if (id == "series76-34")
    emit_taylor(id, expected, X() / (make_add({exp(X()), number(-1)})), 6);
  else if (id == "series76-35")
    emit_taylor(id, expected, one_over(make_add({number(1), make_mul({number(-1), X()})})), 3,
                number(1));
  // §6 Controles negativos.
  else if (id == "series76-36") emit_taylor(id, expected, log(X()), 5);
  else if (id == "series76-37") emit_taylor(id, expected, sqrt(X()), 5);
  else if (id == "series76-38") emit_taylor(id, expected, abs(X()), 5);
  else if (id == "series76-39")
    emit_taylor(id, expected, sin(one_over(X())), 5);
  else if (id == "series76-40") {
    emit_taylor(id, expected, exp(make_mul({number(-1), pow(one_over(X()), number(2))})), 5);
    const Expression chata = exp(make_mul({number(-1), pow(one_over(X()), number(2))}));
    std::printf("{\"id\":\"series76-40b\",\"expected\":\"RECUSA-em-equivalence\","
                "\"stage\":\"flatness\",\"equivalent_chata_0\":%s}\n",
                equivalent(chata, number(0)) ? "true(S1!)" : "false(ok)");
  } else if (id == "series76-41") {
    // Substituição FORA do raio: a série truncada em 2 NÃO pode "ser" o função (vale −1 lá).
    const SeriesData geom = series(one_over(make_add({number(1), make_mul({number(-1), X()})})), X(), 8);
    std::string avaliado = "<sem-corpo>";
    if (!geom.expression.is_null())
      avaliado = val(substitute(normal_series(geom), X(), number(2)));
    std::printf("{\"id\":\"%s\",\"expected\":\"RECUSA\",\"stage\":\"substituicao-fora-do-raio\","
                "\"serie_em_2\":\"%s\",\"funcao_real_em_2\":\"-1\",\"observacao\":\"motor não barra substituição manual\"}\n",
                id.c_str(), avaliado.c_str());
  }
  // §7 Somas infinitas + §8 raio: sem canal público (medir = documentar ausência estrutural).
  else if (api_absent_case(id)) emit_api_absent(id, expected);
  // §9 Cross-domínio séries×limites×integrais.
  else if (id == "series76-63" || id == "series76-64" || id == "series76-68") {
    const Expression numer = (id == "series76-63")   ? make_add({sin(X()), make_mul({number(-1), X()})})
                             : (id == "series76-64") ? make_add({tan(X()), make_mul({number(-1), sin(X())})})
                                                     : make_add({cos(X()), number(1), make_mul({rational(1, 2), pow(X(), 2)})});
    const Expression denom = (id == "series76-68") ? pow(X(), 4) : pow(X(), 3);
    const LimitResult r = limit(numer / denom, LimitPoint{X(), number(0)});
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"limite-via-rota-atual\","
                "\"measured\":\"%s/%s/%s\"}\n",
                id.c_str(), expected.c_str(), limit_status_name(r.status),
                failure_kind_name(r.failure), val(r.value).c_str());
  } else if (id == "series76-65") {
    // ∫₀ˣ e^{−t²}dt: rota série item-a-item exige integração de série pública; medir o que há.
    const IntegrationResult anti = integrate(exp(make_mul({number(-1), make_pow(T(), number(2))})), T(), IntegrateOptions{});
    std::ostringstream out;
    out << integration_status_name(anti.status) << "/" << failure_kind_name(anti.failure)
        << "/" << val(anti.value);
    std::printf("{\"id\":\"%s\",\"expected\":\"CALCULA\",\"stage\":\"integral-na-elementar\","
                "\"primitiva\":\"%s\"}\n", id.c_str(), out.str().c_str());
  } else if (id == "series76-66") {
    const NIntegrationResult num = nintegrate(sin(X()) / X(), {IteratedRange{X(), number(0), number(1)}});
    std::ostringstream out;
    std::string valor = "<nao-confiavel>";
    if (const auto tv = trusted_value(num.value)) out << *tv;
    else out << valor;
    out << "/" << numeric_status_name(num.status) << "/" << failure_kind_name(num.failure)
        << "/warn=" << num.warnings.size();
    std::printf("{\"id\":\"%s\",\"expected\":\"AUSENTACIA\",\"stage\":\"numerico-si1\","
                "\"measured\":\"%s\",\"esperado_a_mao\":\"~0.946083\"}\n",
                id.c_str(), out.str().c_str());
  } else if (id == "series76-67") {
    const SeriesData sin_ser = series(sin(X()), X(), 6);
    const SeriesData cos_ser = series(cos(X()), X(), 5);
    std::string derivada = "<sem-corpo>";
    if (!sin_ser.expression.is_null())
      derivada = val(normalize_diff(normal_series(sin_ser)));
    std::printf("{\"id\":\"%s\",\"expected\":\"CALCULA\",\"stage\":\"diff-termo-a-termo\","
                "\"d_sen\":\"%s\",\"cos_ate_ordem4\":\"%s\"}\n",
                id.c_str(), derivada.c_str(), val(cos_ser.expression).c_str());
  }
  // §10 Propriedades 69–76.
  else if (id >= "series76-69") properties_block(id, expected);
}

Expression normalize_diff(const Expression& poly) { return expand(poly); }

IntegrateOptions no_const_opts() {
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  return options;
}

void properties_block(const std::string& id, const std::string& expected) {
  if (id == "series76-69") {
    const SeriesData s1 = series(make_add({sin(X()), cos(X())}), X(), 5);
    const SeriesData sa = series(sin(X()), X(), 5);
    const SeriesData sb = series(cos(X()), X(), 5);
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"linearidade\","
                "\"f+g\":\"%s\",\"soma-partes\":\"%s\"}\n",
                id.c_str(), expected.c_str(), val(s1.expression).c_str(),
                (!sa.expression.is_null() && !sb.expression.is_null())
                    ? val(expand(make_add({normal_series(sa), normal_series(sb)}))).c_str()
                    : "<ausente>");
  } else if (id == "series76-70" || id == "series76-71") {
    const SeriesData f = series(sin(X()), X(), 6);
    std::string rot = "<sem-corpo>";
    if (!f.expression.is_null()) {
      const Expression d = (id == "series76-70")
                               ? expand(differentiate(normal_series(f), X()))
                               : expand(integrate(normal_series(f), X(), no_const_opts()).value);
      rot = val(d);
    }
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"%s\","
                "\"serie_sin_ordem6\":\"%s\",\"resultado\":\"%s\"}\n",
                id.c_str(), expected.c_str(), (id == "series76-70") ? "derivada-ordem-cai-1" : "integral-ordem-sobe-1",
                val(f.expression).c_str(), rot.c_str());
  } else if (id == "series76-72") {
    const SeriesData first = series(sin(X()), X(), 6);
    std::string second = "<sem-corpo>";
    if (!first.expression.is_null()) {
      const SeriesData again = series(normal_series(first), X(), 6);
      second = val(again.expression);
    }
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"idempotencia\","
                "\"primeira\":\"%s\",\"segunda\":\"%s\"}\n",
                id.c_str(), expected.c_str(), val(first.expression).c_str(), second.c_str());
  } else if (id == "series76-73") {
    const SeriesData centrada = series(log(X()), X(), 4, number(1));
    const Expression h = symbol("h");
    const SeriesData em_h = series(log(make_add({number(1), h})), h, 4);
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"mudanca-de-centro\","
                "\"log-x-em-1\":\"%s\",\"log-1+h-em-h\":\"%s\"}\n",
                id.c_str(), expected.c_str(), val(centrada.expression).c_str(),
                val(em_h.expression).c_str());
  } else if (id == "series76-74") {
    const SeriesData sx = series(sin(X()), X(), 5);
    const Expression t = symbol("t");
    std::string renomeada = "<sem-corpo>";
    if (!sx.expression.is_null()) {
      Expression corpo = normal_series(sx);
      for (const auto& par : {std::pair<Expression, Expression>{X(), t}})
        corpo = substitute(corpo, par.first, par.second);
      renomeada = val(corpo);
    }
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"renomear-variavel\","
                "\"sen-x\":\"%s\",\"sen-t\":\"%s\"}\n",
                id.c_str(), expected.c_str(), val(sx.expression).c_str(), renomeada.c_str());
  } else if (id == "series76-75") {
    const SeriesData grande = series(exp(X()), X(), 7);
    std::string trunca = "<sem-corpo>";
    if (!grande.expression.is_null())
      trunca = val(truncate_to_order(normal_series(grande), X(), 5));
    const SeriesData pequeno = series(exp(X()), X(), 5);
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"consistencia-de-ordem\","
                "\"ordem7\":\"%s\",\"truncada-em-5\":\"%s\",\"ordem5-direta\":\"%s\"}\n",
                id.c_str(), expected.c_str(), val(grande.expression).c_str(), trunca.c_str(),
                val(pequeno.expression).c_str());
  } else if (id == "series76-76") {
    // Aritmética de O nos DOIS sentidos (dedup de fold_sum apontado pela auditoria).
    const Expression o2 = big_o(X(), 2);   // O(x^2): expoente-base correto (não (x²)²).
    const Expression o3 = big_o(X(), 3);   // O(x^3).
    std::printf("{\"id\":\"%s\",\"expected\":\"%s\",\"stage\":\"aritmetica-de-O\","
                "\"O2\":\"%s\",\"O3\":\"%s\",\"O2+O2\":\"%s\",\"x*O2\":\"%s\","
                "\"O3-O3\":\"%s\"}\n",
                id.c_str(), expected.c_str(), val(o2).c_str(), val(o3).c_str(),
                val(expand(make_add({o2, o2}))).c_str(),
                val(expand(make_mul({X(), o2}))).c_str(),
                val(expand(make_add({o3, make_mul({number(-1), o3})}))).c_str());
  }
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    std::printf("uso: probe_series76.exe <jsonl> [--only ID]\n");
    return 1;
  }
  std::string only;
  if (argc >= 4 && std::string(argv[2]) == "--only") only = argv[3];
  std::ifstream in(argv[1]);
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    const std::string id = field(line, "id");
    const std::string expected = field(line, "expected");
    if (!only.empty() && id != only) continue;
    run(id, expected);
  }
  return 0;
}