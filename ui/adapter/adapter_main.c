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
 *   smu_adapter --help         uso e codigos de saida; exit 0
 *   smu_adapter --version      versao/rev; exit 0
 *   -c/--script sem argumento  erro nomeado; exit 2 (antes caia no REPL)
 *
 * Portabilidade: em plataforma nova troque apenas fgets/printf daqui; o nucleo
 * continua sem stdio. */
#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L   /* fileno/isatty sob -std=c99 estrito */
#endif
#include "sym/engine.h"
#include "sym/session.h"
#include <stdio.h>
#include <stdlib.h>   /* malloc para dup_line */
#include <string.h>

/* [DIAG-STDIN] O hospede precisa saber se stdin e um TERMINAL de verdade. Sem isso a
 * diferenca entre "REPL vivo esperando teclas" e "processo que leu EOF na hora e morreu"
 * e invisivel: nos dois casos ele encerra sem erro visivel e as tecas do usuario seguem
 * para o shell. Reportado pelo dono sobre 1d27f98 ("digito x=1, aperto enter, nada
 * acontece"); toda reproducao por pipe funciona, logo o sintoma vive no console.
 * As guardas de plataforma ficam AQUI (hospede), nunca no nucleo C99 puro. */
#if defined(_WIN32)
#include <io.h>
/* [ECHO-CHANNEL] O hospede informa se o TERMINAL ja desenha a digitacao. So isto: nao alteramos o
 * modo do console (a tentativa anterior fez isso e calou o teclado — ver [ECHO-FULL] acima). Aqui
 * apenas lemos ENABLE_ECHO_INPUT e repassamos ao nucleo, que suprime o proprio eco de insercao. */
#define SM_HOST_ISATTY(fh) _isatty(fh)
#define SM_HOST_FILENO(fp) _fileno(fp)
#else
#include <unistd.h>
#define SM_HOST_ISATTY(fh) isatty(fh)
#define SM_HOST_FILENO(fp) fileno(fp)
#endif

/* true quando o console Windows tem echo LIGADO (situacao normal em cmd/PowerShell/WezTerm). Nisso
 * o nucleo deixa de ecoar a inserção e um unico autor desenha a linha: o driver. Fora do Windows
 * fica falso por conservadorismo — la o tty cuida do eco em modo canonical e medir isso exigiria
 * termios; o efeito eh apenas o comportamento historico (linha repetida no ENTER), nunca mudez. */
#if defined(_WIN32)
#include <windows.h>
#endif

/* Copia uma linha para heap com a mesma semantica de strdup, sem extensao de toolset.
 * Retorna NULL quando a capacidade falha — quem chama trata ausencia, nunca palpite. */
static char* dup_line(const char* text) {
  size_t len = strlen(text) + 1;
  char* copy = (char*)malloc(len);
  if (copy == NULL) {
    return NULL;
  }
  memcpy(copy, text, len);
  return copy;
}

static bool host_terminal_echoes(void) {
#if defined(_WIN32)
  HANDLE hin = GetStdHandle(STD_INPUT_HANDLE);
  DWORD mode = 0;
  if (hin == NULL || hin == INVALID_HANDLE_VALUE) {
    return false;
  }
  if (!GetConsoleMode(hin, &mode)) {
    return false; /* handle nao-console (pipe/script): o nucleo ecoa como sempre */
  }
  return (mode & ENABLE_ECHO_INPUT) != 0u;
#else
  return false;
#endif
}

#ifndef SMU_REV
#define SMU_REV ""
#endif

/* [ECHO-FULL] ECO DO TERMINAL PERMANECE LIGADO — decisao registrada apos medição na tela do dono.
 *
 * A tentativa anterior desligava ENABLE_ECHO_INPUT no console assumindo que o nucleo ecoaria cada
 * caractere por conta propria. Assuncao ERRADA: sm_edit_feed chama io->putc por caractere inserido
 * (lineedit.c), mas repl_putc ACUMULA esse eco num chunk e so o despeja no ENTER (session.c). Com o
 * driver calado digitar nao produzia NENHUM caractere visivel — o sintoma reportado ("quando digito
 * nao aparece nada"). Visibilidade volta primeiro; a duplicacao fica registrada como custo conhecido.
 *
 * Consertar a duplicacao exige CONINPE/termios em modo RAW com renderizacao propia (cursor,
 * backspace, historico) ou um canal separado para o eco de insercao. Ambas mudam semantica de
 * entrada, entao nao se faz de passagem — decisao donos, nao ajuste cosmético. */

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

/* Modo -c: executa instrucoes da linha de comando (captura por fragmento).
 * Extraido de main() (P4) sem mudar ordem, roteamento ou regra de exit. */
static int run_c_mode(const char* c_code) {
  sm_engine eng;
  sm_session s;
  sm_io io;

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

/* Modo --script: le o arquivo linha a linha e delega a run_script. */
static int run_script_file(const char* script_file) {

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
    /* [PORT-Msvc] strdup e POSIX: sob MSVC vira aviso C4996 e o build usa /WX. Trocar por cópia
     * explicita (mesma semântica, nenhuma extensão): aloca e copia o texto da linha. */
    lines[n++] = dup_line(g_line);
  }
  fclose(f);
  return run_script(lines, n);
}

/* Modo --selftest: script fixo com sondas; exit!=0 em falha. */
static int run_selftest(void) {
  sm_engine eng;
  sm_session s;
  sm_io io;
  int i;
  int failed = 0;
static probe probes[] = {
  {"[exato]", false},      /* eval rotulado exato */
  {"<exists> complex-infinity", false},  /* lim(1/x) em 0 bilateral: polo impar -> infinito complexo [C-F01] */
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
  "intg(exp(x^3),x)",         /* sem primitiva elementar => recusa tipada (exp(x^2) fecha via erfi) */
  "x == x",                   /* equivalencia decidida: verdadeiro */
  "solve(x^2+1==0,x)",        /* raizes complexas com rotulo de status */
  "1+",                       /* erro de sintaxe com coluna 3 */
  "a = 2x",                   /* binding de sessao persiste ate o fim */
  "_ + 1",                    /* '_' = ultimo resultado avaliavel */
  ":vars",                    /* listagem de bindings no formato ':cmd' */
  "quit"
};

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

/* Modo --doctor: descreve o ambiente de entrada sem consumir stdin. */
static int run_doctor(const char* argv0) {

  int in_tty = SM_HOST_ISATTY(SM_HOST_FILENO(stdin)) ? 1 : 0;
  int out_tty = SM_HOST_ISATTY(SM_HOST_FILENO(stdout)) ? 1 : 0;
  printf("doctor sm-ui rev=%s\n", SMU_REV);
  printf("  argv0         : %s\n", argv0);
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
  }  return 0;
}

/* Modo --help: uso dos modos que main() reconhece, em stdout, exit 0.
 * So argv[1] (como --selftest/--doctor): -c/--script em qualquer
 * posicao tem precedencia, e --probe continua sendo flag do REPL. */
static int run_help(void) {
  printf("sm-ui -- uso\n");
  printf("  smu                        REPL interativo (linhas do stdin)\n");
  printf("  smu -c \"codigo\"          executa codigo e sai (exit 0 sucesso, 1 falha de avaliacao)\n");
  printf("  smu --script arquivo       executa as linhas de arquivo e sai (exit 2 se abrir falhar)\n");
  printf("  smu --selftest             script fixo de verificacoes\n");
  printf("  smu --doctor               diagnostico do ambiente de entrada\n");
  printf("  smu --probe                REPL com registro de bytes brutos em stderr\n");
  printf("  smu --help                 este uso\n");
  printf("  smu --version              versao/rev\n");
  printf("  -c e --script sao mutuamente exclusivos (exit 2); -c/--script sem argumento tambem eh exit 2.\n");
  return 0;
}

/* Modo --version: versao + rev quando o build a carimbou (SMU_REV). */
static int run_version(void) {
  if (SMU_REV[0] != '\0') {
    printf("sm-ui 0.1 (rev %s)\n", SMU_REV);
  } else {
    printf("sm-ui 0.1\n");
  }
  return 0;
}

/* REPL interativo via editor de linha do nucleo. */
static int run_repl(int argc, char** argv) {
  sm_engine eng;
  sm_session s;
  sm_io io;
  int arg_i;
  for (arg_i = 1; arg_i < argc; arg_i++) {
    if (strcmp(argv[arg_i], "--probe") == 0) {
      g_probe_stdin = 1;
    }
  }
  size_t lines_read = 0;
  char banner[192];
  static unsigned char host_line[513]; /* 512 + NUL: espelha SYM_UI_MAX_LINE */
  io.user = NULL;
  io.puts = g_probe_stdin ? probe_echo_puts : host_puts;
  symmath_engine_init(&eng);
  sm_session_init(&s, &eng, io);
  s.echo_external = host_terminal_echoes(); /* [ECHO-CHANNEL] um unico autor visivel da digitacao */
  /* [CLI-complete 6] cabecalho com versao/rev + contagem do catalogo + dica
   * (somente aqui: --script e --selftest permanecem sem banner). */
  sm_banner(banner, sizeof(banner));
  fputs(banner, stdout);
  fputc('\n', stdout);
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
      /* [REPL-E2] Marque de "o terminador desta linha ja foi DESCARTADO POR NOME": quando o
       * excedente de tamanho engole o CR, o buffer restante nao e mais uma linha digitada —
       * eh restos de uma linha oversized Ja nomeadamente descartada. Ressuscitar esses restos no
       * EOF criaria uma segunda avaliacao do mesmo Conteudo (medido: corpus 145 passava a
       * publicar 'binding expression too long' colado ao eco). Face legada byte-a-byte. */
      bool terminator_dropped = false;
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
          terminator_dropped = true; /* inclusive quando o byte perdido era o proprio CR */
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
          /* [REPL-E2] Linha pendente no EOF: o editor do nucleo (sm_edit_feed) so COMPLETA linha
           * em ENTER; entregar 'got' bytes SEM terminador nao avaliava NADA. Medido RED:
           * printf '2+' caia em "stdin sem dado e sem terminal: nada foi avaliado" enquanto
           * '2+\n' publicava 'erro[sintaxe] coluna 3: unexpected token' — dados do usuario se
           * perdiam em silencio (audit E2). O hospede agora fecha a linha com CR exatamente como
           * se o Enter tivesse sido digitado: MESMA saida nomeada, MESMO contador de linhas,
           * sessoes multi-linha normais intactas (o laço de cima nao muda).
           *
           * EXCECAO legada preservada byte-a-byte (corpus 145): quando o excedente de tamanho ja
           * comeu o CR desta linha (terminator_dropped), os bytes restantes sao RESTOS de uma
           * linha oversized JA nomeadamente descartada. Reentrega sem terminador = face atual
           * intacta (o eco visivel que o golden pinou sai daqui); fecha-la geraria uma segunda
           * avaliacao do mesmo conteudo ('binding expression too long' colado ao eco — medido).
           *
           * Espaco garantido por construcao: host_line tem 513 = SYM_UI_MAX_LINE + 1 e o laço so
           * armazena enquanto got <= 511, logo got <= 512 e o indice 'got' e sempre o slot NUL
           * disponivel — nenhum byte de conteudo e tocado e nada estoura.
           * Texto digitado sem Enter no fim do fluxo: entregue como linha para o parser decidir
           * honestamente (erro com coluna) em vez de sumir. */
          const bool close_pending_line = !terminator_dropped;
          if (close_pending_line) {
            host_line[got++] = '\r'; /* CR == ENTER na normalizacao ja aplicada no laço de cima */
          }
          sm_session_repl(&s, host_line, got);
          if (close_pending_line) {
            lines_read++; /* a linha pendente entrou na contagem como qualquer outra */
          }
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
  fputc('\n', stdout);

  return 0;
}

int main(int argc, char** argv) {
  int arg_i;
  int want_script = 0;
  int want_c = 0;
  const char* missing_arg = NULL;
  const char* script_file = NULL;
  const char* c_code = NULL;
  for (arg_i = 1; arg_i < argc; arg_i++) {
    if (strcmp(argv[arg_i], "--script") == 0) {
      if (arg_i + 1 < argc) {
        want_script = 1;
        script_file = argv[++arg_i];
      } else if (missing_arg == NULL) {
        missing_arg = "--script";
      }
    } else if (strcmp(argv[arg_i], "-c") == 0) {
      if (arg_i + 1 < argc) {
        want_c = 1;
        c_code = argv[++arg_i];
      } else if (missing_arg == NULL) {
        missing_arg = "-c";
      }
    }
  }
  /* -c/--script sem argumento: erro nomeado, exit 2 — antes a guarda
   * `arg_i + 1 < argc` deixava o comando cair no REPL e ler o stdin. */
  if (missing_arg != NULL) {
    fprintf(stderr, "erro[sintaxe] coluna 1: '%s' requer um argumento\n", missing_arg);
    return 2;
  }
  /* Precedencia DECIDIDA e registrada: -c e --script sao mutuamente exclusivos
   * (erro nomeado, exit 2) - silenciar uma das duas esconderia intencao. */
  if (want_script && want_c) {
    fprintf(stderr,
            "erro[sintaxe] coluna 1: '-c' e '--script' sao mutuamente "
            "exclusivos (escolha um)\n");
    return 2;
  }
  if (want_c) {
    return run_c_mode(c_code);
  }
  if (want_script) {
    return run_script_file(script_file);
  }
  if (argc >= 2 && strcmp(argv[1], "--selftest") == 0) {
    return run_selftest();
  }
  if (argc >= 2 && strcmp(argv[1], "--doctor") == 0) {
    return run_doctor(argv[0]);
  }
  if (argc >= 2 && strcmp(argv[1], "--help") == 0) {
    return run_help();
  }
  if (argc >= 2 && strcmp(argv[1], "--version") == 0) {
    return run_version();
  }
  return run_repl(argc, argv);
}
