"""Custo por categoria de feature no .text do arquivo (secoes .text$)."""
import subprocess, os, re, collections, sys, tempfile

AR = sys.argv[1]
os.environ['PATH'] = r'C:/dev/mingw64/bin;' + os.environ['PATH']
ex = os.path.join(tempfile.gettempdir(), 'arcatz')
os.makedirs(ex, exist_ok=True)
for f in os.listdir(ex):
    os.remove(os.path.join(ex, f))
subprocess.run(['ar', 'x', AR], cwd=ex, check=True)

cats = {
    'std::function (type erasure)': re.compile(r'St8function|__ni_|functional_hash|_M_manager|bad_function_call'),
    'std::map/set (_Rb_tree)':      re.compile(r'_Rb_tree|_Rb_tree_node'),
    'std::string/vector':           re.compile(r'basic_string|vector<|_Alloc_hider|char_traits'),
    'exception helpers':            re.compile(r'__throw_|bad_alloc|stdexcept|logic_error'),
    'optional/variant':             re.compile(r'8optional|7variant'),
}
tot = collections.Counter()
seen_text = 0
for obj in sorted(os.listdir(ex)):
    out = subprocess.run(['objdump', '-h', obj], capture_output=True, text=True, cwd=ex).stdout
    for line in out.splitlines():
        m = re.match(r'\s*\d+\s+(\.text\S+)\s+([0-9a-f]+)\s', line)
        if not m:
            continue
        sec, size = m.group(1), int(m.group(2), 16)
        seen_text += size
        sym = sec.split('$', 1)[1] if '$' in sec else ''
        for name, rx in cats.items():
            if rx.search(sym):
                tot[name] += size
                break

print('.text total do arquivo: %.1f KB' % (seen_text / 1024))
for k, v in tot.most_common():
    print('%8.1f KB  (%4.1f%%)  %s' % (v / 1024, 100.0 * v / seen_text, k))
rest = seen_text - sum(tot.values())
print('%8.1f KB  (%4.1f%%)  codigo proprio / outros' % (rest / 1024, 100.0 * rest / seen_text))