/* sym_session.h - loop de comandos: linha completa -> saida por callback.
 *
 * A sessao e REENTRANTE: todo estado vive em sm_session, nada de globais mutaveis.
 * Saida exclusivamente por io->puts (string NUL-terminated); entrada por linhas prontas
 * (o editor de linha alimenta sm_session_run_line). Sem stdio no nucleo.
 */
#ifndef SYM_UI_SESSION_H
#define SYM_UI_SESSION_H

#ifdef __cplusplus
extern "C" {
#endif
#define SYM_UI_C_HEADER

#include "sym/types.h"
#include "sym/engine.h"
#include "sym/parser.h"
#include "sym/render.h"
#include "sym/lineedit.h"

typedef struct {
  void* user;
  void (*puts)(void* user, const char* s); /* string sem NL obrigatorio */
} sm_io;

/* Binding de sessao "nome = expressao" (missao CLI-complete 2+3). Guardamos o
 * TEXTO-FONTE da expressao, nunca a saida do motor: o dump canonico prefixado
 * (add(x,mul(2,y))) nao eh gramatica infix e nao pode ser reanalisado. Toda
 * referencia a um binding expande para "(fonte)" ANTES de chegar ao motor, que
 * continua decidindo todo valor a cada uso. O slot '_' (ultimo resultado
 * avaliavel) usa armazenamento proprio fora deste vetor. */
typedef struct {
  char name[SYM_UI_MAX_NAME];
  char expr[SYM_UI_MAX_TEXT];
  /* [DECL-FIRST] 0 = binding-valor (fonte avaliável, expansao recursiva);
   * 1 = declaracao de funcao 'nome = function(var)': NAO expande como valor — a
   * aplicacao nome(var) normaliza para o header canonico nome na expansao e a
   * referencia sola permanece o simbolo. Escopo GLOBAL da sessao; o canal LOCAL
   * por chamada vive no adapter dsolve (escopos distintos, sem colisao). */
  unsigned char kind;
} sm_binding;

typedef struct {
  const sm_engine* engine;   /* tabela do motor (adaptador C++ ou test engine) */
  sm_io io;                  /* saida */
  sm_render_opts ropts;      /* formato/largura configuraveis */
  sm_parse_ctx pctx;         /* arena de analise reutilizavel */
  sm_edit edit;              /* editor de linha (opcional para testes de comando) */
  char prompt[16];           /* prompt impresso pelo hospede; a sessao nao o imprime */
  bool show_conditions;      /* sempre true por padrao; condicoes nunca descartadas */
  bool quit_requested;       /* "quit"/"exit" pedem encerrar o REPL */
  char argbuf[SYM_UI_MAX_ARGS][SYM_UI_MAX_LINE]; /* storage dos args da linha atual */
  sm_u16 cmd_count;          /* comandos executados nesta sessao */
  /* ---- CLI-complete: continuacao multilinha (camada REPL) ----
   * 'acc' guarda a expressao aguardando fechamento de delimitadores; linhas
   * novas sao unidas com espaco ate o balanceamento retornar zero.
   * run_line continua
   * ESTRITA (linha unica); a politizacao-multilinha vive apenas no REPL. */
  char acc[SYM_UI_CONT_MAX_LEN + 1u];
  sm_u16 acc_len;            /* bytes usados em acc */
  bool in_cont;              /* true enquanto delimitadores estao abertos */
  /* [ECHO-CHANNEL] true quando o TERMINAL ja desenha o que e digitado (console com echo ligado):
   * a sessao suprime o proprio eco de insercao para nao duplicar a linha no ENTER. Redraws seguem
   * saindo. Quem decide eh o hospede (Windows: ENABLE_ECHO_INPUT); sem essa afirmacao fica falso =
   * comportamento historico integral, entao testes/scripts/pipes nao mudam um byte. */
  bool echo_external;
  /* [ASSUME] Predicados declarados pelo usuario ('a > 0', 'b != 0'), na forma textual exatamente
   * como foram escritos. Vao ao motor como um slot EXTRA de argv nas portas que ja aceitam
   * Assumptions (integrate/integrate_definite): contrato por argc, sem mudar a assinatura publica.
   * IMPORTANTE (honestidade registrada): hoje NENHUMA regra de integracao consome estas hipoteses —
   * verified_primitive(expr,var) nao as recebe. ate la o comando muda o que e PASSADO, nao o resultado;
   * a regra que ramifica quadratica por sinal e a peca seguinte desta missao. */
  char assume_preds[SYM_UI_MAX_ASSUMPTIONS][SYM_UI_ASSUME_TERM_LEN];
  sm_u16 n_assume;
  /* [DESIG-PROVA] Modo VERBOSE da fronteira (verbo 'verbose on|off'; padrão OFF = saída limpa).
   * Com OFF, resultados de AVALIAÇÃO simples suppressem a trilha de prova (canal conditions do
   * EVAL) — só obrigações genuínas de outras portas permanecem visíveis. Com ON, a trilha
   * completa aparece (regra aplicada, base do sinal, descarga). Semântica dos resultados é
   * IDÊNTICA nos dois modos: verbose muda apenas verbosidade da fronteira (arbitragem do dono). */
  bool verbose;
  char acc_open_ch;          /* primeiro abrir ainda sem fechador no EOF */
  unsigned acc_open_col;     /* coluna (0-based) desse abrir na linha de entrada */
  unsigned acc_line_no;      /* ordinal (1-based) da linha onde o abrir ocorreu */
  /* ---- CLI-complete 2+3: bindings de sessao e '_' ---- */
  sm_binding vars[SYM_UI_MAX_VARS]; /* bindings 'nome = fonte' do usuario */
  sm_u16 n_vars;                     /* entradas usadas em vars */
  char last[SYM_UI_MAX_TEXT];        /* fonte do ultimo sucesso de avaliacao ('_') */
  bool have_last;                    /* false ate o primeiro sucesso: '_' sem valor */
  char subs[2u * SYM_UI_MAX_LINE];   /* scratch: linha apos expansao de bindings */
} sm_session;

/* Escaneia delimitadores de um texto. Retorna:
 *    0  balanceado (profundidade volta a zero sem ficar negativa);
 *   >0  quantos abertos sem fechador (ch/col recebem o PRIMEIRO abrir nao
 *       fechado; col eh offset 0-based);
 *   -1  fechante sobrando (nao eh candidato a continuacao; erro estrito). */
int sm_scan_delims(const char* line, char* ch, unsigned* col);

/* Chamado pelo hospede quando a entrada termina (EOF). Se a sessao ficou com
 * delimitadores abertos, reporta erro [delimitador] HONESTO (qual caractere,
 * em qual linha/coluna abriu) e descarta a acumulacao pendente. */
void sm_session_eof(sm_session* s);

/* Divide codigo-fonte em fragmentos de instrucao estilo python -c:
 * separadores ';' e '\n' no NIVEL ZERO (dentro de '(' '[' o separador eh
 * LITERAL e a quebra interna vira espaco — o tokenizer so conhece espaco/tab).
 * Fragmentos sao aparados nas bordas (espaco/tab sem papel gramatical).
 * Cada fragmento sai NUL-terminated em out[i] (<= SYM_UI_MAX_LINE-1 bytes).
 * Retorna a quantidade de fragmentos; -1 se max foi excedido; -2 se algum
 * fragmento excede o tamanho por linha (limite nomeado, nunca truncamento). */
int sm_split_instructions(const char* src, char out[][SYM_UI_MAX_LINE], int max);

/* Monta a linha de cabecalho do REPL (missao CLI-complete 6): versao, revision
 * de compilacao (SMU_REV, opcional - ausente nao inventa), contagem do catalogo
 * FECHADO lida dos accessors do parser e a dica ':help'. Escreve NUL-
 * terminated se couber em cap (contrato de buffer da casa). */
void sm_banner(char* buf, size_t cap);

/* Accessors da tabela de COMANDOS (mesma disciplina dos accessors do catalogo em
 * parser.h): fonte unica de verdade para o guard anti-regressao 'tudo e expressao'
 * (test_universal_expr) percorrer a tabela sem duplicar nomes. Nenhum accessor
 * adiciona ou remove comandos — a tabela continua fechada. */
unsigned sm_command_count(void);

/* [BIND-DESIGNATOR] modo designador de um nome de chamada na expansao de
 * bindings: 0 = sem designador; 1 = segundo argumento denota a variavel
 * (diff/intg/lim/D/...); 2 = ultimo argumento (solve). Exportado para o
 * guard de paridade (test_universal_expr); a tabela vive em session.c. */
unsigned sm_designator_mode(const char* name, unsigned len);
/* Aridade do designador (fonte unica em session_expand.c): devolve o modo e
 * preenche min/max/only_when; 0 se o nome nao tem designador. */
unsigned sm_designator_arity(const char* name, unsigned len, unsigned* min_args,
                             unsigned* max_args, unsigned* only_when);
/* Aridade da tabela CMD: 1 e preenche min/max; 0 se i fora da tabela. */
unsigned sm_command_arity(unsigned i, unsigned* min_args, unsigned* max_args);
const char* sm_command_name(unsigned i);

void sm_session_init(sm_session* s, const sm_engine* engine, sm_io io);

/* Executa UMA linha pronta (ja sem quebra de linha). Saida somente via io.
 * Retorna o mesmo sm_status da operacao de motor correspondente, ou SMU_OK quando
 * foi comando de sessao (help/version/format/...) ou erro de apresentacao. */
sm_status sm_session_run_line(sm_session* s, const char* line);

/* Loop sobre o editor: le bytes arbitrarios (stdio no adaptador, vetor nos testes)
 * ate linha completa e executa. Encerra em quit/exit ou fim da entrada. */
void sm_session_repl(sm_session* s, const unsigned char* input, size_t input_len);

#ifdef __cplusplus
}
#endif

#endif /* SYM_UI_SESSION_H */