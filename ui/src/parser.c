/* parser.c - nucleo de analise C99 puro. Ver sym/parser.h para o contrato.
 *
 * Gramatica canonica (detalhes e exemplos em ui/docs/grammar.md):
 *   cmp    := addeq [('=='|'<'|'>'|'<='|'>=') addeq]  UM único operador relacional por linha
 *            ([DESIG-FASE1/spec §1] '<' '>' já suportados; antes desta fatia só '==')
 *   addeq  := muleq (('+'|'-') muleq)*           binaria,associativa A ESQUERDA
 *   muleq  := unary (('*'|'/') unary | IMPLICIT)* binaria,associativa A ESQUERDA
 *   unary  := '-' unary | power                  '-x^2' = NEG(POW x 2)
 *   power  := primary ['^' unary]                DIREITA; expoente aceita sinal
 *   primary:= NUM | SYM | FN '(' args ')' | '(' expr ')' | '[' items ']'
 *
 * Multiplicacao implicita: entre termos consecutivos, token que INICIA fator
 * (NUM, NAME, '(' ou '[') insere MUL. Excecoes testadas: nome do catalogo seguido
 * de '(' eh APLICACAO; constante pi/e/i seguida de '(' eh produto implicito; outro
 * nome seguido de '(' eh erro UNKNOWN_NAME (sugere '*' explicito).
 *
 * Estrutura da arvore (binaria exceto FN/LIST): ADD[MUL[...],...] esq-dir com
 * subtracao representada como ADD[x, NEG y]; DIV[a,b]; POW[base,exp]; LIST n-aria.
 */
#include "sym/parser.h"
#include "sym/util.h"

typedef enum {
  TK_END = 0,
  TK_NUM,
  TK_NAME,
  TK_PLUS, TK_MINUS, TK_STAR, TK_SLASH, TK_CARET,
  TK_LP, TK_RP, TK_LB, TK_RB,
  TK_COMMA, TK_EQEQ,
  /* [DESIG-FASE1/spec §1] Operadores de desigualdade na ENTRADA: '<' '>' '<=' '>='. A
   * arbitragem é do dono (docs/spec_desigualdades.md + missão ordenada): a porta antiga
   * recusava '<'/'>' por ausência de binding publicado — agora existe (infix no nível cmp). */
  TK_LT, TK_GT, TK_LE, TK_GE,
  TK_BANG,   /* [FACT] postfix '!' (fatorial) */
  TK_BAD
} tk_type;

/* Catalogo atual MEDIDO-vs-HEAD (era "CONFIRMADO na descoberta"; o reach-map do ciclo-31 mediu
 * a porta completa e o claim ficou STALE): os 16 nomes abaixo permanecem FECHADOS-por-design-
 * conservador, mas fn_kind_of em src/core/expression.cpp hoje tambem aceita "==", "!=", "<", ">",
 * "and", "or", "not" e "O"(BigO) — sonda propria nesta HEAD confirmou 24 nomes no total — e
 * Lambda/Apply/Hold/Derivative/RootOf/Extended/Piecewise/Inactive/Complex/Numeric sao
 * INALCANCAVEIS por texto nesta porta: o tradutor ui/adapter/symmath_adapter.cpp só constrói
 * NUM/SYM/FN/NEG/ADD/MUL/DIV/POW/EQ/LIST. Proveniência: evidence/briefs/reports/
 * shc_cycle_031_input_layer_map.md:75 + shc_cycle_031_input_layer_cases.tsv (série c31).
 * Expansao do catálogo é arbitragem do dono (binding de "<"/">" infix vs call-form nao existe
 * no documento). Nomes fora daqui seguem regras conservadoras: so Sao admitidos como simbolo ou erro. */
static const char* const catalog_fns[] = {
  "sin", "cos", "tan", "exp", "log", "gamma", "abs",
  "arcsin", "arccos", "arctan", "sinh", "cosh", "tanh", "erf", "floor", "sign",
  /* [ARCTANH] Inversas hiperbólicas já no FnKind da lib (fn_kind_of): arcsinh/arccosh
   * existiam na lib mas faltavam na tabela fechada — mesmo gap que esta entrada fecha
   * para arctanh (a inversa de tanh, ausente junto com as outras duas). */
  "arcsinh", "arccosh", "arctanh",
  /* [SI/EI/BETA] integrais especiais (FnKind append-only): Si = ∫ sin(t)/t, Ei = ∫ e^t/t,
   * Beta(a,b) = Γ(a)Γ(b)/Γ(a+b) (G&R 3.381). Conversão via fn_kind_of (mesma bijeção). */
  "si", "ei", "ci", "erfi", "beta", "W", "Wm1",
  /* [LOG2/LOG10/CBRT/NTHROOT] aliases definicionais do adaptador (log(a)/log(b), a^(1/n)). */
  "log2", "log10", "cbrt", "nthroot",
  /* [LN-ALIAS] Arbitragem do dono (dois relatos na tela): a notação matemática corrente para logaritmo
   * natural é ln, e o catálogo fechado só conhecia 'log'. Recusar ali obriga o usuário a traduzir na
   * cabeça; aceitar como ALIAS de log remove um atrito sem inventar semântica nova — mesmo objeto,
   * mesmoFnKind na conversão. */
  "ln",
  /* [DSOLVE/D] Arbitragem do dono: D(f(x),x) é a PRIMEIRA derivada formal e D(f,x,n) a enésima.
   * Vive no catálogo porque o parser fecha nomes por tabela — fora daqui ele recusaria antes da porta
   * de EDO ver qualquer coisa. A conversão (adaptador) produz o nó de derivação da biblioteca; nada
   * aqui calcula valor, e diff() continua sendo a rota de derivação computada. (Desde
   * [REPL-UNIVERSAL] diff tambem existe como FORMA-EXPRESSAO avaliada; D segue como nó formal.) */
  "D",
  /* [REPL-UNIVERSAL/fase-calculo] Diretriz do dono: 'o REPL deve reconhecer TUDO como expressão'.
   * As operações públicas da lib ganham FORMA-EXPRESSAO no tradutor (symmath_adapter.cpp:
   * eval_expression_op chama a MESMA face C++ que o CMD usa) — aqui no parser só entra o NOME para
   * a tabela fechada admitir a chamada. Os CMDs de topo permanecem funcionais como açúcar de aridade
   * fixa; a paridade comando↔expressão é cobrada pelo guard test_universal_expr (anti-regressão). */
  "diff", "intg", "lim", "taylor", "sum", "product",
  /* [REPL-UNIVERSAL/SOLVAL] prioridade máxima do dono: guardar a saída de um solve e aplicá-la a
   * uma função. solve vira FORMA-EXPRESSÃO (lista canônica de regras xi==valor reparseáveis) e 'at'
   * aplica uma expressão em cada regra — um valor por solução (cf. 'f /@ (x /. Solve[eq,x])'). */
  "solve", "at",
  /* [DSOLVE-EXPR] dsolve como forma-expressão (paridade CMD≡expressão): a família
   * devolvida é uma Expression, para compor com diff/intg/simplify/at. */
  "dsolve",
  /* [FIX] fix como forma-expressão (paridade CMD≡expressão, espelho de dsolve):
   * fixa as constantes de uma família já calculada (fix_constants da lib). */
  "fix",
  /* [REPL-UNIVERSAL/fase-algebraica] normalização algébrica + avaliação numérica como
   * FORMA-EXPRESSÃO (dispatch genérico no tradutor; CMDs seguem como açúcar). substitute entra como
   * superfície EXPRESSÃO-PRÓPRIA (não tem CMD histórico — whitelist do guard registra o porquê). */
  "simplify", "expand", "factor", "factor_complex", "together", "apart", "cancel", "texp", "treduce", "numv",
  /* [APPROX-UNC] approx(valor, eps): numero com incerteza; interceptado em eq/==
   * pelo texto cru (nunca avaliado como funcao comum). */
  "approx",
  /* [EXPAND-SIMPLIFY] família expand/simplify como forma-expressão (mesmas faces dos CMDs). */
  "full_simplify", "expand_all", "trig_factor", "function_expand", "power_expand",
  "complex_expand", "refine", "piecewise_expand",
  /* [REDUCE] Reduce como forma-expressão (mesmo núcleo do CMD). */
  "reduce",
  /* [EXPAND-SIMPLIFY] construtor de nó Piecewise: piecewise(cond, valor, ...)
   * com `otherwise` opcional no fim; o conversor monta o nó da lib. */
  "piecewise",
  /* [SPEC-A4/LN-ALIAS] alias LONGO de numv (docs/design/repl_evolution_spec.md §5-alt-1): a forma
   * OFICIAL permanece numv (canônica, laudo superior ao da WL); 'numeric' é o alias longo append-only
   * no padrão [LN-ALIAS] — mesmo alvo, zero semântica nova. 'N[…]' NÃO entra: recusa NOMEADA
   * orientativa na sessão ('use_numv_for_numeric') evita colisão com nombres simples. */
  "numeric",
  "substitute",
  /* [REPL-UNIVERSAL/fase-numerica] ilha numérica como FORMA-EXPRESSÃO (mesmas faces dos CMDs). */
  "roots", "find_root", "n_sum", "n_product", "n_integrate", "optimize",
  /* [SPRINT-1/F1 LINALG-CROSS] geometria de vetores como FORMA-EXPRESSÃO avaliável
   * (docs/livros/insights_algebra_features.md P1): vetores são listas literais [a,b,c];
   * dimensões/tamanhos são contrato da face C++ (recusas nomeadas no tradutor). Sem CMD
   * histórico: vivem só na rota EXPRESSÃO (toda linha avulsa já é eval(expressao)). */
  "cross", "norm_sq", "norm", "angle_cos", "project_onto", "vadd", "vsub",
  /* [SPRINT-1/F2 PARITY] paridade provada + classificação de continuidade em ponto como
   * FORMA-EXPRESSÃO (docs/livros/insights_analise_escola_features.md P-E/P-F): vereditos saem
   * como átomo-símbolo estável (parity_name/continuity_class_name); unknown/undetermined são
   * vereditos honestos de AUSÊNCIA de prova, nunca refutação fingida. */
  "parity", "classify_continuity_at",
  /* [HYP-ALIAS] Aliases DEFINICIONAIS dos hiperbólicos faltantes (spec do irmão calc-cot-sech,
   * commit lib 6b3b786; padrão [LN-ALIAS] append-only): coth/sech/csch NÃO ganham nó novo na AST —
   * a conversão no tradutor (symmath_adapter.cpp convert_fn) dobra definicionalmente em
   * cosh/sinh/tanh + inverso multiplicativo antes de montar o nó (arquitetura-int §3 do dono:
   * conhecimento nos mecanismos gerais, zero enum novo). Aridade monocular estrita: outra aridade
   * cai na MESMA recusa de aridade que sin/tanh publicam hoje. */
  "coth", "sech", "csch",
  /* [SPRINT-2] F2/F3 como FORMA-EXPRESSÃO (docs/livros/insights_analise_escola P-A e
   * insights_fundamentos P1): analyze_rational(f,x) publica a forma racional nomeada
   * (assintotas/buracos/cruzamentos do S17 cap 11); recurrence(c-list, init-list[, [c,s]])
   * fecha solve_linear_recurrence (D1 cap 6) — periódicas sem forma fechada saem como
   * list(periodic, p). Recusas seguem os literais canônicos da lib (append-only). */
  "analyze_rational", "recurrence",
  /* [UI-FACEMAT/gap7 audit §5 linhas a1–a3] núcleo matricial: det/inverse/matmul/transpose sobre
   * listas-aninhadas retangulares ([[..],[..]]) e dot sobre vetores-lista planos. Só aqui no parser
   * entra o NOME para a tabela fechada admitir a chamada; a costura (validação de dimensões + faces
   * linalg da lib) vive no tradutor (symmath_adapter.cpp eval_expression_op, bloco UI-FACEMAT).
   * Sem CMD histórico — superfície Expressão-própria como cross/norm/geometria (guard
   * test_universal_expr cobre a paridade comando↔expressão; estas não-comando seguem fora da tabela
   * exportada comando-espelho). */
  "det", "dot", "matmul", "inverse", "transpose",
  "rank", "permanent", "adjugate", "minor", "cofactor", "nullspace", "columnspace", "rowspace",
  /* [SQRT-ALIAS] gap b9 audit: alias definicional sqrt(a) ≡ a^(1/2) (padrão [LN-ALIAS]/[HYP-ALIAS];
   * a conversão dobra em Pow na borda — nada de semântica paralela nem enum novo). */
  "sqrt",
  /* [UI-R1/MULTIVAR] onda R1 do roadmap REPL: as portas multivariadas do SPRINT-1
   * (include/symmath/calculus/vector_ops.hpp: grad/jac/hess/divergence/curl/scalar_curl/
   * classify_critical_point) como FORMA-EXPRESSÃO avaliável — moldes N1.4/N2.4/N10.4 de
   * docs/design/api_propostas_calculo.md. Só aqui no parser entra o NOME para a tabela fechada
   * admitir a chamada; a costura (validação de vars/point + faces da lib) vive no tradutor
   * (symmath_adapter.cpp eval_expression_op, bloco UI-R1/MULTIVAR). Sem CMD histórico —
   * superfície Expressão-própria como cross/norm/matriz. */
  "grad", "jac", "hess", "divergence", "curl", "scalar_curl", "classify_critical_point",
  /* [TAYLOR-RENAME] taylor(f,x,x0,n): série de Taylor em torno de x0 (a lib chama de
   * series(); x0=0 é o caso Maclaurin). Só aqui no parser entra o NOME para a tabela
   * fechada admitir a chamada — o corpo vive no tradutor. */
  "taylor",
  /* [AUDIT-a11/FACES-CX] conjugado/módulo de complexos exatos em Q(i) como FORMA-EXPRESSÃO
   * (docs/design/repl_gap_audit.md §2 linha a11: 'Faces de complexos — nó Complex já circula'):
   * conj(z) ≅ Conjugate[] da WL; abs_c(z) = |z| ≅ Abs[] sobre complexos. Só aqui no parser entra
   * o NOME para a tabela fechada admitir a chamada; as faces pontuais da lib
   * (algebra/complex.hpp) vivem no tradutor. Sem CMD histórico — Expressão-própria como
   * grad/det; ausências da lib viram recusa nomeada na borda (nunca silêncio). */
  "conj", "abs_c",
  /* [REPL-COV] funções especiais já no FnKind da lib (fn_kind_of): zeta/polygamma/
   * binomial/harmonic_number/zeta_deriv — só faltava o nome na tabela fechada. */
  "zeta", "polygamma", "binomial", "harmonic_number", "zeta_deriv",
  /* [HARMONIC-ALIAS] 'harmonic' alias de 'harmonic_number' (Σ 1/k) no adaptador. */
  "harmonic",
  /* [BESSEL/HYPER] FnKind ja na lib (fn_kind_of): BesselJ/BesselY e Hypergeometric2F1
   * faltavam na tabela fechada — mesmo gap do 'ci'. */
  "besselj", "bessely", "hypergeometric_2f1",
  /* [REPL-COV] aliases definicionais sec/csc (padrão [HYP-ALIAS]: fábricas sec()/csc()
   * da lib, zero nó novo). */
  "sec", "csc", "cot",
  /* [REPL-COV] faces de linalg sem comando: autovalores/autovetores, polinômio
   * característico e programação linear exata (adapter_expr_ops). */
  "eigenvalues", "eigenvectors", "charpoly", "lp_minimize", "lp_maximize",
  /* [REPL-COV] faces polinomiais/estruturais e numéricas sem comando:
   * gcd (polynomial_gcd), numerator/denominator, degree, coefficient, collect,
   * part (Index), groebner (solve do sistema via Groebner), find_maximum,
   * roots_system (varredura diagonal), ndsolve (n_ode_solve). */
  "gcd", "lcm", "numerator", "denominator", "degree", "coefficient", "collect", "part",
  "groebner", "find_maximum", "roots_system", "ndsolve",
  /* [REPL-COV] séries de potência e logística: faces de ode_families sem comando */
  "ode_series", "logistic",
  /* [REPL-COV] acesso/extremo de listas (adapter_expr_ops): first/last (primeiro/
   * último elemento) e min/max (extremo variádico ou sobre lista). */
  "first", "last", "min", "max", "argmin", "argmax", "map", "lt", "le", "gt", "ge", "select", "where",
  /* [SUM-PROD-EXP] faces satélite de sum_product.hpp (adapter_expr_ops): fábricas
   * de polinômios ortogonais, toolkit combinatório/inteiro, gosper/guess e
   * acessores de nós Sum — só entram na tabela fechada; a avaliação vive no
   * adaptador (mesmo padrão de gcd/eigenvalues). */
  "legendre_p", "chebyshev_t", "chebyshev_u", "hermite_h", "laguerre_l",
  "factorial", "binomial_coefficient", "primeQ", "is_prime", "euler_phi",
  "finite_difference", "hyperexpand", "gosper", "guess",
  "sum_term", "sum_index", "sum_lower", "sum_upper",
  /* [REPL-COV] motor de regras: transform(expr, conjunto) sobre os RuleSets públicos */
  "assumptions", "ask", "assuming",
  "transform"
};
static const char* const catalog_consts[] = { "pi", "e", "I" };  /* unidade imaginaria: I (WL); i eh simbolo livre (indice) */

#define NFNS ((int)(sizeof(catalog_fns) / sizeof(catalog_fns[0])))
#define NCONSTS ((int)(sizeof(catalog_consts) / sizeof(catalog_consts[0])))

/* Accessors publicos do catalogo (banner/ajuda/sugestoes na camada de sessao).
 * A tabela continua FECHADA: nenhum accessor adiciona ou remove nomes. */
unsigned sm_catalog_fn_count(void) { return (unsigned)NFNS; }
const char* sm_catalog_fn_name(unsigned i) {
  return i < (unsigned)NFNS ? catalog_fns[i] : NULL;
}
unsigned sm_catalog_const_count(void) { return (unsigned)NCONSTS; }
const char* sm_catalog_const_name(unsigned i) {
  return i < (unsigned)NCONSTS ? catalog_consts[i] : NULL;
}

static bool name_is_catalog_fn(const char* name, unsigned len) {
  int k;
  for (k = 0; k < NFNS; k++) {
    size_t cl = sm_strlen(catalog_fns[k]);
    int j;
    bool same = true;
    if (len != cl) {
      continue;
    }
    for (j = 0; j < (int)cl; j++) {
      if (name[j] != catalog_fns[k][j]) {
        same = false;
        break;
      }
    }
    if (same) {
      return true;
    }
  }
  return false;
}

/* [ROUNDTRIP-DERIVATIVE] 'derivative(f,[ordens...])' eh a forma canonica
 * (format) do no Derivative inerte: cabeca ESTRUTURAL, nao funcao de
 * usuario — por isso nao entra em catalog_fns (o pin de '128 funcs' do
 * banner em test_session.c nao muda). parse_primary a aceita como FN para
 * a conversao montar derivative_term (mesma forma que D(f,x,n) produz);
 * sem isto, 'derivative(y,[1])' (pretty de derivative(y,list(1))) falhava
 * como UNKNOWN_NAME antes da conversao. */
static bool name_is_derivative(const char* name, unsigned len) {
  const char* lit = "derivative";
  if (len != 10u) return false;
  for (unsigned j = 0; j < 10u; j++) {
    if (name[j] != lit[j]) return false;
  }
  return true;
}

static bool name_is_const(const char* name, unsigned len) {
  int k;
  for (k = 0; k < NCONSTS; k++) {
    size_t cl = sm_strlen(catalog_consts[k]);
    int j;
    bool same = true;
    if (len != cl) {
      continue;
    }
    for (j = 0; j < (int)cl; j++) {
      if (name[j] != catalog_consts[k][j]) {
        same = false;
        break;
      }
    }
    if (same) {
      return true;
    }
  }
  return false;
}

static bool is_digit(char c) { return c >= '0' && c <= '9'; }
static bool is_alpha(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
static bool is_alnum(char c) { return is_alpha(c) || is_digit(c); }

/* --------------------------- tokenizacao --------------------------- */

static void set_err(sm_parse_ctx* ctx, unsigned off, sm_err_cat cat, const char* msg) {
  if (ctx->err.cat != SYM_ERR_NONE) {
    return; /* primeiro erro vence */
  }
  ctx->err.cat = cat;
  ctx->err.col = (sm_u16)(off + 1u);
  sm_cpy(ctx->err.msg, sizeof(ctx->err.msg), msg);
}

static void push_tok(sm_parse_ctx* ctx, tk_type t, unsigned off, unsigned len) {
  if (ctx->n_toks >= SYM_UI_MAX_TOKENS) {
    set_err(ctx, off, SYM_ERR_SIZE, "too many tokens in line");
    return;
  }
  ctx->tk_kind[ctx->n_toks] = (unsigned char)t;
  ctx->tk_off[ctx->n_toks] = (sm_u16)off;
  ctx->tk_len[ctx->n_toks] = (sm_u16)len;
  ctx->n_toks++;
}

/* Varre um numeral; devolve fim do span ou n com erro gravado. */
static unsigned scan_number(sm_parse_ctx* ctx, const char* s, unsigned n,
                            unsigned start) {
  unsigned i = start;
  while (i < n && is_digit(s[i])) {
    i++;
  }
  if (i < n && s[i] == '.') {
    i++;
    if (i >= n || !is_digit(s[i])) {
      set_err(ctx, start, SYM_ERR_SYNTAX, "number: digits required after '.'");
      return n;
    }
    while (i < n && is_digit(s[i])) {
      i++;
    }
  }
  if (i < n && (s[i] == 'e' || s[i] == 'E')) {
    unsigned j = i + 1u;
    if (j < n && (s[j] == '+' || s[j] == '-')) {
      j++;
    }
    if (j < n && is_digit(s[j])) {
      while (j < n && is_digit(s[j])) {
        j++;
      }
      i = j;
    } else {
      set_err(ctx, start, SYM_ERR_SYNTAX, "number: digits required in exponent");
      return n;
    }
  }
  return i;
}

/* [A.6/L-E3 decisao B] Recusa nomeada para byte de controle / nao-ASCII:
 * mensagem traz o VALOR do byte em hex e a POSICAO 1-based (byte offset + 1),
 * sem mapear acentos para ASCII. A sequencia UTF-8 do pi grego (0xCF 0x80)
 * sugere 'pi'; demais bytes nao-ASCII declaram explicitamente a ausencia de
 * mapeamento de acento. set_err grava a mesma coluna em ctx->err.col. */
static void set_err_byte(sm_parse_ctx* ctx, const char* s, unsigned n,
                         unsigned off) {
  unsigned char b = (unsigned char)s[off];
  char msg[SYM_UI_MAX_ERRMSG];
  sm_buf buf;
  sm_buf_init(&buf, msg, sizeof(msg));
  sm_buf_puts(&buf, "invalid byte 0x");
  sm_buf_ch(&buf, "0123456789ABCDEF"[b >> 4u]);
  sm_buf_ch(&buf, "0123456789ABCDEF"[b & 15u]);
  sm_buf_puts(&buf, " at column ");
  sm_buf_int(&buf, (long)(off + 1u));
  if (b == 0xCFu && off + 1u < n &&
      (unsigned char)s[off + 1u] == 0x80u) {
    sm_buf_puts(&buf, ": Greek pi refused; use 'pi'");
  } else if (b < 32u || b == 127u) {
    sm_buf_puts(&buf, ": control byte refused");
  } else {
    sm_buf_puts(&buf, ": non-ASCII byte refused (no accent mapping)");
  }
  msg[buf.len < sizeof(msg) ? buf.len : sizeof(msg) - 1u] = '\0';
  set_err(ctx, off, SYM_ERR_SYNTAX, msg);
}

static void tokenize(sm_parse_ctx* ctx) {
  const char* s = ctx->src;
  unsigned n = (unsigned)sm_strlen(s);
  unsigned i = 0;
  /* BOM inicial (EF BB BF) tolerado uma unica vez, no inicio da linha;
   * BOM em qualquer outra posicao cai na recusa de byte nao-ASCII abaixo. */
  if (n >= 3u && (unsigned char)s[0] == 0xEFu &&
      (unsigned char)s[1] == 0xBBu && (unsigned char)s[2] == 0xBFu) {
    i = 3u;
  }
  while (i < n && ctx->err.cat == SYM_ERR_NONE) {
    char c = s[i];
    if (c == ' ' || c == '\t' || c == '\r') {
      i++;
      continue;
    }
    if (((unsigned char)c < 32u && c != '\t' && c != '\r') ||
        (unsigned char)c >= 127u) {
      set_err_byte(ctx, s, n, i);
      break;
    }
    if (is_digit(c)) {
      unsigned end = scan_number(ctx, s, n, i);
      if (ctx->err.cat != SYM_ERR_NONE) {
        break;
      }
      push_tok(ctx, TK_NUM, i, end - i);
      i = end;
      continue;
    }
    if (c == '~' && i + 1u < n && (is_digit(s[i + 1u]) || (s[i + 1u] == '-' && i + 2u < n && is_digit(s[i + 2u])))) {
      /* [APPROX-INPUT] '~' prefixa literal numerico: numero com incerteza
       * implicita de uma unidade na ultima casa (conversor vira Approximate). */
      unsigned start = i + 1u;
      if (s[start] == '-') start++;
      unsigned end = scan_number(ctx, s, n, start);
      if (ctx->err.cat != SYM_ERR_NONE) {
        break;
      }
      push_tok(ctx, TK_NUM, i, end - i);
      i = end;
      continue;
    }
    if (is_alpha(c)) {
      unsigned j = i;
      while (j < n && is_alnum(s[j])) {
        j++;
      }
      push_tok(ctx, TK_NAME, i, j - i);
      i = j;
      continue;
    }
    {
      tk_type t = TK_BAD;
      unsigned len = 1u;
      switch (c) {
        case '+': t = TK_PLUS; break;
        case '-': t = TK_MINUS; break;
        case '*': t = TK_STAR; break;
        case '/': t = TK_SLASH; break;
        case '^': t = TK_CARET; break;
        case '!': t = TK_BANG; break;   /* [FACT] postfix: 5! ≡ gamma(6) */
        case '(': t = TK_LP; break;
        case ')': t = TK_RP; break;
        case '[': t = TK_LB; break;
        case ']': t = TK_RB; break;
        case ',': t = TK_COMMA; break;
        case '=':
          if (i + 1u < n && s[i + 1u] == '=') {
            t = TK_EQEQ;
            len = 2u;
          } else {
            set_err(ctx, i, SYM_ERR_SYNTAX, "'=' alone: use '==' for equations");
          }
          break;
        /* [DESIG-FASE1] '<'/'>': token simples, ou composto '<='/'>=' quando seguido de '='.
         * '=<'/'=>' NÃO existem (a forma composta só vem após o operador — gramática única). */
        case '<':
          if (i + 1u < n && s[i + 1u] == '=') { t = TK_LE; len = 2u; }
          else { t = TK_LT; }
          break;
        case '>':
          if (i + 1u < n && s[i + 1u] == '=') { t = TK_GE; len = 2u; }
          else { t = TK_GT; }
          break;
        default:
          set_err(ctx, i, SYM_ERR_SYNTAX, "unexpected character");
          break;
      }
      if (ctx->err.cat != SYM_ERR_NONE) {
        break;
      }
      push_tok(ctx, t, i, len);
      i += len;
    }
  }
  if (ctx->err.cat == SYM_ERR_NONE) {
    push_tok(ctx, TK_END, n, 0);
  }
}

/* ------------------------- construcao / recursao ------------------------- */

typedef struct {
  sm_parse_ctx* ctx;
  unsigned at;
  bool failed;
  unsigned max_depth;
  /* [NDSOLVE/CONDIÇÕES] profundidade de argumentos de `ndsolve`: dentro dela,
   * chamadas a nomes fora do catálogo (y(0)) viram nós SYM_N_FN crus em vez de
   * erro de nome-desconhecido — são as condições explícitas y(a) == v do
   * op_ndsolve. Fora de ndsolve o catálogo segue fechado. */
  unsigned bare_call_depth;
  struct {
    char ch;
    unsigned col;
  } open[SYM_UI_MAX_DEPTH + 2u]; /* delimitadores abertos, para mensagens quality */
  unsigned n_open;
} P;

static tk_type cur(P* p) { return (tk_type)p->ctx->tk_kind[p->at]; }
static unsigned tok_off(P* p) { return p->ctx->tk_off[p->at]; }
static unsigned tok_len(P* p) { return p->ctx->tk_len[p->at]; }

static void advance(P* p) {
  if (p->ctx->tk_kind[p->at] != TK_END) {
    p->at++;
  }
}

static bool fail(P* p, unsigned off, sm_err_cat cat, const char* msg) {
  if (!p->failed) {
    set_err(p->ctx, off, cat, msg);
    p->failed = true;
  }
  return true;
}

/* Checa a profundidade ATUAL (d, não o máximo já visto): a versão anterior
 * comparava max_depth ANTES de registrar d, aceitando SYM_UI_MAX_DEPTH+1
 * níveis de delimitadores e — como parse_unary nunca registrava d — jamais
 * recusando cadeias de '-' unário. Agora d > SYM_UI_MAX_DEPTH recusa e d
 * sempre alimenta ctx->depth. */
static bool depth_ok(P* p, unsigned off, unsigned d) {
  if (d > SYM_UI_MAX_DEPTH) {
    return fail(p, off, SYM_ERR_DEPTH, "nesting too deep (limit exceeded)");
  }
  if (d > p->max_depth) {
    p->max_depth = d;
  }
  return false;
}

static sm_u16 mk_node(P* p, sm_u16 kind, unsigned off, unsigned len,
                      sm_u16 k0, sm_u16 k1) {
  sm_u16 idx;
  sm_node* nd;
  if (p->ctx->n_nodes >= SYM_UI_MAX_NODES || p->ctx->n_kids + 2u > SYM_UI_MAX_KIDS) {
    fail(p, off, SYM_ERR_SIZE, "expression too large (node/child limit)");
    return (sm_u16)-1;
  }
  idx = p->ctx->n_nodes++;
  nd = &p->ctx->nodes[idx];
  nd->kind = kind;
  nd->text_off = (sm_u16)off;
  nd->text_len = (sm_u16)len;
  nd->kids_off = p->ctx->n_kids;
  nd->n_kids = 0;
  if (k0 != (sm_u16)-1) {
    p->ctx->kids[p->ctx->n_kids++] = k0;
    nd->n_kids++;
  }
  if (k1 != (sm_u16)-1) {
    p->ctx->kids[p->ctx->n_kids++] = k1;
    nd->n_kids++;
  }
  return idx;
}

static sm_u16 mk_node_n(P* p, sm_u16 kind, unsigned off, unsigned len,
                        const sm_u16* kids, unsigned n) {
  sm_u16 idx;
  sm_node* nd;
  unsigned j;
  if (p->ctx->n_nodes >= SYM_UI_MAX_NODES ||
      p->ctx->n_kids + n > SYM_UI_MAX_KIDS) {
    fail(p, off, SYM_ERR_SIZE, "expression too large (node/child limit)");
    return (sm_u16)-1;
  }
  idx = p->ctx->n_nodes++;
  nd = &p->ctx->nodes[idx];
  nd->kind = kind;
  nd->text_off = (sm_u16)off;
  nd->text_len = (sm_u16)len;
  nd->kids_off = p->ctx->n_kids;
  nd->n_kids = (sm_u16)n;
  for (j = 0; j < n; j++) {
    p->ctx->kids[p->ctx->n_kids++] = kids[j];
  }
  return idx;
}

static sm_u16 parse_cmp(P* p, unsigned d);
static sm_u16 parse_add(P* p, unsigned d);
static sm_u16 parse_mul(P* p, unsigned d);
static sm_u16 parse_unary(P* p, unsigned d);
static sm_u16 parse_power(P* p, unsigned d);
static sm_u16 parse_primary(P* p, unsigned d);

static void ds_push(P* p, char ch, unsigned col) {
  if (p->n_open <= SYM_UI_MAX_DEPTH + 1u) {
    p->open[p->n_open].ch = ch;
    p->open[p->n_open].col = col;
    p->n_open++;
  }
}

static void ds_pop(P* p) {
  if (p->n_open > 0) {
    p->n_open--;
  }
}

/* Mensagens de delimitador com QUAL caractere e ONDE abriu. */
static bool err_delim_missing(P* p, char want) {
  char msg[64];
  sm_buf b;
  sm_buf_init(&b, msg, sizeof(msg));
  sm_buf_puts(&b, "missing closing '");
  sm_buf_ch(&b, want);
  sm_buf_puts(&b, "' (opened at column ");
  sm_buf_int(&b, (long)(p->n_open > 0 ? p->open[p->n_open - 1u].col : 0u));
  sm_buf_ch(&b, ')');
  msg[b.len < sizeof(msg) ? b.len : sizeof(msg) - 1u] = '\0';
  return fail(p, p->ctx->tk_off[p->at], SYM_ERR_DELIM, msg);
}

static bool err_delim_mismatch(P* p, char want) {
  char msg[64];
  sm_buf b;
  sm_buf_init(&b, msg, sizeof(msg));
  sm_buf_puts(&b, "expected '");
  sm_buf_ch(&b, want);
  sm_buf_puts(
      &b, "' here but found a different closer (open delimiter: '");
  sm_buf_ch(&b, p->n_open > 0 ? p->open[p->n_open - 1u].ch : '?');
  sm_buf_puts(&b, "' at column ");
  sm_buf_int(&b, (long)(p->n_open > 0 ? p->open[p->n_open - 1u].col : 0u));
  sm_buf_ch(&b, ')');
  msg[b.len < sizeof(msg) ? b.len : sizeof(msg) - 1u] = '\0';
  return fail(p, p->ctx->tk_off[p->at], SYM_ERR_DELIM, msg);
}

static bool expect_close(P* p, char want) {
  tk_type t = cur(p);
  if ((want == ')' && t == TK_RP) || (want == ']' && t == TK_RB)) {
    advance(p);
    ds_pop(p);
    return false;
  }
  if (t == TK_END) {
    return err_delim_missing(p, want);
  }
  return err_delim_mismatch(p, want);
}

static sm_u16 parse_primary(P* p, unsigned d) {
  tk_type t = cur(p);
  unsigned off = tok_off(p);
  if (depth_ok(p, off, d)) {
    return (sm_u16)-1;
  }
  switch (t) {
    case TK_NUM: {
      sm_u16 r = mk_node(p, SYM_N_NUM, off, tok_len(p), (sm_u16)-1, (sm_u16)-1);
      advance(p);
      return r;
    }
    case TK_NAME: {
      unsigned len = tok_len(p);
      const char* nm = p->ctx->src + off;
      advance(p);
      if (cur(p) == TK_LP) {
        sm_u16 args[16];
        unsigned na = 0;
        advance(p);
        ds_push(p, '(', off + 1u);
        /* [NDSOLVE/CONDIÇÕES] argumentos de ndsolve aceitam chamadas nuas y(a). */
        const bool ndsolve_call = len == 7u && memcmp(nm, "ndsolve", 7u) == 0;
        if (ndsolve_call) p->bare_call_depth++;
        if (cur(p) == TK_RP) {
          if (ndsolve_call) p->bare_call_depth--;
          return fail(p, tok_off(p), SYM_ERR_ARITY,
                      "function call needs at least one argument");
        }
        for (;;) {
          sm_u16 a = parse_cmp(p, d + 1u);
          if (p->failed) {
            if (ndsolve_call) p->bare_call_depth--;
            return (sm_u16)-1; /* diagnostico já registrado por fail() interno */
          }
          if (na >= 16u) {
            /* SHC-175: overflow-de-capacidade NÃO é sintaxe — diagnosticava-se via caminho
             * genérico com mensagem-FALSA ('trailing input after expression'); causa-real
             * reportada aqui (SYM_ERR_SIZE existe para limite-de-tamanho, types.h). */
            fail(p, off, SYM_ERR_SIZE,
                 "too many arguments (limit exceeded)");
            return (sm_u16)-1;
          }
          args[na++] = a;
          if (cur(p) != TK_COMMA) {
            break;
          }
          advance(p);
        }
        if (expect_close(p, ')')) {
          if (ndsolve_call) p->bare_call_depth--;
          return (sm_u16)-1;
        }
        if (ndsolve_call) p->bare_call_depth--;
        if (name_is_derivative(nm, len)) {
          return mk_node_n(p, SYM_N_FN, off, len, args, na);
        }
        if (name_is_catalog_fn(nm, len)) {
          return mk_node_n(p, SYM_N_FN, off, len, args, na);
        }
        if (name_is_const(nm, len)) {
          /* constante aplicada: SEMANTICA invalida; reconstrui como produto? Nao:
           * conservador — o termo era a constante; os argumentos viram MUL. */
          sm_u16 all[17];
          unsigned j;
          all[0] = mk_node(p, SYM_N_SYM, off, len, (sm_u16)-1, (sm_u16)-1);
          for (j = 0; j < na; j++) {
            all[j + 1u] = args[j];
          }
          {
            sm_u16 acc = all[0];
            for (j = 1; j <= na; j++) {
              acc = mk_node(p, SYM_N_MUL, 0, 0, acc, all[j]);
            }
            return acc;
          }
        }
        if (p->bare_call_depth > 0u) {
          /* Chamada nua dentro de ndsolve (y(a)): preserva a forma escrita;
           * op_ndsolve valida incógnita, aridade e âncora. */
          return mk_node_n(p, SYM_N_FN, off, len, args, na);
        }
        return fail(p, off, SYM_ERR_UNKNOWN_NAME,
                    "unknown function name: only the confirmed catalog is "
                    "supported; use explicit '*' for products");
      }
      /* Funcao do catalogo seguida de outro atomo sem parenteses
       * ('sin x', 'sin 2', 'sin [1,2]'): erro de aridade — 'sin' e
       * funcao conhecida, nao um simbolo livre. Sozinho, antes de
       * '=', ',' ou fim de linha, segue como simbolo (map(sin,...),
       * W=100, 'si' avulso). 'D' fica de fora: operador formal de
       * derivacao, com corpus proprio ('D y' = D * y). */
      if ((name_is_catalog_fn(nm, len) || name_is_derivative(nm, len)) &&
          !(len == 1u && nm[0] == 'D') &&
          (cur(p) == TK_NUM || cur(p) == TK_NAME || cur(p) == TK_LB)) {
        return fail(p, off, SYM_ERR_ARITY,
                    "function needs parentheses around its argument"), (sm_u16)-1;
      }
      return mk_node(p, SYM_N_SYM, off, len, (sm_u16)-1, (sm_u16)-1);
    }
    case TK_LP: {
      sm_u16 r;
      advance(p);
      ds_push(p, '(', off + 1u);
      r = parse_cmp(p, d + 1u);
      if (!p->failed && expect_close(p, ')')) {
        return (sm_u16)-1;
      }
      return r;
    }
    case TK_LB: {
      sm_u16 items[16];
      unsigned ni = 0;
      advance(p);
      ds_push(p, '[', off + 1u);
      if (cur(p) == TK_RB) {
        return fail(p, tok_off(p), SYM_ERR_SYNTAX, "empty list not allowed");
      }
      for (;;) {
        sm_u16 a = parse_cmp(p, d + 1u);
        if (p->failed) {
          return (sm_u16)-1; /* diagnostico já registrado por fail() interno */
        }
        if (ni >= 16u) {
          /* SHC-175: mesma classe-do-sítio-de-args acima (varredura do TU confirmou que só
           * estes DOIS laços conflacionam capacidade-com-propagação-silenciosa). */
          fail(p, off, SYM_ERR_SIZE,
               "too many list items (limit exceeded)");
          return (sm_u16)-1;
        }
        items[ni++] = a;
        if (cur(p) != TK_COMMA) {
          break;
        }
        advance(p);
      }
      if (expect_close(p, ']')) {
        return (sm_u16)-1;
      }
      return mk_node_n(p, SYM_N_LIST, off, 0, items, ni);
    }
    default:
      return fail(p, off, SYM_ERR_SYNTAX, "unexpected token"), (sm_u16)-1;
  }
}

static sm_u16 parse_power(P* p, unsigned d) {
  sm_u16 base = parse_primary(p, d);
  if (p->failed) {
    return (sm_u16)-1;
  }
  /* [FACT] postfix '!' liga MAIS forte que '^': 3!^2 = (3!)^2 e 2^3! = 2^(3!)
   * (o expoente passa por parse_unary → parse_power, que aplica o postfix). */
  while (cur(p) == TK_BANG) {
    unsigned off = tok_off(p);
    advance(p);
    base = mk_node(p, SYM_N_FACT, off, 1u, base, (sm_u16)-1);
    if (p->failed) {
      return (sm_u16)-1;
    }
  }
  if (cur(p) == TK_CARET) {
    unsigned off = tok_off(p);
    advance(p);
    {
      sm_u16 ex = parse_unary(p, d + 1u);
      if (p->failed) {
        return (sm_u16)-1;
      }
      return mk_node(p, SYM_N_POW, off, 0, base, ex);
    }
  }
  return base;
}

static sm_u16 parse_unary(P* p, unsigned d) {
  if (depth_ok(p, tok_off(p), d)) {
    return (sm_u16)-1;
  }
  if (cur(p) == TK_MINUS) {
    unsigned off = tok_off(p);
    advance(p);
    {
      sm_u16 x = parse_unary(p, d + 1u);
      if (p->failed) {
        return (sm_u16)-1;
      }
      return mk_node(p, SYM_N_NEG, off, 0, x, (sm_u16)-1);
    }
  }
  if (cur(p) == TK_PLUS) {
    advance(p); /* '+' unario: ignorado, arvore identica a sem ele */
  }
  return parse_power(p, d);
}

static bool starts_factor(tk_type t) {
  return t == TK_NUM || t == TK_NAME || t == TK_LP || t == TK_LB;
}

static sm_u16 parse_mul(P* p, unsigned d) {
  sm_u16 acc = parse_unary(p, d);
  if (p->failed) {
    return (sm_u16)-1;
  }
  for (;;) {
    tk_type t = cur(p);
    sm_u16 rhs;
    if (t == TK_STAR || t == TK_SLASH) {
      unsigned off = tok_off(p);
      advance(p);
      rhs = parse_unary(p, d + 1u);
      if (p->failed) {
        return (sm_u16)-1;
      }
      acc = mk_node(p, t == TK_STAR ? SYM_N_MUL : SYM_N_DIV, off, 0, acc, rhs);
      continue;
    }
    if (starts_factor(t)) {
      /* multiplicacao IMPLICITIA (regra testada em tests/test_parser.c) */
      rhs = parse_unary(p, d + 1u);
      if (p->failed) {
        return (sm_u16)-1;
      }
      acc = mk_node(p, SYM_N_MUL, tok_off(p), 0, acc, rhs);
      continue;
    }
    break;
  }
  return acc;
}

static sm_u16 parse_add(P* p, unsigned d) {
  sm_u16 acc = parse_mul(p, d);
  if (p->failed) {
    return (sm_u16)-1;
  }
  for (;;) {
    tk_type t = cur(p);
    if (t == TK_PLUS || t == TK_MINUS) {
      unsigned off = tok_off(p);
      advance(p);
      {
        sm_u16 rhs = parse_mul(p, d + 1u);
        if (p->failed) {
          return (sm_u16)-1;
        }
        if (t == TK_MINUS) {
          sm_u16 neg = mk_node(p, SYM_N_NEG, off, 0, rhs, (sm_u16)-1);
          if (p->failed) {
            return (sm_u16)-1;
          }
          rhs = neg;
        }
        acc = mk_node(p, SYM_N_ADD, off, 0, acc, rhs);
        continue;
      }
    }
    break;
  }
  return acc;
}

static sm_u16 parse_cmp(P* p, unsigned d) {
  sm_u16 lhs = parse_add(p, d);
  if (p->failed) {
    return (sm_u16)-1;
  }
  /* [DESIG-FASE1] nível cmp reconhece os SEIS relacionais da spec (§1): '==', '<', '>',
   * '<=', '>=' — cada um vira um nó binário próprio (SYM_N_EQ/LT/GT/LE/GE). Um único operador
   * por expressão (mesma disciplina do '==' histórico: sem encadeamento 'a<b<c'). */
  {
    sm_u16 kind;
    switch (cur(p)) {
      case TK_EQEQ: kind = SYM_N_EQ; break;
      case TK_LT:   kind = SYM_N_LT; break;
      case TK_GT:   kind = SYM_N_GT; break;
      case TK_LE:   kind = SYM_N_LE; break;
      case TK_GE:   kind = SYM_N_GE; break;
      default:      return lhs;
    }
    {
      unsigned off = tok_off(p);
      advance(p);
      sm_u16 rhs = parse_add(p, d + 1u);
      if (p->failed) {
        return (sm_u16)-1;
      }
      return mk_node(p, kind, off, 0, lhs, rhs);
    }
  }
}

/* ------------------------------ API publica ------------------------------ */

sm_u16 sm_parse(sm_parse_ctx* ctx, const char* text) {
  P p;
  sm_u16 root;
  p.bare_call_depth = 0;
  ctx->n_nodes = 0;
  ctx->n_kids = 0;
  ctx->n_toks = 0;
  ctx->depth = 0;
  ctx->err.cat = SYM_ERR_NONE;
  ctx->err.col = 0;
  ctx->err.open_col = 0;
  ctx->err.open_char = '\0';
  ctx->err.msg[0] = '\0';
  ctx->src = text;
  tokenize(ctx);
  if (ctx->err.cat != SYM_ERR_NONE) {
    return (sm_u16)-1;
  }
  p.ctx = ctx;
  p.at = 0;
  p.failed = false;
  p.max_depth = 0;
  p.n_open = 0;
  root = parse_cmp(&p, 0u);
  ctx->depth = (sm_u16)p.max_depth;
  if (p.failed || cur(&p) != TK_END) {
    if (!p.failed) {
      fail(&p, tok_off(&p), SYM_ERR_SYNTAX, "trailing input after expression");
    }
    return (sm_u16)-1;
  }
  return root;
}

bool sm_ast_equal(const sm_parse_ctx* a, sm_u16 ia, const sm_parse_ctx* b, sm_u16 ib) {
  const sm_node *na, *nb;
  unsigned i;
  if (ia == (sm_u16)-1 || ib == (sm_u16)-1) {
    return ia == ib;
  }
  na = &a->nodes[ia];
  nb = &b->nodes[ib];
  if (na->kind != nb->kind || na->n_kids != nb->n_kids) {
    return false;
  }
  if (na->text_len != nb->text_len) {
    return false;
  }
  {
    unsigned j;
    for (j = 0; j < na->text_len; j++) {
      if (a->src[na->text_off + j] != b->src[nb->text_off + j]) {
        return false;
      }
    }
  }
  for (i = 0; i < na->n_kids; i++) {
    if (!sm_ast_equal(a, a->kids[na->kids_off + i], b, b->kids[nb->kids_off + i])) {
      return false;
    }
  }
  return true;
}