import io, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)

inc_root = 'include/algebra'
src_root = 'src'

# módulos = subdiretórios de include/algebra (contrato público)
modules = sorted(d for d in os.listdir(inc_root) if os.path.isdir(os.path.join(inc_root, d)))

def read(p):
    return io.open(p, encoding='utf-8', errors='replace').read()

report = []
viol_total = 0
for mod in modules:
    mdir = os.path.join(inc_root, mod)
    pubs, privs, viol = [], [], []
    for dirpath, _d, files in os.walk(mdir):
        for f in sorted(files):
            if not f.endswith('.hpp'):
                continue
            rel = os.path.join(dirpath, f).replace('\\', '/')
            s = read(rel)
            body = '\n'.join(l for l in s.split('\n') if not l.lstrip().startswith('#'))
            if '_detail' in f or '_internal' in f:
                privs.append(rel)
            else:
                pubs.append(rel)
                for m in re.finditer(r'#include <algebra/[^>]*(?:_detail|_internal)[^>]*>', s):
                    viol.append((rel, m.group(0)))
    # quem em src/ inclui o detail deste módulo (esperado: só .cpp)
    detail_includes = {'hpp': 0, 'cpp': 0}
    for root2, _d, files in os.walk(src_root):
        for f in files:
            p = os.path.join(root2, f).replace('\\', '/')
            if f.endswith('.hpp'):
                s = read(p)
                if re.search(r'#include <algebra/%s/.*(_detail|_internal)' % mod, s) or \
                   re.search(r'#include "(integration_engine/)?engine_detail', s) and mod == 'integration_engine':
                    detail_includes['hpp'] += 1
            elif f.endswith('.cpp'):
                s = read(p)
                if re.search(r'#include <algebra/%s/.*(_detail|_internal)' % mod, s) or \
                   (mod == 'integration_engine' and 'engine_detail.hpp' in s):
                    detail_includes['cpp'] += 1
    report.append((mod, len(pubs), len(privs), len(viol), detail_includes))
    viol_total += len(viol)

print(f"{'MÓDULO':22} {'HPP púb':>7} {'HPP priv':>8} {'VIOLAÇÕES':>9} {'detail em .hpp/.cpp':>20}")
print('-' * 72)
for mod, np_, nd, nv, di in report:
    flag = '  <-- VIOLACÃO' if nv else ''
    print(f'{mod:22} {np_:>7} {nd:>8} {nv:>9} {str(di["hpp"]) + "/" + str(di["cpp"]):>20}{flag}')
print('-' * 72)
print('TOTAL violações hpp->privado:', viol_total)

# bônus: módulos sem diretório em src/ (só header?) e detail ainda em include/
# A arvore se divide em camadas desde 2026-12-11: src/core/<modulo>/ e
# src/frontend/<modulo>/ (parser + report). Um modulo pode morar em qualquer camada.
def _has_src(m):
    return any(os.path.isdir(os.path.join(src_root, layer, m))
               for layer in ('core', 'frontend'))

# Excecao explicita: o modulo `core` mora NA raiz da camada (src/core/key_list.cpp e o
# TU que detem KeyList); aqui o nome de camada e de modulo coincide por construcao.
orphan_src = [m for m in modules if m != 'core' and not _has_src(m)]
if orphan_src:
    print('módulos sem src/:', orphan_src)
src_mods = set(d for layer in ('core', 'frontend')
               for d in os.listdir(os.path.join(src_root, layer)))
extra_src = sorted(m for m in src_mods if os.path.isdir(os.path.join(src_root, m))
                   and m not in modules and m not in ('expr', 'frontend'))
if extra_src:
    print('src/ sem contrato público equivalente:', extra_src)