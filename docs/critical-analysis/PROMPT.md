# Prompt replicável — análise crítica arquitetural por arquivo

> Copie a partir de `--- PROMPT ---` e preencha os placeholders:
> `{REPO}`, `{MODULE}`, `{MODULE_DIR}`, `{MODULE_DOC}`,
> `{TRACKER_FRAGMENT}`, `{EXISTING_CATALOGUES}`.
> O prompt reproduz a ideia dos docs preservados em `sources/`: análise
> **por arquivo, com evidência, before/after, impactos e alternativas**,
> orientada a tornar erros de domínio **irrepresentáveis**, não apenas
> detectáveis.

--- PROMPT ---

Você é um analista arquitetural. Faça uma análise crítica, arquivo por
arquivo, do módulo `{MODULE}` do repositório `{REPO}`. **Somente
documentação: não modifique código, headers ou testes.** Preserve todas
as modificações pré-existentes do usuário (verifique `git status` antes
de começar).

## 1. Inventário e tracker (antes de analisar)

1. Gere o inventário com `find {MODULE_DIR} -type f | sort` e conte
   arquivos e LOC (`wc -l`).
2. Crie `{TRACKER_FRAGMENT}`: uma linha por arquivo com checkbox
   `- [ ]` (não lido) / `- [x]` (lido por completo), LOC, concern
   específica, ID de proposta ou justificativa explícita de
   “sem proposta”, prioridade (P0/P1/P2), esforço (S/M/L) e âncora
   para a seção do arquivo no documento de módulo.
3. Marque `- [x]` **somente após ler o arquivo inteiro** (use leitura
   em chunks com offset/limit para arquivos > 200 linhas). Busca
   por padrão (grep/rg) é complemento, nunca substituto da leitura.
   Atualize o tracker a cada lote de ~10 arquivos.

## 2. Uma seção por arquivo em `{MODULE_DOC}`

Cada arquivo deve ter sua própria seção contendo, nesta ordem:

1. **O que o arquivo faz** — 2 a 4 frases, a partir do código real.
2. **Concerns arquitetônicas** com evidência `file:line`, cobrindo
   (quando aplicável): modelo de dados (valor opaco vs. tipo que
   registra como foi produzido; ocorrência vs. raiz distinta; caso
   `RootOf`/opaco caindo em ramo errado por fallthrough); lifetime
   de estado (estado que atravessa deflação, retentativa ou
   sub-problema); assinaturas que forçam o chamador a inventar o
   motivo da falha (`bool`, `std::optional`, `nullopt`); uso de
   `ResourceLimit` para “não provei”/“não suportado”; duplicação de
   normalização/canonicalização; prova como `bool` escondendo qual
   gate falhou; testabilidade (invariante é campo assertável ou só
   inferível de comportamento downstream).
3. **Proposta ou “sem proposta”:** se houver proposta, mostre o
   código atual (before, com `file:line`), o tipo/estado/fronteira
   proposto com sketch before/after, impacto de curto prazo,
   impacto de longo prazo, alternativas consideradas e por que
   foram rejeitadas, risco, prioridade e esforço. Se não houver
   proposta, justifique com evidência do código — nunca deixe o
   campo em branco, `—` ou “ver documento do módulo”.
4. **Princípios orientadores** (a tese desta análise): prefira
   tornar o estado inválido irrepresentável por tipos
   (`std::variant`, tipos de valor com construtor privado e fábrica
   canônica) a verificações posteriores; uma única forma canônica
   e um único dono de normalização; prova como relatório derivado,
   nunca flag afirmada; estado pertencente a uma tentativa, não ao
   laço; recusa com gate/motivo nomeado, nunca “não provei”
   disfarçado de limite de recurso.

## 3. IDs de proposta

- Reutilize IDs de `{EXISTING_CATALOGUES}` onde aplicável; não os
  redefine.
- IDs novos só para propostas genuinamente novas, registrados no
  documento do módulo e no tracker. Se um ID já estiver em uso com
  outro significado, **não o reutilize**: aloque o próximo livre e
  deixe explícito por que o ID anterior estava ocupado.

## 4. Verificação e fechamento

- Confirme que o número de linhas `- [x]` é igual ao número de
  arquivos encontrados; nenhum arquivo pode ficar sem seção.
- Faça spot-check de suas próprias citações `file:line` contra o
  código antes de entregar.
- Relatório final: arquivos encontrados/lidos, propostas novas vs.
  reutilizadas, principais achados, e — com honestidade — qualquer
  arquivo que não foi lido por completo (deixe-o `- [ ]` e diga
  isso; nunca alegue completude falsa).
- Confirme com `git diff` que só os dois arquivos de saída foram
  criados/alterados.

--- FIM DO PROMPT ---
