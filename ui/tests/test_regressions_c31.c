/* test_regressions_c31.c — [cases-c31] conversão-a-regressão da camada-de-ENTRADA do ciclo-31
 * (evidence/briefs/reports/shc_cycle_031_input_layer_cases.tsv + shc_cycle_031_input_layer_map.md).
 *
 * Todas as formas abaixo foram RE-MEDIDAS pré-conversão com probe-puro-C contra o parser atual
 * (evidence/exec-cases-c2731/probe_ui.c → probe_ui.out) — pins asserts o MEDIDO, nunca o assumido.
 * Convenção-casa (precedente c31-read-first: prep-mesa em test_parser.c): o que é Medido-Hoje
 * vira pin-DURO (drift-visível); famílias que aguardam arbitragem-do-dono carregam macro-flag
 * 0→1 no commit-da-arbitragem e imprimem PENDENTE mantendo a suíte VERDE enquanto pendente.
 *
 * DEDUP (varredura repo-wide feita antes da escrita; detalhes no frag docs/...md):
 * - bare-catalog-names SHC-173 ("sin x"/"abs -3"/"log 10"/"cos sin") e inteiros-gigantes-no-texto
 *   SHC-174 ("2147483648"/99-dígitos): PREP-mesa lote-1 já pinou em test_parser.c — NÃO aqui;
 * - ".5"/"1."/"1e"/"1e+", "pi(x+1)", sqrt(2)/foo(x)/arctan2, "[1,]"/"[]"/"{x}", borda-de-depth,
 *   laços-de-capacidade-16/17 (SHC-175 pós-fix fe3d516), roundtrip-idempotente-de-formas-válidas:
 *   já pinados em test_parser.c HEAD;
 * - estágio-de-CONVERSÃO do adapter (op_eval descarta err_cat): inobservável nos binários puros-C
 *   (limitação registrada pelo prep lote-1; não-fingida aqui).
 */
#include "harness.h"
#include "sym/parser.h"
#include "sym/render.h"

/* Macro-flag da família FRONTEIRA-DISJUNÇÃO (insumo SHC-100-canon / DEC-50): flip = 1 no
 * commit-da-arbitragem (unificação format()×gramática-infix OU declaração-da-disjunção como
 * contrato). Enquanto 0: baseline-duro-do-medido-hoje + PENDENTE-impresso (suíte permanece verde).
 */
#define SMU_C31_DISJUNCTION_LANDADO 0

static int ht_pendentes_registrados = 0; /* limitações-registradas ≠ cobertura-fingida */

static void parse_and_render(const char* src, char* buf, size_t cap, sm_parse_ctx* ctx) {
  memset(ctx, 0, sizeof(*ctx));
  sm_u16 root = sm_parse(ctx, src);
  if (root != (sm_u16)-1) sm_render_linear(ctx, root, buf, cap);
}

static void expect_err(const char* src, sm_err_cat cat, int col, const char* msg) {
  sm_parse_ctx ctx;
  sm_u16 root;
  memset(&ctx, 0, sizeof(ctx));
  root = sm_parse(&ctx, src);
  HT_CHECK(root == (sm_u16)-1);
  HT_CHECK((int)ctx.err.cat == (int)cat);
  if (col >= 0) HT_CHECK((int)ctx.err.col == col);
  if (msg != NULL) HT_CHECK_STR(ctx.err.msg, msg);
}

static void expect_ok(const char* src, const char* want) {
  sm_parse_ctx ctx;
  char buf[256];
  parse_and_render(src, buf, sizeof(buf), &ctx);
  HT_CHECK(ctx.err.cat == SYM_ERR_NONE);
  HT_CHECK_STR(buf, want);
}

/* LEXEME-COLLISION 'e': "2e" recusa-NOMEADA (dígitos-obrigatórios-no-expoente, col=1);
 * contrastes medidos na mesma execução: "2 e"=produto, "2E3"/"2e3"=numeral-com-expoente.
 * MAPPING-OBS sem-cartão (mapa §Obs): pinado como comportamento-medido-hoje. */
static void c31_lexeme_colisao_e(void) {
  expect_err("2e", SYM_ERR_SYNTAX, 1, "number: digits required in exponent");
  expect_ok("2 e", "2*e"); /* constante-e aplicada como FATOR (mul entre TOKENS) */
  expect_ok("2E3", "2E3"); /* E-maiúsculo = expoente do numeral */
  expect_ok("2e3", "2e3"); /* e-minúsculo-seguido-de-dígitos = expoente */
}

/* Q6-COMPLIANT: bytes ≥0x80 recusados-com-caractere-nomeado-e-coluna (é, π, →).
 * [A.6/L-E3 decisao B] A recusa agora nomeia o VALOR do byte e a posicao 1-based
 * (e sugere 'pi' para o pi grego), em vez do generico 'unexpected character'. */
static void c31_bytes_alto_recusados_nomeados(void) {
  expect_err("\xc3\xa9", SYM_ERR_SYNTAX, 1,
             "invalid byte 0xC3 at column 1: non-ASCII byte refused (no accent mapping)");
  expect_err("\xcf\x80x", SYM_ERR_SYNTAX, 1,
             "invalid byte 0xCF at column 1: Greek pi refused; use 'pi'");
  expect_err("x\xe2\x86\x92y", SYM_ERR_SYNTAX, 2,
             "invalid byte 0xE2 at column 2: non-ASCII byte refused (no accent mapping)");
}

/* Entrada degenerada: SYNTAX "unexpected token" com coluna (empty/espaços/tab) — §5 upheld. */
static void c31_degeneradas_recusadas_nomeadas(void) {
  expect_err("", SYM_ERR_SYNTAX, 1, "unexpected token");
  expect_err("   ", SYM_ERR_SYNTAX, 4, "unexpected token");
  expect_err("\t", SYM_ERR_SYNTAX, 2, "unexpected token");
}

/* OBS-a reach-gap-relacional: format() da lib emite "<(x,1)" porém a gramática-infix NÃO tem
 * operadores relacionais — texto-ilogível-recusado-com-caractere-e-coluna (pinado como estado-"
 * medido-hoje;可达-por-texto-exigiria-decisão-de-gramática ⇒ dono). */
/* [DESIG-FASE1 — ARBITRAGEM DO DONO] Este pin nasceu MEDIDO num HEAD em que '<' '>' '<=' eram
 * "unexpected character" (a porta não tinha binding infix publicado). A spec do dono
 * (docs/spec_desigualdades.md, commit 50f56e7) + missão ordenada PUBLICARAM o binding: os
 * quatro operadores relacionais infix agora existem na gramática (nível cmp, um operador por
 * linha — encadeamento continua recusado pelo vizinho c31_cmp_nao_encadeado). O guard não
 * envelhece: ele foi ATUALIZADO com justificativa escrita, medindo o NOVO comportamento.
 * '!=' continua fora da gramática infix (token '!' inexistente — recusa preservada). */
static void c31_relacionais_ilogiveis_por_texto(void) {
  expect_ok("a<b", "a<b");
  expect_ok("a>b", "a>b");
  expect_ok("a<=b", "a<=b");
  expect_ok("a>=b", "a>=b");
  /* '!' é postfix de fatorial: '!=' tokeniza como '!' + '=' sozinho (mesma
   * categoria/coluna; mensagem do '=' — `!=` segue NÃO sendo gramática infix). */
  expect_err("a!=b", SYM_ERR_SYNTAX, 3, "'=' alone: use '==' for equations");
}

/* grammar.md declara UM '==' por expressão: comparação-encadeada = trailing-nomeado (col real). */
static void c31_cmp_nao_encadeado(void) {
  expect_err("x==1==c", SYM_ERR_SYNTAX, 5, "trailing input after expression");
}

/* Política-POLICY-CONST-APPLIED (Q7 nuance): constantes+parênteses = PRODUTO (irmã "pi(x+1)"
 * já pinada no HEAD; here os siblings i/e medidos-no-ciclo). */
static void c31_constantes_aplicadas_sao_produto(void) {
  expect_ok("pi(2)", "pi*2");
  expect_ok("I(2)", "I*2");
  expect_ok("e(x)", "e*x");
}

/* Lista: vírgula-inicial proibida (irmãs [1,]/[]/{x} já pinadas no HEAD). */
static void c31_lista_comma_inicial_proibida(void) {
  expect_err("[,1]", SYM_ERR_SYNTAX, 2, "unexpected token");
}

/* Tokens-que-na-existem: cada um recusa-NOMEADO com coluna (nada-de-extra-tokens-existe). */
static void c31_tokens_inexistentes_recusados(void) {
  /* '!' deixou de ser token inexistente: postfix de fatorial (2!(3) = (2!)·(3)
   * por multiplicação implícita) — cobertura em test_parser.c (test_factorial_postfix). */
  expect_ok("2!(3)", "2!*3");
  expect_err("5%2", SYM_ERR_SYNTAX, 2, "unexpected character");
  expect_err("x@y", SYM_ERR_SYNTAX, 2, "unexpected character");
  expect_err("'q'", SYM_ERR_SYNTAX, 1, "unexpected character");
  expect_err("\"q\"", SYM_ERR_SYNTAX, 1, "unexpected character");
  expect_err(";", SYM_ERR_SYNTAX, 1, "unexpected character");
}

/* Açúcar-inofensivo-documentado: unary+'' ignorado pela gramática (grammar.md). */
static void c31_unary_plus_ignorado(void) {
  expect_ok("+x", "x");
  expect_ok("+5", "5");
}

/* Gluing-do-lexer-operates-between-TOKENS: "xy" = SÍMBOLO-único (assimetria-vs-"x y"=produto,
 * que já vive pinado no HEAD test_implicit_mul). */
static void c31_glue_entre_tokens(void) {
  expect_ok("xy", "xy");
}

/* FRONTEIRA-DISJUNÇÃO (insumo SHC-100-canon): dumps-prefixo-de-format() NÃO são gramática-"
 * infix-da-UI. Baseline-DURO-do-medido-hoje + PENDENTE-enquanto-kDisjunction==0. */
static void c31_fronteira_disjuncao_dumps_recusados(void) {
  static const char* dumps[] = {"add(x,y)", "pow(x,2)", "mul(2,3)", "list(1,2)", "O(x,1)"};
  size_t i;
  for (i = 0; i < sizeof(dumps) / sizeof(dumps[0]); i++)
    expect_err(dumps[i], SYM_ERR_UNKNOWN_NAME, 1,
               "unknown function name: only the confirmed catalog is supported; use explicit '*' "
               "for products");
  /* [DESIG-FASE1] o rótulo-operador '<>(x,1)' continua ILEGÍVEL e recusado — mas agora pelo
   * PARSER (token '<' existe; falta operando antes dele), não mais pelo léxico. Medido: col 1,
   * cat SYNTAX, mensagem "unexpected token". Recusa-NOMEADA preservada; só o sítio mudou. */
  expect_err("<(x,1)", SYM_ERR_SYNTAX, 1, "unexpected token");
  /* [APPROX-INPUT] '~3.14' agora e' literal aproximado lexavel (tolerancia
   * implicita de uma unidade na ultima casa); a fronteira mudou de recusa
   * lexica para valor aproximado — comportamento novo, pinado como tal. */
  expect_ok("~3.14", "~3.14");
#if SMU_C31_DISJUNCTION_LANDADO
  /* Propriedade-COMUM-aos-vencedores: ou os dumps voltam a ser PARSEÁVEIS-com-mesmo-sentido,
   * ou a disjunção vira contrato-DECLARADO com recusa-tipada-posicional (ambos mudam a leitura).*/
  HT_CHECK(1); /* flip-reescreve-este-bloco-no-commit-da-arbitragem (padrão-casa) */
#else
  ht_pendentes_registrados++;
  printf("  PENDENTE-SHC-100-canon [fronteira-disjunção]: dumps-da-lib-recusados-pela-gramática-"
         "infix HOJE (REFUSED_PARSE medido) — flip = unificação-OU-declaração-de-contrato no "
         "commit-da-arbitragem (DEC-50; limitação registrada)\n");
#endif
}

/* PUBLISH-SILENT-DIVERGENCE medida (insumo SHC-100-canon): reparse-resgata-dumps-em-OUTRO-"
 * sentido-sem-canal. Baseline-duro: "+infinity"→SYM(infinity); "indeterminate"→free-symbol;
 * "3+4i"→add(3,mul(4,i)) como TEXTO (estrutura≠Complex-node; oráculo diz F). */
static void c31_reparse_resgata_em_outro_sentido(void) {
  expect_ok("+infinity", "infinity");     /* unary-plus-ignoring RESGATA o dump em símbolo-livre */
  expect_ok("indeterminate", "indeterminate"); /* nome-vira-símbolo-livre */
  expect_ok("3+4i", "3+4*i");             /* estrutura-infix ≠ Complex-node da lib */
#if SMU_C31_DISJUNCTION_LANDADO
  HT_CHECK(1); /* flip: divergências-silenciosas-exigem-canal-ou-unificação (decisão-do-dono) */
#else
  ht_pendentes_registrados++;
  printf("  PENDENTE-SHC-100-canon [reparse-divergente]: dumps-resgatados-em-outro-sentido SEM "
         "canal HOJE (PUBLISH-SILENT-DIVERGENCE medido) — flip na arbitragem da disjunção\n");
#endif
}

/* Átomos-RT-OK: subconjunto-infix-reparseável dos átomos-do-relatório renderiza-idêntico
 * (lado-semântico-equivalent() exige adapter — registrado; aqui texto/idempotência). */
static void c31_atomos_reparseaveis(void) {
  expect_ok("3/2", "3/2");
  expect_ok("-7/3", "-7/3");
  expect_ok("pi", "pi");
  expect_ok("e", "e");
  expect_ok("i", "i");
  expect_ok("sin(x)", "sin(x)");
  expect_ok("sin(cos(x))", "sin(cos(x))");
  expect_ok("_a1", "_a1");
}

int main(void) {
  HT_RUN(c31_lexeme_colisao_e);
  HT_RUN(c31_bytes_alto_recusados_nomeados);
  HT_RUN(c31_degeneradas_recusadas_nomeadas);
  HT_RUN(c31_relacionais_ilogiveis_por_texto);
  HT_RUN(c31_cmp_nao_encadeado);
  HT_RUN(c31_constantes_aplicadas_sao_produto);
  HT_RUN(c31_lista_comma_inicial_proibida);
  HT_RUN(c31_tokens_inexistentes_recusados);
  HT_RUN(c31_unary_plus_ignorado);
  HT_RUN(c31_glue_entre_tokens);
  HT_RUN(c31_fronteira_disjuncao_dumps_recusados);
  HT_RUN(c31_reparse_resgata_em_outro_sentido);
  HT_RUN(c31_atomos_reparseaveis);
  if (ht_pendentes_registrados > 0)
    printf("pendentes-registrados: %d (limitações-arbitragem ≠ cobertura; ver PREP-mesa/frag)\n",
           ht_pendentes_registrados);
  return HT_SUMMARY();
}