# ============================================================
# PROJET 09 - CMAKE
# ============================================================
#
# Générer la solution Visual Studio (dans le dossier build) :
#     cmake --preset vs2022
# puis ouvrir build/Projet09.sln, ou compiler en ligne de commande :
#     cmake --build --preset release
#
# Chaque dossier 09_* présent à côté de ce fichier devient un projet.
# Les fichiers sont trouvés tout seuls (GLOB_RECURSE) : ajouter un .h ou un .cpp dans un dossier
# du projet suffit, il apparaît dans le même dossier de l'Explorateur de solutions.

cmake_minimum_required(VERSION 3.21)
project(Projet09 LANGUAGES CXX)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(CheckIPOSupported)
check_ipo_supported(RESULT supported OUTPUT error)



if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
	message(FATAL_ERROR "SFML est fourni en 64 bits uniquement : generer en x64 (cmake --preset vs2022).")
endif()

set(CMAKE_CONFIGURATION_TYPES Debug Release CACHE STRING "" FORCE)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

include(FetchContent)
set(FETCHCONTENT_UPDATES_DISCONNECTED ON CACHE BOOL "" FORCE)
# Statique : pas de DLL à copier à côté de l'exe
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)

FetchContent_Declare(SFML
		GIT_REPOSITORY https://github.com/SFML/SFML.git
		GIT_TAG        3.0.0
		GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(SFML)
include(cmake/Projet09.cmake)
if(MSVC)
	add_compile_options(
			$<$<CONFIG:Release>:/O2>      # Optimisation max vitesse
			$<$<CONFIG:Release>:/arch:AVX2> # Utilise les instructions vectorielles AVX2 (si ton PC n'est pas très ancien)
			$<$<CONFIG:Release>:/fp:fast> # Calculs flottants plus rapides (à éviter si tu as besoin de déterminisme IEEE strict)
	)
	add_compile_options(/MP)
endif()
file(GLOB _projects LIST_DIRECTORIES true "${CMAKE_CURRENT_SOURCE_DIR}/09_*")
foreach(_project IN LISTS _projects)
	if(IS_DIRECTORY "${_project}" AND EXISTS "${_project}/CMakeLists.txt")
		add_subdirectory("${_project}")
		get_filename_component(_name "${_project}" NAME)
		if(TARGET ${_name} AND supported)
			set_property(TARGET ${_name} PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
		endif()
		if(NOT _startup)
			set(_startup ${_name}) # Le premier projet est celui que F5 lance
		endif()
	endif()
endforeach()

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT ${_startup})