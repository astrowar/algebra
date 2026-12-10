"""Quanto do link e maquina de stream/locale puxada pela lib?"""
import re, collections, os

MAP = r'C:/dev/algebra/build-gcsec/map_noeng.txt'
NAME = re.compile(r'^\s+(\.\S+?)\s*$')
ENTRY = re.compile(r'^\s+0x[0-9a-f]+\s+0x([0-9a-f]+)\s+(\S+)\s*$')

per = collections.Counter()
cur = None
started = False
for line in open(MAP, encoding='utf-8', errors='replace'):
    if line.startswith('Linker script and memory map'):
        started = True
        continue
    if not started:
        continue
    m = NAME.match(line)
    if m:
        cur = m.group(1)
        continue
    e = ENTRY.match(line)
    if not (e and cur):
        continue
    if cur.startswith('.text'):
        per[e.group(2)] += int(e.group(1), 16)
    cur = None

ext = {k: v for k, v in per.items() if 'libalgebra' not in k}
GRP = re.compile(r'locale|codecvt|collate|moneypunct|time_get|time_put|messages|ctype|facet|'
                 r'ios|istream|ostream|streambuf|sstream|snprintf|num_iconv|codecvt_member|'
                 r'collate_member|numeric_|duration|chrono|random|system_error|future|'
                 r'locale_inst|validation|istreambuf|osdnl|=|greader|putter|getters|'
                 r'sederiv|failures|alloc_mb|inst\.o', re.I)
streams = sum(v for k, v in ext.items() if GRP.search(k))
print('runtime externo total : %.1f KB' % (sum(ext.values()) / 1024))
print('grupo stream/locale   : %.1f KB' % (streams / 1024))
print('\n=== objetos do grupo ===')
for k, v in sorted(((k, v) for k, v in ext.items() if GRP.search(k)), key=lambda kv: -kv[1])[:25]:
    print('%8d  %s' % (v, os.path.basename(k.replace(os.sep, '/'))))