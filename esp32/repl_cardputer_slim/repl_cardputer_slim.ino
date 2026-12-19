/* repl_cardputer_slim.ino - REPL SymMath COMPLETO para M5Stack Cardputer ADV.
 * Entrada pelo teclado; saida na TELA (com wrap + rolagem estilo terminal) e no serial.
 * Biblioteca SymMath linkada (perfil embarcado: sem excecoes, sem iostream).
 */
#include <M5Cardputer.h>
#include "sym/session.h"

extern "C" void symmath_engine_init(sm_engine* eng);

static sm_engine g_eng;
static sm_session g_sess;
static bool g_ready = false;
static bool g_screen_ready = false;

static char g_buf[SYM_UI_MAX_LINE + 8];
static size_t g_n = 0;
static int g_y = 4;
static const int SCREEN_W = 240;
static const int SCREEN_H = 135;
static const int COLS = 19;      /* chars por linha na fonte tamanho 2 */
static const int LINE_H = 16;

/* [SCROLL] Historico de linhas de tela (chunks de ate COLS chars). Quando a tela enche,
 * em vez de APAGAR tudo (perdia o inicio da resposta), redesenhamos as ultimas linhas
 * que cabem — comportamento de terminal com rolagem. */
static const int HIST_LINES = 96;
static char g_hist[HIST_LINES][COLS + 1];
static int g_hist_n = 0;         /* total já gravado (satura em HIST_LINES) */
static int g_scroll = 0;         /* [FN-SCROLL] linhas de deslocamento a partir do fim (0 = vivo) */

static int visible_lines(void) { return (SCREEN_H - LINE_H * 2) / LINE_H; }  /* deixa espaço p/ prompt */

static void hist_append(const char* chunk) {
  strncpy(g_hist[g_hist_n % HIST_LINES], chunk, COLS);
  g_hist[g_hist_n % HIST_LINES][COLS] = '\0';
  g_hist_n++;
}

/* Redesenha do histórico: janela terminando em (fim - g_scroll) + cursor do prompt. */
static void render_history(void) {
  M5Cardputer.Display.fillScreen(TFT_BLACK);
  int vis = visible_lines();
  int end = g_hist_n - g_scroll;
  if (end < 0) end = 0;
  if (end > g_hist_n) end = g_hist_n;
  int start = end > vis ? end - vis : 0;
  g_y = 4;
  for (int i = start; i < end; i++) {
    M5Cardputer.Display.setCursor(4, g_y);
    M5Cardputer.Display.print(g_hist[i % HIST_LINES]);
    g_y += LINE_H;
  }
}

static void put_wrapped(const char* s);
static void screen_line(const char* s);
static void redraw_prompt(void);
static void repl_tick(void);

/* Saida da sessao: serial + tela com wrap/rolagem. */
static void serial_puts(void* user, const char* s) {
  (void)user;
  Serial.print(s);
  if (g_screen_ready) screen_line(s);
}

/* Escreve um bloco de ate COLS chars como propria linha de tela, gravando no histórico. */
static void put_wrapped(const char* s) {
  size_t len = strlen(s);
  size_t i = 0;
  while (i < len) {
    size_t take = (len - i < (size_t)COLS) ? (len - i) : (size_t)COLS;
    char chunk[COLS + 1];
    memcpy(chunk, s + i, take);
    chunk[take] = '\0';
    hist_append(chunk);
    if (g_y > SCREEN_H - LINE_H * 2) {
      render_history();           /* rolagem: mantém as últimas visíveis, nunca apaga tudo */
    }
    M5Cardputer.Display.setCursor(4, g_y);
    M5Cardputer.Display.print(chunk);
    g_y += LINE_H;
    i += take;
  }
  if (i == 0) {                   /* string vazia avanca uma linha mesmo assim */
    hist_append("");
    if (g_y > SCREEN_H - LINE_H * 2) render_history();
    g_y += LINE_H;
  }
}

/* Imprime uma string da sessao na tela respeitando \n internos, com wrap e rolagem. */
static void screen_line(const char* s) {
  const char* start = s;
  const char* nl = strchr(s, '\n');
  while (nl != NULL || start != s || *s != '\0') {
    size_t n;
    if (nl == NULL) {
      n = strlen(start);
    } else {
      n = (size_t)(nl - start);
    }
    char line[SYM_UI_MAX_TEXT + 1];
    if (n > sizeof(line) - 1) n = sizeof(line) - 1;
    memcpy(line, start, n);
    line[n] = '\0';
    put_wrapped(line);
    if (nl == NULL) break;
    start = nl + 1;
    nl = strchr(start, '\n');
  }
}

/* Redesenha a linha de digitacao NO LUGAR (sem descer o cursor). */
static void redraw_prompt(void) {
  if (g_y > SCREEN_H - LINE_H) {
    render_history();
  }
  M5Cardputer.Display.setCursor(4, g_y);
  M5Cardputer.Display.fillRect(4, g_y, SCREEN_W - 8, LINE_H, TFT_BLACK);
  M5Cardputer.Display.print("> ");
  M5Cardputer.Display.print(g_buf);
}

void setup() {
  Serial.begin(115200);
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  M5Cardputer.Display.setRotation(1);
  M5Cardputer.Display.fillScreen(TFT_BLACK);
  M5Cardputer.Display.setTextColor(TFT_WHITE, TFT_BLACK);
  M5Cardputer.Display.setTextSize(2);
  M5Cardputer.Display.setCursor(4, 4);
  g_screen_ready = true;
  g_y = 4;
  g_hist_n = 0;

  screen_line("SymMath REPL");
  screen_line("teclado: ENTER executa");

  symmath_engine_init(&g_eng);

  sm_io io;
  io.user = NULL;
  io.puts = serial_puts;
  sm_session_init(&g_sess, &g_eng, io);

  g_ready = true;
  Serial.println(F("SymMath REPL - M5Stack Cardputer (ESP32-S3)"));
  Serial.println(F("diff(x^2,x) | intg(exp(x),x) | solve(x^2-4==0,x) | :vars | quit"));
  g_y += LINE_H;
  redraw_prompt();

  xTaskCreate(repl_task, "repl", 65536, NULL, 1, NULL);
}

static void repl_tick(void) {
  if (!g_ready) return;
  M5Cardputer.update();

  if (M5Cardputer.Keyboard.isChange()) {
    auto ks = M5Cardputer.Keyboard.keysState();

    /* [FN-SCROLL] Fn+Cima/Baixo rolam o histórico (HID_KEY_UP=0x52, DOWN=0x51).
     * Qualquer digitação volta ao vivo (scroll=0). */
    if (ks.fn) {
      bool up = false, down = false;
      for (uint8_t k : ks.hid_keys) {
        if (k == 0x52) up = true;
        if (k == 0x51) down = true;
      }
      if (up || down) {
        if (up && g_scroll < g_hist_n) g_scroll++;
        if (down && g_scroll > 0) g_scroll--;
        render_history();
        redraw_prompt();
        return;
      }
    } else if (g_scroll != 0) {
      g_scroll = 0;               /* digitando sem Fn: volta ao fim automaticamente */
    }

    if (ks.enter) {
      g_buf[g_n] = '\0';
      if (g_n > 0) {
        g_y += LINE_H;                 /* linha digitada fecha; resposta vem abaixo */
        sm_session_run_line(&g_sess, g_buf);
        Serial.println();
      }
      g_n = 0;
      g_buf[0] = '\0';
      redraw_prompt();
      if (g_sess.quit_requested) {
        screen_line("ate logo!");
        while (true) { delay(1000); }
      }
    } else {
      for (char c : ks.word) {
        if (g_n + 1 < sizeof(g_buf)) { g_buf[g_n++] = c; g_buf[g_n] = '\0'; }
      }
      if (ks.space && g_n + 1 < sizeof(g_buf)) { g_buf[g_n++] = ' '; g_buf[g_n] = '\0'; }
      if (ks.del && g_n > 0) { g_n--; g_buf[g_n] = '\0'; }
      redraw_prompt();
    }
  }
}

static void repl_task(void* arg) {
  (void)arg;
  for (;;) {
    repl_tick();
    delay(5);
  }
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(100));
}