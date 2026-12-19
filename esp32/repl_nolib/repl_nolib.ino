/* repl_nolib.ino - REPL SymMath SEM a biblioteca, entrada pelo TECLADO do Cardputer ADV.
 * nucleo C99 (parser/sessao) + engine stub (recusa nomeada em todo comando de expressao).
 * Teclado: cada tecla vira caractere; ENTER executa; DEL apaga; espaco insere espaco.
 * Saida na TELA e no serial ao mesmo tempo.
 */
#include <M5Cardputer.h>
#include "sym/session.h"

extern "C" void symmath_engine_init(sm_engine* eng);

static sm_engine g_eng;
static sm_session g_sess;
static bool g_ready = false;

static char g_buf[SYM_UI_MAX_LINE + 8];
static size_t g_n = 0;
static int g_y = 4;

static const int SCREEN_W = 240;
static const int SCREEN_H = 135;

static void screen_line(const char* s) {
  if (g_y > SCREEN_H - 18) {           // tela cheia: limpa e recomeca (simples e honesto)
    M5Cardputer.Display.fillScreen(TFT_BLACK);
    g_y = 4;
  }
  M5Cardputer.Display.setCursor(4, g_y);
  M5Cardputer.Display.print(s);
  M5Cardputer.Display.println();
  g_y += 16;
}

static void emit(void* user, const char* s) {
  (void)user;
  Serial.print(s);
  if (g_ready) screen_line(s);
}

static void redraw_prompt() {
  // redesenha a linha de digitacao NO LUGAR (nao avanca o cursor):teclas pressionadas
  // e soltas redesenham a mesma linha, sem empilhar newlines.
  if (g_y > SCREEN_H - 18) {
    M5Cardputer.Display.fillScreen(TFT_BLACK);
    g_y = 4;
  }
  M5Cardputer.Display.setCursor(4, g_y);
  M5Cardputer.Display.fillRect(4, g_y, SCREEN_W - 8, 16, TFT_BLACK);
  M5Cardputer.Display.print("> ");
  M5Cardputer.Display.print(g_buf);
}

void setup() {
  Serial.begin(115200);

  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);          // enableKeyboard = true
  M5Cardputer.Display.setRotation(1);
  M5Cardputer.Display.fillScreen(TFT_BLACK);
  M5Cardputer.Display.setTextColor(TFT_WHITE, TFT_BLACK);
  M5Cardputer.Display.setTextSize(2);
  g_y = 4;

  screen_line("SymMath REPL (sem lib)");
  screen_line("teclado ativo: ENTER executa");

  sm_io io;
  io.user = NULL;
  io.puts = emit;
  symmath_engine_init(&g_eng);
  sm_session_init(&g_sess, &g_eng, io);
  g_ready = true;

  Serial.println(F("[diag] boot: session OK (engine stub + teclado)"));
  redraw_prompt();               // prompt inicial visivel desde o boot
}

void loop() {
  if (!g_ready) return;
  M5Cardputer.update();

  if (M5Cardputer.Keyboard.isChange()) {
    auto ks = M5Cardputer.Keyboard.keysState();

    if (ks.enter) {
      g_buf[g_n] = '\0';
      if (g_n > 0) {
        char echo[SYM_UI_MAX_LINE + 16];
        snprintf(echo, sizeof(echo), "> %s", g_buf);
        g_y += 16;              // so agora a linha de entrada fecha e o cursor desce
        screen_line(echo);
        sm_session_run_line(&g_sess, g_buf);
        Serial.println();
      }
      g_n = 0;
      g_buf[0] = '\0';
      redraw_prompt();          // prompt limpo na nova linha
      if (g_sess.quit_requested) {
        screen_line("quit - ate logo!");
        while (true) { delay(1000); }
      }
    } else {
      for (char c : ks.word) {
        if (g_n + 1 < sizeof(g_buf)) {
          g_buf[g_n++] = c;
          g_buf[g_n] = '\0';
        }
      }
      if (ks.space && g_n + 1 < sizeof(g_buf)) {
        g_buf[g_n++] = ' ';
        g_buf[g_n] = '\0';
      }
      if (ks.del && g_n > 0) {
        g_n--;
        g_buf[g_n] = '\0';
      }
      redraw_prompt();
    }
  }
  delay(5);
}