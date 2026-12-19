#!/usr/bin/env python3
# Atribuição de bytes .text do TU integrate.cpp (perfil embed) às funções row_* e helpers.
# Método: nm -S (tamanho por símbolo, já demanglado abaixo via c++filt manual simples),
# mapeando cada row_N ao seu corpo + helpers EXCLUSSIVOS observados na leitura do código.
import subprocess, sys, re

obj = sys.argv[1] if len(sys.argv) > 1 else 'evidence/build-audit-embed/CMakeFiles/symmath.dir/src/calculus/integrate.cpp.obj'
out = subprocess.run(['nm', '-S', '--size-sort', obj], capture_output=True, text=True).stdout

rows = {}
for line in out.strip().splitlines():
    parts = line.split()
    if len(parts) < 4: continue
    addr, size, typ, name = parts[0], int(parts[1], 16), parts[2], parts[3]
    if typ not in 'tTwW': continue
    rows[name] = size

total_text = sum(rows.values())
print(f'TOTAL símbolos de código no TU: {total_text} bytes')

def demangle_simple(m):
    # só o necessário para relatório: symmath::row_* etc.
    mm = re.search(r'ZN?7symmath(\d+)?', m)
    return m

row_syms = {n: s for n, s in rows.items() if 'row_' in n or '_row' in n}
# nomes dos rows demanglados manualmente (mappings conhecidos do源码)
import cffi  # noqa — não; usamos c++filt se disponível
dem = subprocess.run(['bash', '-c', "command -v c++filt >/dev/null && c++filt || cat"],
                     input='\n'.join(sorted(rows)), capture_output=True, text=True).stdout.splitlines()
demmap = dict(zip(sorted(rows), dem))

by_owner = {}
row_names = ['row_exponent_combine','row_affine_power_reduce','row_power_reduction','row_sqrt_quadratic',
 'row_reciprocal_split','row_constant','row_sum','row_scaled','row_power','row_sech_squared',
 'row_log_ratio','row_atan_numeric','row_atan_symbolic','row_atan_radical','row_log_difference',
 'row_atan_general','row_atan_declared_square','row_atan','row_sqrt_circle','row_erf_gauss',
 'row_composite','row_pow_parametric','row_derivative_pair','row_expand_fallback','row_rational',
 'row_parts','row_identity_candidate','row_param_quadratic','row_pow_base_a','row_fn_param_linear',
 'row_pow_param_affine','row_sqrt_reciprocal_linear','ibp_alone_row']
attributed = {}
for raw, size in rows.items():
    dn = demmap.get(raw, raw)
    for rn in row_names:
        # símbolos quecontainment '.row_<name>' ou termina com row_<name>E... heurística: substring exata do nome
        if rn in dn and f'{rn}(' in dn.replace(' ',''):
            attributed.setdefault(rn, [0, []])
            attributed[rn][0] += size
            attributed[rn][1].append((dn.split('(')[0][-60:], size))
            break
print('\n== bytes diretos por row (símbolos contendo o nome da row) ==')
acc = 0
for rn, (sz, syms) in sorted(attributed.items(), key=lambda kv: -kv[1][0]):
    acc += sz
    print(f'{rn:<28} {sz:>6} B   ({len(syms)} símbolo(s))')
print(f'SUBTOTAL rows+alone: {acc} B de {total_text} B ({100*acc/total_text:.1f}%)')
print('\n== maiores símbolos do TU (top 25) ==')
for raw, size in sorted(rows.items(), key=lambda kv: -kv[1])[:25]:
    print(f'{size:>6} B  {demmap.get(raw, raw)[:100]}')