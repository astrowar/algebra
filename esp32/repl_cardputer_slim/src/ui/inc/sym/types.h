/* sym_types.h - tipos basicos da camada de texto (C99 puro).
 *
 * PORTABILIDADE: este eh o UNICO header que conhece a representacao dos inteiros.
 * Regras adotadas:
 *   - sm_u8  : byte sem sinal;
 *   - sm_u16 : indice interno (nos, kids, colunas) - 16 bits bastam porque todos
 *              os maximos de compilacao cabem em 16 bits;
 *   - sm_i32 : inteiro de no minimo 32 bits. `long` e escolhido porque atende
 *              ESP32 (xtensa: long=32), MS-DOS 16 bits (long=32) e host 32/64.
 *              NAO usar `int` para contratos de 32 bits: `int` pode ser 16 bits
 *              em alvos de 16 bits reais.
 *   - stdint.h NAO e incluido no nucleo (polimorfismo de alvos antigos);
 *     quem precisar de larguras exatas faz o mapeamento no proprio port.
 * Sem ponto flutuante, sem VLA, sem complex.h, sem threads.h, sem locale/time/rand.
 */
#ifndef SYM_UI_TYPES_H
#define SYM_UI_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif
#define SYM_UI_C_HEADER

#include <stddef.h>
#include <stdbool.h>

#include "sym/config.h"

typedef unsigned char sm_u8;
typedef unsigned short sm_u16;
typedef long sm_i32; /* >= 32 bits por decisao registrada acima */

/* Status devolvido pelas operacoes do nucleo e do motor.
 * SMU_ST_* refletem SEMPRE exatamente o que o motor declarou: ausencia matematica
 * (SMU_ST_ABSENT) nunca vira zero nem string vazia na apresentacao. */
typedef enum {
  SYM_OP_OK = 0,          /* sucesso com resultado */
  SYM_OP_ABORTED = -1,    /* falha estrutural interna (nunca esperada) */
  SYM_OP_NOT_SUPPORTED = -2, /* operacao nao existe no motor */
  SYM_OP_INVALID_ARG = -3,   /* entrada fora do dominio (mapeia domain_error/InvalidArgument) */
  SYM_OP_RESOURCE_LIMIT = -4,/* orcamento cortou (ResourceLimit) */
  SYM_OP_ABSENT = -5        /* ausencia de resultado matematico (Expression nulo) */
} sm_status;

/* Categoria de erro detectado pelo nucleo (parser/sessao). Toda mensagem leva coluna. */
typedef enum {
  SYM_ERR_NONE = 0,
  SYM_ERR_SYNTAX,        /* token inesperado / expressao mal formada */
  SYM_ERR_DELIM,         /* delimitador aberto sem fechar (diz QUAL e ONDE abriu) */
  SYM_ERR_UNKNOWN_NAME,  /* nome fora do catalogo suportado */
  SYM_ERR_ARITY,         /* numero errado de argumentos */
  SYM_ERR_DEPTH,         /* profundidade maxima estourada */
  SYM_ERR_SIZE,          /* limite de tamanho (linha/tokens/nos) estourado */
  SYM_ERR_INTERNAL       /* incoerencia no nucleo */
} sm_err_cat;

/* Erro com posicao: coluna 1-based dentro da linha analisada. */
typedef struct {
  sm_err_cat cat;
  sm_u16 col;                  /* 0 quando nao ha posicao significativa */
  sm_u16 open_col;             /* coluna onde o delimitador abriu (cat SYM_ERR_DELIM) */
  char open_char;              /* qual delimitador falta ('(' '[' '{') */
  char msg[SYM_UI_MAX_ERRMSG]; /* mensagem curta ASCII, sem detalhes de motor */
} sm_error;

static inline bool sm_err_ok(const sm_error* e) { return e->cat == SYM_ERR_NONE; }

#ifdef __cplusplus
}
#endif

#endif /* SYM_UI_TYPES_H */