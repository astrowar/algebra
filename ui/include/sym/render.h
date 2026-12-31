/* sym_render.h - renderizador: modo linear (uma linha) e grade ASCII para o modo 2D.
 *
 * Contrato de buffer (mesma filosofia do format_into da biblioteca): as funcoes devolvem
 * o tamanho NECESSARIO sem NUL; se `cap` for insuficiente NAO escrevem nada truncado —
 * saida parcial jamais passa por sucesso. Sem stdio: saida e memoria chamada por quem quiser.
 * MEDIDA separada de DESENHO: sm_render_2d primeiro mede/layout em caixas e so depois
 * preenche a grade; o teste le a grade (memoria pura) sem terminal.
 */
#ifndef SYM_UI_RENDER_H
#define SYM_UI_RENDER_H

#ifdef __cplusplus
extern "C" {
#endif
#define SYM_UI_C_HEADER

#include "sym/types.h"
#include "sym/parser.h"
#include "sym/engine.h"
#include "sym/config.h"

/* Modo de apresentacao escolhivel na sessao. */
typedef enum {
  SYM_FMT_LINEAR = 0, /* uma linha, parenteses minimos corretos pela precedencia */
  SYM_FMT_2D         /* grade ASCII; cai para linear quando nao couber */
} sm_format;

/* Politica de impressao de racionais soltos no pretty (sempre exata: nunca
 * arredonda). AUTO: decimal exato de <=6 casas so se estritamente mais curto
 * que p/q. FRAC: sempre p/q. DEC: decimal exato de <=6 casas mesmo mais
 * longo. SCI: como AUTO, mas expansao longa/pequena vira notacao cientifica. */
typedef enum {
  SM_RAT_AUTO = 0,
  SM_RAT_FRAC,
  SM_RAT_DEC,
  SM_RAT_SCI
} sm_rat_mode;

typedef struct {
  sm_format mode;
  sm_u16 width;  /* <= SYM_UI_GRID_MAX_W */
  sm_u16 height; /* <= SYM_UI_GRID_MAX_H */
  sm_rat_mode rat_mode; /* padrao SM_RAT_AUTO (comando de sessao 'rat') */
  /* [PRETTY] true = publicar resultados em forma legivel (sm_render_pretty) em vez da
   * sintaxe de chamada canonica. Decide-se em tempo de sessao ('format pretty' / 'format
   * canonical') e o PADRAO vem de SYM_UI_PRETTY_DEFAULT (config.h), sobrescrevivel por -D:
   * a canonica continua sendo o formato de referencia, porque e ela que os pins documentam. */
  bool pretty;
} sm_render_opts;

static inline void sm_render_opts_init(sm_render_opts* o) {
  o->mode = SYM_FMT_LINEAR;
  o->width = (sm_u16)SYM_UI_GRID_DEF_W;
  o->height = (sm_u16)SYM_UI_GRID_DEF_H;
  o->pretty = (SYM_UI_PRETTY_DEFAULT != 0);
  o->rat_mode = SM_RAT_AUTO;
}

/* LINEAR: escreve a forma linear sem ambiguedade (-(x+1), (a/b)^2, a/(b c)).
 * Devolve bytes necessários sem NUL; escreve NUL-terminado sse cabem em cap. */
size_t sm_render_linear(const sm_parse_ctx* ctx, sm_u16 root, char* buf, size_t cap);

/* GRADE: area de desenho fixa. cells eh estatica no tamanho maximo; w/h effective. */
typedef struct {
  sm_u16 w;
  sm_u16 h;
  char cells[SYM_UI_GRID_MAX_H][SYM_UI_GRID_MAX_W];
} sm_grid;

void sm_grid_init(sm_grid* g, sm_u16 w, sm_u16 h);
void sm_grid_clear(sm_grid* g);
char sm_grid_cell(const sm_grid* g, sm_u16 x, sm_u16 y);
bool sm_grid_put(sm_grid* g, sm_u16 x, sm_u16 y, char c); /* false fora dos limites */

/* CAIXA de layout: origem, dimensoes e linha de base RELATIVA dentro da caixa.
 * Medida e desenho usam as mesmas caixas; testes comparam caixas/grade sem terminal. */
typedef struct {
  sm_u16 x, y, w, h;
  sm_u16 baseline; /* linha (relativa) onde o corpo assenta */
} sm_box;

/* 2D: faz o layout em caixas e preenche a grade a partir da linha g->h usada como topo
 * (campo `top`). Retorna 0 em sucesso; -1 quando o conteudo NAO cabe — nesse caso a
 * chamadora deve cair para sm_render_linear (nunca corta no meio). */
int sm_render_2d(const sm_parse_ctx* ctx, sm_u16 root, sm_grid* g, sm_u16 top);

/* RESULTADO ROTULADO: monta o bloco de apresentacao de um status+resultado:
 * estado (exato/aproximado/parcial/desconhecido), rotulos do motor, linhas e condicoes.
 * Ausencia aparece como ausencia nomeada, nunca como zero ou string vazia.
 * Devolve bytes necessarios sem NUL (mesmo contrato de buffer). */
size_t sm_render_result(char* buf, size_t cap, sm_status st, const sm_result* res);

/* FORMA LEGIVEL da saida canonica do motor (render_pretty.c): reescreve a sintaxe de chamada
 * em infix com parenteses minimos pela precedencia — mul(2,x) -> 2*x,
 * div(1,add(x,1)) -> 1/(x+1), add(pow(x,2),mul(-1,pow(a,2))) -> x^2 - a^2.
 *
 * FALHA HONESTA: construcao nao reconhecida volta como o texto ORIGINAL copiada verbatim;
 * nunca se inventa uma leitura. Mesmo contrato de buffer de sm_render_result (devolve bytes
 * necessarios sem NUL; escreve sse caber com NUL). Reentrante: sem malloc nem estado global. */
size_t sm_render_pretty(const char* src, char* buf, size_t cap);
/* Variante para resultados APROXIMADOS ([aproximado]): fracao solta com
 * expansao de mais de 2 casas volta a ser arredondada a 2 casas (half-up),
 * como antes da regra de fracao exata. Resultados exatos usam sm_render_pretty. */
size_t sm_render_pretty_approx(const char* src, char* buf, size_t cap);
/* Como sm_render_pretty, mas com politica de racionais selecionada (so afeta
 * fracao solta; resultados aproximados continuam com o modo decimal 2 casas
 * via sm_render_pretty_approx). */
size_t sm_render_pretty_rat(const char* src, char* buf, size_t cap, sm_rat_mode mode);

#ifdef __cplusplus
}
#endif

#endif /* SYM_UI_RENDER_H */