#!/usr/bin/env python3
"""Consistencia interna da frente SHC-LIM (REPORT-ONLY, read-only).

Checa:
 1) JSONL parseavel (out_*/verdicts_*, failures_lim.jsonl, cards presentes);
 2) contagens de status engine em cada build;
 3) flips por ablation (exists->unknown esperado nos cards/fragmentos);
 4) IDs citados nas fichas existem no fragmento de falhas e vice-versa.
Nada aqui altera o produto nem os artefatos auditados.
"""
import json, os, re, sys, collections

HERE = os.path.dirname(os.path.abspath(__file__))


def load(name):
    path = os.path.join(HERE, name)
    rows = []
    with open(path, "rb") as fh:
        for line in fh.read().decode("utf-8", "replace").splitlines():
            line = line.strip()
            if not line:
                continue
            try:
                rows.append(json.loads(line))
            except Exception as exc:  # pragma: no cover - diagnostico
                print(f"  !! {name}: linha nao-JSON ({exc}): {line[:80]}")
    return rows


def main():
    issues = []
    summary = {}

    builds = {"base": "out_base.jsonl", "noCPL08": "out_noCPL08.jsonl",
              "noCPL09": "out_noCPL09.jsonl", "noCPL10": "out_noCPL10.jsonl",
              "extra_full": "out_extra_full.jsonl", "extra_noCPL10": "out_extra_noCPL10.jsonl"}
    outs = {}
    for tag, fn in builds.items():
        p = os.path.join(HERE, fn)
        if not os.path.exists(p):
            issues.append(f"ARTEFATO AUSENTE: {fn}")
            continue
        outs[tag] = load(fn)
        cnt = collections.Counter(r["engine"]["status"] for r in outs[tag])
        fam = collections.Counter(r.get("family", "?") for r in outs[tag])
        summary[tag] = {"n": len(outs[tag]), "status": dict(cnt), "family": dict(fam)}

    base = {r["id"]: r for r in outs.get("base", [])}
    for tag in ("noCPL08", "noCPL09", "noCPL10"):
        ab = {r["id"]: r for r in outs.get(tag, [])}
        if base and set(base) != set(ab):
            only_b = sorted(set(base) - set(ab))
            only_a = sorted(set(ab) - set(base))
            issues.append(f"{tag}: conjunto de ids difere do base (+{only_a} / -{only_b})")
        to_unknown, other_flips = [], []
        for k, rb in base.items():
            ra = ab.get(k)
            if not ra:
                continue
            sb, sa = rb["engine"]["status"], ra["engine"]["status"]
            if sb != sa:
                rec = f"{k}: {sb}->{sa}"
                if sb == "exists" and sa == "unknown":
                    to_unknown.append(rec)
                else:
                    other_flips.append(rec)
                if sb == "exists" and sa == "exists":
                    vb, va = rb["engine"].get("value"), ra["engine"].get("value")
                    if vb != va:
                        other_flips.append(f"{k}: MESMO exists mas valor mudou {vb} -> {va}")
        summary[tag + "_flips"] = {"exists_to_unknown": len(to_unknown),
                                   "outros": other_flips,
                                   "lista_u": to_unknown}
        if other_flips:
            issues.append(f"{tag}: flips inesperados (alem de exists->unknown): {other_flips}")

    # extra family: E01/E02 deve depender do gancho CPL-10
    exf = {r["id"]: r for r in outs.get("extra_full", [])}
    exn = {r["id"]: r for r in outs.get("extra_noCPL10", [])}
    extra_dep = []
    for k in sorted(exf):
        sb = exf[k]["engine"]["status"]
        sn = exn.get(k, {}).get("engine", {}).get("status", "<ausente>")
        extra_dep.append(f"{k}: full={sb} noCPL10={sn}")
    summary["extra_CPL10_dependencia"] = extra_dep

    # verdicts_* coerenza com out_*
    vmap = {"base": "verdicts_base.jsonl", "noCPL08": "verdicts_noCPL08.jsonl",
            "noCPL09": "verdicts_noCPL09.jsonl", "noCPL10": "verdicts_noCPL10.jsonl",
            "extra_full": "verdicts_extra_full.jsonl"}
    vsum = {}
    for tag, fn in vmap.items():
        if not os.path.exists(os.path.join(HERE, fn)):
            issues.append(f"ARTEFATO AUSENTE: {fn}")
            continue
        rows = load(fn)
        vsum[tag] = dict(collections.Counter(r["verdict"] for r in rows))
        ids_out = {r["id"] for r in outs.get(tag, [])} if tag in outs else set()
        ids_ver = {r["id"] for r in rows}
        if ids_out and ids_out != ids_ver:
            issues.append(f"{fn}: ids != {tag}.jsonl ids (diferenca {sorted(ids_out ^ ids_ver)[:6]})")
    summary["verdicts"] = vsum

    # cards <-> failures
    cards_dir = os.path.join(HERE, "cards")
    cards = sorted(os.listdir(cards_dir)) if os.path.isdir(cards_dir) else []
    fails = load("failures_lim.jsonl")
    fail_ids = [r["id"] for r in fails]
    card_ids = [re.match(r"(SHC-LIM-\d+)", c).group(1) for c in cards
                if re.match(r"SHC-LIM-\d+", c)]
    if sorted(card_ids) != sorted(fail_ids):
        issues.append(f"cards/failures desencontrados: cards={card_ids} failures={fail_ids}")
    # cada ficha cita ao menos um arquivo/probe existente?
    for c in cards:
        txt = open(os.path.join(cards_dir, c), "rb").read().decode("utf-8", "replace")
        refs = set(re.findall(r"[A-Za-z0-9_.\-]+\.(?:cpp|jsonl|patch|py|exe)", txt))
        missing = sorted(r for r in refs
                         if not os.path.exists(os.path.join(HERE, r))
                         and not os.path.exists(os.path.join(HERE, "..", r)))
        if missing:
            issues.append(f"{c}: referencia arquivo inexistente: {missing}")
    summary["cards"] = cards
    summary["failure_ids"] = fail_ids

    print(json.dumps(summary, indent=1, ensure_ascii=False))
    print("\n--- ISSUES ---")
    if not issues:
        print("(nenhuma inconsistencia estrutural)")
    for i in issues:
        print("*", i)
    return 0 if not issues else 1


if __name__ == "__main__":
    sys.exit(main())