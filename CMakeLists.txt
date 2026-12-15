cmake_minimum_required (VERSION 3.11)

project ("starword-core" LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 11)

if(MSVC)
  add_compile_options("/utf-8")
endif()

aux_source_directory(src CORE_SOURCES)

add_executable(test-base test/test_base.cc test/my_assert.cc ${CORE_SOURCES})
add_executable(test-text test/test_text.cc test/my_assert.cc ${CORE_SOURCES})
add_executable(test-json test/test_json.cc test/my_assert.cc ${CORE_SOURCES})
add_executable(test-robust test/test_robust.cc test/my_assert.cc ${CORE_SOURCES})
add_executable(stress-text test/stress_text.cc ${CORE_SOURCES})

enable_testing()
add_test(NAME test-base COMMAND test-base CONFIGURATIONS Debug)
add_test(NAME test-text COMMAND test-text CONFIGURATIONS Debug)
add_test(NAME test-json COMMAND test-json CONFIGURATIONS Debug)
add_test(NAME test-robust COMMAND test-robust CONFIGURATIONS Debug)
