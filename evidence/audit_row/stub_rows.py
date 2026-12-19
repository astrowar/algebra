# Stubber de regras row_* para probes de auditoria (evidence/audit_row).
# Injeta "return std::nullopt;" no TOPO do corpo de cada função row_N alvo.
# Só toca DEFINIÇÕES (lista de parâmetros fechada seguida de '{'); chamadas e
# forward-declarations (';' depois dos parênteses) são ignoradas.
import sys, re

def stub(src_text, names):
    changed = []
    for name in names:
        pos = 0
        while True:
            idx = src_text.find(name + '(', pos)
            if idx < 0:
                break
            # varre parênteses balanceados a partir do '(' após o nome
            i = idx + len(name) + 1
            depth = 1
            while i < len(src_text) and depth > 0:
                c = src_text[i]
                if c == '(':
                    depth += 1
                elif c == ')':
                    depth -= 1
                i += 1
            # o que vem depois dos parênteses?
            j = i
            while j < len(src_text) and src_text[j] in ' \t\r\n':
                j += 1
            if j < len(src_text) and src_text[j] == '{':
                src_text = src_text[:j+1] + '\n  return std::nullopt; // AUDIT-STUB\n' + src_text[j+1:]
                changed.append(name)
                pos = j + 40
            else:
                pos = idx + len(name) + 1
    return src_text, changed

if __name__ == '__main__':
    path = sys.argv[1]
    names = sys.argv[2].split(',')
    with open(path, encoding='utf-8') as f:
        text = f.read()
    new_text, changed = stub(text, names)
    if sorted(set(changed)) != sorted(names):
        missing = set(names) - set(changed)
        print('AVISO: nao localizadas definicoes de:', ','.join(sorted(missing)), file=sys.stderr)
    with open(path, 'w', encoding='utf-8', newline='') as f:
        f.write(new_text)
    print('stubbed:', ','.join(changed))