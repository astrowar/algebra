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

/* Profundidade maxima do parser recursivo. MEDIDO (-fstack-usage, MinGW/x64): a
 * cadeia por nivel de aninhamento (cmp+add+mul+unary+power+primary) consome ~750
 * bytes; com 8 niveis o pior caso fica em ~6,5 KB, dentro do orcamento de pilha
 * 3,5-8 KB do ESP32. Aumente conscientemente se a plataforma permitir mais pilha;
 * estourar produce erro COM POSICAO, nunca falha de pilha. */
#ifndef SYM_UI_MAX_DEPTH
#define SYM_UI_MAX_DEPTH 8u
#endif

/* Tokens por linha de entrada. */
#ifndef SYM_UI_MAX_TOKENS
#define SYM_UI_MAX_TOKENS 192u
#endif

/* Texto de resultados vindos do motor (linha canonica de um resultado).
 * 256→4096: series de ordem alta em base deslocada (ex.: series(1/j^3,j,1,30) ≈ 1.2 KB
 * canonico) estouravam o teto e publicavam <text_capacity_exceeded> para um resultado
 * que a lib já provava. Só host (sem perfil embarcado na UI); buffers derivados
 * (4*MAX+64) seguem o teto automaticamente. */
#ifndef SYM_UI_MAX_TEXT
#define SYM_UI_MAX_TEXT 4096u
#endif

/* Rotulo de estado do resultado ("generic", "branch-limited", ...).
 * [DESIG-REPL] 32→64: o qualifier passou a carregar também a JUSTIFICATIVA canônica da prova
 * ('regra:normalize_linear(divisor_negativo_inverteu)' = 48 chars — medido). Aditivo: todo
 * conteúdo que cabia em 32 continua cabendo; truncamentos existentes inalterados. */
#ifndef SYM_UI_MAX_QUAL
#define SYM_UI_MAX_QUAL 64u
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

/* ---- Missao CLI-complete: continuacao multilinha e bindings de sessao ---- */

/* Comprimento MAXIMO (bytes) da expressao acumulada nas linhas de continuacao.
 * Estourar produz erro [tamanho] nomeado, nunca truncamento silencioso. */
#ifndef SYM_UI_CONT_MAX_LEN
#define SYM_UI_CONT_MAX_LEN 1024u
#endif

/* Prompt impresso pela camada REPL enquanto delimitadores estao abertos
 * (estilo Python '... '). Sobrescrevivel por -D com literal C. */
#ifndef SYM_UI_CONT_PROMPT
#define SYM_UI_CONT_PROMPT "... "
#endif

/* Bindings de sessao 'nome = expressao' (slot '_' usa uma entrada tambem). */
#ifndef SYM_UI_MAX_VARS
#define SYM_UI_MAX_VARS 8u
#endif

/* ---- Forma legivel da saida (render_pretty.c) ---- */

/* PADRAO de apresentacao (decisao do dono, registrada): 1 = infix legivel por padrao
 * (2*x, 1/(x + 1), x^2 - a^2); 0 = sintaxe canonica do motor (add/mul/div/pow).
 *
 * WHY o legivel eh o padrao: quem usa um REPL le expressoes, nao arvores; a canonica continua a
 * um comando de distancia ('format canonical') e segue sendo o formato usada pelos pins que
 * documentam a saida bruta da engine. Nenhum dado se perde nessa escolha: a construcao nao
 * reconhecida pelo leitor devolve o texto original verbatim (ver render_pretty.c).
 * Sobrescrevivel por -D / pela opcao CMake SMU_PRETTY_DEFAULT (que define explicitamente 0 ou 1). */
/* ---- Hipoteses declaradas na sessao (comando 'assume') ---- */

/* Quantidade maxima de predicados mantidos. Estourar produz erro [tamanho] NOMEADO, nunca
 * substituicao silenciosa da primeira entrada. */
#ifndef SYM_UI_MAX_ASSUMPTIONS
#define SYM_UI_MAX_ASSUMPTIONS 8u
#endif

/* Comprimento maximo de UM predicado guardado ("a > 0"). Mesma disciplina: excedente e recusado. */
/* Comprimento do slot de transporte de hipoteses ("a>0;b!=0"). Excedente e recusado por nome. */
#ifndef SYM_UI_ASSUME_SPEC_LEN
#define SYM_UI_ASSUME_SPEC_LEN 256u
#endif

#ifndef SYM_UI_ASSUME_TERM_LEN
#define SYM_UI_ASSUME_TERM_LEN 64u
#endif

#ifndef SYM_UI_PRETTY_DEFAULT
#define SYM_UI_PRETTY_DEFAULT 1
#endif

#endif /* SYM_UI_CONFIG_H */