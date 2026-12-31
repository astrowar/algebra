/* adapter_convert.cpp - texto -> Expression: conversao da AST do parser
 * (extraido de symmath_adapter.cpp na Fase 3 do refactor do REPL). */
#include "adapter_common.h"

char g_conv_detail[96];
const char* g_conv_detail_ptr = nullptr;
NumFail g_num_fail = NF_NONE;
ConvOutcome g_conv_outcome = CONV_OK;   /* modelo de processo unico: mesmo documentado em text_to_expr */
const char* g_conv_qualifier = nullptr; /* causa nomeada da recusa-de-avaliacao (snake_case curto) */
bool g_derivative_computed_mode = false;
/* [NDSOLVE/CONDIÇÕES] modo ligado só durante collect_call_args de ndsolve:
 * `y(0)` vira nó custom_function(y, {0}) em vez de recusa de catálogo fechado —
 * é a forma explícita de condição inicial (`y(0) == 1` = y no primeiro limite).
 * op_ndsolve valida nome/argumento/âncora; fora de ndsolve o catálogo segue fechado. */
bool g_bare_function_call_mode = false;

Expression normalize_basic(const Expression& e) {
  if (e.is_null()) return e;
  std::vector<Expression> kids;
  kids.reserve(e.args().size());
  for (const Expression& c : e.args()) kids.push_back(normalize_basic(c));
  const auto rat_mul = [](const Rational& a, const Rational& b) {
    return Rational(a.numerator() * b.numerator(), a.denominator() * b.denominator());
  };
  const auto rat_add = [](const Rational& a, const Rational& b) {
    return Rational(a.numerator() * b.denominator() + b.numerator() * a.denominator(),
                    a.denominator() * b.denominator());
  };
  const auto rat_expr = [](const Rational& r) { return rational(r.numerator(), r.denominator()); };
  if (e.type() == identity_of(AlgebraicNodeType::Mul)) {
    /* achata Muls aninhados (recursivo). Fundem-se SO racionais nao-unitarios
     * (|r| != 1): 1/2*2*x -> x*(...); -1*2*x fica -sin*2 (ordem do golden);
     * 2*3*x -> 6*x. Unidades (+-1) e fatores nao-racionais mantem posicao. */
    std::vector<Expression> flat;
    const auto collect_mul = [&](const Expression& k, auto&& self) -> void {
      if (k.type() == identity_of(AlgebraicNodeType::Mul)) {
        for (const Expression& sub : k.args()) self(sub, self);
      } else flat.push_back(k);
    };
    for (const Expression& k : kids) collect_mul(k, collect_mul);
    std::vector<Rational> nonunit;
    for (const Expression& f : flat) {
      if (const auto r = f.try_rational()) if (*r != Rational(1) && *r != Rational(-1)) nonunit.push_back(*r);
    }
    Rational merged_prod(1);
    if (nonunit.size() >= 2u) for (const Rational& x : nonunit) merged_prod = rat_mul(merged_prod, x);
    std::vector<Expression> out;
    bool inserted = false;
    for (const Expression& f : flat) {
      if (const auto r = f.try_rational()) {
        if (*r != Rational(1) && *r != Rational(-1)) {
          if (!inserted) {
            if (nonunit.size() >= 2u) {
              if (merged_prod == Rational(0)) return rat_expr(merged_prod);
              if (merged_prod != Rational(1)) out.push_back(rat_expr(merged_prod));
            } else out.push_back(f);
            inserted = true;
          }
        } else out.push_back(f);
      } else out.push_back(f);
    }
    if (out.empty()) return rat_expr(merged_prod);
    if (out.size() == 1u) return out[0];
    return make_mul(out);
  }
  if (e.type() == identity_of(AlgebraicNodeType::Add)) {
    /* achata Adds aninhados, preservando a ordem; racionais na primeira
     * posicao racional (soma se >=2, unico se 1); zeros dropados. */
    std::vector<Expression> flat;
    const auto collect_add = [&](const Expression& k, auto&& self) -> void {
      if (k.type() == identity_of(AlgebraicNodeType::Add)) {
        for (const Expression& sub : k.args()) self(sub, self);
      } else flat.push_back(k);
    };
    for (const Expression& k : kids) collect_add(k, collect_add);
    std::vector<Rational> rats;
    for (const Expression& f : flat) if (const auto r = f.try_rational()) rats.push_back(*r);
    std::vector<Expression> out;
    bool inserted = false;
    for (const Expression& f : flat) {
      if (const auto r = f.try_rational()) {
        if (!inserted) {
          if (rats.size() >= 2u) {
            Rational sum(0);
            for (const Rational& x : rats) sum = rat_add(sum, x);
            out.push_back(rat_expr(sum));
          } else if (*r != Rational(0)) out.push_back(f);
          inserted = true;
        }
      } else out.push_back(f);
    }
    if (out.size() == 1u) return out[0];
    return make_add(out);
  }
  if (e.type() == identity_of(AlgebraicNodeType::Pow) && kids.size() == 2u) {
    const std::optional<Rational> base = kids[0].try_rational();
    const std::optional<Rational> exp = kids[1].try_rational();
    if (base && exp && exp->is_integer() && exp->numerator().fits_long_long()) {
      const long long n = exp->numerator().to_long_long();
      if (n >= -1000 && n <= 1000) {
        if (n == 0) return rat_expr(Rational(1));
        /* 0^(-k) é singular: Rational(den, 0) aborta via reject. Deixa o Pow
         * intacto (medido: diff((((x*x)/(x-x))^3), x) dobrava x-x em 0 e
         * construía Pow(0, -1) -> SIGABRT). */
        if (base->is_zero() && n < 0) return e;
        Rational result(1);
        Rational factor = *base;
        if (n < 0) factor = Rational(base->denominator(), base->numerator());
        for (long long i = 0; i < (n > 0 ? n : -n); ++i) result = rat_mul(result, factor);
        return rat_expr(result);
      }
    }
  }
  return e;
}
std::string span_to_string(const sm_parse_ctx& ctx, const sm_node& nd) {
  return std::string(ctx.src + nd.text_off, nd.text_len);
}

bool copy_capped(const std::string& s, char* dst, size_t cap, bool* truncated) {
  size_t i = 0;
  if (truncated != NULL) {
    *truncated = false;
  }
  if (cap == 0) {
    return s.empty();
  }
  while (i + 1 < cap && i < s.size()) {
    dst[i] = s[i];
    i++;
  }
  dst[i] = '\0';
  if (i < s.size() && truncated != NULL) {
    *truncated = true;
  }
  return truncated == NULL || !*truncated;
}

/* Numero textual EXATO sem ponto flutuante no nucleo: digitos + '.' + expoente
 * viram RACIONAL pela propria biblioteca (motor decide; aqui so transporta).
 * Estouro de long long e recusa honesta, nunca palpite. [DEC-49-Q3] O teto e
 * long long (64 bits) — NAO `long` (32 bits no MinGW/Windows): com `long`,
 * 2147483648 e 0.866025403123 estouravam e viravam recusa espuria. */
Expression number_from_text(const std::string& t, bool* ok) {
  *ok = true;
  g_num_fail = NF_NONE;
  std::string digits;
  long scale_exp = 0;
  size_t i = 0;
  bool seen_dot = false;
  long frac_digits = 0;
  for (; i < t.size(); i++) {
    char c = t[i];
    if (c >= '0' && c <= '9') {
      digits += c;
      if (seen_dot) {
        frac_digits++;
      }
      continue;
    }
    if (c == '.') {
      if (seen_dot) {
        *ok = false;
        return Expression();
      }
      seen_dot = true;
      continue;
    }
    if (c == 'e' || c == 'E') {
      break;
    }
    *ok = false;
    return Expression();
  }
  if (digits.empty()) {
    *ok = false;
    return Expression();
  }
  bool has_exponent = false;
  if (i < t.size()) { /* expoente opcional */
    has_exponent = true;
    i++;
    long sign = 1;
    if (i < t.size() && (t[i] == '+' || t[i] == '-')) {
      if (t[i] == '-') {
        sign = -1;
      }
      i++;
    }
    long exp_val = 0;
    bool any = false;
    for (; i < t.size(); i++) {
      if (t[i] < '0' || t[i] > '9') {
        *ok = false;
        return Expression();
      }
      if (exp_val > 100000) {
        g_num_fail = NF_DECIMAL_RANGE; /* expoente: origem decimal, nunca inteiro */
        *ok = false;
        return Expression();
      }
      exp_val = exp_val * 10 + (t[i] - '0');
      any = true;
    }
    if (!any) {
      *ok = false;
      return Expression();
    }
    scale_exp = sign * exp_val;
  }
  scale_exp -= frac_digits;
  /* numerador = digits como long long com guarda de estouro */
  long long num = 0;
  for (size_t k = 0; k < digits.size(); k++) {
    if (num > (LLONG_MAX - (digits[k] - '0')) / 10) {
      /* mantissa com '.' ou expoente = decimal; so digitos inteiros puros ficam NF_RANGE */
      g_num_fail = (seen_dot || has_exponent) ? NF_DECIMAL_RANGE : NF_RANGE;
      *ok = false;
      return Expression();
    }
    num = num * 10 + (digits[k] - '0');
  }
  if (scale_exp >= 0) {
    for (long k = 0; k < scale_exp; k++) {
      if (num > LLONG_MAX / 10) {
        g_num_fail = NF_DECIMAL_RANGE; /* expansao do expoente (scale_exp so positivo via expoente) */
        *ok = false;
        return Expression();
      }
      num *= 10;
    }
    return rational(num, 1);
  }
  {
    long long den = 1;
    for (long k = 0; k < -scale_exp; k++) {
      if (den > LLONG_MAX / 10) {
        g_num_fail = NF_DECIMAL_RANGE; /* denominador 10^-scale_exp: fracao decimal ou expoente negativo */
        *ok = false;
        return Expression();
      }
      den *= 10;
    }
    return rational(num, den);
  }
}

bool conv_refuse(const char* qualifier) {
  g_conv_outcome = CONV_OP_REFUSED;
  g_conv_qualifier = qualifier;
  return false;
}

bool name_span_eq(const char* a, unsigned la, const char* b) {
  if (la != (unsigned)strlen(b)) return false;
  for (unsigned t = 0u; t < la; t++) {
    if (a[t] != b[t]) return false;
  }
  return true;
}

/* Coleta os argumentos de uma chamada ja convertidos (criancas do no FN). */
bool collect_call_args(const sm_parse_ctx& pc, const sm_node& nd,
                       std::vector<Expression>& args) {
  args.clear();
  for (unsigned j = 0; j < nd.n_kids; j++) {
    Expression a;
    if (!convert(pc, pc.kids[nd.kids_off + j], &a)) {
      return false;
    }
    args.push_back(a);
  }
  return true;
}

/* Slot inteiro >= lo a partir de um no convertido (ordem de diff, grau de series).
 * Dobra subárvores puramente numéricas primeiro: '2/2', '1+1' e '2.0' são inteiros
 * (try_rational só reconhece nó Rational; '1/2' chega como Pow(2,-1)). */
bool conv_int_arg(const Expression& e, long lo, long* out) {
  const Expression folded = fold_if_pure_numeric(e);
  const auto rat = folded.try_rational();
  if (!rat || !rat->is_integer() || !rat->numerator().fits_long_long()) {
    return false;
  }
  const long long v = rat->numerator().to_long_long();
  if (v < static_cast<long long>(lo)) {
    return false;
  }
  *out = static_cast<long>(v);
  return true;
}

bool parse_int_slot(const char* text, long long lo, long long* out) {
  Expression e;
  sm_err_cat cat = SYM_ERR_NONE;
  if (!text_to_expr(text, &e, &cat)) return false;
  const Expression folded = fold_if_pure_numeric(e);
  const auto rat = folded.try_rational();
  if (!rat || !rat->is_integer() || !rat->numerator().fits_long_long()) return false;
  const long long v = rat->numerator().to_long_long();
  if (v < lo) return false;
  *out = v;
  return true;
}

/* [UIW/G2/E6] Construtor de ranges para a forma-RANGES-LISTA do intg (forma-expressão).
 * Recebe SOMENTE os argumentos-de-ranges (o integrando NÃO está nesta lista — as duas portas
 * cortam ele antes de chamar). Dois formatos fechados (docs ui/docs/grammar.md): R1 listas
 * completas [v,lo,hi] (>=1); R2 pares (variável, [lo,hi]). Mistura/tamanho/slot '@' ⇒ false +
 * causa nomeada append-only da borda (literal ≤ SYM_UI_MAX_QUAL=64 medido). Nada decide matemática:
 * só forma; ordem/validade das faixas são da lib (integrate_iterated), cujos literais tipados
 * chegam verbatim à tela. */
bool conv_ranges_from_call_args(const std::vector<Expression>& range_args,
                                std::vector<IteratedRange>* ranges,
                                const char** refusal) {
  ranges->clear();
  if (refusal != nullptr) *refusal = "intg_range_shape_invalid";
  if (range_args.empty()) return false;
  const bool r1 = is_list(range_args[0]) && range_args[0].args().size() == 3u;
  if (r1) {
    for (std::size_t k = 0u; k < range_args.size(); k++) {
      if (!is_list(range_args[k]) || range_args[k].args().size() != 3u) return false;
      const std::vector<Expression> items = range_args[k].args(); /* cópia nomeada: lição FIX-UAF */
      if (const auto var_refusal = unbound_variable_refusal(items[0])) {
        if (refusal != nullptr) *refusal = *var_refusal;
        return false;
      }
      ranges->push_back(IteratedRange{items[0], items[1], items[2]});
    }
    return !ranges->empty();
  }
  /* R2: pares (var, [lo,hi]) cobrindo TODOS os argumentos-de-ranges */
  std::size_t k = 0u;
  while (k < range_args.size()) {
    if (k + 1u >= range_args.size()) return false;
    if (is_list(range_args[k]) || !is_list(range_args[k + 1u]) ||
        range_args[k + 1u].args().size() != 2u) {
      return false;
    }
    if (const auto var_refusal = unbound_variable_refusal(range_args[k])) {
      if (refusal != nullptr) *refusal = *var_refusal;
      return false;
    }
    const std::vector<Expression> bounds = range_args[k + 1u].args();
    ranges->push_back(IteratedRange{range_args[k], bounds[0], bounds[1]});
    k += 2u;
  }
  return !ranges->empty();
}

/* Tabela das ops-de-expressao registradas nesta fatia; espelha o catalogo do parser.
 * A ANTI-regressao (test_universal_expr) percorre comando×catalogo×tabela e cobra paridade. */
bool is_expression_op_name(const std::string& n) {
  static const char* const kExprOps[] = {"diff", "intg", "lim", "taylor", "sum", "product", "solve", "at", "dsolve", "fix",
                                         "simplify", "expand", "factor", "factor_complex", "together", "apart",
                                         "cancel", "texp", "treduce", "numv",
                                         /* [EXPAND-SIMPLIFY] família expand/simplify */
                                         "full_simplify", "expand_all", "trig_factor",
                                         "function_expand", "power_expand", "complex_expand",
                                         "refine", "piecewise_expand",
                                         /* [REDUCE] Reduce como forma-expressão */
                                         "reduce",
                                         /* [SPEC-A4/LN-ALIAS] alias longo append-only de numv */
                                         "numeric", "substitute",
                                         "roots", "find_root", "n_sum", "n_product",
                                         "n_integrate", "optimize",
                                         /* [SPRINT-1/F1] geometria de vetores (lista literal [a,b,c]) */
                                         "cross", "norm_sq", "norm", "angle_cos", "project_onto",
                                         "vadd", "vsub",
                                         /* [SPRINT-1/F2] paridade/continuidade (veredito-átomo) */
                                         "parity", "classify_continuity_at",
                                         /* [SPRINT-2] analyze_rational + recurrence (forma-expressão das faces novas) */
                                         "analyze_rational", "recurrence",
                                         /* [UI-FACEMAT/gap7] núcleo matricial sobre listas-aninhadas
                                          * (det/dot/matmul/inverse/transpose): Expressão-própria sem CMD histórico —
                                          * MESMA classificação de cross/norm/geometria (não-comando ⇒ fora da tabela
                                          * exportada comando-espelho; visível no doc ui/docs/grammar.md). */
                                         "det", "dot", "matmul", "inverse", "transpose",
                                         "rank", "permanent", "adjugate", "minor", "cofactor",
                                         "nullspace", "columnspace", "rowspace",
                                         /* [UI-R1/MULTIVAR] ondas R1: as 8 portas multivariadas do SPRINT-1
                                          * (vector_ops.hpp) como FORMA-EXPRESSÃO própria — mesma classificação
                                          * de cross/norm/matriz (não-comando ⇒ fora da tabela exportada
                                          * comando-espelho; visível no doc ui/docs/grammar.md). */
                                         "grad", "jac", "hess", "divergence", "curl",
                                         "scalar_curl", "classify_critical_point",
                                         /* [AUDIT-a9/TAYLOR-FACE] alias de face de series em torno de 0:
                                         * taylor(f,x,n) ≡ series(f,x,0,n) — mesma máquina SeriesData,
                                         * zero motor novo (gap a9 da auditoria REPL). */
                                         "taylor",
                                         /* [AUDIT-a11/FACES-CX] conjugado e módulo de complexos em Q(i):
                                         * conj/abs_c sobre faces pontuais já públicas na lib
                                         * (algebra/complex.hpp: complex_conjugate/complex_abs); nó Complex
                                         * já circula na AST desde D28/D29 — só falta a face (gap a11). */
                                         "conj", "abs_c",
                                         /* [REPL-COV] linalg: autovalores/autovetores/charpoly/LP */
                                         "eigenvalues", "eigenvectors", "charpoly",
                                         "lp_minimize", "lp_maximize",
                                         /* [REPL-COV] faces polinomiais/estruturais/numéricas */
                                         "gcd", "lcm", "numerator", "denominator", "degree", "coefficient",
                                         "collect", "part", "first", "last", "min", "max", "argmin", "argmax", "map", "lt", "le", "gt", "ge", "select", "where", "groebner", "find_maximum",
                                         "roots_system", "ndsolve", "ode_series", "logistic",
                                         "transform",
                                         /* [ASSUMPTIONS-REPL] hipóteses guardáveis/consultáveis */
                                         "assumptions", "ask", "assuming",
                                         /* [APPROX-UNC] approx(valor, eps) aninhado: devolve
                                          * Approximate{Numeric{v, eps}}; aritmetica propaga
                                          * a cota (folha do numv_eval usa o erro armazenado). */
                                         "approx",
                                         /* [SUM-PROD-EXP] faces satélite de sum_product.hpp: fábricas
                                          * de polinômios ortogonais, toolkit combinatório/inteiro,
                                          * gosper/guess e acessores de nós Sum/Product. */
                                         "legendre_p", "chebyshev_t", "chebyshev_u", "hermite_h",
                                         "laguerre_l", "factorial", "binomial_coefficient",
                                         "primeQ", "is_prime", "euler_phi",
                                         "finite_difference", "hyperexpand", "gosper", "guess",
                                         "sum_term", "sum_index", "sum_lower", "sum_upper"};
  for (const char* k : kExprOps) {
    if (n == k) return true;
  }
  return false;
}

/* [UI-FACEMAT/gap7] LEITURA DECLARADA lista-aninhada → Matrix nas faces do núcleo matricial.
 * BUG-07 proíbe ler List-aninhada SEM tag sob hipótese NÃO declarada — aqui a sintaxe DECLAREA o
 * contrato: nestas cinco faces ([det/dot/matmul/inverse/transpose]) uma nested-list é UMA MATRIZ,
 * publicado como lista-aninhada. A validação AQUI (mesma disciplina de cross/norm: "dimensões e tamanhos são
 * validados AQUI antes da face pública") existe porque Matrix::from_rows REJEITA por trap (abort) em
 * entrada irregular — chegar lá seria morte da sessão, não recusa nomeada:
 *   arg não-list/vazio          → matrix_required
 *   linha que não é lista       → matrix_row_not_a_list   (lista rasante pinada no corpus)
 *   larguras desiguais          → matrix_rows_not_uniform
 * Após este gate from_rows NÃO pode trapar (retangularidade já provada na borda). */
bool conv_matrix_arg(const Expression& e, Matrix* out, const char** refusal) {
  if (!is_list(e) || e.args().empty()) {
    *refusal = "matrix_required";
    return false;
  }
  const std::vector<Expression> rows_in = e.args(); /* UM temporário por chamada (trap do cross: args()
                                                     * devolve vector POR VALOR — dois chamados dariam origens distintas) */
  std::vector<Vector> rows;
  rows.reserve(rows_in.size());
  std::size_t width = 0;
  bool first = true;
  for (const Expression& row_expr : rows_in) {
    if (!is_list(row_expr) || row_expr.args().empty()) {
      *refusal = "matrix_row_not_a_list";
      return false;
    }
    const std::vector<Expression> items = row_expr.args();
    if (first) {
      width = items.size();
    } else if (items.size() != width) {
      *refusal = "matrix_rows_not_uniform";
      return false;
    }
    rows.emplace_back(items.begin(), items.end());
    first = false;
  }
  /* from_rows REVALIDA retangularidade e traparia em irregular — mas este gate já provou
   * larguras uniformas + linhas não-vazias, logo o caminho de rejeição é inatingível daqui. */
  *out = value_of(Matrix::from_rows(rows));
  return true;
}

/* [UI-R1/MULTIVAR] LEITOR DECLARADO da lista-de-variáveis [x,y,..] → DiffVar (ordem padrão 1).
 * Contrato da borda (medido na lib antes de projetar): LISTA VAZIA passa — quem a nomeia é a lib
 * ('vector_ops_empty_vars', literal canônico append-only reusado verbatim); o que a borda exige é
 * FORMA: não-lista e elemento-não-símbolo são confusão de chamada, nomeadas aqui.
 * Literais novos append-only (registro central: ui/docs/grammar.md + INDEX do corpus): */
bool conv_vars_arg(const Expression& vars_node, std::vector<DiffVar>* out_vars, const char** refusal) {
  if (!is_list(vars_node)) {
    *refusal = "vars_not_a_list";
    return false;
  }
  const std::vector<Expression> items = vars_node.args(); /* UM temporário por chamada (trap do cross) */
  out_vars->clear();
  for (const Expression& item : items) {
    if (item.type() != identity_of(AtomicNodeType::Symbol)) {
      *refusal = "vars_not_symbols";
      return false;
    }
    out_vars->push_back(diff_var(item));
  }
  return true;
}

std::optional<const char*> unbound_variable_refusal(const Expression& candidate) {
    if (is_kind(candidate.type(), AtomicNodeType::Symbol)) {
  return std::nullopt;
  } else if (is_kind(candidate.type(), AtomicNodeType::Constant)) {
  return "variable_expected_got_constant";
  } else if (is_kind(candidate.type(), NumericNodeType::Rational) || is_kind(candidate.type(), NumericNodeType::Approximate) || is_kind(candidate.type(), NumericNodeType::Extended)) {
  return "variable_expected_got_value";
  } else if (is_kind(candidate.type(), FunctionalNodeType::Fn)) {
  return "variable_expected_got_function";
  } else {
   return "variable_expected_got_operator";
  }

}

/* FORMA DE PUBLICAÇÃO do resultado matricial: List-aninhada canônica list(list(..),list(..)) —
 * a MESMA apresentação das geometrias de vetor (cross devolve list(...)); o nó autodescritivo
 * Matrix(r,c,..) é detalhe interno da ponte lib↔AST, não é superfície REPL. */
Expression matrix_as_nested_list(const Matrix& m) {
  std::vector<Expression> data;
  const std::vector<Vector>& rows = m.rows_data();
  data.reserve(rows.size());
  for (const Vector& r : rows) {
    data.push_back(list(std::vector<Expression>(r.begin(), r.end())));
  }
  return list(data);
}

bool convert_number(const sm_parse_ctx& pc, const sm_node& nd, Expression* out) {
  bool ok = false;
  g_conv_detail_ptr = nullptr;   /* detalhe sempre fresco: recusa anterior nunca vaza */
  const std::string raw = span_to_string(pc, nd);
  if (!raw.empty() && raw[0] == '~') {
    /* [APPROX-INPUT] '~1.200' = 1.200 +- 0.001: incerteza implicita de uma
     * unidade na ultima casa exibida (escala do expoente inclusa). */
    bool neg = raw.size() > 1u && raw[1] == '-';
    Expression e = number_from_text(neg ? raw.substr(2) : raw.substr(1), &ok);
    if (!ok) return false;
    const auto rat = e.try_rational();
    if (!rat || !rat->numerator().fits_long_long() || !rat->denominator().fits_long_long()) {
      return conv_refuse("approx_fora_do_alcance");
    }
    long frac_digits = 0;
    const char* dot = std::strchr(raw.c_str() + 1, '.');
    const char* exp_pos = std::strchr(raw.c_str() + 1, 'e');
    const char* exp_pos2 = std::strchr(raw.c_str() + 1, 'E');
    if (exp_pos2 && (!exp_pos || exp_pos2 < exp_pos)) exp_pos = exp_pos2;
    if (dot && (!exp_pos || dot < exp_pos)) {
      const char* end = exp_pos ? exp_pos : raw.c_str() + raw.size();
      frac_digits = (long)(end - dot - 1);
    }
    long exp_val = 0;
    if (exp_pos) {
      exp_val = std::strtol(exp_pos + 1, nullptr, 10);
    }
    const long scale_exp = exp_val - frac_digits; /* expoente da ultima casa */
    double v = static_cast<double>(rat->numerator().to_long_long()) /
               static_cast<double>(rat->denominator().to_long_long());
    if (neg) v = -v;
    double err = 1.0;
    for (long k = 0; k < -scale_exp; k++) err /= 10.0;
    for (long k = 0; k < scale_exp; k++) err *= 10.0;
    if (!std::isfinite(v) || !(err > 0.0) || !std::isfinite(err)) {
      return conv_refuse("approx_fora_do_alcance");
    }
    *out = approximate(v, err);
    return true;
  }
  Expression e = number_from_text(raw, &ok);
  if (!ok) {
    if (g_num_fail == NF_DECIMAL_RANGE) {
      /* [L-E5] literal DECIMAL fora de alcance (expoente/scale_exp/fracao): token proprio
       * append-only, nunca rotulado como inteiro. Mesma disciplina de coluna do SHC-174. */
      snprintf(g_conv_detail, sizeof(g_conv_detail), "coluna %u", (unsigned)(nd.text_off + 1u));
      g_conv_detail_ptr = g_conv_detail;
      return conv_refuse("decimal_fora_do_alcance");
    }
    if (g_num_fail == NF_RANGE) {
      /* [SHC-174/DEC-49-Q3] so digitos inteiros puros: recusa NOMEADA + coluna posicional
       * (arbitragem do dono). Formatos invalidos seguem no canal antigo (mutos). */
      snprintf(g_conv_detail, sizeof(g_conv_detail), "coluna %u", (unsigned)(nd.text_off + 1u));
      g_conv_detail_ptr = g_conv_detail;
      return conv_refuse("integer_fora_do_alcance");
    }
    return false;
  }
  *out = e;
  return true;
}

bool convert_symbol(const sm_parse_ctx& pc, const sm_node& nd, Expression* out) {
  std::string name = span_to_string(pc, nd);
  if (name == "pi") {
    *out = pi();
    return true;
  }
  if (name == "e") {
    *out = euler();
    return true;
  }
  if (name == "I") {
    *out = imaginary_unit();  /* identidade canônica da lib: constant("I") */
    return true;
  }
  if (name == "gamma") {
    *out = constant("gamma");   /* constante de Euler–Mascheroni (∫₀^∞ log(x)·e^{−x} = −γ) */
    return true;
  }
  if (name == "infinity" || name == "oo" || name == "inf") {
    *out = positive_infinity();   /* literal Extended da casa; -infinity/-oo/-inf chegam como Mul(-1, infinity) */
    return true;
  }
  /* Limite de Identifier (31) é recusa de API, não abort: nomes de entrada
   * mais longos recusam aqui, antes de symbol() chamar trap(). */
  if (name.size() > symmath::Identifier::max_length) return false;
  *out = symbol(name);
  return true;
}

/* Aridade do catalogo FnKind (mesma tabela duplicada em adapter_ops.cpp para
 * map/apply: o header comum nao declara o helper). Fora das especies
 * bivariadas/quadrivariadas toda entrada do catalogo e monocular. */
static bool fn_kind_arity_ok(FnKind kind, std::size_t argc) {
  switch (kind) {
    case FnKind::ZetaDeriv: return argc == 1 || argc == 2;
    case FnKind::Binomial: case FnKind::PolyGamma: case FnKind::Beta:
    case FnKind::BesselJ: case FnKind::BesselY:
      return argc == 2;
    case FnKind::Hypergeometric2F1: return argc == 4;
    case FnKind::HarmonicNumber: return argc == 1 || argc == 2;
    case FnKind::None: return false;
    default: return argc == 1;
  }
}

bool convert_fn(const sm_parse_ctx& pc, const sm_node& nd, Expression* out) {
  std::vector<Expression> args;
  unsigned j;
  /* [DSOLVE/D] D(f,x[,n]) vira NÓ DE DERIVAÇÃO, nunca valor calculado (ver bloco da rota por equação).
   * Aridade fora de {2,3} ou ordem não-inteira/negativa são recusa nomeada. */
  if (span_to_string(pc, nd) == "D") {
    /* [D-RECUSA-NOMEADA] Lei da casa: toda recusa carrega literal canônico — o canal genérico cru
     * ('entrada invalida') sem causa violou o dono nos casos D(D(y,x)/8.1) e D(1.2*D(y,x)). Causa
     * medida: estas bordas retornavam false SEM conv_refuse, então g_conv_qualifier ficava vazio.
     * Literais apêndice (append-only): D(f) unário é matematicamente INDEFINIDO (não há variável
     * independente — não se inventa um); ordem de D exige INTEIRO ≥0 (0 = identidade já pinado). */
    if (nd.n_kids < 2u) return conv_refuse("derivative_missing_variable");
    if (nd.n_kids > 3u) return conv_refuse("derivative_arity");
    /* [FTC-1] D(intg(f,x),x) == f(x): FTC parte 1, interceptada ANTES de
     * avaliar o intg (avaliado, o integrando some e só resta derivar a
     * primitiva pela regra da cadeia — forma crua 1/2*2*x*(-2+x^2)^-1).
     * Só forma indefinida de 2 argumentos e ordem 1; variável de integração
     * igual (texto) à de D. Definidas/movidas seguem pela derivação normal. */
    if (g_derivative_computed_mode && nd.n_kids >= 2u) {
      const sm_node& head_kid = pc.nodes[pc.kids[nd.kids_off]];
      if (span_to_string(pc, head_kid) == "intg" && head_kid.n_kids == 2u) {
        long long ftc_order = 1;
        bool ftc_order_ok = true;
        if (nd.n_kids == 3u) {
          Expression order_expr;
          if (!convert(pc, pc.kids[nd.kids_off + 2], &order_expr)) return false;
          const auto rat = order_expr.try_rational();
          if (!rat || !rat->is_integer() || !rat->numerator().fits_long_long())
            return conv_refuse("derivative_order_invalid");
          ftc_order = rat->numerator().to_long_long();
          if (ftc_order < 0) return conv_refuse("derivative_order_invalid");
          ftc_order_ok = (ftc_order == 1);
        }
        if (ftc_order_ok &&
            span_to_string(pc, pc.nodes[pc.kids[head_kid.kids_off + 1]]) ==
                span_to_string(pc, pc.nodes[pc.kids[nd.kids_off + 1]])) {
          Expression integrand;
          if (!convert(pc, pc.kids[head_kid.kids_off], &integrand)) return false;
          if (!integrand.is_null()) {
            *out = integrand;
            return true;
          }
        }
      }
    }
    Expression func, variable, order_expr;
    if (!convert(pc, pc.kids[nd.kids_off], &func)) return false;
    if (!convert(pc, pc.kids[nd.kids_off + 1], &variable)) return false;
    long long order = 1;
    if (nd.n_kids == 3u) {
      if (!convert(pc, pc.kids[nd.kids_off + 2], &order_expr)) return false;
      const auto rat = order_expr.try_rational();
      if (!rat || !rat->is_integer() || !rat->numerator().fits_long_long())
        return conv_refuse("derivative_order_invalid");
      order = rat->numerator().to_long_long();
      if (order < 0) return conv_refuse("derivative_order_invalid");
    }
    if (func.is_null() || variable.is_null()) return false;
    if (g_derivative_computed_mode) {
      /* [D-AVULSO] rota de EXPRESSÃO avaliada: D dobra em derivação REAL (mesma fábrica de diff).
       * ordem 0 é identidade por construção; ausência da prova vai pelo canal nomeado (nunca palpite).
       * [D-ZERO-BLINDAGEM] símbolo livre derivado ⇒ recusa acionável (mesmo critério e literal do
       * gate 'diff' — paridade comando↔expressão cobrada pelo guard test_universal_expr).
       * [DECL-FIRST/declare] símbolo DECLARADO na sessão ⇒ nó FORMAL derivative(func,{ordem}). */
      if (func.type() == identity_of(AtomicNodeType::Symbol)) {
        if (declared_function_name(func)) {
          /* [DECL-FIRST/F2] mesmo critério do gate anterior: via lib quando há variável. */
          const char* rsn1 = nullptr;
          bool cov1 = false;
          Expression ext1;
          if (declared_hypothesized_diff(func, variable, order, &ext1, &rsn1, &cov1) && cov1) {
            *out = ext1;
            return true;
          }
          if (cov1) {
            if (rsn1 != nullptr) return conv_refuse(rsn1);
            return conv_refuse("differentiate_absent");
          }
          *out = derivative_term(func, {order});
          return true;
        }
        return conv_refuse("function_status_undeclared");
      }
      if (order == 0) {
        *out = func;
        return true;
      }
      /* [DECL-FIRST/F2] via lib com hypotheses EXPLÍCITAS (Leibniz completa — substitui a
       * construção parcial do lote 199; paridade com os outros dois gates); construction
       * local segue só p/ declarações antigas sem variável (compat retroativa). */
      {
        const char* rsn = nullptr;
        bool covered = false;
        Expression ext;
        if (declared_hypothesized_diff(func, variable, order, &ext, &rsn, &covered)) {
          *out = ext;
          return true;
        }
        /* ver gate anterior: extend só para declarações antigas sem variável. */
        if (!covered && formal_differentiation_extend(func, order, variable, &ext)) {
          *out = ext;
          return true;
        }
        if (rsn != nullptr) return conv_refuse(rsn);
        const Result<Expression> diff_result = differentiate(func, variable, order);
        if (!ok(diff_result)) return conv_refuse("differentiate_absent");
        /* [D-NORM-BASICA] saida de D/diff normalizada (so fold racional):
         * 1/2*2*x*(-2+x^2)^-1 -> x*(-2+x^2)^-1. */
        *out = normalize_basic(value_of(diff_result));
        return true;
      }
    }
    *out = derivative_term(func, {order});
    return true;
  }
  /* [ROUNDTRIP-DERIVATIVE] 'derivative(f,[ordens...])': forma canonica do no
   * Derivative inerte (format de derivative_term). Segundo argumento deve ser
   * lista (colchetes) de ordens inteiras >= 0; monta o mesmo no formal que
   * D(f,x,n) produz, sem avaliar. Aridade/ordem fora disso: recusa nomeada. */
  if (span_to_string(pc, nd) == "derivative") {
    if (nd.n_kids != 2u) return conv_refuse("derivative_arity");
    Expression func;
    if (!convert(pc, pc.kids[nd.kids_off], &func)) return false;
    const sm_node& orders_nd = pc.nodes[pc.kids[nd.kids_off + 1u]];
    if (orders_nd.kind != SYM_N_LIST) return conv_refuse("derivative_orders_invalid");
    std::vector<long long> orders;
    for (unsigned j = 0; j < orders_nd.n_kids; ++j) {
      Expression ord;
      if (!convert(pc, pc.kids[orders_nd.kids_off + j], &ord)) return false;
      const auto rat = ord.try_rational();
      if (!rat || !rat->is_integer() || rat->sign() < 0 ||
          !rat->numerator().fits_long_long()) {
        return conv_refuse("derivative_orders_invalid");
      }
      orders.push_back(rat->numerator().to_long_long());
    }
    *out = derivative_term(func, orders);
    return true;
  }
  const std::string fn_name = span_to_string(pc, nd);
  /* [REPL-UNIVERSAL] nome de operacao publica ⇒ FORMA-EXPRESSAO avaliada pela face C++ da lib
   * (aninhamento livre; ver bloco acima). Antes disto o catalogo fechado recusava estes nomes. */
  if (is_expression_op_name(fn_name)) {
    return eval_expression_op(fn_name, pc, nd, out);
  }
  FnKind kind = fn_kind_of(fn_name);
  /* [LN-ALIAS] 'ln' é o MESMO objeto de 'log' (logaritmo natural): alias de apresentação da gramática,
   * decidido pelo dono depois de dois relatos. Nada de semântica paralela — mesma fábrica, mesma prova. */
  if (kind == FnKind::None && fn_name == "ln") {
    kind = FnKind::Log;
  }
  /* [HARMONIC-ALIAS] 'harmonic' é o MESMO objeto de 'harmonic_number' (Σ 1/k): alias de
   * apresentação como 'ln' — mesma fábrica, sem semântica paralela. */
  if (kind == FnKind::None && fn_name == "harmonic") {
    kind = FnKind::HarmonicNumber;
  }
  /* [HYP-ALIAS] coth/sech/csch: aliases DEFINICIONAIS dos hiperbólicos faltantes (spec calc-cot-sech,
   * commit lib 6b3b786; mesmo padrão do [LN-ALIAS] acima mas com construção estrutural — são OUTROS
   * objetos que cosh/sinh, só definidos por eles). ZERO nó/enum novo na AST (arquitetura-int §3):
   *   coth(a) ≡ cosh(a)·sinh(a)^(-1)   sech(a) ≡ cosh(a)^(-1)   csch(a) ≡ sinh(a)^(-1)
   * Aridade monocular ESTRITA (n_kids==1): qualquer outra aridade cai fora deste bloco e segue para
   * a recusa de aridade já publicada hoje por sin/tanh — nenhum literal novo inventado. A forma
   * Construções via as fábricas públicas coth/sech/csch da lib (DEC-06; 'coth' NÃO entra
   * no catálogo do parser — FnKind novo rejeitado). A forma canônica publicada é a
   * estrutural acima (a própria lib fecha intg(coth(x),x)=log(sinh(x))+C
   * com nonzero(sinh(x)) — medido no oráculo da casa e no Wolfram Log[Sinh[x]]). */
  if (kind == FnKind::None && nd.n_kids == 1u) {
    Expression a;
    if (!convert(pc, pc.kids[nd.kids_off], &a)) return false;
    if (fn_name == "coth") {
      *out = coth(a);  /* fábrica pública da lib (core/expression.hpp, DEC-06) */
      return true;
    }
    if (fn_name == "sech") {
      *out = sech(a);
      return true;
    }
    if (fn_name == "csch") {
      *out = csch(a);
      return true;
    }
    if (fn_name == "sec") {
      *out = sec(a);   /* fábrica pública da lib: definicional 1/cos(a) */
      return true;
    }
    if (fn_name == "csc") {
      *out = csc(a);   /* fábrica pública da lib: definicional 1/sin(a) */
      return true;
    }
    if (fn_name == "cot") {
      *out = make_fn(FnKind::Cos, {a}) / make_fn(FnKind::Sin, {a});  /* definicional cos/sin */
      return true;
    }
    /* [SQRT-ALIAS] gap b9 do repl_gap_audit (§3/§7): 'sqrt(2)' era recusado enquanto limits.md
     * mandava digitar x^(1/2). Mesmo padrão definicional dos acima: sqrt(a) ≡ a^(1/2) pela
     * fábrica pública sqrt() da lib (pow(a, rational(1,2)) — forma canônica). Aridade monocular estrita: outra aridade cai fora
     * deste bloco e segue a recusa já publicada hoje para nomes fora do catálogo com args extras
     * (medido: 'entrada invalida' genérico da borda — classe §6.3 do audit, rota compartilhada;
     * nenhum literal novo inventado aqui — decisão de coordenação: os literais das recusas cruas
     * são fila própria, NÃO desta fatia). */
    if (fn_name == "sqrt") {
      *out = sqrt(a);  /* fábrica pública da lib: pow(a, rational(1,2)) */
      return true;
    }
    /* [LOG2/LOG10/CBRT] aliases definicionais (mesmo padrão de ln/sec): log2(a) ≡ log(a)/log(2),
     * log10(a) ≡ log(a)/log(10), cbrt(a) ≡ a^(1/3). Aridade monocular estrita. */
    if (fn_name == "log2") {
      *out = log(a) / log(number(2));
      return true;
    }
    if (fn_name == "log10") {
      *out = log(a) / log(number(10));
      return true;
    }
    if (fn_name == "cbrt") {
      *out = pow(a, rational(1, 3));
      return true;
    }
  }
  /* [NTHROOT] nthroot(a, n) ≡ a^(1/n) para n racional não-nulo (a^(1/n) é a
   * forma canônica; n=0 ou não-racional recusam — sem palpite de raiz). */
  if (kind == FnKind::None && fn_name == "nthroot" && nd.n_kids == 2u) {
    Expression a;
    Expression n;
    if (!convert(pc, pc.kids[nd.kids_off], &a) || !convert(pc, pc.kids[nd.kids_off + 1], &n))
      return false;
    const auto rn = n.try_rational();
    if (!rn || rn->is_zero()) return false;
    *out = pow(a, make_pow(n, number(-1)));
    return true;
  }
  /* [EXPAND-SIMPLIFY] piecewise(cond, valor, ...) — nó Piecewise da lib, não
   * Fn: pares (condição, valor) + `otherwise` opcional no fim (nº ímpar de
   * argumentos). Sem pares completos a fábrica recusa (canal nomeado da borda). */
  if (kind == FnKind::None && fn_name == "piecewise") {
    if (nd.n_kids < 2u) return false;
    for (j = 0; j < nd.n_kids; j++) {
      Expression a;
      if (!convert(pc, pc.kids[nd.kids_off + j], &a)) return false;
      args.push_back(a);
    }
    const std::size_t pair_count = args.size() % 2u == 1u ? args.size() - 1u : args.size();

      *out = pair_count == args.size() ? piecewise(args, Expression())
                                       : piecewise(std::vector<Expression>(args.begin(),
                                                                            args.begin() + pair_count),
                                                   args.back());
    return true;
  }
  if (kind == FnKind::None && g_bare_function_call_mode) {
    /* Chamada nua `nome(arg...)` em contexto ndsolve: nó custom_function cru;
     * a validação (incógnita declarada, argumento racional, âncora no primeiro
     * limite) é do op_ndsolve — aqui só se preserva a forma escrita. */
    for (j = 0; j < nd.n_kids; j++) {
      Expression a;
      if (!convert(pc, pc.kids[nd.kids_off + j], &a)) return false;
      args.push_back(a);
    }
    *out = custom_function(Symbol(fn_name).id(), args);
    return true;
  }
  if (kind == FnKind::None) {
    return false; /* catalogo fechado: nome fora vira recusa, nao palpite */
  }
  for (j = 0; j < nd.n_kids; j++) {
    Expression a;
    if (!convert(pc, pc.kids[nd.kids_off + j], &a)) {
      return false;
    }
    args.push_back(a);
  }
  if (!fn_kind_arity_ok(kind, args.size())) return conv_refuse("fn_arity_invalid");
  *out = make_fn(kind, args);
  return true;
}

/* [ELEMENT-WISE] Aritmética sobre listas: '+'/'-'/'/'/'^' entre listas do MESMO
 * comprimento e escalar×lista (broadcast) computam por elemento, recursivamente
 * (sublistas aninhadas também). Diferenças de comprimento recusam nomeado por
 * operação. '*' lista×lista continua recusado (dot/matmul); escalar×lista
 * multiplica por elemento. Substitui as recusas BUG-DAS-02 de nós inertes:
 * agora o resultado é computado, não publicado como dump. */
enum class ElementwiseOp { Add, Sub, Mul, Div, Pow };
static bool elementwise_apply(const Expression& a, const Expression& b, ElementwiseOp op,
                              Expression* out) {
  const bool la = is_list(a), lb = is_list(b);
  if (!la && !lb) {
    switch (op) {
      case ElementwiseOp::Add: *out = a + b; return true;
      case ElementwiseOp::Sub: *out = a - b; return true;
      case ElementwiseOp::Mul: *out = a * b; return true;
      case ElementwiseOp::Div: *out = a / b; return true;
      case ElementwiseOp::Pow: *out = pow(a, b); return true;
    }
  }
  if (la && lb && a.args().size() != b.args().size()) return false;
  if (la || lb) {
    const auto& vec_a = la ? a.args() : b.args();
    const auto& vec_b = lb ? b.args() : a.args();
    const Expression& scalar = la ? b : a;
    std::vector<Expression> results;
    results.reserve(vec_a.size());
    for (std::size_t i = 0; i < vec_a.size(); ++i) {
      const Expression& left = la ? vec_a[i] : scalar;
      const Expression& right = lb ? vec_b[i] : scalar;
      Expression r;
      if (!elementwise_apply(left, right, op, &r)) return false;
      results.push_back(std::move(r));
    }
    *out = list(std::move(results));
    return true;
  }
  return false;
}

/* [ELEMENT-WISE/COMPARE] Desigualdades entre listas: como no Mathematica,
 * `L1 > L2` devolve a lista de booleanos por elemento (nunca nó relacional
 * inerte). Só valores numéricos (dobrados via fold_numeric_subtrees);
 * comprimentos diferentes ou elementos não-numéricos recusam nomeado. */
enum class CompareOp { Less, Greater, LessEq, GreaterEq };
static bool elementwise_compare(const Expression& a, const Expression& b, CompareOp op,
                                Expression* out) {
  if (!is_list(a) || !is_list(b)) return false;
  if (a.args().size() != b.args().size()) return false;
  auto numeric_double = [](const Expression& e) -> std::optional<double> {
    const Expression folded = fold_numeric_subtrees(e);
    if (const auto r = folded.try_rational()) return NumericValue(*r).to_double();
    if (const auto p = folded.try_numeric_payload()) return p;
    return std::nullopt;
  };
  std::vector<Expression> results;
  for (std::size_t i = 0; i < a.args().size(); ++i) {
    const auto da = numeric_double(a.args()[i]);
    const auto db = numeric_double(b.args()[i]);
    if (!da || !db) return false;
    const bool result = op == CompareOp::Less ? *da < *db : op == CompareOp::Greater ? *da > *db
                                 : op == CompareOp::LessEq ? *da <= *db : *da >= *db;
    results.push_back(boolean_literal(result));
  }
  *out = list(std::move(results));
  return true;
}

bool convert(const sm_parse_ctx& pc, sm_u16 idx, Expression* out) {
  const sm_node& nd = pc.nodes[idx];
  Expression a, b;
  switch (nd.kind) {
    case SYM_N_NUM:
      return convert_number(pc, nd, out);
    case SYM_N_SYM:
      return convert_symbol(pc, nd, out);
    case SYM_N_FN:
      return convert_fn(pc, nd, out);
    case SYM_N_NEG:
      if (!convert(pc, pc.kids[nd.kids_off], &a)) {
        return false;
      }
      /* [ELEMENT-WISE] '-lista' nega por elemento (recursivo). */
      if (is_list(a)) {
        std::vector<Expression> negated;
        for (const Expression& e : a.args()) {
          Expression n;
          if (!elementwise_apply(number(-1), e, ElementwiseOp::Mul, &n)) return false;
          negated.push_back(std::move(n));
        }
        *out = list(std::move(negated));
        return true;
      }
      if (a.type() == identity_of(NumericNodeType::Rational)) {
        /* Racional nega NO VALOR: -1 vira Rational(-1), não mul(-1, 1) — senão '-1*k'
         * vira mul(mul(-1,1), k) e o pretty não colapsa (medido: 'x + -1 * 1 * k'
         * em vez de 'x - k'). */
        *out = rational(-a.rational_value().numerator(), a.rational_value().denominator());
        return true;
      }
      *out = -a; /* Mul(-1, ·): o formatador imprime como subtração ('x - 2'). Normalização
                  * de expoente vive no POW. */
      return true;
    case SYM_N_ADD:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      /* [ELEMENT-WISE] soma entre listas (mesmo comprimento) ou escalar×lista:
       * computa por elemento; comprimentos diferentes recusam nomeado. */
      if (is_list(a) || is_list(b)) {
        if (is_list(a) && is_list(b) && a.args().size() != b.args().size())
          return conv_refuse("add_list_length_mismatch");
        if (!elementwise_apply(a, b, ElementwiseOp::Add, out)) return false;
        return true;
      }
      *out = a + b;
      return true;
    case SYM_N_MUL:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      /* [ELEMENT-WISE] lista×lista continua recusado (dot/matmul é a face de
       * produto de vetores). Vetor×escalar permanece na forma histórica INTACTA
       * (instrução do dono: mul(list, escalar) publicado como tal). */
      if (is_list(a) && is_list(b)) {
        return conv_refuse("mul_list_operands_use_dot_or_matmul");
      }
      *out = a * b;
      return true;
    case SYM_N_DIV:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      /* [ELEMENT-WISE] divisão entre listas (mesmo comprimento) ou escalar×lista:
       * computa por elemento; comprimentos diferentes recusam nomeado. */
      if (is_list(a) || is_list(b)) {
        if (is_list(a) && is_list(b) && a.args().size() != b.args().size())
          return conv_refuse("div_list_length_mismatch");
        if (!elementwise_apply(a, b, ElementwiseOp::Div, out)) return false;
        return true;
      }
      *out = a / b;
      return true;
    case SYM_N_POW:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      /* [ELEMENT-WISE] potência com base lista (expoente lista do mesmo
       * comprimento ou escalar): computa por elemento. */
      if (is_list(a)) {
        if (is_list(b) && a.args().size() != b.args().size())
          return conv_refuse("pow_list_length_mismatch");
        if (!elementwise_apply(a, b, ElementwiseOp::Pow, out)) return false;
        return true;
      }
      /* [POW-EXP-NEG] expoente '-2' chegava como Mul(-1, 2) (operator- da lib): imprimia
       * '2^(-1 * 2)' e '2^-2' nunca dobrava. Mul(-1, racional) no expoente vira racional
       * negativo — só aqui, onde a forma de sinal não é subtração. */
      if (b.type() == identity_of(AlgebraicNodeType::Mul) && b.args().size() == 2u) {
        const auto neg_rational = [](const Expression& f) {
          return f.type() == identity_of(NumericNodeType::Rational) && f.try_rational().has_value() && *f.try_rational() == Rational{-1};
        };
        /* args() devolve vetor POR VALOR: ponteiro para elemento do temporario penduraria
         * apos o fim da expressao (crash medido em (1/2)^((-1)*3)). Copia local. */
        Expression other;
        bool have_other = false;
        if (neg_rational(b.args()[0]) && b.args()[1].type() == identity_of(NumericNodeType::Rational)) { other = b.args()[1]; have_other = true; }
        if (neg_rational(b.args()[1]) && b.args()[0].type() == identity_of(NumericNodeType::Rational)) { other = b.args()[0]; have_other = true; }
        if (have_other && other.try_rational().has_value())
          b = rational(-other.try_rational()->numerator(), other.try_rational()->denominator());
      }
      *out = a ^ b;
      return true;
    case SYM_N_EQ:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      *out = cond_equal(a, b);
      return true;
    /* [DESIG-FASE1/spec §1] Desigualdades: cada nó novo mapeia para o nó relacional da lib
     * (fábricas cond_*). A AST da lib continua sendo a ÚNICA verdade — nada de representação
     * paralela no tradutor; o roundtrip format→parser passa pelos mesmos seis relacionais. */
    case SYM_N_LT:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      if (is_list(a) || is_list(b)) {
        if (!is_list(a) || !is_list(b) || a.args().size() != b.args().size())
          return conv_refuse("lt_list_length_mismatch");
        if (!elementwise_compare(a, b, CompareOp::Less, out)) return conv_refuse("lt_list_non_numeric");
        return true;
      }
      *out = cond_less(a, b);
      return true;
    case SYM_N_GT:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      if (is_list(a) || is_list(b)) {
        if (!is_list(a) || !is_list(b) || a.args().size() != b.args().size())
          return conv_refuse("gt_list_length_mismatch");
        if (!elementwise_compare(a, b, CompareOp::Greater, out)) return conv_refuse("gt_list_non_numeric");
        return true;
      }
      *out = cond_greater(a, b);
      return true;
    case SYM_N_LE:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      if (is_list(a) || is_list(b)) {
        if (!is_list(a) || !is_list(b) || a.args().size() != b.args().size())
          return conv_refuse("le_list_length_mismatch");
        if (!elementwise_compare(a, b, CompareOp::LessEq, out)) return conv_refuse("le_list_non_numeric");
        return true;
      }
      *out = cond_leq(a, b);
      return true;
    case SYM_N_GE:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      if (is_list(a) || is_list(b)) {
        if (!is_list(a) || !is_list(b) || a.args().size() != b.args().size())
          return conv_refuse("ge_list_length_mismatch");
        if (!elementwise_compare(a, b, CompareOp::GreaterEq, out)) return conv_refuse("ge_list_non_numeric");
        return true;
      }
      *out = cond_geq(a, b);
      return true;
    case SYM_N_FACT: {
      /* [FACT] postfix '!': fatorial de inteiro literal ≥ 0 vira o VALOR exato
       * (5! = 120) — Integer de precisão arbitrária, teto local 100 (100! tem
       * 158 dígitos; acima disso segue simbólico). Negativo inteiro é polo de
       * gamma ⇒ recusa nomeada. Operando simbólico/fracionário: gamma(x+1)
       * (mesma fábrica do catálogo; gamma(x) ≡ (x−1)!). */
      if (!convert(pc, pc.kids[nd.kids_off], &a)) {
        return false;
      }
      if (const auto rat = a.try_rational(); rat && rat->is_integer() &&
          rat->numerator().fits_long_long()) {
        const long long n = rat->numerator().to_long_long();
        if (n < 0) {
          return conv_refuse("factorial_negative_integer");
        }
        if (n <= 100) {
          Integer fact(1);
          for (long long k = 2; k <= n; ++k) {
            fact = fact * Integer(k);
          }
          *out = number(fact);
          return true;
        }
      }
      *out = gamma(make_add({a, number(1)}));
      return true;
    }
    case SYM_N_LIST: {
      std::vector<Expression> items;
      unsigned j;
      for (j = 0; j < nd.n_kids; j++) {
        Expression it;
        if (!convert(pc, pc.kids[nd.kids_off + j], &it)) {
          return false;
        }
        items.push_back(it);
      }
      *out = list(items);
      return true;
    }
    default:
      return false;
  }
}

/* Parseia um argumento textual com o parser do NUCLEO (mesma gramatica dos dois
 * lados — fonte unica de verdade). Retorna falso em erro de sintaxe/nome. */
bool text_to_expr(const char* text, Expression* out, sm_err_cat* err_cat) {
  static sm_parse_ctx ctx; /* ADVERTENCIA: adapter e usado pelo processo inteiro;
                              o nucleo exige UM caller por sessao. O REPL usa uma
                              sessao por processo, portanto valido; documentado. */
  memset(&ctx, 0, sizeof(ctx));
  /* [REPL-UNIVERSAL] canal de recusa zerado a cada traducao: causa velha nunca vira
   * qualificante da porta atual (leitura fresca pelo chamador apos o false). */
  g_conv_outcome = CONV_OK;
  g_conv_qualifier = nullptr;
  sm_u16 root = sm_parse(&ctx, text);
  if (root == (sm_u16)-1) {
    *err_cat = ctx.err.cat;
    return false;
  }
  if (!convert(ctx, root, out)) {
    *err_cat = SYM_ERR_UNKNOWN_NAME;
    return false;
  }
  return true;
}

/* Result -> text: usa format_into (sem alocacao dupla; contrato do proprio header). */
bool expr_to_text(const Expression& e, sm_result* res, bool* too_big) {
  std::size_t need = format_into(e, nullptr, 0);
  *too_big = (need + 1u > SYM_UI_MAX_TEXT);
  if (*too_big) {
    // [TEXTCAP / SEAM-F1] Producer-side named refusal: the overflow path previously emitted
    // RESOURCE_LIMIT with an EMPTY qualifier (measured face factor(x^100-1): status -4, empty name).
    // The fixed-width reason joins the DIR-8 named-refusal family so the renderer's qualifier channel
    // carries it end-to-end; fits inside SYM_UI_MAX_QUAL without truncation. Non-overflow faces keep
    // their qualifiers untouched (drift-zero by construction — assignment happens only here).
    copy_capped("text_capacity_exceeded", res->qualifier, sizeof(res->qualifier), NULL_BOOL());
    return false;
  }
  std::string buf(need + 1u, '\0');
  format_into(e, buf.data(), buf.size());
  buf.resize(need);
  copy_capped(buf, res->text, sizeof(res->text), NULL_BOOL());
  return true;
}

