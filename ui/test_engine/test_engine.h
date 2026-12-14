/* test_engine.h - MOTOR DE TESTE: implementacao minima da mesma interface do motor
 * (sym/engine.h) com resultados fixos/eco. Permite testar TODO o nucleo (parser,
 * renderizador, editor, sessao) sem a biblioteca C++ — eh o que viabiliza o
 * desenvolvimento em paralelo. NAO tem pretensoes de semantica matematica.
 */
#ifndef SYM_UI_TEST_ENGINE_H
#define SYM_UI_TEST_ENGINE_H

#include "sym/engine.h"

/* Inicializa a tabela (estatica, sem recursos a liberar; destroy = NULL). */
void test_engine_init(sm_engine* eng);

#endif /* SYM_UI_TEST_ENGINE_H */