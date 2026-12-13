# Pour CLion (ou : cmake -B build && cmake --build build && ./build/tests).
# Le Makefile reste utilisable en ligne de commande : make test
cmake_minimum_required(VERSION 3.16)
project(Projet_Graphe_Effrei C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

# chemins.c utilise encore l'ancienne representation : adaptation a faire ensemble.
add_library(graphes src/graphe.c src/donnees.c
        src/accessibilite.c
        src/accessibilite.h)
add_executable(novapolis src/main.c)
target_link_libraries(novapolis graphes)

include(CTest)
if(BUILD_TESTING)
    add_executable(tests src/tests.c)
    target_link_libraries(tests graphes)
    add_test(NAME graphes_tests COMMAND tests)
    set_tests_properties(graphes_tests PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME novapolis_sites COMMAND novapolis "${CMAKE_CURRENT_SOURCE_DIR}/data/petitGraphe/sites.csv")
    set_tests_properties(novapolis_sites PROPERTIES PASS_REGULAR_EXPRESSION "Sites charges : 9")
    add_test(NAME novapolis_csv_invalide COMMAND novapolis "${CMAKE_CURRENT_SOURCE_DIR}/data/tests/sites_doublon.csv")
    set_tests_properties(novapolis_csv_invalide PROPERTIES WILL_FAIL TRUE)
    add_test(NAME novapolis_aide COMMAND novapolis --help)
    set_tests_properties(novapolis_aide PROPERTIES PASS_REGULAR_EXPRESSION "Usage")
    add_test(NAME novapolis_reseaux COMMAND novapolis
        "${CMAKE_CURRENT_SOURCE_DIR}/data/petitGraphe/sites.csv"
        "${CMAKE_CURRENT_SOURCE_DIR}/data/petitGraphe/routes.csv"
        "${CMAKE_CURRENT_SOURCE_DIR}/data/petitGraphe/fibre.csv")
    set_tests_properties(novapolis_reseaux PROPERTIES PASS_REGULAR_EXPRESSION "Fibres chargees : 10")
    add_test(NAME novapolis_diagnostic COMMAND novapolis
        "${CMAKE_CURRENT_SOURCE_DIR}/data/petitGraphe/sites.csv"
        "${CMAKE_CURRENT_SOURCE_DIR}/data/petitGraphe/routes.csv"
        "${CMAKE_CURRENT_SOURCE_DIR}/data/petitGraphe/fibre.csv")
    set_tests_properties(novapolis_diagnostic PROPERTIES
        PASS_REGULAR_EXPRESSION "Sites non atteignables depuis les casernes : 1")
    add_test(NAME novapolis_reseaux_vides COMMAND novapolis
        "${CMAKE_CURRENT_SOURCE_DIR}/data/tests/sites_vide.csv"
        "${CMAKE_CURRENT_SOURCE_DIR}/data/tests/routes_vide.csv"
        "${CMAKE_CURRENT_SOURCE_DIR}/data/tests/fibres_vide.csv")
    set_tests_properties(novapolis_reseaux_vides PROPERTIES
        PASS_REGULAR_EXPRESSION "Sites non atteignables depuis les casernes : 0")
    add_test(NAME novapolis_fibre_invalide COMMAND novapolis
        "${CMAKE_CURRENT_SOURCE_DIR}/data/petitGraphe/sites.csv"
        "${CMAKE_CURRENT_SOURCE_DIR}/data/petitGraphe/routes.csv"
        "${CMAKE_CURRENT_SOURCE_DIR}/data/tests/fibres_doublon.csv")
    set_tests_properties(novapolis_fibre_invalide PROPERTIES WILL_FAIL TRUE)
endif()
