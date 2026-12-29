# Tests, séparés de l'application : rien d'ici n'entre dans l'exécutable distribué.
#
#   Windows : build.bat /test
#   Linux   : cmake -S tests -B build/tests && cmake --build build/tests && build/tests/logique
#             Sous Linux, les détecteurs d'erreurs mémoire sont actifs. Avec Clang, « hasard »
#             essaie des fichiers de réglages au hasard : build/tests/hasard -max_total_time=60
cmake_minimum_required(VERSION 3.20)
project(ApplicationTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(LOGIC ${ROOT}/app/Settings.cpp ${ROOT}/app/History.cpp ${ROOT}/input/Key.cpp)
include_directories(${ROOT})
add_compile_options(-Wall -Wextra -g -O1)
add_compile_definitions(_GLIBCXX_ASSERTIONS)

# L'historique des versions doit commencer par la version déclarée dans CMakeLists.txt.
file(STRINGS ${ROOT}/CMakeLists.txt VERSION_LINE REGEX "^project\\([A-Za-z]+ VERSION")
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" VERSION "${VERSION_LINE}")

add_executable(logique LogicTests.cpp ${LOGIC})
target_compile_definitions(logique PRIVATE
  VERSIONS_FILE="${CMAKE_CURRENT_SOURCE_DIR}/../assets/versions.txt" APP_VERSION="${VERSION}")
enable_testing()
add_test(NAME logique COMMAND logique)

if(WIN32)
  target_link_options(logique PRIVATE -static)
  # Moteur de macro, avec un Windows simulé qui accepte ou refuse les touches.
  add_executable(moteur EngineTests.cpp)
  target_compile_definitions(moteur PRIVATE
    UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN WINVER=0x0A00 _WIN32_WINNT=0x0A00)
  target_link_options(moteur PRIVATE -static)
  target_link_libraries(moteur PRIVATE ole32 shell32 user32 uuid)
  add_test(NAME moteur COMMAND moteur)
  # Dossier de données, sous un identifiant de test et dans un dossier temporaire : jamais les vrais réglages.
  set(APP_NOM "")
  set(APP_NOM_FR "Macro clavier")
  set(APP_NOM_EN "Keyboard macro")
  set(APP_FICHIER "macro-clavier")
  set(APP_ANCIENS_FICHIERS_CPP "nullptr")
  set(APP_LIBELLE_FR "Macro clavier")
  set(APP_LIBELLE_EN "Keyboard macro")
  set(APP_ID "test-macro")
  set(APP_ANCIENS_IDS_CPP "L\"ancien-test\", nullptr")
  set(APP_EDITEUR "test")
  configure_file(${ROOT}/res/identite.h.in generated/identite.h @ONLY)
  add_executable(stockage StorageTests.cpp ${ROOT}/app/Storage.cpp)
  target_include_directories(stockage PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)
  target_compile_definitions(stockage PRIVATE
    APP_ESSAI UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN WINVER=0x0A00 _WIN32_WINNT=0x0A00)
  target_link_options(stockage PRIVATE -static)
  target_link_libraries(stockage PRIVATE ole32 shell32 user32 uuid)
  add_test(NAME stockage COMMAND stockage)

  # Fenêtre témoin : affiche les touches qu'un jeu recevrait.
  add_executable(temoin WIN32 Temoin.cpp)
  target_compile_definitions(temoin PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
  target_compile_options(temoin PRIVATE -municode)
  target_link_options(temoin PRIVATE -municode -static)
  target_link_libraries(temoin PRIVATE shell32 user32 gdi32)
else()
  set(CHECKS -fsanitize=address,undefined -fno-sanitize-recover=all)
  target_compile_options(logique PRIVATE ${CHECKS})
  target_link_options(logique PRIVATE ${CHECKS})
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_executable(hasard FuzzSettings.cpp ${LOGIC})
    target_compile_options(hasard PRIVATE ${CHECKS} -fsanitize=fuzzer)
    target_link_options(hasard PRIVATE ${CHECKS} -fsanitize=fuzzer)
  endif()
endif()
