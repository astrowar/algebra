/* adapter_main.c - hospede C99 do adaptador: stdio + stdin REPL.
 *
 * Este TU eh o UNICO que toca stdio na camada de texto (hospede, nao nucleo).
 * Modos:
 *   smu_adapter                REPL interativo (linhas do stdin)
 *   smu_adapter --script F     executa as linhas de F (uma por linha) e sai
 *   smu_adapter -c "codigo"    executa codigo da linha de comando e sai (python-
 *                              style: multiplas instrucoes separadas por ';' ou
 *                              quebras; resultados no stdout, erros no stderr;
 *                              exit 0 em sucesso, 1 em falha de avaliacao).
 *                              -c e --script sao MUTUAMENTE EXCLUSIVOS (exit 2).
 *   smu_adapter --selftest     script fixo com verificacoes; exit!=0 em falha
 *
 * Portabilidade: em plataforma nova troque apenas fgets/printf daqui; o nucleo
 * continua sem stdio. */
#include "sym/engine.h"
#include "sym/session.h"
#include <stdio.h>
#include <string.h>

extern void symmath_engine_init(sm_engine* eng);

static char g_line[2048];

static void host_puts(void* user, const char* s) {
  (void)user;
  fputs(s, stdout);
}

static int run_script(const char** lines, int n) {
  sm_engine eng;
  sm_session s;
  sm_io io;
  int i;
  io.user = NULL;
  io.puts = host_puts;
  symmath_engine_init(&eng);
  sm_session_init(&s, &eng, io);
  for (i = 0; i < n; i++) {
    fputs("> ", stdout);
    fputs(lines[i], stdout);
    fputc('\n', stdout);
    sm_session_run_line(&s, lines[i]);
  }
  return 0;
}

typedef struct {
  const char* needle;
  bool seen;
} probe;

static int g_probes_n;

/* Captura de saida de UM fragmento -c para rotear depois: sucesso -> stdout,
 * falha -> stderr (o formato de erro existente nao muda). Overflow estoura
 * NOMEADAMENTE em vez de truncar (contrato da casa). */
static char g_cap[16384];
static size_t g_cap_n;
static bool g_cap_ovf;

static void cap_puts(void* user, const char* s) {
  size_t l = strlen(s);
  (void)user;
  if (g_cap_ovf) {
    return;
  }
  if (g_cap_n + l + 1u > sizeof(g_cap)) {
    g_cap_ovf = true;
    return;
  }
  memcpy(g_cap + g_cap_n, s, l + 1u);
  g_cap_n += l;
}

static void probe_puts(void* user, const char* s) {
  probe* ps = (probe*)user;
  int k;
  fputs(s, stdout);
  for (k = 0; k < g_probes_n; k++) {
    if (!ps[k].seen && strstr(s, ps[k].needle) != NULL) {
      ((probe*)user)[k].seen = true;
    }
  }
}

int main(int argc, char** argv) {
  sm_engine eng;
  sm_session s;
  sm_io io;
  int arg_i;
  int want_script = 0;
  int want_c = 0;
  const char* script_file = NULL;
  const char* c_code = NULL;
  for (arg_i = 1; arg_i < argc; arg_i++) {
    if (strcmp(argv[arg_i], "--script") == 0 && arg_i + 1 < argc) {
      want_script = 1;
      script_file = argv[++arg_i];
    } else if (strcmp(argv[arg_i], "-c") == 0 && arg_i + 1 < argc) {
      want_c = 1;
      c_code = argv[++arg_i];
    }
  }
  /* Precedencia DECIDIDA e registrada: -c e --script sao mutuamente exclusivos
   * (erro nomeado, exit 2) — silenciar uma das duas esconderia intencao. */
  if (want_script && want_c) {
    fprintf(stderr,
            "erro[sintaxe] coluna 1: '-c' e '--script' sao mutuamente "
            "exclusivos (escolha um)\n");
    return 2;
  }
  if (want_c) {
    static char frags[64][512];
    int nf;
    int failed = 0;
    int i;
    io.user = NULL;
    io.puts = cap_puts;
    symmath_engine_init(&eng);
    sm_session_init(&s, &eng, io);
    nf = sm_split_instructions(c_code, frags, 64);
    if (nf < 0) {
      fprintf(stderr,
              "erro[tamanho] coluna 1: codigo -c excede o limite de "
              "instrucoes/tamanho por fragmento\n");
      return 2;
    }
    for (i = 0; i < nf; i++) {
      sm_status st;
      bool frag_failed;
      g_cap_n = 0;
      g_cap_ovf = false;
      g_cap[0] = '\0';
      st = sm_session_run_line(&s, frags[i]);
      /* Regra de exit registrada: ABSENT eh ausencia HONESTA exibida com
       * sucesso (exit 0); recusa/invalida/limite/aborto contam como falha.
       * Roteamento POR FRAGMENTO: saida desta instrucao que falhou vai ao
       * stderr; fragmentos anteriores tiveram stdout seu. */
      frag_failed = (st != SYM_OP_OK && st != SYM_OP_ABSENT);
      if (frag_failed) {
        failed = 1;
      }
      if (g_cap_ovf) {
        fprintf(stderr,
                "erro[tamanho] coluna 1: saida do fragmento -c excedeu o "
                "buffer de captura\n");
        return 2;
      }
      fputs(g_cap, frag_failed ? stderr : stdout);
      if (s.quit_requested) {
        break;
      }
    }
    fflush(stdout);
    fflush(stderr);
    return failed ? 1 : 0;
  }
  static probe probes[] = {
    {"[exato]", false},      /* eval rotulado exato */
    {"ausente", false},      /* ausencia nomeada (lim 1/x em 0: does-not-exist) */
    {"recusado: operacao nao suportada", false}, /* recusa honesta do motor */
    {"<decidido>", false},   /* equivalencia rotulada */
    {"erro[sintaxe] coluna 3", false},
    {"add(mul(2,x),1)", false}, /* '_' reutiliza a ultima avaliacao (CLI 2+3) */
    {"a = 2x", false}           /* ':vars' lista bindings da sessao */
  };
  static const char* selftest[] = {
    "2x",                       /* -> [exato] eco canonico */
    "diff(x^2,x)",              /* derivada matematicamente conhecida: 2*x */
    "lim(1/x,x,0)",             /* inexistente bilateral => canal de ausencia */
    "intg(exp(x^2),x)",         /* sem primitiva elementar => recusa tipada */
    "x == x",                   /* equivalencia decidida: verdadeiro */
    "solve(x^2+1==0,x)",        /* raizes complexas com rotulo de status */
    "1+",                       /* erro de sintaxe com coluna 3 */
    "a = 2x",                   /* binding de sessao persiste ate o fim */
    "_ + 1",                    /* '_' = ultimo resultado avaliavel */
    ":vars",                    /* listagem de bindings no formato ':cmd' */
    "quit"
  };
  int i;
  int failed = 0;
  if (want_script) {
    FILE* f = fopen(script_file, "r");
    const char* lines[64];
    int n = 0;
    if (f == NULL) {
      fprintf(stderr, "abrir script falhou\n");
      return 2;
    }
    while (n < 64 && fgets(g_line, (int)sizeof(g_line), f) != NULL) {
      size_t l = strlen(g_line);
      if (l > 0 && g_line[l - 1] == '\n') {
        g_line[l - 1] = '\0';
      }
      lines[n++] = strdup(g_line);
    }
    fclose(f);
    return run_script(lines, n);
  }
  if (argc >= 2 && strcmp(argv[1], "--selftest") == 0) {
    g_probes_n = (int)(sizeof(probes) / sizeof(probes[0]));
    io.user = probes;
    io.puts = probe_puts;
    symmath_engine_init(&eng);
    sm_session_init(&s, &eng, io);
    for (i = 0; i < (int)(sizeof(selftest) / sizeof(selftest[0])); i++) {
      sm_session_run_line(&s, selftest[i]);
    }
    for (i = 0; i < g_probes_n; i++) {
      if (!probes[i].seen) {
        printf("SELFTEST FALHOU: esperava [%s]\n", probes[i].needle);
        failed = 1;
      }
    }
    printf("selftest %s\n", failed ? "FALHOU" : "ok");
    return failed;
  }
  /* REPL interativo via editor de linha do nucleo */
  {
    unsigned char buf[512];
    char banner[192];
    io.user = NULL;
    io.puts = host_puts;
    symmath_engine_init(&eng);
    sm_session_init(&s, &eng, io);
    /* [CLI-complete 6] cabecalho com versao/rev + contagem do catalogo + dica
     * (somente aqui: --script e --selftest permanecem sem banner). */
    sm_banner(banner, sizeof(banner));
    fputs(banner, stdout);
    fputc('\n', stdout);
    for (;;) {
      size_t n;
      size_t k;
      int eof;
      fputs("\n> ", stdout); /* prompt visivel antes do read bloqueante */
      fflush(stdout);
      n = fread(buf, 1, sizeof(buf), stdin);
      eof = feof(stdin);
      if (n == 0 && eof) {
        break;
      }
      for (k = 0; k < n; k++) {
        if (buf[k] == '\n') {
          buf[k] = '\r';
        }
      }
      sm_session_repl(&s, buf, n);
      if (s.quit_requested) {
        break;
      }
      if (eof) {
        break;
      }
    }
    /* EOF com delimitadores abertos = erro honesto nomeado, nunca silencio. */
    sm_session_eof(&s);
    fputc('\n', stdout);
  }
  return 0;
}