# Missão do worker implementador — ponteiro canônico

> **Retired tooling (owner decision).** The `tools/` tree and `docs/audit/**` were deleted: build
> tooling is CMake-only and there is no Python in this project. References below to those paths are
> historical records whose files no longer exist (`git show <commit>:<path>` recovers them); the
> ctest gates that ran them no longer exist either.


Este arquivo existe para que briefings de missão referenciaem um caminho estável. O conteúdo normativo do worker está em:

- **`docs/mission_rules.md`** — regras operacionais obrigatórias (ciclos de ack serial §3, gates, ordem, embedded path, regra de ouro do git: escritas git exclusivas do `mantenedor-docs`).
- **CAMADAS DE BUILD/TESTE** → `docs/build_performance.md` (medições vigentes de 2026-12-15: 31 alvos, 265 s somados / 71 s wall, `math_solver`+`math_algebra` = metade). Regra vigente em `docs/mission_rules.md` §6: o executor roda build INCREMENTAL no build-dir PERSISTENTE e só as camadas rápida / módulo+dependentes via `ctest -R`; NUNCA clean build nem suíte inteira sem risco ALTO declarado; nunca apagar o build-dir. Suíte completa e perfil HY-03 são do orquestrador.
- **`docs/TODO.md`** — fila oficial priorizada com rótulos INT/ALG/TRG/SLD/MAT/NUM/CPL/COR/LONG/XDO/DES/CONV/DEC.
- **Contratos de API** → o inventário vivo é regenerável com `tools/regen_api_inventory.sh` e as assinaturas reais vivem no Apêndice E de `docs/API.md` (gerado/chechado por `tools/gen_api_surface.sh [--check]`); contratos adicionais vivem nas cabeças de cada módulo (`src/*/internal/*_detail.hpp`). *(Nota de higiene: os caminhos antigos `docs/reference/api_contracts.md` e `docs/api_surface_signatures.txt` nunca existiram como arquivos — apontava para o conjunto acima.)*
- **Missões consolidadas vigentes**: `docs/missao_otimizacao_tamanho.md` (perfil embarcado), `docs/missao_auditoria_soundness.md` (report-only).

Se um briefing citar "api_contracts.md" literalmente, trate como referência ao conjunto acima (contracts = headers públicos + assinaturas versionadas + detail hpp dos módulos).