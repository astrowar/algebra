/* render_linear.c - modo linear: UMA linha, parenteses minimos corretos pela
 * precedencia, sem ambiguedade de reanalise. Ver docs/grammar.md §Renderização.
 *
 * Precedencias internas: ADD=1 MUL/DIV=2 NEG=3 POW=4 ATOMO(NUM/SYM/FN/LIST/EQ)=5.
 * Todo parentesis e decidido pelo despachador render_node(idx, req): um filho e
 * gravado sem parenteses sse sua precedencia >= req exigido pela posicao.
 * Regras por posicao (todas testadas em tests/test_render.c):
 *   ADD: esq req1 (cadeia esquerda achata - igual por asociatividade, ver docs);
 *        dir: filho NEG vira sinal '-' com operando req4; demais filhos req2.
 *   MUL: esq req2 (cadeia preservada); dir req3 (DIV/ADD ganham parenteses).
 *   DIV: esq req2; dir req3  =>  a/(b*c), a/(b/c) com parenteses obrigatorios.
 *   POW: base req5 (so atomos sem parenteses; (a/b)^2 preservado); expoente req4.
 *   NEG: '-' + operando req4  =>  -(x+1) com parenteses, -x^2 sem (-x^2 = -(x^2)).
 *   FN/LIST/EQ: conteudo req1 separado por ',' / '=='.
 */
#include "sym/render.h"
#include "sym/util.h"

enum { PR_ADD = 1, PR_MUL = 2, PR_NEG = 3, PR_POW = 4, PR_ATOM = 5 };

static unsigned node_prec(sm_u16 kind) {
  switch (kind) {
    case SYM_N_ADD: return PR_ADD;
    case SYM_N_MUL:
    case SYM_N_DIV: return PR_MUL;
    case SYM_N_NEG: return PR_NEG;
    case SYM_N_POW: return PR_POW;
    default: return PR_ATOM; /* NUM SYM FN LIST EQ */
  }
}

static void render_node(const sm_parse_ctx* ctx, sm_u16 idx, unsigned req, sm_buf* out);

static sm_u16 kid(const sm_parse_ctx* ctx, sm_u16 idx, unsigned i) {
  return ctx->kids[ctx->nodes[idx].kids_off + i];
}

static void render_atom_text(const sm_parse_ctx* ctx, sm_u16 idx, sm_buf* out) {
  const sm_node* nd = &ctx->nodes[idx];
  unsigned i;
  for (i = 0; i < nd->text_len; i++) {
    sm_buf_ch(out, ctx->src[nd->text_off + i]);
  }
}

static void render_args(const sm_parse_ctx* ctx, sm_u16 idx, sm_buf* out,
                        const char* sep) {
  const sm_node* nd = &ctx->nodes[idx];
  unsigned i;
  for (i = 0; i < nd->n_kids; i++) {
    if (i > 0) {
      sm_buf_puts(out, sep);
    }
    render_node(ctx, kid(ctx, idx, i), 1u, out);
  }
}

static void r_add(const sm_parse_ctx* ctx, sm_u16 idx, sm_buf* out) {
  sm_u16 l = kid(ctx, idx, 0);
  sm_u16 r = kid(ctx, idx, 1);
  render_node(ctx, l, PR_ADD, out);
  if (ctx->nodes[r].kind == SYM_N_NEG) {
    sm_buf_ch(out, '-');
    render_node(ctx, kid(ctx, r, 0), PR_POW, out); /* operando req4 */
  } else {
    sm_buf_ch(out, '+');
    render_node(ctx, r, PR_MUL, out); /* req2: ADD a direita ganha () */
  }
}

static void r_binop(const sm_parse_ctx* ctx, sm_u16 idx, char op, unsigned rreq,
                    sm_buf* out) {
  render_node(ctx, kid(ctx, idx, 0), PR_MUL, out); /* esq req2 */
  sm_buf_ch(out, op);
  render_node(ctx, kid(ctx, idx, 1), rreq, out);
}

static void render_node(const sm_parse_ctx* ctx, sm_u16 idx, unsigned req, sm_buf* out) {
  const sm_node* nd = &ctx->nodes[idx];
  bool paren = node_prec(nd->kind) < req;
  if (paren) {
    sm_buf_ch(out, '(');
  }
  switch (nd->kind) {
    case SYM_N_NUM:
    case SYM_N_SYM:
      render_atom_text(ctx, idx, out);
      break;
    case SYM_N_FN:
      render_atom_text(ctx, idx, out);
      sm_buf_ch(out, '(');
      render_args(ctx, idx, out, ",");
      sm_buf_ch(out, ')');
      break;
    case SYM_N_LIST:
      sm_buf_ch(out, '[');
      render_args(ctx, idx, out, ",");
      sm_buf_ch(out, ']');
      break;
    case SYM_N_EQ:
      render_node(ctx, kid(ctx, idx, 0), PR_ADD, out);
      sm_buf_puts(out, "==");
      render_node(ctx, kid(ctx, idx, 1), PR_ADD, out);
      break;
    /* [DESIG-FASE1/spec §1] Desigualdades: mesma disciplina do EQ (filhos em PR_ADD, operador
     * impresso uma única vez) — o roundtrip reparseia pelo nível cmp da gramática. */
    case SYM_N_LT:
    case SYM_N_GT:
    case SYM_N_LE:
    case SYM_N_GE: {
      static const char* const k_ops[] = {"<", ">", "<=", ">="};
      render_node(ctx, kid(ctx, idx, 0), PR_ADD, out);
      sm_buf_puts(out, k_ops[nd->kind - SYM_N_LT]);
      render_node(ctx, kid(ctx, idx, 1), PR_ADD, out);
      break;
    }
    case SYM_N_ADD:
      r_add(ctx, idx, out);
      break;
    case SYM_N_MUL:
      r_binop(ctx, idx, '*', PR_MUL + 1u, out); /* dir req3 */
      break;
    case SYM_N_DIV:
      r_binop(ctx, idx, '/', PR_MUL + 1u, out); /* dir req3 */
      break;
    case SYM_N_POW:
      render_node(ctx, kid(ctx, idx, 0), PR_ATOM, out); /* base: so atomo limpo */
      sm_buf_ch(out, '^');
      render_node(ctx, kid(ctx, idx, 1), PR_POW, out); /* expoente req4, direita */
      break;
    case SYM_N_NEG:
      sm_buf_ch(out, '-');
      render_node(ctx, kid(ctx, idx, 0), PR_POW, out); /* operando req4 */
      break;
    case SYM_N_FACT: /* [FACT] postfix: operando atômico + '!' (3!^2, (x^2)! via parênteses) */
      render_node(ctx, kid(ctx, idx, 0), PR_ATOM, out);
      sm_buf_ch(out, '!');
      break;
    default:
      break;
  }
  if (paren) {
    sm_buf_ch(out, ')');
  }
}

size_t sm_render_linear(const sm_parse_ctx* ctx, sm_u16 root, char* buf, size_t cap) {
  sm_buf m;
  size_t needed;
  if (root == (sm_u16)-1 || ctx == NULL) {
    if (buf != NULL && cap > 0) {
      buf[0] = '\0';
    }
    return 0;
  }
  sm_buf_init(&m, NULL, (size_t)-1); /* modo medida: conta sem escrever */
  render_node(ctx, root, PR_ADD, &m);
  needed = m.len;
  if (buf != NULL && cap >= needed + 1u) {
    sm_buf w;
    sm_buf_init(&w, buf, cap);
    render_node(ctx, root, PR_ADD, &w);
    buf[needed] = '\0';
  }
  return needed;
}