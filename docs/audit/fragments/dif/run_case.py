# run_case.py — executa UM caso do probes.jsonl em isolamento (timeout duro fora).
import json, os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import verify_diff as V

i = int(sys.argv[1])
rows = [json.loads(l) for l in open(os.path.join(HERE, 'probes.jsonl'), encoding='utf-8')]
c = rows[i]
t = time.time()
try:
    v, det = V.check_case(c)
except BaseException as e:
    v, det = 'BLOQUEADO', '%s: %s' % (type(e).__name__, str(e)[:180])
print(json.dumps({'id': c['id'], 'verdict': v, 'detail': str(det), 'sec': round(time.time() - t, 2)}, ensure_ascii=False))
