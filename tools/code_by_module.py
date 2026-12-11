#!/usr/bin/env python3
"""code_by_module.py — quanto codigo cada modulo gera,medido nos OBJETOS.

Duas vistas que se complementam (ninguma e estimativa):

  1. POR OBJETO/MODULO: soma dos sections de texto de cada .obj do build, com a
     divisao DUPLICADO vs UNICO — um simbolo definido em mais de um TU custa o
     dobro no archive mas o linker fica com UM so; por isso as duas colunas
     importam por coisas diferentes (archive = tempo de link; unico = flash real
     quando aquele modulo entra no binario).

  2. FUNCOES QUENTES: as maiores funcoes de todo o build, com o modulo dono.

Uso:
  py tools/code_by_module.py [build-dir] [--top N] [--module NAME]
Ex.:  py tools/code_by_module.py build-gcc --top 20 --module expr
"""
import argparse
import collections
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)


def obj_files(build_dir, libs_only=True):
    """Objetos dos alvos de BIBLIOTECA (o resto — testes, probes, gates — não é o que
    o consumidor linka; incluí-los respondia "onde o build gasta" e não "o que a lib gera")."""
    keep = ('algebra_core.dir', 'algebra_frontend.dir', 'algebra_numeric.dir')
    # `algebra.dir` fica FORA de proposito: é o archive UNIÃO dos alvos acima, então
    # contá-lo duplicaria cada corpo (medido: elementary aparece duas vezes, 65,6 KB
    # em core/elementary e outras 65,6 KB em algebra.dir).
    out = []
    for dp, _d, fs in os.walk(os.path.join(build_dir, 'CMakeFiles')):
        if libs_only and not any(k in dp.replace('\\', '/') for k in keep):
            continue
        for f in fs:
            if f.endswith('.obj'):
                out.append(os.path.join(dp, f))
    return sorted(out)


SEC_LINE = re.compile(r'^\s*\d+\s+(\.text\S*)\s+([0-9a-f]{8,})')


def is_named_section(name):
    """True para seção POR FUNÇÃO (.text$_ZN..., .text.algumacoisa); False para o
    agregado `.text` / `.text.unlikely`, que todo objeto tem."""
    return len(name) > len('.text') and name[len('.text')] not in ' \t'


def defined_text_symbols(obj):
    """(nome da secao, tamanho) das secoes de TEXTO deste objeto.

    COFF/PE (MinGW) nao expoe tamanho por simbolo em `nm --print-size`; o que existe e
    uma SECAO por funcao (--ffunction-sections), com o nome manglado no proprio nome da
    secao. E a unidade certa para esta pergunta: o linker manteve ou descartou a SECAO,
    e o nome permite reconhecer a mesma funcao instanciada em varios objetos.
    `.text` e `.text.unlikely` contam: sao codigo gerado tambem."""
    p = subprocess.run(['objdump', '-h', obj], capture_output=True, text=True)
    syms = []
    for line in p.stdout.splitlines():
        m = SEC_LINE.match(line)
        if m:
            size = int(m.group(2), 16)
            if size:
                syms.append((m.group(1), size))
    return syms


def module_of(obj_path, src_root):
    """Caminho do objeto -> módulo. Dois formatos existem no build:
      .../algebra_core.dir/src/core/<mod>/x.cpp.obj   (camadas)
      .../algebra_numeric.dir/src/<mod>/x.cpp.obj     (sem camada no caminho)
    """
    norm = obj_path.replace('\\', '/')
    m = re.search(r'/(?:core|frontend)/([^/]+)/[^/]+\.cpp\.obj$', norm)
    if m:
        return m.group(1)
    m = re.search(r'/api_gate/[^/]+\.obj$', norm)
    if m:
        return 'gate/api_isolation'
    m = re.search(r'/src/([^/]+)/[^/]+\.cpp\.obj$', norm)
    if m:
        return m.group(1)
    m = re.search(r'/([^/]+)\.cpp\.obj$', norm)
    return f'outro/{m.group(1) if m else "?"}'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('build_dir', nargs='?', default='build-gcc')
    ap.add_argument('--top', type=int, default=20)
    ap.add_argument('--module')
    ap.add_argument('--no-dedup-hint', action='store_true')
    args = ap.parse_args()

    objs = obj_files(args.build_dir)
    if not objs:
        print(f'nenhum .obj em {args.build_dir}/CMakeFiles', file=sys.stderr)
        return 2

    # Simbolo -> objetos que definem a MESMA secao nomeada. So secoes com nome vem de
    # --ffunction-sections (inline/template): são elas que o linker funde por COMDAT.
    # A secao agregada `.text`/`.text.unlikely` existe em TODO objeto e não diz nada
    # sobre duplicação — entra só no total, nunca na analise de duplicatas.
    where = collections.defaultdict(list)
    per_obj = {}
    for o in objs:
        syms = defined_text_symbols(o)
        per_obj[o] = syms
        for name, size in syms:
            if is_named_section(name):
                where[name].append((o, size))

    mod_total = collections.Counter()      # bytes de texto no archive
    mod_unique = collections.Counter()     # bytes de secoes nomeadas sem copia em outro modulo
    mod_dup = collections.Counter()        # bytes repetidos em OUTRO modulo (link cobra uma vez)
    all_funcs = []

    for o, syms in per_obj.items():
        mod = module_of(o, ROOT)
        for name, size in syms:
            mod_total[mod] += size
            if not is_named_section(name):
                continue
            others = [x for x in where[name] if x[0] != o]
            other_mods = {module_of(x[0], ROOT) for x in others}
            if not others:
                mod_unique[mod] += size            # corpo próprio deste módulo
            elif other_mods == {mod}:
                mod_unique[mod] += size            # cópia intra-módulo: COMDAT funde
            else:
                mod_dup[mod] += size               # atravessa módulos
        if args.module and args.module not in mod:
            continue
        for name, size in syms:
            all_funcs.append((size, name, mod))

    print(f'== {len(objs)} objetos em {args.build_dir} ==\n')
    total = sum(mod_total.values())
    print('MÓDULO                 archive   único    duplicado(cross-TU)   % do archive')
    for mod, sz in mod_total.most_common(args.top if not args.module else 5):
        print(f'{mod:<22}{sz/1024:8.1f} KB{mod_unique[mod]/1024:8.1f} KB'
              f'{mod_dup[mod]/1024:10.1f} KB{100.0*sz/total:9.1f}%')
    print(f'{"TOTAL":<22}{total/1024:8.1f} KB'
          f'{sum(mod_unique.values())/1024:8.1f} KB'
          f'{sum(mod_dup.values())/1024:10.1f} KB')

    if not args.no_dedup_hint and mod_dup:
        worst = [(m, s) for m, s in mod_dup.most_common(5) if s]
        print('\nmaiores DUPLICATAS cross-módulo (o linker mantém uma; o archive cobra):')
        for m, s in worst:
            print(f'   {s/1024:7.1f} KB  {m}')

    print(f'\n== TOP {args.top} CORPOS POR FUNÇÃO (seções nomeadas) ==')
    hot = [(s, n, m) for (s, n, m) in all_funcs if is_named_section(n)]
    hot.sort(key=lambda f: -f[0])
    hot = hot[:args.top]
    mangled = [h[1].split('$', 1)[-1] if '$' in h[1] else h[1] for h in hot]
    names = mangled
    try:
        p = subprocess.run(['c++filt'], input='\n'.join(mangled),
                           capture_output=True, text=True)
        names = p.stdout.splitlines()
    except OSError:
        pass
    for (sz, mm, mod), dem in zip(hot, names):
        short = dem if len(dem) <= 84 else dem[:81] + '...'
        print(f'  {sz/1024:7.1f} KB  {mod:<20} {short}')
    print('\n(nota: o agregado `.text` não tem nome por função neste toolchain — para as')
    print(' funções quentes do binário LINKADO use tools/bin_code_hogs.py <exe>.)')
    return 0


if __name__ == '__main__':
    sys.exit(main())