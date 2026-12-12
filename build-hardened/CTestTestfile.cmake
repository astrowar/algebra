# CMake generated Testfile for 
# Source directory: C:/dev/algebra
# Build directory: C:/dev/algebra/build-hardened
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(api_shape "C:/dev/algebra/build-hardened/symmath_api_test.exe")
set_tests_properties(api_shape PROPERTIES  _BACKTRACE_TRIPLES "C:/dev/algebra/CMakeLists.txt;69;add_test;C:/dev/algebra/CMakeLists.txt;0;")
add_test(api_docs_inventory "C:/dev/Git/usr/bin/bash.exe" "C:/dev/algebra/tools/regen_api_inventory.sh" "--check")
set_tests_properties(api_docs_inventory PROPERTIES  WORKING_DIRECTORY "C:/dev/algebra" _BACKTRACE_TRIPLES "C:/dev/algebra/CMakeLists.txt;75;add_test;C:/dev/algebra/CMakeLists.txt;0;")
add_test(api_docs_prose_gaps "C:/dev/Git/usr/bin/bash.exe" "C:/dev/algebra/tools/regen_api_inventory.sh" "--gaps")
set_tests_properties(api_docs_prose_gaps PROPERTIES  WORKING_DIRECTORY "C:/dev/algebra" _BACKTRACE_TRIPLES "C:/dev/algebra/CMakeLists.txt;77;add_test;C:/dev/algebra/CMakeLists.txt;0;")
add_test(physics_example "C:/dev/algebra/build-hardened/physics_throw.exe")
set_tests_properties(physics_example PROPERTIES  _BACKTRACE_TRIPLES "C:/dev/algebra/CMakeLists.txt;79;add_test;C:/dev/algebra/CMakeLists.txt;0;")
add_test(api_symbol_coverage "C:/dev/Git/usr/bin/bash.exe" "C:/dev/algebra/tools/api_coverage.sh")
set_tests_properties(api_symbol_coverage PROPERTIES  WORKING_DIRECTORY "C:/dev/algebra" _BACKTRACE_TRIPLES "C:/dev/algebra/CMakeLists.txt;81;add_test;C:/dev/algebra/CMakeLists.txt;0;")
