@echo off
setlocal enabledelayedexpansion
REM -- Pipeline de perfil por amostragem (VSDiagnostics -> ETL -> xperf) ---------
REM Uso:
REM   tools\profile_run.cmd <caminho-do-exe> [args-do-app] [--wait <seg>]
REM Exemplos:
REM   tools\profile_run.cmd build-msvc\RelWithDebInfo\api_bench.exe 30
REM   tools\profile_run.cmd build-msvc\RelWithDebInfo\algebra_tests.exe
REM
REM Saidas (ao lado do exe): <nome>_hot.txt (relatorio xperf) e <nome>.diagsession.
REM Sem PDB ao lado do exe os nomes das funcoes nao resolvem -- avise na etapa 2.
REM
REM IMPORTANTE: este arquivo deve permanecer ASCII puro com finais de linha CRLF.
REM O parser do cmd.exe sob codepage OEM corrompe caracteres UTF-8 (travoes,
REM cedilhas) e arquivos com apenas LF em blocos multi-linha -- ja custou horas.

set "ROOT=%~dp0.."
set "VSD=C:\Program Files\Microsoft Visual Studio\18\Community\Team Tools\DiagnosticsHub\Collector\VSDiagnostics.exe"
set "XPERF=C:\Program Files (x86)\Windows Kits\10\Windows Performance Toolkit\xperf.exe"
set "CFG=C:\Program Files\Microsoft Visual Studio\18\Community\Team Tools\DiagnosticsHub\Collector\AgentConfigs\CpuUsageBase.json"
set "WAIT=180"

set "EXE=%~1"
if "%EXE%"=="" goto usage_error

REM Tudo derivado de %0/%~dp0 e %~1 precisa ser capturado ANTES do loop de
REM argumentos: no cmd, `shift` roda os parametros posicionais -- depois do
REM primeiro shift, %0 vira o antigo %1 e %~dp0 passa a apontar pro diretorio
REM corrente (bug silencioso que ja custou uma tarde aqui).
for %%f in ("%EXE%") do set "NAME=%%~nf" & set "EXEDIR=%%~dpf"
for %%i in ("%EXEDIR%.") do set "EXEDIRN=%%~fi"
set "EXEDIR=%EXEDIRN%\"
set "OUT=%EXEDIR%%NAME%.diagsession"
set "HOT=%EXEDIR%%NAME%_hot.txt"
set "RANK=%~dp0profile_rank.py"

shift
set "APPARGS="
:args
if "%~1"=="" goto args_done
if "%~1"=="--wait" (set "WAIT=%~2"& shift & shift & goto args)
if defined APPARGS (set "APPARGS=!APPARGS! %~1") else (set "APPARGS=%~1")
shift
goto args
:args_done

echo ============================================================
echo  PERFIL DE CPU - %NAME%
echo  exe:    %EXE%
if defined APPARGS echo  args:   !APPARGS!
echo  espera: %WAIT% s (max)
echo ============================================================

echo [1/7] verificando ferramentas...
if not exist "%VSD%"   goto err_tool_vsd
if not exist "%XPERF%" goto err_tool_xperf
if not exist "%CFG%"   goto err_tool_cfg
if not exist "%EXE%"   goto err_exe_missing
echo       ok.

echo [2/7] verificando simbolos (PDB)...
if exist "%EXEDIR%%NAME%.pdb" (echo       PDB encontrado: %NAME%.pdb) else (echo       AVISO: sem %NAME%.pdb ao lado do exe - funcoes podem sair como "Unknown")
rem Expansoes/coletas antigas desta corrida confundiriam a busca do .etl:
if exist "%EXEDIR%%NAME%" rmdir /S /Q "%EXEDIR%%NAME%"
if exist "%OUT%" del "%OUT%"

echo [3/7] iniciando sessao de coleta...
set /a "SID=%RANDOM% %% 250 + 1"
set "VSDLOG=%TEMP%\vsd_start_%SID%.log"
echo       cmd: VSDiagnostics start %SID% /launch:%EXE% !APPARGS! /loadConfig:CPUUsageBase.json
if defined APPARGS (
    "%VSD%" start %SID% "/launch:%EXE%" "/launchArgs:!APPARGS!" "/loadConfig:%CFG%" > "%VSDLOG%" 2>&1
) else (
    "%VSD%" start %SID% "/launch:%EXE%" "/loadConfig:%CFG%" > "%VSDLOG%" 2>&1
)
findstr /i "Running" "%VSDLOG%" >nul
if errorlevel 1 goto err_session
del "%VSDLOG%" >nul 2>&1
echo       sessao %SID% rodando.

echo [4/7] aguardando o app terminar (eco a cada 2s)...
set /a ELAPSED=0
:waitloop
ping -n 3 127.0.0.1 >nul
set /a ELAPSED+=2
tasklist /FI "IMAGENAME eq %NAME%.exe" 2>nul | findstr /i "%NAME%" >nul
if errorlevel 1 goto collected
if %ELAPSED% GEQ %WAIT% goto stopit
echo       ...coletando ha %ELAPSED% s
goto waitloop

:collected
echo [5/7] parando sessao e gravando .diagsession...
if exist "%OUT%" del "%OUT%"
"%VSD%" stop %SID% /output:"%OUT%" | findstr /i "Stopped" >nul
if not exist "%OUT%" goto err_nodiag
for %%f in ("%OUT%") do echo       gravado: %%~nxf (%%~zf bytes)
goto expanded

:stopit
echo [AVISO] timeout de %WAIT% s atingido; parando a coleta mesmo assim.
"%VSD%" stop %SID% /output:"%OUT%" >nul 2>&1
if not exist "%OUT%" goto err_nodiag

:expanded
echo [6/7] expandindo o arquivo (.etl interno)...
"%VSD%" expandDiagSession "%OUT%" >nul 2>&1
set "ETL="
for /f "delims=" %%f in ('dir /B /S "%EXEDIR%%NAME%\*.etl" 2^>nul') do set "ETL=%%f"
if not defined ETL goto err_noetl
echo       etl: !ETL!

echo [7/7] analisando com xperf (isso pode levar alguns minutos)...
set "_NT_SYMBOL_PATH=%EXEDIR%"
"%XPERF%" -i "!ETL!" -symbols -a profile -detail > "%HOT%" 2>nul
if not exist "%HOT%" goto err_xperf_out
for %%f in ("%HOT%") do echo       relatorio: %%~nxf (%%~zf bytes)

echo.
echo ============================================================
echo  Concluido. Top funcoes do processo %NAME%.exe:
echo ============================================================
where python >nul 2>&1
if errorlevel 1 goto no_python
python "%RANK%" "%HOT%" "%NAME%.exe"
goto finished

:no_python
echo  (python ausente - abra "%HOT%" manualmente)
goto finished

:finished
echo.
if not defined ALG_PROFILE_NOPAUSE pause
exit /b 0

:usage_error
echo [ERRO] falta o executavel.
echo.
echo  Uso: profile_run.cmd ^<caminho-do-exe^> [args-do-app] [--wait ^<seg^>]
echo  Ex.: profile_run.cmd build-msvc\RelWithDebInfo\algebra_tests.exe
echo        profile_run.cmd build-msvc\RelWithDebInfo\api_bench.exe 100
echo.
echo  (A pausa no final evita que a janela feche antes da hora;
echo   defina ALG_PROFILE_NOPAUSE=1 para pipelines automatizados.)
if not defined ALG_PROFILE_NOPAUSE pause
exit /b 1

:err_tool_vsd
echo [ERRO] VSDiagnostics nao encontrado: "%VSD%"
goto fail_pause

:err_tool_xperf
echo [ERRO] xperf nao encontrado: "%XPERF%"
goto fail_pause

:err_tool_cfg
echo [ERRO] config CPUUsageBase.json ausente.
goto fail_pause

:err_exe_missing
echo [ERRO] exe nao encontrado: "%EXE%"
goto fail_pause

:err_session
echo [ERRO] falha ao iniciar a sessao:
type "%VSDLOG%"
goto fail_pause

:err_nodiag
echo [ERRO] .diagsession nao foi gerado.
goto fail_pause

:err_noetl
echo [ERRO] nenhum .etl aparece apos expandir.
goto fail_pause

:err_xperf_out
echo [ERRO] xperf nao gerou o relatorio.
goto fail_pause

:fail_pause
if not defined ALG_PROFILE_NOPAUSE pause
exit /b 1