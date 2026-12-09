@echo off
rem ---------------------------------------------------------------------------
rem sanitize_msvc.cmd -- MSVC AddressSanitizer run for the test suites.
rem WHY MSVC: the local MinGW toolchain ships NO sanitizer runtimes (no
rem libasan/libubsan binaries -- gcc sanitize presets fail at link with
rem "ld.exe: cannot find"), and no clang is installed; VS's /fsanitize=address
rem is the working exactness harness on this machine. CMake's fsanitize gate
rem keeps ALGEBRA_POOL_ALLOC OFF automatically (ASan intercepts operator new).
rem VS 18 names its ASan runtime clang_rt.asan*x86_64*.dll (not the old
rem asan.dll); the wildcard copy below tracks whatever variant is shipped.
rem Usage: tools\sanitize_msvc.cmd   (build + run tests & equality under ASan)
rem Must stay pure ASCII with CRLF line endings (repo rule).
rem ---------------------------------------------------------------------------
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d C:\dev\algebra
set PATH=C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%
if not exist build-san-msvc\CMakeCache.txt cmake -S . -B build-san-msvc -G "Ninja Multi-Config" -DCMAKE_CXX_COMPILER=cl -DCMAKE_CXX_FLAGS=/fsanitize=address -DCMAKE_EXE_LINKER_FLAGS=/INCREMENTAL:NO > build-gcc\tmp\san_ms_cfg.log 2>&1
echo cfg rc=%ERRORLEVEL%
echo [%date% %time%] building Debug+ASan targets...
cmake --build build-san-msvc --config Debug -j 8 --target algebra_tests algebra_equality_tests > build-gcc\tmp\san_ms_build.log 2>&1
echo build rc=%ERRORLEVEL%
findstr /i /c:" error " build-gcc\tmp\san_ms_build.log
copy /y "%VCToolsInstallDir%bin\Hostx64\x64\clang_rt.asan*x86_64*.dll" build-san-msvc\Debug\ >nul
dir /b build-san-msvc\Debug\*.dll 2>nul
set ASAN_OPTIONS=halt_on_error=1:detect_leaks=0
echo [%date% %time%] running suite under ASan...
build-san-msvc\Debug\algebra_tests.exe > build-gcc\tmp\san_ms_suite.log 2>&1
echo suite rc=%ERRORLEVEL%
build-san-msvc\Debug\algebra_equality_tests.exe > build-gcc\tmp\san_ms_eq.log 2>&1
echo equality rc=%ERRORLEVEL%
findstr /c:"AddressSanitizer" /c:"ERROR:" build-gcc\tmp\san_ms_suite.log build-gcc\tmp\san_ms_eq.log
powershell -NoProfile -Command "$t=(Select-String -Path build-gcc\tmp\san_ms_suite.log -Pattern 'ok:').Count; $f=(Select-String -Path build-gcc\tmp\san_ms_suite.log -Pattern '^FAIL').Count; $e=(Select-String -Path build-gcc\tmp\san_ms_eq.log -Pattern 'ok:').Count; Write-Host \"suite ok=$t fail=$f eq ok=$e\""
echo SAN-MS-DONE
