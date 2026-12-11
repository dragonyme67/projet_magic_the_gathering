cmake_minimum_required(VERSION 3.18)
project(backend CXX)

set(CMAKE_CXX_STANDARD 17)

find_package(Drogon CONFIG REQUIRED)

# nouveau moteur (docs/architecture_moteur.md §11) ; dossier de build distinct de celui du v1
add_subdirectory(../moteur magic_core EXCLUDE_FROM_ALL)

aux_source_directory(controllers CTL_SRC)
aux_source_directory(services SVC_SRC)

add_executable(backend main.cc ${CTL_SRC} ${SVC_SRC})
target_include_directories(backend PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(backend PRIVATE Drogon::Drogon magic_core)
