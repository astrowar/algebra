# Evidência textual da auditoria SHC (arquivos de fragmento)

Estas pastas (`lim/`, `int/`, `dif/`, `slv/`, `alg/`) são cópias **inalteradas** dos artefatos
de leitura (`*.md`, `*.jsonl`, `*.py`, `*.cpp`, `*.hpp`, `*.patch`, `*.txt`, `*.log` < 2 MB)
extratdas de `.szwork/shc-*/` dos cinco worktrees descartáveis
`C:/dev/algebra-shc-{lim,int,dif,slv,alg}`, que foram removidos ao fim da missão
(cópia em 2025; builds `.exe`/`.o`/`.obj`/diretórios `build*` deliberadamente NÃO copiados).

**Nota histórica:** quaisquer ocorrências de `C:/dev/algebra-shc-*` ou `.szwork/shc-*` DENTRO
destes arquivos são **menções históricas** ao worktree original da frente correspondente
(origem/cabeçalho de cada card/relatório/probe) e não devem ser "corrigidas" — elas documentam
a procedência da evidência. Os ponteiros operacionais do relatório vivem em
`docs/audit/shortcut_masking_report.md` e já apontam para `docs/audit/fragments/*/`.

Pendentes para o `mantenedor-docs`: `git worktree prune` no repo principal e commit
destas pastas.