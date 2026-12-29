cmake_minimum_required(VERSION 3.20)

# La version n'est écrite qu'ici et dans assets/versions.txt, avec ses notes. L'exécutable, ses propriétés
# Windows et l'interface la reprennent. Le nom de l'application, lui, est dans config/identite.cmake.
project(Application VERSION 3.1.0 DESCRIPTION "Macro clavier configurable" LANGUAGES CXX RC)

# Date de cette version, en secondes depuis 1970 (29 décembre 2026). Inscrite dans l'exécutable à la
# place de l'heure de compilation : les mêmes sources donnent le même fichier, au bit près.
set(RELEASE_DATE 1798502400)

if(NOT WIN32 OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  message(FATAL_ERROR "L'application se compile avec MinGW-w64 (GCC), pour Windows 64 bits.")
endif()

# Compilation d'essai : les données vont dans le dossier donné par MACRO_TEST_DONNEES, jamais dans les
# vrais réglages, et MACRO_TEST_ANIMATIONS joue les animations même si Windows les coupe.
option(APP_ESSAI "Compilation d'essai, à ne pas distribuer" OFF)
if(APP_ESSAI)
  message(WARNING "Compilation d'ESSAI : ne pas distribuer ce fichier.")
endif()

# ---------------------------------------------------------------- identité
include(config/identite.cmake)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS config/identite.cmake)

if(APP_NOM STREQUAL "")
  set(APP_NOM_FR "${APP_LIBELLE_FR}")
  set(APP_NOM_EN "${APP_LIBELLE_EN}")
else()
  set(APP_NOM_FR "${APP_NOM}")
  set(APP_NOM_EN "${APP_NOM}")
endif()
if(APP_FICHIER STREQUAL "")
  if(APP_NOM STREQUAL "")
    set(APP_FICHIER "macro-clavier")
  else()  # « Été indien » devient « Eteindien » : sans accent ni espace
    set(APP_FICHIER "${APP_NOM}")
    foreach(PAIRE é=e è=e ê=e ë=e à=a â=a ä=a î=i ï=i ô=o ö=o ù=u û=u ü=u ç=c
                  É=E È=E Ê=E Ë=E À=A Â=A Ä=A Î=I Ï=I Ô=O Ö=O Ù=U Û=U Ü=U Ç=C)
      string(REPLACE "=" ";" PAIRE "${PAIRE}")
      list(GET PAIRE 0 ACCENT)
      list(GET PAIRE 1 LETTRE)
      string(REPLACE "${ACCENT}" "${LETTRE}" APP_FICHIER "${APP_FICHIER}")
    endforeach()
    string(REGEX REPLACE "[^A-Za-z0-9._-]" "" APP_FICHIER "${APP_FICHIER}")
  endif()
endif()
foreach(TEXTE APP_NOM APP_NOM_FR APP_NOM_EN APP_LIBELLE_FR APP_LIBELLE_EN APP_EDITEUR)
  if("${${TEXTE}}" MATCHES "[\"\\\\<>&%]")
    message(FATAL_ERROR "config/identite.cmake : ${TEXTE} ne doit contenir ni guillemet, ni barre oblique inverse, ni < > & %.")
  endif()
endforeach()
foreach(ID APP_FICHIER APP_ID ${APP_ANCIENS_IDS} ${APP_ANCIENS_FICHIERS})
  set(VALEUR "${${ID}}")
  if(NOT DEFINED ${ID})
    set(VALEUR "${ID}")
  endif()
  if(NOT VALEUR MATCHES "^[A-Za-z0-9][A-Za-z0-9._-]*$")
    message(FATAL_ERROR "config/identite.cmake : « ${VALEUR} » n'est pas un identifiant valable (lettres, chiffres, - _ .).")
  endif()
endforeach()
set(APP_ANCIENS_IDS_CPP "")
foreach(ANCIEN IN LISTS APP_ANCIENS_IDS)
  string(APPEND APP_ANCIENS_IDS_CPP "L\"${ANCIEN}\", ")
endforeach()
string(APPEND APP_ANCIENS_IDS_CPP "nullptr")
# Le nom actuel n'est pas un ancien nom : Windows ne distingue pas les majuscules dans un nom de fichier.
string(TOLOWER "${APP_FICHIER}" FICHIER_ACTUEL)
set(APP_ANCIENS_FICHIERS_CPP "")
foreach(ANCIEN IN LISTS APP_ANCIENS_FICHIERS)
  string(TOLOWER "${ANCIEN}" ANCIEN_FICHIER)
  if(NOT ANCIEN_FICHIER STREQUAL FICHIER_ACTUEL)
    string(APPEND APP_ANCIENS_FICHIERS_CPP "L\"${ANCIEN}.exe\", ")
  endif()
endforeach()
string(APPEND APP_ANCIENS_FICHIERS_CPP "nullptr")

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Release ou Debug" FORCE)
endif()

# L'historique affiché dans l'application doit commencer par la version compilée.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS assets/versions.txt)
file(STRINGS assets/versions.txt RELEASES REGEX "^[0-9]+\\.[0-9]+\\.[0-9]+ ")
list(GET RELEASES 0 LATEST)
if(NOT LATEST MATCHES "^${PROJECT_VERSION} ")
  message(FATAL_ERROR "assets/versions.txt commence par « ${LATEST} », mais le projet est en ${PROJECT_VERSION}. "
                      "Ajoutez les notes de cette version.")
endif()

configure_file(res/version.h.in generated/version.h @ONLY)
configure_file(res/identite.h.in generated/identite.h @ONLY)
configure_file(res/app.manifest.in generated/app.manifest @ONLY)
configure_file(tools/identite.bat.in identite.bat @ONLY NEWLINE_STYLE CRLF)  # pour build.bat et signer.bat

# Trace de la chaîne de compilation, gardée avec l'archive (jamais distribuée) : avec les mêmes outils,
# n'importe qui retrouve le même exécutable au bit près.
execute_process(COMMAND ${CMAKE_LINKER} --version OUTPUT_VARIABLE BINUTILS ERROR_QUIET)
string(REGEX MATCH "^[^\r\n]+" BINUTILS "${BINUTILS}")
execute_process(COMMAND ${CMAKE_CXX_COMPILER} --version OUTPUT_VARIABLE COMPILATEUR ERROR_QUIET)
string(REGEX MATCH "^[^\r\n]+" COMPILATEUR "${COMPILATEUR}")
file(WRITE ${PROJECT_BINARY_DIR}/outils.txt
  "${APP_FICHIER}.exe ${PROJECT_VERSION}\nCompilateur : ${COMPILATEUR}\nBinutils    : ${BINUTILS}\n"
  "CMake       : ${CMAKE_VERSION} (${CMAKE_GENERATOR})\n")

add_executable(application WIN32
  app/main.cpp
  app/App.cpp
  app/Diagnostics.cpp
  app/History.cpp
  app/Integrity.cpp
  app/Settings.cpp
  app/Setup.cpp
  app/Storage.cpp
  app/System.cpp
  app/Tray.cpp
  input/InputThread.cpp
  input/Key.cpp
  input/KeyNames.cpp
  input/MacroEngine.cpp
  ui/Canvas.cpp
  ui/CompactView.cpp
  ui/ConfirmView.cpp
  ui/CreditsView.cpp
  ui/DirectionButton.cpp
  ui/MainView.cpp
  ui/Navigation.cpp
  ui/NoticeView.cpp
  ui/Popup.cpp
  ui/SettingsView.cpp
  ui/ShortcutRow.cpp
  ui/SplashView.cpp
  ui/StatusLine.cpp
  ui/UpdatesView.cpp
  ui/Widgets.cpp
  ui/Window.cpp
  ui/settings/AdvancedPage.cpp
  ui/settings/DiagnosticsPage.cpp
  ui/settings/InterfacePage.cpp
  ui/settings/KeyMap.cpp
  ui/settings/KeyboardPage.cpp
  ui/settings/KeysPage.cpp
  ui/settings/ProfilesPage.cpp
  ui/settings/RemovalPage.cpp
  res/app.rc)

target_compile_features(application PRIVATE cxx_std_17)
set_target_properties(application PROPERTIES CXX_EXTENSIONS OFF OUTPUT_NAME "${APP_FICHIER}")
target_include_directories(application PRIVATE
  $<$<COMPILE_LANGUAGE:CXX>:${PROJECT_SOURCE_DIR}> $<$<COMPILE_LANGUAGE:CXX>:${PROJECT_BINARY_DIR}/generated>)
# windres ne sait pas lire un dossier d'inclusion dont le chemin contient un espace : chemins relatifs.
file(RELATIVE_PATH SOURCES_RC ${PROJECT_BINARY_DIR} ${PROJECT_SOURCE_DIR})
target_compile_options(application PRIVATE
  $<$<COMPILE_LANGUAGE:RC>:-I${SOURCES_RC}> $<$<COMPILE_LANGUAGE:RC>:-Igenerated>)
target_compile_definitions(application PRIVATE
  UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN WINVER=0x0A00 _WIN32_WINNT=0x0A00
  $<$<BOOL:${APP_ESSAI}>:APP_ESSAI>)

# Uniquement des DLL que Windows charge toujours depuis System32 (KnownDLLs). Les autres,
# comme Direct2D, passent par sys::Library (app/System.h).
target_link_libraries(application PRIVATE ole32 shell32 user32 advapi32 uuid)

# Fichiers repris dans les ressources : les modifier recompile l'exécutable.
set(EMBEDDED ${PROJECT_SOURCE_DIR}/LICENCES-TIERCES.txt ${PROJECT_SOURCE_DIR}/assets/versions.txt
  ${PROJECT_SOURCE_DIR}/assets/app.ico ${PROJECT_BINARY_DIR}/generated/app.manifest
  ${PROJECT_BINARY_DIR}/generated/version.h ${PROJECT_BINARY_DIR}/generated/identite.h)
set_source_files_properties(res/app.rc PROPERTIES OBJECT_DEPENDS "${EMBEDDED}")

target_compile_options(application PRIVATE
  $<$<COMPILE_LANGUAGE:CXX>:
    -municode -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections
    -Wall -Wextra -Wshadow -Wformat=2 -Wcast-qual -Wnull-dereference
    -ffile-prefix-map=${PROJECT_SOURCE_DIR}=.>
  # Protections mémoire : contrôle de la pile et des tampons. En Debug, les bornes des conteneurs.
  # -Os : le dessin est fait par Windows, la taille compte plus que la vitesse de ce code.
  $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CONFIG:Release>>:
    -Os -g1 -fstack-protector-strong -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=2>
  $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CONFIG:Debug>>:-O0 -g -D_GLIBCXX_ASSERTIONS>)

target_link_options(application PRIVATE
  -municode -static -Wl,--gc-sections
  # Adresses aléatoires sur 64 bits et données non exécutables.
  -Wl,--dynamicbase,--high-entropy-va,--nxcompat
  # 6.2 est le maximum avec MinGW. À partir de 6.3, Windows exige dans l'exécutable une structure
  # que GCC ne produit pas, et refuse de le lancer (erreur 0xc000007b). Windows 10 et 11 sont
  # déclarés dans res/app.manifest.in. tools/check.cmake vérifie le résultat.
  -Wl,--major-subsystem-version,6,--minor-subsystem-version,2)

# Les symboles de débogage restent dans le dossier de compilation, jamais dans l'exécutable.
if(CMAKE_BUILD_TYPE STREQUAL "Release")
  add_custom_command(TARGET application POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} --only-keep-debug $<TARGET_FILE:application> $<TARGET_FILE:application>.debug
    COMMAND ${CMAKE_COMMAND} -E env SOURCE_DATE_EPOCH=${RELEASE_DATE}
            ${CMAKE_STRIP} --strip-all $<TARGET_FILE:application>
    VERBATIM)
endif()

# Refuse un exécutable que Windows ne saurait pas charger.
add_custom_command(TARGET application POST_BUILD
  COMMAND ${CMAKE_COMMAND} -DEXECUTABLE=$<TARGET_FILE:application> -DOBJDUMP=${CMAKE_OBJDUMP}
          -P ${PROJECT_SOURCE_DIR}/tools/check.cmake
  VERBATIM)

# Dossier à distribuer : l'exécutable, les licences et les sommes SHA-256, sans aucune source.
add_custom_target(dist
  COMMAND ${CMAKE_COMMAND}
    -DEXECUTABLE=$<TARGET_FILE:application> -DSOURCE=${PROJECT_SOURCE_DIR} -DDESTINATION=${PROJECT_SOURCE_DIR}/dist
    -P ${PROJECT_SOURCE_DIR}/tools/dist.cmake
  DEPENDS application
  VERBATIM)
