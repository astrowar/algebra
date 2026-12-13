# Missão do worker implementador — ponteiro canônico

Este arquivo existe para que briefings de missão referenciaem um caminho estável. O conteúdo normativo do worker está em:

- **`docs/mission_rules.md`** — regras operacionais obrigatórias (ciclos de ack serial §3, gates, ordem, embedded path, regra de ouro do git: escritas git exclusivas do `mantenedor-docs`).
- **`docs/TODO.md`** — fila oficial priorizada com rótulos INT/ALG/TRG/SLD/MAT/NUM/CPL/COR/LONG/XDO/DES/CONV/DEC.
- **`docs/reference/api_contracts.md`** → ver `docs/reference/` e o inventário vivo regenerável com `tools/regen_api_inventory.sh`; contratos adicionais vivem nas cabeças de cada módulo (`src/*/internal/*_detail.hpp`) e em `docs/api_surface_signatures.txt` (gerado por `tools/api_surface.py --check`).
- **Missões consolidadas vigentes**: `docs/missao_otimizacao_tamanho.md` (perfil embarcado), `docs/missao_auditoria_soundness.md` (report-only).

Se um briefing citar "api_contracts.md" literalmente, trate como referência ao conjunto acima (contracts = headers públicos + assinaturas versionadas + detail hpp dos módulos).