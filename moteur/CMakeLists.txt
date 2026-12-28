cmake_minimum_required(VERSION 3.18)
project(moteur CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(DOSSIER_REGLES ${CMAKE_CURRENT_BINARY_DIR}/regles)
set(DOSSIER_CHRPP /usr/local/include/chrpp)
file(MAKE_DIRECTORY ${DOSSIER_REGLES})

# règles générales (regles/) et règles d'édition (editions/<édition>/regles/), recollées dans l'ordre
# de leur numéro de fichier, où qu'elles soient : l'ordre est la priorité des règles
file(GLOB FICHIERS_TROUVES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/regles/*.chrpp ${CMAKE_CURRENT_SOURCE_DIR}/editions/*/regles/*.chrpp)
set(CLES_REGLES)
foreach(fichier ${FICHIERS_TROUVES})
    get_filename_component(nom ${fichier} NAME)
    list(APPEND CLES_REGLES "${nom}|${fichier}")
endforeach()
list(SORT CLES_REGLES)
set(FICHIERS_REGLES)
foreach(cle ${CLES_REGLES})
    string(REGEX REPLACE "^[^|]*\\|" "" fichier "${cle}")
    list(APPEND FICHIERS_REGLES ${fichier})
endforeach()
add_custom_command(
    OUTPUT ${DOSSIER_REGLES}/Regles.chrpp
    COMMAND ${CMAKE_COMMAND} -E cat ${FICHIERS_REGLES} > ${DOSSIER_REGLES}/Regles.chrpp
    DEPENDS ${FICHIERS_REGLES}
)
add_custom_command(
    OUTPUT ${DOSSIER_REGLES}/ReglesREGLES.hh ${DOSSIER_REGLES}/ReglesREGLES.cpp ${DOSSIER_REGLES}/Regles_chr.cpp
    COMMAND chrppc --trace --output_dir ${DOSSIER_REGLES} ${DOSSIER_REGLES}/Regles.chrpp
    DEPENDS ${DOSSIER_REGLES}/Regles.chrpp
)

add_library(magic_core STATIC
    actions/Abandonner.cpp
    actions/ActiverMana.cpp
    actions/ActiverCapacite.cpp
    actions/Choisir.cpp
    actions/DebutDePartie.cpp
    actions/DeclarerAttaquants.cpp
    actions/DeclarerBloqueurs.cpp
    actions/JouerTerrain.cpp
    actions/LancerSort.cpp
    actions/PasserPriorite.cpp
    actions/Piloter.cpp
    actions/RepartirDegats.cpp
    actions/TesterCible.cpp
    cartes/CapaciteMana.cpp
    cartes/CapaciteStatique.cpp
    cartes/Equipage.cpp
    cartes/Remplacement.cpp
    cartes/CapaciteActivee.cpp
    cartes/CapaciteDeclenchee.cpp
    cartes/CapaciteLoyaute.cpp
    cartes/Chargement.cpp
    cartes/Jetons.cpp
    cartes/Cout.cpp
    cartes/LectureCapacites.cpp
    cartes/LectureCibles.cpp
    cartes/LectureCouts.cpp
    cartes/LectureActions.cpp
    cartes/LectureEffets.cpp
    editions/kaladesh/TextesPropres.cpp
    cartes/Traduction.cpp
    etat/Etat.cpp
    journal/Journal.cpp
    partie/Hasard.cpp
    partie/MiseEnPlace.cpp
    partie/Partie.cpp
    store/Enregistreur.cpp
    store/Projection.cpp
    store/Relecture.cpp
    textes/Explication.cpp
    textes/NomsDesCodes.cpp
    textes/TextesDesEvenements.cpp
    textes/TextesDesFaits.cpp
    textes/TextesDesRefus.cpp
    ${DOSSIER_REGLES}/ReglesREGLES.cpp
    ${DOSSIER_REGLES}/Regles_chr.cpp
)
target_include_directories(magic_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} /usr/include/jsoncpp PRIVATE ${DOSSIER_REGLES} ${DOSSIER_CHRPP})
target_link_libraries(magic_core PUBLIC sqlite3 jsoncpp)
# sans lui, les instructions ajoutées par chrppc --trace sont vides
target_compile_definitions(magic_core PUBLIC ENABLE_TRACE)

enable_testing()
foreach(theme actions_d_etat aller_retour attaque capacites_activees blocage caracteristiques chargement choix cibles couts declencheurs degats degats_de_combat deplacements auras effets effets_continus energie equipements fabrication hasard jetons journal lecture mana partie partie_complete planeswalkers priorite remplacements resolution secoureur_aerien sorts store terrains textes tour traces vehicules)
    add_executable(test_${theme} test/test_${theme}.cpp test/Test.cpp)
    target_include_directories(test_${theme} PRIVATE ${DOSSIER_REGLES} ${DOSSIER_CHRPP})
    target_link_libraries(test_${theme} PRIVATE magic_core)
    add_test(NAME ${theme} COMMAND test_${theme} WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/..)
endforeach()

# tests d'une édition : editions/<édition>/test/test_<thème>.cpp
file(GLOB TESTS_D_EDITION CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/editions/*/test/test_*.cpp)
foreach(fichier ${TESTS_D_EDITION})
    get_filename_component(nom ${fichier} NAME_WE)
    add_executable(${nom} ${fichier} test/Test.cpp)
    target_include_directories(${nom} PRIVATE ${DOSSIER_REGLES} ${DOSSIER_CHRPP})
    target_link_libraries(${nom} PRIVATE magic_core)
    string(REGEX REPLACE "^test_" "" theme ${nom})
    add_test(NAME ${theme} COMMAND ${nom} WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/..)
endforeach()

# sans chemin d'inclusion CHR++
add_executable(test_entetes test/test_entetes.cpp)
target_link_libraries(test_entetes PRIVATE magic_core)
add_test(NAME entetes COMMAND test_entetes)
