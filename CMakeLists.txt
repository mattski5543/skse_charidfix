cmake_minimum_required(VERSION 3.26)

set(PROJECT_AUTHOR "portalfl0w")
project(
	CharacterIDFix
	VERSION 1.0.0
	LANGUAGES CXX)

# Test builds keep the release version and add a beta number: "b1" makes
# CharacterIDFix-<version>-b1.zip, and the log says <version>-b1. Empty for a
# release; the version itself only changes for one.
set(CHARIDFIX_BETA "")
if(CHARIDFIX_BETA)
	set(CHARIDFIX_DISPLAY_VERSION "${PROJECT_VERSION}-${CHARIDFIX_BETA}")
else()
	set(CHARIDFIX_DISPLAY_VERSION "${PROJECT_VERSION}")
endif()

if(PROJECT_SOURCE_DIR STREQUAL PROJECT_BINARY_DIR)
	message(FATAL_ERROR "In-source builds are not allowed. Use a preset (cmake --preset vs2026).")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# No paths from the build machine in the DLL: source file names
# (__FILE__, std::source_location) are trimmed to the repository, debug info
# maps the repository to C:\CharacterIDFix, and the DLL names its PDB without
# a folder. Set before CommonLib so its objects get the same. The PDBs (full
# and stripped) still list the object files by their build folder, so a
# release is built from a folder whose path holds no personal names.
if(MSVC)
	file(TO_NATIVE_PATH "${PROJECT_SOURCE_DIR}" CHARIDFIX_NATIVE_DIR)
	add_compile_options(/experimental:deterministic "/d1trimfile:${CHARIDFIX_NATIVE_DIR}\\" "/pathmap:${CHARIDFIX_NATIVE_DIR}=C:\\CharacterIDFix")
	add_link_options(/PDBALTPATH:%_PDB%)
endif()

# ------------------------------------------------------------------------------
# CommonLibSSE-NG (alandtse fork), built from the pinned submodule.
# SE + AE in one DLL via Address Library. VR is off.
# ------------------------------------------------------------------------------
set(ENABLE_SKYRIM_SE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(extern/CommonLibSSE-NG EXCLUDE_FROM_ALL)
# CommonLib only pulls in its add_commonlibsse_plugin() helper on the prebuilt
# path, so include it directly for the source build.
include(extern/CommonLibSSE-NG/cmake/CommonLibSSE.cmake)

# ------------------------------------------------------------------------------
# Plugin
# ------------------------------------------------------------------------------
file(GLOB_RECURSE PLUGIN_SOURCES CONFIGURE_DEPENDS
	"${PROJECT_SOURCE_DIR}/src/*.cpp"
	"${PROJECT_SOURCE_DIR}/src/*.h")

# Generates SKSEPlugin_Version / SKSEPlugin_Query (name, version, author,
# Address Library runtime compatibility) and links CommonLibSSE.
add_commonlibsse_plugin(${PROJECT_NAME}
	AUTHOR "${PROJECT_AUTHOR}"
	SOURCES ${PLUGIN_SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(${PROJECT_NAME} PRIVATE CHARIDFIX_DISPLAY_VERSION="${CHARIDFIX_DISPLAY_VERSION}")
target_precompile_headers(${PROJECT_NAME} PRIVATE "${PROJECT_SOURCE_DIR}/src/PCH.h")

if(MSVC)
	target_compile_options(${PROJECT_NAME} PRIVATE /W4 /utf-8 /Zc:preprocessor /permissive-)
	# Always emit a PDB so crash loggers can name our functions: the full one
	# for debugging, and a stripped one (function names only) to ship.
	target_link_options(${PROJECT_NAME} PRIVATE /DEBUG:FULL "/PDBSTRIPPED:$<TARGET_FILE_DIR:${PROJECT_NAME}>/${PROJECT_NAME}.public.pdb")
endif()

# ------------------------------------------------------------------------------
# Unit tests: the game-free code (src/core) built into a console exe with
# Catch2. Run with: ctest --preset release
# ------------------------------------------------------------------------------
option(CHARIDFIX_TESTS "Build the unit tests" ON)
if(CHARIDFIX_TESTS)
	enable_testing()
	find_package(Catch2 3 CONFIG REQUIRED)
	file(GLOB CORE_SOURCES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/core/*.cpp")
	file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/tests/*.cpp")
	add_executable(CharacterIDFixTests ${TEST_SOURCES} ${CORE_SOURCES})
	target_include_directories(CharacterIDFixTests PRIVATE "${PROJECT_SOURCE_DIR}/src")
	target_link_libraries(CharacterIDFixTests PRIVATE Catch2::Catch2WithMain)
	target_compile_definitions(CharacterIDFixTests PRIVATE CHARIDFIX_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
	if(MSVC)
		target_compile_options(CharacterIDFixTests PRIVATE /W4 /utf-8 /permissive-)
	endif()
	include(Catch)
	catch_discover_tests(CharacterIDFixTests)
endif()

# ------------------------------------------------------------------------------
# Output: dist/<name>-<version>.zip, ready for a mod manager:
#   SKSE/Plugins/CharacterIDFix.dll, .pdb (stripped, so crash loggers can name
#   our functions) and .ini
#   SKSE/Plugins/CharacterIDFix/  the GPL and the bundled libraries' licences,
#   which the GPL asks for with the binary (in their own folder, so they never
#   clash with another mod's LICENSE.txt)
# A Debug build (its DLL needs the debug runtime, which players don't have)
# gets "-debug" on its zip, so it can't pass for a release.
# ------------------------------------------------------------------------------
set(STAGE_DIR "${CMAKE_CURRENT_BINARY_DIR}/package/$<CONFIG>")
set(STAGE_PLUGINS "${STAGE_DIR}/SKSE/Plugins")
set(DIST_ZIP "${PROJECT_SOURCE_DIR}/dist/${PROJECT_NAME}-${CHARIDFIX_DISPLAY_VERSION}$<$<CONFIG:Debug>:-debug>.zip")
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E remove_directory "${STAGE_DIR}"
	COMMAND ${CMAKE_COMMAND} -E make_directory "${STAGE_PLUGINS}/${PROJECT_NAME}" "${PROJECT_SOURCE_DIR}/dist"
	COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:${PROJECT_NAME}> "${STAGE_PLUGINS}/"
	COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE_DIR:${PROJECT_NAME}>/${PROJECT_NAME}.public.pdb" "${STAGE_PLUGINS}/${PROJECT_NAME}.pdb"
	COMMAND ${CMAKE_COMMAND} -E copy "${PROJECT_SOURCE_DIR}/dist-files/${PROJECT_NAME}.ini" "${STAGE_PLUGINS}/"
	COMMAND ${CMAKE_COMMAND} -E copy "${PROJECT_SOURCE_DIR}/LICENSE" "${STAGE_PLUGINS}/${PROJECT_NAME}/LICENSE.txt"
	COMMAND ${CMAKE_COMMAND} -E copy "${PROJECT_SOURCE_DIR}/THIRD_PARTY_NOTICES.txt" "${STAGE_PLUGINS}/${PROJECT_NAME}/"
	COMMENT "Staging ${PROJECT_NAME} package")
# Separate step: WORKING_DIRECTORY must already exist when the step starts.
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E rm -f "${DIST_ZIP}"
	COMMAND ${CMAKE_COMMAND} -E tar cf "${DIST_ZIP}" --format=zip -- SKSE
	WORKING_DIRECTORY "${STAGE_DIR}"
	COMMENT "Packaging ${DIST_ZIP}")
