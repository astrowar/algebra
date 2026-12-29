#!/usr/bin/env python3
"""Q-04: regenera a matriz de suporte a partir do harness de probes (T-05) e
faz diff contra o arquivo commitado `docs/architecture/algorithm_support_matrix.md`.

Modos:
  (padrão)  check: roda `<exe> support_matrix_emit`, extrai o texto entre os
            marcadores __SUPPORT_MATRIX_BEGIN__/__SUPPORT_MATRIX_END__ e
            compara byte a byte com o arquivo; drift => diff unificado e exit 1.
  --record  grava o texto gerado no arquivo (regeneração OFFLINE, decisão
            humana: só após analisar o diff; ctest nunca usa --record).

O gerador vive em `tests/node_identity_intrafamiliar_test.cpp`
(`support_matrix_text()` sobre `support_probes()`) — a matriz nunca é digitada
à mão. Stdlib apenas.
"""
import argparse
import difflib
import subprocess
import sys
from pathlib import Path

BEGIN = "__SUPPORT_MATRIX_BEGIN__"
END = "__SUPPORT_MATRIX_END__"


def generate(exe: Path) -> str:
    proc = subprocess.run([str(exe), "support_matrix_emit"],
                          capture_output=True, text=True, encoding="utf-8", timeout=300)
    if proc.returncode != 0:
        sys.exit(f"check_support_matrix: {exe} support_matrix_emit saiu {proc.returncode}\n"
                 f"{proc.stdout}\n{proc.stderr}")
    out = proc.stdout
    try:
        text = out.split(BEGIN, 1)[1].split(END, 1)[0]
    except IndexError:
        sys.exit(f"check_support_matrix: marcadores {BEGIN}/{END} ausentes na saída de {exe}")
    # O texto gerado termina com '\n' antes do marcador END; preserva-o.
    return text if text.endswith("\n") else text + "\n"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--exe", required=True, type=Path,
                    help="binário symmath_contract_core (suite support_matrix_emit)")
    ap.add_argument("--matrix", required=True, type=Path,
                    help="arquivo commitado docs/architecture/algorithm_support_matrix.md")
    ap.add_argument("--record", action="store_true",
                    help="grava o texto gerado no arquivo em vez de conferir")
    args = ap.parse_args()

    generated = generate(args.exe)
    if args.record:
        args.matrix.write_text(generated, encoding="utf-8")
        print(f"check_support_matrix: {args.matrix} regenerado ({len(generated.splitlines())} linhas)")
        return 0

    committed = args.matrix.read_text(encoding="utf-8")
    if generated == committed:
        print(f"check_support_matrix: OK — {args.matrix} é idêntico à matriz gerada")
        return 0
    print(f"check_support_matrix: DRIFT em {args.matrix} — regenerado != commitado", file=sys.stderr)
    sys.stderr.writelines(difflib.unified_diff(
        committed.splitlines(keepends=True), generated.splitlines(keepends=True),
        fromfile=str(args.matrix), tofile="gerado (support_matrix_text)"))
    print("Regenere com --record apenas após analisar o diff acima.", file=sys.stderr)
    return 1


if __name__ == "__main__":
    sys.exit(main())
