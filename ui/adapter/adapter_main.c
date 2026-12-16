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

/* [DIAG-STDIN] O hospede precisa saber se stdin e um TERMINAL de verdade. Sem isso a
 * diferenca entre "REPL vivo esperando teclas" e "processo que leu EOF na hora e morreu"
 * e invisivel: nos dois casos ele encerra sem erro visivel e as tecas do usuario seguem
 * para o shell. Reportado pelo dono sobre 1d27f98 ("digito x=1, aperto enter, nada
 * acontece"); toda reproducao por pipe funciona, logo o sintoma vive no console.
 * As guardas de plataforma ficam AQUI (hospede), nunca no nucleo C99 puro. */
#if defined(_WIN32)
#include <io.h>
#define SM_HOST_ISATTY(fh) _isatty(fh)
#define SM_HOST_FILENO(fp) _fileno(fp)
#else
#include <unistd.h>
#define SM_HOST_ISATTY(fh) isatty(fh)
#define SM_HOST_FILENO(fp) fileno(fp)
#endif

#ifndef SMU_REV
#define SMU_REV ""
#endif

/* [ECHO-DEDUP] O editor de linha do nucleo Ecoa cada caractere por conta propria (e redesenha em
 * backspace/historico/Ctrl+C). Num console Windows o driver ALSO ecoa o que e digitado, entao cada
 * linha aparecia duas vezes: o terminal mostra durante a digitação e o nucleo repete no ENTER
 * (medido na tela do dono: "> intg(...)" seguido da mesma linha antes do resultado). Desligar
 * ENABLE_ECHO_INPUT no hospede deixa UM unico autor do eco — o editor — sem tocar no nucleo.
 *
 * ESCOPO DELIBERADO: apenas ECHO. ENABLE_PROCESSED_INPUT fica como esta, preservando o Ctrl+C do
 * sistema para derrubar um REPL travado; o Ctrl+C que aborta a continuacao multilinha continua
 * disponivel quando o byte 0x03 chega (pipes, scripts, consoles sem processamento).
 * Portabilidade: fora do Windows as duas funcoes sao inertes — la o terminal ja trabalha em modo
 * canonical com eco controlado pelo tty, e mexer nisso exigiria termios (fora do escopo deste fix). */
#if defined(_WIN32)
#include <windows.h>
static HANDLE g_console_in = INVALID_HANDLE_VALUE;
static DWORD g_saved_mode = 0;
static bool g_echo_was_on = false;

static void host_disable_console_echo(void) {
  DWORD mode;
  g_console_in = GetStdHandle(STD_INPUT_HANDLE);
  if (g_console_in == NULL || g_console_in == INVALID_HANDLE_VALUE) {
    return; /* sem console: nada a desligar (pipes, --script, CI) */
  }
  if (!GetConsoleMode(g_console_in, &mode)) {
    return; /* handle nao-console: ausencia nomeada por comportamento, nunca suposicao */
  }
  g_saved_mode = mode;
  g_echo_was_on = (mode & ENABLE_ECHO_INPUT) != 0u;
  if (g_echo_was_on) {
    SetConsoleMode(g_console_in, mode & ~ENABLE_ECHO_INPUT);
  }
}

static void host_restore_console_echo(void) {
  if (g_console_in != INVALID_HANDLE_VALUE && g_echo_was_on) {
    SetConsoleMode(g_console_in, g_saved_mode); /* devolve o estado que encontramos */
    g_echo_was_on = false;
  }
}
#else
static void host_disable_console_echo(void) {}
static void host_restore_console_echo(void) {}
#endif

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

/* [STDIN-PROBE] Registra os bytes BRUTOS que o host recebe antes de entrega-los ao nucleo.
 *
 * Por que existe: o sintoma reportado pelo dono (digitar + Enter sem resposta em console
 * real, com stdin/stdout isatty = sim) nao reproduz por pipe — logo a duvida restante eh
 * QUAIS BYTES chegam do terminal. Sem este registro cada tentativa e uma opiniao; com ele a
 * resposta e um registro hexadecimal lido na tela. Vai para stderr para nao se misturar
 * com a saida do REPL e poder ser desligado a qualquer momento (--probe nao muda nada
 * alem disto: o processamento continua identico). */
static int g_probe_stdin;

/* [STDIN-PROBE / PARTE 2] Com --probe ativo, cada bloco que a SESSAO emite tambem vai ao
 * stderr rotulado. Sem isto o registro só prova que os bytes entraram; com ele fica visivel
 * se o nucleo respondeu (e o que respondeu), separando "terminal nao entrega" de
 * "sessao calada" - duas causas que produziam exatamente a mesma tela muda.
 * Nome distinto de probe_puts() do --selftest (que ja existia): colisao de simbolo
 * parava o build com -Werror, e reusar o nome sugeria semantics que nao é a mesma. */
static void probe_echo_puts(void* user, const char* s) {
  (void)user;
  fputs(s, stdout);
  fprintf(stderr, "[probe] sessao disse: %s", s);
  fflush(stderr);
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
    /* [PRETTY] Needle re-ancorada quando a apresentacao passou a publicar infix por padrao
     * (SYM_UI_PRETTY_DEFAULT=1): o slot '_' continua reutilizando a ultima avaliacao, mas a saida
     * vem legivel ('2 * x + 1'). O pin manteve-se ESTRITAMENTE tao forte: mesma linha do script,
     * mesmo fato provado (reuso de '_'), so com a forma hoje documentada. Medido no binario apos a
     * troca: 'add(mul(2,x),1)' deixou de aparecer; '2 * x + 1' aparece exatamente uma vez. */
    /* [PRETTY-NEUTRAL] Slot do '_' preenchido conforme a apresentacao ativa (ver mais abaixo):
     * uma string fixa aqui acoplaria o pin ao default e quebraria -DSMU_PRETTY_DEFAULT=OFF. */
    {NULL, false},
    {"a = 2x", false}        /* ':vars' lista bindings da sessao */
  };
  static const char* selftest[] = {
    "2x",                       /* -> [exato] eco na forma de apresentacao (infix por padrao) */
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
    /* [PRETTY-NEUTRAL] O fato provado aqui e 'o slot _ reutiliza a ultima avaliacao'; a FORMA com
     * que isso aparece depende da apresentacao ligada. Fixar uma so string acoplaria o pin ao
     * default e quebraria builds com -DSMU_PRETTY_DEFAULT=OFF (medido: smoke_adapter falhava nesse
     * build exatamente por isso). Logo a needle e escolhida pelo estado real da sessao: mesma
     * evidencia, sem dependencia do formato. */
    {
      int k;
      for (k = 0; k < g_probes_n; k++) {
        if (probes[k].needle == NULL) {
          probes[k].needle = s.ropts.pretty ? "2 * x + 1" : "add(mul(2,x),1)";
        }
      }
    }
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
  /* [DIAG-STDIN] --doctor: descreve o ambiente de entrada ANTES de qualquer leitura
   * bloqueante. Separa, com dado e nao com palpite, tres causas do sintoma "digito e nao
   * responde": (a) stdin nao e terminal (pipe/redirecionamento/shell que fecha a entrada);
   * (b) stdout nao e terminal (saida capturada); (c) terminal ok, entao o problema esta no
   * processamento das linhas. NAO consome stdin: roda e le. */
  for (arg_i = 1; arg_i < argc; arg_i++) {
    if (strcmp(argv[arg_i], "--probe") == 0) {
      g_probe_stdin = 1;
    }
  }
  if (argc >= 2 && strcmp(argv[1], "--doctor") == 0) {
    int in_tty = SM_HOST_ISATTY(SM_HOST_FILENO(stdin)) ? 1 : 0;
    int out_tty = SM_HOST_ISATTY(SM_HOST_FILENO(stdout)) ? 1 : 0;
    printf("doctor sm-ui rev=%s\n", SMU_REV);
    printf("  argv0         : %s\n", argv[0]);
    printf("  stdin  isatty : %s\n", in_tty ? "sim (terminal)" : "NAO (pipe/arquivo/nulo)");
    printf("  stdout isatty : %s\n", out_tty ? "sim (terminal)" : "NAO (capturado)");
    if (!in_tty) {
      printf("  diagnostico    : stdin nao e terminal - o REPL le EOF na hora e encerra; suas\n");
      printf("                   tecas vao para o shell, o que parece que nao responde ao Enter.\n");
      printf("  uso correto    : smu                    (interativo, dentro de um terminal)\n");
      printf("                  smu -c [codigo]         (uma instrucao, em qualquer contexto)\n");
      printf("                  smu --script arquivo   (linhas de um arquivo)\n");
    } else {
      printf("  proximo passo   : rode smu e digite; se ainda assim nao houver resposta, o\n");
      printf("                   suspect restante eh o processamento de linha (nucleo).\n");
    }
    return 0;
  }

  /* REPL interativo via editor de linha do nucleo */
  {
    size_t lines_read = 0;
    char banner[192];
    static unsigned char host_line[513]; /* 512 + NUL: espelha SYM_UI_MAX_LINE */
    io.user = NULL;
    io.puts = g_probe_stdin ? probe_echo_puts : host_puts;
    symmath_engine_init(&eng);
    sm_session_init(&s, &eng, io);
    /* [CLI-complete 6] cabecalho com versao/rev + contagem do catalogo + dica
     * (somente aqui: --script e --selftest permanecem sem banner). */
    sm_banner(banner, sizeof(banner));
    fputs(banner, stdout);
    fputc('\n', stdout);
    /* [ECHO-DEDUP] Um unico autor do eco a partir daqui: o editor do nucleo. */
    host_disable_console_echo();
    for (;;) {
      fputs("\n> ", stdout); /* prompt visivel antes do read bloqueante */
      fflush(stdout);
      /* [REPL-READ / CAUSA RAIZ DO "DIGITO E NAO RESPONDE"] getchar() caractere a caractere,
       * mas entrega da SESSAO uma linha INTEIRA por vez. Duas armadilhas, ambas medidas:
       *
       *  (1) O hospede lia com fread(buf, 1, 512, stdin). fread faz LOOP interno ate completar
       *      os 512 bytes ou tocar EOF; num console o Enter entrega ~4 bytes e o fread segue
       *      pedindo o restante - o processo ficava parado COM o prompt na tela e o eco do
       *      terminal funcionando, exatamente o sintoma reportado pelo dono. Por pipe o teste
       *      passava porque fechar o stdin liberava o fread (tudo respondia de uma vez no fim),
       *      o que mascarava o defeito em qualquer automacao.
       *  (2) Entregar byte a byte a sm_session_repl() tambem nao serve: ela chama
       *      sm_edit_reset() NO INICIO de cada chamada, logo cada caractere apagava a linha
       *      acumulada e o ENTER completava linha VAZIA (medido: '1+1' + CR sem nenhuma saida,
       *      enquanto --script e -c avaliam a mesma linha normalmente). Da regra que vale:
       *      getchar() responde no Enter; o nucleo recebe a linha completa, com o CR junto.
       *
       * Excedente de tamanho e chamado por nome, nunca truncamento silencioso. */
      {
        int eof_seen = 0;
        size_t got = 0;
        for (;;) {
          int c = getchar();
          unsigned char b;
          if (c == EOF) {
            eof_seen = 1;
            break;
          }
          b = (unsigned char)c;
          if (b == '\n') {
            b = '\r'; /* normalizacao herdada: o editor trata CR como ENTER */
          }
          if (g_probe_stdin) {
            fprintf(stderr, "[probe] byte %02X\n", (unsigned)b);
            fflush(stderr);
          }
          if (got + 1u >= sizeof(host_line)) {
            fputs("\ntamanho: linha excede o buffer do hospede; byte extra descartado por nome\n",
                  stdout);
            continue;
          }
          host_line[got++] = b;
          if (b != '\r') {
            continue;
          }
          /* Linha completa (CR incluido): entrega unica ao nucleo. */
          sm_session_repl(&s, host_line, got);
          got = 0;
          lines_read++;
          /* Fim de linha = fim de resposta visivel: flush imediato, pois stdout fora de terminal
           * e buffersado por completo (sem isto a saida so sairia no proximo prompt). */
          fflush(stdout);
          break;
        }
        if (eof_seen) {
          if (got > 0u) {
            /* Texto digitado sem Enter no fim do fluxo: entregue como linha para o parser decidir
             * honestamente (erro com coluna) em vez de sumir. */
            sm_session_repl(&s, host_line, got);
            got = 0;
            fflush(stdout);
          }
          if (lines_read == 0u) {
            /* [DIAG-STDIN] ausencia nomeada, nunca silencio. */
            if (!SM_HOST_ISATTY(SM_HOST_FILENO(stdin))) {
              fputs("\nstdin sem dado e sem terminal: nada foi avaliado.\n", stdout);
              fputs("rode 'smu --doctor' para o diagnostico do ambiente de entrada.\n", stdout);
            } else {
              fputs("\nEOF antes de qualquer linha digitada: nada foi avaliado.\n", stdout);
              fputs("se foi acidental (Ctrl+Z), rode de novo; 'smu --doctor' mostra o ambiente.\n",
                    stdout);
            }
          }
          break; /* EOF encerra o REPL (quit tambem ja saiu pelo ramo abaixo) */
        }
        if (s.quit_requested) {
          break;
        }
      }
    }
    /* EOF com delimitadores abertos = erro honesto nomeado, nunca silencio. */
    sm_session_eof(&s);
    host_restore_console_echo(); /* devolve o console ao estado encontrado, sempre */
    fputc('\n', stdout);
  }
  return 0;
}