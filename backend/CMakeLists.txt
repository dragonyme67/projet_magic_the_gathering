cmake_minimum_required(VERSION 3.16)
project(backend CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Drogon CONFIG REQUIRED)

add_subdirectory(../moteur moteur EXCLUDE_FROM_ALL)

aux_source_directory(controllers CTL_SRC)
aux_source_directory(services SVC_SRC)

add_executable(backend main.cc ${CTL_SRC} ${SVC_SRC})
target_include_directories(backend PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(backend PRIVATE Drogon::Drogon magic_io)

# Test du JSON de l'API, sans serveur HTTP
enable_testing()
add_executable(test_api test/test_api.cc services/JeuService.cc)
target_include_directories(test_api PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(test_api PRIVATE magic_io)
add_test(NAME api COMMAND test_api)
set_tests_properties(api PROPERTIES ENVIRONMENT "DECKS_DIR=${CMAKE_CURRENT_SOURCE_DIR}/../resources;CARTES_DB=${CMAKE_CURRENT_SOURCE_DIR}/../data/database.sqlite")

add_subdirectory(test)
