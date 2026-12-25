#!/usr/bin/env python3
"""Similaridade semantica entre descricoes de funcoes (@details).

Le docs/function_census/functions.json, embute o texto do @details de cada
funcao com um modelo de embedding multilingue (padrao:
intfloat/multilingual-e5-small, ja em cache) e lista pares com cosseno
acima de um limiar — candidatos a redundancia de tarefas para revisao
humana. Similaridade de descricao NAO e prova de duplicacao: duas funcoes
podem descrever a mesma tarefa com semanticas diferentes, ou vice-versa.

Uso:
  python3 tools/doc_similarity.py [--threshold 0.75] [--model MODELO]
                                  [--census docs/function_census/functions.json]
                                  [--out docs/function_census]
                                  [--max-texts N] [--batch-size 64]

Saida: <out>/similarity.md e <out>/similarity.json
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path


def load_descriptions(census_path: Path) -> list[dict]:
    """Uma descricao por funcao (qualified_name + aridade), preferindo a primeira ocorrencia."""
    data = json.loads(census_path.read_text(encoding="utf-8"))
    seen: set[tuple[str, int]] = set()
    descriptions: list[dict] = []
    for f in data["functions"]:
        if f["doc_kind"] != "doxygen" or not f["doc_summary"].strip():
            continue
        key = (f["qualified_name"], f["param_count"])
        if key in seen:
            continue
        seen.add(key)
        descriptions.append({
            "qualified_name": f["qualified_name"], "module": f["module"],
            "file": f["file"], "line": f["line"],
            "param_count": f["param_count"], "text": f["doc_summary"],
        })
    return descriptions


def embed_texts(texts: list[str], model_name: str, device: str, batch_size: int):
    try:
        import torch
        from transformers import AutoModel, AutoTokenizer
    except ImportError as exc:
        raise SystemExit(
            "torch/transformers nao instalados. Instale ou use o censo + "
            "duplicates.md (hashes sinteticos).") from exc
    tokenizer = AutoTokenizer.from_pretrained(model_name)
    model = AutoModel.from_pretrained(model_name).to(device)
    model.eval()
    embeddings = []
    with torch.no_grad():
        for start in range(0, len(texts), batch_size):
            batch = [f"passage: {t}" for t in texts[start:start + batch_size]]
            encoded = tokenizer(batch, padding=True, truncation=True,
                                max_length=128, return_tensors="pt").to(device)
            out = model(**encoded).last_hidden_state
            mask = encoded["attention_mask"].unsqueeze(-1).float()
            pooled = (out * mask).sum(dim=1) / mask.sum(dim=1).clamp(min=1)
            pooled = pooled / pooled.norm(dim=1, keepdim=True).clamp(min=1e-9)
            embeddings.append(pooled.cpu())
    import torch as _t
    return _t.cat(embeddings)


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="Similaridade de @details por embedding.")
    ap.add_argument("--census", default="docs/function_census/functions.json")
    ap.add_argument("--out", default="docs/function_census")
    ap.add_argument("--threshold", type=float, default=0.75)
    # e5-small e saturado em coseno para frases curtas em PT (min ~0.85 entre
    # textos sem relacao); MiniLM separa melhor neste corpus.
    ap.add_argument("--model", default="sentence-transformers/all-MiniLM-L6-v2")
    ap.add_argument("--device", default="cpu")
    ap.add_argument("--batch-size", type=int, default=64)
    ap.add_argument("--max-texts", type=int, default=0, help="0 = todas")
    args = ap.parse_args(argv)

    descriptions = load_descriptions(Path(args.census))
    if args.max_texts:
        descriptions = descriptions[:args.max_texts]
    print(f"{len(descriptions)} descricoes unicas (@details) em {args.model} ...")
    import torch
    embeddings = embed_texts([d["text"] for d in descriptions], args.model,
                             args.device, args.batch_size)
    sims = embeddings @ embeddings.mT
    torch.diagonal(sims).fill_(-1.0)  # top1 sem auto-similaridade; pares usam i<j
    n = len(descriptions)
    pairs: list[dict] = []
    counts = {}
    for thr in (0.60, 0.70, 0.75, 0.80, 0.85, 0.90):
        counts[f">={thr}"] = 0
    top1: list[float] = []
    for i in range(n):
        top1.append(float(sims[i].max().item()) if n > 1 else 1.0)
        for j in range(i + 1, n):
            score = float(sims[i, j].item())
            for thr in counts:
                if score >= float(thr[2:]):
                    counts[thr] += 1
            if score >= args.threshold:
                pairs.append({
                    "score": round(score, 4),
                    "a": descriptions[i], "b": descriptions[j],
                    "cross_module": descriptions[i]["module"] != descriptions[j]["module"],
                })
    pairs.sort(key=lambda p: -p["score"])
    top1.sort(reverse=True)
    stats = {
        "model": args.model, "threshold": args.threshold,
        "descriptions": n, "pairs_at_thresholds": counts,
        "top1_similarity_median": round(top1[len(top1) // 2], 4) if top1 else None,
        "top1_similarity_p90": round(top1[int(len(top1) * 0.1)], 4) if top1 else None,
    }

    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "similarity.json").write_text(
        json.dumps({"stats": stats, "pairs": pairs}, indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8")
    lines = ["# Similaridade semantica entre descricoes (@details)", "",
             "> Gerado por `tools/doc_similarity.py` (embedding, nao AST).",
             "> Similaridade alta sugere tarefas parecidas — **revisar antes de "
             "concluir duplicacao**: a semantica real esta no corpo da funcao.",
             "",
             f"- Modelo: `{args.model}` · limiar de cosseno: **{args.threshold}** · "
             f"descricoes: **{n}** · pares: **{len(pairs)}**.",
             "- Distribuicao de pares por limiar: " +
             ", ".join(f"{k}: {v}" for k, v in counts.items()) + ".", ""]
    for p in pairs:
        a, b = p["a"], p["b"]
        lines += [
            f"## {p['score']:.3f} — {'INTERMODULO' if p['cross_module'] else 'mesmo modulo'}",
            f"- `{a['qualified_name']}` — `{a['file']}:{a['line']}`: {a['text']}",
            f"- `{b['qualified_name']}` — `{b['file']}:{b['line']}`: {b['text']}",
            ""]
    (out_dir / "similarity.md").write_text("\n".join(lines), encoding="utf-8")
    print(f"{len(pairs)} pares >= {args.threshold} -> {out_dir}/similarity.md "
          f"(contagens: {counts})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
