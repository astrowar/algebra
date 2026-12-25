# Fila de tarefas — revisão de genericidade da lib

**Status:** enfileirada (não iniciada). Agendada como prompt único na fila
do scheduler (`.pi/scheduler.json`); este arquivo é o registro durável da
tarefa — se a sessão cair, retome a partir daqui.

## Objetivo

Revisar a biblioteca pública (`include/symmath/**` + `src/**`, fora
`ui/adapter`, `ui/src` e testes) procurando por:

1. **Código duplicado** — mesma lógica reimplementada em módulos distintos
   (ex.: varreduras de símbolos, folding de coeficientes, extração de
   numerador/denominador, classificação de nós, helpers de racional).
2. **Funcionalidades fundíveis** — APIs paralelas que fazem a mesma coisa
   com nomes/sinaturas diferentes e deveriam ser uma só função com
   parâmetros (ex.: variantes `*_report` que duplicam corpo em vez de
   delegar; overloads que só diferem por um flag).
3. **Especializações que deveriam viver dentro de versões genéricas** —
   funções escritas como casos especiais quando uma versão genérica as
   cobriria; branches de caso especial fora do caminho genérico.

## Princípio orientador (do dono)

> As funções da lib devem tentar ser o mais genéricas possível,
> especializando-se **somente no último caso** (fallback).

Ou seja: o caminho genérico cobre o domínio; a especialização só aparece
como último recurso quando o genérico não decide — nunca como atalho
paralelo que diverge do genérico. Ao fundir, o comportamento observável
deve ser preservado (goldens/corpus verdes); mudança de comportamento é
outra tarefa, não efeito colateral de refatoração.

## Entregáveis

1. **Relatório de auditoria** (`docs/lib_generic_review.md`): achados com
   `arquivo:função`, o que duplica/funde/generaliza, risco e esforço.
   Classificar: mover/fundir agora / depois / manter (com justificativa).
2. **Implementação dos achados de baixo risco e alta confiança** (um
   commit lógico por achado), com testes verdes nos dois builds
   (`build` e `ui/build-adapter`) e, se tocar em comportamento de borda,
   corpus atualizado deliberadamente (nunca regeneração silenciosa).
3. Ao fechar, registrar no relatório o que ficou para trás e por quê.

## Fora de escopo

- Mudanças de semântica matemática (novas identidades, domínios novos).
- `ui/adapter` (glue de texto/sessão) — exceto quando o achado for
  "isso deveria ser API da lib" (registrar como achado, não migrar aqui).
- Testes de mutação de código novo (campanha própria).
