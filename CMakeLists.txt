# Pour CLion (ou : cmake -B build && cmake --build build && ./build/tests).
# Le Makefile reste utilisable en ligne de commande : make test
cmake_minimum_required(VERSION 3.16)
project(Projet_Graphe_Effrei C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -pedantic)

add_library(graphes src/graphe.c src/chemins.c)
add_executable(tests src/tests.c)
target_link_libraries(tests graphes)
