/* repl_xiao — REPL SymMath para Seeed XIAO ESP32-S3 (Arduino).
 * Boas-vindas + calculo de demonstracao no setup() e REPL em Serial
 * (USB CDC) numa task FreeRTOS de 64 KB (recursao de diff/solve).
 * Build: arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32S3 \
 *          --build-path build-arduino-repl-xiao --output-dir build-arduino-repl-xiao \
 *          --build-property "build.extra_flags=-I$PWD/src/ui/inc -I$PWD/src/lib/inc \
 *          -I$PWD/src/lib/src -DSYMMATH_NO_EXCEPTIONS -DSYMMATH_NO_IO" \
 *          esp32/repl_xiao
 * Fontes vendorizadas de src/ + ui/ + glue (veja esp32/sync_repl_xiao.sh). */
#include "sym/session.h"

extern "C" void symmath_engine_init(sm_engine* eng);

static sm_engine g_eng;
static sm_session g_sess;
static char g_buf[SYM_UI_MAX_LINE + 8];
static size_t g_n = 0;

static void serial_puts(void* user, const char* s) {
  (void)user;
  Serial.print(s);
}

static void repl_task(void* arg) {
  (void)arg;
  /* Demonstracao imediata: integracao de ln(x^2-a^2). NAO no setup() — a
   * loopTask tem so 8 KB de stack e a recursao estoura (canary). */
  Serial.println("intg(ln(x^2-a^2),x) =");
  sm_session_run_line(&g_sess, "intg(ln(x^2-a^2),x)");
  Serial.println();
  for (;;) {
    Serial.print("> ");
    g_n = 0;
    /* Bloqueia ate chegar o primeiro byte (sem isso o prompt gira em
     * loop fechado quando nao ha entrada). */
    while (Serial.available() == 0) { vTaskDelay(pdMS_TO_TICKS(10)); }
    while (Serial.available()) {
      char c = (char)Serial.read();
      if (c == '\n' || c == '\r') break;
      if (c == '\b' || c == 0x7f) {
        if (g_n > 0) g_n--;
      } else if (g_n + 1 < sizeof(g_buf)) {
        g_buf[g_n++] = c;
      }
      delay(2);
    }
    g_buf[g_n] = '\0';
    if (g_n > 0) {
      sm_session_run_line(&g_sess, g_buf);
      Serial.println();
    }
    if (g_sess.quit_requested) {
      Serial.println("ate logo!");
      while (true) { delay(1000); }
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("SymMath REPL - XIAO ESP32-S3");
  Serial.println("digite uma expressao (ex.: diff(x^2,x)) ou quit");

  symmath_engine_init(&g_eng);
  sm_io io;
  io.user = NULL;
  io.puts = serial_puts;
  sm_session_init(&g_sess, &g_eng, io);

  xTaskCreate(repl_task, "repl", 65536, NULL, 1, NULL);
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(100));
}
