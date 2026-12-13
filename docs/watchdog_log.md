# Registro de travamentos (vigia anti-travamento, política 8min/480s)

## 2026-12-12 (~32 min de hang detectado manualmente pelo usuário)
- Dono: agente 'conformidade-mat' (grafo antigo de pesquisa)
- Cadeia: bash(3132) → bash(27640) → bash(18524) → py.exe(27808) → child(13908)
- Comando preso: py.exe C:/Users/astro/AppData/Local/Temp/golden.py (script temporário sem saída há >32min)
- Ação: taskkill /T /F na raiz (PID 3132) — árvore inteira finalizada
- Causa provável: script python interativo/infinite-loop em chamada de ferramenta sem timeout
- Mitigação registrada: mission_rules exige `timeout 480`; watchdog_scan.sh corrigido para usar
  PowerShell (ps -eo não existe no MSYS — varreduras anteriores davam falsos-limpos)
