# Contrato da interface do motor (sym/engine.h)

A camada de texto conversa com QUALQUER motor exclusivamente por texto e handles
opacos — nenhum tipo da biblioteca aparece no núcleo.

## Tabela

```c
struct sm_engine {
  void* user;                       /* handle opaco */
  sm_status (*invoke)(void* user, sm_op op,
                      const char* const* argv, int argc, sm_result* out);
  void (*destroy)(void* user);      /* opcional; NULL = nada a liberar */
};
```

## Operações (`sm_op`) — espelham SOMENTE o catálogo confirmado na descoberta

EVAL, DIFF, INTEGRATE, LIMIT, SERIES, SIMPLIFY, EXPAND, FACTOR, TOGETHER, APART,
CANCEL, EQUIVALENT, NUMERIC, SOLVE, TRIG_EXPAND, TRIG_REDUCE. Operação fora daqui
não existe por contrato.

## Canais de resultado (`sm_status` + `sm_result`)

| status | significado | origem na biblioteca |
|---|---|---|
| SYM_OP_OK | sucesso; `text` tem a forma canônica | Expression não-nulo via format/format_into |
| SYM_OP_ABSENT | ausência matemática nomeada | Expression nulo / LimitResult não resolvido / SolutionSet sem prova de vazio |
| SYM_OP_NOT_SUPPORTED | operação não implementada | FailureKind::NotSupported / função ausente do catálogo |
| SYM_OP_INVALID_ARG | entrada fora do domínio | exceção/trap (domain_error), InvalidArgument |
| SYM_OP_RESOURCE_LIMIT | orçamento cortou; resultado NÃO garantido | ResourceLimit; saída maior que buffer |

Campos de `sm_result`: `text` (linha canônica), `qualifier` (rótulo literal do motor:
status de integração/limite/solve, motivo nomeado do FrontierReport, "decidido"),
`conditions` ('\n'-separadas; NUNCA descartadas pela apresentação), `exact`,
`approximate`, `n_entries` (soluções múltiplas).

## Regras de fidelidade (invioláveis)

1. O adaptador mapeia Falha→status SEM interpretar: sob recusa, `.expression` do
   FrontierReport ecoa a ENTRADA e jamais é apresentado como resultado.
2. Aproximado nunca recebe rótulo `exato`; quando o motor devolve a própria entrada
   em `numv` (não houve avaliação numérica), o canal correto é NOT_SUPPORTED — o
   apresentador não pode afirmar mais do que o motor disse.
3. `solve`: conjunto vazio COM prova (`proven_empty`) é fato declarado ("sem soluções
   (conjunto vazio provado)"); vazio sem prova é ABSENT ("nada encontrado" ≠ "sem solução").
4. Tamannhos: texto maior que `SYM_UI_MAX_TEXT` ⇒ RESOURCE_LIMIT, nunca truncamento.

## Implementações existentes

- `test_engine/` — motor mínimo determinístico (eco + casos pinados de ausência,
  recusa, múltiplas entradas e condições) para testar o núcleo sem a biblioteca.
- `adapter/symmath_adapter.cpp` — adapta a biblioteca real; stateless (user=NULL);
  reanalisa cada argumento com o parser do NÚCLEO (fonte única de gramática) e
  constrói Expressions com os construtores públicos; converte decimais em RACIONAIS
  exatos (sem ponto flutuante no transporte; estouro ⇒ recusa honesta).