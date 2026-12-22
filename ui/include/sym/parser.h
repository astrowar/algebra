/* sym_parser.h - parser C99 puro: texto -> arvore sintatica plana (indices).
 *
 * Sem malloc obrigatorio: toda memoria vive dentro de sm_parse_ctx fornecido pelo
 * chamador. Profundidade limitada por SYM_UI_MAX_DEPTH com erro POSICIONAL ao estourar.
 * Sem ponto flutuante: numeros ficam como SPAN DE TEXTO da linha original; o valor
 * (racional, decimal, expoente) eh decidido pelo motor, nunca pelo nucleo.
 */
#ifndef SYM_UI_PARSER_H
#define SYM_UI_PARSER_H

#ifdef __cplusplus
extern "C" {
#endif
#define SYM_UI_C_HEADER

#include "sym/types.h"

/* Kind dos nos. Atomo = NUM|SYM|FN_CALL. */
typedef enum {
  SYM_N_NUM = 1,   /* literal numerico (span de texto bruto) */
  SYM_N_SYM,       /* variavel/constante nomeada (span de texto) */
  SYM_N_FN,        /* aplicacao de funcao do catalogo: 1+ filhos = args, texto = nome */
  SYM_N_ADD,       /* soma n-aria, n>=2 (subtracao vira ADD com NEG no filho direito) */
  SYM_N_MUL,       /* produto n-aria, n>=2 */
  SYM_N_DIV,       /* divisao binaria (n==2) */
  SYM_N_POW,       /* potencia binaria associada a DIREITA (n==2: base, expoente) */
  SYM_N_NEG,       /* unario menos (n==1) */
  SYM_N_LIST,      /* lista entre colchetes [a,b,c] (n>=0) */
  SYM_N_EQ         /* igualdade condicional a == b (n==2), entrada para solve */
  /* [DESIG-FASE1/spec §1] Desigualdades na ENTRADA: nós binários append-only após SYM_N_EQ
   * (valores históricos estáveis). O tradutor ui/adapter mapeia cada um para o nó relacional
   * correspondente da lib (cond_less/cond_greater/cond_leq/cond_geq) — fonte única de verdade. */
  ,SYM_N_LT        /* a < b  (n==2) */
  ,SYM_N_GT        /* a > b  (n==2) */
  ,SYM_N_LE        /* a <= b (n==2) */
  ,SYM_N_GE        /* a >= b (n==2) */
  /* [FACT] Postfix '!' (fatorial): filho único = operando; o adapter traduz para
   * gamma(operando + 1) — sem nó novo na lib. Append-only após SYM_N_GE. */
  ,SYM_N_FACT      /* fatorial postfix (n==1) */
} sm_node_kind;

typedef struct {
  sm_u16 kind;
  sm_u16 text_off; /* offset na linha original (NUM/SYM/nome de FN); 0 caso contrario */
  sm_u16 text_len; /* comprimento do span */
  sm_u16 kids_off; /* indice do primeiro filho em ctx->kids */
  sm_u16 n_kids;
} sm_node;

typedef struct {
  const char* src;             /* linha original; mantida viva durante o uso da arvore */
  sm_node nodes[SYM_UI_MAX_NODES];
  sm_u16 kids[SYM_UI_MAX_KIDS];
  unsigned char tk_kind[SYM_UI_MAX_TOKENS]; /* tokens: classe (ver parser.c TK_*) */
  sm_u16 tk_off[SYM_UI_MAX_TOKENS];         /* offset no src */
  sm_u16 tk_len[SYM_UI_MAX_TOKENS];         /* comprimento do span */
  sm_u16 n_toks;                            /* inclui o token fim (TK_END) */
  sm_u16 n_nodes;              /* quantidade usada */
  sm_u16 n_kids;               /* quantidade usada */
  sm_u16 depth;                /* profundidade maxima de recursao aceita nesta analise */
  sm_error err;                /* NONE quando sucesso */
} sm_parse_ctx;

/* Analisa `text` (NUL-terminado). Retorna o indice do no raiz ou (sm_u16)-1 em erro
 * (detalhe em ctx->err, sempre com coluna). Reinicia o contexto a cada chamada. */
sm_u16 sm_parse(sm_parse_ctx* ctx, const char* text);

/* Igualdade estrutural entre duas subarvores do MESMO ctx (usada por testes e
 * pela verificacao de ida-e-volta do renderizador). */
bool sm_ast_equal(const sm_parse_ctx* a, sm_u16 ia, const sm_parse_ctx* b, sm_u16 ib);

/* Accessors do catalogo FECHADO de nomes: fonte unica da verdade para banner,
 * ajuda e sugestoes de erro. Indice valido em [0, count); fora disso devolve
 * NULL (ausencia nomeada, nunca palpite). Aditivo ao contrato publico. */
unsigned sm_catalog_fn_count(void);
const char* sm_catalog_fn_name(unsigned i);
unsigned sm_catalog_const_count(void);
const char* sm_catalog_const_name(unsigned i);

#ifdef __cplusplus
}
#endif

#endif /* SYM_UI_PARSER_H */