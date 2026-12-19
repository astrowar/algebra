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
} pk_arena;

/* ---- arena ------------------------------------------------------------------ */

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
  if (*p == '-') {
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
#define PK_MAX_ARGS 64u

typedef struct {
  unsigned v[PK_MAX_ARGS];
  unsigned short n;
} pk_args;

static void args_push(pk_args* ar, unsigned kid) {
  if (ar->n >= PK_MAX_ARGS) {
    return; /* capacidade estourada: chamador verifica n contra a quantidade esperada */
  }
  ar->v[ar->n++] = kid;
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
static unsigned parse_term(pk_arena* a, const char** pp) {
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
      args_push(&items, (unsigned short)k);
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
      args_push(&args, (unsigned short)k);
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

/* Filhos de um produto escritos como SUBTRACAO quando o primeiro fator e negativo: produz
 * 'x^2 - a^2' em vez de 'x^2 + -1*a^2', e '... - 20*sin(x)*x^3' em vez de '+ -20*sin(x)*x^3'.
 *
 * [BUGFIX-COEFF] A primeira versao desta regra assumia fator EXATAMENTE '-1' e imprimia apenas a
 * cauda — o que descartava o modulo do coeficiente. Medido no binario apos a troca por padrao:
 * canonical mul(-20,sin(x),pow(x,3)) saía como '- sin(x) * x^3' (e idem para -60), publicando uma
 * primitiva ERRADA com rotulo [exato]. Regra agora: o sinal vira '-', e o VALOR ABSOLUTO do fator
 * entra como termo quando nao é 1. Retorna a posicao do proximo fator ou 0 quando nao é o caso.
 * Rotulo de estado continua sendo do motor; aqui apenas se IMPRIME, nunca se recalcula. */
static unsigned neg_product_tail(const pk_arena* a, unsigned idx) {
  const pk_node* nd = &a->nodes[idx];
  unsigned first;
  if (nd->kind != PK_MUL || nd->nkids < 2u) {
    return 0;
  }
  first = kid_at(a, idx, 0);
  if (a->nodes[first].kind != PK_NUM || a->nodes[first].len == 0u) {
    return 0;
  }
  if (a->src[a->nodes[first].off] != '-') {
    return 0;
  }
  return 1u; /* existe cauda a imprimir */
}

/* Imprime o MODULO do fator negativo que abre o produto e devolve true quando escreveu algo.
 *
 * [BUGFIX-FRACTION] A versao anterior copiava apenas DIGITOS apos o sinal e parava no '/': o modulo
 * '1/2' era lido como '1' (unitario) e descartado, e '3/4' virava '3'. Medido na tela do dono com a
 * primitiva de intg(1/(x*x+4),x,1,2): canonical add(mul(1/8,pi),mul(-1/2,arctan(1/2))) saía como
 * '1/8 * pi - arctan(1/2)', ou seja -0.0709 onde o valor correto e 0.1609 — PUBLICACAO ERRADA sob
 * rotulo [exato]. Regra agora: o modulo é o TOKEN NUMERICO inteiro (digitos, ponto e fracao); só o
 * valor exatamente '1' omite-se, porque ai o sinal ja representa a operacao ('x - a^2'). */
static bool emit_negative_factor_magnitude(const pk_arena* a, unsigned idx, sm_buf* out) {
  unsigned first = kid_at(a, idx, 0);
  unsigned short off = a->nodes[first].off;
  unsigned short len = a->nodes[first].len;
  char mag[32];
  unsigned n = 0;
  unsigned i = 1u; /* pula o sinal '-' */
  bool slash_seen = false;
  while (i < len && n + 1u < sizeof(mag)) {
    char c = a->src[(size_t)off + i];
    if (c >= '0' && c <= '9') {
      mag[n++] = c;
      i++;
      continue;
    }
    if (c == '.') {
      mag[n++] = c;
      i++;
      continue;
    }
    if (c == '/' && !slash_seen) { /* fracao simples: uma barra, seguida de digitos */
      slash_seen = true;
      mag[n++] = c;
      i++;
      continue;
    }
    break; /* forma nao reconhecida: para no que foi lido */
  }
  mag[n] = '\0';
  if (n == 0u) {
    return false; /* nada reconhecivel: o sinal sozinho ja foi escrito */
  }
  if (n == 1u && mag[0] == '1') {
    return false; /* modulo unitario: escreve-se 'x - a^2', nunca 'x - 1*a^2' */
  }
  sm_buf_puts(out, mag);
  return true;
}

static bool term_was_negative(const pk_arena* a, unsigned k) {
  return a->nodes[k].kind == PK_NEG || neg_product_tail(a, k) != 0;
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
  if (!term_was_negative(a, k)) {
    return false;
  }
  sm_buf_ch(out, '-');
  if (a->nodes[k].kind == PK_NEG) {
    emit_node(a, kid_at(a, k, 0), PP_POW, out, depth + 1u);
    return true;
  }
  if (neg_product_tail(a, k) != 0) {
    bool between_factors = emit_negative_factor_magnitude(a, k, out);
    unsigned j;
    for (j = neg_product_tail(a, k); j < a->nodes[k].nkids; j++) {
      if (between_factors) {
        sm_buf_puts(out, " * ");
      }
      emit_node(a, kid_at(a, k, j), KID_MUL, out, depth + 1u);
      between_factors = true;
    }
    return true;
  }
  return false;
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
      emit_node(a, kid_at(a, k, 0), PP_POW, out, depth + 1u);
      continue;
    }
    if (neg_product_tail(a, k) != 0) {
      bool between_factors;
      unsigned j;
      sm_buf_puts(out, " - ");
      /* [BUGFIX-SEP] separador tambem entre coeficiente e primeiro fator: '- 20 * sin(x)', nao
       * '- 20sin(x)' (medido no binario apos a correcao do coeficiente). */
      between_factors = emit_negative_factor_magnitude(a, k, out);
      for (j = neg_product_tail(a, k); j < a->nodes[k].nkids; j++) {
        if (between_factors) {
          sm_buf_puts(out, " * ");
        }
        emit_node(a, kid_at(a, k, j), KID_MUL, out, depth + 1u);
        between_factors = true;
      }
      continue;
    }
    sm_buf_puts(out, " + ");
    emit_node(a, k, KID_ADD, out, depth + 1u);
  }
}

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
      /* [BUG-2/MUL-NEG] Produto com primeiro fator negativo dobra o sinal em '-'
       * SOMENTE quando o nó é um SUMANDO COMPLETO (req <= PP_ADD: topo da linha e operandos de
       * relação — medição do dono: roots(x^2+1,x) publicava '2) -1 * i' em vez de '-i').
       * Fatores INTERNOS de produto (req PP_MUL) e expoentes (req PP_POW) seguem verbatim:
       * lá '-1 * sin(x)' no meio de uma cadeia lê melhor que uma dobra fora de contexto
       * (goldens 05/34 preservados byte a byte). A identidade é a mesma de emit_leading_negative;
       * módulo unitário omite-se ('-i'), módulo maior entra ('-2 * x') — round-trip fdf8d19:
       * '-i' reparseia como NEG(i), árvore equivalente. */
      if (req <= PP_ADD && neg_product_tail(a, idx) != 0u) {
        sm_buf_ch(out, '-');
        bool wrote_magnitude = emit_negative_factor_magnitude(a, idx, out);
        unsigned j;
        for (j = neg_product_tail(a, idx); j < nd->nkids; j++) {
          if (wrote_magnitude) {
            sm_buf_puts(out, " * ");
          }
          unsigned kid_req_j = KID_MUL;
          if (a->nodes[kid_at(a, idx, j)].kind == PK_MUL) {
            kid_req_j = PP_MUL;
          }
          emit_node(a, kid_at(a, idx, j), kid_req_j, out, depth + 1u);
          wrote_magnitude = true;
        }
        break;
      }
      for (i = 0; i < nd->nkids; i++) {
        /* [MSVC-C4457] nome distinto do parametro 'req': sombra-las era aviso e o /WX torna erro.
         * Semantica inalterada — esta exigencia vale para cada FILHO do produto. */
        unsigned kid_req = KID_MUL;
        if (i > 0) {
          sm_buf_puts(out, " * ");
        }
        /* [FLAT-MUL] produto dentro de produto: '*' eh associativa, parenteses e ruido. */
        if (a->nodes[kid_at(a, idx, i)].kind == PK_MUL) {
          kid_req = PP_MUL;
        }
        emit_node(a, kid_at(a, idx, i), kid_req, out, depth + 1u);
      }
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
      sm_buf_ch(out, '-');
      emit_node(a, kid_at(a, idx, 0), PP_POW, out, depth + 1u);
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
                              (a->src[(size_t)nd->off] == '>' || a->src[(size_t)nd->off] == '<');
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
      emit_span(a, idx, out);
      break;
    }
  }
  if (need) {
    sm_buf_ch(out, ')');
  }
}

/* ---- API -------------------------------------------------------------------- */

size_t sm_render_pretty(const char* src, char* buf, size_t cap) {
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
  arena_init(&a, src);
  p = src;
  root = parse_add(&a, &p);
  if (root != PK_NONE && !a.bad) {
    /* [BUG-2] Estruturas de TOPO que não são aritmética e antes faziam fallback verbatim:
     *   '=' simples  — linhas de solução do solve ('x=expr'; a gramática de ENTRADA só lê '==',
     *                  mas a saída do REPL é para LER: o rotulo de estado vem do motor);
     *   ',' no nível zero — linhas de condicoes ('nonzero(a), nonzero(b)') e soluções de sistema.
     * Ambas são identidades de APRESENTAÇÃO: nenhuma decisão matemática nova, mesma árvore. */
    {
      const char* q = eat_ws(p);
      if (*q == '=' && q[1] != '=' && q[1] != '\0') {
        const unsigned short op_off = (unsigned short)(q - src); /* span do separador ANTES de
                                                                  * consumir o lado direito (medido:
                                                                  * reusar q depois de eat_ws(r) gravava
                                                                  * o offset do FIM — o emissor lia NUL). */
        const char* r = q + 1;
        unsigned rhs = parse_add(&a, &r);
        q = eat_ws(r);
        if (rhs == PK_NONE || a.bad || *q != '\0') {
          a.bad = true; /* forma incompleta: verbatim honesto, nunca relação inventada */
        } else {
          unsigned rel = push_node(&a, PK_REL, op_off, 1u);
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
          q = eat_ws(after_comma);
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
    emit_node(&a, root, PP_REL, &writer, 0);
    buf[needed] = '\0';
  }
  return needed;
}