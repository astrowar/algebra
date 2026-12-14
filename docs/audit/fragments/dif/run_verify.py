# run_verify.py — driver RESILIENTE da frente DERIVADAS (retomada).
# Porque existe: a corrida inteira anterior estourava timeout (RC=124) e nao gravava
# nada, porque (i) o verificavel re-wrappava sys.stdout no nivel do modulo e (ii) casos
# numericos pesados rodavam em sequencia sem teto por caso. Aqui:
#   - cada caso roda em SUBPROCESSO com timeout duro -> um caso preso nao mata a corrida;
#   - o veredito eh IMPRESSO E FLUSHADO antes de o caso pesado executar (log increment);
#   - encoding vem de fora via PYTHONIOENCODING=utf-8 (nada de io.TextIOWrapper dentro).
import json, os, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
WORKER = os.path.join(HERE, 'run_case.py')
PER_CASE_TIMEOUT = 20          # segundos; teto duro por caso
ENV_TAG_LIMIT = 60


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'probes.jsonl')
    out_log = os.path.join(HERE, 'verify_out.txt')
    out_jsonl = os.path.join(HERE, 'verify_results.jsonl')
    rows = [json.loads(l) for l in open(path, encoding='utf-8')]
    logf = open(out_log, 'w', encoding='utf-8')
    resf = open(out_jsonl, 'w', encoding='utf-8')

    def emit(line):
        print(line, flush=True)
        logf.write(line + '\n')
        logf.flush()

    emit('=== verify_diff SHC-DIF @467de06 — %d casos, teto %ds/caso ===' % (len(rows), PER_CASE_TIMEOUT))
    tally = {}
    results = []
    t0 = time.time()
    for i, c in enumerate(rows):
        cid = c['id']
        emit('[%02d/%02d] %s ...' % (i + 1, len(rows), cid))   # ANTES do trabalho pesado
        try:
            p = subprocess.run([sys.executable, WORKER, str(i)], cwd=os.path.dirname(HERE),
                               capture_output=True, text=True, encoding='utf-8',
                               errors='replace', timeout=PER_CASE_TIMEOUT, env=os.environ)
        except subprocess.TimeoutExpired:
            v, det = 'BLOQUEADO', 'timeout duro %ds (caso numerico pesado)' % PER_CASE_TIMEOUT
            sec = float(PER_CASE_TIMEOUT)
        else:
            line = (p.stdout or '').strip().splitlines()
            if p.returncode != 0 or not line:
                err = (p.stderr or '').strip().splitlines()
                v, det = 'BLOQUEADO', 'worker rc=%s: %s' % (p.returncode, (err[-1][:150] if err else 'sem saida'))
                sec = 0.0
            else:
                d = json.loads(line[-1])
                v, det, sec = d['verdict'], d['detail'], d['sec']
        tally[v] = tally.get(v, 0) + 1
        rec = {'id': cid, 'family': c['family'], 'expect': c.get('expect'),
               'verdict': v, 'detail': det[:300], 'sec': round(sec, 2)}
        results.append(rec)
        resf.write(json.dumps(rec, ensure_ascii=False) + '\n')
        resf.flush()
        emit('    -> %-24s %5.2fs %s' % (v, sec, det[:110]))
    el = time.time() - t0
    emit('=== tally === ' + json.dumps(tally, ensure_ascii=False, sort_keys=True))
    emit('=== tempo total %.1fs ===' % el)
    blocked = [r for r in results if r['verdict'].startswith('BLOQUEADO')]
    fails = [r for r in results if r['verdict'] == 'FAIL']
    emit('=== BLOQUEADOS (%d) ===' % len(blocked))
    for r in blocked:
        emit('  %s :: %s' % (r['id'], r['detail']))
    emit('=== FAILS (%d) ===' % len(fails))
    for r in fails:
        emit('  %s :: %s' % (r['id'], r['detail']))
    logf.close(); resf.close()
    return 0


if __name__ == '__main__':
    sys.exit(main())