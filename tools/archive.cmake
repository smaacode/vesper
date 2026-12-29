# Crée l'archive publiée, à partir du dossier dist (déjà signé si un certificat est utilisé) :
#   archive/<nom>-<version>-win64.zip         contient <nom>-<version>/ et son contenu
#   archive/<nom>-<version>-win64.zip.sha256  empreinte à publier avec l'archive
#   archive/<nom>-<version>-outils.txt        compilateur utilisé, à garder pour soi
#   cmake -DDESTINATION=dist -DNOM=VesperV3-3.0.0 -DSORTIE=archive -P tools/archive.cmake

get_filename_component(DESTINATION "${DESTINATION}" ABSOLUTE)
get_filename_component(SORTIE "${SORTIE}" ABSOLUTE)
if(NOT EXISTS "${DESTINATION}/SHA256SUMS.txt")
  message(FATAL_ERROR "${DESTINATION} est incomplet : lancez d'abord build.bat.")
endif()
set(DOSSIER "${SORTIE}/${NOM}")
file(REMOVE_RECURSE "${DOSSIER}")
file(MAKE_DIRECTORY "${DOSSIER}")
file(GLOB FICHIERS LIST_DIRECTORIES false "${DESTINATION}/*")
foreach(FICHIER IN LISTS FICHIERS)
  file(COPY "${FICHIER}" DESTINATION "${DOSSIER}")
endforeach()
set(ARCHIVE "${SORTIE}/${NOM}-win64.zip")
file(REMOVE "${ARCHIVE}")
execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${ARCHIVE}" --format=zip "${NOM}"
                WORKING_DIRECTORY "${SORTIE}" RESULT_VARIABLE ECHEC)
file(REMOVE_RECURSE "${DOSSIER}")
if(ECHEC)
  message(FATAL_ERROR "L'archive n'a pas pu etre creee.")
endif()
file(SHA256 "${ARCHIVE}" SOMME)
file(WRITE "${ARCHIVE}.sha256" "${SOMME}  ${NOM}-win64.zip\n")
get_filename_component(OUTILS "${DESTINATION}/../build/outils.txt" ABSOLUTE)
if(EXISTS "${OUTILS}")
  configure_file("${OUTILS}" "${SORTIE}/${NOM}-outils.txt" COPYONLY)
endif()
message("Archive : ${ARCHIVE}")
message("SHA-256 : ${SOMME}")
