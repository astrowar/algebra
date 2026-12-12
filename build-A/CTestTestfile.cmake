# CMake generated Testfile for 
# Source directory: /mnt/c/dev/algebra
# Build directory: /mnt/c/dev/algebra/build-A
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(api_shape "/mnt/c/dev/algebra/build-A/symmath_api_test")
set_tests_properties(api_shape PROPERTIES  _BACKTRACE_TRIPLES "/mnt/c/dev/algebra/CMakeLists.txt;119;add_test;/mnt/c/dev/algebra/CMakeLists.txt;0;")
add_test(usage_scenarios "/mnt/c/dev/algebra/build-A/symmath_usage_test")
set_tests_properties(usage_scenarios PROPERTIES  _BACKTRACE_TRIPLES "/mnt/c/dev/algebra/CMakeLists.txt;123;add_test;/mnt/c/dev/algebra/CMakeLists.txt;0;")
add_test(api_docs_inventory "/usr/bin/bash" "/mnt/c/dev/algebra/tools/regen_api_inventory.sh" "--check")
set_tests_properties(api_docs_inventory PROPERTIES  WORKING_DIRECTORY "/mnt/c/dev/algebra" _BACKTRACE_TRIPLES "/mnt/c/dev/algebra/CMakeLists.txt;128;add_test;/mnt/c/dev/algebra/CMakeLists.txt;0;")
add_test(api_docs_prose_gaps "/usr/bin/bash" "/mnt/c/dev/algebra/tools/regen_api_inventory.sh" "--gaps")
set_tests_properties(api_docs_prose_gaps PROPERTIES  WORKING_DIRECTORY "/mnt/c/dev/algebra" _BACKTRACE_TRIPLES "/mnt/c/dev/algebra/CMakeLists.txt;130;add_test;/mnt/c/dev/algebra/CMakeLists.txt;0;")
add_test(physics_example "/mnt/c/dev/algebra/build-A/physics_throw")
set_tests_properties(physics_example PROPERTIES  _BACKTRACE_TRIPLES "/mnt/c/dev/algebra/CMakeLists.txt;140;add_test;/mnt/c/dev/algebra/CMakeLists.txt;0;")
add_test(api_symbol_coverage "/usr/bin/bash" "/mnt/c/dev/algebra/tools/api_coverage.sh")
set_tests_properties(api_symbol_coverage PROPERTIES  WORKING_DIRECTORY "/mnt/c/dev/algebra" _BACKTRACE_TRIPLES "/mnt/c/dev/algebra/CMakeLists.txt;141;add_test;/mnt/c/dev/algebra/CMakeLists.txt;0;")
