#!/usr/bin/env python3
"""Refinamento de pares similares por LLM local (servidor OpenAI-compatible).

Le docs/function_census/similarity.json (etapa ampla por embedding) e faz o
servidor (padrao: http://localhost:8001, modelo descoberto via /v1/models)
julgar cada par: mesma tarefa duplicada, wrapper *_report, variante de
familia, acessor generico ou distinto. Veredito e JSON puro, com cache
resumivel em <out>/fine_cache.json.

Uso:
  python3 tools/fine_similarity.py [--threshold 0.85] [--limit N]
                                   [--base-url http://localhost:8001]
                                   [--model MODELO] [--workers 8]
                                   [--similarity docs/function_census/similarity.json]
                                   [--out docs/function_census]
"""
from __future__ import annotations

import argparse
import json
import threading
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

SYSTEM = (
    "Voce e auditor de codigo C++ em portugues. Dadas duas funcoes com "
    "descricoes geradas (@details) e assinaturas, julgue se fazem a MESMA "
    "tarefa. Responda APENAS com JSON valido no formato "
    '{"verdict": "...", "confidence": 0.0, "reason": "..."} onde verdict e '
    "um de: duplicate_task (mesma tarefa, uma poderia substituir a outra), "
    "wrapper_report (mesmo nucleo, um adiciona canal de recusa/relatorio), "
    "family_variant (mesmo padrao aplicado a dominios/tipos diferentes), "
    "generic_accessor (acessor de uma linha de resultado, padrao repetido), "
    "distinct (tarefas diferentes). confidence entre 0 e 1. reason: uma "
    "frase curta em portugues justificando."
)


def discover_model(base_url: str) -> str:
    with urllib.request.urlopen(f"{base_url}/v1/models", timeout=10) as resp:
        data = json.load(resp)
    return data["data"][0]["id"]


def judge_pair(base_url: str, model: str, pair: dict, signatures: dict) -> dict:
    def side(x: dict) -> str:
        sig = signatures.get((x["qualified_name"], x["param_count"]), {})
        return (f"- {x['qualified_name']} ({x['module']}, {x['file']}:{x['line']}, "
                f"retorna {sig.get('return_type', '?')}, {x['param_count']} parametros): "
                f"{x['text']}")
    prompt = (f"Similaridade de embedding: {pair['score']}\n"
              f"Funcao A:\n{side(pair['a'])}\nFuncao B:\n{side(pair['b'])}\n"
              "Julgue se fazem a mesma tarefa.")
    payload = json.dumps({
        "model": model, "temperature": 0, "max_tokens": 200,
        "messages": [{"role": "system", "content": SYSTEM},
                     {"role": "user", "content": prompt}],
    }).encode()
    last_error = None
    for _ in range(2):
        try:
            req = urllib.request.Request(
                f"{base_url}/v1/chat/completions", data=payload,
                headers={"Content-Type": "application/json"})
            with urllib.request.urlopen(req, timeout=120) as resp:
                body = json.load(resp)
            content = body["choices"][0]["message"]["content"].strip()
            # Extrai o primeiro objeto JSON da resposta.
            start, end = content.find("{"), content.rfind("}") + 1
            verdict = json.loads(content[start:end])
            verdict["score"] = pair["score"]
            verdict["a"] = pair["a"]
            verdict["b"] = pair["b"]
            verdict["cross_module"] = pair.get("cross_module", False)
            return verdict
        except Exception as exc:  # noqa: BLE001 - servidor local; tenta de novo
            last_error = exc
    return {"verdict": "unjudged", "confidence": 0.0,
            "reason": f"erro apos retentativas: {last_error}",
            "score": pair["score"], "a": pair["a"], "b": pair["b"],
            "cross_module": pair.get("cross_module", False)}


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="Refinamento fino de pares por LLM local.")
    ap.add_argument("--similarity", default="docs/function_census/similarity.json")
    ap.add_argument("--census", default="docs/function_census/functions.json")
    ap.add_argument("--out", default="docs/function_census")
    ap.add_argument("--base-url", default="http://localhost:8001")
    ap.add_argument("--model", default="")
    ap.add_argument("--threshold", type=float, default=0.85)
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--workers", type=int, default=8)
    args = ap.parse_args(argv)

    model = args.model or discover_model(args.base_url.rstrip("/"))
    similarity = json.loads(Path(args.similarity).read_text(encoding="utf-8"))
    census = json.loads(Path(args.census).read_text(encoding="utf-8"))
    signatures = {(f["qualified_name"], f["param_count"]): f for f in census["functions"]}
    pairs = [p for p in similarity["pairs"] if p["score"] >= args.threshold]
    pairs.sort(key=lambda p: -p["score"])
    if args.limit:
        pairs = pairs[:args.limit]
    print(f"{len(pairs)} pares >= {args.threshold} para julgar com {model} "
          f"em {args.base_url}")

    out_dir = Path(args.out)
    cache_path = out_dir / "fine_cache.json"
    cache = json.loads(cache_path.read_text(encoding="utf-8")) if cache_path.exists() else {}
    lock = threading.Lock()

    def cache_key(p: dict) -> str:
        names = sorted([p["a"]["qualified_name"], p["b"]["qualified_name"]])
        return "|".join(names)

    def run(pair: dict) -> dict:
        key = cache_key(pair)
        with lock:
            if key in cache:
                return cache[key]
        verdict = judge_pair(args.base_url.rstrip("/"), model, pair, signatures)
        with lock:
            cache[key] = verdict
            cache_path.write_text(json.dumps(cache, indent=2, ensure_ascii=False),
                                  encoding="utf-8")
        return verdict

    with ThreadPoolExecutor(max_workers=args.workers) as pool:
        verdicts = list(pool.map(run, pairs))
    from collections import Counter
    counts = Counter(v["verdict"] for v in verdicts)
    print("veredictos:", dict(counts))
    (out_dir / "similarity_fine.json").write_text(
        json.dumps({"model": model, "threshold": args.threshold,
                    "verdicts": counts, "pairs": verdicts},
                   indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    order = ["duplicate_task", "wrapper_report", "family_variant",
             "generic_accessor", "distinct", "unjudged"]
    lines = ["# Similaridade fina — veredictos do servidor local (8001)", "",
             "> Refinamento dos pares da etapa por embedding. O veredito e uma "
             "sugestao, nao prova: confirme no codigo antes de consolidar.",
             f"- Servidor: `{args.base_url}` · modelo: `{model}` · limiar: "
             f"{args.threshold} · julgados: **{len(verdicts)}**.", ""]
    for verdict_name in order:
        group = [v for v in verdicts if v["verdict"] == verdict_name]
        if not group:
            continue
        lines += [f"## {verdict_name} ({len(group)})", ""]
        for v in sorted(group, key=lambda x: -x["score"]):
            lines.append(f"- **{v['score']:.3f}** `{v['a']['qualified_name']}` "
                         f"(`{v['a']['file']}:{v['a']['line']}`) <-> "
                         f"`{v['b']['qualified_name']}` "
                         f"(`{v['b']['file']}:{v['b']['line']}`) — conf. "
                         f"{v.get('confidence', 0):.2f}: {v.get('reason', '')}")
        lines.append("")
    (out_dir / "similarity_fine.md").write_text("\n".join(lines), encoding="utf-8")
    print(f"-> {out_dir}/similarity_fine.md")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
