#!/usr/bin/env python3
"""Censo de funcoes C++ do SymMath (stdlib only).

Varre `src/` + `include/` (biblioteca canonica), extrai declaracoes e
definicoes de funcoes (livres, metodos, templates, operadores, construtores),
o comentario que as antecede, tamanho/ciclomatico aproximado e hashes do
corpo, e gera:

  docs/function_census/FUNCTION_CENSUS.md  - indice + estatisticas
  docs/function_census/modules/*.md        - documentacao automatica por modulo
  docs/function_census/undocumented.md     - funcoes sem `///`
  docs/function_census/duplicates.md       - candidatos a duplicacao (revisar)
  docs/function_census/functions.json      - censo machine-readable
  docs/function_census/functions.csv       - censo plano

Excluidos por padrao (passar --roots para incluir): build*/, esp32/ (copia
vendorizada da lib), ui/, tests/, tools/.

Uso:
  python3 tools/function_census.py [--roots src include] [--out docs/function_census]
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

EXTENSIONS = {".cpp", ".hpp", ".h", ".cc", ".cxx", ".c++"}
KEYWORDS = {
    "if", "for", "while", "do", "return", "switch", "case", "break", "continue",
    "else", "goto", "throw", "try", "catch", "new", "delete", "sizeof", "static_assert",
    "const", "static", "inline", "virtual", "explicit", "constexpr", "friend",
    "extern", "mutable", "noexcept", "override", "final", "template", "typename",
    "class", "struct", "namespace", "using", "typedef", "auto", "void", "int",
    "long", "short", "char", "bool", "float", "double", "unsigned", "signed",
    "this", "nullptr", "true", "false", "operator", "in", "out", "public",
    "private", "protected", "enum", "union", "this", "requires", "concept",
}
SPECIFIERS = {
    "SYMMATH_API", "static", "inline", "virtual", "explicit", "constexpr",
    "friend", "extern", "thread_local", "mutable", "SYMMATH_EXPORT",
}
TERMINATORS = ("{", ";", "=", "->", "noexcept", "const", "override", "final",
               "requires", "throw")
IDENT = re.compile(r"[A-Za-z_]\w*")
QUAL_NAME_RE = re.compile(r"((?:operator\s*[^\s(]+)|(?:~?[A-Za-z_]\w*(?:::[A-Za-z_~]\w*)*))\s*\(")


# ---------------------------------------------------------------------------
# Sanitizacao de comentarios/strings (para contagem de chaves/parenteses)
# ---------------------------------------------------------------------------

def _strip_for_code(text: str, keep_strings: bool = False) -> str:
    """Remove comentarios; com keep_strings=False tambem esvazia literais."""
    out = []
    i, n = 0, len(text)
    state = "code"  # code | line_comment | block_comment | string | char | raw
    raw_delim = ""
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if state == "code":
            if c == "/" and nxt == "/":
                state = "line_comment"; i += 2; continue
            if c == "/" and nxt == "*":
                state = "block_comment"; i += 2; continue
            if c == 'R' and nxt == '"':
                j = i + 2
                while j < n and text[j] not in '("':
                    j += 1
                if j < n and text[j] == "(":
                    state = "raw"; raw_delim = text[i + 2:j]; i = j + 1; continue
            if c == '"':
                state = "string"; out.append('""' if not keep_strings else '"'); i += 1; continue
            if c == "'":
                state = "char"; out.append("''" if not keep_strings else "'"); i += 1; continue
            out.append(c); i += 1
        elif state == "line_comment":
            if c == "\n":
                state = "code"; out.append(c)
            i += 1
        elif state == "block_comment":
            if c == "*" and nxt == "/":
                state = "code"; i += 2; continue
            if c == "\n":
                out.append("\n")
            i += 1
        elif state == "string":
            if c == "\\":
                if keep_strings:
                    out.append(c + nxt)
                i += 2; continue
            if c == '"':
                state = "code"
                if keep_strings:
                    out.append('"')
                i += 1; continue
            if c == "\n":
                state = "code"; out.append(c); i += 1; continue
            if keep_strings:
                out.append(c)
            i += 1
        elif state == "char":
            if c == "\\":
                if keep_strings:
                    out.append(c + nxt)
                i += 2; continue
            if c == "'":
                state = "code"
                if keep_strings:
                    out.append("'")
                i += 1; continue
            if c == "\n":
                state = "code"; out.append(c); i += 1; continue
            if keep_strings:
                out.append(c)
            i += 1
        elif state == "raw":
            if c == ")" and text[i + 1:i + 2 + len(raw_delim)] == raw_delim + '"':
                if keep_strings:
                    out.append(')')
                state = "code"; i += 2 + len(raw_delim); continue
            if c == "\n":
                out.append("\n")
            i += 1
    return "".join(out)


def code_lines_of(raw_lines: list[str]) -> list[str]:
    """Versao sem comentarios e sem conteudo de literais, linha a linha."""
    text = _strip_for_code("".join(raw_lines), keep_strings=False)
    parts = text.split("\n")
    # Preserva o numero de linhas: split gera uma linha a mais se ha \n final.
    if len(parts) < len(raw_lines):
        parts += [""] * (len(raw_lines) - len(parts))
    return parts[:len(raw_lines)]


def strip_comments_keep_strings(lines: list[str]) -> str:
    return _strip_for_code("".join(lines), keep_strings=True)


# ---------------------------------------------------------------------------
# Doc comment imediatamente acima da assinatura
# ---------------------------------------------------------------------------

def extract_doc(raw_lines: list[str], first_sig_line: int) -> dict:
    """Coleta o bloco de comentario contiguo (ou com 1 linha em branco) acima."""
    collected: list[str] = []
    i = first_sig_line - 1
    blank_seen = False
    while i >= 0:
        s = raw_lines[i].strip()
        if not s:
            if blank_seen or not collected:
                break
            blank_seen = True
            i -= 1
            continue
        if s.startswith(("///", "//!", "//")):
            collected.append(s[3:] if s.startswith(("///", "//!")) else s[2:])
            blank_seen = False
            i -= 1
            continue
        if s.startswith("/*"):
            # Bloco de uma linha: /* ... */ ou abre e fecha aqui.
            inner = s[2:]
            if "*/" in inner:
                collected.append(inner.split("*/")[0])
            else:
                # Abre aqui; o fechamento fica abaixo (nao esperado) -> so linha.
                collected.append(inner)
            break
        if s.endswith("*/") and not s.startswith("/*"):
            # Fechamento de bloco multi-linha: coletar ate o `/*` de abertura.
            collected.append(s[:-2])
            while i >= 0:
                i -= 1
                s2 = raw_lines[i].strip()
                if s2.startswith("/*"):
                    inner = s2[2:].lstrip("* ").rstrip()
                    if inner:
                        collected.append(inner)
                    break
                collected.append(s2.lstrip("*").strip())
            break
        break
    collected.reverse()
    text = "\n".join(c.strip() for c in collected).strip()
    if not collected:
        return {"kind": "none", "text": "", "summary": ""}
    kind = "doxygen" if any(raw_lines[j].strip().startswith(("///", "//!"))
                            for j in range(first_sig_line - 1 - len(collected) - 1,
                                           first_sig_line)) else \
        ("block" if any(c.strip().startswith("/*") for c in collected) else "prose")
    # Determinacao mais simples e robusta: re-inspeciona a janela acima.
    window = raw_lines[max(0, first_sig_line - 12):first_sig_line]
    if any(l.strip().startswith(("///", "//!", "/**")) for l in window):
        kind = "doxygen"
    elif any(l.strip().startswith("/*") for l in window):
        kind = "block"
    else:
        kind = "prose"
    summary = ""
    for line in text.split("\n"):
        if line.strip() and not re.match(r"^[-=]{3,}", line.strip()):
            summary = re.sub(r"^@(details|brief)\s+", "", line.strip())
            break
    return {"kind": kind, "text": text, "summary": summary[:180]}


# ---------------------------------------------------------------------------
# Assinatura
# ---------------------------------------------------------------------------

def _split_top_level(text: str) -> list[str]:
    parts, depth, cur = [], 0, []
    for ch in text:
        if ch in "<([{":
            depth += 1
        elif ch in ">)]}":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append("".join(cur)); cur = []
        else:
            cur.append(ch)
    if "".join(cur).strip():
        parts.append("".join(cur))
    return parts


def _param_type(param: str) -> str:
    """Tipo aproximado do parametro (remove nome e default)."""
    p = param.strip()
    # Remove default value (top-level `=`).
    depth = 0
    for idx, ch in enumerate(p):
        if ch in "<([{":
            depth += 1
        elif ch in ">)]}":
            depth -= 1
        elif ch == "=" and depth == 0:
            p = p[:idx].strip(); break
    p = p.strip()
    if p in ("void", "...", ""):
        return p
    tokens = p.split()
    if len(tokens) >= 2 and IDENT.fullmatch(tokens[-1]) and tokens[-1] not in KEYWORDS \
            and not tokens[-1].endswith((")", ">")):
        # Ultimo token e nome do parametro (nao tipo): `const Expression& x`.
        tokens = tokens[:-1]
    return " ".join(tokens).strip()


def parse_signature(sig_text: str, template_text: str) -> dict | None:
    m = QUAL_NAME_RE.search(sig_text)
    if not m:
        return None
    qualified_written = m.group(1)
    qualified_written = qualified_written.strip()
    if qualified_written.startswith("~") or "::" in qualified_written:
        pass
    elif qualified_written in KEYWORDS:
        return None
    open_paren = m.end() - 1
    depth, close_paren = 0, None
    for idx in range(open_paren, len(sig_text)):
        if sig_text[idx] == "(":
            depth += 1
        elif sig_text[idx] == ")":
            depth -= 1
            if depth == 0:
                close_paren = idx; break
    if close_paren is None:
        return None
    head = sig_text[:m.start()].strip()
    trailing = sig_text[close_paren + 1:].strip()
    # Remove especificadores do head para isolar o tipo de retorno.
    words = head.split()
    while words and words[0] in SPECIFIERS:
        words.pop(0)
    ret_type = " ".join(words).strip()
    # Head so de especificadores => construtor/destrutor.
    if not words:
        ret_type = ""
    params_raw = sig_text[open_paren + 1:close_paren].strip()
    if params_raw and params_raw != "void":
        param_types = [_param_type(p) for p in _split_top_level(params_raw)]
    else:
        param_types = []
    segments = [s for s in qualified_written.split("::") if s]
    name = segments[-1] if segments else qualified_written
    if name.startswith("operator"):
        name = re.sub(r"\s+", "", name)
    return {
        "name": name,
        "qualified_written": qualified_written.lstrip(":"),
        "return_type": ret_type,
        "params": param_types,
        "param_count": len(param_types),
        "is_operator": "operator" in name,
        "is_destructor": name.startswith("~"),
        "trailing": trailing,
        "is_const": bool(re.search(r"\bconst\b", trailing)),
        "is_noexcept": "noexcept" in trailing,
        "is_override": "override" in trailing,
        "is_final": re.search(r"\bfinal\b", trailing) is not None,
        "trailing_return": trailing.split("->", 1)[1].strip().split("{")[0].strip()
        if "->" in trailing else "",
        "is_static": bool(re.search(r"\bstatic\b", head)),
        "is_constexpr": bool(re.search(r"\bconstexpr\b", head)),
        "is_virtual": bool(re.search(r"\bvirtual\b", head)),
        "is_inline": bool(re.search(r"\binline\b", head)),
        "is_explicit": bool(re.search(r"\bexplicit\b", head)),
        "is_template": bool(template_text),
        "template_params": re.sub(r"\s+", " ", template_text).strip(),
        "is_public_api": "SYMMATH_API" in head,
        "is_friend": bool(re.search(r"\bfriend\b", head)),
    }


def _find_matching_brace(code_lines: list[str], start_idx: int) -> int | None:
    depth = 0
    for i in range(start_idx, len(code_lines)):
        for ch in code_lines[i]:
            if ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return i
    return None


def _try_parse_function(code_lines: list[str], raw_lines: list[str], start: int):
    """Tenta ler uma assinatura a partir de `start`. Retorna (info, end_idx) ou None.

    `end_idx` e a linha do `{` (definicao) ou do `;`/`=` (declaracao).
    """
    i = start
    template_text = ""
    # Linha(s) `template<...>` imediatamente anteriores a assinatura.
    if code_lines[i].strip().startswith("template"):
        t_start = i
        depth = code_lines[i].count("<") - code_lines[i].count(">")
        while depth > 0 and i + 1 < len(code_lines) and i - t_start < 5:
            i += 1
            depth += code_lines[i].count("<") - code_lines[i].count(">")
        template_text = " ".join(l.strip() for l in code_lines[t_start:i + 1])
        i += 1
        if i >= len(code_lines):
            return None
        start = i
    # Tipo de retorno na linha anterior: `std::optional<X>` \n `foo(...)`.
    while start > 0 and "(" in code_lines[start]:
        head = code_lines[start].split("(", 1)[0].strip()
        if len(head.split()) > 1:
            break  # ja tem tipo de retorno na propria linha
        prev = code_lines[start - 1].strip()
        if not re.fullmatch(r"[A-Za-z_][\w:<>*& ]*", prev) or not (
                "::" in prev or "<" in prev or "*" in prev or "&" in prev):
            break
        start -= 1
    first_line = code_lines[start].strip()
    if not first_line or first_line.startswith(("#", "}", "using", "typedef",
                                               "static_assert", "return")):
        return None
    if "(*" in first_line:
        return None  # membro de dados function-pointer, nao funcao
    if first_line.startswith("[") and "](" in first_line:
        return None  # lambda
    # Primeira linha: rejeita inicializacao de variavel / chamada (tem `=` antes de `(`).
    # Excecao: `operator==`, `operator<=` etc. tem `=` no proprio nome.
    if "(" in first_line and "=" in first_line[:first_line.index("(")] \
            and not re.search(r"\boperator\b", first_line):
        return None
    # Palavra-chave de controle como "nome" da funcao.
    m0 = re.search(r"\b(if|for|while|switch|catch|sizeof|alignof|return)\s*\(", first_line)
    if m0:
        return None

    acc_lines = [code_lines[start]]
    paren_depth = 0
    j = start
    while j < len(code_lines) and j - start < 20:
        paren_depth += code_lines[j].count("(") - code_lines[j].count(")")
        if paren_depth < 0:
            return None
        if paren_depth == 0:
            last_close = code_lines[j].rfind(")")
            remainder = code_lines[j][last_close + 1:].strip() if last_close >= 0 else ""
            if remainder:
                if any(remainder.startswith(t) or
                       (t in ("const", "noexcept", "override", "final", "requires", "throw")
                        and remainder.split()[0].rstrip("({") in TERMINATORS)
                       for t in TERMINATORS):
                    return (template_text, acc_lines, j, remainder)
                if remainder.startswith("[["):
                    # Atributo apos os parametros: continuar uma linha.
                    pass
                else:
                    return None
            else:
                # `)` sozinho: proxima linha pode ter `const {` / `{` / `;`.
                if j + 1 < len(code_lines):
                    nxt = code_lines[j + 1].strip()
                    if nxt.startswith(("{", ";", "=", "->", "const", "noexcept",
                                       "override", "final", "requires", "[[", "throw")):
                        acc_lines.append(code_lines[j + 1])
                        j += 1
                        paren_depth += code_lines[j].count("(") - code_lines[j].count(")")
                        if paren_depth <= 0:
                            return (template_text, acc_lines, j, code_lines[j])
                    return None
                return None
        j += 1
        if j < len(code_lines):
            acc_lines.append(code_lines[j])
    return None


# ---------------------------------------------------------------------------
# Parser de arquivo
# ---------------------------------------------------------------------------

def module_of(rel: Path, root: Path) -> tuple[str, str]:
    """(modulo, visibilidade) a partir do caminho relativo ao root."""
    parts = rel.parts
    if parts and parts[0] == "include" and len(parts) >= 3 and parts[1] == "symmath":
        return parts[2], "public"
    if parts and parts[0] == "src" and len(parts) >= 2:
        return parts[1], "internal"
    return parts[0] if parts else "(root)", "other"


def parse_file(path: Path, root: Path) -> tuple[list[dict], dict]:
    path = Path(path).resolve()
    root = Path(root).resolve()
    raw_lines = path.read_text(errors="replace").splitlines(keepends=True)
    code_lines = code_lines_of(raw_lines)
    functions: list[dict] = []
    lambdas = sum(1 for l in code_lines if re.search(r"\[[^\]]*\]\s*\(", l))
    macros = len(re.findall(r"^\s*#\s*define\s+\w+\s*\(", "\n".join(code_lines), flags=re.M))

    scope_stack: list[dict] = []  # {kind, name, depth_after_open}
    pending_scope: dict | None = None
    brace_depth = 0

    def pop_scopes():
        while scope_stack and brace_depth < scope_stack[-1]["depth_after_open"]:
            scope_stack.pop()

    i = 0
    while i < len(code_lines):
        line = code_lines[i]
        stripped = line.strip()
        # Escopo pendente (class/namespace aberto na proxima linha).
        if pending_scope is not None:
            if "{" in line:
                brace_depth += line.count("{") - line.count("}")
                pending_scope["depth_after_open"] = brace_depth
                scope_stack.append(pending_scope)
                pending_scope = None
                pop_scopes()
                i += 1
                continue
            if ";" in line:
                pending_scope = None
            # senao: continua esperando o `{`.
            brace_depth += line.count("{") - line.count("}")
            i += 1
            continue
        # namespace / class / struct abertos nesta linha.
        m_ns = re.match(r"\s*(?:inline\s+)?namespace\s+([A-Za-z_]\w*)?\s*(\{)?", line)
        m_cls = re.match(r"\s*(?:template\s*<[^>]*>\s*)?(?:class|struct)\s+([A-Za-z_]\w*)", line)
        if m_ns and "{" in line:
            brace_depth += line.count("{") - line.count("}")
            scope_stack.append({"kind": "namespace", "name": m_ns.group(1) or "",
                                "depth_after_open": brace_depth})
            i += 1
            continue
        if m_ns and not m_ns.group(2) and ";" not in line:
            pending_scope = {"kind": "namespace", "name": m_ns.group(1) or ""}
            i += 1
            continue
        if m_cls and "{" in line:
            brace_depth += line.count("{") - line.count("}")
            scope_stack.append({"kind": "class", "name": m_cls.group(1),
                                "depth_after_open": brace_depth})
            i += 1
            continue
        if m_cls and ";" not in line:
            pending_scope = {"kind": "class", "name": m_cls.group(1)}
            i += 1
            continue

        parsed = _try_parse_function(code_lines, raw_lines, i)
        if parsed:
            template_text, acc_lines, term_idx, remainder = parsed
            sig_text = re.sub(r"\s+", " ", " ".join(acc_lines)).strip()
            info = parse_signature(sig_text, template_text)
            if info:
                is_def = remainder.startswith("{") or "{" in code_lines[term_idx]
                end_line = term_idx
                body_hash = structural_hash = ""
                cyclomatic = 0
                if is_def:
                    end_line = _find_matching_brace(code_lines, term_idx)
                    if end_line is None:
                        end_line = term_idx
                    body_raw = raw_lines[i:end_line + 1]
                    body_norm = _strip_for_code("".join(body_raw), keep_strings=True)
                    body_norm = "\n".join(
                        re.sub(r"\s+", " ", l).strip()
                        for l in body_norm.split("\n") if l.strip())
                    body_hash = hashlib.sha1(body_norm.encode()).hexdigest()[:16]
                    structural_hash = hashlib.sha1(
                        _structural_normalize(body_norm).encode()).hexdigest()[:16]
                    body_code = code_lines[i:end_line + 1]
                    cyclomatic = 1 + sum(
                        len(re.findall(r"\b(if|for|while|case|catch)\b", l))
                        + l.count("&&") + l.count("||") for l in body_code)
                # Namespace de classe: nome explicito na assinatura tem prioridade.
                ns_parts = []
                class_name = ""
                for s in scope_stack:
                    if s["kind"] == "namespace" and s["name"]:
                        ns_parts.append(s["name"])
                    elif s["kind"] == "class":
                        class_name = s["name"]
                written = info["qualified_written"]
                if "::" in written:
                    qualified = written
                elif class_name:
                    qualified = "::".join(ns_parts + [class_name, info["name"]]) \
                        if ns_parts else f"{class_name}::{info['name']}"
                elif ns_parts:
                    qualified = "::".join(ns_parts + [info["name"]])
                else:
                    qualified = info["name"]
                doc = extract_doc(raw_lines, i)
                rel = path.relative_to(root)
                module, visibility = module_of(rel, root)
                functions.append({
                    "file": str(rel), "module": module, "visibility": visibility,
                    "line": i + 1, "end_line": end_line + 1,
                    "lines": end_line - i + 1,
                    "name": info["name"], "qualified_name": qualified,
                    "return_type": info["return_type"],
                    "params": info["params"], "param_count": info["param_count"],
                    "template_params": info["template_params"],
                    "is_definition": is_def, "is_declaration_only": not is_def,
                    "is_static": info["is_static"], "is_constexpr": info["is_constexpr"],
                    "is_virtual": info["is_virtual"], "is_inline": info["is_inline"],
                    "is_explicit": info["is_explicit"], "is_template": info["is_template"],
                    "is_operator": info["is_operator"],
                    # Construtor: sem tipo de retorno E nome == classe envolvente
                    # (ou segmento anterior a `::` na assinatura).
                    "is_constructor": bool(
                        not info["return_type"] and not info["is_destructor"]
                        and not info["is_operator"]
                        and (info["name"] == class_name
                             or info["qualified_written"].split("::")[:-1]
                             and info["qualified_written"].split("::")[-2] == info["name"])),
                    "is_destructor": info["is_destructor"],
                    "is_const": info["is_const"], "is_noexcept": info["is_noexcept"],
                    "is_override": info["is_override"], "is_final": info["is_final"],
                    "is_public_api": info["is_public_api"] and visibility == "public",
                    "signature": re.sub(r"\s+", " ", sig_text),
                    "cyclomatic_approx": cyclomatic,
                    "doc_kind": doc["kind"], "doc_summary": doc["summary"],
                    "body_hash": body_hash, "structural_hash": structural_hash,
                })
                if is_def:
                    # Pular o corpo: o brace_depth permanece o de antes da funcao.
                    brace_depth += line.count("{") - line.count("}")
                    # Compensa: _try_parse pode ter avancado varias linhas; o
                    # conteudo entre i e end_line e balanceado (funcao fechada).
                    # Recalcula a partir do brace_depth antes de i (ja ajustado
                    # por linhas anteriores) - como o corpo e balanceado, o
                    # saldo liquido e 0, logo resta apenas descontar o `{` da
                    # linha da assinatura ja somado acima... (ver nota abaixo)
                    brace_depth -= line.count("{") - line.count("}")
                    i = end_line + 1
                    pop_scopes()
                    continue
                brace_depth += line.count("{") - line.count("}")
                i = term_idx + 1
                pop_scopes()
                continue
        brace_depth += line.count("{") - line.count("}")
        pop_scopes()
        i += 1

    file_stats = {"file": str(path.relative_to(root)), "lambdas": lambdas,
                  "function_like_macros": macros}
    return functions, file_stats


def _structural_normalize(text: str) -> str:
    text = re.sub(r'"(?:\\.|[^"\\])*"', "STR", text)
    text = re.sub(r"'(?:\\.|[^'\\])'", "CHR", text)
    text = re.sub(r"\b\d+(?:\.\d+)?(?:[eE][+-]?\d+)?\b", "NUM", text)

    def repl(m: re.Match) -> str:
        return m.group(0) if m.group(0) in KEYWORDS else "ID"

    text = IDENT.sub(repl, text)
    return re.sub(r"\s+", " ", text).strip()


# ---------------------------------------------------------------------------
# Duplicatas
# ---------------------------------------------------------------------------

def find_duplicate_candidates(functions: list[dict]) -> dict:
    defs = [f for f in functions if f["is_definition"]]
    exact: list[list[dict]] = []
    by_hash: defaultdict[str, list[dict]] = defaultdict(list)
    for f in defs:
        if f["body_hash"] and f["lines"] >= 5:
            by_hash[f["body_hash"]].append(f)
    exact = [sorted(g, key=lambda f: (f["file"], f["line"]))
             for g in by_hash.values() if len(g) > 1]
    structural: list[list[dict]] = []
    by_struct: defaultdict[str, list[dict]] = defaultdict(list)
    for f in defs:
        if f["structural_hash"] and f["lines"] >= 10:
            by_struct[f["structural_hash"]].append(f)
    structural = [sorted(g, key=lambda f: (f["file"], f["line"]))
                  for g in by_struct.values() if len(g) > 1]
    # Definicoes DISTINTAS (qualified_name diferente) com mesma assinatura
    # (retorno, nome, aridade) em arquivos diferentes. Pares declaracao+
    # definicao da mesma funcao e acessores de 1 linha ficam de fora.
    by_sig: defaultdict[tuple, list[dict]] = defaultdict(list)
    for f in defs:
        if f["lines"] >= 3:
            by_sig[(f["return_type"], f["name"], f["param_count"])].append(f)
    same_sig = []
    for group in by_sig.values():
        if len({f["file"] for f in group}) >= 2 \
                and len({f["qualified_name"] for f in group}) >= 2:
            same_sig.append(sorted(group, key=lambda f: (f["file"], f["line"])))
    return {"exact_body": exact, "structural": structural, "same_signature": same_sig}


# ---------------------------------------------------------------------------
# Relatorios
# ---------------------------------------------------------------------------

def _esc(s: str) -> str:
    return str(s).replace("|", "\\|").replace("\n", " ")


def _doc_cell(f: dict, covered: set | None = None) -> str:
    if f["doc_kind"] == "doxygen":
        return f"`/**` {_esc(f['doc_summary'])}"
    if f["doc_kind"] in ("prose", "block"):
        return f"`//` {_esc(f['doc_summary'])}"
    if covered and (f["qualified_name"], f["param_count"]) in covered:
        return "↪ doc na declaração (header)"
    return "⚠️ **sem doc**"


def generate(out_dir: Path, roots: list[Path], files: list[Path]):
    all_functions: list[dict] = []
    file_stats: list[dict] = []
    for fp in files:
        funcs, stats = parse_file(fp, Path.cwd())
        all_functions.extend(funcs)
        file_stats.append(stats)
    all_functions.sort(key=lambda f: (f["file"], f["line"]))
    dups = find_duplicate_candidates(all_functions)

    by_module: defaultdict[str, list[dict]] = defaultdict(list)
    for f in all_functions:
        by_module[f["module"]].append(f)

    def stats_for(group: list[dict]) -> dict:
        n = len(group)
        return {
            "total": n,
            "definitions": sum(1 for f in group if f["is_definition"]),
            "declarations_only": sum(1 for f in group if f["is_declaration_only"]),
            "public_api": sum(1 for f in group if f["is_public_api"]),
            "doxygen": sum(1 for f in group if f["doc_kind"] == "doxygen"),
            "prose": sum(1 for f in group if f["doc_kind"] in ("prose", "block")),
            "undocumented": sum(1 for f in group if f["doc_kind"] == "none"),
            "median_lines": sorted(f["lines"] for f in group)[n // 2] if n else 0,
            "max_lines": max((f["lines"] for f in group), default=0),
            "total_lines": sum(f["lines"] for f in group),
        }

    # Declarações documentadas cobrem as definições da mesma função em .cpp
    # (documentação única, sem duplicar): não contam como "sem doc".
    covered = {(f["qualified_name"], f["param_count"]) for f in all_functions
               if f["is_declaration_only"] and f["doc_kind"] == "doxygen"}
    covered_count = sum(1 for f in all_functions
                        if f["is_definition"] and f["doc_kind"] == "none"
                        and (f["qualified_name"], f["param_count"]) in covered)
    overall = stats_for(all_functions)
    overall["covered_by_header"] = covered_count
    module_stats = {m: stats_for(g) for m, g in sorted(by_module.items())}
    largest = sorted(all_functions, key=lambda f: (-f["lines"], f["file"], f["line"]))[:25]

    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "modules").mkdir(exist_ok=True)

    # --- por modulo -------------------------------------------------------
    for module, group in sorted(by_module.items()):
        lines = [f"# Modulo: {module} — documentacao automatica (gerada)",
                 "",
                 f"> Gerado por `tools/function_census.py` — **nao editar a mao**.",
                 "> A coluna *Doc* e o comentario (`///` ou `//`) imediatamente acima da "
                 "assinatura no codigo-fonte; `⚠️ sem doc` = nenhum comentario adjacente.",
                 f"> {len(group)} funcoes · {stats_for(group)['definitions']} definicoes · "
                 f"{stats_for(group)['doxygen']} com `///` · {stats_for(group)['undocumented']} sem doc.",
                 ""]
        for visibility in ("public", "internal", "other"):
            sub = [f for f in group if f["visibility"] == visibility]
            if not sub:
                continue
            lines += [f"## {visibility.capitalize()} ({len(sub)})", "",
                      "| Funcao | Local | Linhas | Doc |", "|---|---|---:|---|"]
            for f in sorted(sub, key=lambda x: (x["qualified_name"], x["file"], x["line"])):
                lines.append(f"| `{_esc(f['qualified_name'])}` "
                             f"({f['return_type'] or '—'} · {f['param_count']} param) | "
                             f"`{f['file']}:{f['line']}` | {f['lines']} | {_doc_cell(f, covered)} |")
            lines.append("")
        (out_dir / "modules" / f"{re.sub(r'[^A-Za-z0-9_-]', '_', module)}.md").write_text(
            "\n".join(lines), encoding="utf-8")

    # --- sem doc ----------------------------------------------------------
    lines = ["# Funcoes sem `///` (censo automatico)", "",
             "> Gerado por `tools/function_census.py` — **nao editar a mao**.",
             "> Lista todas as funcoes (declaracoes e definicoes) sem comentario `///`/`//!` "
             "adjacente. `//` em prosa conta como `doc_kind: prose` e aparece marcado.",
             ""]
    for module, group in sorted(by_module.items()):
        missing = [f for f in group if f["doc_kind"] == "none"]
        if not missing:
            continue
        lines += [f"## {module} ({len(missing)})", "",
                  "| Funcao | Local | Linhas | Assinatura |", "|---|---|---:|---|"]
        for f in missing:
            lines.append(f"| `{_esc(f['qualified_name'])}` | `{f['file']}:{f['line']}` | "
                         f"{f['lines']} | `{_esc(f['signature'])}` |")
        lines.append("")
    (out_dir / "undocumented.md").write_text("\n".join(lines), encoding="utf-8")

    # --- duplicatas -------------------------------------------------------
    def group_table(group: list[dict]) -> list[str]:
        return [f"| `{_esc(f['qualified_name'])}` | `{f['file']}:{f['line']}` | "
                f"{f['lines']} | `{_esc(f['signature'])}` |" for f in group]

    lines = ["# Candidatos a duplicacao (revisar — nao e prova)", "",
             "> Gerado por `tools/function_census.py` — **nao editar a mao**.",
             "> O censo e sintatico: hash do corpo normalizado / esqueleto estrutural / "
             "nome / assinatura. Grupos podem ser overloads legitimos, wrappers ou "
             "portabilidade intencional. **Nada aqui foi removido nem unificado.**",
             ""]
    lines += ["## 1. Corpo identico normalizado (alta confianca)", "",
              "Definicoes com >= 5 linhas e mesmo `body_hash` (comentarios e "
              "espacos removidos, literais preservados).", "",
              "| Funcao | Local | Linhas | Assinatura |", "|---|---|---:|---|"]
    for g in dups["exact_body"]:
        lines += group_table(g); lines.append("")
    if not dups["exact_body"]:
        lines.append("Nenhum grupo.")
    lines += ["## 2. Mesmo esqueleto estrutural (media confianca)", "",
              "Definicoes com >= 10 linhas e mesmo `structural_hash` (identificadores "
              "e literais substituidos por placeholders). Podem ser variacoes "
              "legitimas do mesmo padrao.", "",
              "| Funcao | Local | Linhas | Assinatura |", "|---|---|---:|---|"]
    for g in dups["structural"]:
        lines += group_table(g); lines.append("")
    if not dups["structural"]:
        lines.append("Nenhum grupo.")
    lines += ["## 3. Mesma assinatura em arquivos diferentes (baixa confianca)", "",
              "Definicoes distintas (qualified_name diferente, >= 3 linhas) com "
              "mesmo tipo de retorno, nome e aridade em arquivos diferentes. "
              "Revisar se e alias, overload distribuido ou copia.", "",
              "| Funcao | Local | Linhas | Assinatura |", "|---|---|---:|---|"]
    for g in dups["same_signature"]:
        lines += group_table(g); lines.append("")
    if not dups["same_signature"]:
        lines.append("Nenhum grupo.")
    (out_dir / "duplicates.md").write_text("\n".join(lines), encoding="utf-8")

    # --- indice -----------------------------------------------------------
    lines = ["# Censo de funcoes — SymMath", "",
             "> Gerado automaticamente por `tools/function_census.py` (stdlib Python). "
             "**Nao editar a mao** — regenerar com:",
             "",
             "```sh",
             "python3 tools/function_census.py",
             "```",
             "",
             "## Escopo", "",
             f"- Raizes: `{', '.join(str(r) for r in roots)}` · arquivos: **{len(files)}** "
             f"· funcoes: **{overall['total']}** "
             f"({overall['definitions']} definicoes, {overall['declarations_only']} "
             f"declaracoes sem corpo).",
             "- Excluidos: `build*` (artefatos), `esp32/` (copia vendorizada da lib — "
             "duplicacao por copia, nao por logica), `ui/`, `tests/`, `tools/` "
             "(passar `--roots` para inclu-los).",
             "- `public` = `include/symmath/**`; `internal` = `src/**`.",
             "",
             "## Resumo", "",
             "| Metrica | Valor |", "|---|---:|",
             f"| Funcoes (declaracoes + definicoes) | {overall['total']} |",
             f"| Definicoes | {overall['definitions']} |",
             f"| Declaracoes sem corpo | {overall['declarations_only']} |",
             f"| API publica (`SYMMATH_API`) | {overall['public_api']} |",
             f"| Com doc `///`/`//!` ou `/** @details` | {overall['doxygen']} "
             f"({100 * overall['doxygen'] / max(1, overall['total']):.1f}%) |",
             f"| So comentario `//` em prosa | {overall['prose']} |",
             f"| Sem doc adjacente | {overall['undocumented']} "
             f"({100 * overall['undocumented'] / max(1, overall['total']):.1f}%) |",
             f"|  — das quais cobertas pela declaração em header | {overall['covered_by_header']} |",
             f"|  — sem doc de fato (sem declaração documentada) | "
             f"{overall['undocumented'] - overall['covered_by_header']} |",
             f"| Linhas medianas de funcao | {overall['median_lines']} |",
             f"| Maior funcao | {overall['max_lines']} linhas |",
             f"| Lambdas (fora do censo de funcoes nomeadas) | "
             f"{sum(s['lambdas'] for s in file_stats)} |",
             "",
             "## Por modulo", "",
             "| Modulo | Funcoes | Definicoes | `///` | Sem doc | Mediana | Max |",
             "|---|---:|---:|---:|---:|---:|---:|"]
    for module, s in module_stats.items():
        lines.append(f"| `{module}` | {s['total']} | {s['definitions']} | {s['doxygen']} "
                     f"| {s['undocumented']} | {s['median_lines']} | {s['max_lines']} |")
    lines += ["", "Documentacao automatica por modulo: "
              + ", ".join(f"[`{m}`](modules/{re.sub(r'[^A-Za-z0-9_-]', '_', m)}.md)"
                          for m in sorted(by_module)), "",
              "## Maiores funcoes", "",
              "| Funcao | Local | Linhas | Ciclomatico aprox. |",
              "|---|---|---:|---:|"]
    for f in largest:
        lines.append(f"| `{_esc(f['qualified_name'])}` | `{f['file']}:{f['line']}` | "
                     f"{f['lines']} | {f['cyclomatic_approx']} |")
    lines += ["", "## Candidatos a duplicacao", "",
              f"- Corpo identico normalizado: **{len(dups['exact_body'])}** grupos "
              "→ [`duplicates.md`](duplicates.md) §1",
              f"- Mesmo esqueleto estrutural: **{len(dups['structural'])}** grupos "
              "→ [`duplicates.md`](duplicates.md) §2",
              f"- Mesma assinatura em arquivos diferentes: **{len(dups['same_signature'])}** "
              "grupos → [`duplicates.md`](duplicates.md) §3",
              "",
              "## Arquivos gerados", "",
              "- `modules/<modulo>.md` — assinatura, local, tamanho e doc de cada funcao.",
              "- `undocumented.md` — funcoes sem `///` (lista de trabalho de documentacao).",
              "- `duplicates.md` — candidatos a duplicacao, por confianca.",
              "- `functions.json` / `functions.csv` — censo machine-readable "
              "(inclui `body_hash` e `structural_hash`).",
              "",
              "## Metodologia e limitacoes", "",
              "- Parser linha/token heuristico (sem clang AST): cobre funcoes livres, "
              "metodos, templates, operadores, construtores/destrutores e "
              "declaracoes `;`/`= default`/`= delete`/`= 0`. Lambdas sao contados, "
              "nao censados.",
              "- Doc = comentario contiguo (ou com 1 linha em branco) imediatamente "
              "acima da assinatura; `///`/`//!` contam como documentacao formal, "
              "`//` como prosa.",
              "- `cyclomatic_approx` = 1 + ocorrencias de `if/for/while/case/catch` "
              "e `&&`/`||` no corpo. Tipos de parametro sao heuristicos.",
              "- `body_hash` ignora comentarios/espacos; `structural_hash` alem disso "
              "ignora nomes de identificadores e valores de literais. Igualdade de "
              "hash e indicio, nao prova de duplicacao.",
              ""]
    (out_dir / "FUNCTION_CENSUS.md").write_text("\n".join(lines), encoding="utf-8")

    # --- JSON / CSV -------------------------------------------------------
    payload = {
        "generated_by": "tools/function_census.py",
        "roots": [str(r) for r in roots],
        "files_scanned": len(files),
        "file_stats": file_stats,
        "stats": {"overall": overall, "by_module": module_stats},
        "duplicate_candidates": {
            "exact_body": len(dups["exact_body"]),
            "structural": len(dups["structural"]),
            "same_signature": len(dups["same_signature"]),
        },
        "functions": all_functions,
    }
    (out_dir / "functions.json").write_text(
        json.dumps(payload, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    fields = ["file", "module", "visibility", "line", "end_line", "lines", "name",
              "qualified_name", "return_type", "param_count", "template_params",
              "is_definition", "is_declaration_only", "is_static", "is_constexpr",
              "is_virtual", "is_template", "is_operator", "is_constructor",
              "is_destructor", "is_const", "is_noexcept", "is_public_api",
              "signature", "cyclomatic_approx", "doc_kind", "doc_summary",
              "body_hash", "structural_hash"]
    with open(out_dir / "functions.csv", "w", newline="", encoding="utf-8") as fh:
        w = csv.DictWriter(fh, fieldnames=fields)
        w.writeheader()
        for f in all_functions:
            w.writerow({k: f.get(k, "") for k in fields})
    return all_functions, dups


def collect_files(roots: list[Path]) -> list[Path]:
    files: list[Path] = []
    for root in roots:
        if root.is_file():
            files.append(root.resolve())
        else:
            files.extend(sorted(p for p in root.rglob("*")
                                if p.is_file() and p.suffix in EXTENSIONS
                                and not any(part.startswith("build") for part in p.parts)))
    return sorted(set(files))


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="Censo de funcoes C++ (SymMath).")
    ap.add_argument("--roots", nargs="+", default=["src", "include"],
                    help="Raizes a varrer (padrao: src include).")
    ap.add_argument("--out", default="docs/function_census",
                    help="Diretorio de saida (padrao: docs/function_census).")
    args = ap.parse_args(argv)
    roots = [Path(r) for r in args.roots]
    files = collect_files(roots)
    if not files:
        print(f"nenhum arquivo encontrado em {args.roots}", file=sys.stderr)
        return 1
    funcs, dups = generate(Path(args.out), roots, files)
    print(f"{len(files)} arquivos, {len(funcs)} funcoes "
          f"({sum(1 for f in funcs if f['is_definition'])} definicoes, "
          f"{sum(1 for f in funcs if f['doc_kind'] == 'none')} sem doc) -> {args.out}/")
    print(f"duplicatas: {len(dups['exact_body'])} corpos identicos, "
          f"{len(dups['structural'])} esqueletos, "
          f"{len(dups['same_signature'])} assinaturas")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
