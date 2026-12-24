/* corpus_runner.c - runner do corpus REPL (arquivo.in.txt redirecionado via stdin ao processo).
 *
 * Missao: cada par de teste e um ARQUIVO de entrada redirecionado via stdin ao processo
 * do REPL; o stdout capturado e normalizado (banner com rev do git, prompts "> "/"... ",
 * CRLF, linhas vazias - ruido nao-matematico) e comparado com o golden .expect.txt da casa.
 * Na divergencia imprime a PRIMEIRA linha que difere, mais stderr e codigo de saida do
 * processo - diagnostico, nunca silencio.
 *
 * Modos:
 *   corpus_runner IN EXPECT EXE SUFFIX            compara (ctest usa este modo)
 *   corpus_runner IN EXPECT EXE SUFFIX --record   grava o normalizado em EXPECT
 *                                                 (ferramenta OFFLINE de regeneracao do
 *                                                 golden; ctest NUNCA chama --record)
 *
 * Normalizacao aplicada antes da Comparacao (regras registradas no INDEX.md do corpus):
 *   1. CRLF vira LF;
 *   2. primeira linha-banner "sm-ui ..." cai fora (carrega a rev do git: muda a cada commit);
 *   3. prompts "> " e de continuacao "... " removidos como prefixo de linha;
 *   4. bordas aparadas e linhas vazias descartadas.
 * O conteudo MATEMATICO das linhas sobrevive intacto: so a apresentacao e tocada.
 *
 * C99 puro, sem libc-exotica: mesma disciplina do hospede adapter_main.c. Os arquivos
 * temporarios levam SUFFIX para permitsiveis execucoes paralelas de ctest -jN.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXPATH 1024
#define BUF_CAP (1 << 20) /* 1 MiB por stream capturado: estouro e nomeado, nunca silencioso */

typedef struct {
  char* data;
  size_t len;
} blob;

static void die(const char* msg) {
  fprintf(stderr, "corpus_runner: %s\n", msg);
  exit(2);
}

static blob read_file(const char* path) {
  FILE* f = fopen(path, "rb");
  blob b;
  b.data = NULL;
  b.len = 0;
  if (f == NULL) {
    return b;
  }
  b.data = (char*)malloc(BUF_CAP);
  if (b.data == NULL) {
    fclose(f);
    die("memoria insuficiente para ler arquivo");
  }
  b.len = fread(b.data, 1, BUF_CAP - 1, f);
  if (ferror(f)) {
    fclose(f);
    die("erro de leitura");
  }
  fclose(f);
  b.data[b.len] = '\0';
  return b;
}

/* Devolve um NOVO buffer com a captura normalizada (regras do cabecalho). */
static char* normalize(const char* src) {
  size_t cap = strlen(src) + 1;
  char* out = (char*)malloc(cap);
  size_t oi = 0;
  const char* p = src;
  int first = 1;
  if (out == NULL) {
    die("memoria insuficiente na normalizacao");
  }
  if (strncmp(p, "sm-ui ", 6) == 0) {
    const char* nl = strchr(p, '\n');
    p = (nl != NULL) ? nl + 1 : p + strlen(p); /* banner: linha inteira fora */
    first = 0;
  }
  for (;;) {
    const char* eol = strchr(p, '\n');
    size_t line_len = (eol != NULL) ? (size_t)(eol - p) : strlen(p);
    char* line = (char*)malloc(line_len + 1);
    size_t b, e;
    if (line == NULL) {
      free(out);
      die("memoria insuficiente na normalizacao");
    }
    memcpy(line, p, line_len);
    line[line_len] = '\0';
    /* prompts como prefixo de linha: "> ..." e "... ..." */
    if (strncmp(line, "> ", 2) == 0) {
      memmove(line, line + 2, line_len - 1);
      line[line_len - 2] = '\0';
      line_len -= 2;
    }
    if (strncmp(line, "... ", 4) == 0) {
      memmove(line, line + 4, line_len - 3);
      line[line_len - 3] = '\0';
      line_len -= 3;
    }
    /* aparar bordas: espaco, tab E CR. O CR que fecha cada linha do console Windows cai
     * aqui (a captura inteira passa por esta funcao; nao ha segunda via de normalizacao).
     * Linha composta so de branco/CR vira vazia e e descartada (regra 4 do cabecalho). */
    b = 0;
    e = line_len;
    while (b < e && (line[b] == ' ' || line[b] == '\t' || line[b] == '\r')) b++;
    while (e > b && (line[e - 1] == ' ' || line[e - 1] == '\t' || line[e - 1] == '\r')) e--;
    if (e > b) {
      if (oi + (e - b) + 2 > cap) {
        free(line);
        free(out);
        die("normalizacao excedeu a capacidade (estouramento nomeado)");
      }
      if (oi != 0) out[oi++] = '\n';
      memcpy(out + oi, line + b, e - b);
      oi += e - b;
      out[oi] = '\0';
      first = 0;
    }
    free(line);
    if (eol == NULL) break;
    p = eol + 1;
  }
  (void)first;
  return out;
}

/* Compara expect vs obtido ate a PRIMEIRA divergencia e a reporta com numero de linha. */
static void report_first_divergence(const char* exp, const char* got) {
  int line_no = 1;
  for (;;) {
    const char* el = strchr(exp, '\n');
    size_t elen = el ? (size_t)(el - exp) : strlen(exp);
    const char* gl = strchr(got, '\n');
    size_t glen = gl ? (size_t)(gl - got) : strlen(got);
    int eos_e = (el == NULL);
    int eos_g = (gl == NULL);
    if (elen == glen && (elen == 0 || strncmp(exp, got, elen) == 0)) {
      /* linha igual: avanca nas duas */
    } else {
      printf("PRIMEIRA DIVERGENCIA na linha %d:\n", line_no);
      printf("  esperado: %.*s\n", (int)elen, exp);
      printf("  obtido  : %.*s\n", (int)glen, got);
      return;
    }
    exp += elen + 1;
    got += glen + 1;
    line_no++;
    if (eos_e || eos_g) {
      printf("PRIMEIRA DIVERGENCIA na linha %d: uma das saidas TERMINA antes\n", line_no);
      printf("  esperado terminava em: %s\n", eos_e ? "<fim>" : exp);
      printf("  obtido terminava em:   %s\n", eos_g ? "<fim>" : got);
      return;
    }
  }
}

int main(int argc, char** argv) {
  const char* in_path;
  const char* expect_path;
  const char* exe_path;
  const char* suffix;
  int record = 0;
  char cmd[MAXPATH * 4 + 128];
  char out_path[MAXPATH + 32];
  char err_path[MAXPATH + 32];
  blob got;
  blob err;
  int rc;

  if (argc == 5) {
    in_path = argv[1]; expect_path = argv[2]; exe_path = argv[3]; suffix = argv[4];
  } else if (argc == 6 && strcmp(argv[5], "--record") == 0) {
    in_path = argv[1]; expect_path = argv[2]; exe_path = argv[3]; suffix = argv[4];
    record = 1;
  } else {
    fprintf(stderr,
            "uso: corpus_runner IN EXPECT EXE SUFFIX [--record]\n"
            "--record e ferramenta OFFLINE de regeneracao do golden; ctest nao o usa.\n");
    return 2;
  }

  sprintf(out_path, "corpus_out_%s.tmp", suffix);
  sprintf(err_path, "corpus_err_%s.tmp", suffix);
  /* Redirecao literal pedida pela missao: stdin <- arquivo de entrada do caso.
   * O par de quotes EXTERNAS extras e obrigatorio sob Windows: system() entrega a string a
   * "cmd /c", que descarta a primeira e a ultima quote da linha; sem esta camada os
   * caminhos quoted viram sintaxe invalida (medido: 'sintaxe de nome de arquivo incorreta').
   * Sob POSIX (sh), as quotes duplas fundem a linha inteira num unico nome de arquivo
   * ("not found"); la usa-se a forma simples com quotes simples. */
#if defined(_WIN32)
  sprintf(cmd, "\"\"%s\" < \"%s\" > \"%s\" 2> \"%s\"\"",
          exe_path, in_path, out_path, err_path);
#else
  sprintf(cmd, "\"%s\" < \"%s\" > \"%s\" 2> \"%s\"",
          exe_path, in_path, out_path, err_path);
#endif
  rc = system(cmd);
  if (rc != 0) {
    printf("FALHA: processo terminou com codigo %d (esperado 0)\n", rc);
    err = read_file(err_path);
    if (err.data != NULL && err.len > 0) {
      printf("--- stderr ---\n%s\n--------------\n", err.data);
      free(err.data);
    }
    remove(out_path);
    remove(err_path);
    return 1;
  }

  got = read_file(out_path);
  err = read_file(err_path);
  remove(out_path);
  remove(err_path);
  if (got.data == NULL) {
    die("nao foi possivel ler a captura de stdout");
  }
  {
    char* norm = normalize(got.data);
    free(got.data);
    got.data = norm;
    got.len = strlen(norm);
  }

  /* [DETERMINISMO] Segunda execucao obrigatoria do MESMO stdin: o stdout normalizado deve ser
   * BYTE-A-BYTE identico ao da primeira (regra da missao de expansao do corpus). Ruído de
   * apresentacao ja foi normalizado antes desta comparacao; o que sobra e conteudo puro do REPL.
   * Falha aqui reprova o caso com diagnostico proprio (divergencia entre duas executacoes do
   * mesmo processo sobre a mesma entrada nunca e aceita como dourado). */
  {
    char cmd2[MAXPATH * 4 + 128];
    char out2_path[MAXPATH + 32];
    char err2_path[MAXPATH + 32];
    blob got2;
    blob err2;
    int rc2;
    sprintf(out2_path, "corpus_out2_%s.tmp", suffix);
    sprintf(err2_path, "corpus_err2_%s.tmp", suffix);
#if defined(_WIN32)
    sprintf(cmd2, "\"\"%s\" < \"%s\" > \"%s\" 2> \"%s\"\"",
            exe_path, in_path, out2_path, err2_path);
#else
    sprintf(cmd2, "\"%s\" < \"%s\" > \"%s\" 2> \"%s\"",
            exe_path, in_path, out2_path, err2_path);
#endif
    rc2 = system(cmd2);
    got2 = read_file(out2_path);
    err2 = read_file(err2_path);
    remove(out2_path);
    remove(err2_path);
    if (rc2 != 0) {
      printf("FALHA DETERMINISMO: segunda execucao terminou com codigo %d (primeira: %d)\n", rc2, rc);
      return 1;
    }
    if (got2.data == NULL) {
      die("nao foi possivel ler a captura de stdout da segunda execucao");
    }
    {
      char* norm2 = normalize(got2.data);
      free(got2.data);
      got2.data = norm2;
    }
    if (strcmp(got.data, got2.data) != 0) {
      printf("FALHA DETERMINISMO: stdout Normalizado difere entre duas executacoes da mesma entrada\n");
      report_first_divergence(got.data, got2.data);
      if (err2.data != NULL && err2.len > 0) {
        printf("--- stderr da segunda execucao ---\n%s\n--------------------------\n", err2.data);
      }
      free(got.data);
      free(got2.data);
      free(err.data);
      if (err2.data != NULL) free(err2.data);
      return 1;
    }
    free(got2.data);
    if (err2.data != NULL) free(err2.data);
  }

  if (record) {
    FILE* f = fopen(expect_path, "wb");
    if (f == NULL) {
      die("--record: nao consegui abrir o expect para escrita");
    }
    fwrite(got.data, 1, got.len, f);
    fputc('\n', f);
    fclose(f);
    printf("gravado: %s (%lu bytes normalizados)\n", expect_path, (unsigned long)got.len);
    free(got.data);
    if (err.data != NULL) free(err.data);
    return 0;
  }

  {
    blob exp = read_file(expect_path);
    size_t n;
    if (exp.data == NULL) {
      printf("FALHA: expect ausente: %s\n", expect_path);
      free(got.data);
      if (err.data != NULL) free(err.data);
      return 1;
    }
    n = strlen(exp.data);
    if (n > 0 && exp.data[n - 1] == '\n') {
      exp.data[n - 1] = '\0'; /* --record grava com newline final; comparacao sem ele */
    }
    if (strcmp(exp.data, got.data) != 0) {
      printf("FALHA: divergencia contra o golden %s\n", expect_path);
      report_first_divergence(exp.data, got.data);
      if (err.data != NULL && err.len > 0) {
        printf("--- stderr do REPL ---\n%s\n--------------------------\n", err.data);
      }
      printf("--- stdout capturado (normalizado) ---\n%s\n--------------------------------------\n",
             got.data);
      free(exp.data);
      free(got.data);
      if (err.data != NULL) free(err.data);
      return 1;
    }
    free(exp.data);
  }
  free(got.data);
  if (err.data != NULL) {
    /* stderr nao-com-vazio com rc==0 e fato registrado no log, mas nao reprova: o contrato
     * publico do REPL e o stdout; stderr carrega diagnosticos de ambiente (--probe). */
    free(err.data);
  }
  return 0;
}