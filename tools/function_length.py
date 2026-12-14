#!/usr/bin/env python3
"""Portão de comprimento de função: nenhuma função pode passar de MAX_LINES linhas.

Contrato (decisão registrada em docs): corpo > 30 linhas é ERRO — sinal de que ali dentro existem
dois conceitos empilhados e a correção é extrair redudância, não tolerar; corpo > 15 linhas gera
AVISO para revisão, mas não derruba a suíte. Contamos linhas do CORPO (assinatura não conta).

    python tools/function_length.py             # relatório (sempre passa)
    python tools/function_length.py --check     # falha se houver violação fora da baseline
    python tools/function_length.py --update    # grava as violações atuais como debt conhecido

O baseline é um ratchet descendente: violação NOVA ou PIOR que o registrado falha; violação que
melhorou pede `--update`. Mesma cultura de tools/static_baseline.txt.

Detecção é heurística e suficiente para o estilo deste código (clang-format, chaves alinhadas):
uma "função" é um bloco cuja linha de abertura termina em '{', contém '(' e não começa com palavra-
chave de controle, namespace/tipo ou '[' (lambda). Strings/comentários são neutralizados antes da
contagem, então chaves dentro de texto não contam.
"""

import re
import sys
from pathlib import Path

MAX_LINES = 30        # teto duro: acima disso o teste FALHA no modo --check
PREFER_LINES = 15     # aviso: acima disso merece revisão por redundância
SKIP_PREFIXES = ("if", "for", "while", "switch", "catch", "else", "do", "namespace",
                 "class", "struct", "union", "enum", "extern", "template")

# [HY-06] Palavras que MARCAM LINHA DE CHAMADA/FRASE, não de definição: candidatas assim são
# descartadas na busca da assinatura (uma chamada colada acima do '{' já rotulava a função errada).
CALL_LINE_PREFIXES = ("return", "if", "while", "for", "switch", "catch", "check(", "check_dump(",
                      "EXPECT_", "assert(", "printf(", "fprintf(")


def definition_name(lines, index):
    """[HY-06] Nome da função pela PRÓPRIA assinatura, varrendo a janela de BAIXO-para-CIMA.

    A janela inclui a linha atual (assinaturas com '{' na mesma linha são o caso clang-format do
    repo). Cada candidata é descartada se termina em ';' (frase completa/chamada) ou começa com
    prefixo de chamada/retorno; a primeira candidata plausível mais próxima do '{' vence — a
    DEFINIÇÃO real. Sem candidata plausível mantém-se o fallback <anon>."""
    window = range(index - 1, max(-1, index - 5), -1)      # linhas anteriores + a própria linha
    for j in list(window) + [index]:
        stripped = lines[j].strip()
        if not stripped or stripped.endswith(";"):
            continue
        if any(stripped.startswith(prefix) for prefix in CALL_LINE_PREFIXES):
            continue
        match = re.search(r"([A-Za-z_][A-Za-z0-9_]*)\s*\(", stripped)
        if match:
            return match.group(1)
    return "<anon>"


def neutralize(text):
    """Substitui conteúdo de strings/chars/comentários por espaços, preservando posições."""
    out = []
    i, n = 0, len(text)
    state = None
    while i < n:
        ch = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if state is None:
            if ch == "/" and nxt == "/":
                state = "line"
            elif ch == "/" and nxt == "*":
                state = "block"
            elif ch in "\"'":
                state = ch
                out.append(" ")
            else:
                out.append(ch)
            if state in ("line", "block"):
                pass
            i += 1 if state not in ("line", "block") else 2
        elif state == "line":
            if ch == "\n":
                state = None
                out.append(ch)
            else:
                out.append(" ")
            i += 1
        elif state == "block":
            if ch == "*" and nxt == "/":
                state = None
                out.append("  ")
                i += 2
            else:
                out.append("\n" if ch == "\n" else " ")
                i += 1
        else:  # dentro de string/char
            if ch == "\\":
                out.append("  ")
                i += 2
                continue
            if ch == state:
                state = None
                out.append(" ")
            else:
                out.append("\n" if ch == "\n" else " ")
            i += 1
    return "".join(out)


def find_functions(path, cleaned):
    """Retorna [(nome, linha_abertura, linhas_de_corpo)] usando contagem de chaves.

    Cada função empilha a profundidade que seu corpo alcança; o fechamento só
desempilha entradas cujo limite foi atingido — funções aninhadas (bloco local,
    lambda em col 0) não são confundidas com o dono externo."""
    lines = cleaned.splitlines()
    depth = 0
    results = []
    open_stack = []  # (chave, linha_abertura, profundidade_do_corpo)
    name_counter = {}
    for index, line in enumerate(lines, start=1):
        stripped = line.strip()
        opens = stripped.count("{")
        closes = stripped.count("}")
        # Chave ALLMAN em linha própria: a assinatura é as linhas anteriores (até 2).
        allman = stripped == "{" and index > 1
        if allman:
            previous = " ".join(l.strip() for l in lines[max(0, index - 3):index - 1])
            allman = "(" in previous and not previous.endswith(";")
        starts_here = opens > 0 and closes < opens and (stripped.endswith("{") or allman) \
            and ("(" in stripped or allman) \
            and not stripped.startswith(("#", "[", "}")) \
            and not any(stripped.startswith(prefix + " ") or stripped == prefix
                        for prefix in SKIP_PREFIXES)
        if starts_here:
            name = definition_name(lines, index)
            key = f"{name}#{name_counter.get(name, 0)}"
            name_counter[name] = name_counter.get(name, 0) + 1
            depth += opens - closes
            open_stack.append((key, index, depth))   # corpo vive nesta profundidade
        else:
            depth += opens - closes
            while open_stack and depth < open_stack[-1][2]:
                key, opened, _ = open_stack.pop()
                results.append((key, opened, index - opened - 1))
    return results


def scan(root):
    violations, warnings = [], []
    targets = [root / sub for sub in ("src", "include", "examples", "tests")]
    files = sorted(f for target in targets if target.exists()
                   for f in target.rglob("*")
                   if f.suffix in (".cpp", ".hpp") and "build" not in f.parts)
    for path in files:
        cleaned = neutralize(path.read_text(encoding="utf-8", errors="replace"))
        rel = path.relative_to(root).as_posix()
        for name, opened, body_lines in find_functions(path, cleaned):
            entry = (rel, name, opened, body_lines)
            if body_lines > MAX_LINES:
                violations.append(entry)
            elif body_lines > PREFER_LINES:
                warnings.append(entry)
    return violations, warnings


def check_against_baseline(violations, root):
    baseline_file = root / "tools" / "function_baseline.txt"
    recorded = {}
    if baseline_file.exists():
        for line in baseline_file.read_text().splitlines():
            if line.strip():
                rel, name, count = line.split()
                recorded[(rel, name)] = max(recorded.get((rel, name), 0), int(count))
    seen, failures = {}, []
    for rel, name, opened, body_lines in violations:
        key = (rel, name)
        cap = recorded.get(key)
        if cap is None:
            failures.append(f"{rel}:{opened}: {name} tem {body_lines} linhas (violação nova)")
        elif body_lines > cap:
            failures.append(f"{rel}:{opened}: {name} PIOROU: {body_lines} > baseline {cap}")
        seen[key] = max(seen.get(key, 0), body_lines)
    stale = [k for k in recorded if k not in seen]
    return failures, stale


def write_baseline(violations, root):
    counts = {}
    for rel, name, _, body_lines in violations:
        counts[(rel, name)] = max(counts.get((rel, name), 0), body_lines)
    lines = [f"{rel} {name} {count}" for (rel, name), count in sorted(counts.items())]
    (root / "tools" / "function_baseline.txt").write_text("\n".join(lines) + "\n")


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "report"
    root = Path(__file__).resolve().parent.parent
    violations, warnings = scan(root)

    print(f"funções com corpo > {PREFER_LINES} linhas (aviso de revisão): {len(warnings)}")
    for rel, name, opened, body_lines in sorted(warnings, key=lambda e: -e[3])[:10]:
        print(f"  AVISO {rel}:{opened}: {name} ({body_lines} linhas)")
    print(f"funções com corpo > {MAX_LINES} linhas (violacão): {len(violations)}")
    for rel, name, opened, body_lines in sorted(violations, key=lambda e: -e[3]):
        print(f"  VIOLA {rel}:{opened}: {name} ({body_lines} linhas)")

    if mode == "--update":
        write_baseline(violations, root)
        print("baseline gravada em tools/function_baseline.txt")
        return 0
    if mode != "--check":
        return 0

    failures, stale = check_against_baseline(violations, root)
    if stale:
        print(f"baseline desatualizada para {len(stale)} funções melhoradas — rode --update")
    if failures:
        for message in failures:
            print(message, file=sys.stderr)
        print("extração de REDUNDÂNCIA é a correção esperada (corpo > 15 já merecia revisão)")
        return 1
    print(f"comprimento de funções ok: nenhuma violação fora da baseline ({len(violations)} registradas)")
    return 0


if __name__ == "__main__":
    sys.exit(main())