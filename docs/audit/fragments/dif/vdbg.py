import json,sys,time,io
sys.path.insert(0,'.szwork/shc-dif')
import verify_diff as V
rows=[json.loads(l) for l in open('.szwork/shc-dif/probes.jsonl',encoding='utf-8')]
for c in rows:
    t=time.time()
    try: v,det=V.check_case(c)
    except Exception as e: v,det='ERROR',str(e)
    el=time.time()-t
    print(f"{c['id']:34s} {v:16s} {el:7.2f}s {det[:80]}")
    if el>20: print('SLOW!',c['id'])
