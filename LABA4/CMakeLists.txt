cmake_minimum_required(VERSION 3.16)

project(lab4_ppois LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Общая библиотека (только заголовочные файлы).
add_library(lab4 INTERFACE)
target_include_directories(lab4 INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_features(lab4 INTERFACE cxx_std_17)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(lab4 INTERFACE -Wall -Wextra -Wpedantic)
endif()

# Консольное приложение с меню.
add_executable(lab4_app
    src/main.cpp
)
target_link_libraries(lab4_app PRIVATE lab4)

# Модульные тесты (собственная минимальная среда, без внешних библиотек).
add_executable(lab4_tests
    tests/test_main.cpp
    tests/test_sorting.cpp
    tests/test_graph.cpp
)
target_link_libraries(lab4_tests PRIVATE lab4)

enable_testing()
add_test(NAME lab4_tests COMMAND lab4_tests)

# Покрытие кода: cmake -DLAB4_ENABLE_COVERAGE=ON ..
option(LAB4_ENABLE_COVERAGE "Собрать тесты с покрытием (gcov)" OFF)
if(LAB4_ENABLE_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(lab4_tests PRIVATE --coverage -O0 -g)
        target_link_options(lab4_tests PRIVATE --coverage)
    else()
        message(WARNING "Покрытие поддерживается только для GCC/Clang")
    endif()
endif()
