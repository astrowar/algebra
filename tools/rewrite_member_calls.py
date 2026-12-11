#!/usr/bin/env python3
"""rewrite_member_calls.py — converte `recv->metodo(args)` em `fn(recv, args)`.

Ferramenta da campanha "Dados != Função": quando um método vira função livre, os call sites
são reescritos AQUI e não à mão — o receptor é uma expressão qualquer (`simplified`, `eqs[i]`,
`node.lhs`, resultado de chamada…) e errar o corte produz código que compila errado, o pior
tipo de erro.

Regra de corte: volta a partir do separador consumindo um prefixo de expressão VÁLIDA
(identificadores, cadeias `.`/`->`, indexações `[...]`, chamadas `(...)`). Prefixos que não
formam expressão são RECUSADOS (o sítio fica como estava; o compilador mostra). Nunca
adivinha: na dúvida, é trabalho de humano.

Uso:
  py tools/rewrite_member_calls.py --map is_zero:expr_is_zero,is_one:expr_is_one \
       [--apply] <arquivos/dirs...>
Sem --apply é dry-run (só relata).
"""
import argparse
import os
import re
import sys

NEWLINE = chr(10)


def find_call_end(s, open_paren):
    depth = 0
    i = open_paren
    while i < len(s):
        if s[i] == '(':
            depth += 1
        elif s[i] == ')':
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return -1


def receiver_start(s, dot_pos):
    """Índice onde começa o receptor, ou -1 quando o prefixo não é expressão válida."""
    i = dot_pos - 1
    while i >= 0 and s[i] in ' \t':
        i -= 1
    end = i + 1
    closes = []
    while i >= 0:
        c = s[i]
        if c.isalnum() or c == '_':
            i -= 1
            continue
        if c == '>' and i > 0 and s[i - 1] == '-':      # '-' já consumido abaixo
            i -= 2
            continue
        if c in '.-' :
            i -= 1
            continue
        if c in '])':
            closes.append(c)
            i -= 1
            continue
        if c == '[':
            if closes and closes.pop() == ']':
                i -= 1
                continue
            break
        if c == '(':
            if closes and closes.pop() == ')':
                i -= 1
                continue
            break
        break
    recv = s[i + 1:end].strip()
    if not recv or not re.fullmatch(r'[A-Za-z_*&][\w.\->\[\] ]*', recv):
        return -1
    # RECURSA receptor que carrega uma CHAMADA: é onde o corte engole código alheio ( vistas
    # reais: `std::move(deep)` virando parte do receptor). Nesse caso o sítio é trabalho humano.
    if '(' in recv:
        return -1
    return i + 1


def rewrite(src, mapping):
    out = []
    i = 0
    n = 0
    refused = []
    text = src
    while True:
        hit = None
        for meth in mapping:
            for sep in ('->', '.'):
                j = text.find(sep + meth + '(', i)
                if j != -1 and (hit is None or j < hit[1]):
                    hit = (meth, j, sep)
        if hit is None:
            out.append(text[i:])
            break
        meth, j, sep = hit
        # j aponta para o SEPARADOR: separador + nome terminam exatamente no '('
        open_paren = j + len(sep) + len(meth)
        if open_paren >= len(text) or text[open_paren] != '(':
            refused.append((meth, snippet(text, j)))
            out.append(text[i:j + 1])
            i = j + 1
            continue
        close = find_call_end(text, open_paren)
        if close == -1:
            refused.append((meth, snippet(text, j)))
            out.append(text[i:j + 1])
            i = j + 1
            continue
        start = receiver_start(text, j)
        if start == -1:
            refused.append((meth, snippet(text, j)))
            out.append(text[i:j + 1])
            i = j + 1
            continue
        recv = text[start:j]
        args = text[open_paren + 1:close]
        out.append(text[i:start])
        out.append(mapping[meth] + '(' + recv + (', ' + args if args.strip() else '') + ')')
        i = close + 1
        n += 1
    return ''.join(out), n, refused


def snippet(text, pos):
    return text[max(0, pos - 40):pos + 40].replace(chr(10), ' ')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--map', required=True, help='metodo:funcao,metodo:funcao,...')
    ap.add_argument('--apply', action='store_true')
    ap.add_argument('paths', nargs='+')
    args = ap.parse_args()

    mapping = {}
    for pair in args.map.split(','):
        meth, fn = pair.split(':')
        mapping[meth.strip()] = fn.strip()

    files = []
    for p in args.paths:
        if os.path.isdir(p):
            for dp, _d, fs in os.walk(p):
                files += [os.path.join(dp, f) for f in fs if f.endswith(('.cpp', '.hpp'))]
        elif os.path.isfile(p):
            files.append(p)

    total = 0
    for f in sorted(files):
        raw = open(f, 'rb').read()
        try:
            src = raw.decode('utf-8')
        except UnicodeDecodeError:
            print(f'  PULADO (não é UTF-8): {f}')
            continue
        new, n, refused = rewrite(src, mapping)
        for meth, snip in refused:
            print(f'  RECUSADO {f}: .{meth}(...) → receptor não reconhecido: {snip[:70]}')
        if n and new != src:
            total += n
            print(f'  {n:3d} substituições  {f}')
            if args.apply:
                with open(f, 'wb') as fh:
                    fh.write(new.encode('utf-8'))
    print(('APLICADO: ' if args.apply else 'DRY-RUN: ')
          + f'{total} substituições em {len(files)} arquivos')
    return 0


if __name__ == '__main__':
    sys.exit(main())