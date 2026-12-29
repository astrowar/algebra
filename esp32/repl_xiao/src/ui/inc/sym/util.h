/* sym_util.h - utilitarios minimos do nucleo (strings fixas, inteiros, buffers).
 * Sem stdio, sem locale, sem alocação: tudo opera sobre memoria do chamador.
 */
#ifndef SYM_UI_UTIL_H
#define SYM_UI_UTIL_H

#ifdef __cplusplus
extern "C" {
#endif
#define SYM_UI_C_HEADER

#include "sym/types.h"

size_t sm_strlen(const char* s);
bool sm_streq(const char* a, const char* b);
bool sm_span_eq(const char* s, unsigned off_a, unsigned len_a,
                unsigned off_b, unsigned len_b);

/* Copia ate cap-1 bytes mantendo NUL. Retorna o comprimento real da origem. */
size_t sm_cpy(char* dst, size_t cap, const char* src);

/* Acumulador de saida com detecao de estouro. p==NULL => modo MEDIDA (conta sem
 * escrever), usado para devolver o tamanho necessario sem truncar. */
typedef struct {
  char* p;
  size_t cap; /* em modo medida: cap = SIZE_MAX mental; contagem sempre */
  size_t len; /* bytes escritos/contados ate agora (sem NUL final) */
  bool ovf;   /* true se excedeu cap em algum ponto */
} sm_buf;

void sm_buf_init(sm_buf* b, char* p, size_t cap);
bool sm_buf_puts(sm_buf* b, const char* s);
bool sm_buf_ch(sm_buf* b, char c);
bool sm_buf_int(sm_buf* b, long v); /* negativo aceito; sem ponto flutuante */
bool sm_buf_ok(const sm_buf* b);

/* [SPRINT-1/F3] Formatacao decimal FIXA de duplo SEM stdio/locale (politica do nucleo):
 * |v| < 1e12 e truncado a `decimals` casas (0..9) com arredondamento por metade; fora desse
 * alcance publica o sentinel "big" (ausencia nominal, nunca trunca silenciosamente).
 * Devolve o comprimento necessario; escreve NUL sse caber em cap. Determinismo: mesmo
 * double => mesmos bytes em qualquer plataforma (sem printf locale-dependente). */
size_t sm_fmt_double(char* dst, size_t cap, double v, unsigned decimals);

#ifdef __cplusplus
}
#endif

#endif /* SYM_UI_UTIL_H */