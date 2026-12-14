/* sm_config.h - limites de compilacao da camada de texto SymMath (namespace C99 puro).
 *
 * Todos os maximos sao constantes de compilação, sobrescreviveis por -D na linha de
 * comando. Estourar qualquer limite produz erro COM POSICAO nunca estouro de pilha/buffer.
 * Tamanho deste arquivo e dos includados: sem dependencias alem de <stddef.h>/<stdbool.h>.
 */
#ifndef SYM_UI_CONFIG_H
#define SYM_UI_CONFIG_H

/* Comprimento maximo de uma linha de entrada (sessao/editor). */
#ifndef SYM_UI_MAX_LINE
#define SYM_UI_MAX_LINE 512u
#endif

/* Nos da arvore sintatica por analise. Cada no ocupa 10 bytes (ver sm_node). */
#ifndef SYM_UI_MAX_NODES
#define SYM_UI_MAX_NODES 256u
#endif

/* Total de filhos em toda a arvore (array plano de indices). */
#ifndef SYM_UI_MAX_KIDS
#define SYM_UI_MAX_KIDS 512u
#endif

/* Profundidade maxima do parser recursivo. ESTIMATIVA de pilha: ~120 bytes por
 * nivel no MinGW/x86_64; 32 niveis => ~4 KB, dentro do orcamento de 3,5-8 KB do
 * ESP32. Reduza para alvos menores; aumente conscientemente. */
#ifndef SYM_UI_MAX_DEPTH
#define SYM_UI_MAX_DEPTH 32u
#endif

/* Tokens por linha de entrada. */
#ifndef SYM_UI_MAX_TOKENS
#define SYM_UI_MAX_TOKENS 192u
#endif

/* Texto de resultados vindos do motor (linha canonica de um resultado). */
#ifndef SYM_UI_MAX_TEXT
#define SYM_UI_MAX_TEXT 256u
#endif

/* Rotulo de estado do resultado ("generic", "branch-limited", ...). */
#ifndef SYM_UI_MAX_QUAL
#define SYM_UI_MAX_QUAL 32u
#endif

/* Mensagem de erro curta (ASCII sempre). */
#ifndef SYM_UI_MAX_ERRMSG
#define SYM_UI_MAX_ERRMSG 96u
#endif

/* Nome maximo de comando/identificador reconhecido pela sessao. */
#ifndef SYM_UI_MAX_NAME
#define SYM_UI_MAX_NAME 24u
#endif

/* Historico do editor de linha. */
#ifndef SYM_UI_HISTORY_LINES
#define SYM_UI_HISTORY_LINES 8u
#endif

/* Grade do renderizador 2D: largura/altura MAXIMAS (compilação) e padrao (runtime). */
#ifndef SYM_UI_GRID_MAX_W
#define SYM_UI_GRID_MAX_W 160u
#endif
#ifndef SYM_UI_GRID_MAX_H
#define SYM_UI_GRID_MAX_H 32u
#endif
#ifndef SYM_UI_GRID_DEF_W
#define SYM_UI_GRID_DEF_W 80u
#endif
#ifndef SYM_UI_GRID_DEF_H
#define SYM_UI_GRID_DEF_H 24u
#endif

/* Sessao: argumentos maximos por comando. */
#ifndef SYM_UI_MAX_ARGS
#define SYM_UI_MAX_ARGS 8u
#endif

#endif /* SYM_UI_CONFIG_H */