#!/usr/bin/env python3
"""text_sites.py — varredura COMPLETA de texto no Core, por FORMA DE USO.

 complementa tools/core_text_inventory.py (que conta POR CATEGORIA) quebrando o uso de
texto em FORMAS concretas, para responder "onde mais existe string?" sem depender de
grep manual. Cada linha de codigo conta UMA vez, na forma mais especifica que casa.

Formas:
  container      (map|vector|set|deque|unordered_map)<... std::string ...>
  param          funcao/lambda recebe std::string(_view)? por valor/const&
  return         assinatura devolve std::string(_view)?
  field          membro de struct/classe eh string
  local          variavel local
  concat         construcao de frase/chave: `"..." +` / `+ "..."` / `.append(` / `+= "`
  literal_msg    literal longo (>=6 chars) que nao e chave nem formato  <- mensagem
  key_prefix     literal de chave canonica ("v:", "n:", ":")
  format         snprintf / printf-like / to_string numerico
  buffer         char[], strlen/memcmp/strcpy sobre nome
  identity       name_eq(...) ou comparacao contra literal de nome   [gate: core_identity]
  builder        construtor de no a partir de nome                   [gate: core_text B]

Uso:
  py tools/text_sites.py                 # relatorio por forma + modulos piores
  py tools/text_sites.py --form concat   # so uma forma, com exemplos
  py tools/text_sites.py --json out.json
"""
import argparse
import collections
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)

# Fronteiras por definicao: entrada (parser) e apresentacao (frontend/report). Nao sao
# divida -- Sao DONAS do texto. Marcadas como EXEMPT e reportadas separadas.
EXEMPT = ('include/algebra/parser/', 'src/frontend/')

COMMENT = re.compile(r'//.*$')
BLOCK_START = re.compile(r'/\*|\*/')

FORMS = [
    # (nome, regex) — ordem = especificidade; a primeira que casa vence
    ('builder',      re.compile(r'(Expr|E)::(apply|app1|variable|var)\(')),
    ('identity',     re.compile(r'name_eq\(|(==|!=)\s*"[A-Za-z_][A-Za-z0-9_]*"')),
    ('container',    re.compile(r'(std::)?(map|vector|set|deque|unordered_map)<[^>]*'
                                r'(std::)?string')),
    ('return',       re.compile(r'->\s*(std::)?string(_view)?\b|(std::)?string\s*&?\s*\w+\(\)\s*(const)?\s*;')),
    ('param',        re.compile(r'\b(std::)?string(_view)?\s*&?\s*\w+\s*[,)]')),
    ('field',        re.compile(r'^\s*(std::)?string(_view)?\s+\w+\s*(=|;|\{)')),
    ('local',        re.compile(r'\b(std::)?string(_view)?\s+\w+\s*(=|\{|;)')),
    ('concat',       re.compile(r'"\s*\+|\+\s*"|\.append\(|\+=\s*"|\.back\(\)\s*=')),
    ('key_prefix',   re.compile(r'"[a-z]?:"')),
    ('format',       re.compile(r'snprintf\(|vsnprintf\(|to_string\(|%\d*[-.0-9]*[sdifguxX]')),
    ('buffer',       re.compile(r'\bstrlen\(|\bmemcmp\(|\bmemcpy\(|char\s+\w+\[')),
    ('literal_msg',  re.compile(r'"[^"/]*[A-Za-z][A-Za-z0-9 ,:.\'()_-]{5,}"')),
    # Metodos que SO existem em std::string: prova de texto sendo MANIPULADO (nao apenas
    # transportado). Este e o caso que fere "nenhuma decisao logicao depende de substring".
    ('str_op',       re.compile(r'\.(substr|c_str|compare|rfind)\(|std::getline|\bstd::sto[dif]')),
    # Chiamadas de API de container: NAO sao uso de string por si (podem ser vector/map de
    # qualquer coisa). Contadas separadamente para nao inflar a divida de texto.
    ('container_ops', re.compile(r'\.(push_back|emplace_back|insert|erase|assign|resize|at|find'
                                 r'|count|begin|end|size|empty|clear)\(')),
]


def iter_code_lines(path):
    """Linhas de codigo sem comentarios nem diretivas de preprocessador."""
    in_block = False
    with open(path, 'rb') as fh:
        for i, raw in enumerate(fh.read().decode('utf-8', errors='replace').split('\n'), 1):
            line = raw
            if in_block:
                end = line.find('*/')
                if end == -1:
                    continue
                line = line[end + 2:]
                in_block = False
            if line.lstrip().startswith('#'):      # #include e afins nao sao uso de texto
                continue
            line = COMMENT.sub('', line)
            start = line.find('/*')
            if start != -1 and line.find('*/', start) == -1:
                line, in_block = line[:start], True
            if line.strip():
                yield i, line


def classify(line, all_forms=False):
    """Forma da linha. Com all_forms=True uma linha pode contar em VÁRIAS formas
    (contagem independente) — necessario porque as categorias se sobrepoem: uma frase
    montada com substr() casa em str_op, concat E literal_msg."""
    found = [name for name, pat in FORMS if pat.search(line)]
    if not found:
        return None
    return found if all_forms else found[0]


def scan(paths, all_forms=False):
    per_form = collections.Counter()
    per_mod_form = collections.defaultdict(collections.Counter)
    per_file = collections.Counter()
    samples = collections.defaultdict(list)
    for p in paths:
        rel = p.replace('\\', '/')
        exempt = any(rel.startswith(x) for x in EXEMPT)
        mod = '/'.join(rel.split('/')[2:-1]) if not rel.startswith(('src/core', 'include')) else \
              '/'.join(rel.split('/')[1:-1])
        for lineno, line in iter_code_lines(p):
            form = classify(line, all_forms)
            if not form:
                continue
            forms = form if isinstance(form, list) else [form]
            for f in forms:
                per_form[f] += 1
                per_mod_form[mod][f] += 1
            if not exempt:
                per_file[f'{mod}::{rel.split("/")[-1]}'] += len(forms)
            for f in forms:
                if len(samples[f]) < 8:
                    samples[f].append(f'{rel}:{lineno}  {line.strip()[:96]}')
    return per_form, per_mod_form, per_file, samples, per_file


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--roots', default='src/core,include/algebra')
    ap.add_argument('--form')
    ap.add_argument('--top', type=int, default=18)
    ap.add_argument('--samples', action='store_true')
    ap.add_argument('--count-all', action='store_true',
                    help='contagem INDEPENDENTE: uma linha conta em todas as formas que casa')
    ap.add_argument('--json')
    args = ap.parse_args()

    roots = args.roots.split(',')
    paths = []
    for root in roots:
        for dp, _d, fs in os.walk(root):
            for f in fs:
                if f.endswith(('.cpp', '.hpp')):
                    paths.append(os.path.join(dp, f))

    per_form, per_mod_form, per_file, samples, _ = scan(paths, args.count_all)
    total = sum(per_form.values())
    mode = 'contagem independente (formas se sobrepoem)' if args.count_all else 'primeira forma que casa'
    print(f'linhas de codigo com texto: {total}  ({len(paths)} arquivos varridos; {mode})')
    print()
    print('== por FORMA ==')
    for form, n in per_form.most_common():
        worst = ', '.join(f'{m}({c})' for m, c in
                          sorted(((m, cc[form]) for m, cc in per_mod_form.items()),
                                 key=lambda kv: -kv[1])[:4] if c)
        print(f'  {n:5d}  {form:12s}  piores: {worst}')
    print()
    if args.form:
        print(f'== amostras: {args.form} ==')
        for s in samples[args.form]:
            print('   ', s)
        print()
    if args.samples:
        for form in per_form:
            print(f'== amostras: {form} ==')
            for s in samples[form][:4]:
                print('   ', s)
    print()
    print(f'== {args.top} piores arquivos (fora das fronteiras) ==')
    for name, n in per_file.most_common(args.top):
        print(f'  {n:4d}  {name}')

    if args.json:
        with open(args.json, 'w', encoding='utf-8') as fh:
            json.dump({'per_form': dict(per_form),
                       'per_module': {m: dict(c) for m, c in per_mod_form.items()},
                       'per_file': dict(per_file)}, fh, indent=1)
    return 0


if __name__ == '__main__':
    sys.exit(main())