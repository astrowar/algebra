# Registro de incidentes operacionais

Log persistente de travamentos/anomalias operacionais do fluxo de agentes. Formato: data · frentes afetadas · sintoma · ação tomada · desfecho/pendência.

## INC-01 — 2026-06-XX · onda13 / worker INT-02 (autopiloto-todo)

- **Sintoma**: o worker `autopiloto-todo.w-int02` (INT-02 — múltiplas quadráticas irredutíveis; falha ctest #18 `module_calculus_integral_series`, atan/log vs Simpson) ficou ~94 minutos numa única chamada de ferramenta sem progresso. O watchdog (`tools/watchdog_scan.sh`) detectou 3× `bash.exe` órfãos (PID 23040/6864/27464, idade 5615 s) e 1× `python.exe` (PID 13088) presos da mesma chamada — comando de teste em espera infinita (provável hang do binário de teste sob dado particular, não do harness).
- **Ação tomada** (a pedido do usuário): (1) `agent_send` em modo `interrupt` ao worker abortando a unidade de trabalho com instrução explícita de NÃO reexecutar o comando sem `timeout ≤480`; (2) verificação dos processos órfãos após o abort — já encerrados pelo próprio interrupt (taskkill confirmou ausência); (3) este registro.
- **Desfecho**: ENCERRADO — worker pós-interrupt concluiu o lote INT-02 integralmente (multi-quadráticas irredutíveis em frações parciais; +227 linhas integ_detail.cpp + testes; ctest 36/36 em ambos os perfis de exceção; sem reexecução do comando que travou). Lote na working tree aguardando ciclo revisão→commit.
- **Lições registradas**: todo comando que executa binários de teste deve nascer sob `timeout` explícito (regra já vigente — reforçar em briefings de workers futuros); o watchdog funcionou como detector, mantê-lo no ciclo entre ondas.