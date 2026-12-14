/* harness.h - motor de teste C99 minimo, sem frameworks. Cada suite e um
 * executavel proprio registrado no ctest; o codigo de saida e 0 quando tudo passa.
 */
#ifndef SYM_UI_HARNESS_H
#define SYM_UI_HARNESS_H

#include <stdio.h>
#include <string.h>

static int ht_failures = 0;
static int ht_checks = 0;

#define HT_CHECK(cond)                                                            \
  do {                                                                            \
    ht_checks++;                                                                  \
    if (!(cond)) {                                                                \
      ht_failures++;                                                              \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                      \
    }                                                                             \
  } while (0)

#define HT_CHECK_STR(got, want)                                                    \
  do {                                                                             \
    ht_checks++;                                                                   \
    if (strcmp((got), (want)) != 0) {                                              \
      ht_failures++;                                                               \
      printf("FAIL %s:%d:\n  got:  [%s]\n  want: [%s]\n", __FILE__, __LINE__,     \
             (got), (want));                                                       \
    }                                                                              \
  } while (0)

#define HT_RUN(fn)                                                                 \
  do {                                                                             \
    int before = ht_failures;                                                      \
    fn();                                                                          \
    printf("%-40s %s\n", #fn, ht_failures == before ? "ok" : "FALHOU");           \
  } while (0)

#define HT_SUMMARY()                                                               \
  (printf("verificacoes: %d, falhas: %d\n", ht_checks, ht_failures),              \
   ht_failures == 0 ? 0 : 1)

#endif /* SYM_UI_HARNESS_H */