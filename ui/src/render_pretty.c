/* render_pretty.c - forma LEGIVEL da saida canonica do motor.
 *
 * O motor publica a arvore em sintaxe de chamada (add(mul(log(...),x),...)), que e fiel mas
 * ilegivel para humanos. Este modulo reescreve essa mesma arvore em infix com parenteses
 * minimos corretos pela precedencia:
 *   mul(2,x)                              -> 2*x
 *   div(1,add(x,1))                       -> 1/(x+1)
 *   pow(div(a,b),2)                       -> (a/b)^2
 *   neg(add(x,1))                         -> -(x+1)
 *   add(pow(x,2),mul(-1,pow(a,2)))        -> x^2 - a^2   (produto por -1 vira subtracao)
 *
 * Por que nao reaproveitar sm_render_linear(): ele desenha a arvore do PARSER da UI, cujo
 * catalogo de nomes e FECHADO (sin/log/...). A saida do motor usa OUTROS nomes e, la,
 * 'mul(2,x)' é literalmente nome desconhecido (medido: essa entrada devolve
 * erro[nome-desconhecido] coluna 1). Daqui a necessidade de um leitor proprio.
 *
 * CONTRATO DE FALHA HONESTA: qualquer construcao nao reconhecida cai em fallback com o texto
 * original COPIADO VERBATIM — nunca se inventa forma. Quem le passa a ver a canonica (que é
 * sempre correta) em vez de uma leitura bonita e possivelmente errada. Limite estrutural
 * estourado segue a mesma regra: ausencia de pretensao, nao truncamento silencioso.
 *
 * Contrato de buffer igual ao da casa: devolve bytes necessarios SEM NUL; escreve
 * NUL-terminado somente se cap >= necessario + 1 (cap insuficiente => nada escrito).
 * Sem malloc e sem estado global: a arena vive na pilha, entao a funcao eh REENTRANTE como o
 * resto do nucleo. */
#include "sym/render.h"
#include "sym/config.h"
#include "sym/util.h"

#ifndef SYM_UI_PRETTY_MAX_NODES
#define SYM_UI_PRETTY_MAX_NODES 512u
#endif
#ifndef SYM_UI_PRETTY_MAX_DEPTH
#define SYM_UI_PRETTY_MAX_DEPTH 20u
#endif

/* [PK-NONE] Sentinela de "no ausente". NAO se usa 0: o PRIMEIRO no da arena tem
 * indice 0, e usar 0 como invalido fazia toda expressao cair no fallback verbatim
 * (defeito medido antes desta correcao: mul(2,x) devolvia a propria canonica).
 */
#define PK_NONE 0xFFFFu

/* Precedencia: mesmo eixo conceitual do renderizador linear (docs/grammar.md §Renderizacao).
 * Os valores *_KID sao a exigencia minima da posicao, nao uma precedencia propria. */
enum { PP_REL = 0, PP_ADD = 1, PP_MUL = 2, PP_NEG = 3, PP_POW = 4, PP_ATOM = 5 };
/* [BUG-2] PP_REL é o piso da precedência: relações/cadeias de vírgulas são o contexto mais
 * externo; qualquer container ao redor delas as envolve em grupo (guarda barata, nunca exercitada
 * na canônica — relação não aninha em aritmética). */
enum { KID_ADD = PP_MUL, KID_MUL = PP_NEG }; /* filhos de soma exigem >ADD; de produto, >MUL */

typedef enum {
  PK_NUM = 1, /* literal numerico: span bruto, inclui sinal e fracao ('-1', '1/2') */
  PK_SYM,     /* nome: variavel, constante, 'C' */
  PK_CALL,    /* nome(args...) de funcao: sin, log, nonzero, ... */
  PK_ADD,     /* soma n-aria (n >= 2) */
  PK_MUL,     /* produto n-aria (n >= 2) */
  PK_DIV,     /* binario */
  PK_POW,     /* binario, associativa a direita */
  PK_NEG,     /* unario */
  PK_LIST,    /* [a,b,c] */
  PK_GROUP    /* (...) explicito na origem: preservado entre parenteses */
  /* [BUG-2] Relação 'lhs==rhs' (canônica '==(l,r)' nas famílias implícitas e linhas de solução
   * 'x=expr' do solve) e cadeia de vírgulas no TOPO (linhas de condicoes 'nonzero(a), nonzero(b)').
   * Eram construções que o leitor NÃO reconhecia e caíam em fallback verbatim — o dump cru que a
   * auditoria tríplice registrou como BUG-2 (evidence/repl_bug_report.md). */,
  PK_REL,     /* binária: lhs==rhs (impressa infix, sem grupos próprios) */
  PK_SEQ      /* n-ária APENAS no topo: expressões separadas por ',' impressas com ', ' */
} pk_kind;

typedef struct {
  pk_kind kind;
  unsigned short off;   /* offset do span na linha original (NUM/SYM/nome de CALL) */
  unsigned short len;   /* comprimento desse span */
  unsigned short kids_off; /* indice do PRIMEIRO filho em arena->kids */
  unsigned short nkids;    /*quantidade de filhos */
} pk_node;

typedef struct {
  const char* src;
  pk_node nodes[SYM_UI_PRETTY_MAX_NODES];
  unsigned short kids[SYM_UI_PRETTY_MAX_NODES * 2u]; /* FILHOS explicitos: um no pode ter arvores
                                                     * aninhadas, logo 'first + i'
                                                     * nao e endereco de irmao (defeito medido: em
                                                     * pow(div(a,b),2) o expoente lia o 'a' da div) */
  unsigned short n;    /* nos usados */
  unsigned short n_kids; /* entradas usadas em kids */
  unsigned short depth;
  bool bad; /* construcao nao reconhecida ou limite: chamador faz fallback verbatim */
  sm_rat_mode rat_mode; /* politica de racionais (ver sm_render_pretty_mode) */
  bool approx;          /* resultado aproximado: decimal 2 casas em fracao solta */
} pk_arena;

/* ---- arena ------------------------------------------------------------------ */

#define FRAC_DISP_MAX 400u
/* Forward: definicoes em [FRAC-DISP] abaixo; PK_REL (solucao x=p/q) usa-as. */
static bool try_frac_decimal_2dp(const char* src, char* out, size_t cap);
static bool try_rational_display(const char* src, char* out, size_t cap, sm_rat_mode mode);

static void arena_init(pk_arena* a, const char* src) {
  a->src = src;
  a->n = 0;
  a->n_kids = 0;
  a->depth = 0;
  a->bad = false;
}

static unsigned push_node(pk_arena* a, pk_kind kind, unsigned short off, unsigned short len) {
  if (a->n >= SYM_UI_PRETTY_MAX_NODES || a->bad) {
    a->bad = true;
    return 0;
  }
  a->nodes[a->n].kind = kind;
  a->nodes[a->n].off = off;
  a->nodes[a->n].len = len;
  a->nodes[a->n].kids_off = 0;
  a->nodes[a->n].nkids = 0;
  return a->n++;
}

static void add_kid(pk_arena* a, unsigned idx, unsigned kid) {
  if (kid == PK_NONE) {
    return;
  }
  if (a->n_kids >= (unsigned short)(sizeof(a->kids) / sizeof(a->kids[0]))) {
    a->bad = true; /* limite structural nomeado por comportamento: nunca truncamento mudo */
    return;
  }
  if (a->nodes[idx].nkids == 0) {
    a->nodes[idx].kids_off = (unsigned short)a->n_kids;
  }
  a->kids[a->n_kids++] = (unsigned short)kid;
  a->nodes[idx].nkids++;
}

static unsigned kid_at(const pk_arena* a, unsigned idx, unsigned i) {
  return a->kids[(unsigned)(a->nodes[idx].kids_off + i)];
}

/* ---- scanner ---------------------------------------------------------------- */

static const char* eat_ws(const char* p) {
  while (*p == ' ' || *p == '\t') {
    p++;
  }
  return p;
}

static bool ident_start(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
static bool ident_cont(char c) {
  return ident_start(c) || (c >= '0' && c <= '9') || c == '\'';
}
static bool digit_c(char c) {
  return c >= '0' && c <= '9';
}

/* Le UM atomo: literal numerico ou nome. Numericos aceitam sinal e fracao porque a saida
 * canonica os publica assim ('-1', '1/2'); o valor ja foi decidido pelo motor — aqui apenas
 * se imprime, nunca se recalcula. Retorna NULL quando nao ha atomo naquele ponto. */
static const char* scan_atom(const char* base, const char* p, unsigned short* off,
                             unsigned short* len) {
  const char* start = p;
  if (*p == '~') {
    /* [APPROX-IMPLICIT] '~' de Approximate: prefixo do literal (expandido na emissao). */
    p++;
    if (*p == '-') {
      p++;
    }
  } else if (*p == '-') {
    p++;
  }
  if (digit_c(*p)) {
    while (digit_c(*p) || *p == '.') {
      p++;
    }
    if (*p == '/' && digit_c(p[1])) { /* fracao simples: '1/2' */
      p += 2;
      while (digit_c(*p)) {
        p++;
      }
    }
    if (start[0] == '~' && p[0] == '+' && p[1] == '-') {
      /* [APPROX-UNC] sufixo '+-<cota>' do dump com erro armazenado: mesmo span. */
      p += 2;
      while (digit_c(*p) || *p == '.') p++;
      if (*p == 'e' || *p == 'E') {
        p++;
        if (*p == '+' || *p == '-') p++;
        while (digit_c(*p)) p++;
      }
    }
  } else if (ident_start(*p)) {
    while (ident_cont(*p)) {
      p++;
    }
  } else {
    return NULL;
  }
  if (p == start) {
    return NULL;
  }
  *off = (unsigned short)(start - base);
  *len = (unsigned short)(p - start);
  return p;
}

/* [KIDS-BLOCO] Filhos sao coletados LOCALMENTE e anexados de uma vez, no fim.
 *
 * Motivo (defeito medido): a lista global de filhos de um no so fica valida se as entradas
 * desse no forem CONTIGUAS. Anexando um filho por vez durante a parse, os netos — criados
 * enquanto o restante dos argumentos era lido — se interpolavam no meio: em
 * 'div(1,add(x,1))' o segundo filho do div apontava para o 'x' interno da soma em vez da
 * propria soma, e a saida vinha '1/x'. Coletar primeiro e anexar depois garante contiguidade
 * sem depender da ordem deparse. */
#define PK_MAX_ARGS 128u

typedef struct {
  unsigned v[PK_MAX_ARGS];
  unsigned short n;
} pk_args;

/* Devolve false em overflow: o chamador marca a->bad (fallback verbatim) —
 * nunca descartar um argumento em silêncio (EB-05-06-2: o 65º filho de
 * add(...) — o resto O(x^64) de uma série de ordem 64 — era engolido). */
static bool args_push(pk_args* ar, unsigned kid) {
  if (ar->n >= PK_MAX_ARGS) {
    return false;
  }
  ar->v[ar->n++] = kid;
  return true;
}

static void append_all_kids(pk_arena* a, unsigned idx, const pk_args* ar) {
  unsigned i;
  for (i = 0; i < ar->n; i++) {
    add_kid(a, idx, ar->v[i]);
  }
}

/* ---- parser (descendente recursivo; ordem deassociatividade: adicao < produto < potencia) */

static unsigned parse_add(pk_arena* a, const char** pp);
static unsigned parse_term(pk_arena* a, const char** pp);

/* Potencia: base atomica/chamada, expoente recursivo a direita (x^y^z preserva aAssociatividade
 * da origem porque a propria saida canonica ja vem agrupada). */
static unsigned parse_pow(pk_arena* a, const char** pp) {
  unsigned base;
  const char* p;
  if (a->depth >= SYM_UI_PRETTY_MAX_DEPTH) {
    a->bad = true;
    return PK_NONE;
  }
  a->depth++;
  base = parse_term(a, pp);
  a->depth--;
  if (base == PK_NONE) {
    return PK_NONE;
  }
  p = eat_ws(*pp);
  while (*p == '^') {
    unsigned expo;
    unsigned node;
    p = eat_ws(p + 1);
    expo = parse_pow(a, &p);
    if (expo == PK_NONE || a->bad) {
      a->bad = true;
      return PK_NONE;
    }
    node = push_node(a, PK_POW, 0, 0);
    add_kid(a, node, base);
    add_kid(a, node, expo);
    base = node;
    p = eat_ws(p);
  }
  *pp = p;
  return base;
}

/* Produto/divisao no mesmo nivel: 'a*b/c' e lido da esquerda para a direita, o que reproduce a
 * arvore canonica (ela nunca publica ambiguidade: cada nivel e um no proprio). */
static unsigned parse_mul(pk_arena* a, const char** pp) {
  unsigned cur;
  for (;;) {
    const char* p;
    cur = parse_pow(a, pp);
    if (cur == PK_NONE || a->bad) {
      a->bad = true;
      return PK_NONE;
    }
    p = eat_ws(*pp);
    if (*p != '*' && *p != '/') {
      *pp = p;
      return cur;
    }
    {
      unsigned right = parse_pow(a, &p);
      unsigned node;
      if (right == PK_NONE || a->bad) {
        a->bad = true;
        return PK_NONE;
      }
      node = push_node(a, (*p == '*') ? PK_MUL : PK_DIV, 0, 0);
      add_kid(a, node, cur);
      add_kid(a, node, right);
      cur = node;
      *pp = eat_ws(p);
    }
  }
}

/* Soma: aceita '+' explicito e '-1*' como子 de subtracao (impressao trata depois). Um sinal '-'
 * isolado nao aparece na saida canonica; se aparecer, o parser recusa e o fallback verbatim
 * assume — preferencia por honestidade a reinterpretacao. */
static unsigned parse_add(pk_arena* a, const char** pp) {
  unsigned first;
  first = parse_mul(a, pp);
  if (first == PK_NONE || a->bad) {
    a->bad = true;
    return 0;
  }
  {
    /* Acumula todos os termos ate nao haver mais '+'; no fim decide no vs many. */
    unsigned short kids[64];
    unsigned nk = 0;
    kids[nk++] = (unsigned short)first;
    for (;;) {
      const char* p = eat_ws(*pp);
      if (*p != '+') {
        break;
      }
      {
        unsigned term = parse_mul(a, &p);
        if (term == PK_NONE || a->bad) {
          a->bad = true;
          return 0;
        }
        if (nk >= (sizeof(kids) / sizeof(kids[0]))) {
          a->bad = true;
          return 0;
        }
        kids[nk++] = (unsigned short)term;
      }
    }
    if (nk == 1u) {
      *pp = eat_ws(*pp);
      return first;
    }
    {
      unsigned node = push_node(a, PK_ADD, 0, 0);
      unsigned i;
      for (i = 0; i < nk; i++) {
        add_kid(a, node, kids[i]);
      }
      *pp = eat_ws(*pp);
      return node;
    }
  }
}

/* Termo: grupo (...), lista [...], chamada nome(...) ou atomo. */
/* Estágios: (1) grupo '(' ... ')' recursivo; (2) átomo (número/símbolo);
 * (3) chamada nome(args); (4) potência via parse_pow. */
static unsigned parse_term_raw(pk_arena* a, const char** pp) {
  const char* p = eat_ws(*pp);
  const char* term_start = p; /* primeiro caractere do termo: decide SYM vs NUM */
  const char* base = a->src; /* spans sao RELATIVOS AO INICIO DA LINHA: usar o inicio do termo
                              * faria cada atomo aninhado imprimir caracteres errados (medido:
                              * 'add(pow(x,2),mul(-1,pow(a,2)))' saía como 'add(add(a,a),a)'). */
  unsigned short off = 0;
  unsigned short len = 0;
  const char* after;
  if (*p == '\0') {
    a->bad = true;
    return PK_NONE;
  }
  if (*p == '(') {
    unsigned inner;
    unsigned group;
    p = eat_ws(p + 1);
    inner = parse_add(a, &p);
    p = eat_ws(p);
    if (inner == PK_NONE || *p != ')' || a->bad) {
      a->bad = true;
      return PK_NONE;
    }
    group = push_node(a, PK_GROUP, 0, 0);
    add_kid(a, group, inner);
    *pp = eat_ws(p + 1);
    return group;
  }
  if (*p == '[') {
    pk_args items;
    unsigned list;
    items.n = 0;
    p = eat_ws(p + 1);
    if (*p == ']') {
      list = push_node(a, PK_LIST, 0, 0);
      *pp = eat_ws(p + 1);
      return list;
    }
    for (;;) {
      unsigned k = parse_add(a, &p);
      if (k == PK_NONE || a->bad) {
        a->bad = true;
        return PK_NONE;
      }
      if (!args_push(&items, (unsigned short)k)) {
        a->bad = true;
        return PK_NONE;
      }
      p = eat_ws(p);
      if (*p == ',') {
        p = eat_ws(p + 1);
        continue;
      }
      if (*p == ']') {
        list = push_node(a, PK_LIST, 0, 0);
        append_all_kids(a, list, &items);
        if (a->nodes[list].nkids != items.n) {
          a->bad = true;
          return PK_NONE;
        }
        *pp = eat_ws(p + 1);
        return list;
      }
      a->bad = true;
      return PK_NONE;
    }
  }
  after = NULL;
  if ((p[0] == '=' && p[1] == '=') || p[0] == '>' || p[0] == '<') {
    /* [BUG-2]/[DESIG-FASE1] Cabeçalhos relacionais não são identificadores para scan_atom
     * (medido: '==(a,b)' caía em fallback verbatim). O span alimenta o nó de chamada;
     * rewrite_ops promove a PK_REL. [DESIG-FASE1] os QUATRO operadores desigualdade da spec
     * ('>' '>=' '<' '<=', canônicos '>(l,r)' etc.) entram pela MESMA porta — exigência do dono:
     * comparação legível na borda, estritas e não-estritas DISTINTAS ('>' vs '>='). Sem '(' logo
     * depois a forma degenerada segue como folha (impressa verbatim — nada se inventa). */
    unsigned short rel_len = 1u;
    if (p[0] == '=') {
      rel_len = 2u;
    } else if (p[1] == '=') {
      rel_len = 2u;
    }
    off = (unsigned short)(p - base);
    len = rel_len;
    after = p + rel_len;
  } else {
    after = scan_atom(base, p, &off, &len);
    if (after == NULL) {
      a->bad = true;
      return PK_NONE;
    }
  }
  p = eat_ws(after);
  if (*p == '(') { /* chamada */
    pk_args args;
    unsigned call;
    args.n = 0;
    p = eat_ws(p + 1);
    if (*p == ')') {
      call = push_node(a, PK_CALL, off, len);
      *pp = eat_ws(p + 1);
      return call;
    }
    for (;;) {
      unsigned k = parse_add(a, &p);
      if (k == PK_NONE || a->bad) {
        a->bad = true;
        return PK_NONE;
      }
      if (!args_push(&args, (unsigned short)k)) {
        a->bad = true;
        return PK_NONE;
      }
      p = eat_ws(p);
      if (*p == ',') {
        p = eat_ws(p + 1);
        continue;
      }
      if (*p == ')') {
        call = push_node(a, PK_CALL, off, len);
        append_all_kids(a, call, &args);
        if (a->nodes[call].nkids != args.n) {
          a->bad = true; /* limite de argumentos: nomeado por comportamento, nao truncado */
          return PK_NONE;
        }
        *pp = eat_ws(p + 1);
        return call;
      }
      a->bad = true;
      return PK_NONE;
    }
  }
  {
    unsigned node = push_node(a,
                             ident_start(term_start[0]) || term_start[0] == '_' ? PK_SYM : PK_NUM,
                             off, len);
    *pp = after;
    return node;
  }
}

/* Wrapper: 'i' solto apos um termo eh multiplicacao pela unidade imaginaria
 * (forma canonica do dump de Complex: 'mul(...)i', 'pow(...)i'). Sem isto,
 * parse_term devolvia o termo e o 'i' restante fazia a linha cair no fallback
 * verbatim (golden 80 pinava a forma bruta). So 'i' isolado: 'ix'/'i2' sao
 * identificadores proprios e nao entram aqui. */
static unsigned parse_term(pk_arena* a, const char** pp) {
  unsigned term = parse_term_raw(a, pp);
  if (term == PK_NONE || a->bad) return term;
  const char* p = eat_ws(*pp);
  if (*p == 'i' && !ident_cont(p[1])) {
    unsigned imag;
    unsigned node;
    imag = push_node(a, PK_SYM, (unsigned short)(p - a->src), 1u);
    node = push_node(a, PK_MUL, 0, 0);
    add_kid(a, node, term);
    add_kid(a, node, imag);
    *pp = eat_ws(p + 1);
    return node;
  }
  *pp = p;
  return term;
}

/* ---- reescrita: chamadas-operador viram nos estruturais ----------------------
 *
 * A saida canonica expressa operadores como CHAMADAS (add(a,b), mul(-1,x), pow(x,2)). O parser
 * as registra como PK_CALL, e impressas como estao continuariam saindo em sintaxe de chamada —
 * exatamente o que este modulo existe para eliminar. Aqui cada chamada cujo nome eh um operador
 * do repertorio vira o no structural correspondente; aridade inesperada marca a->bad e o fallback
 * verbatim assume (nao se adivinha estrutura). */

static bool name_is(const char* src, unsigned short off, unsigned short len, const char* lit) {
  size_t i = 0;
  while (lit[i] != '\0') {
    if ((unsigned)i >= (size_t)len || src[(size_t)off + i] != lit[i]) {
      return false;
    }
    i++;
  }
  return (size_t)len == i;
}

/* Pós-ordem: reescreve os filhos e depois a própria chamada (operação
 * sobre operadores de lista/cadeia); teto de profundidade marca a.bad. */
static void rewrite_ops(pk_arena* a, unsigned idx, unsigned depth) {
  unsigned i;
  pk_kind kind;
  unsigned short want_kids;
  const pk_node* nd;
  if (idx == PK_NONE || depth > SYM_UI_PRETTY_MAX_DEPTH) {
    if (depth > SYM_UI_PRETTY_MAX_DEPTH) {
      a->bad = true;
    }
    return;
  }
  nd = &a->nodes[idx];
  for (i = 0; i < nd->nkids; i++) {
    rewrite_ops(a, kid_at(a, idx, i), depth + 1u);
  }
  if (a->nodes[idx].kind != PK_CALL) {
    return;
  }
  {
    unsigned short off = a->nodes[idx].off;
    unsigned short len = a->nodes[idx].len;
    unsigned nk = a->nodes[idx].nkids;
    if (name_is(a->src, off, len, "add")) {
      kind = PK_ADD;
      want_kids = 2; /* n-aria na pratica; <2 nao é soma */
      /* [BUG-2/FOLD] Chamada UNÁRIA add(a)/mul(a): identidade estrita (produto/soma de um único
       * termo é o próprio termo). MEDIDO: a canônica publica mul(pow(x,-2)) quando um nó Mul tem
       * um único filho (deq_drop_zero_terms refaz nós com lista de tamanho 1), e a aridade rígida
       * abaixo marcava bad — uma única subárvore inteira virava dump cru. Como os filhos são
       * reescritos ANTES do pai (pós-ordem), copiar o nó filho já estrutural para este slot é
       * identidade de apresentação: mesma árvore, menos ruído. */
      if (nk == 1u) {
        a->nodes[idx] = a->nodes[kid_at(a, idx, 0)];
        return;
      }
    } else if (name_is(a->src, off, len, "mul")) {
      kind = PK_MUL;
      want_kids = 2;
      if (nk == 1u) { /* mesma identidade unária de add: produto de um fator é o fator */
        a->nodes[idx] = a->nodes[kid_at(a, idx, 0)];
        return;
      }
    } else if (name_is(a->src, off, len, "==") || name_is(a->src, off, len, ">") ||
               name_is(a->src, off, len, ">=") || name_is(a->src, off, len, "<") ||
               name_is(a->src, off, len, "<=")) {
      /* [BUG-2]+[DESIG-FASE1] Relações canônicas da casa (cond_equal/cond_greater/...): imprime-se
       * infix. Desigualdades strict/não-strict permanecem VISUALMENTE DISTINTAS na borda (spec §1).
       * RELAÇÃO ANINHADA dentro de relação NÃO reparseia pela gramática UI (um operador por linha):
       * marca bad → fallback verbatim honesto (nunca forma que reparseia errado). */
      kind = PK_REL;
      want_kids = 2;
      if (nk == 2u) {
        const unsigned short l = kid_at(a, idx, 0);
        const unsigned short r = kid_at(a, idx, 1);
        if (a->nodes[l].kind == PK_REL ||
            a->nodes[r].kind == PK_REL) {
          a->bad = true;
          return;
        }
      }
    } else if (name_is(a->src, off, len, "div")) {
      kind = PK_DIV;
      want_kids = 2;
    } else if (name_is(a->src, off, len, "pow")) {
      kind = PK_POW;
      want_kids = 2;
    } else if (name_is(a->src, off, len, "neg")) {
      kind = PK_NEG;
      want_kids = 1;
    } else {
      return; /* funcao do catalogo: segue impressa como chamada */
    }
    if (nk < want_kids) {
      a->bad = true; /* aridade fora do repertorio: honestamente verbatim */
      return;
    }
    if ((kind == PK_DIV || kind == PK_POW || kind == PK_NEG || kind == PK_REL) && nk != want_kids) {
      a->bad = true;
      return;
    }
    a->nodes[idx].kind = kind;
  }
}

/* ---- impressao -------------------------------------------------------------- */

static unsigned prec_of(pk_kind k) {
  switch (k) {
    case PK_REL:
    case PK_SEQ: return PP_REL;
    case PK_ADD: return PP_ADD;
    case PK_MUL:
    case PK_DIV: return PP_MUL;
    case PK_NEG: return PP_NEG;
    case PK_POW: return PP_POW;
    default: return PP_ATOM;
  }
}

static void emit_node(const pk_arena* a, unsigned idx, unsigned req, sm_buf* out, unsigned depth);

/* ---- guardas de ROUND-TRIP ([BUG-1] evidence/repl_bug_report.md) ----------------------
 *
 * O formatador canonico publica racionais como TOKEN UNICO ('2/5'), mas a gramatica de ENTRADA
 * (parser.c) le '/' como operador binario associativo a ESQUERDA e o NUM nunca leva barra. Logo,
 * um token '2/5' solto dentro de uma potencia e reparseado com OUTRA arvore: medido,
 * '2/5^1/2' virava ((2/5)^1)/2 = 1/5 (simplify(2/5^1/2) publicava 2*10^(-1) no proprio REPL).
 * Regra: todo operando de ^ (base e expoente) e todo denominador de / cujo folha-span numerico
 * contem '/' (ou comeca com '-', no caso da base — '-3^x' se le -(3^x)) ganha parentesis.
 * Grupos explicitos sao atravessados: '(2/5)' na origem continua exigindo a guarda. */
static unsigned unwrap_group(const pk_arena* a, unsigned idx) {
  while (a->nodes[idx].kind == PK_GROUP) {
    idx = kid_at(a, idx, 0);
  }
  return idx;
}

/* true se o folha numerico em idx (atraves GRUPO) tem span que COMECA com o caractere dado. */
static bool leaf_num_begins_with(const pk_arena* a, unsigned idx, char c) {
  const pk_node* nd = &a->nodes[unwrap_group(a, idx)];
  return nd->kind == PK_NUM && nd->len > 0u && a->src[(size_t)nd->off] == c;
}

/* true se o span do folha numerico em idx (atraves GRUPO) contem '/'. */
static bool leaf_num_has_slash(const pk_arena* a, unsigned idx) {
  const pk_node* nd = &a->nodes[unwrap_group(a, idx)];
  unsigned short i;
  if (nd->kind != PK_NUM) {
    return false;
  }
  for (i = 0; i < nd->len; i++) {
    if (a->src[(size_t)nd->off + i] == '/') {
      return true;
    }
  }
  return false;
}

static void emit_span(const pk_arena* a, unsigned idx, sm_buf* out) {
  unsigned i;
  unsigned short off = a->nodes[idx].off;
  for (i = 0; i < a->nodes[idx].len; i++) {
    sm_buf_ch(out, a->src[off + i]);
  }
}

/* ---- Sinal de produto generalizado -------------------------------------------------------
 * Um produto com numero IMPAR de fatores numericos negativos eh negativo como um todo:
 * 'mul(cos, -1, sin)' imprime '-cos * sin', nunca 'cos * -1 * sin'; 'mul(-1, -1, x)' eh
 * positivo ('x'). Antes so o PRIMEIRO fator negativo colapsava (goldens 05/389 pinavam o
 * verbatim interno); agora qualquer posicao colapsa, em qualquer profundidade. */
static bool pk_num_negative(const pk_arena* a, unsigned k) {
  return a->nodes[k].kind == PK_NUM && a->nodes[k].len > 0u && a->src[a->nodes[k].off] == '-';
}

static void collect_mul_factors(const pk_arena* a, unsigned idx, unsigned short* kids,
                                unsigned* n) {
  unsigned i;
  if (a->nodes[idx].kind == PK_MUL) {
    for (i = 0; i < a->nodes[idx].nkids && *n < 64u; i++) {
      collect_mul_factors(a, kid_at(a, idx, i), kids, n);
    }
    return;
  }
  if (*n < 64u) {
    kids[*n] = (unsigned short)idx;
    (*n)++;
  }
}

static bool mul_is_negative(const pk_arena* a, unsigned idx) {
  unsigned short kids[64];
  unsigned n = 0;
  unsigned i;
  int negatives = 0;
  collect_mul_factors(a, idx, kids, &n);
  for (i = 0; i < n; i++) {
    if (pk_num_negative(a, kids[i])) negatives++;
  }
  return (negatives % 2) != 0;
}

static bool term_is_negative(const pk_arena* a, unsigned k) {
  if (a->nodes[k].kind == PK_NEG) return true;
  if (a->nodes[k].kind == PK_MUL) return mul_is_negative(a, k);
  return pk_num_negative(a, k);
}

/* ---- apresentacao de Pow(Add, -1) em Mul como divisao -------------------------
 * 'mul(x, pow(add(pow(x,2),-2), -1))' imprime 'x / (x^2 - 2)' (pedido do dono:
 * simplify(D(intg(x/(x^2-2),x),x)) deve ser x/(x^2-2)). Restrito a: exatamente
 * UM fator Pow com expoente literal '-1' cuja base e Add contendo um Pow no
 * interior (base nao-linear). Bases atomicas/funcao (x^(-1), cosh(x)^(-1)),
 * expoente != -1 e Adds lineares (x-2) mantem a forma ^(-1) dos goldens. */
static bool pk_contains_pow(const pk_arena* a, unsigned idx, unsigned depth) {
  if (depth > SYM_UI_PRETTY_MAX_DEPTH) return false;
  if (a->nodes[idx].kind == PK_POW) return true;
  unsigned i;
  for (i = 0; i < a->nodes[idx].nkids; i++) {
    if (pk_contains_pow(a, kid_at(a, idx, i), depth + 1u)) return true;
  }
  return false;
}

/* Litera numerica inteira sem sinal (denominador canonico de racional): so digitos. */
static bool pk_num_is_int_literal(const pk_arena* a, unsigned idx) {
  const pk_node* nd = &a->nodes[unwrap_group(a, idx)];
  if (nd->kind != PK_NUM || nd->len == 0u) return false;
  for (unsigned i = 0; i < nd->len; i++)
    if (a->src[(size_t)nd->off + i] < '0' || a->src[(size_t)nd->off + i] > '9') return false;
  return true;
}

static bool pk_num_is_minus_one(const pk_arena* a, unsigned idx) {
  const pk_node* nd = &a->nodes[unwrap_group(a, idx)];
  return nd->kind == PK_NUM && nd->len == 2u && a->src[(size_t)nd->off] == '-' &&
         a->src[(size_t)nd->off + 1u] == '1';
}

/* Imprime os fatores de um produto ja achatado, com magnitudes: fator negativo perde o
 * sinal (e some se for exatamente '-1'); 'negate' inverte a paridade do sinal geral. */
/* [ZERO-GUARD] A absorção de zero num produto só é apresentação segura
 * quando nenhum outro fator pode ser infinito/pólo: Pow com expoente
 * numérico negativo (x^(-1), 0^(-1)) ou folha ±infinity/indeterminate.
 * 0 * x^(-1) é indeterminado em x=0 (DEC-13/D04, mesma guarda do fold do
 * REPL) — absorver publicaria '0' onde o AST preservava mul(0,pow(x,-1)).
 * Varre recursivamente (inclusive dentro de Add/Fn), como o fold. */
static bool pk_leaf_span_is(const pk_arena* a, unsigned idx, const char* word) {
  const pk_node* nd = &a->nodes[unwrap_group(a, idx)];
  size_t len = sm_strlen(word);
  if ((nd->kind != PK_NUM && nd->kind != PK_SYM) || nd->len != len) return false;
  size_t j;
  for (j = 0; j < len; j++)
    if (a->src[(size_t)nd->off + j] != word[j]) return false;
  return true;
}
static bool pk_pow_has_negative_exponent(const pk_arena* a, unsigned idx) {
  unsigned ei = unwrap_group(a, kid_at(a, idx, 1));
  const pk_node* en = &a->nodes[ei];
  if (en->kind == PK_NEG) return true;
  return en->kind == PK_NUM && en->len > 0u && a->src[en->off] == '-';
}
static bool pk_subtree_has_unsafe_factor(const pk_arena* a, unsigned idx, unsigned depth) {
  if (idx == PK_NONE || depth > SYM_UI_PRETTY_MAX_DEPTH) return false;
  const pk_node* nd = &a->nodes[idx];
  if (nd->kind == PK_POW && nd->nkids == 2u && pk_pow_has_negative_exponent(a, idx)) return true;
  if (pk_leaf_span_is(a, idx, "+infinity") || pk_leaf_span_is(a, idx, "-infinity") ||
      pk_leaf_span_is(a, idx, "infinity") || pk_leaf_span_is(a, idx, "indeterminate"))
    return true;
  unsigned i;
  for (i = 0; i < nd->nkids; i++)
    if (pk_subtree_has_unsafe_factor(a, kid_at(a, idx, i), depth + 1u)) return true;
  return false;
}
static void emit_mul_factors(const pk_arena* a, unsigned idx, sm_buf* out, unsigned depth,
                             bool negate) {
  unsigned short kids[64];
  unsigned n = 0;
  unsigned i;
  bool negative = mul_is_negative(a, idx) != negate;
  bool first = true;
  collect_mul_factors(a, idx, kids, &n);
  /* Fator zero absorve o produto: imprimir '0', nunca '-0' (medido:
   * adjugate([[1,0],[0,1]]) saía 'list(list(1,-0),...)') — só sem fator
   * inseguro (pólo/infinito) em outro fator (ZERO-GUARD acima). */
  {
    bool has_zero = false;
    bool unsafe = false;
    for (i = 0; i < n; i++) {
      if (a->nodes[kids[i]].kind == PK_NUM && a->nodes[kids[i]].len == 1u &&
          a->src[a->nodes[kids[i]].off] == '0')
        has_zero = true;
      else if (pk_subtree_has_unsafe_factor(a, kids[i], 0u))
        unsafe = true;
    }
    if (has_zero && !unsafe) {
      sm_buf_ch(out, '0');
      return;
    }
  }
  /* [DIV-APRESENTACAO] exatamente um Pow(Add-com-Pow, -1) em Mul -> divisao. */
  {
    unsigned di = 64u;
    unsigned dcnt = 0;
    for (i = 0; i < n; i++) {
      unsigned k = kids[i];
      if (a->nodes[k].kind == PK_POW && a->nodes[k].nkids == 2u &&
          pk_num_is_minus_one(a, kid_at(a, k, 1)) &&
          ((a->nodes[kid_at(a, k, 0)].kind == PK_ADD &&
            pk_contains_pow(a, kid_at(a, k, 0), 0u)) ||
           (pk_num_is_int_literal(a, kid_at(a, k, 0)) &&
            !(a->nodes[kid_at(a, k, 0)].len == 1u &&
              a->src[(size_t)a->nodes[kid_at(a, k, 0)].off] == '0')))) {
        di = i;
        dcnt++;
      }
    }
    if (dcnt == 1u && n >= 2u) {
      unsigned base = kid_at(a, kids[di], 0);
      int nneg = 0;
      for (i = 0; i < n; i++) {
        if (i != di && pk_num_negative(a, kids[i])) nneg++;
      }
      if ((nneg % 2) != 0) sm_buf_ch(out, '-');
      bool first_num = true;
      {
        for (i = 0; i < n; i++) {
          if (i == di) continue;
          unsigned k = kids[i];
          if (a->nodes[k].kind == PK_NUM && a->nodes[k].len == 1u &&
              a->src[(size_t)a->nodes[k].off] == '1') {
            continue;
          }
          if (pk_num_negative(a, k)) {
            unsigned j;
            bool only_one = (a->nodes[k].len == 2u && a->src[(size_t)a->nodes[k].off + 1u] == '1');
            if (only_one) continue;
            if (!first_num) sm_buf_puts(out, " * ");
            for (j = 1u; j < a->nodes[k].len; j++) sm_buf_ch(out, a->src[(size_t)a->nodes[k].off + j]);
            first_num = false;
          } else {
            if (!first_num) sm_buf_puts(out, " * ");
            emit_node(a, k, KID_MUL, out, depth + 1u);
            first_num = false;
          }
        }
      }
      if (first_num) sm_buf_ch(out, '1'); /* numerador so '1'/'-1' (ex.: mul(1,pow(3,-1))) */
      /* Denominador numerico: '22/7' (como fracao solta); simbolico: 'x / (x^2 - 2)'. */
      if (pk_num_is_int_literal(a, base)) {
        sm_buf_ch(out, '/');
      } else {
        sm_buf_puts(out, " / ");
      }
      emit_node(a, base, PP_MUL, out, depth + 1u);
      return;
    }
  }
  if (negative) {
    sm_buf_ch(out, '-');
  }
  for (i = 0; i < n; i++) {
    unsigned k = kids[i];
    if (a->nodes[k].kind == PK_NUM && a->nodes[k].len == 1u && a->src[a->nodes[k].off] == '1') {
      continue; /* '1' some: identidade multiplicativa (medido: '1 * 3^(1/2) * i') */
    }
    if (pk_num_negative(a, k)) {
      unsigned j;
      bool only_one = (a->nodes[k].len == 2u && a->src[a->nodes[k].off + 1u] == '1');
      if (only_one) continue; /* '-1' some: o sinal geral ja foi emitido */
      if (!first) sm_buf_puts(out, " * ");
      for (j = 1u; j < a->nodes[k].len; j++) sm_buf_ch(out, a->src[a->nodes[k].off + j]);
      first = false;
    } else {
      if (!first) sm_buf_puts(out, " * ");
      emit_node(a, k, KID_MUL, out, depth + 1u);
      first = false;
    }
  }
  if (first) {
    /* Nenhum fator sobreviveu aos skips de '1'/'-1' (ex.: mul(-1, 1) vindo de
     * negated(1) em cofactor/adjugate): imprimir o valor residual, nunca um
     * '-' solto (medido: adjugate([[2,1],[1,2]]) saía 'list(list(2,-),...)'). */
    sm_buf_ch(out, '1');
  }
}

/* Termo negativo na posicao de ABERTURA da cadeia: nao ha nada a subtrair, entao o sinal vira
 * prefixo do proprio termo ("-3 * exp(x) * x^2"), e nunca "+ -3 * ..." como acontecia quando o
 * primeiro filho era uma soma aninhada com termo negativo dentro (medido: a primitiva de
 * intg(x^3*exp(x),x) publicava '... + -3 * exp(x) * x^2 ...'). Retorna true se imprimiu. */
static bool emit_leading_negative(const pk_arena* a, unsigned k, sm_buf* out, unsigned depth) {
  /* O sinal pertence a esta funcao: no caminho de termo INTERMEDIARIO quem escreve o ' - ' eh o
   * chamador, mas na posicao de abertura nao ha separador — omitir aqui fazia o termo negativo
   * sumir com o proprio sinal (medido: log(-1*a+x) saía como log(a+x), trocando o valor).
   * Termo POSITIVO devolve false sem escrever NADA: a versao anterior gravava o '-' antes de
   * checar e publicava '-x + 1' para add(x,1). */
  if (!term_is_negative(a, k)) {
    return false;
  }
  if (a->nodes[k].kind == PK_MUL) {
    emit_mul_factors(a, k, out, depth, false); /* imprime o '-' geral + magnitudes */
    return true;
  }
  sm_buf_ch(out, '-');
  if (a->nodes[k].kind == PK_NEG) {
    emit_node(a, kid_at(a, k, 0), PP_POW, out, depth + 1u);
    return true;
  }
  /* Literal negativo puro: magnitude sem o sinal. */
  {
    unsigned i;
    for (i = 1u; i < a->nodes[k].len; i++) sm_buf_ch(out, a->src[a->nodes[k].off + i]);
  }
  return true;
}

/* A cadeia de somas eh plana para efeito de apresentacao ('+' associativo): somas aninhadas sao
 * atravessadas sem criar grupo, mantendo a posicao do termo na cadeia. `first` diz se ainda nao
 * houve termo impresso — e essaposicao decide entre forma com prefixo '-' e forma com '+ '/'- '. */
static void emit_add_chain(const pk_arena* a, unsigned idx, sm_buf* out, unsigned depth, bool* first);


/* Cadeia de somas ACHATA para apresentacao: '+' eh associativo, logo somas aninhadas nao formam
 * grupo — atravessamos e mantemos a posicao do termo na cadeia. Isso elimina o '+ -3 * ...' que
 * saía quando um grupo negativo comecava uma sub-soma (medido na primitiva de intg(x^3*exp(x),x)). */
static void emit_add_chain(const pk_arena* a, unsigned idx, sm_buf* out, unsigned depth, bool* first) {
  unsigned i;
  for (i = 0; i < a->nodes[idx].nkids; i++) {
    unsigned k = kid_at(a, idx, i);
    if (a->nodes[k].kind == PK_ADD) {
      emit_add_chain(a, k, out, depth + 1u, first); /* continua a mesma cadeia */
      continue;
    }
    if (!*first) {
      /* Primeiro termo da cadeia: sem separador antes; negativo ganha prefixo '-' proprio. */
      if (!emit_leading_negative(a, k, out, depth + 1u)) {
        emit_node(a, k, PP_ADD, out, depth + 1u);
      }
      *first = true; /* BUGFIX: era 'false', o que deixava TODOS os termos na posicao de abertura
                      * (medido: 'add(p,q)' saía 'pq', sem operador nenhum entre eles). */
      continue;
    }
    if (a->nodes[k].kind == PK_NEG) {
      sm_buf_puts(out, " - ");
      if (a->nodes[kid_at(a, k, 0)].kind == PK_MUL) {
        emit_mul_factors(a, kid_at(a, k, 0), out, depth, true); /* inverte a paridade */
      } else {
        emit_node(a, kid_at(a, k, 0), PP_POW, out, depth + 1u);
      }
      continue;
    }
    if (a->nodes[k].kind == PK_NUM && a->nodes[k].len > 0u &&
        a->src[a->nodes[k].off] == '-') {
      /* Literal negativo (ex.: racional -1 vindo do adaptador): 'x - 1', nunca 'x + -1'
       * (magnitudes com '/': '1/2' -> 'x - 1/2'). */
      sm_buf_puts(out, " - ");
      {
        unsigned i;
        unsigned short off = a->nodes[k].off;
        for (i = 1u; i < a->nodes[k].len; i++) sm_buf_ch(out, a->src[off + i]);
      }
      continue;
    }
    if (a->nodes[k].kind == PK_MUL && mul_is_negative(a, k)) {
      sm_buf_puts(out, " - ");
      emit_mul_factors(a, k, out, depth, true); /* inverte a paridade: magnitudes positivas */
      continue;
    }
    sm_buf_puts(out, " + ");
    emit_node(a, k, KID_ADD, out, depth + 1u);
  }
}

/* Emite um nó respeitando precedência: envolve em parênteses quando
 * prec_of(kind) < req, depois despacha por kind para o emissor da família
 * (add/mul/pow/chamada/átomo). */
static void emit_node(const pk_arena* a, unsigned idx, unsigned req, sm_buf* out, unsigned depth) {
  const pk_node* nd = &a->nodes[idx];
  unsigned need = (prec_of(nd->kind) < req) ? 1u : 0u;
  unsigned i;
  if (depth > SYM_UI_PRETTY_MAX_DEPTH) {
    sm_buf_puts(out, "?");
    return;
  }
  if (need) {
    sm_buf_ch(out, '(');
  }
  switch (nd->kind) {
    case PK_ADD: {
      bool first = false;
      emit_add_chain(a, idx, out, depth, &first);
      break;
    }
    case PK_MUL: {
      /* Sinal generalizado (ver emit_mul_factors): numero impar de fatores numericos
       * negativos dobra o sinal em '-' na frente, com magnitudes — 'mul(cos, -1, sin)'
       * vira '-cos * sin', nunca 'cos * -1 * sin'. Parenteses de base de potencia sao
       * tratados pelo wrapper de precendencia de emit_node. */
      emit_mul_factors(a, idx, out, depth, false);
      break;
    }
    case PK_DIV: {
      emit_node(a, kid_at(a, idx, 0), PP_MUL, out, depth + 1u);
      sm_buf_ch(out, '/');
      /* [ROUNDTRIP-DEN] Denominador numerico com '/' ganha grupo: 'a/2/5' se le (a/2)/5,
       * nao a/(2/5). Sinal negativo dispensa grupo ('a/-2' liga o '-' ao unary no lugar certo). */
      if (leaf_num_has_slash(a, kid_at(a, idx, 1))) {
        sm_buf_ch(out, '(');
        emit_node(a, kid_at(a, idx, 1), KID_MUL, out, depth + 1u);
        sm_buf_ch(out, ')');
        break;
      }
      emit_node(a, kid_at(a, idx, 1), KID_MUL, out, depth + 1u);
      break;
    }
    case PK_POW: {
      unsigned base = kid_at(a, idx, 0);
      unsigned expo = kid_at(a, idx, 1); /* [MSVC-W4] tipo explicito: indices sao unsigned internos */
      /* Base 1: pow(1,-1) e' 1 (sem '1/1'). */
      if (pk_num_is_minus_one(a, expo) && a->nodes[unwrap_group(a, base)].kind == PK_NUM &&
          a->nodes[unwrap_group(a, base)].len == 1u &&
          a->src[(size_t)a->nodes[unwrap_group(a, base)].off] == '1') {
        sm_buf_ch(out, '1');
        break;
      }
      /* Denominador numerico solto: pow(3,-1) -> 1/3 (reparseia para o mesmo). */
      if (pk_num_is_minus_one(a, expo) && pk_num_is_int_literal(a, base) &&
          !(a->nodes[unwrap_group(a, base)].len == 1u &&
            a->src[(size_t)a->nodes[unwrap_group(a, base)].off] == '0')) {
        sm_buf_ch(out, '1');
        sm_buf_ch(out, '/');
        emit_node(a, base, PP_MUL, out, depth + 1u);
        break;
      }
      /* [POW-BASE/ROUNDTRIP] Base numerica COM '/' ou COMECANDO com '-' ganha parenteses:
       * '2/5^1/2' reparseia como ((2/5)^1)/2 e '-3^x' como -(3^x) — ambos trocam o valor. */
      if (leaf_num_has_slash(a, base) || leaf_num_begins_with(a, base, '-')) {
        sm_buf_ch(out, '(');
        emit_node(a, base, PP_ATOM, out, depth + 1u);
        sm_buf_ch(out, ')');
      } else {
        emit_node(a, base, PP_ATOM, out, depth + 1u);
      }
      sm_buf_ch(out, '^');
      /* [POW-SIGN][ROUNDTRIP-EXP] Expoente que COMECA com '-' ou CONTEM '/' ganha parenteses:
       * 'cos(x)^-2' se le ambiguo na tela e 'x^1/2' reparseia como (x^1)/2. Parentesis deixam
       * a leitura unica sem alterar valor. */
      if (leaf_num_begins_with(a, expo, '-') || leaf_num_has_slash(a, expo)) {
        sm_buf_ch(out, '(');
        emit_node(a, expo, PP_POW, out, depth + 1u);
        sm_buf_ch(out, ')');
        break;
      }
      emit_node(a, expo, PP_POW, out, depth + 1u);
      break;
    }
    case PK_NEG: {
      if (a->nodes[kid_at(a, idx, 0)].kind == PK_MUL) {
        emit_mul_factors(a, kid_at(a, idx, 0), out, depth, true); /* inverte a paridade */
      } else {
        sm_buf_ch(out, '-');
        emit_node(a, kid_at(a, idx, 0), PP_POW, out, depth + 1u);
      }
      break;
    }
    case PK_CALL: {
      emit_span(a, idx, out);
      sm_buf_ch(out, '(');
      for (i = 0; i < nd->nkids; i++) {
        if (i > 0) {
          sm_buf_ch(out, ',');
        }
        emit_node(a, kid_at(a, idx, i), PP_ADD, out, depth + 1u);
      }
      sm_buf_ch(out, ')');
      break;
    }
    case PK_LIST: {
      sm_buf_ch(out, '[');
      for (i = 0; i < nd->nkids; i++) {
        if (i > 0) {
          sm_buf_ch(out, ',');
        }
        emit_node(a, kid_at(a, idx, i), PP_ADD, out, depth + 1u);
      }
      sm_buf_ch(out, ']');
      break;
    }
    case PK_GROUP: {
      emit_node(a, kid_at(a, idx, 0), PP_ADD, out, depth + 1u);
      break;
    }
    case PK_REL: {
      /* [BUG-2] Relação infix com o SEPARADOR DA ORIGEM no span do nó: '==' da canônica
       * '==(l,r)', '=' das linhas de solução do solve ('x=-3/2' continua 'x=-3/2') e —
       * [DESIG-FASE1] '>' '>=' '<' '<=' das desigualdades. Os quatro operadores novos saem com
       * ESPAÇOS ao redor (forma legível pedida pelo dono: '2 * k + 1 > 0'); '=='/'=' mantêm o
       * histórico SEM espaços para não mover um único golden existente (disciplina byte-a-byte).
       * Ambos os lados em contexto completo de relação. */
      emit_node(a, kid_at(a, idx, 0), PP_REL, out, depth + 1u);
      const bool spaced_rel = nd->len >= 1u &&
                              (a->src[(size_t)nd->off] == '>' || a->src[(size_t)nd->off] == '<' ||
                               a->src[(size_t)nd->off] == '!');  /* '!=': 'y != 1' com espaços */
      if (spaced_rel) {
        sm_buf_ch(out, ' ');
      }
      if (nd->len >= 1u) {
        /* span gravado no nó: '=' das linhas de solve ou '==' da chamada canônica ==(...);
         * spans são relativos ao início da linha e sempre cabem (vieram do parser). */
        unsigned short t;
        for (t = 0; t < nd->len; t++) {
          sm_buf_ch(out, a->src[(size_t)nd->off + t]);
        }
      } else {
        sm_buf_puts(out, "=="); /* defensivo: relação sem span conhecido */
      }
      if (spaced_rel) {
        sm_buf_ch(out, ' ');
      }
      /* [SOLUCAO-RAT] Linha de solucao 'x=p/q' (operador '=' simples): o RHS e'
       * um valor de solucao, nao coeficiente de expressao — aplica-se a mesma
       * politica de fracao solta (rat auto/frac/dec/sci; 2 casas se aproximado),
       * em vez de imprimir p/q literal. */
      {
        unsigned rhs = unwrap_group(a, kid_at(a, idx, 1));
        const pk_node* rn = &a->nodes[rhs];
        /* RHS token unico [-]digitos/digitos (span PK_NUM com '/'): valor de
         * solucao que passa pela politica de fracao solta. */
        bool lone_rat = nd->len == 1u && a->src[(size_t)nd->off] == '=' &&
                        rn->kind == PK_NUM && rn->len > 0u && rn->len <= FRAC_DISP_MAX;
        if (lone_rat) {
          char pq[FRAC_DISP_MAX + 4u];
          size_t w = 0;
          while (w < rn->len) pq[w] = a->src[(size_t)rn->off + w], w++;
          pq[w] = '\0';
          char rendered[FRAC_DISP_MAX + 16u];
          bool ok = a->approx ? try_frac_decimal_2dp(pq, rendered, sizeof(rendered))
                              : (a->rat_mode != SM_RAT_FRAC &&
                                 try_rational_display(pq, rendered, sizeof(rendered), a->rat_mode));
          if (ok) {
            sm_buf_puts(out, rendered);
            break;
          }
        }
      }
      emit_node(a, kid_at(a, idx, 1), PP_REL, out, depth + 1u);
      break;
    }
    case PK_SEQ: {
      /* [BUG-2] Cadeia de vírgulas do topo: cada elemento é uma expressão completa. */
      for (i = 0; i < nd->nkids; i++) {
        if (i > 0u) {
          sm_buf_puts(out, ", ");
        }
        emit_node(a, kid_at(a, idx, i), PP_REL, out, depth + 1u);
      }
      break;
    }
    default: { /* NUM | SYM: span bruto da origem */
      /* [APPROX-IMPLICIT] '~' de Approximate (dump canônico): o marcador implica
       * incerteza implícita de uma unidade na última casa exibida —
       * '~1.2345' vira '1.2345 +- 0.0001' (sinal +- UTF-8), sem '~'. Só
       * apresentação: o dump canônico e o valor interno não mudam. */
      if (nd->kind == PK_NUM && nd->len >= 2u && a->src[(size_t)nd->off] == '~') {
        const char* d = a->src + (size_t)nd->off + 1u;
        size_t dl = nd->len - 1u;
        size_t i = 0;
        bool ok = dl > 0u;
        if (i < dl && d[i] == '-') i++;
        size_t int_digits = 0;
        while (i < dl && d[i] >= '0' && d[i] <= '9') { i++; int_digits++; }
        unsigned places = 0;
        if (i < dl && d[i] == '.') {
          i++;
          while (i < dl && d[i] >= '0' && d[i] <= '9') { i++; places++; }
        }
        /* Sufixo explicito '+-<cota>' (dump com erro armazenado): usa a cota
         * real em vez da convencao de uma unidade na ultima casa. */
        const char* explicit_err = NULL;
        size_t explicit_err_len = 0;
        if (i + 1u < dl && d[i] == '+' && d[i + 1u] == '-') {
          explicit_err = d + i + 2u;
          explicit_err_len = dl - (i + 2u);
          if (explicit_err_len == 0u || explicit_err_len > 24u) explicit_err = NULL;
        }
        if (!ok || int_digits == 0u || (i != dl && explicit_err == NULL)) ok = false;
        if (ok) {
          /* Em operando de qualquer operador, parentese: 'x^2' nao pode
           * grudar no erro ('1.234500 +- 0.000001^2' leria errado). */
          const bool paren = (req != PP_REL);
          if (paren) sm_buf_ch(out, '(');
          for (size_t z = 0; z < i; z++) sm_buf_ch(out, d[z]);
          sm_buf_ch(out, ' ');
          sm_buf_ch(out, (char)0xC2);
          sm_buf_ch(out, (char)0xB1);
          sm_buf_ch(out, ' ');
          if (explicit_err != NULL) {
            for (size_t z = 0; z < explicit_err_len; z++) sm_buf_ch(out, explicit_err[z]);
          } else if (places == 0u) {
            sm_buf_ch(out, '1');
          } else {
            sm_buf_ch(out, '0');
            sm_buf_ch(out, '.');
            for (unsigned z = 1u; z < places; z++) sm_buf_ch(out, '0');
            sm_buf_ch(out, '1');
          }
          if (paren) sm_buf_ch(out, ')');
          break;
        }
      }
      emit_span(a, idx, out);
      break;
    }
  }
  if (need) {
    sm_buf_ch(out, ')');
  }
}

/* ---- racional solto: decimal de 2 casas (APRESENTAÇÃO) ----------------------
 * Quando o resultado inteiro é UMA fração solta p/q (q > 0, reduzida), ela
 * só vira decimal se a expansão for EXATA em no máximo 6 casas e for
 * ESTRITAMENTE mais curta que "p/q" (empate fica a fração): 123/1000 ->
 * 0.123, mas 1/2 -> 1/2, 1/8 -> 1/8 e 1/3 -> 1/3. Nunca se arredonda:
 * expansao finita somente quando q = 2^a * 5^b com max(a,b) <= 6. O valor
 * interno continua racional exato: isto é só apresentação na borda pretty
 * — o dump canônico e coeficientes dentro de expressões NÃO mudam.
 * Divisão longa sobre strings de dígitos: vale para numeradores de 24+
 * dígitos (ex.: fração do n_sum). Token maior que FRAC_DISP_MAX mantém
 * p/q (seguro). */



static bool frac_digits_only(const char* s, size_t n) {
  if (n == 0u) return false;
  for (size_t i = 0; i < n; i++)
    if (s[i] < '0' || s[i] > '9') return false;
  return true;
}

/* dst = s sem zeros à esquerda (mantém "0"). */
static void frac_norm(const char* s, size_t n, char* dst) {
  size_t i = 0;
  while (i + 1u < n && s[i] == '0') i++;
  size_t j = 0;
  for (; i < n; i++) dst[j++] = s[i];
  dst[j] = '\0';
}

static int frac_cmp(const char* a, const char* b) {
  size_t la = sm_strlen(a), lb = sm_strlen(b);
  if (la != lb) return la < lb ? -1 : 1;
  for (size_t i = 0; i < la; i++)
    if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
  return 0;
}

/* dst = a - b, pré-condição a >= b (ambos normalizados). */
static void frac_sub(const char* a, const char* b, char* dst) {
  size_t la = sm_strlen(a), lb = sm_strlen(b);
  char rev[FRAC_DISP_MAX + 4u];
  int borrow = 0;
  size_t k = 0;
  for (size_t i = 0; i < la; i++) {
    int da = a[la - 1u - i] - '0' - borrow;
    int db = i < lb ? b[lb - 1u - i] - '0' : 0;
    if (da < db) { da += 10; borrow = 1; } else borrow = 0;
    rev[k++] = (char)('0' + (da - db));
  }
  while (k > 1u && rev[k - 1u] == '0') k--;
  size_t j = 0;
  for (size_t i = 0; i < k; i++) dst[j++] = rev[k - 1u - i];
  dst[j] = '\0';
}

/* dst = a*10 + d (d em 0..9), a normalizado. */
static void frac_mul10(const char* a, int d, char* dst) {
  size_t la = sm_strlen(a);
  size_t j = 0;
  for (size_t i = 0; i < la; i++) dst[j++] = a[i];
  dst[j++] = (char)('0' + d);
  while (j > 1u && dst[0] == '0') { /* desloca (a era "0") */
    size_t t = 0;
    for (size_t i = 1; i < j; i++) dst[t++] = dst[i];
    j = t;
  }
  dst[j] = '\0';
}

/* dst = a / d (d pequeno: 2 ou 5), normalizado; retorna o resto (0 ou 1..d-1). */
static int frac_div_small(const char* a, int d, char* dst) {
  size_t la = sm_strlen(a);
  int rem = 0;
  size_t j = 0;
  for (size_t i = 0; i < la; i++) {
    int cur = rem * 10 + (a[i] - '0');
    if (j > 0u || cur / d != 0) dst[j++] = (char)('0' + (cur / d));
    rem = cur % d;
  }
  if (j == 0u) dst[j++] = '0';
  dst[j] = '\0';
  return rem;
}

/* Tenta reescrever src (token unico [-]p/q, racional ja reduzido, q > 0)
 * como decimal EXATO: so quando q = 2^a * 5^b com max(a,b) <= 6 casas e o
 * decimal for ESTRITAMENTE mais curto que "p/q" (empate fica a fracao).
 * Nos demais casos (inteiro, nao-terminante, >6 casas, mais longo ou
 * empate, token longo, den=0) retorna false e o chamador segue o caminho
 * normal (mantem p/q). Nunca arredonda: expansao finita via divisao longa
 * sobre strings de digitos, sem ponto flutuante. */
/* Estagios: (1) parse num/den inteiros; (2) normaliza (remove zeros a
 * esquerda); (3) fatora q em 2^a * 5^b com teto de 6; (4) divisao longa
 * exata com exatamente max(a,b) casas; (5) compara comprimentos. */
/* dst = a + 1 (normalizado). */
static void frac_inc(const char* a, char* dst) {
  size_t la = sm_strlen(a);
  char rev[FRAC_DISP_MAX + 4u];
  int carry = 1;
  size_t k = 0;
  for (size_t i = 0; i < la; i++) {
    int v = a[la - 1u - i] - '0' + carry;
    carry = v >= 10 ? 1 : 0;
    rev[k++] = (char)('0' + (v % 10));
  }
  if (carry) rev[k++] = '1';
  size_t j = 0;
  for (size_t i = 0; i < k; i++) dst[j++] = rev[k - 1u - i];
  dst[j] = '\0';
}

static bool try_frac_decimal_2dp(const char* src, char* out, size_t cap) {
  size_t len = sm_strlen(src);
  if (len == 0u || len > FRAC_DISP_MAX || cap < 2u) return false;
  size_t i = 0;
  bool neg = false;
  if (src[i] == '-') { neg = true; i++; }
  size_t n0 = i;
  while (i < len && src[i] >= '0' && src[i] <= '9') i++;
  if (!frac_digits_only(src + n0, i - n0) || i >= len || src[i] != '/') return false;
  size_t d0 = i + 1u, j = d0;
  while (j < len && src[j] >= '0' && src[j] <= '9') j++;
  if (j != len || !frac_digits_only(src + d0, j - d0)) return false;
  char num[FRAC_DISP_MAX + 4u], den[FRAC_DISP_MAX + 4u];
  frac_norm(src + n0, i - n0, num);
  frac_norm(src + d0, j - d0, den);
  if (sm_streq(den, "0") || sm_streq(num, "0")) return false;
  char rem[FRAC_DISP_MAX + 4u], intpart[FRAC_DISP_MAX + 4u], tmp[FRAC_DISP_MAX + 4u];
  rem[0] = '0'; rem[1] = '\0'; /* terminador obrigatório: rem[0] sozinho lia lixo da pilha */
  intpart[0] = '\0';
  for (size_t k = 0; num[k] != '\0'; k++) {
    frac_mul10(rem, num[k] - '0', tmp);
    sm_cpy(rem, sizeof(rem), tmp);
    int qd = 0;
    while (frac_cmp(rem, den) >= 0) {
      frac_sub(rem, den, tmp);
      sm_cpy(rem, sizeof(rem), tmp);
      qd++;
    }
    if (intpart[0] == '\0' && qd == 0) continue; /* zeros à esquerda do inteiro */
    size_t li = sm_strlen(intpart);
    intpart[li] = (char)('0' + qd);
    intpart[li + 1u] = '\0';
  }
  if (intpart[0] == '\0') sm_cpy(intpart, sizeof(intpart), "0");
  int dec[3];
  for (int t = 0; t < 3; t++) {
    frac_mul10(rem, 0, tmp);
    sm_cpy(rem, sizeof(rem), tmp);
    int dv = 0;
    while (frac_cmp(rem, den) >= 0) {
      frac_sub(rem, den, tmp);
      sm_cpy(rem, sizeof(rem), tmp);
      dv++;
    }
    dec[t] = dv;
    if (t == 1 && sm_streq(rem, "0")) return false; /* termina em ≤2 casas */
  }
  if (dec[2] >= 5) { /* half-up */
    int v = dec[0] * 10 + dec[1] + 1;
    if (v >= 100) {
      frac_inc(intpart, tmp);
      sm_cpy(intpart, sizeof(intpart), tmp);
      dec[0] = 0; dec[1] = 0;
    } else {
      dec[0] = v / 10; dec[1] = v % 10;
    }
  }
  char res[FRAC_DISP_MAX + 8u];
  size_t w = 0;
  if (neg) res[w++] = '-';
  for (size_t k = 0; intpart[k] != '\0'; k++) res[w++] = intpart[k];
  res[w++] = '.';
  res[w++] = (char)('0' + dec[0]);
  res[w++] = (char)('0' + dec[1]);
  res[w] = '\0';
  if (w + 1u > cap) return false;
  sm_cpy(out, cap, res);
  return true;
}

static bool try_rational_display(const char* src, char* out, size_t cap, sm_rat_mode mode) {
  size_t len = sm_strlen(src);
  if (len == 0u || len > FRAC_DISP_MAX || cap < 2u) return false;
  size_t i = 0;
  bool neg = false;
  if (src[i] == '-') { neg = true; i++; }
  size_t n0 = i;
  while (i < len && src[i] >= '0' && src[i] <= '9') i++;
  if (!frac_digits_only(src + n0, i - n0) || i >= len || src[i] != '/') return false;
  size_t d0 = i + 1u, j = d0;
  while (j < len && src[j] >= '0' && src[j] <= '9') j++;
  if (j != len || !frac_digits_only(src + d0, j - d0)) return false;
  char num[FRAC_DISP_MAX + 4u], den[FRAC_DISP_MAX + 4u];
  frac_norm(src + n0, i - n0, num);
  frac_norm(src + d0, j - d0, den);
  if (sm_streq(den, "0") || sm_streq(num, "0") || sm_streq(den, "1")) return false;
  /* Fatora den em 2^a * 5^b, com teto por modo (6 em AUTO/DEC; 30 em SCI). */
  const unsigned places_cap = (mode == SM_RAT_SCI) ? 30u : 6u;
  char q[FRAC_DISP_MAX + 4u], tmp[FRAC_DISP_MAX + 4u];
  sm_cpy(q, sizeof(q), den);
  unsigned a = 0, b = 0;
  while (frac_div_small(q, 2, tmp) == 0) {  /* resto 0 <=> q divisivel por 2 */
    sm_cpy(q, sizeof(q), tmp);
    if (++a > places_cap) return false;
  }
  while (frac_div_small(q, 5, tmp) == 0) {  /* resto 0 <=> q divisivel por 5 */
    sm_cpy(q, sizeof(q), tmp);
    if (++b > places_cap) return false;
  }
  if (!sm_streq(q, "1")) return false; /* denominador nao e' 2^a * 5^b */
  const unsigned places = a > b ? a : b;
  /* Divisao longa exata: parte inteira + exatamente `places` casas. */
  char rem[FRAC_DISP_MAX + 4u], intpart[FRAC_DISP_MAX + 4u];
  rem[0] = '0'; rem[1] = '\0';
  intpart[0] = '\0';
  for (size_t k = 0; num[k] != '\0'; k++) {
    frac_mul10(rem, num[k] - '0', tmp);
    sm_cpy(rem, sizeof(rem), tmp);
    int qd = 0;
    while (frac_cmp(rem, den) >= 0) {
      frac_sub(rem, den, tmp);
      sm_cpy(rem, sizeof(rem), tmp);
      qd++;
    }
    if (intpart[0] == '\0' && qd == 0) continue; /* zeros a esquerda do inteiro */
    size_t li = sm_strlen(intpart);
    intpart[li] = (char)('0' + qd);
    intpart[li + 1u] = '\0';
  }
  if (intpart[0] == '\0') sm_cpy(intpart, sizeof(intpart), "0");
  char dec[FRAC_DISP_MAX + 4u];
  for (unsigned t = 0; t < places; t++) {
    frac_mul10(rem, 0, tmp);
    sm_cpy(rem, sizeof(rem), tmp);
    int dv = 0;
    while (frac_cmp(rem, den) >= 0) {
      frac_sub(rem, den, tmp);
      sm_cpy(rem, sizeof(rem), tmp);
      dv++;
    }
    dec[t] = (char)('0' + dv);
  }
  dec[places] = '\0';
  /* Decisao por modo: DEC sempre decimal (<=cap); AUTO exige mais curto
   * estrito; SCI usa notacao cientifica quando o expoente e' <= -3 ou >= 6
   * (e cai para a regra AUTO nos demais). FRAC nunca chega aqui. */
  const size_t dec_len = sm_strlen(intpart) + 1u + (size_t)places;
  const size_t frac_len = sm_strlen(num) + 1u + sm_strlen(den);
  char res[FRAC_DISP_MAX + 16u];
  size_t w = 0;
  if (neg) res[w++] = '-';
  if (mode == SM_RAT_SCI) {
    /* Expoente: posicao do primeiro digito nao nulo em intpart||dec. */
    size_t k = 0;
    while (k < sm_strlen(intpart) && intpart[k] == '0') k++;
    size_t total = sm_strlen(intpart) + (size_t)places;
    while (k < total && (k < sm_strlen(intpart) ? intpart[k] : dec[k - sm_strlen(intpart)]) == '0') k++;
    long expo = (long)sm_strlen(intpart) - 1L - (long)k;
    if (expo <= -3L || expo >= 6L) {
      res[w++] = (k < sm_strlen(intpart) ? intpart[k] : dec[k - sm_strlen(intpart)]);
      size_t mstart = k + 1u; /* mantissa: digitos ate o ultimo nao nulo */
      size_t mend = total;
      while (mend > mstart &&
             (mend - 1u < sm_strlen(intpart) ? intpart[mend - 1u] : dec[mend - 1u - sm_strlen(intpart)]) == '0')
        mend--;
      if (mend > mstart) {
        res[w++] = '.';
        for (size_t m = mstart; m < mend; m++)
          res[w++] = (m < sm_strlen(intpart) ? intpart[m] : dec[m - sm_strlen(intpart)]);
      }
      res[w++] = 'e';
      if (expo < 0) { res[w++] = '-'; expo = -expo; }
      char etmp[16]; size_t ei = 0;
      if (expo == 0) etmp[ei++] = '0';
      while (expo > 0) { etmp[ei++] = (char)('0' + (expo % 10L)); expo /= 10L; }
      while (ei > 0u) res[w++] = etmp[--ei];
      res[w] = '\0';
      if (w + 1u > cap) return false;
      sm_cpy(out, cap, res);
      return true;
    }
    if (dec_len >= frac_len) return false;
  } else if (mode != SM_RAT_DEC) {
    if (dec_len >= frac_len) return false; /* AUTO: mais curto estrito */
  }
  for (size_t k = 0; intpart[k] != '\0'; k++) res[w++] = intpart[k];
  res[w++] = '.';
  for (unsigned t = 0; t < places; t++) res[w++] = dec[t];
  res[w] = '\0';
  if (w + 1u > cap) return false;
  sm_cpy(out, cap, res);
  return true;
}

/* ---- API -------------------------------------------------------------------- */

/* Pipeline: (1) guarda de aliasing buf/src -> verbatim; (2) fração solta
 * -> try_rational_display; (3) parse para arena; (4) rewrite_ops;
 * (5) passe de medida (sm_buf) + passe de escrita; falha -> verbatim. */
static size_t sm_render_pretty_mode(const char* src, char* buf, size_t cap, bool approx, sm_rat_mode rat_mode) {
  pk_arena a;
  sm_buf measure;
  sm_buf writer;
  size_t needed;
  const char* p;
  unsigned root;
  if (src == NULL) {
    return 0;
  }
  /* [BUG-2/ALIAS] Contrato defensivo: buf NÃO pode sobrepor src. Medido na missão: com dst==src
   * (padrão do chamador antigo em session.c) o segundo passe de escrita reescrevia bytes que o
   * emissor ainda leria como spans — separador corrompido e ordem oscilante (UB). Fallback
   * verbatim é a mesma saída honesta do caminho de cap insuficiente: canônica intacta. */
  if (buf != NULL && cap > 0u && buf >= src && buf < src + sm_strlen(src)) {
    size_t needed0 = 0;
    while (src[needed0] != '\0') {
      needed0++;
    }
    if (cap >= needed0 + 1u) {
      unsigned i;
      for (i = 0; i < needed0; i++) {
        buf[i] = src[i];
      }
      buf[needed0] = '\0';
    }
    return needed0;
  }
  /* Fração solta com expansão decimal de mais de 2 casas: decimal de 2
   * casas (apresentação; interno segue racional). Demais casos seguem o
   * caminho normal abaixo. */
  if (buf != NULL && cap > 1u &&
      (approx ? try_frac_decimal_2dp(src, buf, cap)
              : (rat_mode != SM_RAT_FRAC && try_rational_display(src, buf, cap, rat_mode)))) {
    size_t n = 0;
    while (buf[n] != '\0') n++;
    return n;
  }
  /* Prefixo numerado de entrada de lista ('1) x=...'): fora da gramatica de
   * expressao; renderiza-se o prefixo verbatim e o resto como expressao. */
  const char* prefix_end = src;
  while (*prefix_end >= '0' && *prefix_end <= '9') prefix_end++;
  const bool has_num_prefix = prefix_end != src && *prefix_end == ')';
  const char* orig_src = src;
  const char* parse_src = has_num_prefix ? prefix_end + 1 : src;
  while (*parse_src == ' ' || *parse_src == '\t') parse_src++;
  src = parse_src; /* spans da arena sao relativos a parse_src */
  arena_init(&a, src);
  a.rat_mode = rat_mode;
  a.approx = approx;
  p = parse_src;
  root = parse_add(&a, &p);
  if (root != PK_NONE && !a.bad) {
    /* [BUG-2] Estruturas de TOPO que não são aritmética e antes faziam fallback verbatim:
     *   '=' simples  — linhas de solução do solve ('x=expr'; a gramática de ENTRADA só lê '==',
     *                  mas a saída do REPL é para LER: o rotulo de estado vem do motor);
     *   ',' no nível zero — linhas de condicoes ('nonzero(a), nonzero(b)') e soluções de sistema.
     * Ambas são identidades de APRESENTAÇÃO: nenhuma decisão matemática nova, mesma árvore. */
    {
      const char* q = eat_ws(p);
      /* '=' simples e '!=' (format(Assumption) imprime nonzero(símbolo ± constante)
       * como 'símbolo != constante': sem este ramo o bloco de condições caía em
       * verbatim cru — add(...) — em vez do infix legível). */
      if ((*q == '!' && q[1] == '=') || (*q == '=' && q[1] != '=' && q[1] != '\0')) {
        const unsigned short op_off = (unsigned short)(q - src); /* span do separador ANTES de
                                                                  * consumir o lado direito (medido:
                                                                  * reusar q depois de eat_ws(r) gravava
                                                                  * o offset do FIM — o emissor lia NUL). */
        const unsigned short op_len = (*q == '!') ? 2u : 1u;
        const char* r = q + op_len;
        unsigned rhs = parse_add(&a, &r);
        q = eat_ws(r);
        if (rhs == PK_NONE || a.bad || (*q != '\0' && *q != ',')) {
          a.bad = true; /* forma incompleta: verbatim honesto, nunca relação inventada */
        } else {
          unsigned rel = push_node(&a, PK_REL, op_off, op_len);
          add_kid(&a, rel, root);
          add_kid(&a, rel, rhs);
          p = q;
          root = rel;
        }
      }
    }
    if (!a.bad) {
      /* cadeia de vírgulas: coleciona até acabar; um único elemento NÃO vira sequência. */
      unsigned seqKids[64];
      unsigned short n_seq = 0;
      seqKids[n_seq++] = (unsigned short)root;
      for (;;) {
        const char* q = eat_ws(p);
        if (*q != ',') {
          break;
        }
        if (n_seq >= (sizeof(seqKids) / sizeof(seqKids[0]))) {
          a.bad = true;
          break;
        }
        {
          const char* after_comma = q + 1; /* pula a vírgula antes do termo */
          unsigned nxt = parse_add(&a, &after_comma);
          if (nxt == PK_NONE || a.bad) {
            a.bad = true;
            break;
          }
          /* Cada elemento da cadeia pode ser relação ('x=expr, y=expr'): o '=' só era
           * tratado no primeiro elemento, então linhas de sistema caíam em verbatim
           * (medido em solve([x*y==1,x+y==1],[x,y])). */
          q = eat_ws(after_comma);
          if ((*q == '!' && q[1] == '=') || (*q == '=' && q[1] != '=' && q[1] != '\0')) {
            const unsigned short op_off = (unsigned short)(q - src);
            const unsigned short op_len = (*q == '!') ? 2u : 1u;
            const char* r = q + op_len;
            unsigned rhs = parse_add(&a, &r);
            q = eat_ws(r);
            if (rhs == PK_NONE || a.bad || (*q != '\0' && *q != ',')) {
              a.bad = true;
              break;
            }
            unsigned rel = push_node(&a, PK_REL, op_off, op_len);
            add_kid(&a, rel, nxt);
            add_kid(&a, rel, rhs);
            nxt = rel;
          }
          seqKids[n_seq++] = (unsigned short)nxt;
          p = q;
        }
      }
      if (!a.bad && n_seq > 1u) {
        unsigned seq = push_node(&a, PK_SEQ, 0, 0);
        for (unsigned short i = 0; i < n_seq; i++) {
          add_kid(&a, seq, seqKids[i]);
        }
        root = seq;
      }
    }
  }
  if (root != PK_NONE && !a.bad) {
    rewrite_ops(&a, root, 0);
  }
  if (root == PK_NONE || a.bad || *eat_ws(p) != '\0') {
    src = orig_src; /* fallback verbatim sobre o texto original, com prefixo */
    /* Fallback verbatim: a canonica continua valendo, sem reinterpretacao possivel. */
    needed = 0;
    while (src[needed] != '\0') {
      needed++;
    }
    if (buf != NULL && cap >= needed + 1u) {
      unsigned i;
      for (i = 0; i < needed; i++) {
        buf[i] = src[i];
      }
      buf[needed] = '\0';
    }
    return needed;
  }
  sm_buf_init(&measure, NULL, (size_t)-1);
  emit_node(&a, root, PP_REL, &measure, 0);
  needed = measure.len;
  if (buf != NULL && cap >= needed + 1u) {
    sm_buf_init(&writer, buf, cap);
    if (has_num_prefix) {
      size_t pi = 0;
      while (pi < (size_t)(parse_src - orig_src)) sm_buf_ch(&writer, orig_src[pi++]);
    }
    emit_node(&a, root, PP_REL, &writer, 0);
    buf[writer.len] = '\0';
    needed = writer.len;
  }
  return needed;
}
size_t sm_render_pretty(const char* src, char* buf, size_t cap) {
  return sm_render_pretty_mode(src, buf, cap, false, SM_RAT_AUTO);
}

size_t sm_render_pretty_approx(const char* src, char* buf, size_t cap) {
  return sm_render_pretty_mode(src, buf, cap, true, SM_RAT_AUTO);
}

size_t sm_render_pretty_rat(const char* src, char* buf, size_t cap, sm_rat_mode mode) {
  return sm_render_pretty_mode(src, buf, cap, false, mode);
}
