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

/* [ASSUME] Espiao do contrato de transporte: guarda o argv/argc da ULTIMA chamada de integrate.
 * Serve para pinar o que a sessao REALMENTE passa ao motor (a spec de hipoteses), em vez de confiar
 * no que ela diz passar — medido: 'assume a > 0' + 'assume b != 0' produzia a spec corrompida
 * "a >0b ;!=0" e o adaptador recusava com 'entrada invalida'. */
#define SYM_TEST_SPEC_CAP 128
extern char t_last_spec[SYM_TEST_SPEC_CAP];
extern int t_last_argc;
extern int t_integrate_calls;

/* Zera o espiao (chamado pelos testes antes de cada caso). */
void test_spec_reset(void);

#endif /* SYM_UI_TEST_ENGINE_H */