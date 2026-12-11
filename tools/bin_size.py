import subprocess, re, collections

out = subprocess.run(['objdump', '-h', 'build-gcc/libalgebra.a'],
                     capture_output=True, text=True).stdout
cur = None
by_member = collections.Counter()
for line in out.splitlines():
    m = re.match(r'^(\S+\.obj):', line)
    if m:
        cur = m.group(1)
        continue
    fm = re.match(r'\s*\d+\s+(\.\S+)\s+([0-9a-f]+)', line)
    if fm and cur and fm.group(1).startswith('.text'):
        by_member[cur] += int(fm.group(2), 16)

total = sum(by_member.values())
print('TOTAL .text: %.1f KB em %d objetos' % (total / 1024, len(by_member)))
print('\n== TOP 15 ==')
for mem, sz in by_member.most_common(15):
    print('%8.1f KB  %s' % (sz / 1024, mem))