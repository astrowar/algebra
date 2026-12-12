#!/usr/bin/awk -f
# tools/api_decls.awk — parser leve de DECLARAÇÕES C++ para os apêndices gerados.
#
# Por que existe (e por que não é um grep): os Apêndices D e E de docs/API.md eram gerados por
# 'grep -E "^[A-Za-z_].*...[;{]"', que assume declaração em UMA linha e na coluna 0. Três efeitos
# reais disso já aconteceram:
#
#   1. assinatura quebrada em várias linhas perdia tudo após a primeira linha
#      (solver/numeric.hpp e core/identifier_generator.hpp ficaram com seção VAZIA no Apêndice E);
#   2. declarações iniciadas por atributo ('[[noreturn]] void reject(...)') não casavam com o
#      ancoragem em letra → trap.hpp sumia por inteiro;
#   3. 'enum class X {' terminava no '{': os ENUMERADORES nunca entraram no documento, então não há
#      como saber só lendo quais valores existem (ex.: o que é ConditionalUnchecked).
#
# A isso soma-se a indentação dos membros dentro dos tipos: try_rational, try_symbol_identity,
# try_fn_kind, is_null etc. não estavam NEM em D nem em E. Símbolo público fora dos dois apêndices
# ao mesmo tempo é exatamente o buraco que a checagem D→E (gen_api_surface.sh --check) passa a cobrir.
#
# O parser lê caractere a caractere, ignora comentários de linha/bloco e strings, e acumula cada
# registro até o ';' ou a chave de fechamento REAIS — independente de quebras de linha, indentação
# ou atributos. Corpos de função inline são preservados apenas como assinatura.
#
# Formatos de saída (uma linha por registro, campos separados por TAB):
#
#   mode=names : "<dono>\t<nome>"       dono = tipo da classe ou "(namespace)"
#                                     tipos aparecem com nome = dono ('Node', 'FnKind')
#   mode=full  : "<TIPO|MEMBRO|LIVRE>\t<dono>\t<registro>"   '\001' marca quebra de linha interna
#
# Consumidores: tools/regen_api_inventory.sh (Apêndice D) e tools/gen_api_surface.sh (Apêndice E).

BEGIN {
  # -v mode=... roda ANTES do BEGIN; sobrescrever aqui silenciosamente devolvia o modo full.
  if (mode == "") mode = "full"   # "names" | "full"
  depth = 0         # chaves abertas
  frames = 0        # quadros na pilha de blocos
  cur = ""          # buffer do registro corrente
  await_semi = 0    # logo depois de um '};' de tipo, o próximo ';' é ruído
  skip_line = 0
}

# ---------------------------------------------------------------- utilidades

function ltrim(s) { gsub(/^[ \t\r\n]+/, "", s); return s }
function rtrim(s) { gsub(/[ \t\r\n]+$/, "", s); return s }
function trim_line(s) { return rtrim(ltrim(s)) }

# Normaliza um registro multilinha: corta linhas vazias e espaços das bordas.
function normalize(text,   out, n, i, line) {
  out = ""
  n = split(text, lines, "\n")
  for (i = 1; i <= n; i++) {
    line = trim_line(lines[i])
    if (line == "") continue
    out = out (out == "" ? "" : "\n") line
  }
  return out
}

# Nome do tipo aberto em 'text' ('class Expression {', 'enum class FnKind {', ...).
function type_name_of(text) {
  if (match(text, /(enum[ \t]+(class|struct)[ \t]+|enum[ \t]+|struct[ \t]+|class[ \t]+|union[ \t]+)[A-Za-z_][A-Za-z0-9_]*/)) {
    m = substr(text, RSTART, RLENGTH)
    sub(/.*[ \t]/, "", m)
    return m
  }
  return "(anônimo)"
}

# Dono do registro corrente: tipo mais próximo da pilha, ou "(namespace)".
function current_owner(   i) {
  for (i = frames; i >= 1; i--) if (kind[i] == "type") return name[i]
  return "(namespace)"
}

# Há alguma struct/class/union aberta? Define se o registro é membro ou função livre.
# (enum também usa kind=="type", mas não tem membros: daí cls[].)
function inside_class(   i) {
  for (i = frames; i >= 1; i--) if (cls[i] == 1) return 1
  return 0
}

function opens_type(text) {
  return text ~ /(^|[^A-Za-z_:])(enum|struct|class|union)([ \t]|$)/ && text !~ /\(/
}

# 'enum class X' também contém a palavra 'class': sem esta guarda um enum inteiro seria tratado
# como classe e seus membros "privados" cairiam fora.
function opens_class(text) {
  if (text ~ /enum/) return 0
  return text ~ /(^|[^A-Za-z_:])(struct|class|union)([ \t]|$)/
}

function is_control(text) {
  return text ~ /^(namespace|extern|if|for|while|switch|do|else|try|catch)[ \t({]/
}

function is_keyword(n) {
  return n == "" || n ~ /^(if|for|while|switch|return|sizeof|catch|throw|new|delete|and|or|not|assert|static_assert|static_cast|dynamic_cast|const_cast|reinterpret_cast|decltype|typeid|noexcept|requires)$/
}

# ---------------------------------------------------------------- coleta de nomes

# No modo 'names', um registro pode conter chamadas aninhadas (membros inline com corpo). Coletamos
# identificadores imediatamente seguidos de '(', que é o que marca uma chamada/declaração.
function collect_names(record, owner,   n, i, c, nm, tail, word) {
  # Lista de inicialização de construtor ('... ) : items_(items)') não é chamada nova: corta.
  if (match(record, /\)[ \t\001]*:/)) record = substr(record, 1, RSTART)
  n = length(record)
  word = ""
  for (i = 1; i <= n; i++) {
    c = substr(record, i, 1)
    if (c == "(") {
      nm = word
      if (nm == "operator") {
        tail = operator_tail(record, i)
        word = ""
        # `operator()` (functor de std::hash etc.) não é identificador nameável: ferramentas por grep
        # nunca o encontram em teste. Continua visível no Apêndice E; fora da contagem de cobertura.
        if (tail == "") continue;
        nm = "operator" tail;
      }
      word = ""
      if (!is_keyword(nm)) printf "%s\t%s\n", owner, nm
      continue
    }
    # Identificador = sequência de [A-Za-z0-9_]; QUALQUER outra coisa separa palavras.
    # Deixar o espaço passar era colar tipo e nome ('std::size_t count_nodes(' virava um só).
    if (c ~ /[A-Za-z0-9_]/) { word = word c } else { word = "" }
  }
}

# 'operator<<(' → nome completo em vez de só 'operator'.
function operator_tail(record, open,   seg, parts, tok) {
  seg = substr(record, open + 1)
  sub(/^[ \t\n]*/, "", seg)
  split(seg, parts, /[ \t]/)
  tok = parts[1]
  sub(/\(.*/, "", tok)
  sub(/[;,)].*/, "", tok)
  return tok
}

# ---------------------------------------------------------------- saída

function emit(record, kind, owner, line) {
  record = normalize(record)
  if (record == "") return
  if (line == "") line = rec_line
  if (mode == "names") {
    # O próprio tipo é um símbolo público (aparece em assinaturas e em D):
    # declarações adiantadas já foram descartadas antes daqui.
    if (kind == "TIPO" && owner != "(namespace)") { printf "%s\t%s\n", owner, owner; return }
    collect_names(pack(record), owner)
    return
  }
  # Colunas: TIPO/MEMBRO/LIVRE, dono, registro, linha inicial, marcação (API|STUB|vazio).
  printf "%s\t%s\t%s\t%d\t%s\n", kind, owner, pack(record), line, marker_of(record)
}

# Regra única de filtragem: nada privado chega aos apêndices. Vale para membros E para tipos aninhados
# declarados após `private:` (RewriteTable::Entry e Integer::compare eram listados como públicos —
# ruído que inflava a contagem de cobertura com símbolos que ninguém de fora pode usar).
function visible(kind) {
  if (!current_access()) return 0
  return 1
}

# Em modo full o registro pode ter várias linhas; um campo TAB-separado não pode conter '\n',
# então as quebras internas viram \001 e o consumidor as reindenta.
function pack(record) {
  gsub(/\n/, "\001", record)
  return record
}

# A marcação de superfície pública vem do CÓDIGO (SYMMATH_API / SYMMATH_STUB), não da prosa: é o
# que permite a ferramenta externa rastrear o que o usuário consome. Quem lê o registro reporta
# qual marcador está presente — vazio quando a declaração ainda não foi marcada.
function marker_of(record,   m) {
  if (record ~ /(^|[^A-Za-z_])SYMMATH_STUB([ 	]|\()/) return "STUB"
  if (record ~ /(^|[^A-Za-z_])SYMMATH_API([ 	]|\()/) return "API"
  return ""
}

# ---------------------------------------------------------------- máquina principal

{
  line = $0
  n = length(line)
  for (i = 1; i <= n; i++) {
    c = substr(line, i, 1)

    if (in_block_comment) {
      if (c == "*" && substr(line, i + 1, 1) == "/") { in_block_comment = 0; i++ }
      continue
    }
    # Comentário de linha: descarta tudo até a quebra (que também encerra o registro).
    if (in_line_comment) { if (c == "\n") { cur = cur "\n"; in_line_comment = 0 }; continue }
    if (in_str || in_chr) {
      cur = cur c
      if (esc) { esc = 0 }
      else if (c == "\\") { esc = 1 }
      else if ((in_str && c == "\"") || (in_chr && c == "'")) { in_str = 0; in_chr = 0 }
      continue
    }

    if (c == "/" && substr(line, i + 1, 1) == "/") { in_line_comment = 1; i++; continue }
    if (c == "/" && substr(line, i + 1, 1) == "*") { in_block_comment = 1; i++; continue }
    if (c == "\"") { in_str = 1; cur = cur c; continue }
    if (c == "'") { in_chr = 1; cur = cur c; continue }

    # Diretivas irrelevantes para a superfície pública.
    if (skip_line) { if (c == "\n") { skip_line = 0; cur = "" }; continue }
    if (depth == 0 && c == "#" && cur ~ /^[ \t\r\n]*$/) { skip_line = 1; continue }

    # Chave só encerra/abre um bloco fora de parênteses: '{' dentro de lista de parâmetros é
    # argumento padrão com inicialização por chaves ('const Options& o = {}') e faz parte da
    # assinatura — perder isso truncaria a declaração no apêndice.
    if (c == "(") pdepth++
    if (c == ")") { if (pdepth > 0) pdepth-- }

    if (c == "{" && pdepth == 0) {
      # Tipo aninhado herda a visibilidade do tipo que o envolve: `struct Entry` dentro de
      # `private:` não é superfície pública, mesmo que C++默认 torne struct público.
      inherited_access = inside_class() ? current_access() : -1
      before = normalize(cur)
      # A linha da assinatura é a do registro ANTES da chave: guarda aqui, porque o corpo zera cur
      # e deixaria rec_line apontando para dentro do corpo (marca na linha errada).
      open_line = rec_line
      cur = ""
      frames++
      depth++
      slines[frames] = open_line
      if (opens_type(before)) {
        kind[frames] = "type"
        name[frames] = type_name_of(before)
        cls[frames] = opens_class(before) ? 1 : 0
        # Em C++ membro privado é o padrão em `class` e público em `struct`; um tipo aninhado herda
        # a visibilidade do que o envolve, senão RewriteTable::Entry voltaria como superfície pública.
        access[frames] = (inherited_access >= 0) ? inherited_access : ((cls[frames] == 1 && before ~ /class/) ? 0 : 1)
        # Enumeradores e campos só existem dentro do corpo: registra a linha de abertura para que
        # o Apêndice E mostre 'enum class NodeType {' junto dos valores.
        # Tipo aninhado após `private:` não é superfície pública (RewriteTable::Entry era ruído).
        if (current_access()) emit(before, "TIPO", name[frames], slines[frames])
      } else if (is_control(before)) {
        kind[frames] = "ctrl"
        name[frames] = ""
      } else if (before !~ /\(/) {
        # Chave sem assinatura antes: inicialização com chaves ('Index{...}', listas, lambdas).
        # Não é declaração: o conteúdo some até a chave de fechamento.
        kind[frames] = "outro"
        name[frames] = ""
      } else {
        kind[frames] = "body"
        saved[frames] = before       # assinatura guardada: fábricas inline continuam sendo API
      }
      continue
    }

    if (c == "}" && pdepth == 0) {
      k = kind[frames]
      rec = cur c
      owner = current_owner()
      was_class = cls[frames]
      frames--
      depth--
      cur = ""
      if (k == "type") {
        # Corpo de enum fecha aqui (os valores ainda estão em cur). Em struct/class os campos já
        # saíram como registros próprios, então o '}' sozinho é ruído — assim como o '};' seguinte.
        body = normalize(rec)
        sub(/\}$/, "", body)
        if (body ~ /[A-Za-z0-9_]/ && !was_class && current_access())
          emit(body, "TIPO", owner, slines[frames + 1])
        await_semi = 1
      } else if (k == "body") {
        # Corpos aninhados (chaves dentro do próprio corpo) não têm assinatura própria.
        sig = inside_body() ? "" : saved[frames + 1]
        owner2 = current_owner()
        if (sig != "" && !is_control(sig)) emit(sig, inside_class() ? "MEMBRO" : "LIVRE", owner2, slines[frames + 1])
      }
      continue
    }

    # Especificador de acesso dentro de um tipo: alterna a visibilidade e não vira registro.
    if (c == ":") {
      head = trim_line(cur)
      sub(/:$/, "", head)
      if (head ~ /^(public|protected|private)$/ && inside_class()) {
        set_access(head == "public" ? 1 : 0)
        cur = ""
        continue
      }
    }

    if (c == ";") {
      if (await_semi) { await_semi = 0; continue }
      # Dentro de um corpo de função nada é API: descartamos até a chave de fechamento.
      if (!inside_body()) {
        rec = cur
        cur = ""
        k2 = classify(rec)
        if (k2 != "DESCARTAR" && visible(k2)) emit(rec, k2, current_owner())
      } else {
        cur = cur c
      }
      continue
    }

    if (await_semi && c ~ /[ \t\r]/) continue
    await_semi = 0
    # Guarda a linha onde o registro começa: é onde tools/mark_api.sh insere a marca.
    if (cur ~ /^[ \t\r\n]*$/) rec_line = FNR   # linha DENTRO do arquivo: NR somaria entre headers
    cur = cur c
  }
}

# Há algum corpo de função aberto? É o estado que faz uma declaração interna serem descendentes
# (namespace/classe) e não conteúdo descartável.
function inside_body(   i) {
  for (i = frames; i >= 1; i--) if (kind[i] == "body") return 1
  return 0
}

# O tipo corrente (se houver) é struct/class/union?
function set_access(flag,   i) {
  for (i = frames; i >= 1; i--) if (kind[i] == "type" && cls[i] == 1) { access[i] = flag; return }
}

# Visibilidade do registro corrente: público fora de qualquer classe.
function current_access(   i) {
  for (i = frames; i >= 1; i--) if (kind[i] == "type" && cls[i] == 1) return access[i]
  return 1
}

# Classifica um registro de nível de declaração: tipo, membro ou função livre.
function classify(text) {
  # Declaração adiantada ('struct Node;'): o corpo vem depois e já é registrado.
  if (normalize(text) ~ /^(enum|struct|class|union)[^;]*;$/ && normalize(text) !~ /\(/) return "DESCARTAR"
  if (normalize(text) ~ /(^|[^A-Za-z_:])(enum|struct|class|union)([ \t]|$)/) return "TIPO"
  return inside_class() ? "MEMBRO" : "LIVRE"
}

# Fim de linha de ARQUIVO: awk entrega $0 sem o '\n', então é aqui que comentário de linha e
# diretiva de preprocessador terminam. Esquecer isto faz in_line_comment/skip_line vazarem para a
# linha seguinte e engolirem o resto do header — foi exatamente o bug desta revisão.
{
  if (in_line_comment) { cur = cur "\n"; in_line_comment = 0 }
  if (skip_line) { skip_line = 0; cur = "" }
  # awk entrega $0 sem o '\n'; reinjetar mantém quebras de linha originais dentro de um registro
  # multilinha (assinatura quebrada vira assinatura legível, não colagem com espaços residuais).
  if (!in_line_comment && !skip_line) cur = cur "\n"
}
