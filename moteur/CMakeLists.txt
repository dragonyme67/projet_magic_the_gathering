cmake_minimum_required(VERSION 3.16)
project(moteur CXX)

set(CMAKE_CXX_STANDARD 17)

set(DOSSIER_CHR ${CMAKE_CURRENT_BINARY_DIR}/chr)
add_custom_command(
        OUTPUT ${DOSSIER_CHR}/ReglesARBITRE.cpp ${DOSSIER_CHR}/ReglesARBITRE.hh ${DOSSIER_CHR}/ReglesREACTIONS.cpp ${DOSSIER_CHR}/ReglesREACTIONS.hh ${DOSSIER_CHR}/Regles_chr.cpp ${DOSSIER_CHR}/ReglesEFFETS.cpp ${DOSSIER_CHR}/ReglesEFFETS.hh ${DOSSIER_CHR}/ReglesSUITES.cpp ${DOSSIER_CHR}/ReglesSUITES.hh
    COMMAND ${CMAKE_COMMAND} -E make_directory ${DOSSIER_CHR}
    COMMAND chrppc --output_dir ${DOSSIER_CHR} ${CMAKE_CURRENT_SOURCE_DIR}/regles/Regles.chrpp
    DEPENDS regles/Regles.chrpp regles/Tools.hpp
)

add_library(magic_core STATIC
    src/ArbitreBasique.cpp
    src/ArbitreChr.cpp
    src/Capacite.cpp
    src/Carte.cpp
    src/Ciblage.cpp
    src/Cout.cpp
    src/Couverture.cpp
    src/Operation.cpp
    src/Etat.cpp
    src/Executeur.cpp
    src/Explicateur.cpp
    src/Game.cpp
    src/Jetons.cpp
    src/Libelles.cpp
    src/Partie.cpp
    src/Script.cpp
    src/ValidateurDeck.cpp
    regles/Tools.cpp
    ${DOSSIER_CHR}/ReglesARBITRE.cpp
    ${DOSSIER_CHR}/ReglesREACTIONS.cpp
    ${DOSSIER_CHR}/Regles_chr.cpp
    ${DOSSIER_CHR}/ReglesEFFETS.cpp
    ${DOSSIER_CHR}/ReglesSUITES.cpp
)
target_include_directories(magic_core PUBLIC include PRIVATE regles ${DOSSIER_CHR} /usr/local/include/chrpp)

add_library(magic_io STATIC io/src/DeckRepository.cpp io/src/SauvegardeJson.cpp)
target_include_directories(magic_io PUBLIC io/include /usr/include/jsoncpp)
target_link_libraries(magic_io PUBLIC magic_core sqlite3 jsoncpp)

add_executable(console_moteur console/main.cpp console/Affichage.cpp console/Console.cpp)
target_link_libraries(console_moteur PRIVATE magic_io)

add_executable(rapport_cartes console/rapport.cpp)
target_link_libraries(rapport_cartes PRIVATE magic_io)

enable_testing()
add_executable(test_parseur test/test_parseur.cpp)
target_link_libraries(test_parseur PRIVATE magic_core)
add_test(NAME parseur COMMAND test_parseur)

add_executable(test_mana_manquant test/test_mana_manquant.cpp)
target_link_libraries(test_mana_manquant PRIVATE magic_core)
add_test(NAME mana_manquant COMMAND test_mana_manquant)

add_executable(test_jetons test/test_jetons.cpp)
target_link_libraries(test_jetons PRIVATE magic_core)
add_test(NAME jetons COMMAND test_jetons)
