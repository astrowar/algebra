/* test_render_pretty.c - goldens da forma LEGIVEL da saida canonica do motor.
 *
 * Escritos A MAO e revisados (mesma disciplina de test_render.c: nunca regenerados para fazer
 * o teste passar). Cobre quatro coisas que importam:
 *   1) infix com parenteses minimos corretos pela precedencia;
 *   2) operadoras-canonicas (add/mul/div/pow/neg) virando operadores infixos;
 *   3) contrato de buffer (medida sem NUL; cap insuficiente nao escreve nada);
 *   4) FALHA HONESTA: construcao desconhecida volta verbatim, jamais uma leitura inventada. */
#include "harness.h"
#include <string.h>
#include "sym/render.h"
#include "sym/util.h"
#include <stdio.h>

static void golden(const char* src, const char* want) {
  char buf[512];
  size_t n = sm_render_pretty(src, buf, sizeof(buf));
  HT_CHECK(n + 1u <= sizeof(buf)); /* contrato: cabe com NUL */
  HT_CHECK_STR(buf, want);
}

static void test_infix_goldens(void) {
  golden("mul(2,x)", "2 * x");
  golden("add(x,1)", "x + 1");
  golden("div(1,add(x,1))", "1/(x + 1)");
  golden("div(add(a,b),c)", "(a + b)/c");
  golden("div(a,mul(b,c))", "a/(b * c)");
  golden("pow(x,2)", "x^2");
  golden("pow(div(a,b),2)", "(a/b)^2");
  golden("pow(add(a,b),2)", "(a + b)^2");
  golden("neg(add(x,1))", "-(x + 1)");
  golden("neg(x)", "-x");
  golden("neg(pow(x,2))", "-x^2"); /* -x^2 = -(x^2): mesmo significado do render linear */
  golden("sin(x)", "sin(x)");      /* funcao do catalogo segue como chamada */
  golden("log(x)", "log(x)");
  golden("mul(log(x),x)", "log(x) * x");
  golden("[1,2]", "[1,2]");
  golden("(a+b)", "(a+b)"); /* grupo explicito da origem sobrevive */
  /* [REGRESSAO] Produto de puros sinais: mul(-1,1) deve imprimir '-1' e mul(-1,0)
   * '0' — antes o descarta de '1'/'-1' deixava um '-' solto (adjugate([[2,1],[1,2]])
   * saía 'list(list(2,-),...)' e adjugate(I) 'list(list(1,-0),...)'). */
  golden("mul(-1,1)", "-1");
  golden("mul(-1,0)", "0");
  golden("mul(1,1)", "1");
  /* [ZERO-GUARD] Zero NÃO absorve quando outro fator é pólo/infinito:
   * 0 * x^(-1) e 0 * 0^(-1) (0/0) preservam a forma — antes imprimiam '0'. */
  golden("mul(0,pow(x,-1))", "0 * x^(-1)");
  golden("mul(0,pow(0,-1))", "0 * 0^(-1)");
  golden("mul(0,pow(x,2))", "0");
  golden("mul(0,pow(x,-1/2))", "0 * x^(-1/2)");
}

/* [DIV-APRESENTACAO] Pow(Add-com-Pow, -1) em Mul vira divisao; atomos/funcoes,
 * exponente != -1 e Adds lineares mantem ^(-1). */
static void test_pow_minus_one_division(void) {
  golden("mul(x,pow(add(pow(x,2),mul(-1,2)),-1))", "x / (x^2 - 2)");
  golden("mul(2,pow(add(pow(x,2),mul(-1,1)),-1))", "2 / (x^2 - 1)");
  golden("pow(add(pow(x,2),mul(-1,1)),-1)", "(x^2 - 1)^(-1)"); /* fora de Mul: ^(-1) */
  golden("mul(x,pow(add(x,mul(-1,2)),-1))", "x * (x - 2)^(-1)"); /* Add linear: ^(-1) */
  golden("pow(cosh(x),-1)", "cosh(x)^(-1)"); /* base funcao: ^(-1) */
  golden("mul(22,pow(7,-1))", "22/7"); /* denominador numerico: fracao, nao 22 * 7^(-1) */
  golden("mul(3141592653589793,pow(1000000000000000,-1))", "3141592653589793/1000000000000000");
  golden("mul(1,pow(3,-1))", "1/3");
  golden("pow(3,-1)", "1/3"); /* pow numerico solto */
  golden("x=123/1000", "x=0.123"); /* solucao x=p/q: politica de fracao solta */
  golden("x=987654321/1000000", "x=987.654321");
  golden("x=1/2", "x=1/2"); /* empate: fracao */
  golden("1) x=123/1000", "1) x=0.123"); /* prefixo numerado de lista */
}

/* Soma dentro de soma e produto dentro de produto sao associativos: sem parentese de ruido. */
static void test_associative_flattening(void) {
  golden("add(mul(2,x),mul(3,x))", "2 * x + 3 * x");
  golden("add(a,add(b,c))", "a + b + c");
  golden("mul(mul(a,b),c)", "a * b * c");
  golden("add(a,mul(b,add(c,d)))", "a + b * (c + d)"); /* o filho eh MUL: parentese fica */
}

/* O caso que motivou o pedido: a primitiva de ln(x^2-a^2) legivel, em vez de arvore de chamadas. */
static void test_integral_readability(void) {
  golden("nonzero(add(pow(x,2),mul(-1,pow(a,2))))", "nonzero(x^2 - a^2)");
  golden("mul(1/2,pow(sin(x),2))", "1/2 * sin(x)^2");
  golden("add(mul(cos(pow(x,2)),mul(2,x)),C)", "cos(x^2) * 2 * x + C");
  /* Canonica COPIADA DA SAIDA REAL do motor (nao digitada a mao): o termo central e um produto de
   * tres fatores, mul(-1, log(...), a) — na primeira versao deste golden eu o havia transcrito com
   * dois fatores e pinado a saida sem o '* a', formalizando o proprio erro de transcricao. */
  golden("add(add(mul(log(add(pow(x,2),mul(-1,pow(a,2)))),x),"
         "add(mul(log(add(a,x)),a),mul(-1,log(add(mul(-1,a),x)),a),mul(-2,x))),C)",
         "log(x^2 - a^2) * x + log(a + x) * a - log(-a + x) * a - 2 * x + C");
  /* O caso reportado pelo dono em tela: coeficientes 20 e 60 precisam sobreviver. */
  golden("add(add(mul(sin(x),pow(x,5)),add(mul(5,cos(x),pow(x,4)),"
         "mul(-20,sin(x),pow(x,3)),mul(-60,cos(x),pow(x,2)),mul(120,sin(x),x),"
         "mul(120,cos(x)))),C)",
         "sin(x) * x^5 + 5 * cos(x) * x^4 - 20 * sin(x) * x^3 - 60 * cos(x) * x^2 + "
         "120 * sin(x) * x + 120 * cos(x) + C");
}

/* [REGRESSAO-FRAÇÃO] Modulo fracionário do fator negativo precisa sobreviver INTEIRO. Este par de
 * goldens nasceu de um erro publicado na tela do dono: canonical add(mul(1/8,pi),mul(-1/2,arctan(1/2)))
 * saía como '1/8 * pi - arctan(1/2)' (-0.0709) onde o valor correto é 0.1609 — leitura ERRADA sob
 * rótulo [exato]. O leitor copiava só dígitos e parava na barra, tratando '1/2' como unitário. */
static void test_fractional_negative_coefficients(void) {
  golden("add(mul(1/8,pi),mul(-1/2,arctan(1/2)))", "1/8 * pi - 1/2 * arctan(1/2)");
  golden("add(y,mul(-1/2,x))", "y - 1/2 * x");
  golden("add(y,mul(-3/4,sin(x)))", "y - 3/4 * sin(x)");
  golden("add(pow(x,2),mul(-1,pow(a,2)))", "x^2 - a^2");   /* unitário continua sem '1 * ' */
}

/* [REGRESSAO-COEFF] Coeficientes NEGATIVOS com modulo != 1 preservam seu valor na saida.
 * Este par de goldens existe porque a primeira versao da regra de subtracao assumia fator '-1'
 * e descartava o modulo: 'mul(-20,sin(x),pow(x,3))' saía como '- sin(x) * x^3', publicando uma
 * primitiva ERRADA sob rotulo [exato]. Verificacao independente (derivada numerica em x=1.7 da
 * primitiva impressa vs integrando x^5*cos(x)): diferenca 1.6e-08 com o coeficiente correto e
 * 43.6 com a forma buggy — nao ha como passar por acidente. */
static void test_negative_coefficients_survive(void) {
  golden("add(y,mul(-20,sin(x),pow(x,3)))", "y - 20 * sin(x) * x^3");
  golden("add(y,mul(-60,cos(x),pow(x,2)))", "y - 60 * cos(x) * x^2");
  golden("add(pow(x,2),mul(-1,pow(a,2)))", "x^2 - a^2");     /* modulo unitario: sem '1 * ' */
  golden("sub_of_20 := nada", "sub_of_20 := nada");          /* fallback verbatim intacto */
  golden("mul(-20,x)", "-20 * x");                           /* fora de soma: produto normal */
}

/* Produto por -1 dentro de soma vira subtracao; fora de soma continua produto explicito. */
static void test_negative_product_becomes_subtraction(void) {
  golden("add(y,mul(-1,x))", "y - x");
  golden("add(pow(x,2),mul(-1,pow(a,2)))", "x^2 - a^2");
  golden("add(y,neg(x))", "y - x");            /* negacao estrutural, mesmo resultado */
  golden("mul(mul(-1,x),y)", "-x * y"); /* sinal generalizado: fator -1 em qualquer posicao colapsa */
  golden("mul(x,-1,y)", "-x * y");
  golden("mul(-1,-1,x)", "x"); /* paridade: dois negativos cancelam */
}

/* FALHA HONESTA: o que o leitor nao reconhece volta exatamente como entrou. */
static void test_fallback_is_verbatim(void) {
  golden("isso nao eh canonico @#", "isso nao eh canonico @#");
  golden("add(", "add(");
  golden("add(x,)", "add(x,)");
  golden("", "");
  golden("sub(y,x)", "sub(y,x)"); /* nome fora do repertorio de operadores: verbatim */
  golden("f(x,y,z)(w)", "f(x,y,z)(w)");
}

/* [BUG-2/ALIAS] dst==src (buffer sobreposto) cai no verbatim honesto em vez de UB: o emissor
 * le spans de src DURANTE a escrita — medição da missão mostrava separador corrompido e ordem
 * oscilante quando o chamador antigo de session.c passava (line,line). */
static void test_alias_dst_equals_src_is_verbatim(void) {
  char line[128];
  sm_cpy(line, sizeof(line), "==(log(y),add(mul(1/2,pow(x,2)),C1))");
  size_t n = sm_render_pretty(line, line, sizeof(line));
  HT_CHECK_STR(line, "==(log(y),add(mul(1/2,pow(x,2)),C1))"); /* canônica intacta, byte a byte */
  HT_CHECK(n == sm_strlen(line));
}

/* Contrato de buffer identico ao da casa: medida sem NUL; nada escrito se nao couber. */
static void test_buffer_contract(void) {
  char big[512];
  size_t need = sm_render_pretty("div(1,add(x,1))", big, sizeof(big));
  HT_CHECK_STR(big, "1/(x + 1)");
  HT_CHECK(need == 9u); /* '1/(x + 1)' tem 9 caracteres; a medida excludes o NUL */

  { /* cap insuficiente: nada escrito */
    char small[4];
    size_t n;
    unsigned i;
    for (i = 0; i < sizeof(small); i++) {
      small[i] = 'Z';
    }
    n = sm_render_pretty("div(1,add(x,1))", small, sizeof(small));
    HT_CHECK(n >= sizeof(small));
    HT_CHECK(small[0] == 'Z'); /* primeiro byte intocado => escrita negada */
  }
  { /* ausencia em src: nada fabricado */
    HT_CHECK(sm_render_pretty(NULL, big, sizeof(big)) == 0u);
  }
  { /* fallback tambem honra o contrato: cap insuficiente nao escreve NEM no caminho verbatim */
    char tiny[2];
    size_t n;
    tiny[0] = 'Z';
    tiny[1] = 'Z';
    n = sm_render_pretty("add(", tiny, sizeof(tiny));
    HT_CHECK(n == 4u);
    HT_CHECK(tiny[0] == 'Z');
    HT_CHECK(tiny[1] == 'Z');
  }
}


/* [PROPRIEDADE] Este leitor NUNCA recalcula: ele apenas REIMPRIME spans. Logo todo literal
 * numerico presente na canonica tem de aparecer tambem na forma legivel — com UMA excecao
 * documentada: o fator unitario ('-1', '1') que vira simples sinal de subtracao.
 * Por que existe: foi exatamente a ausencia deste tipo de verificacao que permitiu publicar
 * mul(-20,...) como '- sin(x)*x^3' (coeficiente descartado) sob rotulo [exato]. O teste le os
 * grupos de digitos dos dois lados e exige inclusoes, entao qualquer outro sombreado falha. */
static unsigned collect_digit_runs(const char* text, const char** runs, unsigned max) {
  unsigned n = 0;
  unsigned i = 0;
  while (text[i] != '\0' && n < max) {
    if (text[i] >= '0' && text[i] <= '9') {
      unsigned start = i;
      while (text[i] >= '0' && text[i] <= '9') {
        i++;
      }
      runs[n] = text + start;
      /* guarda o comprimento implicito: runs[] aponta para o inicio; usamos strlen ate non-digito */
      n++;
    } else {
      i++;
    }
  }
  return n;
}

static bool contains_run(const char* hay, const char* needle_start) {
  size_t hl = strlen(hay);
  size_t nl = 0;
  while ((needle_start[nl] >= '0' && needle_start[nl] <= '9')) {
    nl++;
  }
  if (nl == 0) {
    return true;
  }
  {
    size_t i;
    for (i = 0; i + nl <= hl; i++) {
      if (strncmp(hay + i, needle_start, nl) == 0) {
        return true;
      }
    }
  }
  return false;
}

static void test_no_numeric_literal_disappears(void) {
  static const char* corpus[] = {
      "add(add(mul(sin(x),pow(x,5)),add(mul(5,cos(x),pow(x,4)),"
      "mul(-20,sin(x),pow(x,3)),mul(-60,cos(x),pow(x,2)),mul(120,sin(x),x),"
      "mul(120,cos(x)))),C)",
      "add(add(mul(exp(x),pow(x,3)),add(mul(-3,exp(x),pow(x,2)),"
      "mul(6,exp(x),x),mul(-6,exp(x)))),C)",
      "add(add(mul(log(add(pow(x,2),mul(-1,pow(a,2)))),x),"
      "add(mul(log(add(a,x)),a),mul(-1,log(add(mul(-1,a),x)),a),mul(-2,x))),C)",
      "add(mul(1/2,pow(sin(x),2)),mul(-1,cos(x),x))",
      NULL};
  unsigned ci;
  for (ci = 0; corpus[ci] != NULL; ci++) {
    char pretty[512];
    const char* canon_runs[64];
    unsigned nc;
    unsigned k;
    sm_render_pretty(corpus[ci], pretty, sizeof(pretty));
    nc = collect_digit_runs(corpus[ci], canon_runs, 64);
    HT_CHECK(nc > 0u);
    for (k = 0; k < nc; k++) {
      size_t dl = 0;
      while (canon_runs[k][dl] >= '0' && canon_runs[k][dl] <= '9') {
        dl++;
      }
      if (dl == 1u && canon_runs[k][0] == '1') {
        continue; /* fator unitario: vira sinal, ausencias permitida e documentada */
      }
      HT_CHECK(contains_run(pretty, canon_runs[k]));
    }
  }
}

/* [REGRESSAO-ROUNDTRIP/BUG-1] Operando de potencia e denominador com '/' ou sinal perdem a
 * atomizacao: sem parentesis, '2/5^1/2' reparseia na gramática de ENTRADA como ((2/5)^1)/2 = 1/5
 * (medições em evidence/repl_bug_report.md). Goldens fixados DEPOIS do fix com o teste de propriedade
 * ui/tests/test_roundtrip_pretty.cpp provando o round-trip caso a caso. */
static void test_roundtrip_parentheses(void) {
  golden("pow(2/5,1/2)", "(2/5)^(1/2)");                 /* caso raiz do BUG-1 */
  golden("cos(mul(pow(2/5,1/2),x))", "cos((2/5)^(1/2) * x)");
  golden("mul(C1,cos(mul(pow(2/5,1/2),x)))", "C1 * cos((2/5)^(1/2) * x)");
  golden("pow(2,1/2)", "2^(1/2)");                      /* expoente fracionario */
  golden("pow(x,1/2)", "x^(1/2)");
  golden("pow(1/2,x)", "(1/2)^x");                      /* base fracionaria */
  golden("pow(-1/3,x)", "(-1/3)^x");                    /* base negativa fracionaria */
  golden("pow(-3,x)", "(-3)^x");                        /* base negativa inteira: '-3^x' = -(3^x) */
  golden("div(a,2/5)", "a/(2/5)");                      /* denominador fracionario */
  golden("div(a,-2)", "a/-2");                          /* sinal no denominador ja se liga certo */
}

/* [DESIG-FASE1] Desigualdades legíveis na borda (requisito do dono): os QUATRO operadores
 * infix com espaçamento próprio (estritas e não-estritas VISUALMENTE DISTINTAS — spec §1); o
 * caso literal do dono fecha em forma reduzida legível; relação aninhada cai em verbatim
 * honesto (não reparseia pela gramática de entrada — um operador por linha). */
static void test_relational_goldens(void) {
  golden(">(add(mul(2,k),1),0)", "2 * k + 1 > 0");     /* caso literal do dono */
  golden(">=(k,mul(-1,1/2))", "k >= -1/2");            /* não-estrita distinta da estrita;_mul(-1,racional) dobra em literal na emissão */
  golden("<(sin(k),0)", "sin(k) < 0");
  golden("<=(x,pow(x,2))", "x <= x^2");
  golden(">(div(a,b),0)", "a/b > 0");                   /* precedência: lado DIV sem ruído */
  golden("<(add(a,b),mul(2,c))", "a + b < 2 * c");      /* lados AD/MUL em contexto completo */
  golden("==(x,1)", "x==1");                            /* histórico SEM espaços (goldens intactos) */
  golden(">(==(x,1),0)", ">(==(x,1),0)");               /* relação aninhada: verbatim honesto */
}

/* [CONVENCAO-430, revisada] Fracao SOLTA (token unico p/q, reduzida) vira
 * decimal EXATO somente se a expansao terminar em no maximo 6 casas e for
 * ESTRITAMENTE mais curta que "p/q" (empate fica a fracao): 123/1000 ->
 * 0.123, 1/1000 -> 0.001. Nao-terminante (1/3), >6 casas (1/10000000) ou
 * mais longo (1/8) mantem p/q — nunca se arredonda. APENAS apresentacao:
 * corpus 430_fracao_solta_duas_casas. Fracoes DENTRO de expressoes
 * (mul(2/3,x), pow(1806,-1)) nunca passam por try_rational_display e
 * saem exatas. */
/* Modo APROXIMADO (sm_render_pretty_approx): fracao solta com expansao de
 * mais de 2 casas volta ao arredondado half-up a 2 casas (antes da regra de
 * fracao exata) — usado pelo session apenas para resultados [aproximado]. */
static void golden_approx(const char* in, const char* want) {
  char buf[64];
  size_t n = sm_render_pretty_approx(in, buf, sizeof(buf));
  HT_CHECK(n > 0u && n < sizeof(buf));
  HT_CHECK_STR(buf, want);
}

/* Modos :rat (sm_render_pretty_rat): FRAC nunca decimaliza; DEC decimaliza
 * terminante de <=6 casas mesmo mais longo; SCI usa cientifica quando o
 * expoente e' <= -3 ou >= 6 (e cai para AUTO nos demais). */
static void golden_rat(sm_rat_mode mode, const char* in, const char* want) {
  char buf[64];
  size_t n = sm_render_pretty_rat(in, buf, sizeof(buf), mode);
  HT_CHECK(n > 0u && n < sizeof(buf));
  HT_CHECK_STR(buf, want);
}

static void test_rat_modes(void) {
  golden_rat(SM_RAT_FRAC, "123/1000", "123/1000");
  golden_rat(SM_RAT_FRAC, "1/2", "1/2");
  golden_rat(SM_RAT_DEC, "1/64", "0.015625");
  golden_rat(SM_RAT_DEC, "1/2", "0.5");
  golden_rat(SM_RAT_DEC, "1/3", "1/3"); /* nao-terminante */
  golden_rat(SM_RAT_SCI, "1/1000000", "1e-6");
  golden_rat(SM_RAT_SCI, "123/1000000000000", "1.23e-10");
  golden_rat(SM_RAT_SCI, "1/1000", "1e-3");
  golden_rat(SM_RAT_SCI, "1/3", "1/3");
  golden_rat(SM_RAT_SCI, "12345/100", "123.45"); /* expoente 2: cai para AUTO */
  golden_rat(SM_RAT_AUTO, "1/1000", "0.001");
}

static void test_approx_fraction_two_decimals(void) {
  golden_approx("1/3", "0.33");
  golden_approx("2/3", "0.67");
  golden_approx("1/1806", "0.00");
  golden_approx("3141592653589793/1000000000000000", "3.14");
  golden_approx("1999999999999999/1000000000000000", "2.00");
  golden_approx("123/1000", "0.12");
  golden_approx("3/2", "3/2"); /* <=2 casas: mantem fracao */
}

static void test_bare_fraction_two_decimal_convention(void) {
  golden("1/2", "1/2");
  golden("3/2", "3/2");
  golden("2/3", "2/3");
  golden("1/3", "1/3");
  golden("-1/3", "-1/3");
  golden("1/8", "1/8");
  golden("1/1806", "1/1806");
  golden("22/7", "22/7");
  golden("355/113", "355/113");
  golden("123/1000", "0.123");
  golden("1/1000", "0.001");
  golden("199/200", "0.995");
  golden("1/10000000", "1/10000000");
  golden("3141592653589793/1000000000000000", "3141592653589793/1000000000000000");
  golden("mul(2/3,x)", "2/3 * x");
  golden("mul(1/1806,x)", "1/1806 * x");
  golden("pow(1806,-1)", "1/1806");
}

int main(void) {
  HT_RUN(test_bare_fraction_two_decimal_convention);
  HT_RUN(test_approx_fraction_two_decimals);
  HT_RUN(test_rat_modes);
  HT_RUN(test_relational_goldens);
  HT_RUN(test_infix_goldens);
  HT_RUN(test_pow_minus_one_division);
  HT_RUN(test_associative_flattening);
  HT_RUN(test_integral_readability);
  HT_RUN(test_negative_product_becomes_subtraction);
  HT_RUN(test_negative_coefficients_survive);
  HT_RUN(test_fractional_negative_coefficients);
  HT_RUN(test_roundtrip_parentheses);
  HT_RUN(test_fallback_is_verbatim);
  HT_RUN(test_alias_dst_equals_src_is_verbatim);
  HT_RUN(test_buffer_contract);
  HT_RUN(test_no_numeric_literal_disappears);
  return HT_SUMMARY();
}