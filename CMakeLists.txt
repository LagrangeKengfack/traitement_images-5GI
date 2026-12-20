# Projet CMake : permet d'ouvrir le dossier directement dans CLion.
# (Le Makefile fait la même chose pour ceux qui compilent en terminal.)
cmake_minimum_required(VERSION 3.16)
project(traitement_images_5GI C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Tout le code de src/ (tous les lots) forme la bibliothèque "tdi".
file(GLOB_RECURSE TDI_SOURCES CONFIGURE_DEPENDS src/*.c)
add_library(tdi STATIC ${TDI_SOURCES})
target_include_directories(tdi PUBLIC include)
target_compile_options(tdi PRIVATE -Wall -Wextra -pedantic)
target_link_libraries(tdi PUBLIC m)

# Chaque fichier tests/<dossier>/test_*.c devient un exécutable de test.
enable_testing()
file(GLOB_RECURSE TDI_TESTS CONFIGURE_DEPENDS tests/*/test_*.c)
foreach(test_src ${TDI_TESTS})
    file(RELATIVE_PATH rel ${CMAKE_SOURCE_DIR}/tests ${test_src})
    string(REPLACE "/" "_" test_name ${rel})
    string(REGEX REPLACE "\\.c$" "" test_name ${test_name})
    add_executable(${test_name} ${test_src})
    target_include_directories(${test_name} PRIVATE tests)
    target_compile_options(${test_name} PRIVATE -Wall -Wextra -pedantic)
    target_link_libraries(${test_name} PRIVATE tdi)
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
