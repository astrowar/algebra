/* render_result.c - bloco de apresentacao de UM resultado do motor.
 *
 * Regras inviolaveis (ver briefing e docs):
 *   - o estado e SEMPRE rotulado: exato / aproximado / parcial / desconhecido;
 *     aproximado nunca aparece sem rotulo e nunca como exato;
 *   - ausencia matematica (SYM_OP_ABSENT) aparece como ausencia nomeada, nunca
 *     como "0" ou string vazia;
 *   - recusas do motor falam apenas o que o motor disse (categoria tipada),
 *     sem texto que afirme mais do que o motor garantiu;
 *   - condicoes/hipoteses do motor sao SEMPRE impressas quando presentes.
 * Formato ASCII puro; contrato de buffer: devolve bytes necessarios sem NUL;
 * escreve NUL-terminado somente se cap >= necessario + 1 (chamou com cap insuficiente
 * => nada escrito, tamanho real devolvido).
 */
#include "sym/render.h"
#include "sym/util.h"

static void emit(sm_buf* out, sm_status st, const sm_result* res) {
  switch (st) {
    case SYM_OP_OK: {
      bool multi = res->n_entries > 1;
      unsigned i;
      unsigned start = 0;
      unsigned seen = 0;
      const char* p;
      if (res->approximate) {
        sm_buf_puts(out, "[aproximado] ");
      } else if (res->exact) {
        sm_buf_puts(out, "[exato] ");
      } else {
        sm_buf_puts(out, "[estado-desconhecido] ");
      }
      if (res->qualifier[0] != '\0') {
        sm_buf_puts(out, "<");
        sm_buf_puts(out, res->qualifier);
        sm_buf_puts(out, "> ");
      }
      if (!multi) {
        sm_buf_puts(out, res->text);
        sm_buf_ch(out, '\n');
      } else {
        sm_buf_puts(out, "resultados:\n");
        p = res->text;
        for (i = 0; i < SYM_UI_MAX_TEXT && seen < res->n_entries; i++) {
          size_t plen = 0;
          while (p[start + plen] != '\0' && p[start + plen] != '\n') {
            plen++;
          }
          sm_buf_int(out, (long)(seen + 1));
          sm_buf_puts(out, ") ");
          {
            unsigned j;
            for (j = 0; j < plen; j++) {
              sm_buf_ch(out, p[start + j]);
            }
          }
          sm_buf_ch(out, '\n');
          seen++;
          if (p[start + plen] == '\0') {
            break;
          }
          start += plen + 1;
        }
      }
      if (res->conditions[0] != '\0') {
        sm_buf_puts(out, "condicoes:\n");
        p = res->conditions;
        i = 0;
        while (p[i] != '\0' && i < SYM_UI_MAX_TEXT) {
          if (p[i] == '\n') {
            sm_buf_ch(out, '\n');
            sm_buf_puts(out, "  ");
          } else {
            sm_buf_ch(out, p[i]);
          }
          i++;
        }
        if (i > 0 && p[i - 1u] != '\n') {
          sm_buf_ch(out, '\n');
        }
      }
      break;
    }
    case SYM_OP_ABSENT: {
      sm_buf_puts(out, "ausente: o motor nao produziu resultado matematico");
      if (res->qualifier[0] != '\0') {
        sm_buf_puts(out, " <");
        sm_buf_puts(out, res->qualifier);
        sm_buf_puts(out, ">");
      }
      sm_buf_ch(out, '\n');
      break;
    }
    case SYM_OP_NOT_SUPPORTED:
      sm_buf_puts(out, "recusado: operacao nao suportada pelo motor\n");
      break;
    case SYM_OP_INVALID_ARG:
      sm_buf_puts(out, "recusado: entrada invalida para esta operacao\n");
      break;
    case SYM_OP_RESOURCE_LIMIT:
      sm_buf_puts(out, "parcial: limite de recurso do motor atingido "
                       "(resultado nao garantido)\n");
      break;
    default:
      sm_buf_puts(out, "falha estrutural na camada de interface\n");
      break;
  }
}

size_t sm_render_result(char* buf, size_t cap, sm_status st, const sm_result* res) {
  sm_buf m;
  size_t needed;
  if (res == NULL) {
    sm_status dummy = st;
    static const sm_result empty = { "", "", "", false, false, 1 };
    res = &empty;
    st = dummy;
  }
  sm_buf_init(&m, NULL, (size_t)-1);
  emit(&m, st, res);
  needed = m.len;
  if (buf != NULL && cap >= needed + 1u) {
    sm_buf w;
    sm_buf_init(&w, buf, cap);
    emit(&w, st, res);
    if (!w.ovf) {
      buf[needed] = '\0';
      return needed;
    }
  }
  return needed;
}