# Prépare le dossier dist : rien d'autre que ce qui est remis au public, sans source ni symbole.
# Appelé par la cible « dist » de CMakeLists.txt, donc par build.bat.

file(REMOVE_RECURSE "${DESTINATION}")
file(MAKE_DIRECTORY "${DESTINATION}")
foreach(FILE "${EXECUTABLE}" "${SOURCE}/LICENSE.txt" "${SOURCE}/LICENCES-TIERCES.txt")
  file(COPY "${FILE}" DESTINATION "${DESTINATION}")
endforeach()
include("${SOURCE}/tools/sums.cmake")
