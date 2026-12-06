cmake_minimum_required(VERSION 3.16)
project(moteur CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra)

# chrppc transforme regles/Regles.chrpp en C++
set(DOSSIER_CHR ${CMAKE_CURRENT_BINARY_DIR}/chr)
add_custom_command(
    OUTPUT ${DOSSIER_CHR}/ReglesARBITRE.cpp ${DOSSIER_CHR}/ReglesARBITRE.hh ${DOSSIER_CHR}/Regles_chr.cpp
    COMMAND ${CMAKE_COMMAND} -E make_directory ${DOSSIER_CHR}
    COMMAND chrppc --output_dir ${DOSSIER_CHR} ${CMAKE_CURRENT_SOURCE_DIR}/regles/Regles.chrpp
    DEPENDS regles/Regles.chrpp regles/Tools.hpp
)

# Le moteur : règles de jeu et arbitre
add_library(magic_core STATIC
    src/ArbitreBasique.cpp
    src/ArbitreChr.cpp
    src/Capacite.cpp
    src/Carte.cpp
    src/Ciblage.cpp
    src/Cout.cpp
    src/Couverture.cpp
    src/Effets.cpp
    src/Etat.cpp
    src/Executeur.cpp
    src/Explicateur.cpp
    src/Game.cpp
    src/Gabarits.cpp
    src/Partie.cpp
    src/Script.cpp
    src/ValidateurDeck.cpp
    regles/Tools.cpp
    ${DOSSIER_CHR}/ReglesARBITRE.cpp
    ${DOSSIER_CHR}/Regles_chr.cpp
)
target_include_directories(magic_core PUBLIC include PRIVATE regles ${DOSSIER_CHR} /usr/local/include/chrpp)

# Chargement des decks (SQLite + JSON)
add_library(magic_io STATIC io/src/DeckRepository.cpp io/src/SauvegardeJson.cpp)
target_include_directories(magic_io PUBLIC io/include /usr/include/jsoncpp)
target_link_libraries(magic_io PUBLIC magic_core sqlite3 jsoncpp)

# Jeu en console
add_executable(console_moteur
    console/main.cpp
    console/Affichage.cpp
    console/Console.cpp
)
target_link_libraries(console_moteur PRIVATE magic_io)


# Rapport : quelles cartes du set le moteur sait-il jouer ?
add_executable(rapport_cartes console/rapport.cpp)
target_link_libraries(rapport_cartes PRIVATE magic_io)

# Tests du moteur, sans serveur : un programme par domaine
# (pas quand le backend inclut ce dossier : ses tests sont les siens)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    enable_testing()
    add_library(test_outils STATIC test/Test.cpp)
    target_link_libraries(test_outils PUBLIC magic_core)

    add_test(NAME rapport COMMAND rapport_cartes --verifier WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/..)

    add_executable(test_sauvegarde test/test_sauvegarde.cpp)
    target_link_libraries(test_sauvegarde PRIVATE test_outils magic_io)
    add_test(NAME sauvegarde COMMAND test_sauvegarde)

    file(GLOB SCENARIOS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/test/scenarios/*.scn)
    add_executable(test_scenarios test/test_scenarios.cpp)
    target_link_libraries(test_scenarios PRIVATE test_outils)
    target_include_directories(test_scenarios PRIVATE regles)
    add_test(NAME scenarios COMMAND test_scenarios ${SCENARIOS})

    foreach(domaine tour terrains mana debug cartes arbitre_chr explication pile cout sorts ciblage choix combat abe capacites kaladesh partie couverture)
        add_executable(test_${domaine} test/test_${domaine}.cpp)
        target_link_libraries(test_${domaine} PRIVATE test_outils)
        target_include_directories(test_${domaine} PRIVATE regles)
        target_compile_definitions(test_${domaine} PRIVATE RACINE_MOTEUR="${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME ${domaine} COMMAND test_${domaine})
    endforeach()

endif()
