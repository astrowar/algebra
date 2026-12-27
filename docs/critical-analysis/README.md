# Análise crítica preservada — módulos `core`, `algebra`, `solver`, `calculus`

Esta pasta preserva, como **snapshot**, os 4 documentos de módulo que foram
editados por outra IA após a análise por agentes (mtimes 11:30–11:35,
27 dez 2026), e a análise crítica feita sobre eles. Os originais em
`docs/architecture/modules/` **não foram tocados** por esta preservação.

## Conteúdo

| Pasta/arquivo | O que é |
|---|---|
| `sources/core.md` | Cópia byte-idêntica de `docs/architecture/modules/core.md` |
| `sources/algebra.md` | Cópia byte-idêntica de `docs/architecture/modules/algebra.md` |
| `sources/solver.md` | Cópia byte-idêntica de `docs/architecture/modules/solver.md` |
| `sources/calculus.md` | Cópia byte-idêntica de `docs/architecture/modules/calculus.md` |
| `CRITICAL_ANALYSIS.md` | Análise crítica: ideias transmitidas, acertos, fragilidades e veredito |
| `PROMPT.md` | Prompt reutilizável que replica a ideia de análise crítica destes documentos |
| `SHA256SUMS` | Hashes dos snapshots (verificação de integridade) |

## Proveniência e limite honesto

- Os 4 arquivos são **untracked** (`docs/architecture/*` nunca foi commitado),
  portanto **não existe baseline git**: não é possível atribuir, linha a
  linha, quais partes foram escritas pelos agentes por módulo e quais
  foram alteradas pela outra IA. A análise crítica em `CRITICAL_ANALYSIS.md`
  avalia os documentos **como estão**, com spot-checks contra o código-fonte.
- Hashes registrados em `SHA256SUMS` correspondem aos snapshots em
  `sources/` no momento da preservação. Se os originais mudarem, os
  snapshots permanecem como registro do estado analisado.
- Nenhum código de produção, teste ou header foi alterado por esta
  preservação; apenas documentação nova em `docs/critical-analysis/`.

## Como usar

1. Ler `CRITICAL_ANALYSIS.md` para o veredito (o que é confiável, o que é
   hipótese de desenho, o que precisa de teste falhando antes de implementar).
2. Usar `PROMPT.md` como prompt inicial para replicar a mesma análise
   crítica em outro módulo, repositório ou área — preenchendo os
   placeholders `{REPO}`, `{MODULE}`, `{SCOPE}` etc.
