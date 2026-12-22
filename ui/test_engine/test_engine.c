/* test_engine.c - respostas determinísticas para exercitar a camada de texto.
 * Cada operacao devolve algo FIXO e conhecido; os casos interesting (ausencia,
 * recusa, rotulos, multiplas entradas, condicoes) sao pinados de proposito.
 */
#include "test_engine.h"
#include <string.h>

static void copy_text(char* dst, size_t cap, const char* src) {
  size_t i = 0;
  if (cap == 0) {
    return;
  }
  while (src[i] != '\0' && i + 1 < cap) {
    dst[i] = src[i];
    i++;
  }
  dst[i] = '\0';
}

/* Espiao: definicao do par extern declarado no cabecalho. */
char t_last_spec[SYM_TEST_SPEC_CAP];
int t_last_argc = 0;
int t_integrate_calls = 0;

void test_spec_reset(void) {
  memset(t_last_spec, 0, sizeof(t_last_spec));
  t_last_argc = 0;
  t_integrate_calls = 0;
}

static sm_status t_invoke(void* user, sm_op op, const char* const* argv, int argc,
                          sm_result* out) {
  (void)user;
  (void)argc;
  if (out == NULL) {
    return SYM_OP_OK;
  }
  memset(out, 0, sizeof(*out));
  out->n_entries = 1;
  switch (op) {
    case SYM_OP_EVAL:
      copy_text(out->text, sizeof(out->text), argv[0]);
      out->exact = true;
      return SYM_OP_OK;
    case SYM_OP_DIFF:
      copy_text(out->text, sizeof(out->text), "TECO-diff");
      out->exact = true;
      return SYM_OP_OK;
    case SYM_OP_INTEGRATE: {
      /* [ASSUME] Registra argc e o ULTIMO slot: é o canal por onde as hipóteses viajam. Sem isso um
       * teste de sessão só veria a resposta fixa e jamais o que foi transportado. */
      t_integrate_calls++;
      t_last_argc = argc;
      /* [ASSUME] O slot de hipoteses só existe no contrato documentado (argc 3 e 5): com argc 2 o
       * último argv é a VARIÁVEL, e gravá-la como 'spec' inventaria um transporte que não existe. */
      if (argv != NULL && (argc == 3 || argc == 5)) {
        const char* last = argv[argc - 1];
        if (last != NULL) {
          size_t i = 0;
          for (; last[i] != '\0' && i + 1 < sizeof(t_last_spec); i++) {
            t_last_spec[i] = last[i];
          }
          t_last_spec[i] = '\0';
        }
      }
      /* ausencia matematica tipada: nunca vira zero nem string vazia */
      return SYM_OP_ABSENT;
    }
    case SYM_OP_LIMIT:
      copy_text(out->text, sizeof(out->text), "TECO-limit");
      copy_text(out->qualifier, sizeof(out->qualifier), "generic");
      out->exact = false;
      return SYM_OP_OK;
    case SYM_OP_TAYLOR:
      copy_text(out->text, sizeof(out->text), "TECO-series");
      out->exact = true;
      return SYM_OP_OK;
    case SYM_OP_SIMPLIFY:
    case SYM_OP_EXPAND:
    case SYM_OP_FACTOR:
    case SYM_OP_TOGETHER:
    case SYM_OP_APART:
    case SYM_OP_CANCEL:
    case SYM_OP_TRIG_EXPAND:
      copy_text(out->text, sizeof(out->text), "TECO-xform");
      out->exact = true;
      return SYM_OP_OK;
    case SYM_OP_TRIG_REDUCE:
      return SYM_OP_NOT_SUPPORTED; /* caminho de recusa estruturada */
    case SYM_OP_DEQ: {
      /* [DSOLVE] Resposta determinística: ecoa a classe pedida para pinar o transporte da sessão. */
      copy_text(out->text, sizeof(out->text), argv[0]);
      copy_text(out->qualifier, sizeof(out->qualifier), "generic");
      out->exact = true;
      return SYM_OP_OK;
    }
    case SYM_OP_EQUIVALENT:
      if (strcmp(argv[0], argv[1]) == 0) {
        copy_text(out->text, sizeof(out->text), "decidido: verdadeiro");
      } else {
        copy_text(out->text, sizeof(out->text), "decidido: falso");
      }
      copy_text(out->qualifier, sizeof(out->qualifier), "decidido");
      out->exact = true;
      return SYM_OP_OK;
    case SYM_OP_NUMERIC:
      copy_text(out->text, sizeof(out->text), "3.14159");
      out->approximate = true;
      out->exact = false;
      return SYM_OP_OK;
    case SYM_OP_SOLVE: {
      static const char two[] = "x=1\nx=-1";
      static const char conds[] = "parametro != 0";
      copy_text(out->text, sizeof(out->text), two);
      copy_text(out->conditions, sizeof(out->conditions), conds);
      out->n_entries = 2;
      out->exact = false;
      return SYM_OP_OK;
    }
    /* [DECL-FIRST/declare] accept-no-op: o harness não exercita gates de D computado;
     * registrar/desregistrar aqui seria estado sem consumidor neste motor. */
    case SYM_OP_DECLARE_FN:
      return SYM_OP_OK;
    default:
      return SYM_OP_NOT_SUPPORTED;
  }
}

void test_engine_init(sm_engine* eng) {
  eng->user = NULL;
  eng->invoke = t_invoke;
  eng->destroy = NULL;
}