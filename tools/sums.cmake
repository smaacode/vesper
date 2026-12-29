# Écrit SHA256SUMS.txt : l'empreinte de chaque fichier distribué. À refaire après une signature,
# qui modifie l'exécutable.
#   cmake -DDESTINATION=dist -P tools/sums.cmake

get_filename_component(DESTINATION "${DESTINATION}" ABSOLUTE)
file(GLOB FILES LIST_DIRECTORIES false "${DESTINATION}/*")
set(SUMS "")
foreach(FILE IN LISTS FILES)
  get_filename_component(NAME "${FILE}" NAME)
  if(NOT NAME STREQUAL "SHA256SUMS.txt")
    file(SHA256 "${FILE}" SUM)
    string(APPEND SUMS "${SUM}  ${NAME}\n")
  endif()
endforeach()
file(WRITE "${DESTINATION}/SHA256SUMS.txt" "${SUMS}")
message("${SUMS}")
