# ── core_text_inventory.py — onde existe TEXTO dentro do core ───────────────────────
# Medida que alimenta CORE_TEXT_INVENTORY.md: conta, por categoria e por módulo, as
# linhas de src/core/** e dos headers públicos (parser fora) que usam texto.
# Comentarios sao ignorados; cada linha conta uma vez na categoria mais especifica.
# Uso: python tools/core_text_inventory.py
import collections
import os
import re
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BS = chr(92)

# Categorias de texto dentro do CORE. Cada linha conta UMA vez na primeira categoria
# que casa (ordem = especificidade).
import re

PATTERNS = [
    ('A_identidade',      re.compile(r'name_eq\(|== *"[^"]+"|"[^"]+" *==')),
    ('B_dono_de_nomes',   re.compile(r'(funclib|MathConst|CoreOp)::?[a-z_]*\(|intern_name\(|"'
                                     r'(pi|e|i|conj|re|im|sin|cos|tan|exp|log|sqrt|abs|fact|sign|floor|ceil)"')),
    ('C_mensagem_diag',    re.compile(r'"[A-Za-z][^"]{4,}" *(<<<|\+)|\+ *"[^"]{3,}"|"[^"]*(error|fail|invalid|cannot|refus|expected|no |unsupported)[^"]*"')),
    ('D_constroi_no',      re.compile(r'(Expr|E)::(apply|app1|variable|var)\(')),
    ('E_chave_canon',      re.compile(r'"[vtnp]:"|":"|key_parts|sort_key|num_key|structural_key')),
    ('F_formato',          re.compile(r'snprintf\(|"[^"]*%[-0-9.]*[sdifguxX]')),
    ('G_std_string',       re.compile(r'std::string')),
    ('H_string_view_lit',  re.compile(r'std::string_view\("')),
]


def scan(paths):
    hits = collections.Counter()
    per_mod = collections.defaultdict(collections.Counter)
    samples = collections.defaultdict(list)
    for p in paths:
        rel = p.replace(BS, '/')
        mod = '/'.join(rel.split('/')[:3]) if rel.startswith('src/core') else rel
        try:
            lines = open(p, 'rb').read().decode('utf-8', errors='replace').split('\n')
        except OSError:
            continue
        for i, raw in enumerate(lines, 1):
            ln = re.sub(r'//.*$', '', raw)          # comentario fora da conta
            if not ln.strip():
                continue
            for name, pat in PATTERNS:
                if pat.search(ln):
                    hits[name] += 1
                    per_mod[name][mod.split('/', 2)[-1] if mod.startswith('src/core') else mod] += 1
                    if len(samples[name]) < 6:
                        samples[name].append(f'{rel}:{i}  {ln.strip()[:88]}')
                    break
    return hits, per_mod, samples


def collect(base):
    out = []
    for dp, _d, fs in os.walk(os.path.join(ROOT, base)):
        for f in fs:
            if f.endswith(('.cpp', '.hpp')):
                out.append(os.path.join(dp, f))
    return out


for label, base in (('src/core/**', 'src/core'), ('include/algebra/** (menos parser)', 'include/algebra')):
    paths = collect(base)
    if base.startswith('include'):
        paths = [p for p in paths if '/parser/' not in p.replace(BS, '/')]
    hits, per_mod, samples = scan(paths)
    total = sum(hits.values())
    print(f'\n===== {label}: {len(paths)} arquivos, {total} linhas com texto =====')
    for name, n in hits.most_common():
        print(f'  {n:5d}  {name}')
        tops = ', '.join(f'{m}({c})' for m, c in per_mod[name].most_common(4))
        print(f'         mods: {tops}')
        for s in samples[name][:3]:
            print(f'         ex: {s}')