/* symmath_adapter.cpp - UNICA parte fora de C99 da camada de texto.
 *
 * Direcao de dependencia permitida: este TU inclui os headers publicos da biblioteca
 * a pasta include/symmath E os headers do nucleo C99 (sym/parser.h). A biblioteca NUNCA
 * inclui nada daqui. O adaptador tradus: texto -> AST (parser do nucleo) -> Expression
 * (construtores da biblioteca) -> operacao -> format/format_into -> sm_result textual.
 *
 * Mapeamento de falhas (contrato da trindade, ver docs/discovery.md):
 *   ausencia matematica        -> Expression nulo    -> SYM_OP_ABSENT
 *   entrada invalida (trap)    -> catch(...)         -> SYM_OP_INVALID_ARG
 *   limite computacional       -> FailureKind/limits -> SYM_OP_RESOURCE_LIMIT
 *   operacao nao implementada  -> FailureKind::NotSupported / ausente na tabela
 *                                -> SYM_OP_NOT_SUPPORTED
 * Regra de apresentacao: o status devolvido NUNCA afirma mais do que o motor disse.
 */
#include "sym/engine.h"

#include <algorithm>
#include <climits>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "sym/parser.h"
#include "sym/util.h"

#include "symmath/algebra/complex.hpp"     /* [AUDIT-a11] complex_conjugate/complex_abs (faces conj/abs_c) */
#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/factor.hpp"
#include "symmath/algebra/parity.hpp"      /* [SPRINT-1/F2] parity via substitute+equivalent */
#include "symmath/algebra/rational.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"
#include "symmath/algebra/trigonometric.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/continuity.hpp" /* [SPRINT-1/F2] classify_continuity_at sobre limit+laterais */
#include "symmath/calculus/integrate.hpp"
#include "symmath/calculus/limit.hpp"
#include "symmath/calculus/rational_shape.hpp" /* [SPRINT-2/F2] analyze_rational: assintotas/buracos (S17 cap 11) */
#include "symmath/calculus/series.hpp"
#include "symmath/calculus/vector_ops.hpp"  /* [UI-R1/MULTIVAR] ondas R1: as 8 portas do SPRINT-1 */
#include "symmath/core/constants.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/engine/composition.hpp"  /* [MAP/APPLY] map_list/try_map_list + recusas nomeadas */
#include "symmath/numeric/roots.hpp"       /* [MISSÃO repl-expand item 2] n_roots/find_root_bracketed */
#include "symmath/numeric/transcendent.hpp" /* [TRANSCENDENTES] passo 3: numv(pi)/numv(e) digitados c/ origem rotulada */
#include "symmath/numeric/sum.hpp"         /* [MISSÃO repl-expand item 2] n_sum/n_product               */
#include "symmath/inequalities/transformations.hpp" /* [DESIG] auto-redução afim no REPL ('2*k+1>0'→'k>-1/2') */
#include "symmath/linalg/matrix.hpp"          /* [SPRINT-1/F1] Vector/ponte lista↔matriz */
#include "symmath/linalg/solve.hpp"        /* [UI-FACEMAT] gap nº7 audit: determinant/inverse (DetResult/InverseResult) */
#include "symmath/linalg/vector_geometry.hpp" /* [SPRINT-1/F1] cross/norm/angle_cos/project_onto */
#include "symmath/numeric/integrate.hpp"   /* [MISSÃO repl-expand item 2] n_integrate                   */
#include "symmath/numeric/optimize.hpp"    /* [MISSÃO repl-expand item 2] find/n_minimize              */
#include "symmath/solver/ode_exact.hpp"
#include "symmath/solver/root_isolation.hpp" /* [STORM] pontos críticos algébricos isolados nas desigualdades */
#include "symmath/solver/ode_families.hpp"
#include "symmath/solver/recurrence.hpp" /* [SPRINT-2/F3] recurrence: solve_linear_recurrence (D1 cap 6) */
#include "symmath/solver/solve.hpp"
#include "symmath/algebra/polynomial.hpp"      /* [DESIG-REPL/INEQ-FACE] degree(): gate polinomial */
#include "symmath/inequalities/inequality.hpp" /* [DESIG-REPL/INEQ-FACE] Relation/constraint bridge */

using namespace symmath;

#ifndef LONG_MAX_C
#define LONG_MAX_C LONG_MAX
#endif

namespace {

/* ---------- utilidades de texto ---------- */

std::string span_to_string(const sm_parse_ctx& ctx, const sm_node& nd) {
  return std::string(ctx.src + nd.text_off, nd.text_len);
}

#define NULL_BOOL() ((bool*)0)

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

/* [SHC-174 / DEC-49-Q3] Arbitragem do dono (SEM big decimal exato): a recusa por estouro de
 * faixa de inteiros ganha canal posicional — detalhe "coluna N" viaja com o qualifier ate
 * out->conditions (renderer publica). Estado de processo unico: mesmo modelo de g_conv_*.
 * Declarado antes de number_from_text por ordem de uso. */
char g_conv_detail[96];
const char* g_conv_detail_ptr = nullptr;
enum NumFail { NF_NONE = 0, NF_FORMAT, NF_RANGE };
NumFail g_num_fail = NF_NONE;

/* Numero textual EXATO sem ponto flutuante no nucleo: digitos + '.' + expoente
 * viram RACIONAL pela propria biblioteca (motor decide; aqui so transporta).
 * Estouro de long e recusa honesta, nunca palpite. */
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
  if (i < t.size()) { /* expoente opcional */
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
        g_num_fail = NF_RANGE;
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
  /* numerador = digits como long com guarda de estouro */
  long num = 0;
  for (size_t k = 0; k < digits.size(); k++) {
    if (num > (LONG_MAX_C - (digits[k] - '0')) / 10) {
      g_num_fail = NF_RANGE;
      *ok = false;
      return Expression();
    }
    num = num * 10 + (digits[k] - '0');
  }
  if (scale_exp >= 0) {
    for (long k = 0; k < scale_exp; k++) {
      if (num > LONG_MAX_C / 10) {
        g_num_fail = NF_RANGE;
        *ok = false;
        return Expression();
      }
      num *= 10;
    }
    return rational(num, 1);
  }
  {
    long den = 1;
    for (long k = 0; k < -scale_exp; k++) {
      if (den > LONG_MAX_C / 10) {
        g_num_fail = NF_RANGE;
        *ok = false;
        return Expression();
      }
      den *= 10;
    }
    return rational(num, den);
  }
}

/* ---------- AST do nucleo -> Expression da biblioteca ---------- */

bool convert(const sm_parse_ctx& pc, sm_u16 idx, Expression* out);

/* ---------- [REPL-UNIVERSAL] tudo eh expressao: operacoes publicas DENTRO de qualquer expressão ----------
 * Diretriz do dono (lei da casa): 'o REPL deve reconhecer TUDO como expressao e sempre avaliar uma
 * expressao'. Consequencia operacional desta fatia: cada operacao publica da lib ganha uma FORMA-EXPRESSAO
 * aqui no tradutor — o no FN da gramatica vira chamada AVALIADA pela MESMA face C++ que o CMD usa
 * (differentiate/integrate/integrate_definite/limit/series/...), devolvendo um Expression REAL. O
 * aninhamento livre vem de GRAÇA: op_solve/op_integrate ja parseiam seus argumentos com sm_parse+convert,
 * logo intg(...) dentro de solve(...) e afins entra sem rota especial no avaliador. Os CMDs permanecem
 * FUNCIONAIS como ACUCAR de aridade fixa (contrato argv textual intacto).
 *
 * Recusa DENTRO de Expressao: quando o nome eh conhecido mas a avaliação nao fecha (sem forma fechada,
 * aridade errada, ausencia provada), o canal g_conv_outcome/g_conv_qualifier carrega a CAUSA tipada ate a
 * porta (op_eval publica no qualifier) — nunca uma mensagem-FALSA de 'nome desconhecido' (familia DIR-8:
 * ausencia != palpite; recusa muda de nome). O diagnóstico rico continua na rota CMD (mesma prova). */
enum ConvOutcome { CONV_OK = 0, CONV_OP_REFUSED };
ConvOutcome g_conv_outcome = CONV_OK;   /* modelo de processo unico: mesmo documentado em text_to_expr */
const char* g_conv_qualifier = nullptr; /* causa nomeada da recusa-de-avaliacao (snake_case curto) */

bool conv_refuse(const char* qualifier) {
  g_conv_outcome = CONV_OP_REFUSED;
  g_conv_qualifier = qualifier;
  return false;
}

/* [D-AVULSO] Arbitragem NOVA do dono (relato direto): na rota de expressao AVULSA — linha sem comando
 * e eval(...), isto é, op_eval — D(f,x[,n]) CALCULA a derivada pela MESMA face da lib que diff usa
 * (differentiate), então 'D(sin(x),x)' publica cos(x) em vez do dump de nó formal. A arbitragem anterior
 * ([DSOLVE/D]: nó FORMAL, nunca valor calculado) permanece LITERALMENTE INTACTA em todas as rotas que
 * consomem EQUAÇÃO estruturalmente (dsolve/solve/eq/intg/...): esses ops parseiam os próprios argumentos
 * nas portas dedicadas e deixam esta flag FALSE — a árvore da EDO chega ao classificador aninhada e formal.
 * Modelo de processo único: mesmo documentado em g_conv_outcome/text_to_expr. */
bool g_derivative_computed_mode = false;

/* =================== [DECL-FIRST/declare] registro de funções declaradas ===================
 * Arbitragem do dono (caso-gatilho colado ao vivo): 'y=function(x); D(y,x)' — com o contexto
 * ESTABELECIDO pelo próprio usuário, a resposta honesta é expor o nó FORMAL derivative(y,...)
 * (mesma apresentação canônica pinada no lote nested-D anterior: expand(D(sin(x),x)) →
 * derivative(sin(x),list(1))), e NÃO a recusa/zero. A sessão notifica cada declaração via
 * SYM_OP_DECLARE_FN (append-only em engine.h); os gates de D computado consultam este registro:
 *   • nome declarado ⇒ nó FORMAL derivative_term(func,{ordem}) — estrutura verdadeira, jamais zero;
 *   • nome livre     ⇒ recusa <function_status_undeclared> intacta (blindagem anterior).
 * Capacidade fixa (alvo embarcado: sem heap novo; identificador ≤31 como a própria lib). Estado
 * por processo único — mesmo modelo documentado em g_conv_outcome/text_to_expr. */
const char* g_declared_functions[64];
/* [DECL-FIRST/F2] a VARIÁVEL declarada viaja pelo canal (argc==2, contrato combinado com
 * diff-operation): os gates montam Assumptions EXPLÍCITO {function_of(sym,var)} por chamada —
 * propagação nominal, nunca estado mudo dentro da lib. Entradas antigas argc==1 ficam com
 * var nula e seguem servidas pelo caminho de construção local (compat retroativa). */
const char* g_declared_vars[64];
unsigned g_n_declared_functions = 0u;
static char g_declared_storage[64][32];
static char g_declared_var_storage[64][32];

/* [SPEC-A4/§5-alt-2] Setting de precisão da sessão ('precision N'): 0 = desligado (default —
 * precisa de trabalho da máquina). Quando ligado, numv SEM dígitos explícitos usa este valor e
 * rotula 'fonte:session'; dígitos explícitos vencem e rotulam 'fonte:explicita'. Estado de
 * processo único (mesmo modelo documentado de g_conv e g_declared). */
long long g_precision_setting_digits = 0;

static bool name_span_eq(const char* a, unsigned la, const char* b) {
  if (la != (unsigned)strlen(b)) return false;
  for (unsigned t = 0u; t < la; t++) {
    if (a[t] != b[t]) return false;
  }
  return true;
}

/* protótipo: definição na seção das portas de EDO (usa deq_collect_factors/deq_fold). */
bool formal_differentiation_extend(const Expression& e, long long extra,
                                   const Expression& variable, Expression* out);

/* [DECL-FIRST/F2] protótipo: definição na seção das portas de EDO (usa o registro acima). */
bool declared_hypothesized_diff(const Expression& e, const Expression& variable,
                                long long order, Expression* out, const char** reason,
                                bool* var_covered);

bool declared_function_name(const Expression& e) {
  if (e.is_null() || e.type() != NodeType::Symbol) return false;
  const Identifier id = e.symbol_identity();
  if (id.empty()) return false;
  for (unsigned k = 0u; k < g_n_declared_functions; k++) {
    if (name_span_eq(id.data(), id.length(), g_declared_functions[k])) return true;
  }
  return false;
}

static bool valid_decl_name(const char* nm, unsigned len) {
  if (len == 0u || len > 31u) return false;
  for (unsigned i = 0u; i < len; i++) {
    const char c = nm[i];
    const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                    ((c >= '0' && c <= '9') && i > 0u) || c == '_';
    if (!ok) return false;
  }
  return true;
}

sm_status op_declare_fn(const char* const* argv, int argc, sm_result* out) {
  if (argc < 1 || argc > 2 || argv == nullptr || argv[0] == nullptr) {
    copy_capped("declare_arity", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  /* [DECL-FIRST/F2] contract append-only: argc==2 leva (nome, variável) para o Assumptions
   * explícito dos gates; argc==1 segue declarando sem variável (hosts antigos). */
  const char* declared_var_text = (argc == 2) ? argv[1] : nullptr;
  if (argc == 2 && (declared_var_text == nullptr || !valid_decl_name(declared_var_text, (unsigned)strlen(declared_var_text)))) {
    copy_capped("declare_var_invalid", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  {
    unsigned len = (unsigned)strlen(argv[0]);
    if (len > 0u && argv[0][0] == '!') {
      /* remoção: rebind a valor / clear da sessão varrem o registro. Idempotente:
       * remover o que não existe não é erro (ausência ≠ falha). */
      const char* nm = argv[0] + 1;
      unsigned nlen = len - 1u;
      for (unsigned k = 0u; k < g_n_declared_functions; k++) {
        if (name_span_eq(nm, nlen, g_declared_functions[k])) {
          for (; k + 1u < g_n_declared_functions; k++) {
            g_declared_functions[k] = g_declared_functions[k + 1u];
          }
          g_n_declared_functions--;
          break;
        }
      }
      return SYM_OP_OK;
    }
    if (!valid_decl_name(argv[0], len)) {
      copy_capped("declare_name_invalid", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    for (unsigned k = 0u; k < g_n_declared_functions; k++) {
      if (name_span_eq(argv[0], len, g_declared_functions[k])) {
        /* [DECL-FIRST/F2] redeclaração ATUALIZA a variável quando traz uma nova (medido:
         * 'y=function(t); y=function(x)' precisa mover o par — hypothesis FunctionOf da
         * segunda declaração é a vigente). Sem variável no argv: mantém o existente. */
        if (declared_var_text != nullptr) {
          unsigned vl = (unsigned)strlen(declared_var_text);
          for (unsigned t = 0u; t < vl; t++) g_declared_var_storage[k][t] = declared_var_text[t];
          g_declared_var_storage[k][vl] = '\0';
          g_declared_vars[k] = g_declared_var_storage[k];
        }
        return SYM_OP_OK;
      }
    }
    if (g_n_declared_functions >= 64u) {
      copy_capped("declaration_registry_full", out->qualifier,
                  sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_RESOURCE_LIMIT;
    }
    {
      unsigned t;
      for (t = 0u; t < len; t++) g_declared_storage[g_n_declared_functions][t] = argv[0][t];
      g_declared_storage[g_n_declared_functions][len] = '\0';
      if (declared_var_text != nullptr) {
        unsigned vl = (unsigned)strlen(declared_var_text);
        for (t = 0u; t < vl; t++) g_declared_var_storage[g_n_declared_functions][t] = declared_var_text[t];
        g_declared_var_storage[g_n_declared_functions][vl] = '\0';
        g_declared_vars[g_n_declared_functions] = g_declared_var_storage[g_n_declared_functions];
      } else {
        g_declared_vars[g_n_declared_functions] = nullptr;
      }
    }
    g_declared_functions[g_n_declared_functions] = g_declared_storage[g_n_declared_functions];
    g_n_declared_functions++;
    return SYM_OP_OK;
  }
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

/* Slot inteiro >= lo a partir de um no convertido (ordem de diff, grau de series). */
bool conv_int_arg(const Expression& e, long lo, long* out) {
  const auto rat = e.try_rational();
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
    const std::vector<Expression> bounds = range_args[k + 1u].args();
    ranges->push_back(IteratedRange{range_args[k], bounds[0], bounds[1]});
    k += 2u;
  }
  return !ranges->empty();
}

/* Tabela das ops-de-expressao registradas nesta fatia; espelha o catalogo do parser.
 * A ANTI-regressao (test_universal_expr) percorre comando×catalogo×tabela e cobra paridade. */
bool is_expression_op_name(const std::string& n) {
  static const char* const kExprOps[] = {"diff", "intg", "lim", "series", "solve", "at",
                                         "simplify", "expand", "factor", "together", "apart",
                                         "cancel", "texp", "treduce", "numv",
                                         /* [SPEC-A4/LN-ALIAS] alias longo append-only de numv */
                                         "numeric", "substitute",
                                         "roots", "find_root", "n_sum", "n_product",
                                         "n_integrate", "optimize",
                                         /* [SPRINT-1/F1] geometria de vetores (lista literal [a,b,c]) */
                                         "cross", "norm_sq", "norm", "angle_cos", "project_onto",
                                         /* [SPRINT-1/F2] paridade/continuidade (veredito-átomo) */
                                         "parity", "classify_continuity_at",
                                         /* [SPRINT-2] analyze_rational + recurrence (forma-expressão das faces novas) */
                                         "analyze_rational", "recurrence",
                                         /* [UI-FACEMAT/gap7] núcleo matricial sobre listas-aninhadas
                                          * (det/dot/matmul/inverse/transpose): Expressão-própria sem CMD histórico —
                                          * MESMA classificação de cross/norm/geometria (não-comando ⇒ fora da tabela
                                          * exportada comando-espelho; visível no doc ui/docs/grammar.md). */
                                         "det", "dot", "matmul", "inverse", "transpose",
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
                                         "conj", "abs_c"};
  for (const char* k : kExprOps) {
    if (n == k) return true;
  }
  return false;
}

/* adiantamento: mapa de FailureKind definido mais abaixo na camada de operações */
sm_status map_failure(FailureKind f);
/* adiantamento: classificador π/e definido na seção numv (mesmo critério de causa tipada) */
bool carries_symbolic_constant(const Expression& e);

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
  *out = Matrix::from_rows(rows);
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
    if (item.type() != NodeType::Symbol) {
      *refusal = "vars_not_symbols";
      return false;
    }
    out_vars->push_back(diff_var(item));
  }
  return true;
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
/* adiantamentos da ilha numérica (definidos na seção das portas CMD; mesmas fábricas) */
Expression approx_to_expr(const Approximation& a);
Expression complex_point_expr(const ComplexApproximation& c);

/* [FASE-ALGEBRAICA] Aproximação dentro de CONTÊINER (add/mul em volta de ~valor) também conta para
 * o RÓTULO de apresentação: '0 + ~1.414214' não pode dizer [exato] sobre um dígito estimado.
 * Recursão puramente de apresentação — nada matemático é decidido aqui. */
bool carries_approximate(const Expression& e) {
  if (e.is_null()) return false;
  if (is_approximate(e)) return true;
  for (const Expression& child : e.args()) {
    if (carries_approximate(child)) return true;
  }
  return false;
}

/* [SOLVAL] Núcleo compartilhado CMD≡expressão de at(expr, sol): aplica a expressão em CADA regra
 * da lista de soluções (um valor por solução — semântica de ALTERNATIVAS, que é exatamente o caso
 * de solve(eq,x); sistemas simultâneos seguem pela rota CMD com publicação rica). Cada elemento de
 * sol precisa ser uma equação reparseável xi==valor ( nó EvEqual da própria lib — nenhum Rule novo).
 * A substituição usa a face pública substitute(vector<Replacement>) — a MESMA que consome os elos
 * de SolutionSet (overload da ponte SOLVE→substitute, gr-X03). Simplificação é camada de APRESENTAÇÃO
 * (mesma disciplina de [SOLVE-SIMP]): nunca decide nada matemático. O motivo da recusa sai por
 * ponteiro nomeado (canal qualifier DIR-8), jamais silêncio. */
bool eval_at_core(const Expression& target, const Expression& sol,
                  Expression* out, const char** refusal) {
  if (!is_list(sol)) {
    *refusal = "at_sol_not_a_list";
    return false;
  }
  const std::vector<Expression> elems = sol.args();
  if (elems.empty()) {
    *refusal = "at_sol_empty";
    return false;
  }
  std::vector<Expression> values;
  for (const Expression& rule : elems) {
    if (rule.is_null() || rule.type() != NodeType::Fn ||
        rule.fn_kind() != FnKind::EvEqual || rule.args().size() != 2u) {
      *refusal = "at_rule_not_equation";
      return false;
    }
    const std::vector<Expression> sides = rule.args();
    /* substituição por elemento via a sobrecarga vector<Replacement> (ponte SOLVE→substitute) */
    Expression sub = substitute(
        target, std::vector<Replacement>{Replacement{sides[0], sides[1]}});
    if (sub.is_null()) {
      *refusal = "at_substitute_absent";
      return false;
    }
    const Expression simp = simplify(sub);
    values.push_back(simp.is_null() ? sub : simp);
  }
  *out = list(values);
  return true;
}

/* ============================================================================
 * [DESIG-REPL/INEQ-FACE] FACE DE DESIGUALDADES no solve (gap nº6 do audit a8).
 *
 * MISSÃO: 'solve(x^2-4>0,x)' parava em RECUSA CRUA ('operacao nao suportada pelo motor'
 * sem literal). A lib já traz o motor pronto (inequalities/{inequality,analysis,
 * transformations}.hpp + solver/solve): o que faltava era a COSTURA nesta borda.
 *
 * MÉTODO (zero máquinas novas — só faces públicas da lib):
 *   1. relational nó atômico lhs R rhs (constraint_from_expression) -> f = lhs - rhs
 *      (subtrair preserva o SENTIDO em ℝ; nenhuma inversão nasce aqui);
 *   2. pontos críticos = raízes EXATAS de f==0 via solve() da casa, exigindo status
 *      Complete (completude PROVADA pelo motor; sem prova nada publicado);
 *   3. cada solução é classificada: RACIONAL (try_rational -> participa das fronteiras),
 *      ESTRITAMENTE COMPLEXA (is_complex_number com im≠0: não cruza o eixo real — ignorada)
 *      ou REAL-IRRACIONAL/radical => RECUSA NOMEADA (ordenação em ℝ fora de Q não existe
 *      nesta casa: 'sem prova nada publicado', jamais palpite);
 *   4. cada intervalo entre fronteiras consecutivas é AMOSTRADO num ponto racional médio
 *      exato ((a+b)/2 em Q; rays usam r∓1); o sinal de f na amostra sai por substitute+
 *      simplify+try_rational (fecho EXATO em ℚ para polinômios) e decide o segmento pela
 *      relação pedida. Raízes são incluídas nos segmentos quando a relação é NÃO-ESTRITA
 *      (f(r)=0 satisfaz <= e >= por avaliação direta).
 *   5. peças publicadas como AST da casa (cond_less/.../cond_and/cond_equal numa List):
 *      reparseáveis pela gramática cmp (§DESIG-FASE1), exceto os nós Extended ±infinity
 *      da linha inteira (borda documentada em ui/docs/grammar.md).
 *
 * Recusas nomeadas APPEND-ONLY (canal qualifier, ≤31 bytes): cada uma diz a CAUSA.
 * ==========================================================================*/

struct InequalitySolution {
  std::vector<Expression> pieces; /* união disjuntiva: átomo/conjunção por trecho */
  bool empty_proven = false;      /* relação FALSA em toda reta: conjunto vazio PROVADO */
};

/* Varredura própria de símbolos livres (o helper collect_free_symbols do adapter vive mais
 * abaixo e tem outro escopo; aqui o nome distingue para evitar colisões de merge). */
static void ineq_collect_symbols(const Expression& expression, std::vector<Expression>& acc) {
  if (expression.is_null()) return;
  if (expression.type() == NodeType::Symbol) {
    for (const Expression& seen : acc)
      if (seen == expression) return;
    acc.push_back(expression);
    return;
  }
  for (const Expression& child : expression.args()) ineq_collect_symbols(child, acc);
}

static bool ineq_mentions(const Expression& root, const Expression& needle) {
  std::vector<Expression> acc;
  ineq_collect_symbols(root, acc);
  for (const Expression& s : acc)
    if (s == needle) return true;
  return false;
}

/* Rational canônico -> nó Expression canônico (divisão fechada + simplify; Q puro). */
static Expression rational_to_expr(const Rational& value) {
  return simplify(number(value.numerator()) / number(value.denominator()));
}

/* Semântica de UM segmento aberto: o interior nunca contém raiz, logo o sinal da amostra
 * é Negative(=-1)/Positive(=+1) e Zero impossible por construção. */
static bool relation_accepts_sign(Relation relation, int sign) {
  switch (relation) {
    case Relation::Less:
    case Relation::LessEqual:
      return sign < 0;
    case Relation::Greater:
    case Relation::GreaterEqual:
      return sign > 0;
    default:
      return false; /* Equal/NotEqual gateados antes desta função */
  }
}

/* A relação inclui zeros (f(r)=0 satisfaz)? Só as NÃO-ESTRITAS. */
static bool relation_includes_zero(Relation relation) {
  return relation == Relation::LessEqual || relation == Relation::GreaterEqual;
}

/* Peça "todos os reais": x está entre -infinity e +infinity (nós Extended da casa). */
static Expression ineq_full_line_piece(const Expression& variable) {
  return cond_and({cond_greater(variable, negative_infinity()),
                   cond_less(variable, positive_infinity())});
}

/* [STORM] Fronteira de amostragem com LOCALIZAÇÃO CERTIFICADA em Q:
 *   * racional       -> singleton [r,r] exato (point_exact);
 *   * irracional real -> intervalo ABERTO isolado por isolate_real_roots; a EXPRESSÃO publicada é a
 *     forma radical que o solve() já devolve (±√d etc.) — a raiz NUNCA entra aproximada no resultado;
 *     o double só serve de CHAVE DE MATCHING rotulada ~ contra o certificado do intervalo.
 * sort_lo/sort_hi são o certificado de posição usado pela ordenação determinística e pela
 * amostragem (ponto médio entre hi_i e lo_{i+1} ∈ Q sempre). */
struct CriticalBoundary {
  Rational sort_lo;
  Rational sort_hi;
  Expression expr;
  bool point_exact = false;
};

static double rat_to_double_checked(const Rational& value,
                                    const char** overflow_reason) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long()) {
    *overflow_reason = "critical_isol_match_overflow";
    return 0.0;
  }
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

/* Rational(a,b) − c e (hi+lo)/2 fechado em Q (mesma disciplina das amostras racionais). */
static Rational rat_shift(const Rational& value, long long delta) {
  return Rational(value.numerator() + Integer(delta) * value.denominator(), value.denominator());
}
static Rational rat_midpoint(const Rational& left, const Rational& right) {
  const Rational sum(left.numerator() * right.denominator() + right.numerator() * left.denominator(),
                     left.denominator() * right.denominator());
  return Rational(sum.numerator(), sum.denominator() * Integer(2LL));
}

bool solve_inequality_core(const Expression& relation_node, const Expression& variable,
                           InequalitySolution* out_sol, const char** refusal) {
  *refusal = nullptr;
  out_sol->pieces.clear();
  out_sol->empty_proven = false;

  InequalityConstraint constraint;
  if (!constraint_from_expression(relation_node, &constraint)) {
    *refusal = "relation_not_an_atom";
    return false;
  }
  const Relation relation = constraint.relation;
  if (relation == Relation::Equal) {
    /* forma de EQUAÇÃO segue a rota solve histórica (nunca interceptada por engano) */
    *refusal = "relation_is_equation_use_solve";
    return false;
  }
  if (relation == Relation::NotEqual) {
    /* != é complemento — fora da fatia 1; ausência HONESTA nomeada (gramática nem emite '!') */
    *refusal = "relation_neq_unsupported";
    return false;
  }

  /* Passo 1: f = lhs - rhs (sentido preservado por subtração injectiva em ℝ). */
  Expression f = simplify(constraint.lhs - constraint.rhs);
  if (f.is_null()) {
    *refusal = "relation_form_lost";
    return false;
  }

  /* Passo 1b: SEM símbolos livres => relação constante: decidida POR EVALUAÇÃO EXATA. */
  std::vector<Expression> symbols;
  ineq_collect_symbols(f, symbols);
  if (symbols.empty()) {
    const OrderResult order = compare_values(f, number(0));
    bool holds;
    if (order == OrderResult::Less) {
      holds = (relation == Relation::Less || relation == Relation::LessEqual);
    } else if (order == OrderResult::Greater) {
      holds = (relation == Relation::Greater || relation == Relation::GreaterEqual);
    } else if (order == OrderResult::Equal) {
      holds = relation_includes_zero(relation);
    } else {
      *refusal = "constant_order_not_decidable";
      return false;
    }
    if (holds) {
      out_sol->pieces.push_back(ineq_full_line_piece(variable));
    } else {
      out_sol->empty_proven = true;
    }
    return true;
  }

  /* Passo 2: a desconhecida PEDIDA precisa aparecer na relação (ausência nomeada). */
  if (!ineq_mentions(f, variable)) {
    *refusal = "variable_not_in_relation";
    return false;
  }

  /* Passo 3: família fechat 1 = POLINÔMIO univariado; o resto recusa nomeada. */
  const DegreeResult deg = degree(f, variable);
  if (!deg.is_polynomial) {
    *refusal = "non_polynomial_inequality";
    return false;
  }

  /* Passo 4 [STORM]: pontos críticos EXATOS via solve() da casa; completidade exigida. Racionais
   * seguem a rota histórica; reais-irracionais (±√d) ganham ISOLAMENTO CERTIFICADO
   * (isolate_real_roots) + expressão radical publicada pelo solver — antes desta fatia a ausência
   * era <critical_points_not_rational> (gap uiA, corpus 226). */
  std::vector<Rational> critical;
  std::vector<Expression> algebraic_irrational;   // valores radiciais reais (na ordem do solver)
  {
    SolutionSet roots;
    try {
      roots = solve({cond_equal(f, number(0))}, std::vector<Expression>{variable},
                    Assumptions(), SolveOptions());
    } catch (...) {
      *refusal = "roots_solver_trap";
      return false;
    }
    if (map_failure(roots.failure) != SYM_OP_OK) {
      *refusal = "inequality_roots_absent";
      return false;
    }
    /* [STORM] Coleta das soluções do solver em três classes: racionais (Q), complexos
     * genuínos (ignorados no eixo real — pin do dono) e algébricos NÃO-racionais candidatos.
     * Candidato só vira fronteira com rootness PROVADA; os não provados vão para `unverified`
     * e disparam UMA re-rodada incremental com ClosedFormPolicy::Radicals (superfície de
     * regressão zero: dispara somente onde antes se recusava critical_points_not_rational). */
    auto collect = [&](const SolutionSet& roots,
                       std::vector<Rational>& rational_out,
                       std::vector<Expression>& irrational_out,
                       std::vector<Expression>& unverified_out) -> bool {
      for (const auto& assignment_set : roots.solutions) {
        for (const auto& rule : assignment_set) {
          const Expression value = simplify(rule.to);
          if (value.try_rational()) {
            rational_out.push_back(*value.try_rational());
            continue;
          }
          if (is_complex_number(value)) {
            /* par estritamente complexo: NÃO cruza o eixo real — não divide sinais em ℝ.
             * Parte imaginária zero (=real disfarçado) volta ao mundo racional. */
            const std::vector<Expression> parts = value.args();
            if (parts.size() == 2u) {
              const std::optional<Rational> im = parts[1].try_rational();
              if (im && im->is_zero()) {
                const std::optional<Rational> re = parts[0].try_rational();
                if (re) {
                  rational_out.push_back(*re);
                  continue;
                }
              } else if (im) {
                continue; /* complexa genuína: ignorada POR CONSTRUTO do eixo real */
              }
            }
          }
          /* rootness por substituição simbólica: f(c)=0 dobrando em Q (f PRIMEIRO expandido —
           * pow(fator,2) aninhado não dobra; medido nos probes do card; a torre (√d)²->d exige
           * simplify∘expand∘simplify). Sem prova => UNVERIFIED
           * (recusa nomeada após a re-rodada de radicais): grau ≥ 5 sem forma fechada continua
           * fora — RootOf não dobra em zero, recusa honesta (não-Sturm-brute-force silencioso). */
          const Expression fe = expand(f);
          const Expression substituted =
              simplify(expand(simplify(substitute(fe, std::vector<Replacement>{Replacement{variable, value}}))));
          if (!(substituted == number(0))) {
            unverified_out.push_back(value);
            continue;
          }
          bool duplicate = false;
          for (const Expression& prior : irrational_out)
            if (prior == value) duplicate = true;
          if (!duplicate) irrational_out.push_back(value);
        }
      }
      return true;
    };
    if (!roots.proven_empty()) {
      if (roots.status != SolveStatus::Complete) {
        *refusal = "critical_points_not_complete";
        return false;
      }
      std::vector<Expression> unverified;
      if (!collect(roots, critical, algebraic_irrational, unverified)) return false;
      if (!unverified.empty()) {
        /* Re-rodada INCREMENTAL: mesma equação, política Radicals (Solve vs Roots da Wolfram).
         * Só roda onde a rota default publicaria objeatos RootOf — antes desta fatia, recusa. */
        critical.clear();
        algebraic_irrational.clear();
        SolveOptions radical_policy;
        radical_policy.closed_form = ClosedFormPolicy::Radicals;
        SolutionSet radicals;
        try {
          radicals = solve({cond_equal(f, number(0))}, std::vector<Expression>{variable},
                           Assumptions(), radical_policy);
        } catch (...) {
          *refusal = "roots_solver_trap";
          return false;
        }
        if (map_failure(radicals.failure) != SYM_OP_OK ||
            (!radicals.proven_empty() && radicals.status != SolveStatus::Complete)) {
          *refusal = "critical_points_not_complete";
          return false;
        }
        unverified.clear();   // a re-rodada SUBSTITUI a lista: candidatos da rota default não herdam
        if (!collect(radicals, critical, algebraic_irrational, unverified)) return false;
        if (!unverified.empty()) {
          *refusal = "critical_root_not_verified";
          return false;
        }
      }
    }
  }

  /* Fronteiras com certificado de localização (passo 4b, só quando há irracionais). */
  std::vector<CriticalBoundary> boundaries;
  for (const Rational& r : critical)
    boundaries.push_back({r, r, rational_to_expr(r), true});
  if (!algebraic_irrational.empty()) {
    const RootIsolationResult iso = isolate_real_roots(f, variable);
    if (!iso.ok()) {
      *refusal = iso.refusal == RootIsolationRefusal::SturmOverBudget
                     ? "critical_isolation_over_budget"
                     : "critical_isolation_refused";
      return false;
    }
    if (!iso.complete) {
      *refusal = "critical_isolation_incomplete";
      return false;
    }
    /* Folhas ABERTAS = raízes irracionais certificadas; os singletons do isolamento já estão na
     * lista racional (mesma varredura de raíz racional por baixo) — contagem tem de CASAR com as
     * expressões radiciais provadas acima; divergência => mismatch NOMEADO (nunca chute). */
    std::vector<const IsolatedRealRoot*> open_leaves;
    for (const IsolatedRealRoot& leaf : iso.roots)
      if (!leaf.point_exact) open_leaves.push_back(&leaf);
    if (open_leaves.size() != algebraic_irrational.size()) {
      *refusal = "critical_isol_count_mismatch";
      return false;
    }
    /* Matching por chave aproximada ~ (ORDEM entre raízes não existe como álgebra em Q; a
     * certificação vem de rootness simbólica + disjunção dos certificados — o double indexa,
     * nunca publica). Ambiguidade/ausência => recusa nomeada. */
    std::vector<size_t> leaf_user(open_leaves.size(), std::size_t(-1));   // USO por folha (não por candidato)
    std::vector<size_t> assignment(algebraic_irrational.size(), std::size_t(-1));
    for (size_t i = 0; i < algebraic_irrational.size(); i++) {
      const Expression approximated = n_evaluate(algebraic_irrational[i]);
      if (approximated.type() != NodeType::Numeric) {
        *refusal = "critical_value_not_digitizable";
        return false;
      }
      const double probe = approximated.numeric_payload();
      size_t found = SIZE_MAX;
      size_t hits = 0;
      for (size_t j = 0; j < open_leaves.size(); j++) {
        const char* overflow = nullptr;
        const double lo = rat_to_double_checked(open_leaves[j]->interval.lower(), &overflow);
        if (overflow) { *refusal = overflow; return false; }
        const double hi = rat_to_double_checked(open_leaves[j]->interval.upper(), &overflow);
        if (overflow) { *refusal = overflow; return false; }
        if (probe > lo && probe < hi) { found = j; ++hits; }
      }
      if (hits != 1u || found == std::size_t(-1) || leaf_user[found] != std::size_t(-1)) {
        *refusal = "critical_isol_match_ambiguous";
        return false;
      }
      leaf_user[found] = i;
      assignment[i] = found;
    }
    for (size_t i = 0; i < algebraic_irrational.size(); i++) {
      const IsolatedRealRoot& leaf = *open_leaves[assignment[i]];
      boundaries.push_back({leaf.interval.lower(), leaf.interval.upper(),
                           algebraic_irrational[i], false});
    }
  }
  /* ordem determinística + dedupe por posição certificada (raízes múltiplas não duplicam fronteira;
   * localizações disjuntas tornam a ordenação total e livre de ambiguidade). */
  std::sort(boundaries.begin(), boundaries.end(),
            [](const CriticalBoundary& a, const CriticalBoundary& b) {
              if (a.sort_lo != b.sort_lo) return a.sort_lo < b.sort_lo;
              return !a.point_exact && b.point_exact;   // desempate determinístico defensivo
            });
  {
    std::vector<CriticalBoundary> unique;
    for (const CriticalBoundary& boundary : boundaries) {
      bool duplicate = false;
      for (const CriticalBoundary& prior : unique)
        if (prior.sort_lo == boundary.sort_lo && prior.sort_hi == boundary.sort_hi) duplicate = true;
      if (!duplicate) unique.push_back(boundary);
    }
    boundaries.swap(unique);
  }

  /* Passo 5: fronteiras como nós canônicos (racionais ou radicais EXATOS do solver). */
  std::vector<Expression> bounds;
  bounds.reserve(boundaries.size());
  for (const CriticalBoundary& boundary : boundaries) bounds.push_back(boundary.expr);
  const size_t k = bounds.size();
  const bool include_roots = relation_includes_zero(relation);

  /* Amostragem EXATA por segmento: k+1 intervalos abertos separados pelas fronteiras. Cada amostra
   * é um RACIONAL derivado dos CERTIFICADOS (nunca das raízes): raia esquerda = lo₀−1, entre
   * fronteiras adjacentes = (hiᵢ+loᵢ₊₁)/2 ∈ Q, raia direita = hi_{k−1}+1. Como cada raiz vive
   * estritamente no seu certificado, t satisfaz rᵢ < t < rᵢ₊₁ e f(t) dobra exato em Q. */
  std::vector<bool> selected(k + 1u, false);
  for (size_t i = 0; i <= k; i++) {
    Rational sample_rat;
    if (boundaries.empty()) {
      /* SEM fronteiras (zero reais): um único segmento (a reta inteira); qualquer ponto
       * decide seu sinal — 0 é canônico e sempre exato em Q. */
      sample_rat = Rational(0LL);
    } else if (i == 0u) {
      sample_rat = rat_shift(boundaries[0].sort_lo, -1); /* raio esquerdo: lo₀ − 1 */
    } else if (i == k) {
      sample_rat = rat_shift(boundaries[k - 1].sort_hi, 1); /* raio direito: hi_{k−1} + 1 */
    } else {
      sample_rat = rat_midpoint(boundaries[i - 1].sort_hi, boundaries[i].sort_lo);
    }
    const Expression sample = rational_to_expr(sample_rat);
    const Expression at_sample =
        simplify(substitute(f, std::vector<Replacement>{Replacement{variable, sample}}));
    const std::optional<Rational> value = expand(at_sample).try_rational();
    if (!value) {
      /* impossível para polinômio sobre Q — defesa honesta: ausência tipada, nunca chute */
      *refusal = "sample_sign_not_decidable";
      return false;
    }
    selected[i] = relation_accepts_sign(relation, value->sign());
  }

  /* Solutions isoladas: raiz cujos dois lados vizinhos NÃO foram selecionados e a relação
   * inclui zeros (ex.: (x-1)^2<=0 => {1}) — átomo x==r reparseável. */
  if (include_roots && !selected.empty()) {
    for (size_t t = 0; t < k; t++) {
      if (!selected[t] && !selected[t + 1]) {
        out_sol->pieces.push_back(cond_equal(variable, bounds[t]));
      }
    }
  }

  /* Runs de segmentos selecionados contíguos; fusão através da raiz intermediária SOMENTE
   * quando a relação a inclui (>=/<=). Raiz exclusiva (<,>) separa runs — correto mesmo em
   * raiz de multiplicidade par (a União fica com o furo, ex.: x^2>0 => x<0 ou x>0). */
  size_t i = 0;
  while (i <= k) {
    if (!selected[i]) {
      i++;
      continue;
    }
    size_t end = i;
    while (end < k && include_roots && selected[end + 1]) end++;
    const bool lo_ray = (i == 0u);
    const bool hi_ray = (end == k);
    Expression piece;
    if (lo_ray && hi_ray) {
      piece = ineq_full_line_piece(variable);
    } else {
      Expression conj_a;
      Expression conj_b;
      bool has_a = false;
      bool has_b = false;
      if (!lo_ray) {
        /* orientação canônica de leitura: a desconhecida à ESQUERDA ('x > a', 'x >= a') */
        conj_a = include_roots ? cond_geq(variable, bounds[i - 1])
                               : cond_greater(variable, bounds[i - 1]);
        has_a = true;
      }
      if (!hi_ray) {
        conj_b = include_roots ? cond_leq(variable, bounds[end])
                               : cond_less(variable, bounds[end]);
        has_b = true;
      }
      if (has_a && has_b) {
        piece = cond_and({conj_a, conj_b});
      } else {
        piece = has_a ? conj_a : conj_b;
      }
    }
    out_sol->pieces.push_back(piece);
    i = end + 1;
  }

  if (out_sol->pieces.empty()) {
    /* nenhum segmento selecionado e nenhuma raiz isolada: conjunto vazio provado pela
     * partição completa (cada ponto da reta foi coberto por algum teste acima). */
    out_sol->empty_proven = true;
  }
  return true;
}

/* protótipo: collect_free_symbols definido mais abaixo (anonymous namespace das operações). */
namespace {
void collect_free_symbols(const Expression& expression, std::vector<Expression>& acc);
}

/* [UI-R1/FOLD — classe BUG-DAS-02 na borda] DOBRAMENTO NUMÉRICO antes de publicar o resultado de
 * uma operação whose forma é ARITMÉTICA PURAMENTE NUMÉRICA. Medido RED no dono (pós-cfff4da):
 * dot([1,2],[1,4]) publicava '1 * 1 + 2 * 4' em vez de 9 — a face da lib (dot de matrix.hpp) publica
 * composição pura por contrato ('o dot público publica composição pura', src/linalg/
 * vector_geometry.cpp), e a BORDA era quem devia dobrar (precedente interno: folded_dot da geometria;
 * externo: simplify fecha — corpus 245 linha 2 media simplify(dot(...)) == 11).
 * Portão certo em vez de reimplementação: full_simplify da lib (canonização §12 das suítes DAS —
 * mesmo motor que fecha racionais/potências). GUARD DE ALCANCE: só dobra quando NÃO HÁ símbolo livre
 * na árvore — composições simbólicas (dot([x,y],[x,y]) = x*x + y*y, golden 245 linha 3) permanecem
 * BYTE-A-BYTE idênticas; drift-zero por construção nas famílias existentes. */
Expression fold_if_pure_numeric(const Expression& e) {
  if (e.is_null()) return e;
  std::vector<Expression> free_symbols;
  collect_free_symbols(e, free_symbols);
  if (!free_symbols.empty()) return e; /* forma simbólica: composição preservada (sem reorder) */
  const Expression folded = full_simplify(e);
  return folded.is_null() ? e : folded;
}

/* [REPL-EVAL/FOLD] Linha avulsa/eval(...) devolvia a composição CRUA ('1+1' -> '1 + 1'):
 * op_eval só fazia parse + redução de desigualdade e imprimia. Dobramento recursivo de
 * SUBÁRVORES puramente numéricas (folhas Rational/Numeric/Constant sob Add/Mul/Pow/Complex,
 * sem Symbol e sem Fn) via full_simplify — mesmo portão de fold_if_pure_numeric, agora
 * bottom-up: '1+1' -> 2, '(1+1)*x' -> 2*x, 'x+1+1' -> x+2, enquanto 'x+1', 'sin(1)',
 * 'pi+1' e relações ficam byte-a-byte (nada simbólico é reordenado nem avaliado). */
bool subtree_is_closed_numeric(const Expression& e) {
  switch (e.type()) {
    case NodeType::Rational:
    case NodeType::Numeric:
    case NodeType::Constant:
      return true;
    case NodeType::Add:
    case NodeType::Mul:
    case NodeType::Pow:
    case NodeType::Complex:
      if (e.args().empty()) return false;
      for (const Expression& child : e.args())
        if (!subtree_is_closed_numeric(child)) return false;
      return true;
    default:
      return false; /* Symbol, Fn, List, Derivative, relações, ...: nunca dobra aqui */
  }
}

Expression fold_numeric_subtrees(const Expression& e, bool in_add = false) {
  if (e.is_null() || e.args().empty()) return e;
  /* Forma de SINAL: Mul(-1, u) e Pow(u, -1) sao representacao de sinal/inverso do parser
   * (impressos '- u' / 'u^(-1)'); dobrar vira '+ -1' / '1/2' e muda goldens por ruido. */
  /* Bloqueia Mul(-1, ·) como forma de sinal ('- u'): dobrar dentro de Add imprimiria
   * 'x + -5' em vez de 'x - (2 + 3)'. Fora de Add, Mul(-1, composto) ('-(2+3)', '-2^2')
   * DOBRA: full_simplify fecha em -5/-4. Mul(-1, folha) nunca dobra (sinal puro). */
  if (e.type() == NodeType::Mul && e.args().size() == 2u) {
    const auto is_minus_one = [](const Expression& f) {
      return f.type() == NodeType::Rational && f.try_rational().has_value() && *f.try_rational() == Rational{-1};
    };
    const auto is_leaf = [](const Expression& f) {
      return f.type() == NodeType::Rational || f.type() == NodeType::Numeric || f.type() == NodeType::Constant;
    };
    if ((is_minus_one(e.args()[0]) && is_leaf(e.args()[1])) ||
        (is_minus_one(e.args()[1]) && is_leaf(e.args()[0])) || in_add)
      return e;
  }
  if (e.type() == NodeType::Pow && e.args().size() == 2u &&
      e.args()[1].type() == NodeType::Rational && e.args()[1].try_rational().has_value() &&
      *e.args()[1].try_rational() == Rational{-1})
    return e;
  if (subtree_is_closed_numeric(e)) {
    const Expression folded = full_simplify(e);
    return folded.is_null() ? e : folded;
  }
  std::vector<Expression> rebuilt;
  bool changed = false;
  for (const Expression& arg : e.args()) {
    const Expression child = fold_numeric_subtrees(arg, e.type() == NodeType::Add);
    if (!child.is_null() && !expr_equal(child, arg)) changed = true;
    rebuilt.push_back(child.is_null() ? arg : child);
  }
  if (!changed) return e;
  switch (e.type()) {
    case NodeType::Add: return rebuilt.size() == 1u ? rebuilt.front() : make_add(rebuilt);
    case NodeType::Mul: return rebuilt.size() == 1u ? rebuilt.front() : make_mul(rebuilt);
    case NodeType::Pow:
      return rebuilt.size() == 2u ? make_pow(rebuilt[0], rebuilt[1]) : e;
    case NodeType::List: return list(rebuilt);
    case NodeType::Fn:
      if (is_custom_function(e)) return custom_function(custom_function_name(e), rebuilt);
      return make_fn(e.fn_kind(), rebuilt);
    default: return e; /* tipos exóticos: poda incompleta é segura; cabeça perdida não é */
  }
}

/* [AUDIT-REPL/E1] O sistema que chegou tem ALGUMA EQUACAO ('==')? solve() consome EQUACOES: um
 * membro sem no relacional Equal nao traz relacao alguma para resolver. Medido RED: 'solve(x,y)'
 * e 'solve(1,x)' recusavam CRUO ('entrada invalida para esta operacao' SEM <token>, audit E1),
 * embora a sessao ja publique causa nomeada em toda recusa da casa.
 * NAO e palpite de forma: relation_from_expression e a leitura ESTRUTURAL do proprio AST da casa
 * (porta publica inequalities/inequality.hpp) — a MESMA porta que o gate da face de desigualdades
 * ja usa nesta borda. Distinto do literal da lib 'relation_not_an_equation' (que nomeia entrada
 * RELACIONAL sem igualdade — desigualdade pura): aqui falta a relacao INTEIRA. A recusa sai na
 * BORDA, antes de gastar chamada de motor (mesma disciplina do [CALL-PREFLIGHT] da sessao).
 * Literal APPEND-ONLY; paridade CMD ≡ forma-exexpressao garantida pelas duas rotas chamarem aqui. */
bool system_has_equation(const std::vector<Expression>& equations) {
  for (const Expression& entry : equations) {
    Relation relation;
    if (relation_from_expression(entry, &relation) && relation == Relation::Equal) {
      return true;
    }
  }
  return false;
}

bool eval_expression_op(const std::string& name, const sm_parse_ctx& pc,
                        const sm_node& nd, Expression* out) {
  std::vector<Expression> args;
  if (!collect_call_args(pc, nd, args)) {
    return false; /* falha de conversao dos filhos: propaga (nao eh recusa-de-avaliacao) */
  }
  try {
    if (name == "diff") {
      if (args.size() < 2u || args.size() > 3u) return conv_refuse("diff_arity");
      long order = 1;
      if (args.size() == 3u && !conv_int_arg(args[2], 1, &order)) {
        return conv_refuse("diff_order_not_positive_int");
      }
      /* [D-ZERO-BLINDAGEM] arbitragem do dono: derivar SÍMBOLO LIVRE dobraria a zero por
       * presunção silenciosa (d[y,x]=0 — y tratado como constante). Recusa NOMEADA acionável;
       * zero legítimo permanece quando o argumento não é símbolo (constantes/polinômios).
       * MUNDO FORMAL intocado: portas dedicadas (dsolve/solve/eq/intg/expand) seguem consumindo
       * nós Derivative formais — regressão pinada no corpus 196.
       * [DECL-FIRST/declare] refinamento do dono (caso colado): símbolo DECLARADO como função
       * tem resposta honesta que não é nem zero nem ausência — expõe o nó FORMAL
       * derivative(func,{ordem}) (mesma apresentação canônica do expand formal). */
      if (args[0].type() == NodeType::Symbol) {
        /* [DECL-FIRST/F2] símbolo declarado COM variável registrada segue pela via lib: a
         * derivation é decidida pela hypothesis FunctionOf(sym,var) — medido: declaração em
         * OUTRA variável devolve a verdade matemática da derivada parcial (0), nunca o nó
         * local cego à variável. Sem variável no registro (hosts antigos): nó local legítimo. */
        if (declared_function_name(args[0])) {
          const char* rsn1 = nullptr;
          bool cov1 = false;
          Expression ext1;
          if (declared_hypothesized_diff(args[0], args[1], order, &ext1, &rsn1, &cov1) && cov1) {
            *out = ext1;
            return true;
          }
          if (cov1) {
            if (rsn1 != nullptr) return conv_refuse(rsn1);
            return conv_refuse("differentiate_absent");
          }
          *out = derivative_term(args[0], {order});
          return true;
        }
        return conv_refuse("function_status_undeclared");
      }
      /* [DECL-FIRST/F2] via lib com hypotheses EXPLÍCITAS (Leibniz completa — substitui a
       * construção parcial anterior); construção local segue como fallback apenas para
       * declarações antigas sem variável no registro (compat retroativa). */
      {
        const char* rsn = nullptr;
        bool covered = false;
        Expression ext;
        if (declared_hypothesized_diff(args[0], args[1], order, &ext, &rsn, &covered)) {
          *out = ext;
          return true;
        }
        /* construction local serve SÓ declarações antigas sem variável no registro; quando a
         * declaração TRAZ variável a lib é a autoridade — ausência tipada dela é a resposta
         * (medido: mismatch y=function(t)/d/dx deixa de ser mascarado pelo fallback). */
        if (!covered && formal_differentiation_extend(args[0], order, args[1], &ext)) {
          *out = ext;
          return true;
        }
        if (rsn != nullptr) {
          /* tentativa COM hypotheses já deu ausência tipada: o literal da lib é a causa */
          return conv_refuse(rsn);
        }
        /* caminho SEM declarações envolvidas: cálculo real atual (byte-idêntico ao pré-F2) */
        {
          const char* r2 = nullptr;
          Expression r = differentiate_with_reason(args[0], args[1], Assumptions{}, &r2);
          if (r.is_null()) {
            if (r2 != nullptr) return conv_refuse(r2);
            return conv_refuse("differentiate_absent");
          }
          *out = r;
          return true;
        }
      }
    }
    if (name == "intg") {
      /* MESMA politica do CMD intg: dominio Real declarado por este chamador ([QUAD-PARAM/2a]). */
      IntegrateOptions opts;
      opts.domain = AntiderivativeDomain::Real;
      /* [UIW/G2/E6] RANGES-LISTA como FORMA-EXPRESSÃO da superfície E6 já pública na lib
       * (integrate_iterated; specs/docs/design/api_propostas_calculo.md §2.E6). DOIS formatos
       * fechados, detectados pela FORMA dos argumentos (nada de adivinhação):
       *   R1 — intg(f,[v,lo,hi],...): listas completas de 3 (>=1), convenção WL;
       *   R2 — intg(f,v,[lo,hi],...): pares variável+lista-de-bordas de 2 (>=1 par);
       * forma mista/tamanho errado/slot '@' ⇒ recusa nomeada append-only da borda.
       * Causas tipadas da lib chegam VERBATIM (iter_range_inverted / duplicate_range_variable —
       * integração_refusal_name é o canal único); recusa nomeada ⇒ recusa nomeada AQUI nas duas
       * portas (parity CMD≡expr), incluindo a lista invertida que antes publicava 1/4·x² mudo. */
      /* Gatilho por ENTRADA (qualquer LISTA em args[1] convida ao modo ranges): formas curtas
       * ([x,0]) caem AQUI e recebem o literal de forma malformada — nunca voltam silenciosamente
       * para a rota legacy e saíram com outra causa (<intg_no_closed_form> medido RED). */
      const bool looks_like_ranges =
          args.size() >= 2u &&
          ((is_list(args[1])) ||
           (!is_list(args[1]) && args.size() >= 3u && is_list(args.back())));
      if (looks_like_ranges) {
        std::vector<IteratedRange> ranges;
        const char* shape_refusal = nullptr;
        std::vector<Expression> range_args(args.begin() + 1, args.end()); /* sem o integrando */
        if (!conv_ranges_from_call_args(range_args, &ranges, &shape_refusal)) {
          return conv_refuse(shape_refusal != nullptr ? shape_refusal
                                                      : "intg_range_shape_invalid");
        }
        /* UMA faixa ⇒ integrate_definite (paridade byte-a-byte com a forma legacy plana: mesmos
         * gates de borda simbólica/domínio; integrate_iterated com 1 range NÃO gateia bordas —
         * medido: intg(y,[x,0,x]) publicava x·y formal onde intg(y,x,0,x) recusa
         * <symbolic_bounds_not_rational>). Multifaixas é o território exclusivo da E6. */
        IntegrationResult r =
            ranges.size() == 1u ? integrate_definite(args[0], ranges[0], Assumptions(), opts)
                                : integrate_iterated(args[0], ranges, Assumptions(), opts);
        if (!r.resolved()) {
          return conv_refuse(r.refusal != IntegrationRefusal::None
                                 ? integration_refusal_name(r.refusal)
                                 : "intg_definite_unresolved");
        }
        if (r.refusal == IntegrationRefusal::IterRangeInverted) {
          /* dependência invertida NÃO publica valor: a causa tipada da lib é a resposta
           * (E6 §5.2 pin RED-first exigido exatamente por isto; literal verbatim da lib). */
          return conv_refuse(integration_refusal_name(r.refusal));
        }
        *out = r.value;
        return true;
      }
      if (args.size() == 2u) {
        IntegrationResult r = integrate(args[0], args[1], Assumptions(), opts);
        if (!r.resolved()) return conv_refuse("intg_no_closed_form");
        *out = r.value;
        return true;
      }
      if (args.size() == 4u) {
        IteratedRange range{args[1], args[2], args[3]};
        IntegrationResult r = integrate_definite(args[0], range, Assumptions(), opts);
        if (!r.resolved()) return conv_refuse("intg_definite_unresolved");
        *out = r.value;
        return true;
      }
      return conv_refuse("intg_arity");
    }
    if (name == "lim") {
      /* [DESIG-REPL/b2-audit] paridade CMD≡expressão: 4º slot OPCIONAL de direção lateral
       * (mesma convenção Wolfram -1/+1 e mesmas recusas nomeadas do op_limit). */
      if (args.size() != 3u && args.size() != 4u) return conv_refuse("lim_arity");
      Direction direction; /* TwoSided por default: forma histórica intacta */
      if (args.size() == 4u) {
        /* forma-dobra antes da leitura: '-1' chega como AST de sinal (não racional); o
         * dobramento é camada de apresentação (nunca decide nada matemático). */
        const Expression dir_node = simplify(args[3]);
        const std::optional<Rational> dir_rat = dir_node.try_rational();
        if (!dir_rat || !dir_rat->is_integer()) {
          return conv_refuse("limit_direction_invalid");
        }
        const long dir = dir_rat->numerator().to_long_long();
        if (dir < -1 || dir > 1) {
          return conv_refuse("limit_direction_invalid");
        }
        if (dir < 0) {
          direction.kind = DirectionKind::FromBelow;
        } else if (dir > 0) {
          direction.kind = DirectionKind::FromAbove;
        }
      }
      LimitResult r = limit(args[0], limit_point(args[1], args[2], direction));
      if (!r.resolved()) return conv_refuse("limit_unresolved");
      *out = r.value;
      return true;
    }
    if (name == "series") {
      if (args.size() != 4u) return conv_refuse("series_arity");
      long n = 0;
      if (!conv_int_arg(args[3], 1, &n)) return conv_refuse("series_order_not_positive_int");
      SeriesData data = series(args[0], args[1], n, args[2]);
      Expression poly = normal_series(data);
      if (poly.is_null()) return conv_refuse("series_absent");
      *out = poly;
      return true;
    }
    if (name == "taylor") {
      /* [AUDIT-a9/TAYLOR-FACE] taylor(f,x,n) ≡ series(f,x,0,n): MESMA porta de series com ponto
       * fixo 0 (aritmética de Taylor clássica). A semântica de 'n' é a DA CASA (nº de termos de
       * SeriesData/normal_series — idêntica à de series, nunca inventar outra). Recusas espelham
       * as de series com prefixo próprio (append-only). */
      if (args.size() != 3u) return conv_refuse("taylor_arity");
      long n = 0;
      if (!conv_int_arg(args[2], 1, &n)) return conv_refuse("taylor_order_not_positive_int");
      SeriesData data = series(args[0], args[1], n, number(0));
      Expression poly = normal_series(data);
      if (poly.is_null()) return conv_refuse("taylor_absent");
      *out = poly;
      return true;
    }
    if (name == "conj") {
      /* [AUDIT-a11/FACES-CX] conj(z): conjugado de z̄ em Q(i) — inverte o sinal da parte
       * imaginária e distribui sobre soma/produto/potência inteira de operandos redutíveis
       * (CM01–CM05 do contrato da lib). Fora do alcance a lib devolve AUSÊNCIA e a borda a
       * publica como recusa nomeada — jamais z mudo fingindo conjugação (contrato DES-12). */
      if (args.size() != 1u) return conv_refuse("conj_arity");
      const Expression c = symmath::complex_conjugate(args[0]);
      if (c.is_null()) return conv_refuse("conjugate_out_of_scope");
      *out = c;
      return true;
    }
    if (name == "abs_c") {
      /* [AUDIT-a11/FACES-CX] abs_c(z) = |z| = sqrt(re²+im²): RACIONAL EXATO quando re²+im² é
       * quadrado perfeito (|3+4i|=5, par 3-4-5 clássico); caso contrário a forma simbólica
       * sqrt(re²+im²) exata (|1+i|=√2) — aproximação nunca promovida a exato em silencio. */
      if (args.size() != 1u) return conv_refuse("abs_c_arity");
      const Expression m = symmath::complex_abs(args[0]);
      if (m.is_null()) return conv_refuse("complex_abs_out_of_scope");
      *out = m;
      return true;
    }
    if (name == "solve") {
      /* [SOLVAL] FORMA-EXPRESSÃO de solve: equação única → lista canônica de regras reparseáveis
       * xi==valor ( nó EvEqual). Sistemas multi-equação e publicações ricas (status/condições/
       * multiplicity) seguem pela rota CMD — documentado como borda no progresso da missão. */
      if (args.size() != 2u) return conv_refuse("solve_arity");
      std::vector<Expression> unk;
      if (is_list(args[1])) {
        /* [FIX-UAF] args() devolve TEMPORÁRIO: iterators sobre ele danglingavam antes da cópia
         * (medido: 'eval(solve([..],[x,y]))' SEGFAULTAVA com n=1108 elementos fantasma — o mesmo
         * padrão já registrado no classificador transcendental de op_solve). Cópia nomeada primeiro. */
        const std::vector<Expression> unk_elems = args[1].args();
        unk.assign(unk_elems.begin(), unk_elems.end());
      } else {
        unk.push_back(args[1]);
      }
      if (unk.empty()) return conv_refuse("solve_arity");
      /* Desempacotamento de LISTA de equações MESMO padrão do op_solve (CMD): antes esta rota
       * passava o nó List INTEIRO como um único membro de {eqs} — medição pós-fiação:
       * 'eval(solve([x*y==1,...],[x,y]))' saía <solve_unsupported> enquanto o CMD nomeava
       * <nonlinear_system_out_of_slice>. Paridade comando≡expressão exige a MESMA forma.
       * Cópia nomeada antes dos iterators (lição FIX-UAF abaixo). */
      std::vector<Expression> eqs;
      if (is_list(args[0])) {
        const std::vector<Expression> items = args[0].args();
        eqs.assign(items.begin(), items.end());
      } else {
        eqs.push_back(args[0]);
      }
      /* [DESIG-REPL/INEQ-FACE] paridade CMD≡expressão: mesma core da face de desigualdades
       * (gap nº6) E MESMAS regras de gate do op_solve: relação pura única → engine; sistema com
       * relações puras → recusa nomeada própria; sistema MIXTO [eq,ineq] → motor histórico. */
      {
        bool saw_pure_relation = false;
        bool saw_equation_or_other = false;
        Expression relation_node;
        for (const Expression& eq : eqs) {
          InequalityConstraint probe;
          if (constraint_from_expression(eq, &probe) && probe.relation != Relation::Equal) {
            saw_pure_relation = true;
            relation_node = eq;
          } else {
            saw_equation_or_other = true;
          }
        }
        if (saw_pure_relation && !saw_equation_or_other) {
          if (eqs.size() != 1u) return conv_refuse("inequality_system_unsupported");
          if (unk.size() != 1u) return conv_refuse("solve_needs_single_variable");
          InequalitySolution solution;
          const char* why = nullptr;
          if (!solve_inequality_core(relation_node, unk[0], &solution, &why)) {
            return conv_refuse(why);
          }
          if (solution.empty_proven) return conv_refuse("solve_no_solutions");
          *out = list(solution.pieces);
          return true;
        }
      }
      /* [AUDIT-REPL/E1] Paridade CMD≡expressao: sem nenhuma EQUACAO no sistema nao ha o que
       * resolver — causa propria em vez do generic <solve_unsupported> (medido RED:
       * 'eval(solve(x,y))' publicava <solve_unsupported>, que diz "motor nao suporta" onde o
       * diagnostico honesto e "faltou a relacao"). */
      if (!system_has_equation(eqs)) return conv_refuse("solve_requires_relation");
      SolutionSet set;
      try {
        set = solve(eqs, unk, Assumptions(), SolveOptions());
      } catch (...) {
        return conv_refuse("solve_trap");
      }
      const sm_status fs = map_failure(set.failure);
      if (fs != SYM_OP_OK) {
        /* [SPRINT-0/RECUSAS-CRUAS fiada] paridade CMD≡expressão: causa tipada da lib
         * (SolutionSet.refusal, append-only) vence o palpite local. */
        if (set.refusal != SolveRefusal::None) {
          return conv_refuse(solve_refusal_name(set.refusal));
        }
        return conv_refuse("solve_unsupported");
      }
      if (set.proven_empty() || set.solutions.empty()) {
        /* ausência PROVADA ≠ lista-vazia-muda: recusa nomeada (borda registrada na missão) */
        return conv_refuse("solve_no_solutions");
      }
      std::vector<Expression> rules;
      for (const auto& assignment_set : set.solutions) {
        if (assignment_set.size() != 1u) {
          /* vínculo múltiplo num só nó não tem forma de equação: rota CMD publica melhor */
          return conv_refuse("solve_multi_assign_use_cmd");
        }
        const Expression from_value = assignment_set[0].from;
        const Expression to_raw = assignment_set[0].to;
        const Expression simplified = simplify(to_raw);
        rules.push_back(make_fn(FnKind::EvEqual, {from_value, simplified.is_null() ? to_raw : simplified}));
      }
      *out = list(rules);
      return true;
    }
    if (name == "at") {
      if (args.size() != 2u) return conv_refuse("at_arity");
      const char* why = nullptr;
      Expression result;
      if (!eval_at_core(args[0], args[1], &result, &why)) {
        return conv_refuse(why);
      }
      *out = result;
      return true;
    }
    /* [FASE-ALGEBRAICA] normalização algébrica como forma-expressão: MESMAS faces dos CMDs
     * (*_report quando existem — recusa ESTRUTURADA ganha causa nomeada no canal de qualifier). */
    if (name == "simplify" || name == "factor" || name == "together" || name == "cancel") {
      /* qualifier genérico estável: nome exato da porta já vem do canal de erro da sessão */
      if (args.size() != 1u) return conv_refuse("frontier_arity");
      FrontierReport rep = (name == "simplify") ? simplify_report(args[0])
                            : (name == "factor") ? factor_report(args[0])
                            : (name == "together") ? together_report(args[0])
                                                   : cancel_report(args[0]);
      if (rep.failed()) {
        return conv_refuse(rep.reason != nullptr ? rep.reason : "frontier_refused");
      }
      if (rep.expression.is_null()) return conv_refuse("frontier_absent");
      *out = rep.expression;
      return true;
    }
    if (name == "apart") {
      if (args.size() < 1u || args.size() > 2u) return conv_refuse("apart_arity");
      FrontierReport rep = args.size() == 2u ? apart_report(args[0], args[1])
                                             : apart_report(args[0]);
      if (rep.failed()) {
        return conv_refuse(rep.reason != nullptr ? rep.reason : "frontier_refused");
      }
      if (rep.expression.is_null()) return conv_refuse("frontier_absent");
      *out = rep.expression;
      return true;
    }
    if (name == "expand") {
      if (args.size() != 1u) return conv_refuse("expand_arity");
      Expression r = expand(args[0]);
      if (r.is_null()) return conv_refuse("expand_absent");
      *out = r;
      return true;
    }
    if (name == "texp" || name == "treduce") {
      if (args.size() != 1u) return conv_refuse("trig_arity");
      Expression r = (name == "texp") ? trig_expand(args[0]) : trig_reduce(args[0]);
      if (r.is_null()) return conv_refuse("trig_transform_absent");
      *out = r;
      return true;
    }
    if (name == "numv" || name == "numeric") {
      /* espelho fiel do op_numeric: só publica o que o motor AVALIOU numericamente; a ausência
       * mantém as causas tipadas já medidas (transcendentais x não-digitizável). O flag de
       * apresentação [aproximado] não viaja dentro de expressão — os dígitos '~' vivem no próprio
       * valor formatado pela ilha Numeric. [NUMV-DISTRIB] compostas com π/e fecham agora pela rota
       * recursiva estrutural DENTRO da expressão ('1+numv(pi)' dobra para 1+~π).
       * [SPEC-A4/LN-ALIAS] 'numeric' é alias LONGO append-only desta MESMA porta (numv canônico). */
      if (args.size() != 1u && args.size() != 2u) return conv_refuse("numv_arity");
      /* [DESIG-REPL/b1-audit] paridade CMD≡expressão: 2º slot OPCIONAL de dígitos
       * solicitados (mesma validação/rotulagem do op_numeric). */
      long long requested_digits = static_cast<long long>(machine_precision().decimal_digits);
      /* [SPEC-A4/§5-alt-2] o setting da sessão vale quando não há dígitos explícitos na chamada
       * (a ROTULAGEM fonte:session|explicita vive no laudo da rota CMD — expression-truth não
       * carrega conditions; paridade de VALOR mantida entre as duas portas). */
      if (g_precision_setting_digits > 0) {
        requested_digits = g_precision_setting_digits;
      }
      if (args.size() == 2u) {
        /* dobra-first pela MESMA disciplina do slot de direção do lim (presentation-fold) */
        const Expression digits_node = simplify(args[1]);
        const std::optional<Rational> digits_rat = digits_node.try_rational();
        if (!digits_rat || !digits_rat->is_integer() ||
            !digits_rat->numerator().fits_long_long() ||
            digits_rat->numerator().to_long_long() < 1) {
          return conv_refuse("numv_digits_invalid");
        }
        requested_digits = digits_rat->numerator().to_long_long();
      }
      Expression val = n_evaluate(args[0]);
      if (!val.is_null() && is_approximate(val)) {
        *out = val;
        return true;
      }
      const NumvEvaluated rec =
          numv_eval(args[0], requested_digits);
      if (rec.available && rec.origin == NumericOrigin::MachineApproximation) {
        *out = approximate(Numeric{rec.value.to_double().value_or(0.0)});
        return true;
      }
      if (!rec.available &&
          (rec.refusal == NumvRefusal::SymbolNotBound ||
           rec.refusal == NumvRefusal::DivisionByZero ||
           rec.refusal == NumvRefusal::DenominatorNearZero ||
           rec.refusal == NumvRefusal::ExponentBeyondCap ||
           rec.refusal == NumvRefusal::BindingCycle ||
           rec.refusal == NumvRefusal::MagnitudeOutsideDouble ||
           rec.refusal == NumvRefusal::NonIntegerExponent)) {
        return conv_refuse(numv_refusal_name(rec.refusal));
      }
      if (val.is_null()) return conv_refuse("numeric_absent");
      if (rec.refusal == NumvRefusal::FunctionOutsideRoute && carries_symbolic_constant(val)) {
        return conv_refuse("transcendent_not_digitized");   /* resíduo real (item d do dono) */
      }
      return conv_refuse("numeric_not_digitizable");
    }
    if (name == "substitute") {
      /* substituição escalar da face pública (structural.hpp); simultaneidade multi-par é da lib
       * (initializer_list/vector<Replacement>) — aqui a forma canônica de 3 argumentos. */
      if (args.size() != 3u) return conv_refuse("substitute_arity");
      Expression r = substitute(args[0], args[1], args[2]);
      if (r.is_null()) return conv_refuse("substitute_absent");
      *out = r;
      return true;
    }
    /* [FASE-NUMERICA] ilha numérica como forma-expressão: MESMAS faces dos CMDs (numeric/*);
     * ausência tipada continua viajando por failure_kind_name/numeric_status_name (canais da casa).
     * Valores aproximados saem como nós Numeric (~dígitos): o rótulo [aproximado] é coberto pelo
     * carries_approximate da rota EXPRESSÃO. Perda de apresentação registrada no progresso:
     * roots perde o sufixo 'mult:n' (a multiplicações viram REPETIÇÕES na lista — o invariante
     * 'soma das multiplicações == grau' fica visível na contagem); optimize perde minimo_em/escopo
     * (só o valor; a rota CMD publica o resto nomeado). */
    if (name == "roots") {
      if (args.size() != 2u) return conv_refuse("roots_arity");
      RootsResult r = n_roots(args[0], args[1]);
      const sm_status fs = map_failure(r.failure);
      if (fs != SYM_OP_OK) return conv_refuse(failure_kind_name(r.failure));
      if (r.roots.empty()) return conv_refuse("roots_no_witness");
      std::vector<Expression> items;
      for (std::size_t k = 0; k < r.roots.size(); k++) {
        const unsigned long mult =
            k < r.multiplicities.size() ? r.multiplicities[k] : 1ul;
        for (unsigned long m = 0; m < (mult > 0ul ? mult : 1ul); m++) {
          items.push_back(complex_point_expr(r.roots[k]));
        }
      }
      *out = list(items);
      return true;
    }
    if (name == "find_root") {
      /* bordas PRECISAM ser racionais (mesma prova da bisseção da casa: mudança de sinal +
       * continuidade ⇒ cota rigorosa); borda simbólica cai em recusa nomeada idêntica ao CMD. */
      if (args.size() != 4u) return conv_refuse("find_root_arity");
      const auto lo = expand(args[2]).try_rational();
      const auto hi = expand(args[3]).try_rational();
      if (!lo.has_value() || !hi.has_value()) {
        return conv_refuse("find_root_borders_not_rational");
      }
      FindRootResult r = find_root_bracketed(args[0], args[1], *lo, *hi);
      const sm_status fs = map_failure(r.failure);
      if (fs != SYM_OP_OK) return conv_refuse(failure_kind_name(r.failure));
      if (r.point.empty()) return conv_refuse("find_root_no_witness");
      *out = complex_point_expr(r.point[0]);
      return true;
    }
    if (name == "n_sum" || name == "n_product") {
      if (args.size() < 4u || args.size() > 5u) return conv_refuse((name == "n_sum") ? "n_sum_arity"
                                                                                      : "n_product_arity");
      Expression step = number(1);
      if (args.size() == 5u) step = args[4];
      NSumResult r = (name == "n_product")
                         ? n_product(args[0], args[1], args[2], args[3], step)
                         : n_sum(args[0], args[1], args[2], args[3], step);
      const sm_status fs = map_failure(r.failure);
      if (fs != SYM_OP_OK) return conv_refuse(failure_kind_name(r.failure));
      if (!r.value.trustworthy()) {
        /* ausência tipada do método (Zero mágico do default jamais publicado — DEC-07/F10) */
        return conv_refuse(numeric_status_name(r.status));
      }
      *out = approx_to_expr(r.value);
      return true;
    }
    if (name == "n_integrate") {
      /* [UIW/G3] MULTIDIMENSÃO como forma-expressão: intg ranges-lista R1 ([v,lo,hi], ≥1 —
       * SEM o formato de pares R2 aqui: a porta numérica só declara listas completas na lib,
       * convenção WL NIntegrate). Fubini adaptativo-aninhado é da lib; a borda publica valor±cota
       * rotulado e as recusas tipadas. Forma malformada ⇒ literal append-only da borda.
       * [UIW/G3/BORDAS] dobras numéricas nas BORDAS (precedente UI-R1/FOLD): '-1'/'0-1' chegam
       * como AST não-reduzida (mul(-1,1)/add) e a porta numérica exige racional canônico — a lib
       * INTEGRA [-1,1] corretamente (medido em probe), então a redução é apresentação, não decisão;
       * fold_if_pure_numeric só dobra sem símbolo livre (bordas dependentes pi/x intactas). */
      /* Gatilho por ENTRADA espelhado do intg: QUALQUER lista em args[1] abre o modo ranges —
       * paridade CMD≡expr para formas curtas ([x,0] → shape_invalid nas duas rotas; medido RED:
       * a rota expr caía em <n_integrate_arity> enquanto o CMD nomeava a forma). */
      if (args.size() >= 2u && is_list(args[1])) {
        std::vector<IteratedRange> ranges;
        for (std::size_t k = 1u; k < args.size(); k++) {
          if (!is_list(args[k]) || args[k].args().size() != 3u) {
            return conv_refuse("n_integrate_range_shape_invalid");
          }
          const std::vector<Expression> items = args[k].args(); /* cópia nomeada: lição FIX-UAF */
          ranges.push_back(
              IteratedRange{items[0], fold_if_pure_numeric(items[1]), fold_if_pure_numeric(items[2])});
        }
        NIntegrationResult r;
        try {
          r = n_integrate(args[0], ranges);
        } catch (...) {
          return conv_refuse("n_integrate_range_shape_invalid");
        }
        const sm_status fs = map_failure(r.failure);
        if (fs != SYM_OP_OK) return conv_refuse(failure_kind_name(r.failure));
        if (!r.value.trustworthy()) return conv_refuse(numeric_status_name(r.status));
        *out = approx_to_expr(r.value);
        return true;
      }
      if (args.size() != 4u) return conv_refuse("n_integrate_arity");
      NIntegrationResult r = n_integrate(args[0], {IteratedRange{args[1], args[2], args[3]}});
      const sm_status fs = map_failure(r.failure);
      if (fs != SYM_OP_OK) return conv_refuse(failure_kind_name(r.failure));
      if (!r.value.trustworthy()) return conv_refuse(numeric_status_name(r.status));
      *out = approx_to_expr(r.value);
      return true;
    }
    if (name == "optimize") {
      /* SÓ o valor viaja na forma-expressão (otimalidade não se prova por amostragem: o contrato
       * da ilha jamais devolve Rigorous). minimo_em/escopo/avisos seguem na rota CMD nomeados. */
      if (args.size() != 2u) return conv_refuse("optimize_arity");
      OptimizationResult r = n_minimize(args[0], {args[1]});
      const sm_status fs = map_failure(r.failure);
      if (fs != SYM_OP_OK) return conv_refuse(failure_kind_name(r.failure));
      if (!r.value.trustworthy()) return conv_refuse(numeric_status_name(r.status));
      *out = approx_to_expr(r.value);
      return true;
    }
    /* [SPRINT-1/F1 LINALG-CROSS] geometria de vetores como FORMA-EXPRESSÃO (pin do gabarito A1:
     * cross([2,0,0],[1,3/2,0]) vale (0,0,3); norm([3,4]) vale 5; angle_cos fecha em Q quando as
     * normas fecham; project_onto Ex 10.23). Vetores são LISTAS literais [a,b,..]; dimensões e
     * tamanhos são validados AQUI (recusa nomeada append-only) antes da face pública — mesma
     * disciplina de dsolve/find_root. Borda registrada: project_onto com pivô não-decidido tem
     * conditions na API da lib; a face REPL recusa nomeado em vez de publicar valor condicional mudo. */
    if (name == "cross") {
      if (args.size() != 2u) return conv_refuse("cross_arity");
      for (std::size_t k = 0; k < 2u; k++) {
        if (!is_list(args[k]) || args[k].args().size() != 3u) {
          return conv_refuse("cross_requires_list3");
        }
      }
      /* UM temporário por vetor: args() devolve vector POR VALOR — dois chamados separados
       * dariam iteradores de origens distintas (o primeiro pin RED mediu exatamente esse trap). */
      const std::vector<Expression> u_items = args[0].args();
      const std::vector<Expression> v_items = args[1].args();
      const Vector u(u_items.begin(), u_items.end());
      const Vector v(v_items.begin(), v_items.end());
      const symmath::Vector result = symmath::cross(u, v);
      *out = list(std::vector<Expression>(result.begin(), result.end()));
      return true;
    }
    if (name == "norm_sq" || name == "norm") {
      if (args.size() != 1u) return conv_refuse("norm_arity");
      if (!is_list(args[0]) || args[0].args().empty()) return conv_refuse("vector_required");
      const std::vector<Expression> items = args[0].args();
      const Vector vec(items.begin(), items.end());
      *out = (name == "norm_sq") ? symmath::norm_sq(vec) : symmath::norm(vec);
      return true;
    }
    if (name == "angle_cos") {
      if (args.size() != 2u) return conv_refuse("angle_cos_arity");
      for (std::size_t k = 0; k < 2u; k++) {
        if (!is_list(args[k]) || args[k].args().empty()) return conv_refuse("vector_required");
      }
      if (args[0].args().size() != args[1].args().size()) {
        return conv_refuse("angle_cos_dim_mismatch");
      }
      const std::vector<Expression> u_items = args[0].args();
      const std::vector<Expression> v_items = args[1].args();
      const Vector u(u_items.begin(), u_items.end());
      const Vector v(v_items.begin(), v_items.end());
      const AngleCosResult r = symmath::angle_cos(u, v);
      if (r.failure != FailureKind::None) {
        return conv_refuse(r.reason != nullptr ? r.reason : failure_kind_name(r.failure));
      }
      *out = r.cos_theta;
      return true;
    }
    if (name == "project_onto") {
      if (args.size() != 2u) return conv_refuse("project_onto_arity");
      for (std::size_t k = 0; k < 2u; k++) {
        if (!is_list(args[k]) || args[k].args().empty()) return conv_refuse("vector_required");
      }
      if (args[0].args().size() != args[1].args().size()) {
        return conv_refuse("project_onto_dim_mismatch");
      }
      const std::vector<Expression> v_items = args[0].args();
      const std::vector<Expression> axis_items = args[1].args();
      const Vector v(v_items.begin(), v_items.end());
      const Vector axis(axis_items.begin(), axis_items.end());
      const ProjectionResult r = symmath::project_onto(v, axis);
      if (r.failure != FailureKind::None) {
        return conv_refuse(r.reason != nullptr ? r.reason : failure_kind_name(r.failure));
      }
      if (!r.conditions.is_null()) {
        /* pivô não-decidido: a condição vive na API da lib; publicar valor aqui seria palpite mudo */
        return conv_refuse("project_onto_pivot_unverified");
      }
      *out = list(std::vector<Expression>(r.value.begin(), r.value.end()));
      return true;
    }
    /* [UI-FACEMAT/gap7 audit §5 linhas a1–a3] NÚCLEO MATRICIAL como FORMA-EXPRESSÃO sobre listas-
     * aninhadas: det([[1,2],[3,4]])==-2; inverse fecha A·A⁻¹=I exato; dot([1,2],[3,4])==10;
     * matmul costura dimensões; transpose inverte linhas×colunas. Vetores seguem a convenção de
     * cross (lista literal plana); matrizes seguem o gate declarado conv_matrix_arg acima (recusas
     * nomeadas append-only: matrix_required/matrix_row_not_a_list/matrix_rows_not_uniform/
     * matmul_dim_mismatch/dot_*). ausências da lib propagam pelo canal qualifier (literal canônico:
     * Bareiss fora de Q-aritmética além do teto de cofatores etc.) — ausência ≠ palpite. */
    if (name == "det") {
      if (args.size() != 1u) return conv_refuse("det_arity");
      const char* why = nullptr;
      Matrix m;
      if (!conv_matrix_arg(args[0], &m, &why)) return conv_refuse(why);
      /* require_square da lib TRAPA em forma não-quadrada — a fronteira publica causa tipada antes
       * (medido: det([[1,2],[3]]) sem guard caía em <expression_op_trap> genérico). */
      if (m.rows() != m.cols())
        return conv_refuse("det_requires_square");
      const DetResult r = symmath::determinant(m);
      if (r.failure != FailureKind::None)
        return conv_refuse(failure_kind_name(r.failure));
      *out = r.value;
      return true;
    }
    if (name == "inverse") {
      if (args.size() != 1u) return conv_refuse("inverse_arity");
      const char* why = nullptr;
      Matrix m;
      if (!conv_matrix_arg(args[0], &m, &why)) return conv_refuse(why);
      if (m.rows() != m.cols())
        return conv_refuse("inverse_requires_square"); /* idem: guard de forma ANTES do trap da lib */
      const InverseResult r = symmath::inverse(m);
      if (r.failure != FailureKind::None)
        return conv_refuse(failure_kind_name(r.failure));
      if (r.status == MatrixStatus::Singular)
        return conv_refuse("matrix_singular_proved"); /* prova de singularidade é PROVA: jamais publica a entrada */
      if (r.status != MatrixStatus::Invertible)
        return conv_refuse("inverse_conditions_unverified"); /* pivô simbólico não-decidido: precedente
                                                              * project_onto_pivot_unverified — valor condicional mudo não sai */
      if (!r.conditions.is_null())
        return conv_refuse("inverse_conditions_unverified");
      *out = matrix_as_nested_list(r.value);
      return true;
    }
    if (name == "matmul") {
      if (args.size() != 2u) return conv_refuse("matmul_arity");
      const char* why_l = nullptr;
      const char* why_r = nullptr;
      Matrix left;
      Matrix right;
      if (!conv_matrix_arg(args[0], &left, &why_l)) return conv_refuse(why_l);
      if (!conv_matrix_arg(args[1], &right, &why_r)) return conv_refuse(why_r);
      if (left.cols() != right.rows())
        return conv_refuse("matmul_dim_mismatch"); /* dimensão incompatível é VALIDADA aqui: matmul da lib
                                                    * exige cols==rows e a borda publica causa tipada antes */
      *out = matrix_as_nested_list(symmath::matmul(left, right));
      return true;
    }
    if (name == "dot") {
      if (args.size() != 2u) return conv_refuse("dot_arity");
      /* [UI-R1/dot-MxV parity WL] Dot[{{r1,..},{..}},{v}] = linha·vetor (GT Wolfram medido:
       * Dot[{{1,2},{2,2}},{1,4}] = {9,10}); espelho vetor×matriz também fechado. Uma entrada
       * ANINHADA (matriz declarada, convenção UI-FACEMAT) + uma plana (vetor) ⇒ produto misto.
       * Ambas-aninhadas segue para matmul (recusa nomeada abaixo mantém o literal histórico); as
       * dimensões são validadas AQUI (política cross/norm) antes da leitura das linhas. */
      const auto nested_side = [&args](std::size_t side) {
        return !args[side].args().empty() && is_list(args[side].args()[0]);
      };
      const bool left_is_matrix = is_list(args[0]) && nested_side(0);
      const bool right_is_matrix = is_list(args[1]) && nested_side(1);
      if (left_is_matrix != right_is_matrix) { /* exatamente um lado matriz: produto MxV/VxM */
        const std::size_t matrix_side = left_is_matrix ? 0u : 1u;
        Matrix m;
        const char* why = nullptr;
        if (!conv_matrix_arg(args[matrix_side], &m, &why)) return conv_refuse(why);
        /* vetor simples do outro lado: elementos ESCALARES (mesma letra de dot_element_not_scalar) */
        const std::vector<Expression> v_items = args[1u - matrix_side].args();
        for (const Expression& el : v_items) {
          if (is_list(el)) return conv_refuse("dot_element_not_scalar");
        }
        const Vector v(v_items.begin(), v_items.end());
        const std::vector<Vector>& rows = m.rows_data(); /* UM acesso por chamada: rows_data devolve
                                                         * const-ref estável (sem temporário a iterar) */
        if (matrix_side == 0u) {
          if (static_cast<std::size_t>(m.cols()) != v.size()) return conv_refuse("dot_dim_mismatch");
          std::vector<Expression> comps;
          for (const Vector& row_vec : rows) {
            comps.push_back(fold_if_pure_numeric(symmath::dot(row_vec, v))); /* linha·v */
          }
          *out = list(comps);
          return true;
        }
        if (static_cast<std::size_t>(m.rows()) != v.size()) return conv_refuse("dot_dim_mismatch");
        std::vector<Expression> comps;
        for (std::size_t col = 0; col < static_cast<std::size_t>(m.cols()); ++col) {
          Vector column;
          column.reserve(rows.size());
          for (const Vector& row_vec : rows) column.push_back(row_vec[col]);
          comps.push_back(fold_if_pure_numeric(symmath::dot(v, column))); /* v·coluna */
        }
        *out = list(comps);
        return true;
      }
      for (std::size_t k = 0; k < 2u; k++) {
        if (!is_list(args[k]) || args[k].args().empty())
          return conv_refuse("vector_required"); /* mesma letra de cross/norm */
      }
      if (args[0].args().size() != args[1].args().size())
        return conv_refuse("dot_dim_mismatch");
      for (std::size_t k = 0; k < 2u; k++) { /* vetor é PLANO: elemento que é lista denuncia erro de digitação
                                              * (matriz passada onde vetor se espera) com causa nomeada; ambas-
                                              * aninhadas pedem matmul — registrado na gramática como alternativa */
        for (const Expression& el : args[k].args()) {
          if (is_list(el)) return conv_refuse("dot_element_not_scalar");
        }
      }
      const std::vector<Expression> u_items = args[0].args();
      const std::vector<Expression> v_items = args[1].args();
      const Vector u(u_items.begin(), u_items.end());
      const Vector v(v_items.begin(), v_items.end());
      /* [UI-R1/FOLD BUG-DAS-02] composição pública + DOBRAMENTO quando puramente numérica:
       * dot([1,2],[3,4]) fecha 11 (RED medido: '1 * 3 + 2 * 4'); simbólicos intactos. */
      *out = fold_if_pure_numeric(symmath::dot(u, v));
      return true;
    }
    if (name == "transpose") {
      if (args.size() != 1u) return conv_refuse("transpose_arity");
      const char* why = nullptr;
      Matrix m;
      if (!conv_matrix_arg(args[0], &m, &why)) return conv_refuse(why);
      *out = matrix_as_nested_list(m.transpose());
      return true;
    }
    /* [SPRINT-1/F2 PARITY] paridade provada + continuidade em ponto como FORMA-EXPRESSÃO.
     * Vereditos publicam o átomo canônico da lib (parity_name/continuity_class_name): even/odd /
     * unknown e continuous/removable/jump/infinite/undetermined. UNKNOWN/UNDETERMINED são
     * vereditos de AUSÊNCIA de prova (I-3), nunca refutação fingida; falhas estruturadas do motor
     * de limites propagam pelo canal qualifier (ausência NOMEADA). */
    if (name == "parity") {
      if (args.size() != 2u) return conv_refuse("parity_arity");
      const ParityReport rep = symmath::parity(args[0], args[1]);
      if (rep.kind != Parity::Even && rep.kind != Parity::Odd) {
        /* nem Even/Odd PROVADOS: o átomo publicado é 'unknown' (Neither fica reservado na lib);
         * falha estruturada, se houver, vira recusa com motivo nomeado. */
        if (rep.failure != FailureKind::None) {
          return conv_refuse(rep.reason != nullptr ? rep.reason : failure_kind_name(rep.failure));
        }
        *out = symbol(parity_name(rep.kind));
        return true;
      }
      *out = symbol(parity_name(rep.kind));
      return true;
    }
    if (name == "classify_continuity_at") {
      if (args.size() != 3u) return conv_refuse("classify_continuity_at_arity");
      const ContinuityReport rep =
          classify_continuity_at(args[0], args[1], args[2]);
      if (rep.failure != FailureKind::None) {
        return conv_refuse(rep.reason != nullptr ? rep.reason : failure_kind_name(rep.failure));
      }
      *out = symbol(continuity_class_name(rep.kind));
      return true;
    }
    /* [SPRINT-2/F2 ANALYZE-RATIONAL] forma racional nomeada do S17 cap 11 como FORMA-EXPRESSÃO:
     * publica uma LISTA ordenada de componentes rotulados por átomos canônicos da lib
     * (hole/pole/horizontal_asymptote/no_horizontal_asymptote/slant_asymptote/
     * crosses_asymptote/real_roots_note). Recusas seguem o literal canônico da lib
     * (rational_shape_verdict_name — canal tipado append-only); lados de polo publicam os
     * ±∞ medidos pelo motor de limites; a flag de completude vira nota NOMEADA (nunca chute
     * de raiz irracional — I-3). */
    if (name == "analyze_rational") {
      if (args.size() != 2u) return conv_refuse("analyze_rational_arity");
      const RationalShapeReport rep = symmath::analyze_rational(args[0], args[1]);
      if (!rep.resolved()) return conv_refuse(rational_shape_verdict_name(rep.verdict));
      std::vector<Expression> components;
      for (const Hole& hole : rep.holes)
        components.push_back(list({symbol("hole"), list({hole.location, hole.height})}));
      for (const RationalSingularity& pole : rep.poles) {
        std::vector<Expression> entry{symbol("pole"), pole.location,
                                      number(static_cast<long long>(pole.multiplicity))};
        if (!pole.side_above.is_null()) entry.push_back(pole.side_above);
        if (!pole.side_below.is_null()) entry.push_back(pole.side_below);
        components.push_back(list(entry));
      }
      switch (rep.horizontal_case) {
        case HorizontalAsymptoteCase::ZeroLine:
        case HorizontalAsymptoteCase::NonzeroConstant:
          components.push_back(list({symbol("horizontal_asymptote"), rep.horizontal_asymptote}));
          break;
        case HorizontalAsymptoteCase::NoneByDegree:
          components.push_back(list({symbol("no_horizontal_asymptote")}));
          break;
        case HorizontalAsymptoteCase::SlantReplaces:
          components.push_back(list({symbol("slant_asymptote"), rep.slant_asymptote}));
          break;
        case HorizontalAsymptoteCase::Unmeasured:
          break;   // recusa já tratada acima; nada a publicar
      }
      if (!rep.crossings.empty())
        components.push_back(list({symbol("crosses_asymptote"), list(rep.crossings)}));
      if (rep.real_root_completeness == RealRootCompleteness::IrrationalRealRootsExist ||
          rep.real_root_completeness == RealRootCompleteness::ResidualOutOfScanScope)
        components.push_back(list({symbol("real_roots_note"),
                                   symbol(real_root_completeness_name(rep.real_root_completeness))}));
      *out = list(components);
      return true;
    }
    /* [SPRINT-2/F3 RECURRENCE] solve_linear_recurrence como FORMA-EXPRESSÃO:
     * recurrence([c1,..,ck], [a0,..,a_{k-1}]) fecha a homogênea; o terceiro argumento opcional
     * [c,s] adiciona o forçante familiar c·sⁿ. Saída: a forma fechada em símbolo livre n;
     * periódicas sem forma fechada (par complexo, Ex 6.10 ω) saem como list(periodic, p);
     * demais vereditos publicam o literal canônico da lib como recusa nomeada. */
    if (name == "recurrence") {
      if (args.size() < 2u || args.size() > 3u) return conv_refuse("recurrence_arity");
      if (!is_list(args[0]) || args[0].args().empty()) return conv_refuse("recurrence_requires_coeff_list");
      if (!is_list(args[1])) return conv_refuse("recurrence_requires_initial_list");
      RecurrenceSpec spec;
      const std::vector<Expression> coeffs = args[0].args();
      for (const Expression& coeff : coeffs) {
        const auto rat = expand(coeff).try_rational();
        if (!rat) return conv_refuse("recurrence_coefficient_not_exact");
        spec.coefficients.push_back(*rat);
      }
      const std::vector<Expression> initials = args[1].args();
      // Contagem != ordem NÃO é pré-checada aqui: o literal canônico da lib
      // (initial_count_mismatch) precisa fluir pelo canal de recusa único.
      spec.initial_values = initials;
      if (args.size() == 3u) {
        if (!is_list(args[2]) || args[2].args().size() != 2u)
          return conv_refuse("recurrence_forcing_requires_pair");
        const std::vector<Expression> pair = args[2].args();
        const auto c = expand(pair[0]).try_rational();
        const auto s = expand(pair[1]).try_rational();
        if (!c || !s) return conv_refuse("recurrence_forcing_not_exact");
        spec.forcing = ForcingTerm{*c, *s};
      }
      const RecurrenceSolutionResult res = solve_linear_recurrence(spec);
      if (res.verdict == RecurrenceVerdict::Solved && !res.closed_form.is_null()) {
        *out = res.closed_form;
        return true;
      }
      if (res.verdict == RecurrenceVerdict::CharacteristicRootsIncomplete && res.period.has_value()) {
        *out = list({symbol("periodic"), number(*res.period)});
        return true;
      }
      return conv_refuse(recurrence_verdict_name(res.verdict));
    }
    /* =================== [UI-R1/MULTIVAR — onda R1] FACES das portas do SPRINT-1 ===================
     * Sintaxe conforme moldes N1.4/N2.4/N10.4 de docs/design/api_propostas_calculo.md:
     * variáveis como lista literal [x,y]; matrizes como listas-aninhadas (convenção UI-FACEMAT);
     * TUDO permanece expressão (simplify(grad(...)), at(jac(...),sol) funcionam sem rota especial).
     * Recusas: aridade por face (<face>_arity, padrão cross_arity); forma de vars/point nomeada na
     * borda (vars_not_a_list/vars_not_symbols/classify_point_not_a_vector/classify_point_dim_mismatch);
     * SEMÂNTICA (campo-não-lista, vars vazias, mismatch, componente bloqueado) propaga o literal
     * canônico da PRÓPRIA lib verbatim (vector_field_not_a_list/vector_ops_empty_vars/
     * vector_field_length_mismatch/curl_needs_3_vars/motivo-próprio do componente; fallback
     * failure_kind_name — precedente angle_cos). COMPONENTES dobrados via fold_if_pure_numeric
     * (classe BUG-DAS-02 fechada nesta mesma onda: item 3 do pedido do dono varre estas portas). */
    if (name == "grad") {
      if (args.size() != 2u) return conv_refuse("grad_arity");
      std::vector<DiffVar> vars;
      const char* why = nullptr;
      if (!conv_vars_arg(args[1], &vars, &why)) return conv_refuse(why);
      const GradientResult r = symmath::gradient(args[0], vars);
      if (!r.complete()) {
        return conv_refuse(r.reason != nullptr ? r.reason : failure_kind_name(r.failure));
      }
      std::vector<Expression> comps;
      comps.reserve(r.components.size());
      for (const Expression& c : r.components) comps.push_back(fold_if_pure_numeric(c));
      *out = list(comps);
      return true;
    }
    if (name == "jac") {
      if (args.size() != 2u) return conv_refuse("jac_arity");
      std::vector<DiffVar> vars;
      const char* why = nullptr;
      if (!conv_vars_arg(args[1], &vars, &why)) return conv_refuse(why);
      const JacobianResult r = symmath::jacobian(args[0], vars);
      if (!r.complete()) {
        return conv_refuse(r.reason != nullptr ? r.reason : failure_kind_name(r.failure));
      }
      /* matriz-aninhada com componentes dobrados (fold por elemento — BUG-DAS-02) */
      std::vector<Expression> rows_out;
      const std::vector<Vector>& rows = r.jacobian.rows_data();
      rows_out.reserve(rows.size());
      for (const Vector& row : rows) {
        std::vector<Expression> folded_row;
        folded_row.reserve(row.size());
        for (const Expression& el : row) folded_row.push_back(fold_if_pure_numeric(el));
        rows_out.push_back(list(std::move(folded_row)));
      }
      *out = list(std::move(rows_out));
      return true;
    }
    if (name == "hess") {
      if (args.size() != 2u) return conv_refuse("hess_arity");
      std::vector<DiffVar> vars;
      const char* why = nullptr;
      if (!conv_vars_arg(args[1], &vars, &why)) return conv_refuse(why);
      const HessianResult r = symmath::hessian(args[0], vars);
      if (r.failure != FailureKind::None) { /* componente bloqueado: recusa tipada da lib */
        return conv_refuse(r.reason != nullptr ? r.reason : failure_kind_name(r.failure));
      }
      /* Schwarz VISÍVEL (pin Ex 6.7): a certeza viaja COMO DADO na publicação — list(H, átomo).
       * reported_unverified NÃO é recusa (FailureKind::None: parada legítima, precedente
       * fixed_point_structural_cycle); as mistas legítimas são APRESENTADAS, jamais silenciadas. */
      std::vector<Expression> rows_out;
      const std::vector<Vector>& rows = r.hessian.rows_data();
      rows_out.reserve(rows.size());
      for (const Vector& row : rows) {
        std::vector<Expression> folded_row;
        folded_row.reserve(row.size());
        for (const Expression& el : row) folded_row.push_back(fold_if_pure_numeric(el));
        rows_out.push_back(list(std::move(folded_row)));
      }
      *out = list({list(std::move(rows_out)), symbol(hessian_certainty_name(r.certainty))});
      return true;
    }
    if (name == "divergence") {
      if (args.size() != 2u) return conv_refuse("divergence_arity");
      std::vector<DiffVar> vars;
      const char* why = nullptr;
      if (!conv_vars_arg(args[1], &vars, &why)) return conv_refuse(why);
      const VectorFieldOutcome r = symmath::divergence(args[0], vars);
      if (!r.ok()) {
        return conv_refuse(r.reason != nullptr ? r.reason : failure_kind_name(r.failure));
      }
      /* div publica ESCALAR (lista-de-1 na lib, convenção do header): a face REPL desembrulha —
       * GT Wolfram Div[{yz,xz+2y,xy},{x,y,z}]=2 sai como '2' (molde N2.4). */
      *out = fold_if_pure_numeric(r.value.front());
      return true;
    }
    if (name == "curl") {
      if (args.size() != 2u) return conv_refuse("curl_arity");
      std::vector<DiffVar> vars;
      const char* why = nullptr;
      if (!conv_vars_arg(args[1], &vars, &why)) return conv_refuse(why);
      const VectorFieldOutcome r = symmath::curl(args[0], vars);
      if (!r.ok()) {
        return conv_refuse(r.reason != nullptr ? r.reason : failure_kind_name(r.failure));
      }
      std::vector<Expression> comps;
      comps.reserve(r.value.size());
      for (const Expression& c : r.value) comps.push_back(fold_if_pure_numeric(c));
      *out = list(std::move(comps));
      return true;
    }
    if (name == "scalar_curl") {
      if (args.size() != 4u) return conv_refuse("scalar_curl_arity");
      const Expression r = symmath::scalar_curl_2d(args[0], args[1], args[2], args[3]);
      if (r.is_null()) {
        /* AUSÊNCIA honesta (critério 7): qualquer derivada fora das regras contamina o TODO —
         * literal append-only próprio da cara (paridade de comunicação <differentiate_absent>). */
        return conv_refuse("scalar_curl_absent");
      }
      *out = fold_if_pure_numeric(r);
      return true;
    }
    if (name == "classify_critical_point") {
      if (args.size() != 3u) return conv_refuse("classify_critical_point_arity");
      std::vector<DiffVar> vars;
      const char* why = nullptr;
      if (!conv_vars_arg(args[2], &vars, &why)) return conv_refuse(why);
      /* GATES ANTES da chamada: classify REJITA (trap) em vars vazias e dimensão errada — a borda
       * publica causa tipada antes, política idêntica ao require_square de det (medido no SPIKE). */
      if (vars.empty()) return conv_refuse("vector_ops_empty_vars"); /* literal da lib reusado */
      if (!is_list(args[1]) || args[1].args().empty()) {
        return conv_refuse("classify_point_not_a_vector");
      }
      const std::vector<Expression> point_items = args[1].args(); /* UM temporário (trap do cross) */
      for (const Expression& el : point_items) {
        if (is_list(el)) return conv_refuse("classify_point_not_a_vector");
      }
      if (point_items.size() != vars.size()) {
        return conv_refuse("classify_point_dim_mismatch");
      }
      const Vector point(point_items.begin(), point_items.end());
      const CriticalPointReport rep = symmath::classify_critical_point(args[0], point, vars);
      if (rep.failure != FailureKind::None) {
        return conv_refuse(rep.reason != nullptr ? rep.reason : failure_kind_name(rep.failure));
      }
      /* Veredito = átomo canônico da lib (critical_point_class_name: strict_min/strict_max/saddle/
       * degenerate/not_a_critical_point/unverified). f(p) avaliável acompanha como valor quando há:
       * list(átomo, valor); sem valor reduzível só o átomo (determinismo de forma documentado). */
      if (!rep.value_at_point.is_null()) {
        *out = list({symbol(critical_point_class_name(rep.klass)), fold_if_pure_numeric(rep.value_at_point)});
      } else {
        *out = symbol(critical_point_class_name(rep.klass));
      }
      return true;
    }
  } catch (...) {
    return conv_refuse("expression_op_trap"); /* trap = ausencia honesta, nunca palpite */
  }
  return conv_refuse("expression_op_unknown"); /* inalcancável enquanto a tabela e a despacha casam */
}

bool convert_number(const sm_parse_ctx& pc, const sm_node& nd, Expression* out) {
  bool ok = false;
  g_conv_detail_ptr = nullptr;   /* detalhe sempre fresco: recusa anterior nunca vaza */
  Expression e = number_from_text(span_to_string(pc, nd), &ok);
  if (!ok) {
    if (g_num_fail == NF_RANGE) {
      /* [SHC-174/DEC-49-Q3] sem big decimal nesta camada: recusa NOMEADA + coluna posicional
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
  if (name == "i") {
    *out = imaginary_unit();
    return true;
  }
  *out = symbol(name);
  return true;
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
      if (func.type() == NodeType::Symbol) {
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
        Expression r = differentiate(func, variable, order);
        if (r.is_null()) return conv_refuse("differentiate_absent");
        *out = r;
        return true;
      }
    }
    *out = derivative_term(func, {order});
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
  /* [HYP-ALIAS] coth/sech/csch: aliases DEFINICIONAIS dos hiperbólicos faltantes (spec calc-cot-sech,
   * commit lib 6b3b786; mesmo padrão do [LN-ALIAS] acima mas com construção estrutural — são OUTROS
   * objetos que cosh/sinh, só definidos por eles). ZERO nó/enum novo na AST (arquitetura-int §3):
   *   coth(a) ≡ cosh(a)·sinh(a)^(-1)   sech(a) ≡ cosh(a)^(-1)   csch(a) ≡ sinh(a)^(-1)
   * Aridade monocular ESTRITA (n_kids==1): qualquer outra aridade cai fora deste bloco e segue para
   * a recusa de aridade já publicada hoje por sin/tanh — nenhum literal novo inventado. A forma
   * canônica publicada é a estrutural acima (a própria lib fecha intg(coth(x),x)=log(sinh(x))+C
   * com nonzero(sinh(x)) — medido no oráculo da casa e no Wolfram Log[Sinh[x]]). */
  if (kind == FnKind::None && nd.n_kids == 1u) {
    Expression a;
    if (!convert(pc, pc.kids[nd.kids_off], &a)) return false;
    if (fn_name == "coth") {
      *out = make_mul({make_fn(FnKind::Cosh, {a}),
                       make_pow(make_fn(FnKind::Sinh, {a}), number(-1))});
      return true;
    }
    if (fn_name == "sech") {
      *out = make_pow(make_fn(FnKind::Cosh, {a}), number(-1));
      return true;
    }
    if (fn_name == "csch") {
      *out = make_pow(make_fn(FnKind::Sinh, {a}), number(-1));
      return true;
    }
    /* [SQRT-ALIAS] gap b9 do repl_gap_audit (§3/§7): 'sqrt(2)' era recusado enquanto limits.md
     * mandava digitar x^(1/2). Mesmo padrão definicional dos acima: sqrt(a) ≡ a^(1/2) pelo MESMO
     * nó Pow da AST — zero enum/fábrica novo. Aridade monocular estrita: outra aridade cai fora
     * deste bloco e segue a recusa já publicada hoje para nomes fora do catálogo com args extras
     * (medido: 'entrada invalida' genérico da borda — classe §6.3 do audit, rota compartilhada;
     * nenhum literal novo inventado aqui — decisão de coordenação: os literais das recusas cruas
     * são fila própria, NÃO desta fatia). */
    if (fn_name == "sqrt") {
      *out = a ^ (number(1) / number(2));
      return true;
    }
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
  *out = make_fn(kind, args);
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
      /* [UI-R1/inert-op BUG-DAS-02] '-lista' publicava nó NEG/mul(-1,·) INERTE sobre lista —
       * publicação que parece resultado mas não computa nada (classe reportada pelo dono: o binário
       * '*', idem em '+' e subtração, que o parser dobra em NEG do filho direito). Recusa NOMEADA
       * append-only: não existe face de sinal/element-wise sobre vetores; decompõe-se por componente. */
      if (is_list(a)) {
        return conv_refuse("neg_list_operand_unsupported");
      }
      *out = -a; /* Mul(-1, ·): o formatador imprime como subtração ('x - 2'); racional
                  * negado direto imprimiria 'x + -2'. Normalização de expoente vive no POW. */
      return true;
    case SYM_N_ADD:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      /* [UI-R1/inert-op BUG-DAS-02] '[1,2] + [3,4]' publicava nó ADD INERTE sobre duas listas —
       * parece resultado mas não computa (report do dono; a subtração cai aqui pelo NEG já gated
       * acima). Não existe face element-wise de soma na casa: recusa NOMEADA append-only com a
       * alternativa documentada na gramática (decompor por componente). */
      if (is_list(a) && is_list(b)) {
        return conv_refuse("add_list_operands_no_elementwise");
      }
      *out = a + b;
      return true;
    case SYM_N_MUL:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      /* [UI-R1/inert-op BUG-DAS-02] comando EXATO do dono '[[1,2],[2,2]] * [1,4]' publicava MUL
       * INERTE com operandos lista. Recusa NOMEADA append-only ACIONÁVEL: flat×flat ⇒ dot(a,b);
       * envolvida matriz ⇒ matmul(A,B) (ou matmul(A,[[v]]) para MxV via coluna). Vetor×escalar
       * permanece na forma histórica INTACTA (restimo medido e registrado no progresso da missão). */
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
      /* [UI-R1/inert-op BUG-DAS-02] mesma classe medida: '[1,2]/[3,4]' publicava produto inerte
       * com lista no expoente; divisão element-wise não existe na casa — recusa nomeada. */
      if (is_list(a) && is_list(b)) {
        return conv_refuse("div_list_operands_no_elementwise");
      }
      *out = a / b;
      return true;
    case SYM_N_POW:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      /* [UI-R1/inert-op BUG-DAS-02] '[1,2]^2' publicava POW inerte com base lista (mesma classe
       * medida no dono); potência de vetor não existe na casa — recusa nomeada append-only. */
      if (is_list(a)) {
        return conv_refuse("pow_list_base_unsupported");
      }
      /* [POW-EXP-NEG] expoente '-2' chegava como Mul(-1, 2) (operator- da lib): imprimia
       * '2^(-1 * 2)' e '2^-2' nunca dobrava. Mul(-1, racional) no expoente vira racional
       * negativo — só aqui, onde a forma de sinal não é subtração. */
      if (b.type() == NodeType::Mul && b.args().size() == 2u) {
        const auto neg_rational = [](const Expression& f) {
          return f.type() == NodeType::Rational && f.try_rational().has_value() && *f.try_rational() == Rational{-1};
        };
        const Expression* other = nullptr;
        if (neg_rational(b.args()[0]) && b.args()[1].type() == NodeType::Rational) other = &b.args()[1];
        if (neg_rational(b.args()[1]) && b.args()[0].type() == NodeType::Rational) other = &b.args()[0];
        if (other != nullptr && other->try_rational().has_value())
          b = rational(-other->try_rational()->numerator(), other->try_rational()->denominator());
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
      *out = cond_less(a, b);
      return true;
    case SYM_N_GT:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      *out = cond_greater(a, b);
      return true;
    case SYM_N_LE:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      *out = cond_leq(a, b);
      return true;
    case SYM_N_GE:
      if (!convert(pc, pc.kids[nd.kids_off], &a) ||
          !convert(pc, pc.kids[nd.kids_off + 1], &b)) {
        return false;
      }
      *out = cond_geq(a, b);
      return true;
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

sm_status map_failure(FailureKind f) {
  switch (f) {
    case FailureKind::NotSupported: return SYM_OP_NOT_SUPPORTED;
    case FailureKind::InvalidArgument: return SYM_OP_INVALID_ARG;
    case FailureKind::ResourceLimit: return SYM_OP_RESOURCE_LIMIT;
    default: return SYM_OP_OK;
  }
}


/* ---------- operacoes ---------- */

namespace {

// Coleta recursiva de símbolos livres (identidade estrutural; sem repetição). Local do adapter:
// a lib não publica face de free-variables e NÃO vamos inventar uma só para esta borda.
void collect_free_symbols(const Expression& expression, std::vector<Expression>& acc) {
  if (expression.is_null()) return;
  if (expression.type() == NodeType::Symbol) {
    for (const Expression& seen : acc)
      if (seen == expression) return;
    acc.push_back(expression);
    return;
  }
  for (const Expression& child : expression.args()) collect_free_symbols(child, acc);
}


}  // namespace

bool parse_assume_spec(const char* spec, Assumptions* out);   // protótipo: spec viaja antes da definição

sm_status op_eval(const char* const* argv, int argc, sm_result* out) {
  Expression e;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  /* [DESIG-REPL] Slot opcional de hipóteses de sessão (mesmo transporte do intg — sem '@/':
   * o slot é posicional, como documentado no contrato de argc de op_integrate):
   * 'k*a+1 > 0' com 'assume a > 0' declarado passa a REDUZIR sob positive(a) — o sinal viaja
   * como hipótese nomeada, nunca como palpite. argc==1 permanece a forma histórica intact;
   * argc==2 só chega desta injeção (a tabela CMD("eval",…,1,1) fecha a forma pública). */
  Assumptions eval_hypotheses;
  const char* expression_text = argv[0];
  if (argc == 2) {
    const char* spec_text = argv[1][0] == '@' ? argv[1] + 1 : argv[1];
    if (!parse_assume_spec(spec_text, &eval_hypotheses)) {
      return SYM_OP_INVALID_ARG;
    }
  } else if (argc != 1) {
    return SYM_OP_INVALID_ARG;
  }
  /* [D-AVULSO] linha avulsa/eval(...) é a rota de EXPRESSÃO Avaliada: D(f,x[,n]) calcula aqui
   * (ver flag); restore do modo anterior mantém o contrato de processo único se algum dia houver
   * reentrada — hoje inexistente por construction (op_eval não recursiva). */
  const bool prev_deriv_mode = g_derivative_computed_mode;
  g_derivative_computed_mode = true;
  const bool converted = text_to_expr(expression_text, &e, &cat);
  g_derivative_computed_mode = prev_deriv_mode;
  if (!converted) {
    /* [REPL-UNIVERSAL] recusa DE-AVALIACAO dentro da expressao ganha causa tipada no qualifier
     * (DIR-8): 'entrada invalida' mudo diria que a SINTAXE falhou quando a gramatica aceitou tudo e
     * quem faltou foi a prova (forma fechada/ausencia). Sintaxe/argv continuam sem qualifier. */
    if (argc == 1 && g_conv_outcome == CONV_OP_REFUSED && g_conv_qualifier != nullptr) {

      copy_capped(g_conv_qualifier, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      if (g_conv_detail_ptr != nullptr) {
        copy_capped(g_conv_detail_ptr, out->conditions, sizeof(out->conditions), NULL_BOOL());
      }
    }
    return SYM_OP_INVALID_ARG;
  }
  /* [DESIG-REPL/feedback do dono] Auto-redução de desigualdade atômica com UMA única variável
   * livre: '2*k+1 > 0' REDUZ para 'k > -1/2' via normalize_linear da lib (dono único
   * internal::linear_form). DISCIPLINA DE APRESENTAÇÃO (lei da casa nas duas direções):
   *   * condições PROVÁVEIS internamente são DESCARGADAS — a base do sinal sai como parte da
   *     JUSTIFICATIVA no qualifier ('regra:normalize_linear(divisor_positivo)'), nunca como AST
   *     crua nem como obrigação pendente ao usuário (o traço de prova registra a descarga);
   *   * o canal 'condicoes' só publicaria obrigações genuinamente não-demonstradas — e toda rota
   *     de aceitação desta regra as establish POR CONSTRUÇÃO (recusa nomeada caso contrário),
   *     portanto aqui ele fica VAZIO por design;
   *   * recusa da regra ⇒ forma ORIGINAL honesta preservada (nunca inversão/palpite silencioso). */
  {
    InequalityConstraint constraint;
    if (constraint_from_expression(e, &constraint)) {
      std::vector<Expression> symbols;
      collect_free_symbols(constraint.lhs, symbols);
      collect_free_symbols(constraint.rhs, symbols);
      if (!symbols.empty()) {
        /* [DESIG-REPL] Escolha DA DESCONHECIDA entre os símbolos livres: parâmetros legítimos
         * moram nos coeficientes ('k*a+1': isola k sob hipótese sobre a; wrt a o sinal de k é
         * desconhecido ⇒ recusa), então testamos CADA candidato via normalize_linear e só
         * publicamos quando EXATAMENTE UM reduz (ambiguidade real, ex. 'x > y', onde dois
         * candidatos reduzem => recusa nomeada 'variable_ambiguous'; nenhum => forma original
         * honesta preservada — ausência ≠ palpite). Ordem determinística: structural_order. */
        std::stable_sort(symbols.begin(), symbols.end(),
                         [](const Expression& l, const Expression& r) {
                           return structural_order(l, r) < 0;
                         });
        bool any_success = false;
        bool ambiguous = false;   // dois candidatos reduzem: NÃO adivinhamos qual publicar
        RuleOutcome chosen;
        for (const Expression& candidate : symbols) {
          const RuleOutcome outcome = normalize_linear(constraint, candidate, eval_hypotheses);
          if (outcome.ok() && !outcome.result.constraints.empty()) {
            if (any_success) {
              ambiguous = true;
              break;
            }
            any_success = true;
            chosen = outcome;
          }
        }
        if (any_success && !ambiguous) {
          e = constraint_to_expression(chosen.result.constraints[0]);
          if (chosen.rule != nullptr && chosen.sign_basis != nullptr) {
            /* [DESIG-PROVA/arbitragem final do dono] A trilha da prova sai NO CANAL CONDITIONS,
             * em português legível (nomes de regra em literal canônico; base do sinal escrita):
             *   'regra:normalize_linear; divide pelo lider preserva o sentido ...; condicao discharged'
             * A SESSÃO supime este canal no modo padrão de resultados EVAL (saída limpa — só
             * obrigações genuínas aparecem no default); o verbo 'verbose on' expõe a trilha.
             * Semântica idêntica nos dois modos (só verbosidade de fronteira muda). */
            std::string justification = std::string("regra:") + chosen.rule;
            justification += "; ";
            const std::string basis = chosen.sign_basis;
            if (basis == "divisor_positivo") {
              justification += "divide pelo lider positivo preserva o sentido";
            } else if (basis == "divisor_negativo_inverteu") {
              justification += "divide pelo lider negativo e INVERTE o sentido";
            } else if (basis == "sinal_via_hipotese") {
              justification += "sinal do lider estabelecido pela hipotese declarada";
            } else {
              justification += "sinal do lider demonstrado internamente";
            }
            justification += "; condicao discharged por prova interna (traço consultavel via trace)";
            copy_capped(justification, out->conditions, sizeof(out->conditions), NULL_BOOL());
          }
        }
      }
    }
  }
  e = fold_numeric_subtrees(e); /* [REPL-EVAL/FOLD] '1+1' -> 2 (só subárvores numéricas fechadas) */
  out->n_entries = 1;
  /* [FASE-ALGEBRAICA] rótulo fiel: valor APROXIMADO (direto ou dentro de contêiner) que atravessa
   * a rota EXPRESSÃO nunca pode ser exibido como [exato] — regra da trindade. */
  out->exact = !carries_approximate(e);
  out->approximate = carries_approximate(e);
  if (!expr_to_text(e, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

sm_status op_diff(const char* const* argv, int argc, sm_result* out) {
  Expression f, x;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  long order = 1;
  Expression result;
  if (argc < 2 || argc > 3) {
    return SYM_OP_INVALID_ARG;
  }
  if (!text_to_expr(argv[0], &f, &cat) || !text_to_expr(argv[1], &x, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  if (argc == 3) {
    char* endp = NULL;
    order = strtol(argv[2], &endp, 10);
    if (endp == argv[2] || *endp != '\0' || order < 1) {
      /* [UIW/G1] PARIDADE CMD≡expressão do literal já público da forma-expressão
       * (diff_order_not_positive_int): 'diff(x,x,x)' caía CRU aqui (recusa SEM qualifier —
       * audit §6 mediu esta classe; pin characterize 330_pin_sprint0_diff_xxx), enquanto
       * eval(diff(x,x,x)) já publicava o nome. A causa tipada vive na BORDA (a lib não expõe
       * canal próprio para argumento-de-ordem não-inteiro — pedido registrado no anti-bloqueio
       * evidence/uiW_progress.md); o literal é o MESMO das duas portas, append-only ≤ MAX_QUAL(64). */
      copy_capped("diff_order_not_positive_int", out->qualifier, sizeof(out->qualifier),
                  NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
  }
  try {
    /* [D-ZERO-BLINDAGEM] mesmo critério/literal do gate da forma-expressão (paridade):
     * derivar símbolo livre puro vira recusa acionável, nunca zero silencioso; símbolo
     * DECLARADO na sessão expõe o nó FORMAL derivative(f,{ordem}) (refinamento do dono —
     * estrutura verdadeira a publicar, não ausência). */
    if (f.type() == NodeType::Symbol) {
      if (declared_function_name(f)) {
        /* [DECL-FIRST/F2] símbolo declarado COM variável segue pela via lib (decisão vem da
         * hypothesis FunctionOf — paridade dos gates); sem variável: nó local legítimo. */
        const char* rsn1 = nullptr;
        bool cov1 = false;
        Expression ext1;
        if (declared_hypothesized_diff(f, x, order, &ext1, &rsn1, &cov1) && cov1) {
          if (!expr_to_text(ext1, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
          out->exact = true; /* resultado da lib sob FunctionOf */
          out->n_entries = 1;
          return SYM_OP_OK;
        }
        if (cov1) {
          copy_capped(rsn1 != nullptr ? rsn1 : "differentiate_absent",
                      out->qualifier, sizeof(out->qualifier), NULL_BOOL());
          return SYM_OP_NOT_SUPPORTED;
        }
        Expression formal = derivative_term(f, {order});
        if (!expr_to_text(formal, out, &too_big)) {
          return SYM_OP_RESOURCE_LIMIT; /* overflow já nomeado em expr_to_text (canal TEXTCAP) */
        }
        out->exact = true; /* a ESTRUTURA é exata por construção (nó formal publicado como tal) */
        out->n_entries = 1;
        return SYM_OP_OK;
      }
      copy_capped("function_status_undeclared", out->qualifier, sizeof(out->qualifier),
                  NULL_BOOL());
      return SYM_OP_NOT_SUPPORTED;
    }
    /* [DECL-FIRST/F2] paridade dos três gates: via lib com hypotheses explícitas;construction
       * local só p/ declarações antigas sem variável (compat retroativa). */
    {
      const char* rsn = nullptr;
      bool covered = false;
      Expression ext;
      if (declared_hypothesized_diff(f, x, order, &ext, &rsn, &covered)) {
        if (!expr_to_text(ext, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
        out->exact = true; /* resultado da lib sob FunctionOf: resíduo-provado pela face */
        out->n_entries = 1;
        return SYM_OP_OK;
      }
      if (!covered && formal_differentiation_extend(f, order, x, &ext)) {
        if (!expr_to_text(ext, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
        out->exact = true; /* ESTRUTURA exata por construção */
        out->n_entries = 1;
        return SYM_OP_OK;
      }
      if (rsn != nullptr) {
        copy_capped(rsn, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
    }
    result = differentiate(f, x, order);
  } catch (...) {
    return SYM_OP_INVALID_ARG; /* trap/exception = entrada invalida, nunca palpite */
  }
  out->n_entries = 1;
  out->exact = true;
  if (result.is_null()) {
    return SYM_OP_ABSENT;
  }
  if (!expr_to_text(result, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

sm_status integrate_one(const IntegrationResult& r, sm_result* out, bool* too_big) {
  sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    /* [DEFNAMED] A recusa passa a carregar o PORQUÊ: antes este ramo devolvia sem qualifier e a
     * tela mostrava apenas 'operacao nao suportada', igual para limites simbolicos, falta de
     * primitiva verificada ou dominio real nao certificavel. O literal vem do canal tipado da
     * biblioteca (definite_refusal_name); quando a causa ainda nao é classificada (None) nada é
     * publicado — ausencia de nome nao vira texto inventado. */
    if (r.refusal != DefiniteRefusal::None) {
      copy_capped(std::string(definite_refusal_name(r.refusal)), out->qualifier,
                  sizeof(out->qualifier), NULL_BOOL());
    }
    return fs;
  }
  out->n_entries = 1;
  copy_capped(std::string(integration_status_name(r.status)), out->qualifier,
              sizeof(out->qualifier), NULL_BOOL());
  /* [FORMAL] Substituição formal F(b)-F(a) publicada como EXPRESSAO: o rotulo mais específico ganha
   * o canal de qualifier e a pendencia vai nomeada para as condicoes. Motivo: 'conditional-unchecked'
   * sozinho nao diz O que ficou por provar; quem le precisa ver 'formal_substitution' + o dominio real
   * nao provado, em vez de um rotulo generico sobre uma expressao com parametro livre. */
  if (r.refusal == DefiniteRefusal::FormalSubstitutionUnverified) {
    copy_capped(std::string(definite_refusal_name(r.refusal)), out->qualifier,
                sizeof(out->qualifier), NULL_BOOL());
  }
  if (!r.resolved()) {
    return SYM_OP_ABSENT;
  }
  out->exact = (r.status == IntegrationStatus::Closed);
  if (!r.conditions.empty() || r.refusal == DefiniteRefusal::FormalSubstitutionUnverified) {
    std::string conds = format(r.conditions);
    if (r.refusal == DefiniteRefusal::FormalSubstitutionUnverified) {
      if (!conds.empty()) {
        conds += "\n";
      }
      conds += "dominio_real_nao_provedo (substituicao formal; o integrando pode nao ser real na faixa)";
    }
    copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  }
  if (!expr_to_text(r.value, out, too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

/* [ASSUME] Traduz o slot textual de hipoteses ("a>0;b!=0") em Assumptions da biblioteca.
 * Regras desta fatia (registradas para nao virarem magica):
 *   'nome >  rhs'  -> greater(nome, rhs)     ('rhs' == 0 vira positive(), forma mais forte do vocabulario)
 *   'nome <  rhs'  -> less(nome, rhs)
 *   'nome != rhs'  -> nonzero(nome)          (rhs precisa ser 0; outra forma ainda nao é vocabulário)
 * Qualquer outra coisa devolve false e a porta recusa pelo canal NOMEADO de entrada invalida:
 * hipotese mal escrita nunca e ignorada em silencio. */
bool parse_assume_spec(const char* spec, Assumptions* out) {
  std::vector<Assumption> items;
  const char* p = spec;
  while (*p != '\0') {
    const char* semi = p;
    while (*semi != '\0' && *semi != ';') {
      semi++;
    }
    std::string one(p, semi);
    /* localiza o operador dentro do fragmento */
    size_t op_pos = std::string::npos;
    size_t op_len = 0;
    {
      size_t neq = one.find("!=");
      size_t gt = one.find('>');
      size_t lt = one.find('<');
      if (neq != std::string::npos) {
        op_pos = neq;
        op_len = 2;
      } else if (gt != std::string::npos) {
        op_pos = gt;
        op_len = 1;
      } else if (lt != std::string::npos) {
        op_pos = lt;
        op_len = 1;
      }
    }
    if (op_pos == std::string::npos) {
      return false;
    }
    std::string lhs = one.substr(0, op_pos);
    std::string rhs = one.substr(op_pos + op_len);
    auto trim = [](std::string& t) {
      size_t b = t.find_first_not_of(" 	");
      size_t e = t.find_last_not_of(" 	");
      t = (b == std::string::npos) ? std::string() : t.substr(b, e - b + 1);
    };
    trim(lhs);
    trim(rhs);
    Expression l, r;
    sm_err_cat cat = SYM_ERR_NONE;
    if (lhs.empty() || rhs.empty() || !text_to_expr(lhs.c_str(), &l, &cat) ||
        !text_to_expr(rhs.c_str(), &r, &cat)) {
      return false;
    }
    if (op_len == 2) {
      Rational zero(0);
      const auto rz = r.try_rational();
      if (!rz.has_value() || rz->is_zero()) {
        items.push_back(nonzero(l));
      } else {
        return false; /* '!= expressao' fora do vocabulario desta fatia: recusa nomeada */
      }
    } else if (one[op_pos] == '>') {
      const auto rz = r.try_rational();
      if (rz.has_value() && rz->is_zero()) {
        items.push_back(positive(l));
      } else {
        items.push_back(greater(l, r));
      }
    } else {
      items.push_back(less(l, r));
    }
    p = (*semi == '\0') ? semi : semi + 1;
  }
  if (items.empty()) {
    return false;
  }
  /* Assumptions é imutavel por contrato (nada de add()): a atribuicao por MOVES o vector coletado
   * para o parametro de saida — uma única via, sem destruir/reconstruir na mão. */
  *out = Assumptions(std::move(items));
  return true;
}

sm_status op_integrate(const char* const* argv, int argc, sm_result* out) {
  Expression f, x;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  /* [ASSUME] Contrato de argc desta porta, DOCUMENTADO e fechado:
   *   2 -> integrate(f,x)                                   sem hipoteses
   *   3 -> integrate(f,x,@spec)                             COM hipoteses (slot extra)
   *   4 -> integrate_definite(f,x,lo,hi)                    sem hipoteses
   *   5 -> integrate_definite(f,x,lo,hi,@spec)              COM hipoteses
   * Qualquer outro argc (ou spec mal formado) cai no canal nomeado de entrada invalida — nunca
   * leitura alem do contrato nem silencio sobre argumento ignorado (heranca direta do SHC-221).
   * [UIW/G2/E6] FORMA-RANGES-LISTA (superfície E6; docs ui/docs/grammar.md): quando Algum
   * argumento após f começa com '[', a porta troca para o modo ranges (R1 listas [v,lo,hi] ou
   * R2 pares var+[lo,hi]) ANTES do contrato legacy — as formas antiguas (sem '[') seguem
   * BYTE-A-BYTE. Slot '@spec' NÃO existe no modo ranges (forma inválida nomeada). */
  bool any_list_arg = false;
  for (int i = 1; i < argc; i++) {
    if (argv[i][0] == '[') { any_list_arg = true; break; }
  }
  if (any_list_arg) {
    std::vector<Expression> parsed;
    for (int i = 1; i < argc; i++) {
      Expression a;
      if (!text_to_expr(argv[i], &a, &cat)) {
        copy_capped("intg_range_shape_invalid", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_INVALID_ARG;
      }
      parsed.push_back(a);
    }
    std::vector<IteratedRange> ranges;
    const char* shape_refusal = nullptr;
    if (!conv_ranges_from_call_args(parsed, &ranges, &shape_refusal)) {
      copy_capped(shape_refusal != nullptr ? shape_refusal : "intg_range_shape_invalid",
                  out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    Expression body;
    if (!text_to_expr(argv[0], &body, &cat)) {
      return SYM_OP_INVALID_ARG;
    }
    IntegrateOptions opts;
    opts.domain = AntiderivativeDomain::Real;   /* mesma política das faces irmãs ([QUAD-PARAM/2a]) */
    try {
      /* UMA faixa ⇒ integrate_definite: mesma paridade da forma-expressão com a forma legacy
       * plana (gate de bordas simbólicas idêntico; ver nota na rota expressão). */
      IntegrationResult r =
          ranges.size() == 1u ? integrate_definite(body, ranges[0], Assumptions(), opts)
                              : integrate_iterated(body, ranges, Assumptions(), opts);
      /* lista de dependência INVERTIDA: recusa nomeada com o literal VERBATIM da lib em vez do
       * valor condicional mudo (E6 §5.2 pediu exatamente este diagnóstico; parity CMD≡expr). */
      if (r.resolved() && r.refusal == IntegrationRefusal::IterRangeInverted) {
        copy_capped(integration_refusal_name(r.refusal), out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      return integrate_one(r, out, &too_big);
    } catch (...) {
      return SYM_OP_INVALID_ARG;
    }
  }
  if (argc < 2 || argc > 5) {
    return SYM_OP_INVALID_ARG;
  }
  Assumptions assumed;
  bool have_assumptions = false;
  if (argc == 3 || argc == 5) {
    if (!parse_assume_spec(argv[argc - 1], &assumed)) {
      return SYM_OP_INVALID_ARG;
    }
    have_assumptions = true;
    (void)have_assumptions;
  }
  if (!text_to_expr(argv[0], &f, &cat) || !text_to_expr(argv[1], &x, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  try {
    if (argc == 2 || argc == 3) {
      /* [QUAD-PARAM/2a] DOMINIO declarado pelo chamador: a interface smu e uma interface REAL — as
       * mensagens falam de dominio real, e o canal Assumptions carrega os sinais. O default da
       * biblioteca e Complex, o que deixava invisiveis todas as linhas gated em Real (DEC-29 e a
       * linha nova de radical). Declarar aqui e decisão deste chamador, nao da biblioteca: nenhum
       * resultado existente mudou (medido: lote de 14 integrais byte-idêntico antes/depois). */
      IntegrateOptions opts;
      opts.domain = AntiderivativeDomain::Real;
      return integrate_one(integrate(f, x, assumed, opts), out, &too_big);
    }
    // [SHC-221 / BATCH-ui-fixes member 1] Bound argument consumption by argc AT THE DOOR: the
    // former code read argv[3] whenever argc > 2, so an argc==3 call consumed an UNINITIALIZED
    // POINTER beyond the array (canary proof: the published value depended on the garbage slot).
    // Arity 3 is not a documented form (intg(f,x) indefinite or intg(f,x,a,b) definite); it now
    // refuses with the named invalid-input channel instead of reading past the contract.
    if (argc != 4 && argc != 5) {
      return SYM_OP_INVALID_ARG;
    }
    Expression lo, hi;
    if (!text_to_expr(argv[2], &lo, &cat) || !text_to_expr(argv[3], &hi, &cat)) {
      return SYM_OP_INVALID_ARG;
    }
    IteratedRange range{x, lo, hi};
    /* [QUAD-PARAM/2a] Mesmo dominio declarado na face indefinida: as duas faces precisam concordar,
     * senão intg(f,x) e intg(f,x,lo,hi) responderiam com politicas diferentes para o mesmo integrando. */
    IntegrateOptions opts;
    opts.domain = AntiderivativeDomain::Real;
    return integrate_one(integrate_definite(f, range, assumed, opts), out, &too_big);
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
}

/* [DSOLVE-RAIZ] Diagnóstico honesto do caso medido: y'' + (2/5)·y = 0 exige frequência √(2/5), que NÃO é
 * racional, e o núcleo declara ResourceLimit ("não provei dentro do orçamento") — true, mas mudo sobre o
 * MOTIVO. Aqui a causa vira nome a partir da FORMA: para ordem 2 com coeficientes racionais, a razão
 * −p0/p2 tem raiz quadrada racional exatamente quando numerador e denominador são quadrados perfeitos.
 * Nada aqui muda veredicto: continua recusa; só deixa de ser genérica. */
bool deq_rational_is_square(const Rational& value) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long()) return false;
  const long long num = value.numerator().to_long_long();
  const long long den = value.denominator().to_long_long();
  if (num < 0 || den <= 0) return false;
  auto is_square = [](long long v, long long* root) {
    if (v < 0) return false;
    long long guess = static_cast<long long>(std::sqrt(static_cast<double>(v)));
    while (guess * guess > v) --guess;
    while ((guess + 1) * (guess + 1) <= v) ++guess;
    if (guess * guess != v) return false;
    *root = guess;
    return true;
  };
  long long rn = 0, rd = 0;
  return is_square(num, &rn) && is_square(den, &rd);
}

/* [DSOLVE-ZERO] Famílias chegam com parcelas nulas da solução particular ('- (cos(2*x) * 0)'). Removê-las
 * é IDENTIDADE matemática — soma de zero não muda valor — e a linha ganha legibilidade sem tocar na prova:
 * o oráculo já confirmou a família antes desta borda. A poda é recursiva em somas e refaz o nó com make_add;
 * um único filho volta a ser ele mesmo (nada de lista de tamanho um). */
Expression deq_drop_zero_terms(const Expression& e) {
  if (e.is_null()) return e;
  /* [DSOLVE-ZERO/CABECA] Medido: y''−2y=0 publicava add(mul(<fn-sem-cabecalho>,C1),...) — esta poda
   * recursiva RECONSTRUÍA todo nó não-Add com make_fn(FnKind::None), apagando o cabeçalho do exp()
   * dentro de mul(C#k, exp(...)) (o comentário antigo dizia "inalcançável"; o ramo Mul torna o caso
   * REAL assim que qualquer descendente muda). Agora cada tipo se reconstrói pelo próprio construtor;
   * tipos exóticos voltam INTACTOS (poda incompleta é segura; cabeça perdida não é). */
  std::vector<Expression> rebuilt;
  bool changed = false;
  for (const auto& arg : e.args()) {
    const Expression child = deq_drop_zero_terms(arg);
    if (!child.is_null() && !expr_equal(child, arg)) changed = true;
    rebuilt.push_back(child.is_null() ? arg : child);
  }
  switch (e.type()) {
    case NodeType::Mul: {
      if (!changed || rebuilt.empty()) return e;
      /* PROVENIÊNCIA restrita ([DSOLVE-FOLD-ZERO/MUL]): fatores iguais a UM só são podados quando
       * ALGUM filho ORIGINAL era a exponencial degenerada foldada abaixo (exp(0·t)→1). Goldens sem
       * esse fold permanecem BYTE-A-BYTE — medido: o caso 66 ('x + 1 * (-x + C1)^(-1)') tem '1 *'
       * direto do motor e sobrevive intacto (a poda genérica o alterava por ruído da reconstrução
       * do Add). Identidade multiplicativa é apresentação, nunca decisão. */
      bool folded_from_exp = false;
      for (const Expression& original : e.args()) {
        if (original.type() != NodeType::Fn || original.fn_kind() != FnKind::Exp) continue;
        const std::vector<Expression> exponent_arg = original.args();
        if (exponent_arg.size() != 1u) continue;
        const auto rat = expand(exponent_arg[0]).try_rational();
        if (rat.has_value() && rat->is_zero()) folded_from_exp = true;
      }
      if (!folded_from_exp) {
        /* Sem fold na vizinhança: CAMINHO LEGADA intacta (make_mul sobre os filhos recursados) —
         * goldens byte-a-byte preservados (medido: o corpus 39 dependia da reconstrução canônica
         * daqui para a ordem publicada do somatório interno). */
        return make_mul(rebuilt);
      }
      std::vector<Expression> keep_factors;
      for (Expression& factor : rebuilt) {
        const auto rat = expand(factor).try_rational();
        if (rat.has_value() && *rat == Rational{1}) continue;   // identidade multiplicativa
        keep_factors.push_back(std::move(factor));
      }
      if (keep_factors.empty()) return number(1);
      if (keep_factors.size() == 1u) return keep_factors.front();   // nada de lista de tamanho um
      return make_mul(keep_factors);
    }
    case NodeType::Pow:
      if (!changed || rebuilt.size() != 2u) return e;
      return make_pow(rebuilt[0], rebuilt[1]);
    case NodeType::Fn: {
      if (!changed) return e;
      /* [DSOLVE-FOLD-ZERO/EXP — item (a) do dono] Fold do expoente degenerado: exp(0·t)→1.
       * Medido antes: y''+0·x·y==0 publicava 'exp(0 * x) * C1 + exp(0 * x) * C2 * x' pela rota
       * <constcoef>; exp(0)=1 é identidade (zero como segunda verdade via expand+try_rational —
       * aritmética canon existente), e a família dobrada C1 + C2*x é a MESMA que o GT Wolfram
       * confirma (C[1]+x·C[2]). */
      if (e.fn_kind() == FnKind::Exp && rebuilt.size() == 1u) {
        const auto rat = expand(rebuilt[0]).try_rational();
        if (rat.has_value() && rat->is_zero()) return number(1);
      }
      if (is_custom_function(e)) return custom_function(custom_function_name(e), rebuilt);
      return make_fn(e.fn_kind(), rebuilt);
    }
    case NodeType::List:
      if (!changed) return e;
      return list(rebuilt);
    case NodeType::Add:
      break;   /* poda de parcelas nulas abaixo */
    default:
      return e;   /* Derivative/Hold/etc.: intacto — ausência de poda é seguro */
  }
  std::vector<Expression> keep;
  for (const auto& arg : rebuilt) {
    const auto rat = expand(arg).try_rational();
    if (rat && rat->is_zero()) continue;   /* parcela nula: identidade removível */
    keep.push_back(arg);
  }
  if (keep.empty()) return number(0);
  /* Normalizar depois de podar: refazer a soma manualmente deixa aninhamento que a gramática da linha
   * não relê, e a apresentação caía em verbatim canônico (medido). expand() devolve a forma única. */
  return expand(make_add(keep));
}

/* ---------- [DSOLVE] porta de EDO simbolica por classe declarada ----------
 * Contrato: argv[0] nomeia a classe (texto cru de simbolo); o restante sao os dados estruturados
 * dessa classe. Nada é adivinhado: classe fora do vocabulario vira recusa NOMEADA com as classes
 * validas listadas, em vez de dispatch silencioso. Cada face mapeia para uma API ja existente e ja
 * provada na biblioteca (ode_solve_exact / ode_families), entao a PROVA continua sendo a da casa —
 * aqui so se transporta entrada e se publica o que o oraculo confirmou.
 *   direct      f, n[, x]                  y^(n) = f(x)
 *   separable   fx, gy[, x]                y' = f(x)*g(y)
 *   linear      p, q[, x]                  y' + p*y = q
 *   constcoef   [p0,p1,...], q[, x]        soma p_k*y^(k) = q   (p_k racionais)
 *   exact       M, N[, x, y]               M dx + N dy = 0
 *   homog       F(v)[, x, y]               y' = F(y/x)
 *   bernoulli   P, Q, n[, x, y]            y' + P*y = Q*y^n
 *   riccati     q0, q1, q2, yp[, x]        y' = q0+q1*y+q2*y^2 COM solucao PARTICULAR yp
 *                                          (yp OBRIGATORIO: sem ele a Riccati genérica vai a
 *                                          Bessel/Airy — fora da casa; o hint é AUDITADO por
 *                                          substituição na EDO original antes da redução)
 *   laplace     ...                        RECUSA nomeada: a casa nao tem transformada de Laplace
 */
const char* const kDeqClasses[] = {"direct", "separable", "linear", "constcoef",
                                   "exact",  "homog",    "bernoulli", "riccati", "laplace"};

bool deq_symbol_text(const Expression& head, std::string* out) {
  if (head.type() != NodeType::Symbol) return false;
  const auto id = head.try_symbol_identity();
  if (!id) return false;
  *out = std::string(id->data(), id->length());
  return true;
}

std::optional<std::string> deq_class_name_of(const char* const* argv, int argc) {
  /* A classe é sempre o PRIMEIRO argumento textual; parseamos só ele (mesma gramática dos dois lados). */
  if (argc < 1 || argv[0] == nullptr) return std::nullopt;
  sm_parse_ctx ctx;
  memset(&ctx, 0, sizeof(ctx));
  const sm_u16 root = sm_parse(&ctx, argv[0]);
  if (root == (sm_u16)-1) return std::nullopt;
  Expression e;
  if (!convert(ctx, root, &e)) return std::nullopt;
  std::string name;
  if (!deq_symbol_text(e, &name)) return std::nullopt;
  return name;
}

void deq_refuse_qualifier(const char* reason, sm_result* out) {
  char buf[SYM_UI_MAX_QUAL];
  sm_cpy(buf, sizeof(buf), reason);
  copy_capped(buf, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
}

sm_status deq_publish(const SymbolicOdeResult& r, sm_result* out, bool* too_big) {
  const sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    /* Recusa carrega o PORQUE pelo canal tipado da casa (mesma disciplina das integrais). */
    deq_refuse_qualifier(failure_kind_name(r.failure), out);
    return fs;
  }
  if (r.family.is_null()) return SYM_OP_ABSENT;
  copy_capped(std::string(solve_status_name(r.status)), out->qualifier, sizeof(out->qualifier),
              NULL_BOOL());
  out->n_entries = 1;
  out->exact = r.residual_verified;   /* prova de residuo zero autoriza o rotulo forte */
  /* [DSOLVE-PODA-SEGURA] A poda é cosmética: se ela falhar por qualquer forma que a normalização não
   * aceite, a família ORIGINAL é publicada intacta. Medido antes: certos resultados devolviam
   * 'invalid-argument' espúrio porque a poda lançava dentro do mesmo try da porta — apresentação nunca
   * pode derrubar um resultado provado. */
  Expression cleaned = r.family;
  try {
    cleaned = deq_drop_zero_terms(r.family);
  } catch (...) {
    cleaned = r.family;
  }
  sm_result cleaned_out = *out;
  if (!expr_to_text(cleaned, &cleaned_out, too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  *out = cleaned_out;
  /* [DSOLVE/NOME] A biblioteca nomeia constantes arbitrárias como 'C#1'; a gramática da linha NÃO tem
   * '#', então a apresentação caía em verbatim canônico (medido: mul(exp(mul(-1,x)),add(C#1,...))).
   * Renomear na borda ('C#k' → 'Ck') devolve a leitura infixada sem tocar a arvore nem a prova; é
   * alias de apresentação de um identificador GERADO pelo motor, nunca símbolo do usuário. */
  {
    char* scan = out->text;
    while ((scan = strstr(scan, "C#")) != nullptr) {
      memmove(scan + 1, scan + 2, strlen(scan + 2) + 1);
      scan += 1;
    }
  }
  std::string conds = format(r.conditions);
  if (!r.singular.empty()) {
    /* Solucoes perdidas por divisao nunca somem em silencio: entram nomeadas. */
    if (!conds.empty()) conds += "\n";
    conds += "solucoes_singulares:";
    for (size_t k = 0; k < r.singular.size(); k++) {
      if (k) conds += ",";
      conds += format(r.singular[k]);
    }
  }
  if (!conds.empty()) copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  return SYM_OP_OK;
}

/* ======================= [DSOLVE/D] sintaxe D(f,x[,n]) e rota por equação =====================
 * Arbitragem do dono: D(f(x),x) é a PRIMEIRA derivada formal; D(f,x,n) é a enésima. O parser admite o
 * nome no catálogo (fecha nomes por tabela) e a conversão produz o NÓ DE DERIVAÇÃO da biblioteca via
 * derivative_term — nunca um valor calculado: numa EDO a derivada da dependente é FORMAL até a classe
 * ser resolvida, e avaliá-la aqui a zeraria, destruindo exatamente a estrutura que o classificador
 * consome. Quem quer valor computado continua tendo diff(), que é a rota de derivação de verdade.
 */
bool contains_symbol_of(const Expression& expr, const Expression& target) {
  if (expr.is_null() || target.is_null()) return false;
  if (expr.type() == NodeType::Symbol && target.type() == NodeType::Symbol &&
      expr.symbol_identity() == target.symbol_identity()) {
    return true;
  }
  for (const auto& arg : expr.args()) {
    if (contains_symbol_of(arg, target)) return true;
  }
  return false;
}

Expression deq_fold(const Expression& e) {
  return e.is_null() ? Expression() : expand(e);
}

Expression deq_add(const Expression& a, const Expression& b) {
  if (a.is_null()) return b;
  if (b.is_null()) return a;
  return deq_fold(make_add({a, b}));
}

bool deq_is_dependent(const Expression& e, const Expression& dependent) {
  return e.type() == NodeType::Symbol && dependent.type() == NodeType::Symbol &&
         e.symbol_identity() == dependent.symbol_identity();
}

/* Termo derivado formal da dependente? Estrutura medida: derivative(y, list(k)).
 * [DSOLVE/D-COEF] Reconhecimento estrutURAL movido para deq_monomial (definida após
 * deq_collect_factors): a ordem é ACUMULADA ao longo da cadeia e o coeficiente é TRANSPORTADO —
 * causa-raiz medida do lote 180–185 do dono: D(1.1*D(y,x),x) tem o Mul intermediário ENTRE níveis
 * de D, que esta leitura antiga não atravessava (ordem 1 + coeficiente perdido ⇒ '-x + C1'). */

/* REMOVIDO: NodeType não tem Neg — medido em 'format canonical': eval(x-y) = add(x,mul(-1,y)). (contrato do parser:
 * ver ui/include/sym/parser.h). Medido: 'dsolve(D(y,x,2)-4*y==0,y)' respondia <no_derivative_terms> porque
 * o termo derivado vinha embrulhado em NEG e o classificador só reconhecia nós Mul/Pow. Normalizar aqui
 * converte Neg(não-soma) em multiplicação por −1 e distribui Neg(soma) pela normalização pública — nada de
 * semântica nova, só a forma canônica que o restante da análise já sabe ler. */

/* Achatar produtos aninhados ANTES de classificar fatores. Medido: 'dsolve(D(y,x,2)==4*y,y)' guardava
 * mul(-1,mul(4,y)) e o laço via UM fator (o Mul interno), que contém a dependente — caía em
 * nonlinear_dependent_term sem razão. Achatar é identidade algébrica (associação), não decisão nova. */
void deq_collect_factors(const Expression& node, std::vector<Expression>* out) {
  if (node.is_null()) return;
  if (node.type() == NodeType::Mul) {
    for (const auto& arg : node.args()) deq_collect_factors(arg, out);
    return;
  }
  out->push_back(node);
}

/* [DSOLVE/D-COEF] Reconhecimento ESTRUTURAL do monômio c·y^(m) com cadeias D-aninhadas e coeficientes
 * dobrados NAS bases. Dois modos, medida pelo lote 180–185 do dono:
 *  • constants_only=true (sob base de Derivative): fatores livres-de-y NÃO podem depender da
 *    independente — d/dx(c(x)·y') ≠ c·y'' sem regra do produto. Ausência de expansão ⇒ recusa
 *    nomeada ('nonconstant_factor_under_derivative'), jamais família espúria (medido antes:
 *    D(x*D(y,x),x)+1==0 publicava '-x + C1' — a família da equação trocada).
 *  • constants_only=false (nível de termo): coeficientes livres-de-y quaisquer são legítimos —
 *    Cauchy-Euler x^k·y^(k) e afins permanecem IDÊNTICOS (sem derivação envolvida não há produto).
 * Ordens somam nos níveis (d/dx·dⁿ = d^(1+n)); overflow-checked → recusa. Base não-monomial
 * (sin(y), y*y, soma com y…) ⇒ false — o chamador publica a recusa nomeada existente.
 * Limite honesto do formato (registrado no lote anterior): o nó Derivative não guarda a variável
 * independente; o reconhecimento usa a `variable` declarada da Equação — mesmo contrato de D(y,x,n). */
bool deq_monomial(const Expression& node, const Expression& dependent, const Expression& variable,
                  bool constants_only, Expression* coeff, long long* order) {
  if (node.is_null()) return false;
  if (!contains_symbol_of(node, dependent)) {
    if (constants_only && contains_symbol_of(node, variable)) return false;
    *coeff = node;
    *order = 0;
    return true;
  }
  if (node.type() == NodeType::Symbol) { /* == dependente */
    *coeff = number(1);
    *order = 0;
    return true;
  }
  if (is_derivative(node)) {
    const std::vector<Expression> items = node.args();
    if (items.size() != 2u) return false;
    const Expression orders = items[1];
    if (!is_list(orders) || orders.args().empty()) return false;
    const auto k = orders.args().front().try_rational();
    if (!k || !k->is_integer() || !k->numerator().fits_long_long()) return false;
    const long long kk = k->numerator().to_long_long();
    if (kk < 0) return false;
    Expression head_coeff;
    long long head_order = 0;
    if (!deq_monomial(items[0], dependent, variable, constants_only, &head_coeff, &head_order))
      return false;
    if (head_order > LLONG_MAX - kk) return false; /* overflow adversarial ⇒ recusa nomeada */
    *coeff = head_coeff;
    *order = head_order + kk;
    return true;
  }
  if (node.type() == NodeType::Mul) {
    std::vector<Expression> factors;
    deq_collect_factors(node, &factors);
    Expression acc;
    long long total = 0;
    int cores = 0;
    for (const Expression& factor : factors) {
      Expression fc;
      long long fo = 0;
      if (!deq_monomial(factor, dependent, variable, constants_only, &fc, &fo)) return false;
      const bool touches = fo > 0 ||
                           (factor.type() == NodeType::Symbol &&
                            factor.symbol_identity() == dependent.symbol_identity());
      if (touches) ++cores;
      total += fo;
      if (!fc.is_null()) acc = acc.is_null() ? fc : deq_fold(make_mul({acc, fc}));
    }
    if (cores != 1) return false; /* y², sin(y)·y'…: não-monomial em y ⇒ recusa */
    *coeff = acc.is_null() ? number(1) : acc;
    *order = total;
    return true;
  }
  return false;
}

/* Termo derivado com coeficiente transportado: o nó TOPO é um Derivative e a base é reconhecida
 * em MODO ESTRICTO (coeficiente sob D precisa ser constante em x — ver deq_monomial). */
bool deq_derivative_term(const Expression& term, const Expression& dependent,
                         const Expression& variable, Expression* coeff, long long* order) {
  if (!is_derivative(term)) return false;
  return deq_monomial(term, dependent, variable, true, coeff, order);
}

/* [DECL-FIRST/cadeia] CONSTRUÇÃO formal de d^extra/dx^extra sobre expressões compostas
 * exclusivamente por cadeia(s) de derivação de símbolos DECLARADOS + coeficientes livres-de-y.
 * Medições que motivam (lote 199 do dono): D(D(y,x),x) recusava <differentiate_absent> porque o
 * caminho avaliado CHAMA differentiate da lib — que devolve NULL para átomos Derivative — em vez
 * de CONSTRUIR o nó: diferenciação simbólica não precisa "calcular" nada para existir (convenção
 * CAS: deriva formal preservada até simplificação). Regra aplicada POR CONSTRUÇÃO (nada inventado):
 *   • Symbol declarado      ⇒ nó formal com ordens somadas;
 *   • Derivative            ⇒ SOME um nível à cadeia (peel validado: lista unitária por nível);
 *   • Mul                   ⇒ fator(es) suaves livres-de-todo-simbolo-declarado atravessam; UM
 *                             núcleo por construção (regra do monômio dos lotes anteriores);
 *   • Add                   ⇒ LINEARIDADE elementar distribui (y+x ⇒ y'+1) — soma NÃO é regra do
 *     produto; qualquer parcela irrecuperável aborta tudo (ausência ≠ meio-caminho publicado);
 *   • Qualquer outra forma (sin(y), y²…) ⇒ false: segue o caminho atual conservador e a missão
 *     pendente do motor (regra do produto formal) permanece registrada como proposta ao dono. */
bool expr_is_declared_symbol(const Expression& e) {
  return !e.is_null() && e.type() == NodeType::Symbol && declared_function_name(e);
}

static bool declared_chain_peel(const Expression& node, Expression* head, long long* orders_sum) {
  Expression cur = node;
  long long total = 0;
  while (is_derivative(cur)) {
    const std::vector<Expression> items = cur.args();
    if (items.size() != 2u || !is_list(items[1]) || items[1].args().size() != 1u) return false;
    const auto k = items[1].args().front().try_rational();
    if (!k || !k->is_integer() || !k->numerator().fits_long_long()) return false;
    const long long ki = k->numerator().to_long_long();
    if (ki < 0 || total > LLONG_MAX - ki) return false;
    total += ki;
    cur = items[0];
  }
  *head = cur;
  *orders_sum = total;
  return true;
}

/* [DECL-FIRST/F2] derivação da rota avaliada COM hypotheses explícitas: monta
 * Assumptions {function_of(sym,var)} por símbolo declarado que aparece em 'e' (par nome→
 * variável do canal SYM_OP_DECLARE_FN argc==2 — combinado com diff-operation F1 ac554bb) e
 * chama differentiate_with_reason N vezes (ordem repetida — padrão pinado no grupo
 * diff_op_ausencia_nomeada da lib). Expressões SEM símbolo declarado não montam hypothesis:
 * seguem o cálculo real ATUAL byte-idêntico (cos(x) etc. intactos). Ausência tipada sai pelo
 * literal normativo da lib quando disponível ('derivative_chain_undetermined'), senão pelo
 * local histórico 'differentiate_absent' — append-only dos dois lados. Retorna false quando
 * não há caminho: o chamador decide recusa/fallback. */
bool declared_hypothesized_diff(const Expression& e, const Expression& variable,
                                long long order, Expression* out, const char** reason,
                                bool* var_covered) {
  Assumptions hyps;
  bool any_declared = false;
  bool covered = false;
  for (unsigned k = 0u; k < g_n_declared_functions; k++) {
    if (!contains_symbol_of(e, symbol(g_declared_functions[k]))) continue;
    any_declared = true;
    if (g_declared_vars[k] != nullptr) {
      covered = true;
      hyps = hyps.with(function_of(symbol(g_declared_functions[k]), symbol(g_declared_vars[k])));
    }
  }
  if (var_covered != nullptr) *var_covered = covered;
  if (!any_declared || order < 1) return false; /* sem declarado: caminho atual intacto */
  Expression cur = e;
  for (long long i = 0; i < order; i++) {
    const char* r = nullptr;
    Expression step = differentiate_with_reason(cur, variable, hyps, &r);
    if (step.is_null()) {
      if (reason != nullptr) *reason = r;
      return false;
    }
    cur = full_simplify(step);
  }
  *out = cur;
  return true;
}

bool formal_differentiation_extend(const Expression& e, long long extra,
                                   const Expression& variable, Expression* out) {
  if (e.is_null() || extra < 1) return false;
  if (expr_is_declared_symbol(e)) {
    *out = derivative_term(e, {extra});
    return true;
  }
  switch (e.type()) {
    case NodeType::Derivative: {
      Expression head;
      long long m = 0;
      if (!declared_chain_peel(e, &head, &m)) return false;
      if (!expr_is_declared_symbol(head)) return false; /* cadeia de quem não é declarado */
      if (m > LLONG_MAX - extra) return false;
      *out = derivative_term(head, {m + extra});
      return true;
    }
    case NodeType::Mul: {
      std::vector<Expression> factors;
      deq_collect_factors(e, &factors);
      Expression smooth;
      Expression core;
      for (const Expression& f : factors) {
        bool touches = false;
        for (unsigned k = 0u; k < g_n_declared_functions; k++) {
          if (contains_symbol_of(f, symbol(g_declared_functions[k]))) { touches = true; break; }
        }
        if (touches) {
          if (!core.is_null()) return false; /* dois núcleos declarados: fora do desenho */
          core = f;
        } else {
          smooth = smooth.is_null() ? f : deq_fold(make_mul({smooth, f}));
        }
      }
      if (core.is_null()) return false; /* sem núcleo declarado: caminho de cálculo atual */
      Expression head;
      long long m = 0;
      if (!declared_chain_peel(core, &head, &m)) return false;
      if (!expr_is_declared_symbol(head)) return false;
      if (m > LLONG_MAX - extra) return false;
      Expression extended = derivative_term(head, {m + extra});
      *out = smooth.is_null() ? extended : deq_fold(make_mul({smooth, extended}));
      return true;
    }
    case NodeType::Add: {
      /* LINEARIDADE: parcelas que TOCAM símbolos declarados estendem formalmente; parcelas
       * livres seguem por identidade (d/dx(x)=1 já é cálculo legítimo do caminho antigo —
       * aqui o termo entra como está e a SOMA preserva a estrutura formal). Qualquer parcela
       * tocada irrecuperável aborta tudo (ausência ≠ meio-caminho publicado). */
      bool touches_any = false;
      for (const Expression& part : e.args()) {
        for (unsigned k = 0u; k < g_n_declared_functions; k++) {
          if (contains_symbol_of(part, symbol(g_declared_functions[k]))) { touches_any = true; break; }
        }
        if (touches_any) break;
      }
      if (!touches_any) return false; /* nada declarado envolvido: caminho de cálculo atual */
      std::vector<Expression> parts;
      for (const Expression& part : e.args()) {
        bool part_touches = false;
        for (unsigned k = 0u; k < g_n_declared_functions; k++) {
          if (contains_symbol_of(part, symbol(g_declared_functions[k]))) { part_touches = true; break; }
        }
        if (part_touches) {
          Expression p;
          if (!formal_differentiation_extend(part, extra, variable, &p)) return false;
          parts.push_back(p);
        } else {
          /* linha suave: derivação REAL pela lib é legítima (funções comuns não dependem
           * de declaração); ausência tipada aborta tudo — nada de meio-caminho. */
          Expression dv = full_simplify(differentiate(part, variable));
          if (dv.is_null()) return false;
          parts.push_back(dv);
        }
      }
      *out = deq_fold(make_add(parts));
      return true;
    }
    default:
      return false; /* sin(y), y²…: conservador — regra do produto à mão é vedada */
  }
}


/* =================== [DSOLVE/PRE-EXPANSAO] regra do produto sob D (lote 188–190 do dono) ===================
 * Medida: 'D(D(y,x)*x,x)' recusava <nonconstant_factor_under_derivative> — correto COMO LIMITE DE
 * FORMA, mas o dono ordenou que a recusa estrutural só ocorra quando NÃO HÁ CAMINHO REAL: expandir
 * pela regra do produto ANTES de classificar. Leibniz generalizado:
 *   d^k(c·g) = Σ_{j=0..k} C(k,j)·(d^j c)·(d^{k-j} g),
 * onde c é o fator suave livre-de-y (derivado pela MESMA face da lib — differentiate — provando
 * constância em x quando for símbolo: diff(k,x)=0 é a convenção da casa, precedente dos detectores
 * Euler/paramétricos) e g é a cadeia de derivação da dependente. O disparo é CIRÚRGICO: só nós
 * Derivative cujos rasts falham no modo estrito MAS dobram monômio no permissivo com fator
 * dependente de x; qualquer outra forma (soma não-monomial, sin(y), y²…) segue na recusa nomeada
 * antiga — anti-scope: nada de novo motror além do produto com um núcleo de derivação.
 * Overflow/cotacota: k ≤ 64 e diferenciações iteradas com ausência tipada → aborta a expansão e
 * mantém a recusa antiga (anti-bloqueio). */
long long deq_binomial_small(long long n, long long k) {
  /* C(n,k) por recorrência multiplicativa exata (cada prefixo divide inteiro); n ≤ 64 garantido
   * pelo chamador — sem overflow medida (C(64,32) < 2^63). */
  if (k < 0 || k > n) return 0;
  long long r = 1;
  for (long long i = 1; i <= k; ++i) {
    r = r * (n - k + i) / i;
  }
  return r;
}

/* Expande d^k(base) pela decomposição (fatores suaves livres-de-y) × (cadeia da dependente) —
 * Leibniz generalizado. Retorna false quando não há decomposição legítima (mantém a recusa antiga). */
bool deq_expand_from_base(const Expression& base, long long k, const Expression& dependent,
                          const Expression& variable, Expression* out) {
  std::vector<Expression> factors;
  deq_collect_factors(base, &factors);
  Expression core;
  std::vector<Expression> smooth;
  for (const Expression& f : factors) {
    if (contains_symbol_of(f, dependent)) {
      if (!core.is_null()) return false; /* dois núcleos: fora do desenho */
      core = f;
    } else {
      smooth.push_back(f);
    }
  }
  if (core.is_null()) return false;
  /* Peel da cadeia: cur desce até o símbolo dependente; ordens somam (m = altura do núcleo,
   * possivelmente 0 quando o núcleo É o próprio símbolo). */
  Expression cur = core;
  long long m = 0;
  while (is_derivative(cur)) {
    const std::vector<Expression> ci = cur.args();
    if (ci.size() != 2u || !is_list(ci[1]) || ci[1].args().empty()) return false;
    const auto ki = ci[1].args().front().try_rational();
    if (!ki || !ki->is_integer() || !ki->numerator().fits_long_long()) return false;
    const long long vi = ki->numerator().to_long_long();
    if (vi < 0 || m > LLONG_MAX - vi) return false;
    m += vi;
    cur = ci[0];
  }
  if (!(cur.type() == NodeType::Symbol &&
        cur.symbol_identity() == dependent.symbol_identity())) {
    return false; /* núcleo não cala no símbolo dependente (sin(y), y²…) */
  }
  Expression c;
  for (const Expression& f : smooth) {
    c = c.is_null() ? f : deq_fold(make_mul({c, f}));
  }
  if (c.is_null()) c = number(1);
  /* Leibniz: Σ_j C(k,j)·(d^j c)·y^(m+k−j); cada d^j pela face pública differentiate. */
  std::vector<Expression> terms;
  for (long long j = 0; j <= k; ++j) {
    Expression dc = c;
    for (long long t = 0; t < j; ++t) {
      dc = full_simplify(differentiate(dc, variable));
      if (dc.is_null()) return false; /* ausência tipada: aborta e mantém a recusa antiga */
    }
    const long long binom = deq_binomial_small(k, j);
    Expression ypart = derivative_term(cur, {m + k - j}); /* ordem 0 cai no próprio cur */
    terms.push_back(deq_fold(make_mul({number(binom), dc, ypart})));
  }
  *out = deq_fold(make_add(terms));
  return true;
}

/* Tenta-expandir UM nó Derivative cujos rasts falham no modo estrito. Bases MUL decompõem direto;
 * bases ADD distribuem pela linearidade (d^k(a+b)=d^k a+d^k b) — medido no triplamente-aninhado
 * 'D(D(D(y,x)*x,x),x)': o filho interno já expandido vira soma no base do externo. Qualquer forma
 * sem decomposição legítima retorna false e segue na recusa nomeada antiga. */
bool deq_expand_deriv_node(const Expression& node, const Expression& dependent,
                           const Expression& variable, Expression* out) {
  if (!is_derivative(node)) return false;
  const std::vector<Expression> items = node.args();
  if (items.size() != 2u) return false;
  const Expression orders = items[1];
  if (!is_list(orders) || orders.args().empty()) return false;
  const auto ko = orders.args().front().try_rational();
  if (!ko || !ko->is_integer() || !ko->numerator().fits_long_long()) return false;
  const long long k = ko->numerator().to_long_long();
  if (k < 1 || k > 64) return false;
  /* Gate cirúrgico: nó que JÁ classifica limpo nunca é tocado (goldens byte-a-byte por construção). */
  Expression lc;
  long long lo;
  if (deq_monomial(node, dependent, variable, true, &lc, &lo)) return false;
  const Expression base = items[0];
  if (base.type() == NodeType::Add) {
    /* distributividade: cada parcela expansível individualmente; qualquer uma irrecuperável
     * aborta tudo (ausência ≠ meio-caminho publicado). */
    std::vector<Expression> pieces;
    for (const Expression& part : base.args()) {
      Expression p;
      if (!deq_expand_from_base(part, k, dependent, variable, &p)) return false;
      pieces.push_back(p);
    }
    *out = deq_fold(make_add(pieces));
    return true;
  }
  return deq_expand_from_base(base, k, dependent, variable, out);
}

/* Percorre a árvore reescrevendo os nós Derivative expansíveis (bottom-up nos contêineres que
 * aparecem em equações: Add/Mul). Formas fora disso seguem INTACTAS — a pré-expansão nunca muda
 * uma equação que já classifica (goldens byte-a-bytes por construção). */
bool deq_preexpand_tree(const Expression& in, const Expression& dependent,
                        const Expression& variable, Expression* out) {
  if (in.is_null()) {
    *out = in;
    return false;
  }
  switch (in.type()) {
    case NodeType::Add:
    case NodeType::Mul: {
      bool changed = false;
      std::vector<Expression> kids;
      for (const Expression& child : in.args()) {
        Expression c;
        if (deq_preexpand_tree(child, dependent, variable, &c)) changed = true;
        kids.push_back(c);
      }
      *out = (in.type() == NodeType::Add) ? make_add(kids) : make_mul(kids);
      return changed;
    }
    case NodeType::Derivative: {
      /* BOTTOM-UP primeiro: filhos são processados ANTES da tentativa de expansão deste nó —
       * medido no triplamente-aninhado: o filho interno expandido vira SOMA no base do externo,
       * que então distribui pela linearidade (deq_expand_deriv_node, ramo Add). */
      const std::vector<Expression> items = in.args();
      if (items.size() != 2u || !is_list(items[1])) {
        *out = in;
        return false;
      }
      Expression head;
      bool changed = false;
      if (deq_preexpand_tree(items[0], dependent, variable, &head)) changed = true;
      else head = items[0];
      std::vector<long long> orders;
      for (const Expression& o : items[1].args()) {
        const auto q = o.try_rational();
        if (!q || !q->is_integer() || !q->numerator().fits_long_long()) {
          *out = in;
          return changed;
        }
        orders.push_back(q->numerator().to_long_long());
      }
      Expression cand = derivative_term(head, orders);
      Expression expanded;
      if (deq_expand_deriv_node(cand, dependent, variable, &expanded)) {
        *out = expanded;
        return true;
      }
      *out = cand;
      return changed;
    }
    default:
      *out = in;
      return false;
  }
}

struct DeqTerm {
  bool is_derivative = false;   /* false ⇒ o próprio y (grau 0 da família) */
  long long order = 0;
  Expression coefficient;
};

/* Ilhas do mundo aproximado (Numeric) ou estendido (Extended): a rota paramétrica exige símbolo
 * livre; promoção silenciosa entre mundos é proibida — este guard mantém os casos aproximados na
 * recusa antiga nomeada. */
bool deq_contains_approximation(const Expression& node) {
  if (!node) return false;
  if (node.type() == NodeType::Numeric || node.type() == NodeType::Extended) return true;
  for (const Expression& argument : node.args())
    if (deq_contains_approximation(argument)) return true;
  return false;
}

/* O que a classificação devolve: classe + dados estruturados que ela consome + nota dizendo o que foi
 * visto (a recusa usa essa nota em vez de um invalid-arg mudo). */
struct DeqClassification {
  bool ok = false;
  OdeClass kind = OdeClass::Unspecified;
  long long order = 0;
  std::vector<Expression> coeffs;   /* p_k por ordem crescente */
  Expression fx;                    /* DirectIntegrate: y^(n) = f(x) */
  Expression px, qx;                /* FirstOrderLinear: y' + p(x)*y = q(x) */
  /* [DSOLVE/D-COEF-SIMBOLICO] condição nonzero(...) que viaja com a família quando a rota exige
   * divisão por líder simbólico (provedadamente constante em x): publicação CONDITIONAL visível
   * (canal 'condicoes:', precedente casos 101/112), jamais presunção silenciosa. */
  Expression cond_nonzero;
  std::string note;
};

/* Classificação das classes ligadas por sintaxe. NÃO é detecção universal: fora daqui devolve
 * ok=false com nota, em vez de chutar classe e publicar família errada.
 * 'variable' é a independente da Equação: entra só para a detecção Cauchy-Euler (coeficientes a_k·x^k). */
DeqClassification classify_deq_equation(const Expression& eq, const Expression& dependent,
                                       const Expression& variable) {
  DeqClassification out;
  /* [DSOLVE/PRE-EXPANSAO] regra do produto sob D ANTES de classificar (lote 188–190 do dono):
   * 'D(D(y,x)*x,x)' vira x·y''+y' structuralmente; o que NÃO expande segue na recusa antiga —
   * equações já limpas são reescritas IDENTICAS por construção (goldens byte-a-byte). */
  Expression eq_norm = eq;
  deq_preexpand_tree(eq, dependent, variable, &eq_norm);
  /* [DSOLVE/UAF] args() devolve o vector POR VALOR: empilhar &arg guardava ponteiros para heap já
   * destruído no fim de cada iteração — a mesma armadilha corrigida em b39742f e reproduzida aqui por
   * mimicria. Sintoma medido: veredicto oscilando entre execuções (mesma equação resolvia num processo e
   * recusava noutro). A varredura agora carrega Expressões POR VALOR. */
  std::vector<Expression> stack;
  std::vector<Expression> flat;
  stack.push_back(eq_norm.is_null() ? eq : eq_norm);
  while (!stack.empty()) {
    const Expression node = stack.back();
    stack.pop_back();
    if (node.is_null()) continue;
    if (node.type() == NodeType::Add) {
      const std::vector<Expression> children = node.args();
      for (const Expression& child : children) stack.push_back(child);
      continue;
    }
    flat.push_back(node);
  }

  std::vector<DeqTerm> terms;
  Expression free_part;
  bool unrecognized = false;
  bool product_rule_gap = false; /* termo derivado com fator NÃO-constante sob D: recusa nomeada própria */

  for (const Expression& term : flat) {
    long long order = 0;
    Expression tcoeff;
    if (deq_derivative_term(term, dependent, variable, &tcoeff, &order)) {
      terms.push_back(DeqTerm{true, order, tcoeff.is_null() ? number(1) : tcoeff});
      continue;
    }
    if (deq_is_dependent(term, dependent)) {
      terms.push_back(DeqTerm{false, -1, number(1)});
      continue;
    }
    if (term.type() == NodeType::Mul) {
      std::vector<Expression> factors;
      deq_collect_factors(term, &factors);
      Expression coefficient;
      bool kind_set = false;
      long long factor_order = 0;
      bool factor_is_y = false;
      bool factor_ok = true;
      Expression deriv_coeff; /* coeficiente que viajava DENTRO do fator derivado (lote 180–185) */
      for (const Expression& factor : factors) {
        long long fo = 0;
        Expression fcoeff;
        if (deq_derivative_term(factor, dependent, variable, &fcoeff, &fo)) {
          if (kind_set) { factor_ok = false; break; }
          kind_set = true; factor_order = fo; factor_is_y = false;
          deriv_coeff = fcoeff;
          continue;
        }
        if (deq_is_dependent(factor, dependent)) {
          if (kind_set) { factor_ok = false; break; }
          kind_set = true; factor_order = -1; factor_is_y = true;
          continue;
        }
        if (contains_symbol_of(factor, dependent)) { factor_ok = false; break; }
        coefficient = coefficient.is_null() ? factor : deq_fold(make_mul({coefficient, factor}));
      }
      if (factor_ok && kind_set) {
        DeqTerm t;
        t.is_derivative = !factor_is_y;
        t.order = factor_order;
        t.coefficient = coefficient.is_null() ? number(1) : coefficient;
        /* COEFICIENTE DO FATOR DERIVADO entra no líder: 'D(1.1*y,x)*3' é 3.3·y', não y'.
         * Unidade exata é no-op por construção (goldens das formas sem coef intactas). */
        if (!deriv_coeff.is_null()) {
          const auto rr = full_simplify(deriv_coeff).try_rational();
          const bool unit = rr.has_value() && *rr == Rational{1};
          if (!unit) {
            t.coefficient =
                t.coefficient.is_null() ? deriv_coeff : deq_fold(make_mul({t.coefficient, deriv_coeff}));
          }
        }
        terms.push_back(t);
        continue;
      }
      if (factor_ok) {                 /* produto sem dependente: parcela livre */
        free_part = deq_add(free_part, term);
        continue;
      }
      unrecognized = true;
      continue;
    }
    if (contains_symbol_of(term, dependent)) {
      /* [DSOLVE/D-COEF/RECUSA] distinguindo a CAUSA: um termo derivado que SERIA monômio solto
       * (reconhecido no modo permissivo) mas falha no modo estrito carrega fator NÃO-constante sob D —
       * a regra do produto não está expandida; dizer 'nonlinear' ali seria FALSO (é linear!). */
      if (is_derivative(term)) {
        Expression loose_coeff;
        long long loose_order = 0;
        if (deq_monomial(term, dependent, variable, false, &loose_coeff, &loose_order)) {
          product_rule_gap = true;
        }
      }
      unrecognized = true;             /* dependente fora de forma linear reconhecida (sin(y), y^2…) */
      continue;
    }
    free_part = deq_add(free_part, term);
  }

  /* [DSOLVE-FOLD-ZERO/CLASSIFICAÇÃO — item (a) do dono, precedente EDO-2A] Descarte de termos de
   * coeficiente ZERO ANTES da classificação: y''+0·x·y==0 É y''==0 — um termo multiplicado por zero
   * não contribui nada (identidade algébrica; a verificação usa expand+full_simplify com try_rational,
   * aritmética canon existente e o MESMO zero como segunda verdade). Medido antes: os degenerados
   * '+0*x*y', '+0*y' e '+0*x·D(y,x,1)' caíam em <constcoef> publicando o ruído exp(0*x)*C;
   * após a poda chegam à rota <direct> como y''=0 ⇒ C1 + C2*x (a MESMA família já provada de
   * 'dsolve(D(y,x,2)==0,y)', corpus 38/113). Sem termos remanescentes a ausência segue nomeada
   * (no_derivative_terms — equação sem derivada não tem família de y). */
  {
    std::vector<DeqTerm> kept;
    for (const DeqTerm& term : terms) {
      const Expression simplified = full_simplify(term.coefficient);
      const auto rat = simplified.try_rational();
      if (rat.has_value() && rat->is_zero()) continue;   // parcela nula: identidade removível
      kept.push_back(term);
    }
    terms.swap(kept);
  }

  if (product_rule_gap) {
    /* Recusa nomeada PRÓPRIA (apêndice do vocabulário): d/dx(c(x)·y^(n)) exige a regra do produto,
     * que esta camada não expande — ausência ≠ palpite; publicar x·y^(n) aqui publicaria a família
     * da equação ERRADA (medido no lote 184). ANTES de terms.empty(): o termo problemático não vira
     * DeqTerm, então esvazia terms e mascararia a causa verdadeira (medido: saía no_derivative_terms). */
    out.note = "nonconstant_factor_under_derivative";
    return out;
  }
  if (terms.empty()) {
    out.note = "no_derivative_terms";
    return out;
  }
  if (unrecognized) {
    out.note = "nonlinear_dependent_term";
    return out;
  }

  long long max_order = 0;
  for (const DeqTerm& t : terms) {
    const long long o = t.is_derivative ? t.order : 0;
    if (o > max_order) max_order = o;
  }

  /* Coeficientes acumulados EM ESPAÇO DE EXPRESSÃO: Rational não expõe aritmética pública (só
   * comparações), então a soma passa pela camada de normalização e o resultado é conferido como
   * racional antes de virar dado da classe. */
  bool all_rational = true;
  std::vector<Expression> coeff_by_order(static_cast<size_t>(max_order) + 1u, number(0));
  for (const DeqTerm& t : terms) {
    const long long o = t.is_derivative ? t.order : 0;
    const Expression folded = deq_fold(t.coefficient);
    coeff_by_order[static_cast<size_t>(o)] = deq_add(coeff_by_order[static_cast<size_t>(o)], folded);
    if (!deq_fold(coeff_by_order[static_cast<size_t>(o)]).try_rational()) all_rational = false;
  }

  /* y^(n) = f(x): um único termo derivado e nenhuma parcela com a dependente. Preferido sobre
   * ConstantCoefficients MEDIDO: 'dsolve(D(y,x,2)==sin(x), y)' pela rota de coeficientes publicava uma
   * família com termos exp(0*x) e '+x' espúrios, enquanto a integração direta dá −sin(x)+C1·x+C2 — a
   * mesma resposta com o ruído que a linha não precisa carregar. */
  if (terms.size() == 1u && terms.front().is_derivative) {
    /* [DSOLVE/DIRECT-LÍDER] Medido no lote 185: a rota integrava fx SEM dividir pelo líder —
     * '2*D(y,x,2)==4' publicava a família de y''=4 (2x²) e 'k*D(y,x,2)+1==0' a de y''=-1 SEM
     * nonzero(k): dois silêncios errados sob [exato]. Correção:
     *  • líder RACIONAL ≠0: divisão exata por racional ≠0 é identidade do corpo (precedente já
     *    citado neste arquivo: "Coeficiente monizado P = c0/a — divisão por racional ≠ 0 é exata"
     *    no detector Hermite); c·y^(n)=f ⟺ y^(n)=f/c, líder 1 segue no-op (goldens intactos);
     *  • líder NÃO-racional (simbólico k…): fora da rota honesta de integração direta — cai nos
     *    detectores seguintes (paramétrico/homogêneo com condição nonzero ou recusa nomeada).
     *    Jamais descartar o coeficiente em silêncio. */
    const Expression lead = deq_fold(terms.front().coefficient);
    const auto lead_rat = lead.try_rational();
    if (lead_rat.has_value() && !lead_rat->is_zero()) {
      out.ok = true;
      out.kind = OdeClass::DirectIntegrate;
      out.order = terms.front().order;
      Expression rhs = free_part.is_null() ? number(0) : free_part;
      if (*lead_rat != Rational{1}) {
        rhs = deq_fold(make_mul({rhs, make_pow(lead, number(-1))}));
      }
      out.fx = rhs;
      out.note = "direct";
      return out;
    }
    /* [DSOLVE/D-COEF-SIMBOLICO — lote 188 do dono] Líder SIMBÓLICO provadamente CONSTANTE EM X:
     * k·y''+f=0 ⟺ y''=−f/k com a condição nonzero(k) VIAGEM VISÍVEL com a família (canal
     * condicoes:, precedente airy-parametric caso 112). A constância-em-x é PROVADA por derivação
     * (d/dk... isto é d/dx(lead)==0), jamais assumida — MESMA técnica dos detectores Euler e
     * paramétrico deste arquivo. Medido de viabilidade: o motor já integra símbolo livre
     * ('dsolve(D(y,x,2)==-1/k,y)' → '-1/2*k^(-1)*x^2 + C1+C2*x'). Ilhas aproximadas ficam FORA
     * (promotion proibida); líder não-constante (ex.: x) continua na recusa antiga. */
    if (!lead.is_null() && !deq_contains_approximation(lead)) {
      const Expression lead_deriv = full_simplify(differentiate(lead, variable));
      const auto lz = lead_deriv.try_rational();
      if (lz.has_value() && lz->is_zero()) {
        out.ok = true;
        out.kind = OdeClass::DirectIntegrate;
        out.order = terms.front().order;
        Expression rhs = free_part.is_null() ? number(0) : free_part;
        out.fx = deq_fold(make_mul({rhs, make_pow(lead, number(-1))}));
        out.cond_nonzero = lead;
        out.note = "direct";
        return out;
      }
    }
    /* líder simbólico não-constante/aproximado: segue adiante (recusa nomeada honesta) */
  }

  if (all_rational) {
    out.ok = true;
    out.kind = OdeClass::ConstantCoefficients;
    out.order = max_order;
    out.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
    out.qx = free_part.is_null() ? number(0) : free_part;
    out.note = "constcoef";
    return out;
  }

  /* [DSOLVE/EULER] Família Cauchy-Euler Σ a_k·x^k·y^(k)=0, a_k∈Q, HOMOGÊNEA (EDO-010 na lib:
   * solve_cauchy_euler publica equação indicial + base real/complexa com resíduo provado).
   * MEDIDO antes deste bloco: 'dsolve(x^2*D(y,x,2)+3*x*D(y,x,1)-y==0,y)' caía na recusa final com
   * <coefficient_depends_on_y> — nome incorreto (os coeficientes dependem de X, não de y) e, pior,
   * chegava ANTES da família ter chance. Detecção STRUCTURAL, não chute: cada coeficiente da ordem k
   * tem de ser exatamente a_k·x^k com a_k racional — conferir dividindo por x^k (full_simplify fecha
   * x^2/x^2=1, 3x/x=3). Parcela livre presente ⇒ fora da fatia homogênea (lib recusa qx≠null); o
   * gate cai para as rotas abaixo e a ausência permanece nomeada.
   * ORDEM: depois de ConstantCoefficients (coef racionais PURA seguem a rota já provada do núcleo)
   * e antes de FirstOrderLinear — sem sobreposição possível: EDO de 1ª ordem unitária com p(x)
   * racional é constcoef; p(x)=c/x falha no teste de potência (c/x ≠ racional) e segue linear.
   * HOMOGÊNEA mede ZERO TAMBÉM: '...==0' chega como parcela livre NULA-DE-FATO (nó 0 da
   * normalização), não como ausência — o mesmo nó zero que constcoef já aceita e a lib exige nulo
   * para qx (deq_nonzero_or_null na rota faz essa conversão).
   * TESTE ESTRUTURAL MEDIDO (evidence/probe_euler.cpp): o normalizador da casa NÃO dobra potências de
   * produto (x^2*x^-2 permanece literal — lacuna registrada do núcleo, fora desta borda). O que FECHA
   * é derivação: d/dx(coef·x^-k) simplifica a zero ⇔ coef·x^-k é CONSTANTE em x ⇔ coef = a_k·x^k com
   * a_k fixo; o valor de a_k sai por substituição num ponto (x=2 ≠ 0 ≠ dependente): função de derivada
   * zero é constante em todo domínio conectado, logo o ponto representa o valor — sem aproximação. */
  bool homogeneous = free_part.is_null();
  if (!homogeneous) {
    const auto fr = deq_fold(free_part).try_rational();
    homogeneous = fr.has_value() && fr->is_zero();
  }
  if (homogeneous && max_order >= 1) {
    std::vector<Expression> euler_coeffs;
    bool is_euler = true;
    for (long long k = 0; k <= max_order && is_euler; ++k) {
      const Expression coeff = deq_fold(coeff_by_order[static_cast<size_t>(k)]);
      Expression scaled = coeff;
      if (k > 0) {
        scaled = expand(make_mul({coeff, make_pow(variable, number(-k))}));
      }
      /* derivada do quociente tem de canonicalizar em zero (constância provada por derivação) */
      const Expression deriv = full_simplify(differentiate(scaled, variable));
      const auto dz = deriv.try_rational();
      if (!dz.has_value() || !dz->is_zero()) {
        is_euler = false;
        break;
      }
      /* a_k = valor da constante: substituição em x=2 (ponto neutro para Log/pow e distinto da
       * dependente); se não dobrar em racional, a forma não é EULER de coeficiente racional. */
      Expression at_point = full_simplify(substitute(scaled, {{variable, number(2)}}));
      const auto rat = at_point.try_rational();
      if (!rat) {
        is_euler = false;
        break;
      }
      euler_coeffs.push_back(rational(rat->numerator(), rat->denominator()));
    }
    if (is_euler) {
      out.ok = true;
      out.kind = OdeClass::CauchyEuler;
      out.order = max_order;
      out.coeffs.assign(euler_coeffs.begin(), euler_coeffs.end());
      out.note = "cauchy-euler";
      return out;
    }
  }

  /* [QUÂNTICO-1D/CLASSIFICAÇÃO] Segunda ordem HOMOGÊNEA com coeficientes NÃO racionais. Três
   * detector estruturais disjuntos (o de x-dependência separa uns dos outros por construção):
   *   HermiteEigenfunction : P ≡ A−x² com A=2n+1, n∈[0,64] — autoestados do oscilador quântico;
   *   SpecialODE (Airy)    : P ≡ ±x — base AiryAi/AiryBi sem parâmetro ν;
   *   ParametricCoefficients: P constante em x PROVADA por derivação (parâmetro livre: k², sin(k),
   *     2k+1). O mundo aproximado (Numeric/Extended) fica FORA por construção — promotion
   *     silenciosa entre mundos é proibida; esses casos seguem a recusa antiga.
   * Cada detector SÓ rotula: a PUBLICação continua gateada pela prova de resíduo da lib sobre os
   * coeficientes ORIGINAIS; classificador errado vira recusa nomeada, jamais família espúria. */
  if (homogeneous && max_order == 2 && coeff_by_order.size() >= 3u) {
    const Expression middle = deq_fold(coeff_by_order[1]);
    const auto middle_zero = full_simplify(middle).try_rational();
    const auto lead_value = deq_fold(coeff_by_order[2]).try_rational();
    const bool ok_lead = lead_value.has_value() && !lead_value->is_zero();
    const bool ok_middle = middle_zero.has_value() && middle_zero->is_zero();
    if (ok_lead && ok_middle) {
      const Expression c0 = deq_fold(coeff_by_order[0]);
      // Coeficiente monizado P = c0/a (divisão por racional ≠ 0 é exata; o resíduo final é provado
      // sobre os coeficientes originais — isto é só proposta de classe).
      const Expression monic = expand(make_mul({c0, make_pow(coeff_by_order[2], number(-1))}));
      /* HERMITE: P + x² ≡ A ∈ Q ⇒ candidato A−x²; n=(A−1)/2 inteiro em [0, teto] e a identidade
       * completa P ≡ (2n+1)−x² é REPROVADA uma única vez (canonicalização da diferença — não
       * basta casamento pontual). */
      const Expression hermite_a_expr = full_simplify(make_add({monic, make_pow(variable, number(2))}));
      const auto hermite_a = hermite_a_expr.try_rational();
      if (hermite_a.has_value()) {
        const Integer numerator = hermite_a->numerator() - hermite_a->denominator();
        const Integer denominator_2 = hermite_a->denominator() * Integer{2};
        const bool divides = (numerator % denominator_2).is_zero() && numerator.fits_long_long();
        if (divides) {
          const long long order_n = (numerator / denominator_2).to_long_long();
          if (order_n >= 0 && order_n <= 64) {
            const Expression target =
                make_add({number(2 * order_n + 1),
                          make_mul({number(-1), make_pow(variable, number(2))})});
            const Expression difference =
                full_simplify(make_add({monic, make_mul({number(-1), target})}));
            const auto zero_check = difference.try_rational();
            if (zero_check.has_value() && zero_check->is_zero()) {
              out.ok = true;
              out.kind = OdeClass::HermiteEigenfunction;
              out.order = max_order;
              out.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
              out.note = "hermite-eigenfunction";
              return out;
            }
          }
        }
      }
      /* AIRY: P ≡ −x (y''−xy=0 ⇒ Ai(x),Bi(x)) ou P ≡ +x (y''+xy=0 ⇒ Ai(−x),Bi(−x)). Sem
       * parâmetro ν: a lib tenta a camada Airy e, fora da forma, mantém o contrato antigo. */
      const Expression airy_negative = full_simplify(make_add({monic, variable}));
      const Expression airy_positive =
          full_simplify(make_add({monic, make_mul({number(-1), variable})}));
      const auto airy_negative_zero = airy_negative.try_rational();
      const auto airy_positive_zero = airy_positive.try_rational();
      const bool is_airy = (airy_negative_zero.has_value() && airy_negative_zero->is_zero()) ||
                           (airy_positive_zero.has_value() && airy_positive_zero->is_zero());
      if (is_airy) {
        out.ok = true;
        out.kind = OdeClass::SpecialODE;
        out.order = max_order;
        out.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
        out.note = "special-ode";
        return out;
      }
      /* AIRY-PARAMETRICO (roadmap passo 4 — aprovação do dono): P ≡ K·x com K SIMBÓLICO constante
       * em x PROVADA por derivação (mesma técnica do detector ParametricCoefficients; as formas
       * literais ±x já foram capturadas acima pela rota Airy). Rotula SOMENTE: a publicação continua
       * gateada pela prova de resíduo da lib sobre os coeficientes ORIGINAIS, e a condição
       * nonzero(K) append-only viaja com ela. Mundo aproximado fica FORA por construção (promotion
       * proibida — esses casos seguem a recusa antiga). */
      const auto c0_scaling_rat = full_simplify(c0).try_rational();
      const bool scaling_symbolic =
          !c0.try_rational().has_value() && !c0_scaling_rat.has_value();
      if (scaling_symbolic && !deq_contains_approximation(c0)) {
        // P/x: se a derivada é PROVADAMENTE nula, P é proporcional a x com fator constante em x.
        const Expression scaling_ratio =
            expand(make_mul({monic, make_pow(variable, number(-1))}));
        const Expression scaling_derivative =
            full_simplify(differentiate(scaling_ratio, variable));
        const auto scaling_zero = scaling_derivative.try_rational();
        if (scaling_zero.has_value() && scaling_zero->is_zero()) {
          out.ok = true;
          out.kind = OdeClass::SpecialODE;
          out.order = max_order;
          out.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
          out.note = "airy-parametric";
          return out;
        }
      }
      /* PARAMÉTRICO: P constante em x PROVADA por derivação (derivada identicamente nula ⇔
       * constante no domínio conectado — mesma técnica da detecção Cauchy-Euler acima); simbólico
       * (não racional) e sem ilhas aproximadas Numeric/Extended (promotion proibida — esses casos
       * seguem a recusa antiga <coefficient_unsupported_form>). */
      const auto c0_rational = full_simplify(c0).try_rational();
      const bool symbolic_coefficient =
          !c0.try_rational().has_value() && !c0_rational.has_value();
      const Expression derivative = full_simplify(differentiate(c0, variable));
      const auto derivative_zero = derivative.try_rational();
      if (symbolic_coefficient && derivative_zero.has_value() && derivative_zero->is_zero() &&
          !deq_contains_approximation(c0)) {
        out.ok = true;
        out.kind = OdeClass::ParametricCoefficients;
        out.order = max_order;
        out.coeffs.assign(coeff_by_order.begin(), coeff_by_order.end());
        out.note = "parametric-coefficients";
        return out;
      }
    }
  }

  /* y' + p(x)*y = q(x): ordem máxima 1, coeficiente de y' unitário racional e p(x) não-racional. */
  bool lead_unit = false;
  Expression px;
  for (const DeqTerm& t : terms) {
    const auto rat = deq_fold(t.coefficient).try_rational();
    if (t.is_derivative && t.order == 1) {
      if (rat && *rat == Rational{1}) lead_unit = true;
    } else if (!t.is_derivative) {
      px = t.coefficient;
    }
  }
  if (max_order == 1 && lead_unit && !px.is_null()) {
    out.ok = true;
    out.kind = OdeClass::FirstOrderLinear;
    out.px = px;
    out.qx = free_part.is_null() ? number(0) : free_part;
    out.note = "linear";
    return out;
  }

  out.note = all_rational ? "order_or_term_unsupported"
                          : "coefficient_unsupported_form";
  return out;
}

/* argv[0] é relação 'lhs == rhs'? Senão esta rota não se aplica e a porta segue pelo vocabulário de
 * classes — ausência nomeada em vez de exceção atravessando borda. */
bool deq_parse_relation(const char* text, Expression* lhs, Expression* rhs,
                        bool* parsed_as_expression) {
  if (parsed_as_expression != nullptr) *parsed_as_expression = false;
  sm_parse_ctx ctx;
  memset(&ctx, 0, sizeof(ctx));
  /* [D-RECUSA-NOMEADA/CMD] esta porta usa o PRÓPRIO contexto e chamava convert direto — a causa
   * tipada da conversão (conv_refuse) não chegava ao qualifier e dsolve caía no canal genérico
   * cru nas bordas de D (medido: 'dsolve(D(D(y,x)/8.1)==0,y)' sem literal). Mesmo reset do
   * text_to_expr: causa velha nunca vira qualificante da porta atual. */
  g_conv_outcome = CONV_OK;
  g_conv_qualifier = nullptr;
  const sm_u16 root = sm_parse(&ctx, text);
  if (root == (sm_u16)-1) return false;
  const sm_node& node = ctx.nodes[root];
  if (node.kind != SYM_N_EQ || node.n_kids != 2u) {
    /* [AUDIT-§6.2/GAP-1] parseou como EXPRESSÃO mas não é RELAÇÃO ('y+y' em dsolve(y+y,y)): a
     * causa é nomeável e acionável — a forma-equação da porta consome apenas 'lhs==rhs'. O flag
     * deixa o chamador publicar o literal certo no qualifier (ausência sobre silêncio). */
    if (parsed_as_expression != nullptr) *parsed_as_expression = true;
    return false;
  }
  Expression left, right;
  if (!convert(ctx, ctx.kids[node.kids_off], &left)) return false;
  if (!convert(ctx, ctx.kids[node.kids_off + 1], &right)) return false;
  if (left.is_null() || right.is_null()) return false;
  *lhs = left;
  *rhs = right;
  return true;
}

/* Lado direito da equação tal como as classes a consomem: negativo da parcela livre de eq. */
Expression free_side_of(const DeqClassification& found) {
  const Expression free_part =
      (found.kind == OdeClass::DirectIntegrate) ? found.fx : found.qx;
  if (free_part.is_null()) return number(0);
  return expand(make_mul({number(-1), free_part}));
}

/* [DSOLVE/Q-NULO] A biblioteca distingue homogênea de não-homogênea por spec.qx.is_null(), NÃO por valor
 * zero (medido: passar number(0) mandava y''+2y=0 para a rota de variação de parâmetros, que exige
 * integrais específicos e devolvia recusa). Zero normalizado vira AUSÊNCIA declarada — mesma matemática,
 * porta certa. */
Expression deq_nonzero_or_null(const Expression& value) {
  if (value.is_null()) return Expression();
  const auto rat = expand(value).try_rational();
  if (rat && rat->is_zero()) return Expression();
  return value;
}

/* [DSOLVE/ESCOPO-LOCAL] léxico mínimo de identificadores + comparação de span
 * (o núcleo C99 tem os accessors, mas o tradutor não enxerga esse header interno;
 * regras idênticas às de ui/src/parser.c para não divergir na borda). */
static bool sym_ident_start(unsigned char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}
static bool sym_ident_cont(unsigned char c) {
  return sym_ident_start(c) || (c >= '0' && c <= '9');
}
static bool span_text_eq(const char* a, const char* b, unsigned n) {
  for (unsigned t = 0u; t < n; t++) {
    if (a[t] != b[t]) return false;
  }
  return true;
}

sm_status deq_equation_route(const char* const* argv, int argc, sm_result* out) {
  if (argc < 2 || argc > 3) return SYM_OP_INVALID_ARG;
  /* [DSOLVE/ESCOPO-LOCAL] refinamento do dono: a ASSINATURA estabelece o contexto — a aridade
   * LEGADA (eq, dependente, variável), que já segue a convenção Wolfram DSolve[eq,y,x], registra
   * DEP como FUNÇÃO DE VAR dentro do escopo DESTA chamada: aplicações dep(var) na equação
   * normalizam para o header canônico dep ANTES do parse (aplicações não sobrevivem ao portão
   * fechado de nomes do parser — medido). Sem promotion global silenciosa; o canal global
   * 'y = function(x)' segue complementar (a expansão da sessão roda antes e ambos convergem
   * para o MESMO header). Coerência: dependente==variável vira recusa nomeada acionável
   * (medido antes: 'dsolve(..,y,y)' publicava família ABSURDA 'C1 - y'). */
  char eq_text[SYM_UI_MAX_TEXT];
  const char* eq_src = argv[0];
  if (argc >= 3) {
    unsigned d0 = 0, d1 = (unsigned)sm_strlen(argv[1]);
    unsigned v0 = 0, v1 = (unsigned)sm_strlen(argv[2]);
    bool dep_ident = d1 > 0u && sym_ident_start((unsigned char)argv[1][0]);
    bool var_ident = v1 > 0u && sym_ident_start((unsigned char)argv[2][0]);
    unsigned t;
    for (t = 1u; dep_ident && t < d1; t++) dep_ident = sym_ident_cont((unsigned char)argv[1][t]);
    for (t = 1u; var_ident && t < v1; t++) var_ident = sym_ident_cont((unsigned char)argv[2][t]);
    (void)d0; (void)v0;
    if (dep_ident && var_ident) {
      if (d1 == v1 && span_text_eq(argv[1], argv[2], d1)) {
        copy_capped("dependent_is_variable", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_INVALID_ARG;
      }
      {
        unsigned n = 0;
        unsigned i = 0;
        unsigned alen = (unsigned)sm_strlen(argv[0]);
        while (i < alen) {
          if (sym_ident_start((unsigned char)argv[0][i]) &&
              (i == 0u || !sym_ident_cont((unsigned char)argv[0][i - 1u]))) {
            unsigned j = i;
            while (j < alen && sym_ident_cont((unsigned char)argv[0][j])) j++;
            if ((j - i) == d1 && span_text_eq(argv[0] + i, argv[1], d1)) {
              unsigned k2 = j;
              while (k2 < alen && (argv[0][k2] == ' ' || argv[0][k2] == '\t')) k2++;
              if (k2 < alen && argv[0][k2] == '(') {
                unsigned depth = 1u;
                unsigned q = k2 + 1u;
                while (q < alen && depth > 0u) {
                  if (argv[0][q] == '(') depth++;
                  else if (argv[0][q] == ')') { depth--; if (depth == 0u) break; }
                  q++;
                }
                unsigned a0 = k2 + 1u, a1 = q;
                while (a0 < a1 && (argv[0][a0] == ' ' || argv[0][a0] == '\t')) a0++;
                while (a1 > a0 && (argv[0][a1 - 1u] == ' ' || argv[0][a1 - 1u] == '\t')) a1--;
                bool arg_is_var = ((a1 - a0) == v1) &&
                    (v1 == 0u || span_text_eq(argv[0] + a0, argv[2], v1));
                if (!(q < alen && depth == 0u)) {
                  /* grupo inclosedo: deixa ao parser (recusa existente) */
                } else if (arg_is_var) {
                  if (n + d1 + 1u > sizeof(eq_text)) {
                    copy_capped("text_capacity_exceeded", out->qualifier,
                                sizeof(out->qualifier), NULL_BOOL());
                    return SYM_OP_INVALID_ARG;
                  }
                  {
                    unsigned w;
                    for (w = 0; w < d1; w++) eq_text[n++] = argv[0][i + w];
                  }
                  i = q + 1u;
                  continue;
                } else {
                  /* aplicação com OUTRO argumento sob escopo declarado: recusa nomeada
                   * (ausência ≠ palpite — normalizar aqui publicaria a equação trocada) */
                  copy_capped("application_declared_variable_mismatch",
                              out->qualifier, sizeof(out->qualifier), NULL_BOOL());
                  return SYM_OP_NOT_SUPPORTED;
                }
                /* forma fora do desenho (args compostos): cópia verbatim abaixo */
              }
            }
            {
              unsigned w = i;
              while (w < j && n + 1u <= sizeof(eq_text)) eq_text[n++] = argv[0][w++];
            }
            i = j;
            continue;
          }
          if (n + 1u > sizeof(eq_text)) {
            copy_capped("text_capacity_exceeded", out->qualifier,
                        sizeof(out->qualifier), NULL_BOOL());
            return SYM_OP_INVALID_ARG;
          }
          eq_text[n++] = argv[0][i++];
        }
        eq_text[n] = '\0';
        eq_src = eq_text;
      }
    }
  }
  Expression lhs, rhs;
  bool parsed_as_expression = false;
  if (!deq_parse_relation(eq_src, &lhs, &rhs, &parsed_as_expression)) {
    /* [D-RECUSA-NOMEADA/CMD] recusa DE-CONVERSÃO dentro da equação ganha a causa tipada no
     * qualifier (mesmo padrão DIR-8 do op_eval); sintaxe/argv continuam sem qualifier. */
    if (g_conv_outcome == CONV_OP_REFUSED && g_conv_qualifier != nullptr) {
      copy_capped(g_conv_qualifier, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      if (g_conv_detail_ptr != nullptr) {
        copy_capped(g_conv_detail_ptr, out->conditions, sizeof(out->conditions), NULL_BOOL());
      }
    } else if (parsed_as_expression) {
      /* [AUDIT-§6.2/GAP-1] cabeça parseável mas SEM '==' → a forma-equação exige relacao:
       * literal append-only no canal qualifier (antes: recusa crua 'entrada invalida'). */
      copy_capped("dsolve_equation_form_requires_relation", out->qualifier,
                  sizeof(out->qualifier), NULL_BOOL());
    }
    return SYM_OP_INVALID_ARG;
  }
  Expression dependent = symbol("y");
  Expression variable = symbol("x");
  {
    sm_err_cat cat = SYM_ERR_NONE;
    if (!text_to_expr(argv[1], &dependent, &cat) || dependent.is_null()) {
      return SYM_OP_INVALID_ARG;
    }
  }
  if (argc >= 3) {
    sm_err_cat var_cat = SYM_ERR_NONE;
    if (!text_to_expr(argv[2], &variable, &var_cat) || variable.is_null()) {
      return SYM_OP_INVALID_ARG;
    }
  }
  /* Tudo para um lado sem normalizar ANTES da classificação: expand() sobre um nó de derivação formal
   * reescreve a estrutura (medido: 'D(y,x)^2+y==0', que deveria cair em forma não-linear reconhecida,
   * chegava ao núcleo como outra coisa e respondia invalid-argument). A normalização aritmética fica nas
   * mãos do classificador, termo a termo, onde ela é necessária e visível. */
  const Expression eq = make_add({lhs, make_mul({number(-1), rhs})});
  const DeqClassification found = classify_deq_equation(eq, dependent, variable);
  if (!found.ok) {
    /* O canal de qualifier guarda SYM_UI_MAX_QUAL bytes com NUL: nota curta o bastante para nunca
     * chegar TRUNCADA no meio de uma palavra (medido antes: "classe_nao_detectada:nenhuma_de"). */
    std::string reason = found.note;
    copy_capped(reason, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_NOT_SUPPORTED;
  }
  /* [DSOLVE/SINAL] Medido e corrigido: eq = (parte com a dependente) + (parcela livre) = 0, logo
   * "parte com a dependente" = −parcela_livre. Passar a parcela SEM inverter o sinal publicava a família
   * da equação trocada — observado em 'dsolve(D(y,x,2)==sin(x), y)', que saía com cos/sin do lado errado
   * em vez de −sin(x)+C1·x+C2. A inversão vive num único lugar para não se repetir por classe. */
  const Expression ode_rhs = free_side_of(found);
  try {
    OdeSpec spec;
    spec.kind = found.kind;
    spec.variable = variable;
    if (found.kind == OdeClass::DirectIntegrate) {
      spec.order = found.order;
      spec.fx = ode_rhs;
    } else if (found.kind == OdeClass::ConstantCoefficients) {
      spec.order = found.order;
      spec.coeffs.assign(found.coeffs.begin(), found.coeffs.end());
      spec.qx = deq_nonzero_or_null(ode_rhs);
    } else if (found.kind == OdeClass::CauchyEuler) {
      /* Homogênea por construção do classificador (parcela livre ⇒ fora da detecção acima):
       * ode_rhs normaliza para AUSÊNCIA (null), que é exatamente o contrato de qx da lib. */
      spec.order = found.order;
      spec.coeffs.assign(found.coeffs.begin(), found.coeffs.end());
      spec.qx = deq_nonzero_or_null(ode_rhs);
    } else if (found.kind == OdeClass::ParametricCoefficients ||
               found.kind == OdeClass::HermiteEigenfunction ||
               found.kind == OdeClass::SpecialODE) {
      /* quântico-1d: homogêneas por construção dos detectores acima (parcela livre ⇒ fora);
       * qx normaliza para AUSÊNCIA como nas classes vizinhas. Publicação continua gateada pela
       * prova de resíduo da lib sobre os coeficientes ORIGINAIS. */
      spec.order = found.order;
      spec.coeffs.assign(found.coeffs.begin(), found.coeffs.end());
      spec.qx = deq_nonzero_or_null(ode_rhs);
    } else {
      spec.px = found.px;
      spec.qx = ode_rhs;
    }
    bool too_big = false;
    SymbolicOdeResult result = ode_solve_exact(spec);
    /* [DSOLVE/D-COEF-SIMBOLICO] A condição nonzero(líder) declarada pela classificação entra no canal
     * de condições do RESULTADO antes da publicação (mesmo bloco 'condicoes:' dos paramétricos,
     * precedente airy-parametric caso 112): a divisão por k pressupõe k≠0 e isso VIAJA visível. */
    if (!found.cond_nonzero.is_null() && result.failure == FailureKind::None) {
      result.conditions = result.conditions.with(nonzero(found.cond_nonzero));
    }
    const sm_status fs = deq_publish(result, out, &too_big);
    /* [DSOLVE-RAIZ] A recusa muda de genérica para específica quando a FORMA explica o motivo: ordem 2 com
     * coeficiente que exige raiz quadrada irracional (medido em 'dsolve(D(y,x,2)+0.4*y==0,y)', que
     * respondia só <resource-limit>). Vem DEPOIS da publicação porque ela grava o motivo cru do motor —
     * inverter a ordem era o defeito medido nesta etapa. Veredicto permanece recusa; só o nome aparece. */
    if (fs != SYM_OP_OK && result.failure == FailureKind::ResourceLimit &&
        found.kind == OdeClass::ConstantCoefficients && found.order == 2 &&
        found.coeffs.size() == 3u) {
      const Expression ratio = expand(make_mul({make_mul({number(-1), found.coeffs[0]}),
                                               make_pow(found.coeffs[2], number(-1))}));
      const auto rat = ratio.try_rational();
      if (rat && !deq_rational_is_square(*rat)) {
        /* Duas causas distintas, medidas depois da construção direta de segunda ordem:
         *   razão positiva irracional → as exponenciais com pow(Δ,1/2) resolvem; se ainda recusar,
         *     o motivo é a prova e o nome diz isso;
         *   razão negativa (par conjugado) → cos/sin de argumento radical: a canonização do resíduo
         *     não fecha hoje. O que falta é o PROVADOR, não a construção — e o literal precisa dizer.
         */
        const bool negative_ratio = rat->numerator().fits_long_long() &&
                                    rat->numerator().to_long_long() < 0;
        copy_capped(negative_ratio ? "trig_residual_unproved" : "real_root_residual_unproved",
                    out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      }
    }
    if (fs == SYM_OP_OK) {
      /* A classe DETECTADA viaja no qualifier: quem lê precisa saber qual forma o motor assumiu. */
      copy_capped(found.note, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    }
    return fs;
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
}

sm_status op_deq(const char* const* argv, int argc, sm_result* out) {
  if (argc < 2 || argc > (int)SYM_UI_MAX_ARGS) return SYM_OP_INVALID_ARG;
  /* Forma por EQUAÇÃO tem precedência: 'dsolve(D(y,x,2)+y==0, y)' não começa com nome de classe. Quando
   * argv[0] não é relação, a rota devolve INVALID_ARG e seguimos pelo vocabulário de classes. */
  if (argc >= 2 && argc <= 3) {
    const sm_status routed = deq_equation_route(argv, argc, out);
    if (routed != SYM_OP_INVALID_ARG) return routed;
  }
  const auto cls = deq_class_name_of(argv, argc);
  if (!cls) {
    /* [AUDIT-§6.2/GAP-1] Candidato do audit materializado: 'dsolve(x+y==1,y,z,w)' e
     * 'dsolve(y+y,y,z,w)' recusavam CRUO. Com argc>3 a forma-equação (2..3 args) nem chega a
     * ser tentada; e a cabeça não é nome-de-classe. Se a cabeça PARSA como expressão, a causa honesta é
     * ARIDADE DA FORMA (literal append-only dsolve_arg_count); lixo não-parseável segue no
     * canal mudo histórico (sintaxe não é problema desta porta). K2 respeitado: nenhuma recusa
     * existente é rebatizada — só pontos CRUDOS ganham nome. */
    if (argc > 3) {
      sm_parse_ctx ctx;
      memset(&ctx, 0, sizeof(ctx));
      g_conv_outcome = CONV_OK;
      g_conv_qualifier = nullptr;
      const sm_u16 root = sm_parse(&ctx, argv[0]);
      if (root != (sm_u16)-1) {
        Expression head;
        if (convert(ctx, root, &head) && !head.is_null()) {
          copy_capped("dsolve_arg_count", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        }
      }
    }
    return SYM_OP_INVALID_ARG;
  }
  try {
    auto parse_arg = [&](int index, Expression* target) -> bool {
      sm_err_cat cat = SYM_ERR_NONE;
      return text_to_expr(argv[index], target, &cat);
    };
    bool too_big = false;
    if (*cls == "laplace") {
      /* A facility nao existe na casa (medido por grep em include/ e src/). A recusa faz parte da
       * superficie publica em vez de simulacao: forma valida, capacidade ausente. */
      deq_refuse_qualifier("no_laplace_transform", out);
      return SYM_OP_NOT_SUPPORTED;
    }
    if (*cls == "exact") {
      if (argc < 3) return SYM_OP_INVALID_ARG;
      OdeExactSpec es;
      if (!parse_arg(1, &es.mx) || !parse_arg(2, &es.nx)) return SYM_OP_INVALID_ARG;
      if (argc >= 4 && !parse_arg(3, &es.x_variable)) return SYM_OP_INVALID_ARG;
      if (argc >= 5 && !parse_arg(4, &es.y_variable)) return SYM_OP_INVALID_ARG;
      return deq_publish(ode_solve_exact_differential(es), out, &too_big);
    }
    if (*cls == "homog") {
      OdeHomogeneousSpec hs;
      if (!parse_arg(1, &hs.ratio_function)) return SYM_OP_INVALID_ARG;
      if (argc >= 3 && !parse_arg(2, &hs.variable)) return SYM_OP_INVALID_ARG;
      if (argc >= 4 && !parse_arg(3, &hs.dependent)) return SYM_OP_INVALID_ARG;
      return deq_publish(ode_solve_homogeneous(hs), out, &too_big);
    }
    if (*cls == "bernoulli") {
      if (argc < 4) return SYM_OP_INVALID_ARG;
      OdeBernoulliSpec bs;
      if (!parse_arg(1, &bs.px) || !parse_arg(2, &bs.qx) || !parse_arg(3, &bs.exponent)) {
        return SYM_OP_INVALID_ARG;
      }
      if (argc >= 5 && !parse_arg(4, &bs.variable)) return SYM_OP_INVALID_ARG;
      if (argc >= 6 && !parse_arg(5, &bs.dependent)) return SYM_OP_INVALID_ARG;
      return deq_publish(ode_solve_bernoulli(bs), out, &too_big);
    }
    OdeSpec spec;
    if (*cls == "direct") {
      if (argc < 3) return SYM_OP_INVALID_ARG;
      Expression f, order_expr;
      if (!parse_arg(1, &f) || !parse_arg(2, &order_expr)) return SYM_OP_INVALID_ARG;
      const auto order = order_expr.try_rational();
      if (!order || !order->is_integer()) return SYM_OP_INVALID_ARG;
      if (!order->numerator().fits_long_long()) return SYM_OP_INVALID_ARG;
      spec.kind = OdeClass::DirectIntegrate;
      spec.fx = f;
      spec.order = order->numerator().to_long_long();
      if (argc >= 4 && !parse_arg(3, &spec.variable)) return SYM_OP_INVALID_ARG;
    } else if (*cls == "separable") {
      if (argc < 3) return SYM_OP_INVALID_ARG;
      Expression fx, gy;
      if (!parse_arg(1, &fx) || !parse_arg(2, &gy)) return SYM_OP_INVALID_ARG;
      spec.kind = OdeClass::Separable;
      spec.fx = fx;
      spec.gy = gy;
      if (argc >= 4 && !parse_arg(3, &spec.variable)) return SYM_OP_INVALID_ARG;
    } else if (*cls == "linear") {
      if (argc < 3) return SYM_OP_INVALID_ARG;
      Expression p, q;
      if (!parse_arg(1, &p) || !parse_arg(2, &q)) return SYM_OP_INVALID_ARG;
      spec.kind = OdeClass::FirstOrderLinear;
      spec.px = p;
      spec.qx = q;
      if (argc >= 4 && !parse_arg(3, &spec.variable)) return SYM_OP_INVALID_ARG;
    } else if (*cls == "constcoef") {
      if (argc < 3) return SYM_OP_INVALID_ARG;
      Expression coeffs_list, q;
      if (!parse_arg(1, &coeffs_list) || !parse_arg(2, &q)) return SYM_OP_INVALID_ARG;
      if (!is_list(coeffs_list)) return SYM_OP_INVALID_ARG;
      spec.kind = OdeClass::ConstantCoefficients;
      /* [DSOLVE/UAF] args() devolve o vector POR VALOR: chamar duas vezes cria dois temporários e os
       * iteradores apontavam para heaps diferentes — a mesma armadilha já pinada em audit_polynomial_
       * base_roots e corrigida em b39742f. Copiar uma vez, usar uma vez. */
      const std::vector<Expression> coeff_items = coeffs_list.args();
      spec.coeffs.assign(coeff_items.begin(), coeff_items.end());
      /* [DSOLVE/ORDEM] Medido: sem a ordem DECLARADA o núcleo responde invalid-argument para listas de
       * três coeficientes ([1,0,1]) enquanto aceita [1,1] — ele usa OdeSpec::order, não o tamanho da
       * lista. A ordem é o maior índice de derivada presente, que é exatamente size-1 aqui. */
      spec.order = spec.coeffs.empty() ? 0LL : (long long)spec.coeffs.size() - 1LL;
      spec.qx = q;
      if (argc >= 4 && !parse_arg(3, &spec.variable)) return SYM_OP_INVALID_ARG;
    } else if (*cls == "riccati") {
      /* [DSOLVE/RICCATI] y' = q0+q1·y+q2·y² COM solução particular yp (EDO-010). Aridade FECHADA:
       *   riccati,q0,q1,q2,yp[,x]
       * yp é parte do CONTRATO, não opcional: sem ele a lib declara NotSupported (Riccati genérica
       * vai a Bessel/Airy — fora da casa) e aridade menor cai no canal nomeado de entrada invalida,
       * como toda violação de contrato desta porta. Com yp, a família sai com prova dupla:
       * o hint é auditado por substituição na EDO ORIGINAL e o residuo da família geral é provado
       * de novo (solve_riccati); hint errado ⇒ ResourceLimit honesto, jamais chute.
       * Nota: pela rota de EQUAÇÃO a mesma EDO continua recusando <nonlinear_dependent_term> —
       * classificação automática NÃO adivinha a Riccati nem o hint; a face é a classe declarada. */
      if (argc < 5) return SYM_OP_INVALID_ARG;
      Expression q0, q1, q2, yp;
      if (!parse_arg(1, &q0) || !parse_arg(2, &q1) || !parse_arg(3, &q2) || !parse_arg(4, &yp)) {
        return SYM_OP_INVALID_ARG;
      }
      spec.kind = OdeClass::Riccati;
      spec.coeffs.assign({q0, q1, q2});
      spec.particular = yp;
      if (argc >= 6 && !parse_arg(5, &spec.variable)) return SYM_OP_INVALID_ARG;
    } else {
      /* Classe fora do vocabulario: recusa LISTANDO o vocabulario — a acao correta de quem lê é
       * saber quais formas esta porta aceita, não receber um invalido mudo. */
      std::string known = "classes:direct,separable,linear,constcoef,exact,homog,bernoulli,riccati";
      copy_capped(known, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    return deq_publish(ode_solve_exact(spec), out, &too_big);
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
}

sm_status op_limit(const char* const* argv, int argc, sm_result* out) {
  Expression f, x, at;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  LimitResult r;
  /* [DESIG-REPL/b2-audit] argc 3..4: slot OPCIONAL de direção lateral na convenção Wolfram
   * registrada em limit.hpp ('direcao por cima/por baixo codificada como -1/+1'):
   *   -1 = pela ESQUERDA (x -> a-, FromBelow); +1 = pela DIREITA (x -> a+, FromAbove);
   *    0 = bilateral EXPLÍCITO (idêntico ao argc==3 histórico — goldens intactos).
   * Sem lib-change: Direction{}/LimitPoint já são face pública; a borda só transporte-a. */
  if (argc != 3 && argc != 4) {
    return SYM_OP_INVALID_ARG;
  }
  Direction direction; /* default TwoSided: rota histórica byte-idêntica */
  if (argc == 4) {
    char* endp = NULL;
    long dir = strtol(argv[3], &endp, 10);
    if (endp == argv[3] || *endp != '\0' || dir < -1 || dir > 1) {
      copy_capped("limit_direction_invalid", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    if (dir < 0) {
      direction.kind = DirectionKind::FromBelow;
    } else if (dir > 0) {
      direction.kind = DirectionKind::FromAbove;
    }
  }
  if (!text_to_expr(argv[0], &f, &cat) || !text_to_expr(argv[1], &x, &cat) ||
      !text_to_expr(argv[2], &at, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  try {
    r = limit(f, limit_point(x, at, direction));
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
  out->n_entries = 1;
  copy_capped(std::string(limit_status_name(r.status)), out->qualifier,
              sizeof(out->qualifier), NULL_BOOL());
  {
    sm_status fs = map_failure(r.failure);
    if (fs != SYM_OP_OK) {
      return fs;
    }
  }
  if (!r.resolved()) {
    return SYM_OP_ABSENT; /* ausencia OU DoesNotExist: canal de ausencia fiel */
  }
  out->exact = (r.status == LimitStatus::Exists);
  if (!r.conditions.empty()) {
    std::string conds = format(r.conditions);
    copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  }
  if (!expr_to_text(r.value, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

sm_status op_series(const char* const* argv, int argc, sm_result* out) {
  Expression f, x, at;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (argc != 4) {
    return SYM_OP_INVALID_ARG;
  }
  if (!text_to_expr(argv[0], &f, &cat) || !text_to_expr(argv[1], &x, &cat) ||
      !text_to_expr(argv[2], &at, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  {
    char* endp = NULL;
    long n = strtol(argv[3], &endp, 10);
    if (endp == argv[3] || *endp != '\0' || n < 1) {
      return SYM_OP_INVALID_ARG;
    }
    try {
      SeriesData data = series(f, x, n, at);
      Expression poly = normal_series(data);
      out->n_entries = 1;
      out->exact = true;
      if (poly.is_null()) {
        return SYM_OP_ABSENT;
      }
      if (!expr_to_text(poly, out, &too_big)) {
        return SYM_OP_RESOURCE_LIMIT;
      }
    } catch (...) {
      return SYM_OP_INVALID_ARG;
    }
  }
  return SYM_OP_OK;
}

/* Simplify/expand/factor/together/apart/cancel/trig: fronteira algébrica pura.
 * Onde existe Irmae _report, a recusa ESTRUTURADA ([DES12-F]) vira status tipado
 * e o motivo nomeado vira qualifier — nunca silencio. */
// Shared emission for frontier reports (extracted verbatim from run_frontier_report so every
// existing caller keeps the identical code path; only SYM_OP_APART additionally reuses it).
static sm_status emit_frontier_report(const FrontierReport& rep, sm_result* out) {
  bool too_big = false;
  out->n_entries = 1;
  out->exact = true;
  if (rep.failed()) {
    sm_status fs = map_failure(rep.failure);
    if (rep.reason != nullptr) {
      copy_capped(std::string(rep.reason), out->qualifier, sizeof(out->qualifier),
                  NULL_BOOL());
    }
    return fs; /* .expression sob recusa ecoa a ENTRADA: jamais e resultado */
  }
  if (rep.expression.is_null()) {
    return SYM_OP_ABSENT;
  }
  if (!expr_to_text(rep.expression, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

template <typename Fn>
sm_status run_frontier_report(Fn fn, const char* text_arg, sm_result* out) {
  Expression e;
  sm_err_cat cat = SYM_ERR_NONE;
  FrontierReport rep;
  if (!text_to_expr(text_arg, &e, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  try {
    rep = fn(e);
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
  return emit_frontier_report(rep, out);
}

/* [NUMV/NOME] A ausência de digitização ganha NOME quando a árvore carrega π/e como constantes
 * simbólicas (missão repl-expand item 4: semântica nomeada honesta). MEDIDO (evidence/probe_pi.cpp):
 * n_value(pi,n)/n_value(e,n) devolvem BoundKind::Unknown — contrato de numeric/value.hpp exige
 * AUSÊNCIA fora da aritmética exata em Q; fabricar dígitos nesta borda seria aproximação
 * silenciosa proibida. O nome diz POR QUE não há número, sem afirmar mais do que a lib garante;
 * expressões exatas racionais (numv(1/3), corpus 33) seguem com qualificador vazio — a causa
 * ali é outra (o motor devolve o próprio valor) e não se inventa nome para ela aqui.
 * [TRANSCENDENTES/atualização] op_numeric agora ANTECEDE esta recusa com a digitização DA LIB
 * (transcendental_digits): π/e BRUTOS publicam aproximação rotulada; o nome histórico sobrevive
 * SOMENTE nas formas compostas ([ADIADO] docs/transcendentes_digitados.md §4) e na rota
 * expressão aninhada ('1+numv(pi)', pin em test_universal_expr). */
bool carries_symbolic_constant(const Expression& e) {
  if (e.is_null()) return false;
  if (expr_equal(e, pi()) || expr_equal(e, euler())) return true;
  for (const Expression& child : e.args()) {
    if (carries_symbolic_constant(child)) return true;
  }
  return false;
}

sm_status op_numeric(const char* const* argv, int argc, sm_result* out) {
  Expression e;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  /* [DESIG-REPL/b1-audit] argc 1..2: segundo slot OPCIONAL = dígitos SOLICITADOS
   * (numv(pi,50)); a lib sempre rotulou solicitada-vs-efetiva, então pedir mais do que a
   * máquina representa é honestidade, não erro. <=0/não-inteiro vira recusa nomeada própria
   * da borda (espelho do InvalidDigitsRequest da lib).
   * [SPEC-A4/LN-ALIAS] esta porta serve ALSO 'numeric(e[,N])' — o alias LONGO append-only;
   * numv permanece a forma canônica documentada (mesma porta, mesmo contrato). */
  if (argc < 1 || argc > 2) {
    return SYM_OP_INVALID_ARG;
  }
  long long requested_digits = static_cast<long long>(machine_precision().decimal_digits);
  /* [SPEC-A4/§5-alt-2] procedência VISÍVEL: dígitos explícitos vencem (fonte:explicita); sem
   * eles, o setting da sessão ('precision N') vale e é rotulado (fonte:session) — nunca silêncio;
   * sem nenhum dos dois, o laudo mantém o formato histórico (precisão de trabalho da máquina). */
  const char* digits_fonte = nullptr;
  if (g_precision_setting_digits > 0) {
    requested_digits = g_precision_setting_digits;
    digits_fonte = "session";
  }
  if (argc == 2) {
    char* endp = NULL;
    long long digits = strtoll(argv[1], &endp, 10);
    if (endp == argv[1] || *endp != '\0' || digits < 1) {
      copy_capped("numv_digits_invalid", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    requested_digits = digits;
    digits_fonte = "explicita";
  }
  if (!text_to_expr(argv[0], &e, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  try {
    Expression val = n_evaluate(e);
    out->n_entries = 1;
    /* [P1-a/Lote-2] Trajetória GAUSSIANA genuína: quando o motor real está ausente E a face irmã
     * n_value_complex fecha em Q(i) com parte imaginária NÃO-ZERO, publica o par exato (re/im
     * Rigorous erro zero). Racionais puros seguem pela rota ANTIGA (goldens bit-a-bit: o caso do
     * corpus 33 continua recusando); sem prova segue a ausência tipada de antes — nunca aproximação
     * silenciosa (ausência != palpite). */
    auto gauss = n_value_complex(e, 16);
    const bool gauss_genuino =
        gauss.re.trustworthy() && gauss.im.trustworthy() && !gauss.im.value.is_zero();
    if (gauss_genuino) {
      Expression pub = complex_point_expr(gauss);
      if (!expr_to_text(pub, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
      out->exact = gauss.re.exact() && gauss.im.exact();   // rótulo honesto: Rigorous+erro zero em ambos
      out->approximate = false;
      copy_capped("metodo:trajetoria_exata_qi", out->conditions, sizeof(out->conditions), NULL_BOOL());
      return SYM_OP_OK;
    }
    if (val.is_null()) {
      return SYM_OP_ABSENT;
    }
    if (!is_approximate(val)) {
      /* o motor devolveu a propria entrada: nao houve avaliacao numerica.
       * Rotular como aproximado afirmaria mais do que o motor disse. */
      /* [TRANSCENDENTES] R2 do dono (roadmap passo 3): π/e BRUTOS ganham DIGITIZAÇÃO na lib
       * (transcendental_digits), publicada como aproximação ROTULADA — origin no qualifier (visível)
       * e solicitada-vs-efetiva/arredondamento/cota de erro nas condicoes (§4). A promoção
       * silenciosa para [exato] continua PROIBIDA: exact=false por construção. Compostas
       * (pi*pi, 2*pi…) seguem com a recusa nomeada histórica ([ADIADO] documentado). */
      const TranscendentDigits dig =
          transcendental_digits(val, requested_digits);
      if (dig.available) {
        Expression pub = approximate(Numeric{dig.value});
        char line_prec[96];
        if (digits_fonte != nullptr) {
          std::snprintf(line_prec, sizeof(line_prec),
                        "precisao:solicitada=%lld;fonte:%s;efetiva=%lld",
                        dig.requested_digits, digits_fonte, dig.effective_digits);
        } else {
          std::snprintf(line_prec, sizeof(line_prec), "precisao:solicitada=%lld;efetiva=%lld",
                        dig.requested_digits, dig.effective_digits);
        }
        char line_err[96];
        std::snprintf(line_err, sizeof(line_err), "erro_acotado:max=%.1e", dig.achieved_error);
        const std::string conds = std::string("metodo:") + dig.method + "\n" + line_prec +
                                  "\narredondamento:" + dig.rounding + "\n" + line_err;
        out->n_entries = 1;
        out->approximate = true;   /* ilha Numeric sempre APROXIMADO na apresentacao */
        out->exact = false;        /* REGRA INEGOCIÁVEL (R3): aprox. jamais publica [exato] */
        copy_capped(numeric_origin_name(dig.origin), out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
        if (!expr_to_text(pub, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
        return SYM_OP_OK;
      }
      /* [NUMV-DISTRIB] lote pós-revisão (dono: 'numv(x*y)=numv(x)*numv(y)… propriedades
       * distributivas muito simples'): o AVALIADOR RECURSIVO ESTRUTURAL da lib fecha as COMPOSTAS
       * com π/e como aproximação ROTULADA (promoção composition-wise do passo 3: qualquer folha
       * aproximada torna o resultado aproximado — R3 nos dois sentidos nunca promociona).
       * Aqui só se publica a trilha MachineApproximation; o puro-exato continua na recusa
       * histórica acima (corpus 33: qualificador vazio é OUTRA causa) e o símbolo livre ganha
       * nome próprio (symbol_not_bound — ausência legítima). */
      const NumvEvaluated rec =
          numv_eval(e, requested_digits);
      if (rec.available && rec.origin == NumericOrigin::MachineApproximation) {
        Expression pub = approximate(Numeric{rec.value.to_double().value_or(0.0)});
        char line_prec[96];
        if (digits_fonte != nullptr) {
          std::snprintf(line_prec, sizeof(line_prec),
                        "precisao:solicitada=%lld;fonte:%s;efetiva=%lld",
                        rec.requested_digits, digits_fonte, rec.effective_digits);
        } else {
          std::snprintf(line_prec, sizeof(line_prec), "precisao:solicitada=%lld;efetiva=%lld",
                        rec.requested_digits, rec.effective_digits);
        }
        char line_err[96];
        std::snprintf(line_err, sizeof(line_err), "erro_acotado:max=%.1e", rec.absolute_error_bound);
        const std::string conds = std::string("metodo:") + rec.method + "\n" + line_prec +
                                  "\narredondamento:" + rec.rounding + "\n" + line_err;
        out->n_entries = 1;
        out->approximate = true;   /* ilha Numeric sempre APROXIMADO na apresentacao */
        out->exact = false;        /* REGRA INEGOCIÁVEL (R3): aprox. jamais publica [exato] */
        copy_capped(numeric_origin_name(rec.origin), out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
        if (!expr_to_text(pub, out, &too_big)) return SYM_OP_RESOURCE_LIMIT;
        return SYM_OP_OK;
      }
      if (!rec.available) {
        /* Ausência com CAUSA NOMEADA POR CASO: o resíduo de <transcendent_not_digitized> encolhe
         * ao que é genuinamente não-numérico — função bloqueando árvore com π/e (motivo via
         * fn_name nas condições); símbolo livre/divisão/expoente têm nomes próprios append-only.
         * Demais formas seguem a recusa histórica SEM qualificador (goldens byte-a-byte). */
        if (rec.refusal == NumvRefusal::SymbolNotBound ||
            rec.refusal == NumvRefusal::DivisionByZero ||
            rec.refusal == NumvRefusal::DenominatorNearZero ||
            rec.refusal == NumvRefusal::ExponentBeyondCap ||
            rec.refusal == NumvRefusal::BindingCycle ||
            rec.refusal == NumvRefusal::MagnitudeOutsideDouble ||
            rec.refusal == NumvRefusal::NonIntegerExponent) {
          copy_capped(numv_refusal_name(rec.refusal), out->qualifier, sizeof(out->qualifier),
                      NULL_BOOL());
          return SYM_OP_NOT_SUPPORTED;
        }
        if (rec.refusal == NumvRefusal::FunctionOutsideRoute && carries_symbolic_constant(val) &&
            rec.fn_name != nullptr) {
          /* resíduo REAL do rótulo histórico: transcendente de forma não-numérica (sin(π), exp(π)…) */
          copy_capped("transcendent_not_digitized", out->qualifier, sizeof(out->qualifier),
                      NULL_BOOL());
          const std::string cause = std::string("causa:funcao=") + rec.fn_name;
          copy_capped(cause, out->conditions, sizeof(out->conditions), NULL_BOOL());
          return SYM_OP_NOT_SUPPORTED;
        }
      }
      if (carries_symbolic_constant(val)) {
        /* [NUMV/NOME] π/e simbólicos: a causa tipada viaja no canal qualifier (27+NUL cabe nos 32). */
        copy_capped("transcendent_not_digitized", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      }
      return SYM_OP_NOT_SUPPORTED;
    }
    out->approximate = true; /* ilha Numeric sempre APROXIMADO na apresentacao */
    out->exact = false;
    if (!expr_to_text(val, out, &too_big)) {
      return SYM_OP_RESOURCE_LIMIT;
    }
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
  return SYM_OP_OK;
}

/* ======================= [MISSÃO repl-expand item 2] ilha numérica no REPL ====================
 * Portas finas sobre include/symmath/numeric/*: a PROVA/ausência é sempre da biblioteca; aqui só
 * se transporta entrada e se publica o que o resultado carrega — rótulo de estado follows a regra
 * da casa (exact() Rigorous com erro zero autoriza [exato]; qualquer estimativa fica [aproximado],
 * jamais [exato]). Recusas mapeiam FailureKind para o canal tipado existente + failure_kind_name.
 */

/* Rational do Approximation vira Expressão exata (Integer→rational: sem perda de precisão). */
Expression approx_to_expr(const Approximation& a) {
  return rational(a.value.numerator(), a.value.denominator());
}

/* Raiz complexa como Expressão publicável: parte real + im·i, com poda de parcelas nulas e
 * coeficiente unitário omitido ('i' em vez de '1*i') — identidades de APRESENTAÇÃO puras, mesma
 * disciplina de deq_drop_zero_terms (o valor já foi decidido pelo motor). */
Expression im_factor_expr(const Approximation& im) {
  if (im.exact() && im.value.numerator().fits_long_long()) {
    const long long v = im.value.numerator().to_long_long();
    if (v == 1) return imaginary_unit();
    if (v == -1) return make_mul({number(-1), imaginary_unit()});
    return make_mul({number(v), imaginary_unit()});
  }
  return make_mul({approx_to_expr(im), imaginary_unit()});
}

Expression complex_point_expr(const ComplexApproximation& c) {
  std::vector<Expression> parts;
  const bool re_nula = c.re.value.is_zero() && c.re.error.is_zero();
  const bool im_nula = c.im.value.is_zero() && c.im.error.is_zero();
  if (!re_nula) parts.push_back(approx_to_expr(c.re));
  if (!im_nula) parts.push_back(im_factor_expr(c.im));
  if (parts.empty()) return number(0);
  if (parts.size() == 1u) return parts[0];
  return make_add(parts);
}

/* Rótulo honesto do par complexo: [exato] somente quando AMBOS os componentes são Rigorous com
 * erro zero; qualquer outra coisa é [aproximado] (a ilha numérica é aproximada por contrato —
 * mesma regra do op_numeric). */
bool point_is_exact(const ComplexApproximation& c) {
  return c.re.exact() && c.im.exact();
}

sm_status op_roots(const char* const* argv, int argc, sm_result* out) {
  /* Contrato fechado: roots(polinomio, var). Nada de slot extra nesta fatia. */
  if (argc != 2) return SYM_OP_INVALID_ARG;
  Expression poly, var;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[0], &poly, &cat) || !text_to_expr(argv[1], &var, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  RootsResult r;
  try {
    r = n_roots(poly, var);
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
  const sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    deq_refuse_qualifier(failure_kind_name(r.failure), out);
    return fs;
  }
  if (r.roots.empty()) {
    return SYM_OP_ABSENT; /* nada encontrado sem prova de completude: ausencia honesta */
  }
  /* Linhas de resultado no padrão de op_solve (n_entries + texto '\n'-separado); multiplicidade
   * acima de 1 entra NOMEADA na própria linha — soma das multiplicações == grau é a definição
   * de completude da lib, e quem lê precisa ver a contabilidade. */
  std::string joined;
  bool all_exact = true;
  for (size_t k = 0; k < r.roots.size(); k++) {
    if (k > 0) joined += "\n";
    Expression val = complex_point_expr(r.roots[k]);
    std::size_t need = format_into(val, nullptr, 0);
    std::string piece(need + 1u, '\0');
    format_into(val, piece.data(), piece.size());
    piece.resize(need);
    if (k < r.multiplicities.size() && r.multiplicities[k] > 1) {
      piece += " (mult:" + std::to_string(r.multiplicities[k]) + ")";
    }
    if (joined.size() + piece.size() + 1u > SYM_UI_MAX_TEXT) {
      return SYM_OP_RESOURCE_LIMIT; /* nunca trunca no meio */
    }
    joined += piece;
    if (!point_is_exact(r.roots[k])) all_exact = false;
  }
  out->n_entries = (sm_u16)r.roots.size();
  copy_capped(joined, out->text, sizeof(out->text), &too_big);
  if (too_big) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  out->exact = all_exact;
  out->approximate = !all_exact;
  copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
  /* COMPLETUDE é fato matemático do resultado, não apresentação: viaja nomeada nas condicoes
   * (mesmo canal onde dsolve deposita solucoes_singulares — facts do motor nunca somem). */
  copy_capped(std::string("completude:") + (r.complete ? "completa" : "parcial"),
              out->conditions, sizeof(out->conditions), NULL_BOOL());
  return SYM_OP_OK;
}

sm_status op_find_root(const char* const* argv, int argc, sm_result* out) {
  /* Contrato fechado: find_root(expr, var, inferior, superior). Bordas PRECISAM ser racionais:
   * a prova da bisseção da casa é racional (mudança de sinal nas bordas + continuidade ⇒ cota
   * rigorosa), então borda simbólica/decimal-exótica cai no canal nomeado de entrada inválida —
   * nunca se chuta um intervalo. Forma estilo Wolfram FindRoot[{f,x,a,b}] transportada com a
   * aridade explícita desta porta. */
  if (argc != 4) return SYM_OP_INVALID_ARG;
  Expression f, var, lo_e, hi_e;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[0], &f, &cat) || !text_to_expr(argv[1], &var, &cat) ||
      !text_to_expr(argv[2], &lo_e, &cat) || !text_to_expr(argv[3], &hi_e, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  const auto lo = expand(lo_e).try_rational();
  const auto hi = expand(hi_e).try_rational();
  if (!lo.has_value() || !hi.has_value()) {
    return SYM_OP_INVALID_ARG; /* borda nao-racional: fora do dominio da prova */
  }
  FindRootResult r;
  try {
    r = find_root_bracketed(f, var, *lo, *hi);
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
  const sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    deq_refuse_qualifier(failure_kind_name(r.failure), out);
    return fs;
  }
  if (r.point.empty()) {
    return SYM_OP_ABSENT; /* sem testemunha: ausencia honesta, nunca zero mudo */
  }
  out->n_entries = 1;
  Expression val = complex_point_expr(r.point[0]);
  if (!expr_to_text(val, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  const bool exacto = point_is_exact(r.point[0]);
  out->exact = exacto;
  out->approximate = !exacto;
  copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
  /* O MÉTODO é o porquê da confiança: bisseção racional exige sinal trocado nas bordas e devolve
   * cota RIGOROSA — quem lê precisa saber que esta ilha veio provada (contra as demais rotas
   * estimadas da mesma biblioteca, registradas em numeric/roots.hpp). */
  copy_capped("metodo:bissecao_racional", out->conditions, sizeof(out->conditions), NULL_BOOL());
  return SYM_OP_OK;
}

/* n_sum/n_product compartilham a porta (mesmo resultado NSumResult na lib): 'is_product' só
 * escolhe a fábrica. Contrato fechado: nome(termo|fator, indice, primeira, ultima[, passo]).
 * Honestidade da ilha (numeric/sum.hpp): o MÉTODO usado viaja no qualifier; convergência e
 * avisos viram condicoes NOMEADAS — warnings são dados da lib, nunca texto silencioso. */
sm_status op_n_series(const char* const* argv, int argc, sm_result* out, bool is_product) {
  if (argc < 4 || argc > 5) return SYM_OP_INVALID_ARG;
  Expression term, index, first, last;
  Expression step = number(1);
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[0], &term, &cat) || !text_to_expr(argv[1], &index, &cat) ||
      !text_to_expr(argv[2], &first, &cat) || !text_to_expr(argv[3], &last, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  if (argc == 5 && !text_to_expr(argv[4], &step, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  NSumResult r;
  try {
    r = is_product ? n_product(term, index, first, last, step)
                   : n_sum(term, index, first, last, step);
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
  const sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    deq_refuse_qualifier(failure_kind_name(r.failure), out);
    return fs;
  }
  if (!r.value.trustworthy()) {
    /* ausência tipada do método (Zero mágico do default jamais publicado — DEC-07/F10). */
    copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_ABSENT;
  }
  out->n_entries = 1;
  Expression val = approx_to_expr(r.value);
  if (!expr_to_text(val, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  const bool exacto = r.value.exact();   /* Rigorous com erro zero ⇒ valor EXATO (soma direta) */
  out->exact = exacto;
  out->approximate = !exacto;
  copy_capped(sum_method_name(r.method_used), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
  std::string conds = std::string("convergencia:") +
                      (r.convergence_verified ? "verificada" : "assumida");
  for (const NumericWarning w : r.warnings) {
    conds += "\naviso:";
    conds += numeric_warning_name(w);
  }
  copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  return SYM_OP_OK;
}

/* n_integrate(f,var,a,b): QUADRATURA numérica (NIntegrate da casa). DISTINTA do intg: este
 * comando NÃO exige primitiva elementar — amostra a função e devolve valor±raio. Por contrato
 * (numeric/value.hpp) resultados vindos de método adaptativo são Estimated: aqui o rótulo é
 * SEMPRE [aproximado], jamais [exato]; avisos (singularidade interior etc.) viram condicoes
 * nomeadas — dados da lib, nunca texto silencioso. */
sm_status op_n_integrate(const char* const* argv, int argc, sm_result* out) {
  /* [UIW/G3] CONTRATO DE ARIDADE desta porta (documentado e fechado):
   *   4 -> n_integrate(f,var,lo,hi)                  forma plana LEGADA (byte-a-byte intacta)
   *   k -> n_integrate(f,[v1,l1,h1],...,[vk,lk,hk])  RANGES-LISTA (R1; k-1 faixas, Fubini da lib)
   * Forma malformada no modo ranges ⇒ <n_integrate_range_shape_invalid>. O gate de aridade da
   * sessão entrega 2..9 (f + até 8 faixas = teto declarado pela lib); quem valida é a porta. */
  bool list_mode = argc >= 2 && argv[1][0] == '[';
  if (!list_mode && argc != 4) return SYM_OP_INVALID_ARG;
  if (list_mode && (argc < 2 || argc > 9)) return SYM_OP_INVALID_ARG;
  Expression f, var, lo, hi;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  NIntegrationResult r;
  try {
    if (list_mode) {
      std::vector<IteratedRange> ranges;
      for (int i = 1; i < argc; i++) {
        Expression a;
        if (!text_to_expr(argv[i], &a, &cat) || !is_list(a) || a.args().size() != 3u) {
          copy_capped("n_integrate_range_shape_invalid", out->qualifier, sizeof(out->qualifier),
                      NULL_BOOL());
          return SYM_OP_INVALID_ARG;
        }
        const std::vector<Expression> items = a.args(); /* cópia nomeada: lição FIX-UAF */
        /* [UIW/G3/BORDAS] mesma dobra de bordas da forma-expressão (paridade CMD≡expr): bordas
         * puramente numéricas viram racionais canônicos; dependentes/símbolos intactos. */
        ranges.push_back(IteratedRange{items[0], fold_if_pure_numeric(items[1]),
                                       fold_if_pure_numeric(items[2])});
      }
      if (!text_to_expr(argv[0], &f, &cat)) {
        copy_capped("n_integrate_range_shape_invalid", out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        return SYM_OP_INVALID_ARG;
      }
      r = n_integrate(f, ranges);
    } else {
      if (!text_to_expr(argv[0], &f, &cat) || !text_to_expr(argv[1], &var, &cat) ||
          !text_to_expr(argv[2], &lo, &cat) || !text_to_expr(argv[3], &hi, &cat)) {
        return SYM_OP_INVALID_ARG;
      }
      /* [UIW/G3/BORDAS] paridade com o modo ranges: bordas numéricas dobradas antes da porta
       * (entradas que antes recusavam agora resolvem; goldens existentes byte-a-byte — nenhum usa
       * borda não-reduzida, medição pós-fiação). */
      lo = fold_if_pure_numeric(lo);
      hi = fold_if_pure_numeric(hi);
      r = n_integrate(f, {IteratedRange{var, lo, hi}});
    }
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
  const sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    deq_refuse_qualifier(failure_kind_name(r.failure), out);
    return fs;
  }
  if (!r.value.trustworthy()) {
    copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_ABSENT;
  }
  out->n_entries = 1;
  Expression val = approx_to_expr(r.value);
  if (!expr_to_text(val, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  out->exact = r.value.exact();   /* quadratura adaptativa não é Rigorous por construção; a gate
                                  * existe para o dia em que uma rota exata aparecer */
  out->approximate = !out->exact;
  copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
  std::string conds;
  /* [UIW/G3] WITNESS DA ORIGEM (molde OdeSolution.origin de n_ode / transcendental_digits): todo
   * caminho de n_integrate é AMOSTRAGEM — a origem viaja como DADO visível ('origem:...'), nunca
   * silêncio. Só no modo RANGES-LISTA: a forma plana legada mantém seus goldens byte-a-byte. */
  if (list_mode) {
    conds += "origem:";
    conds += numeric_origin_name(r.origin);
  }
  for (const NumericWarning w : r.warnings) {
    if (!conds.empty()) conds += "\n";
    conds += "aviso:";
    conds += numeric_warning_name(w);
  }
  if (!conds.empty()) {
    copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  }
  return SYM_OP_OK;
}

/* optimize(objetivo,var): mínimo NUMÉRICO (NMinimize da casa). Escopo é fato do resultado e
 * viaja NOMEADO (optimization_scope_name: local|global_attempt) — a própria Wolfram declara que
 * não garante o global, e aqui isso vira dado, não documentação. Por contrato da ilha
 * n_minimize JAMAIS devolve BoundKind::Rigorous (otimalidade por amostragem não se prova):
 * rótulo sempre [aproximado]; o ponto do mínimo vai nas condicoes junto do escopo. */
sm_status op_optimize(const char* const* argv, int argc, sm_result* out) {
  if (argc != 2) return SYM_OP_INVALID_ARG;
  Expression obj, var;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[0], &obj, &cat) || !text_to_expr(argv[1], &var, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  OptimizationResult r;
  try {
    r = n_minimize(obj, {var});
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
  const sm_status fs = map_failure(r.failure);
  if (fs != SYM_OP_OK) {
    deq_refuse_qualifier(failure_kind_name(r.failure), out);
    return fs;
  }
  if (!r.value.trustworthy()) {
    copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_ABSENT;
  }
  out->n_entries = 1;
  Expression val = approx_to_expr(r.value);
  if (!expr_to_text(val, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  out->exact = r.value.exact(); /* contratualmente falso hoje; o gate existe para rotas futuras */
  out->approximate = !out->exact;
  copy_capped(numeric_status_name(r.status), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
  std::string conds = "minimo_em:";
  if (!r.point.empty()) {
    std::size_t need = format_into(complex_point_expr(r.point[0]), nullptr, 0);
    std::string pt(need + 1u, '\0');
    format_into(complex_point_expr(r.point[0]), pt.data(), pt.size());
    pt.resize(need);
    conds += pt;
  } else {
    conds += "nao_localizado";
  }
  conds += "\nescopo:";
  conds += optimization_scope_name(r.scope);
  for (const NumericWarning w : r.warnings) {
    conds += "\naviso:";
    conds += numeric_warning_name(w);
  }
  copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  return SYM_OP_OK;
}

/* [SOLVAL] Porta CMD de at(expr, sol): transporta argv textual para o MESMO núcleo
 * eval_at_core da forma-expressão — comando ≡ expressão por construção, não por conveniência. */
sm_status op_eval_at(const char* const* argv, int argc, sm_result* out) {
  Expression target, sol, result;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (argc != 2 || !text_to_expr(argv[0], &target, &cat) ||
      !text_to_expr(argv[1], &sol, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  const char* why = nullptr;
  if (!eval_at_core(target, sol, &result, &why)) {
    copy_capped(why ? why : "at_refused", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  result = fold_numeric_subtrees(result); /* [REPL-EVAL/FOLD] comando ≡ expressão: mesmo
                                            fold que op_eval aplica à rota EXPRESSÃO */
  out->n_entries = 1;
  out->exact = true;
  if (!expr_to_text(result, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

sm_status op_equivalent(const char* const* argv, int argc, sm_result* out) {
  Expression l, r;
  sm_err_cat cat = SYM_ERR_NONE;
  bool decided = false;
  bool too_big = false;
  if (argc != 2 || !text_to_expr(argv[0], &l, &cat) ||
      !text_to_expr(argv[1], &r, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  try {
    decided = equivalent(l, r);
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
  out->n_entries = 1;
  out->exact = true;
  if (decided) {
    copy_capped("verdadeiro", out->text, sizeof(out->text), NULL_BOOL());
    copy_capped("decidido", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_OK;
  }
  /* [EQ-NAO-PROVADO] `equivalent` devolve false quando NAO PROVA — ausencia de prova
   * nunca e' palpite (contrato da lib, equivalence.hpp). Publicar <decidido> falso para
   * 'x==0' / 'x*x==0' afirmava x != 0 para todo x: errado. So' decide falso quando a
   * diferenca canonicaliza para racional NAO nulo (1==2); caso contrario preserva a
   * equacao nao decidida, como as desigualdades ('1 < 2'). */
  try {
    const Expression diff = simplify(expand(l - r));
    if (const auto rat = diff.try_rational(); rat.has_value() && !rat->is_zero()) {
      copy_capped("falso", out->text, sizeof(out->text), NULL_BOOL());
      copy_capped("decidido", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_OK;
    }
  } catch (...) {
    /* sem prova de diferenca: cai na forma nao decidida abaixo */
  }
  if (!expr_to_text(cond_equal(l, r), out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

/* Publicação comum da face de desigualdades (gap nº6): lista de peças + laudo de método no
 * canal conditions. Espelha a publicação histórica do op_solve (rótulo <complete>, ausência
 * provada com texto dedicado). Define-se AQUI (depois de expr_to_text/copy_capped) para as
 * duas rotas: CMD op_solve e forma-expressão eval_expression_op." */
static void publish_inequality_solution(const InequalitySolution& solution, sm_result* out,
                                        bool* too_big) {
  out->n_entries = 1;
  out->exact = true; /* decisão 100% em Q (ordem canônica) — rótulo fiel */
  copy_capped(solve_status_name(SolveStatus::Complete), out->qualifier, sizeof(out->qualifier),
              NULL_BOOL());
  copy_capped("metodo:amostragem_exata_entre_criticos;criticos:enumeracao_completa_do_solver",
              out->conditions, sizeof(out->conditions), NULL_BOOL());
  if (solution.empty_proven) {
    /* espelho exato da ausência-provada histórica do op_solve (corpus 15/86) */
    copy_capped("sem solucoes (conjunto vazio provado)", out->text, sizeof(out->text),
                NULL_BOOL());
    return;
  }
  expr_to_text(list(solution.pieces), out, too_big);
}

sm_status op_solve(const char* const* argv, int argc, sm_result* out) {
  /* Formas: solve(eq,x) ou solve([eq1,eq2],[x,y]) */
  std::vector<Expression> eqs, unk;
  sm_parse_ctx ctx;
  sm_u16 root;
  bool too_big = false;
  SolutionSet set;
  // [SHC-222 / BATCH-ui-fixes member 3] Extra arguments beyond the documented surfaces
  // (solve(eq,x) or solve([eq...],[x...])) were SILENTLY ignored: parse nothing, publish complete.
  // Aligned with the named-refusal family (DIR-8 lean; the session's "too many arguments in call"
  // diagnostic precedent): refuse upfront through the named invalid-input channel.
  /* [AUDIT-REPL/E1] Recusa de ARIDADE agora sai NOMEADA. Zero literal novo: 'solve_arity' JA
   * existe e ja e publicado pela rota forma-expressao para exatamente este fato (args.size() != 2)
   * — a CONTRACTO documentado em ui/docs/grammar.md e 'solve(eq,x)' / 'solve([eq..],[x..])',
   * aridade 2. Precedente direto da mesma classe: dsolve_arg_count (9d39f87). Antes: argc 3..4
   * chegava cru (medido RED: 'solve(x==y,x,y)' sem <token>). */
  if (argc != 2) {
    copy_capped("solve_arity", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  memset(&ctx, 0, sizeof(ctx));
  root = sm_parse(&ctx, argv[0]);
  if (root == (sm_u16)-1) {
    return SYM_OP_INVALID_ARG;
  }
  {
    Expression head_e;
    if (!convert(ctx, root, &head_e)) {
      return SYM_OP_INVALID_ARG;
    }
    if (is_list(head_e)) {
      auto items = head_e.args();
      eqs.assign(items.begin(), items.end());
    } else {
      eqs.push_back(head_e);
    }
  }
  memset(&ctx, 0, sizeof(ctx));
  root = sm_parse(&ctx, argv[1]);
  if (root == (sm_u16)-1) {
    return SYM_OP_INVALID_ARG;
  }
  {
    Expression head_e;
    if (!convert(ctx, root, &head_e)) {
      return SYM_OP_INVALID_ARG;
    }
    if (is_list(head_e)) {
      auto items = head_e.args();
      unk.assign(items.begin(), items.end());
    } else {
      unk.push_back(head_e);
    }
  }
  if (unk.empty()) {
    return SYM_OP_INVALID_ARG;
  }
  /* [DESIG-REPL/INEQ-FACE] Gate da face de desigualdades (gap nº6 do audit — antes caía em
   * recusa CRUA do motor). Intercepta SOMENTE sistemas com relações PURAS (sem equação ==):
   * sistemas MISTOS [equação, desigualdade] seguem para o motor histórico, que já filtra
   * raízes pela relação (pins corpus 107/127 — '[x^2-2==0, x>0]'→'x=2^(1/2)' permanece). */
  {
    bool saw_pure_relation = false;
    bool saw_equation_or_other = false;
    Expression relation_node;
    for (const Expression& eq : eqs) {
      InequalityConstraint probe;
      if (constraint_from_expression(eq, &probe) && probe.relation != Relation::Equal) {
        saw_pure_relation = true;
        relation_node = eq;
      } else {
        saw_equation_or_other = true;
      }
    }
    if (saw_pure_relation && !saw_equation_or_other) {
      if (eqs.size() != 1u) {
        copy_capped("inequality_system_unsupported", out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      if (unk.size() != 1u) {
        copy_capped("solve_needs_single_variable", out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      InequalitySolution solution;
      const char* why = nullptr;
      if (!solve_inequality_core(relation_node, unk[0], &solution, &why)) {
        copy_capped(why, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
        return SYM_OP_NOT_SUPPORTED;
      }
      bool too_big_pub = false;
      publish_inequality_solution(solution, out, &too_big_pub);
      if (too_big_pub) {
        return SYM_OP_RESOURCE_LIMIT;
      }
      return SYM_OP_OK;
    }
  }
  /* [AUDIT-REPL/E1] Gate de ENTRADA apos a face de desigualdades (que ja saiu por seu proprio
   * literal): se NENHUM membro do sistema e equacao ('=='), o que chegou nao e um problema de
   * resolucao — falta a relacao. Causa append-only 'solve_requires_relation' em vez do canal cru
   * (medido RED: 'solve(x,y)' -> 'recusado: entrada invalida para esta operacao' sem <token>).
   * STATUS preservado: InvalidArgument, exatamente o que a lib ja devolvia por validate_solve_
   * equations — unica diferenca visivel e o token, para nada mudar byte-a-byte alem dele.
   * Evidencia de que a causa e a RELAÇÃO (e nao a multiplicidade de simbolos): 'solve(x==y,x)'
   * resolve normalmente ('x=y'). */
  if (!system_has_equation(eqs)) {
    copy_capped("solve_requires_relation", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  /* [SOLVE-IDENTIDADE] equacao unica provadamente identica (equivalent sob prova:
   * 'x==x', 'x+1==x+1', '2==2') tem solucao TODOS os valores da desconhecida — o
   * motor devolvia <unknown> (ausencia de prova de vazio/nao-vazio). Identidade
   * provada e fato completo: publica 'qualquer valor de <var>' em vez de <unknown>. */
  if (eqs.size() == 1u && unk.size() == 1u && unk[0].type() == NodeType::Symbol) {
    InequalityConstraint identity;
    if (constraint_from_expression(eqs[0], &identity) && identity.relation == Relation::Equal) {
      try {
        if (equivalent(identity.lhs, identity.rhs)) {
          std::size_t need = format_into(unk[0], nullptr, 0);
          std::string var(need + 1u, '\0');
          format_into(unk[0], var.data(), var.size());
          var.resize(need);
          out->n_entries = 1;
          out->exact = true;
          copy_capped("complete", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
          copy_capped(var + ": qualquer valor", out->text, sizeof(out->text), NULL_BOOL());
          return SYM_OP_OK;
        }
      } catch (...) {
        /* sem prova de identidade: segue para o motor */
      }
    }
  }
  try {
    SolveOptions opts; /* Complete por padrao: conjunto completo com condicoes */
    set = solve(eqs, unk, Assumptions(), opts);
  } catch (...) {
    return SYM_OP_INVALID_ARG;
  }
  out->n_entries = 1;
  {
    sm_status fs = map_failure(set.failure);
    if (fs != SYM_OP_OK) {
      /* [SPRINT-0/RECUSAS-CRUAS fiada] o núcleo agora NOMEIA sua recusa estruturada
       * (SolutionSet.refusal, canal tipado append-only): o literal canônico da lib vale mais que
       * o palpite local de 'transcendental' e é publicado quando existe. Medido antes da fiação:
       * 'solve([x*y==1,x+y==3],[x,y])' caía CRUO ('entrada invalida', audit §6.2/b7). */
      if (set.refusal != SolveRefusal::None) {
        copy_capped(solve_refusal_name(set.refusal), out->qualifier, sizeof(out->qualifier),
                    NULL_BOOL());
        return fs;
      }
      /* [SOLVE-NAMED] Recusa genérica ganhando causa quando a FORMA explica o motivo: equação com função
       * transcendental fora das regras algébricas fecha em NotSupported sem dizer nada. Diagnóstico é
       * feito sobre o input (presença de Log/Exp/arco-trig/etc.), nunca sobre resultado inventado. */
      bool transcendental = false;
      for (const Expression& eq : eqs) {
        /* [SOLVE/UAF] mesmo padrão do classificador: args() é temporário, ponteiros não sobrevivem à
         * iteração. Worklist por valor. */
        std::vector<Expression> stack;
        stack.push_back(eq);
        while (!stack.empty()) {
          const Expression node = stack.back();
          stack.pop_back();
          if (node.is_null()) continue;
          if (node.type() == NodeType::Fn) {
            const auto k = node.fn_kind();
            if (k == FnKind::Log || k == FnKind::Exp || k == FnKind::ArcSin || k == FnKind::ArcCos ||
                k == FnKind::ArcTan || k == FnKind::Sinh || k == FnKind::Cosh || k == FnKind::Tanh ||
                k == FnKind::Erf || k == FnKind::Gamma) {
              transcendental = true;
              break;
            }
          }
          const std::vector<Expression> children = node.args();
          for (const Expression& child : children) stack.push_back(child);
        }
        if (transcendental) break;
      }
      if (transcendental) {
        /* 23 bytes: cabe no canal de 32 com NUL sem cortar nenhuma palavra (lição já registrada nesta classe). */
        copy_capped("transcendental_unsolved", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      }
      return fs;
    }
  }
  copy_capped(std::string(solve_status_name(set.status)), out->qualifier,
              sizeof(out->qualifier), NULL_BOOL());
  if (!set.conditions.empty()) {
    std::string conds = format(set.conditions);
    copy_capped(conds, out->conditions, sizeof(out->conditions), NULL_BOOL());
  }
  if (set.proven_empty()) {
    /* Ausencia PROVADA != lista vazia silenciosa: fato declarado pelo motor. Medido antes desta linha:
     * o rótulo saía [estado-desconhecido] ao lado de <complete> "conjunto vazio provado" — a apresentação
     * afirmava ignorância onde o motor entregou PROVA. O flag 'exact' significa "o motor garantiu forma
     * exata fechada", e a prova de que o conjunto é vazio é exatamente isso sobre o conjunto; por isso
     * ele passa a true e o texto continua dizendo O QUE foi provado, nunca "zero soluções" mudo. */
    out->exact = true;
    copy_capped("sem solucoes (conjunto vazio provado)", out->text,
                sizeof(out->text), NULL_BOOL());
    out->n_entries = 1;
    return SYM_OP_OK;
  }
  if (set.solutions.empty()) {
    return SYM_OP_ABSENT; /* nada encontrado sem prova de vazio: ausencia honesta */
  }
  out->exact = (set.status == SolveStatus::Complete);
  {
    std::string joined;
    size_t k;
    for (k = 0; k < set.solutions.size(); k++) {
      if (k > 0) {
        joined += "\n";
      }
      const auto& sol = set.solutions[k];
      size_t j;
      for (j = 0; j < sol.size(); j++) {
        if (j > 0) {
          joined += ", ";
        }
        /* [SOLVE-SIMP] O valor publicado vinha na forma bruta do motor: medido em 'solve(exp(x)==1,x)',
         * que imprmia x=mul(mul(-1,mul(-1,log(1))),pow(1,-1)) — vale 0, mas ninguém lê "x = 0". A camada
         * de simplificação é pública e NÃO decide nada matemático: apenas reescreve a mesma expressão. */
        /* Ausência nunca vira vazio mudo: se a simplificação devolver nó nulo, o valor BRUTO do motor
         * continua sendo publicado (medido: 'solve(exp(x)==1,x)' imprmia "x=" sem nada depois). */
        const Expression simplified = simplify(sol[j].to);
        const Expression to_value = simplified.is_null() ? sol[j].to : simplified;
        const Expression from_value = sol[j].from;
        std::size_t need = format_into(from_value, nullptr, 0);
        std::string a(need + 1u, '\0');
        format_into(sol[j].from, a.data(), a.size());
        a.resize(need);
        joined += a;
        joined += "=";
        need = format_into(to_value, nullptr, 0);
        std::string b(need + 1u, '\0');
        /* Medido: dimensionar o buffer pela forma normalizada e preencher com a BRUTA (ou vice-versa)
         * produzia "x=" vazio em solve(exp(x)==1,x). Uma única expressão alimenta tamanho E conteúdo. */
        format_into(to_value, b.data(), b.size());
        b.resize(need);
        joined += b;
      }
      if (joined.size() + 1u > SYM_UI_MAX_TEXT) {
        return SYM_OP_RESOURCE_LIMIT; /* nunca trunca no meio */
      }
    }
    out->n_entries = (sm_u16)set.solutions.size();
    copy_capped(joined, out->text, sizeof(out->text), &too_big);
    if (too_big) {
      return SYM_OP_RESOURCE_LIMIT;
    }
  }
  return SYM_OP_OK;
}

/* [MAP/APPLY] Resolve o nome de funcao da cabeca no catalogo CONFIRMADO, seguindo as MESMAS
 * regras de convert_fn ('ln' e alias de 'log'). Nome fora do catalogo => FnKind::None: a porta
 * e nomeada pelo chamador (ausencia != palpite; parser de nomes fechados continua unico). */
FnKind map_head_kind(const char* name) {
  FnKind kind = fn_kind_of(std::string_view(name));
  if (kind == FnKind::None && std::strcmp(name, "ln") == 0) {
    kind = FnKind::Log;
  }
  return kind;
}

/* list(a,b,..): cada elemento vira expressao pelo parser do nucleo; o no List e montado pela
 * fabrica da biblioteca (ordem literal = ordem dos argumentos; determinismo preservado). */
sm_status op_list(const char* const* argv, int argc, sm_result* out) {
  if (argc < 1) {
    return SYM_OP_INVALID_ARG;
  }
  std::vector<Expression> items;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  for (int i = 0; i < argc; i++) {
    Expression e;
    if (!text_to_expr(argv[i], &e, &cat)) {
      return SYM_OP_INVALID_ARG;
    }
    items.push_back(e);
  }
  Expression seq = list(items);
  out->n_entries = 1;
  out->exact = true;
  if (!expr_to_text(seq, out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

/* map(f,[e1,..]): Map sobre os ELEMENTOS (M1 medido no oraculo: {f[a],f[b],f[c]}). A funcao
 * e uma do catalogo confirmado aplicada por elemento; recusas nomeadas atravessam pelo canal
 * try_map_list da biblioteca (qualifier carrega o literal canonico — paridade integrate/intg). */
sm_status op_map(const char* const* argv, int argc, sm_result* out) {
  if (argc != 2) {
    return SYM_OP_INVALID_ARG;
  }
  const FnKind kind = map_head_kind(argv[0]);
  if (kind == FnKind::None) {
    /* cabeca fora do catalogo confirmado: recusa NOMEADA propria da borda (o vocabulário
     * canonico da lib nao tem motivo 'head': aqui a porta e a tabela de nomes da sessao). */
    copy_capped("map_head_not_in_catalog", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  Expression seq;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[1], &seq, &cat)) {
    return SYM_OP_INVALID_ARG;
  }
  std::vector<Expression> results;
  FrontierReport report;
  try {
    ExprFunction f = [kind](const Expression& e) { return make_fn(kind, {e}); };
    if (!try_map_list(f, seq, results, report)) {
      if (report.reason != NULL) {
        copy_capped(report.reason, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      }
      return map_failure(report.failure);
    }
  } catch (...) {
    return SYM_OP_INVALID_ARG; /* aridade/etc. validado pelo nuclea: trap = entrada invalida */
  }
  out->n_entries = 1;
  out->exact = true;
  if (!expr_to_text(list(results), out, &too_big)) {
    return SYM_OP_RESOURCE_LIMIT;
  }
  return SYM_OP_OK;
}

/* apply(g,[a1,..]): TROCA DE CABECA (M3 medido: f[a,b,c]). Alvo precisa ser List — a porta
 * espelha o literal canonico da biblioteca (apply_fn_target_not_a_list). Cabeca do catalogo
 * respeita a aridade validada pelo nuclea (make_fn); identificador-as vira custom_function —
 * identidade viaja no no, colisoes com o catalogo seguem recusadas pelo gate da fabrica. */
sm_status op_apply(const char* const* argv, int argc, sm_result* out) {
  if (argc != 2) {
    return SYM_OP_INVALID_ARG;
  }
  Expression args;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[1], &args, &cat) || !is_list(args)) {
    copy_capped("apply_fn_target_not_a_list", out->qualifier, sizeof(out->qualifier),
                NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  const std::vector<Expression> elems = args.args();
  try {
    Expression applied;
    const FnKind kind = map_head_kind(argv[0]);
    if (kind != FnKind::None) {
      applied = make_fn(kind, elems); /* aridade POR ESPECIE validada pelo nuclea */
    } else {
      applied = custom_function(Identifier(argv[0]), elems);
    }
    if (applied.is_null()) {
      return SYM_OP_ABSENT;
    }
    out->n_entries = 1;
    out->exact = true;
    if (!expr_to_text(applied, out, &too_big)) {
      return SYM_OP_RESOURCE_LIMIT;
    }
  } catch (...) {
    return SYM_OP_INVALID_ARG; /* colisão de nome / aridade: recusa nomeada da fabrica */
  }
  return SYM_OP_OK;
}

bool has_free_symbol_other_than(const Expression& e, const Identifier& var) {
  if (e.is_null()) return false;
  switch (e.type()) {
    case NodeType::Add:
    case NodeType::Mul:
    case NodeType::Pow:
    case NodeType::Fn: {
      for (const Expression& child : e.args()) {
        if (has_free_symbol_other_than(child, var)) return true;
      }
      return false;
    }
    case NodeType::Symbol:
      return e.symbol_identity() != var;
    default:
      return false;
  }
}


/* ===================== [SPRINT-1/F3 PLOT-FACE] amostragem da face-ploto =====================
 * SYM_OP_SAMPLE(expr, var, xv): avalia a expressao em UM ponto e publica a aproximação decimal
 * fixa (rotulada approximate na apresentacao). A COLETA das amostras e o DESENHO da grade vivem
 * na sessao/ui (plot.c) — ZERO ROM nova na lib: este avaliador percorre a AST publica existente.
 * Recusas NOMEADAS append-only no canal qualifier:
 *   sample_arity / sample_expr_syntax / sample_point_invalid  — contrato da porta;
 *   symbol_not_bound         — simbolo livre alem de 'var' (mesma disciplina do numv);
 *   plot_constant_not_supported — 'i' e afins: face real, sem parte imaginaria;
 *   plot_form_unsupported    — no fora da rota numerica desta porta (List, derivadas...);
 *   sample_not_finite        — o PONTO nao tem valor publicavel (polo, log<=0, overflow):
 *                              ausencia de ponto, e a sessao publica celula '?' NUNCA linha. */
bool plot_form_check(const Expression& e, const Identifier& var) {
  if (e.is_null()) return false;
  switch (e.type()) {
    case NodeType::Rational:
      return true;
    case NodeType::Add:
    case NodeType::Mul:
    case NodeType::Pow: {
      for (const Expression& child : e.args()) {
        if (!plot_form_check(child, var)) return false;
      }
      return true;
    }
    case NodeType::Fn: {
      const FnKind kind = e.fn_kind();
      switch (kind) {
        case FnKind::Sin: case FnKind::Cos: case FnKind::Tan:
        case FnKind::ArcSin: case FnKind::ArcCos: case FnKind::ArcTan:
        case FnKind::Sinh: case FnKind::Cosh: case FnKind::Tanh:
        case FnKind::Exp: case FnKind::Log: case FnKind::Abs:
        case FnKind::Floor: case FnKind::Sign: case FnKind::Erf:
          break;
        default:
          return false;
      }
      for (const Expression& child : e.args()) {
        if (!plot_form_check(child, var)) return false;
      }
      return true;
    }
    case NodeType::Symbol:
      return e.symbol_identity() == var;   /* outro simbolo = recusa nomeada na chamada */
    case NodeType::Constant:
      return is_constant_named(e, "pi") || is_constant_named(e, "e");
    case NodeType::Extended:
      return true;   /* +-inf/indeterminado avaliam como ausencia de ponto (celula '?') */
    default:
      return false;
  }
}

std::optional<double> plot_eval(const Expression& e, const Identifier& var, double x_value) {
  if (e.is_null()) return std::nullopt;
  switch (e.type()) {
    case NodeType::Rational: {
      const auto rat = e.try_rational();
      if (!rat || !rat->numerator().fits_long_long() || !rat->denominator().fits_long_long()) {
        return std::nullopt;
      }
      return static_cast<double>(rat->numerator().to_long_long()) /
             static_cast<double>(rat->denominator().to_long_long());
    }
    case NodeType::Symbol:
      return e.symbol_identity() == var ? std::optional<double>(x_value) : std::nullopt;
    case NodeType::Constant:
      if (is_constant_named(e, "pi")) return std::optional<double>(3.14159265358979323846);
      if (is_constant_named(e, "e")) return std::optional<double>(2.71828182845904523536);
      return std::nullopt;
    case NodeType::Extended:
      return std::nullopt;   /* ausencia de ponto: a sessao publica '?' na celula */
    case NodeType::Add:
    case NodeType::Mul: {
      double acc = (e.type() == NodeType::Add) ? 0.0 : 1.0;
      for (const Expression& child : e.args()) {
        const auto v = plot_eval(child, var, x_value);
        if (!v) return std::nullopt;
        acc = (e.type() == NodeType::Add) ? acc + *v : acc * *v;
      }
      return acc;
    }
    case NodeType::Pow: {
      const std::vector<Expression> parts = e.args();
      if (parts.size() != 2u) return std::nullopt;
      const auto base = plot_eval(parts[0], var, x_value);
      const auto expo = plot_eval(parts[1], var, x_value);
      if (!base || !expo) return std::nullopt;
      return std::pow(*base, *expo);
    }
    case NodeType::Fn: {
      const std::vector<Expression> args = e.args();
      if (args.size() != 1u) return std::nullopt;
      const auto v = plot_eval(args[0], var, x_value);
      if (!v) return std::nullopt;
      switch (e.fn_kind()) {
        case FnKind::Sin: return std::sin(*v);
        case FnKind::Cos: return std::cos(*v);
        case FnKind::Tan: return std::tan(*v);
        case FnKind::ArcSin: return (*v >= -1.0 && *v <= 1.0) ? std::optional<double>(std::asin(*v)) : std::nullopt;
        case FnKind::ArcCos: return (*v >= -1.0 && *v <= 1.0) ? std::optional<double>(std::acos(*v)) : std::nullopt;
        case FnKind::ArcTan: return std::atan(*v);
        case FnKind::Sinh: return std::sinh(*v);
        case FnKind::Cosh: return std::cosh(*v);
        case FnKind::Tanh: return std::tanh(*v);
        case FnKind::Exp: return std::exp(*v);
        case FnKind::Log: return (*v > 0.0) ? std::optional<double>(std::log(*v)) : std::nullopt;
        case FnKind::Abs: return std::fabs(*v);
        case FnKind::Floor: return std::floor(*v);
        case FnKind::Sign: return (*v > 0.0) ? 1.0 : ((*v < 0.0) ? -1.0 : 0.0);
        case FnKind::Erf: return std::erf(*v);
        default: return std::nullopt;
      }
    }
    default:
      return std::nullopt;
  }
}

sm_status op_sample(const char* const* argv, int argc, sm_result* out) {
  if (argc != 3 || argv == nullptr) {
    copy_capped(std::string("sample_arity"), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  Expression expr;
  sm_err_cat cat = SYM_ERR_NONE;
  bool too_big = false;
  if (!text_to_expr(argv[0], &expr, &cat) || expr.is_null()) {
    copy_capped(std::string("sample_expr_syntax"), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  const Identifier var(argv[1]);
  char* endp = nullptr;
  const double x_value = std::strtod(argv[2], &endp);
  if (endp == argv[2] || *endp != '\0' || !std::isfinite(x_value)) {
    copy_capped(std::string("sample_point_invalid"), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
  try {
    if (!plot_form_check(expr, var)) {
      /* causa tipada por caso: simbolo livre vs forma fora da rota (mensagens distintas) */
      const char* why = "plot_form_unsupported";
      if (has_free_symbol_other_than(expr, var)) why = "symbol_not_bound";
      copy_capped(std::string(why), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    const std::optional<double> value = plot_eval(expr, var, x_value);
    if (!value || !std::isfinite(*value)) {
      copy_capped(std::string("sample_not_finite"), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
      return SYM_OP_INVALID_ARG;
    }
    std::snprintf(out->text, sizeof(out->text), "%.6f", *value);
    out->n_entries = 1;
    out->exact = false;
    out->approximate = true;   /* rotulo honesto: a ilha dupla nunca diz 'exato' */
    (void)too_big;
    return SYM_OP_OK;
  } catch (...) {
    copy_capped(std::string("sample_trap"), out->qualifier, sizeof(out->qualifier), NULL_BOOL());
    return SYM_OP_INVALID_ARG;
  }
}


sm_status dispatch(void* user, sm_op op, const char* const* argv, int argc,
                   sm_result* out) {
  (void)user;
  if (out == NULL) {
    return SYM_OP_OK;
  }
  // [UIF-F2 / BATCH-ui-followups member 2] Uniform entry guard: eight frontier doors
  // (simplify, expand, factor, together, apart, cancel, trig_expand, trig_reduce) dereference
  // argv[0] before any arity check, so a direct engine call with argc=0/argv=NULL segfaulted. The
  // session door never produced this shape, but the public entry point exists; every affected door
  // now refuses through the named invalid-input channel BEFORE any argv access (same convention
  // family as SHC-221/SHC-222). Ops that already validated internally keep identical behavior.
  if (argc < 1 || argv == NULL) {
    return SYM_OP_INVALID_ARG;
  }
  memset(out, 0, sizeof(*out));
  out->n_entries = 1;
  switch (op) {
    case SYM_OP_EVAL: return op_eval(argv, argc, out);
    case SYM_OP_SAMPLE: return op_sample(argv, argc, out);
    case SYM_OP_DIFF: return op_diff(argv, argc, out);
    case SYM_OP_INTEGRATE: return op_integrate(argv, argc, out);
    case SYM_OP_LIMIT: return op_limit(argv, argc, out);
    case SYM_OP_SERIES: return op_series(argv, argc, out);
    case SYM_OP_SIMPLIFY:
      return run_frontier_report<>([](const Expression& e) { return simplify_report(e); },
                                   argv[0], out);
    case SYM_OP_EXPAND: {
      try {
        Expression e;
        sm_err_cat cat = SYM_ERR_NONE;
        bool big = false;
        if (!text_to_expr(argv[0], &e, &cat)) {
          return SYM_OP_INVALID_ARG;
        }
        out->exact = true;
        Expression r = expand(e);
        if (r.is_null()) {
          return SYM_OP_ABSENT;
        }
        if (!expr_to_text(r, out, &big)) {
          return SYM_OP_RESOURCE_LIMIT;
        }
        return SYM_OP_OK;
      } catch (...) {
        return SYM_OP_INVALID_ARG;
      }
    }
    case SYM_OP_FACTOR:
      // [SHC-226 / BATCH-ui-seam-fixes member 1] The factor door now routes through the PUBLIC
      // factor_report sibling (SHC-195) instead of pure factor(): interrupted scans and domain
      // refusals reach the user as typed statuses with named reasons via the SAME emission helper
      // extracted for SHC-223 (that extraction was built for exactly this moment). The report's
      // expression echoes the INPUT under refusal and is never published as an outcome.
      return run_frontier_report<>(
          [](const Expression& e) { return factor_report(e); }, argv[0], out);
    case SYM_OP_TOGETHER:
      return run_frontier_report<>(
          [](const Expression& e) { return together_report(e); }, argv[0], out);
    case SYM_OP_APART: {
      // [SHC-223 / BATCH-ui-fixes member 2] apart(e[,x]): the second variable is advertised by
      // grammar.md and the CMD table but was silently dropped; the library's two-argument overload
      // (apart_report(expr, var), rational.hpp) existed unwired. Wiring the documented behavior is
      // the honest direction; shapes the overload refuses keep their named absence channel (DIR-8:
      // no lib capacity expansion in this batch).
      Expression apart_e, apart_v;
      sm_err_cat apart_cat = SYM_ERR_NONE;
      if (!text_to_expr(argv[0], &apart_e, &apart_cat)) {
        return SYM_OP_INVALID_ARG;
      }
      FrontierReport apart_rep;
      try {
        if (argc >= 2 && !text_to_expr(argv[1], &apart_v, &apart_cat)) {
          // [UIF-F1 / BATCH-ui-followups member 1] An UNPARSEABLE slot-2 is a documented refusal,
          // not a silent downgrade to the one-argument form: the verdict's faces (apart(e, 3+),
          // apart(e, @@)) previously fell back and published OK. Named invalid-input refusal, same
          // channel family and diagnostic style as SHC-222; parseable slots keep their exact paths.
          return SYM_OP_INVALID_ARG;
        }
        apart_rep = argc >= 2 ? apart_report(apart_e, apart_v) : apart_report(apart_e);
      } catch (...) {
        return SYM_OP_INVALID_ARG;
      }
      return emit_frontier_report(apart_rep, out);
    }
    case SYM_OP_CANCEL:
      return run_frontier_report<>(
          [](const Expression& e) { return cancel_report(e); }, argv[0], out);
    case SYM_OP_NUMERIC: return op_numeric(argv, argc, out);
    case SYM_OP_EQUIVALENT: return op_equivalent(argv, argc, out);
    case SYM_OP_SOLVE: return op_solve(argv, argc, out);
    case SYM_OP_DEQ: return op_deq(argv, argc, out);
    case SYM_OP_LIST: return op_list(argv, argc, out);
    case SYM_OP_MAP: return op_map(argv, argc, out);
    case SYM_OP_APPLY: return op_apply(argv, argc, out);
    case SYM_OP_ROOTS: return op_roots(argv, argc, out);
    case SYM_OP_FIND_ROOT: return op_find_root(argv, argc, out);
    case SYM_OP_N_SUM: return op_n_series(argv, argc, out, false);
    case SYM_OP_N_PRODUCT: return op_n_series(argv, argc, out, true);
    case SYM_OP_N_INTEGRATE: return op_n_integrate(argv, argc, out);
    case SYM_OP_OPTIMIZE: return op_optimize(argv, argc, out);
    case SYM_OP_EVAL_AT: return op_eval_at(argv, argc, out);
    case SYM_OP_TRIG_EXPAND: {
      try {
        Expression e;
        sm_err_cat cat = SYM_ERR_NONE;
        bool big = false;
        if (!text_to_expr(argv[0], &e, &cat)) {
          return SYM_OP_INVALID_ARG;
        }
        out->exact = true;
        Expression r = trig_expand(e);
        if (r.is_null()) {
          return SYM_OP_ABSENT;
        }
        if (!expr_to_text(r, out, &big)) {
          return SYM_OP_RESOURCE_LIMIT;
        }
        return SYM_OP_OK;
      } catch (...) {
        return SYM_OP_INVALID_ARG;
      }
    }
    case SYM_OP_TRIG_REDUCE: {
      try {
        Expression e;
        sm_err_cat cat = SYM_ERR_NONE;
        bool big = false;
        if (!text_to_expr(argv[0], &e, &cat)) {
          return SYM_OP_INVALID_ARG;
        }
        out->exact = true;
        Expression r = trig_reduce(e);
        if (r.is_null()) {
          return SYM_OP_ABSENT;
        }
        if (!expr_to_text(r, out, &big)) {
          return SYM_OP_RESOURCE_LIMIT;
        }
        return SYM_OP_OK;
      } catch (...) {
        return SYM_OP_INVALID_ARG;
      }
    }
    case SYM_OP_DECLARE_FN:
      return op_declare_fn(argv, argc, out); /* [DECL-FIRST] registro de declarações */
    case SYM_OP_SET_PRECISION: {
      /* [SPEC-A4/§5-alt-2] Setting de precisão da sessão (molde do transporte SYM_OP_DECLARE_FN:
       * a sessão notifica, o motor guarda). 'off' limpa; inteiro >=1 configura. A validação dura
       * é da borda numv (que rotula fonte:session|explicita); aqui só se guardava o dado. */
      if (argc != 1) return SYM_OP_INVALID_ARG;
      if (strcmp(argv[0], "off") == 0) {
        g_precision_setting_digits = 0;
        return SYM_OP_OK;
      }
      char* endp = NULL;
      const long long digits = strtoll(argv[0], &endp, 10);
      if (endp == argv[0] || *endp != '\0' || digits < 1) {
        return SYM_OP_INVALID_ARG;
      }
      g_precision_setting_digits = digits;
      return SYM_OP_OK;
    }
    default:
      return SYM_OP_NOT_SUPPORTED; /* operacao fora do contrato: nunca palpite */
  }
}

}  // namespace

extern "C" void symmath_engine_init(sm_engine* eng) {
  eng->user = NULL;             /* stateless: sem heap, sem destroy */
  eng->invoke = dispatch;
  eng->destroy = NULL;
}

/* [REPL-UNIVERSAL] Tabela EXPORTADA das ops-de-expressao registradas no tradutor: o guard
 * anti-regressao (test_universal_expr) percorre comando(session.c) × catalogo(parser.c) × tabela
 * daqui e cobra paridade nome-a-nome — a direcao do dono vira lei mecanica da casa. A tabela e
 * FECHADA: so le; espelhar catalog_fns do parser (drift visível pelo guard, nunca silencioso). */
extern "C" unsigned smu_expr_op_count(void);
extern "C" const char* smu_expr_op_name(unsigned i);
namespace {
const char* const kExportedExprOps[] = {"diff", "intg", "lim", "series", "solve", "at",
                                        "simplify", "expand", "factor", "together", "apart",
                                        "cancel", "texp", "treduce", "numv",
                                        /* [SPEC-A4/LN-ALIAS] alias longo append-only de numv */
                                        "numeric", "substitute",
                                        "roots", "find_root", "n_sum", "n_product",
                                        "n_integrate", "optimize"};
}  // namespace
unsigned smu_expr_op_count(void) {
  return static_cast<unsigned>(sizeof(kExportedExprOps) / sizeof(kExportedExprOps[0]));
}
const char* smu_expr_op_name(unsigned i) {
  return i < smu_expr_op_count() ? kExportedExprOps[i] : nullptr;
}
