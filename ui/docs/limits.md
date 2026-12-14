# Limites conhecidos e o que os destrava

Registro honesto (conservador: erro claro vale mais que interpretação esperta).

## Limitações da interface de texto ATUAL

| limitação | motivo | o que destrava |
|---|---|---|
| `a := expr` / funções abstratas não suportadas | a biblioteca possui `lambda/apply_function` e `engine/definitions.hpp`, mas expô-las exige comandos de sessão novos + storage de nome→Expressão no adaptador | definir comandos `f(x):=...` na gramática + tabela de definições no adaptador (mudança só em ui/) |
| `sqrt` como função recusada | NÃO existe FnKind sqrt na biblioteca (representada como pow 1/2 internamente) | nada a fazer aqui: `x^(1/2)` já funciona; se a biblioteca adicionar FnKind::Sqrt, entra no catálogo do parser |
| `<`, `>`, `!=`, `and/or/not` em expressões | nós Ev* existem na biblioteca mas a sessão/solve inicial cobre só `==` | estender grammar.md + parser.c + mapeamento cond_* no adaptador |
| matrices/linalg fora de escopo | requer sintaxe de grade própria | projeto dedicado de sintaxe matricial |
| render 2D não desenha integrais/somatórios com limites | o motor desta interface nunca produz esses nós (não há nó Integral na AST) | quando o adaptador passar a reportar IntegrationResult estruturado (não-Texto), adicionar caixa própria |
| raízes com traço superior ausentes no 2D | sem objeto: catálogo sem sqrt node | vira caixa RAIZ junto de um futuro FnKind::Sqrt |
| numv devolve NOT_SUPPORTED p/ expressões simbólicas (pi etc.) | evaluate_numeric da biblioteca é esqueleto: devolve a entrada | evolução da biblioteca (NAVER mexer); o adaptador já se recusa honestamente |
| pilha ≥16 KB com adaptador ligado | op_solve usa sm_parse_ctx local | mover ctx para storage do handle (heap opcional) se o alvo exigir |
| `intg(f,x)` com constante livre mostra `C` cru no dump | format() da biblioteca imprime `add(log(x),C)` | apresentação poderia rotular C₁ — exige política do mantenedor, não é deste diretório |

## Limitações medidas (host MinGW/x64, ver measurements.md)

- RAM estática por sessão ≈ 13,9 KB (configurável via sym/config.h).
- Pilha pior caso núcleo ≈ 6,4 KB (parser depth 8 default).
- Núcleo compilado -Os + dead-strip: ~18,5 KB de text total dos 7 TUs; demo stripped
  ~30 KB (inclui printf do hospede — não conta para embarcado sem I/O).

## Conflitos com o repositório encontrados durante a missão

1. **Regra de ouro do Git** (`docs/mission_rules.md`: só `mantenedor-docs` escreve em
   git). Resolução aplicada conforme o briefing: atuei como mantenedor APENAS para os
   meus próprios arquivos sob `ui/`, com `git add` explícito caminho-a-caminho, mensagens
   no estilo do histórico (`tipo(escopo): [UI-TXT] ... pt-BR`), nunca `git add -A`,
   sem `--no-verify` nem reescrita de histórico. O repo não tem hooks ativos.
2. **Gate `tools/module_budget.sh --check` já estava VERMELHO antes de eu escrever
   qualquer arquivo**: "manifestacao ambigua: src/linalg/rat_detail.cpp tem 0 donos"
   (trabalho-em-progresso de outro agente: `D src/linalg/rat_detail.cpp` + manifest
   modificado no working tree). Não é causa minha; reportado, não corrigido.
3. **Gate `tools/function_length.py --check` verde** confirmado; meu código `.c/.h`
   está fora do escopo de varredura dele (targets: src include examples tests).