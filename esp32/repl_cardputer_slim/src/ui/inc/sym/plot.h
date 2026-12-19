/* plot.h - [SPRINT-1/F3 PLOT-FACE] grade ASCII do plot(f, a..b) em ui/ (C99 puro).
 *
 * A face-ploto vive INTEIRA em ui/: ZERO ROM na biblioteca C++ (decisao registrada em
 * docs/livros/insights_analise_escola_features.md §5 e evidence/sprint1_progress.md). Este par
 * header/TU e o NUCLEO de desenho: recebe amostras ja coletadas (double; NaN/Inf = ausencia)
 * e publica a grade — a coleta vive no adaptador (avaliacao via Expression da lib).
 *
 * Contratos:
 *   * measure-before-draw (politica do render_2d): estouro de buffer devolve -1 ANTES de
 *     escrever qualquer byte;
 *   * valores nao-finitos viram celula vazia com marcador nominal '?' — o renderer NUNCA desenha
 *     linhas conectadas, logo nunca liga linha sobre buraco (contrato pinado em test_plot);
 *   * eixos '-' (y=0) e '|' (x=0) somente quando o eixo CRUZA a janela;
 *   * polos/assintotas: heuristica VISUAL (salto de sinal + magnitude) ROTULADA no rodape como
 *     ESTIMATIVA — a classificacao formal e trabalho da lib (P-A/P-F), nao da face;
 *   * rodapé '~aproximado' sempre presente: a precisao e de duplo (risco mapeado em §5). */
#ifndef SYM_UI_PLOT_H
#define SYM_UI_PLOT_H

#ifdef __cplusplus
extern "C" {
#endif
#define SYM_UI_C_HEADER

#include "sym/types.h"

/* Altura padrao da grade (largura vem das opts da sessao; teto local 240 vive na sessao). */
#ifndef SYM_PLOT_ROWS_DEFAULT
#define SYM_PLOT_ROWS_DEFAULT 15u
#endif

typedef struct {
  double xmin;               /* borda esquerda da janela de x       */
  double xmax;               /* borda direita da janela de x        */
  sm_u16 cols;               /* numero de amostras uniformes (>=1)  */
  sm_u16 rows;               /* altura da grade em celulas (>0)     */
} sm_plot_opts;

/* Renderiza a grade em `out` (NUL-terminada quando caber). Amostra ys[i] posicionada na
 * coluna i-esima de cols amostras uniformes em [xmin,xmax]; NaN/Inf = ausencia ('?').
 * Devolve bytes escritos sem NUL, ou -1 se cap e insuficiente (nada foi escrito). */
size_t sm_plot_render(const double* ys, const sm_plot_opts* opts, char* out, size_t cap);

/* Interpreta 'a..b' como janela (parser decimal proprio, SEM locale): falso em qualquer
 * desvio da gramatica, em bordas ausentes ou em a >= b (janela invertida/vazia).
 * A recusa nomeada é papel da chamadora (sessao); aqui so ha o veredito booleano. */
bool sm_plot_parse_window(const char* text, double* lo, double* hi);

/* Decimal simples SEM locale (mesma gramatica do parser de janela, sem separador): usado para
 * ler o texto que o motor publica por amostra. Falso em qualquer desvio. */
bool sm_plot_parse_decimal(const char* text, double* out);

#ifdef __cplusplus
}
#endif
#endif /* SYM_UI_PLOT_H */