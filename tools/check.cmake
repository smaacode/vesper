# Vérifie l'en-tête de l'exécutable comme Windows le fait au lancement. Wine ne fait pas ces
# contrôles : sans ce script, une erreur ne se verrait que sur un vrai PC.
# Appelé après chaque compilation par CMakeLists.txt. Messages sans accent, pour la console.

# Entier de `bytes` octets, lu dans le fichier à la position `offset`.
function(read_number name offset bytes)
  math(EXPR position "${offset}")
  file(READ "${EXECUTABLE}" hex OFFSET ${position} LIMIT ${bytes} HEX)
  string(REGEX MATCHALL ".." digits "${hex}")
  list(LENGTH digits count)
  if(NOT count EQUAL bytes)
    message(FATAL_ERROR "${EXECUTABLE} : fichier incomplet.")
  endif()
  list(REVERSE digits)
  string(REPLACE ";" "" hex "${digits}")
  math(EXPR value "0x${hex}")
  set(${name} ${value} PARENT_SCOPE)
endfunction()

read_number(pe 60 4)
read_number(signature "${pe}" 4)
read_number(magic "${pe} + 24" 2)
if(NOT signature EQUAL 17744 OR NOT magic EQUAL 523)  # « PE » et PE32+, en décimal
  message(FATAL_ERROR "${EXECUTABLE} : ce n'est pas un programme Windows 64 bits.")
endif()

# À partir de la version 6.3, Windows exige un « Load Configuration Directory ».
read_number(major "${pe} + 72" 2)
read_number(minor "${pe} + 74" 2)
read_number(load_config "${pe} + 220" 4)
if("${major}.${minor}" VERSION_GREATER_EQUAL 6.3 AND load_config EQUAL 0)
  message(FATAL_ERROR "Windows refuserait de lancer ce fichier (erreur 0xc000007b) : il annonce la version "
                      "${major}.${minor}. Avec MinGW, gardez 6.2 au plus dans CMakeLists.txt.")
endif()

# Adresses aléatoires sur 64 bits et données non exécutables, annoncées dans SECURITE.md.
read_number(flags "${pe} + 94" 2)
math(EXPR protections "${flags} & 0x160")
if(NOT protections EQUAL 352)
  message(FATAL_ERROR "Protections absentes de l'en-tete : ASLR, HIGH_ENTROPY_VA ou NX_COMPAT.")
endif()

# Uniquement des DLL que Windows charge toujours depuis System32. Les autres, comme Direct2D et bcrypt,
# sont chargées depuis System32 au premier besoin. Aucune ne sert au réseau.
execute_process(COMMAND "${OBJDUMP}" -p "${EXECUTABLE}" OUTPUT_VARIABLE headers RESULT_VARIABLE failed ERROR_QUIET)
string(REGEX MATCHALL "DLL Name: [^\r\n]+" imports "${headers}")
if(failed OR NOT imports)
  message(FATAL_ERROR "Les DLL importees n'ont pas pu etre relues avec objdump (${OBJDUMP}).")
endif()
foreach(import IN LISTS imports)
  string(TOUPPER "${import}" import)
  if(NOT import MATCHES "^DLL NAME: (ADVAPI32|KERNEL32|MSVCRT|OLE32|SHELL32|USER32|API-MS-WIN-CRT-[A-Z0-9-]+)\\.DLL$")
    message(FATAL_ERROR "DLL inattendue dans l'executable : ${import}. Passez par sys::Library (app/System.h).")
  endif()
endforeach()
