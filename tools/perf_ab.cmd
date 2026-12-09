@echo off
rem perf_ab.cmd -- forwards to tools\perf_ab.py (usage inside that file).
rem Example: tools\perf_ab.cmd build-gcc\algebra_tests.exe build-lto\algebra_tests.exe --pairs 4
python "%~dp0perf_ab.py" %*
