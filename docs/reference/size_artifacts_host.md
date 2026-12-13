# size_artifacts_host — potencial de encolher os exes HOST (dado medido)

Medição da demanda do usuário ("ver até onde os executáveis podem encolher"), feita em builds
dedicados experimentais MinGW/COFF (GCC 16.2, same flags do build-f3 salvo a variável testada).
Builds canônicos não foram tocados; experimentais apagados após uso. Tabela-mestra no
docs/size_ledger.md §7.

## Resultados (bytes por artefato)

| Alvo | f3 bruto (-O0) | +sectioning+gc | f3 pós-strip | MinSizeRel | MinSizeRel+strip |
|---|---:|---:|---:|---:|---:|
| symmath_api_test | 7 247 KB | 8 881 (+22,5%) | 2 074 KB | 1 410 KB | 893 KB (−87,7% vs bruto) |
| module_cross_domain | 6 269 KB | 7 498 (+19,6%) | 1 714 KB | 1 198 KB | 746 KB (−88,1%) |
| physics_math_test | 5 962 KB | 7 158 (+20,1%) | 1 598 KB | 1 122 KB | 683 KB (−88,5%) |
| symmath_usage_test | 5 702 KB | 6 782 (+18,9%) | 1 510 KB | 1 063 KB | 640 KB (−88,8%) |
| module_calculus_integral_series | 4 719 KB | 5 542 (+17,4%) | 1 375 KB | 973 KB | 629 KB (−86,7%) |
| libsymmath.a | 28,7 MB | 31,9 MB (+11,2%) | — | 2,3 MB (−92%) | — |

Leituras:
- **gc-sections NÃO ajuda nos testes host** (eles referenciam quase toda API): text do
  cross_domain sobe 1 355→1 384 KB com gc ativo. Decisão do usuário: SEM flag nova no repo.
-_strip_ corta ~74% de qualquer exe COFF atual (símbolos COMDAT `.text$…`, relocações).
- **MinSizeRel é a alavanca dominante**: −80…−88% pós-strip; archive 28,7→2,3 MB.
- ICF (`--icf=all`): indisponível — ld.bfd do MinGW rejeita; lld ausente na máquina.
- Contagem real de seções COMDAT por objeto (f3): poly_canon 895 · integrate 800 ·
  trig_identities 799 · simplify 371 · rules 297 · expression 230 (refina o "3 892" citado).

## Procedimento reproduzível (manual, sem flag no repo)

```bash
cmake -S . -B build-host-small -G "MinGW Makefiles" \
      -DCMAKE_BUILD_TYPE=MinSizeRel -DSYMMATH_ALLOW_EXCEPTIONS=OFF
cmake --build build-host-small -j6
mkdir -p out-small
for f in build-host-small/*.exe; do
  cp "$f" out-small/ && strip --strip-all "out-small/$(basename "$f")"
done
# exemplo verificado: module_cross_domain.exe 6,3 MB -> 746 KB (cst 36 testes continuam válidos;
# strip só remove tabela de símbolos/relocs — comportamento de execução inalterado)
```

Nota: para gates/portões use sempre os builds canônicos (build-f3/build-embed); este procedimento
serve para inspeção/disque de artefato, não substitui o ciclo de verificação.