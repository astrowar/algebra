#!/usr/bin/env bash
# Vigilante de processos: lista candidatos a TRAVAMENTO acima do limite (segundos).
# Uso: bash tools/watchdog_scan.sh [limite_s]   padrão 480 (8 min).
# Implementação via PowerShell/CIM: o `ps -eo` do MSYS NÃO existe nesta máquina e as
# varreduras antigas retornavam falsos-limpos silenciosamente (incidente 2026-12-12).
set -uo pipefail
LIMITE=${1:-480}

powershell -NoProfile -Command "
Get-CimInstance Win32_Process |
  Where-Object { \$_.Name -match '^(make|cmake|cc1plus|g\+\+|gcc|collect2|ctest|python|py)\.exe\$' -or
                (\$_.Name -eq 'bash.exe' -and \$_.CommandLine -match 'PI_BASH_COMMAND') } |
  ForEach-Object {
    \$age = [int]((Get-Date) - \$_.CreationDate).TotalSeconds
    if (\$age -gt $LIMITE) {
      \$cmd = (\$_.CommandLine | Out-String) -replace '\s+', ' '
      if (\$cmd.Length -gt 130) { \$cmd = \$cmd.Substring(0, 130) }
      'SUSPEITO name={0} pid={1} idade={2}s cmd={3}' -f \$_.Name, \$_.ProcessId, \$age, \$cmd
    }
  }"
exit 0