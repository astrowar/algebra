# Estado global do adaptador — auditoria e decisão (Fase 5 do refactor)

Data: 19/dez/2026 · Escopo: `ui/adapter/*.cpp` + `adapter_common.h`

## Decisão

**Manter o estado process-global.** Mover para um contexto por-engine
(`sm_engine.user`) exigiria alocar em `symmath_engine_init`, implementar
`destroy` e obrigar todo host a chamá-lo — mas nenhum host chama `destroy`
hoje (nem o REPL, nem os testes) e o contrato documentado do engine é
*stateless: sem heap, sem destroy*. Mudar isso é mudança de design do engine,
fora do escopo do refactor (princípio 4 do plano: layout de `sm_engine`
estável). O modelo vigente é o de **processo único**, já documentado nos
próprios usos ("modelo de processo único" em `g_conv_outcome`,
`g_derivative_computed_mode`, `g_precision_setting_digits`).

## Inventário

| Global | Kind | Escopo real | Disciplina |
|---|---|---|---|
| `g_conv_detail`, `g_conv_detail_ptr`, `g_num_fail`, `g_conv_outcome`, `g_conv_qualifier` | canal transitório de conversão | uma chamada de `convert`/`convert_number` | reescrito na entrada de `text_to_expr`; lido imediatamente pelo chamador (`op_eval`, `deq_*`) |
| `g_derivative_computed_mode` | modo de invocação | uma chamada de `text_to_expr` dentro de `op_eval` | save/set/restore sem retorno prematuro entre set e restore |
| `g_declared_functions`, `g_declared_vars`, `g_n_declared_functions`, `g_declared_storage`, `g_declared_var_storage` | registro persistente de declarações (`SYM_OP_DECLARE_FN`) | processo (espelha o escopo global de `kind 1` em `session.h`) | chave-por-nome; redeclaração atualiza a variável; `!nome` remove (idempotente) |
| `g_precision_setting_digits` | setting de sessão (`precision N`) | processo (mesmo modelo documentado) | 0 = desligado; dígitos explícitos vencem |

## Bug encontrado na auditoria (corrigido)

A remoção (`!nome`) deslocava `g_declared_functions` mas **não**
`g_declared_vars`: a entrada seguinte herdava a variável da removida
(`y=function(x)`, `z=function(t)`, remover `y` ⇒ `D(z,t)` → `0` em vez de
`derivative(z,list(1))`). Corrigido em `adapter_dsolve.cpp` (desloca ambos)
e travado por `pin_declared_registry_interleaved` em `test_universal_expr`.

## Evidência

- `pin_declared_registry_interleaved`: declarar `y`/`z`, usar ambos, remover
  `y` e ver `z` intacto; `D(y,x)` volta a recusar `function_status_undeclared`.
- `pin_deriv_computed_mode_restored`: `D(sin(x),x)` → `cos(x)` (modo calculado)
  seguido de `SYM_OP_DEQ` na forma argc==3 → classe `direct` (rota formal
  intacta).
- `full_check.sh`: lib 30/30, UI 333/333, guard de strings OK.
