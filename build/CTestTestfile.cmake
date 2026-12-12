# CMake generated Testfile for 
# Source directory: C:/dev/algebra
# Build directory: C:/dev/algebra/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(api_shape "C:/dev/algebra/build/symmath_api_test.exe")
set_tests_properties(api_shape PROPERTIES  _BACKTRACE_TRIPLES "C:/dev/algebra/CMakeLists.txt;91;add_test;C:/dev/algebra/CMakeLists.txt;0;")
add_test(usage_scenarios "C:/dev/algebra/build/symmath_usage_test.exe")
set_tests_properties(usage_scenarios PROPERTIES  _BACKTRACE_TRIPLES "C:/dev/algebra/CMakeLists.txt;96;add_test;C:/dev/algebra/CMakeLists.txt;0;")
add_test(api_docs_inventory "C:/dev/Git/usr/bin/bash.exe" "C:/dev/algebra/tools/regen_api_inventory.sh" "--check")
set_tests_properties(api_docs_inventory PROPERTIES  WORKING_DIRECTORY "C:/dev/algebra" _BACKTRACE_TRIPLES "C:/dev/algebra/CMakeLists.txt;101;add_test;C:/dev/algebra/CMakeLists.txt;0;")
add_test(api_docs_prose_gaps "C:/dev/Git/usr/bin/bash.exe" "C:/dev/algebra/tools/regen_api_inventory.sh" "--gaps")
set_tests_properties(api_docs_prose_gaps PROPERTIES  WORKING_DIRECTORY "C:/dev/algebra" _BACKTRACE_TRIPLES "C:/dev/algebra/CMakeLists.txt;103;add_test;C:/dev/algebra/CMakeLists.txt;0;")
add_test(static_analysis_baseline "C:/dev/Git/usr/bin/bash.exe" "C:/dev/algebra/tools/static_analysis.sh")
set_tests_properties(static_analysis_baseline PROPERTIES  WORKING_DIRECTORY "C:/dev/algebra" _BACKTRACE_TRIPLES "C:/dev/algebra/CMakeLists.txt;105;add_test;C:/dev/algebra/CMakeLists.txt;0;")
add_test(physics_example "C:/dev/algebra/build/physics_throw.exe")
set_tests_properties(physics_example PROPERTIES  _BACKTRACE_TRIPLES "C:/dev/algebra/CMakeLists.txt;107;add_test;C:/dev/algebra/CMakeLists.txt;0;")
add_test(api_symbol_coverage "C:/dev/Git/usr/bin/bash.exe" "C:/dev/algebra/tools/api_coverage.sh")
set_tests_properties(api_symbol_coverage PROPERTIES  WORKING_DIRECTORY "C:/dev/algebra" _BACKTRACE_TRIPLES "C:/dev/algebra/CMakeLists.txt;108;add_test;C:/dev/algebra/CMakeLists.txt;0;")
add_test(sanitize_wsl "C:/dev/Git/usr/bin/bash.exe" "C:/dev/algebra/tools/sanitize_wsl.sh")
set_tests_properties(sanitize_wsl PROPERTIES  WORKING_DIRECTORY "C:/dev/algebra" _BACKTRACE_TRIPLES "C:/dev/algebra/CMakeLists.txt;117;add_test;C:/dev/algebra/CMakeLists.txt;0;")
