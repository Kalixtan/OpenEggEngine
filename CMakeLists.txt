cmake_minimum_required(VERSION 3.16)

# PSn00bSDK's MIPS `as` can precede host binutils in PATH. Seed GCC's host
# tool search before CMake tests the compiler; explicit cross toolchains keep
# their configured assembler.
find_program(OPENEGG_PATH_ASSEMBLER NAMES as)
set(OPENEGG_MIPS_ASSEMBLER_IN_PATH OFF)
if(OPENEGG_PATH_ASSEMBLER MATCHES "mipsel-none-elf/bin/as$")
  set(OPENEGG_MIPS_ASSEMBLER_IN_PATH ON)
endif()
if(OPENEGG_MIPS_ASSEMBLER_IN_PATH AND
   (NOT DEFINED CMAKE_SYSTEM_NAME OR CMAKE_SYSTEM_NAME STREQUAL "Linux") AND
   NOT DEFINED CMAKE_TOOLCHAIN_FILE AND
   NOT DEFINED CMAKE_C_COMPILER AND
   NOT DEFINED CMAKE_CXX_COMPILER AND
   NOT DEFINED ENV{CC} AND
   NOT DEFINED ENV{CXX})
  set(CMAKE_C_FLAGS_INIT "${CMAKE_C_FLAGS_INIT} -B/usr/bin/")
  set(CMAKE_CXX_FLAGS_INIT "${CMAKE_CXX_FLAGS_INIT} -B/usr/bin/")
  set(CMAKE_EXE_LINKER_FLAGS_INIT "${CMAKE_EXE_LINKER_FLAGS_INIT} -B/usr/bin/")
endif()
unset(OPENEGG_PATH_ASSEMBLER CACHE)

project(OpenEgg VERSION 0.1.0 LANGUAGES C CXX)

# Keep existing native x86-64 Linux build trees on the same host tools.
if(OPENEGG_MIPS_ASSEMBLER_IN_PATH AND
   CMAKE_SYSTEM_NAME STREQUAL "Linux" AND
   CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  execute_process(
    COMMAND "${CMAKE_CXX_COMPILER}" -dumpmachine
    RESULT_VARIABLE OPENEGG_COMPILER_TARGET_STATUS
    OUTPUT_VARIABLE OPENEGG_COMPILER_TARGET
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
  )
  if(OPENEGG_COMPILER_TARGET_STATUS EQUAL 0 AND
     OPENEGG_COMPILER_TARGET MATCHES "^x86_64.*-linux-gnu$")
    if(NOT CMAKE_CXX_FLAGS MATCHES "(^| )-B/usr/bin(/| )")
      add_compile_options("-B/usr/bin/")
    endif()
    if(NOT CMAKE_EXE_LINKER_FLAGS MATCHES "(^| )-B/usr/bin(/| )")
      add_link_options("-B/usr/bin/")
    endif()
  endif()
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/utf-8)
endif()
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

set(GE3_PLATFORM_FRONTEND_SOURCE "src/platform/sdl_frontend.cpp" CACHE FILEPATH
    "PlatformFrontend implementation that provides the executable's host services")
get_filename_component(GE3_PLATFORM_FRONTEND_SOURCE_ABS
  "${GE3_PLATFORM_FRONTEND_SOURCE}" REALPATH BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
get_filename_component(GE3_SDL_FRONTEND_SOURCE_ABS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/sdl_frontend.cpp" REALPATH)
set(GE3_USE_SDL_FRONTEND OFF)
if(GE3_PLATFORM_FRONTEND_SOURCE_ABS STREQUAL GE3_SDL_FRONTEND_SOURCE_ABS)
  set(GE3_USE_SDL_FRONTEND ON)
endif()

if(WIN32)
  # Use package-manager configs on Windows.
  if(GE3_USE_SDL_FRONTEND)
    find_package(SDL2 CONFIG REQUIRED)
    if(TARGET SDL2::SDL2)
      set(GE3_SDL2_TARGET SDL2::SDL2)
    elseif(TARGET SDL2::SDL2-static)
      set(GE3_SDL2_TARGET SDL2::SDL2-static)
    else()
      message(FATAL_ERROR "SDL2 config package must export SDL2::SDL2 or SDL2::SDL2-static")
    endif()
  endif()
  find_package(GLEW CONFIG REQUIRED)
  set(GE3_GLEW_TARGET GLEW::GLEW)
else()
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(LIBSECRET QUIET IMPORTED_TARGET libsecret-1)
  if(GE3_USE_SDL_FRONTEND)
    pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
  endif()
  pkg_check_modules(GLEW REQUIRED IMPORTED_TARGET glew)
  set(GE3_GLEW_TARGET PkgConfig::GLEW)
endif()
add_subdirectory(vendor/freetype-2.4.4)
set(GE3_FREETYPE_TARGET opengg_freetype)
find_package(OpenGL REQUIRED)
if(WIN32)
  find_package(CURL REQUIRED)
else()
  pkg_check_modules(CURL REQUIRED IMPORTED_TARGET libcurl)
endif()
# Prefer static zlib where available.
set(ZLIB_USE_STATIC_LIBS ON)
find_package(ZLIB REQUIRED)
find_package(PNG REQUIRED)
find_package(Threads REQUIRED)
set(GE3_ZLIB_TARGET ZLIB::ZLIB)
if(UNIX AND NOT APPLE)
  # Some CMake modules ignore the static preference; find libz.a directly.
  find_file(GE3_STATIC_ZLIB_ARCHIVE NAMES libz.a
    PATHS ${CMAKE_CXX_IMPLICIT_LINK_DIRECTORIES} /usr/lib /usr/local/lib
    PATH_SUFFIXES ${CMAKE_LIBRARY_ARCHITECTURE})
  if(GE3_STATIC_ZLIB_ARCHIVE)
    add_library(ge3_static_zlib STATIC IMPORTED GLOBAL)
    set_target_properties(ge3_static_zlib PROPERTIES
      IMPORTED_LOCATION "${GE3_STATIC_ZLIB_ARCHIVE}"
      INTERFACE_INCLUDE_DIRECTORIES "${ZLIB_INCLUDE_DIRS}")
    set(GE3_ZLIB_TARGET ge3_static_zlib)
  endif()
endif()

# --- GameMonkey Script VM ---
set(GM_SRC_DIR ${CMAKE_SOURCE_DIR}/vendor/gmscript/gmsrc/src/gm)
if(WIN32)
  set(GE3_GMSCRIPT_PLATFORM_DIR ${CMAKE_CURRENT_SOURCE_DIR}/vendor/gmscript_platform/windows)
else()
  set(GE3_GMSCRIPT_PLATFORM_DIR ${CMAKE_CURRENT_SOURCE_DIR}/vendor/gmscript_platform)
endif()
file(GLOB GM_SOURCES ${GM_SRC_DIR}/*.cpp)
list(REMOVE_ITEM GM_SOURCES ${GM_SRC_DIR}/gmDebugger.cpp) # needs a net-debugger frontend we don't have

add_library(gmscript STATIC ${GM_SOURCES})
target_sources(gmscript PRIVATE
  ${CMAKE_SOURCE_DIR}/vendor/gmscript/gmsrc/src/binds/gmHelpers.cpp
  ${CMAKE_SOURCE_DIR}/vendor/gmscript/gmsrc/src/binds/gmMathLib.cpp
  ${CMAKE_SOURCE_DIR}/vendor/gmscript/gmsrc/src/binds/gmStringLib.cpp
)
# Put the platform config first so gmConfig.h finds it.
target_include_directories(gmscript BEFORE PUBLIC
  ${GE3_GMSCRIPT_PLATFORM_DIR}
  ${GM_SRC_DIR}
  ${CMAKE_SOURCE_DIR}/vendor/gmscript/gmsrc/src/binds
)
# The Windows scanner uses CRT isatty/fileno replacements.
if(WIN32)
  target_compile_definitions(gmscript PRIVATE YY_NO_UNISTD_H)
endif()
# gmConfig_p.h derives GM_DEBUG_BUILD from NDEBUG.

# --- vendored Box2D v2.4.1 (classic C++ API) ---
# Disable optional testbed, unit-test, and documentation targets.
set(BOX2D_BUILD_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(BOX2D_BUILD_TESTBED OFF CACHE BOOL "" FORCE)
set(BOX2D_BUILD_DOCS OFF CACHE BOOL "" FORCE)
add_subdirectory(vendor/box2d)

# --- vendored TinyXML2 and RapidJSON parser dependencies ---
add_library(tinyxml2 STATIC vendor/tinyxml2/tinyxml2.cpp)
target_include_directories(tinyxml2 PUBLIC vendor/tinyxml2)

# --- platform-independent game/runtime and OpenGL backend ---
add_library(OpenEgg_backend STATIC
  src/core/credential_store.cpp
  src/platform/headless_harness.cpp
  src/core/gm_vm.cpp
  src/core/script_reflection.cpp
  src/core/strict_calls.cpp
  src/core/save_data.cpp
  src/core/system_config.cpp
  src/core/network_client.cpp
  src/core/gamemonkey_json.cpp
  src/core/network_level_data.cpp
  src/core/network_translation.cpp
  src/core/sha1.cpp
  src/core/file_helper.cpp
  src/core/psarc_archive.cpp
  src/core/process_manager.cpp
  src/render/screenshot_png.cpp
  src/render/renderer.cpp
  src/render/shader.cpp
  src/render/texture.cpp
  src/render/bitmap_font.cpp
  src/render/draw_list.cpp
  src/render/draw_context.cpp
  src/render/fsa_bci.cpp
  src/ported_native/ground_renderer.cpp
  src/ported_native/player_renderer.cpp
  src/ported_native/save_data_completion.cpp
  src/bindings/gamemonkeyscript_bindings.cpp
  src/bindings/gamesystem_bindings.cpp
  src/bindings/sequencer_bindings.cpp
  src/bindings/process_handle_bindings.cpp
  src/bindings/pulseperc_bindings.cpp
  src/bindings/lfo_bindings.cpp
  src/bindings/savedata_bindings.cpp
  src/bindings/stringhelper_bindings.cpp
  src/bindings/video_bindings.cpp
  src/bindings/video_draw_buffer_bindings.cpp
  src/bindings/shape_bindings.cpp
  src/bindings/colour_bindings.cpp
  src/bindings/entity_handle.cpp
  src/bindings/entity_bindings.cpp
  src/bindings/animation_bindings.cpp
  src/bindings/input_bindings.cpp
  src/bindings/vector2d_bindings.cpp
  src/bindings/printinfo_bindings.cpp
  src/bindings/online_coordinator_bindings.cpp
  src/bindings/watermelon_bindings.cpp
  src/bindings/videohelper_bindings.cpp
  src/bindings/audio_bindings.cpp
  src/bindings/mathutil_bindings.cpp
  src/bindings/math_bindings.cpp
  src/bindings/texture_bindings.cpp
  src/bindings/envelope_bindings.cpp
  src/bindings/constants_bindings.cpp
  src/bindings/system_bindings.cpp
  src/bindings/physics_bindings.cpp
  src/bindings/matrix4_bindings.cpp
  src/bindings/physics_body_bindings.cpp
  src/bindings/physics_joint_bindings.cpp
  src/bindings/physics_global_bindings.cpp
  src/bindings/script_compat_bindings.cpp
  src/core/physics_world.cpp
  src/core/localization.cpp
)

target_include_directories(OpenEgg_backend PUBLIC
  src
  vendor/stb
  vendor/gmscript/gmsrc/src/binds # header-only gmCall.h, no binds/*.cpp compiled
  vendor/box2d/include
  vendor/rapidjson/include
)
if(WIN32)
  # Avoid Windows min/max macros and excess SDK declarations.
  target_compile_definitions(OpenEgg_backend PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

target_link_libraries(OpenEgg_backend PUBLIC
  gmscript
  box2d
  tinyxml2
  ${GE3_GLEW_TARGET}
  ${GE3_FREETYPE_TARGET}
  OpenGL::GL
  ${GE3_ZLIB_TARGET}
  PNG::PNG
  Threads::Threads
)

if(WIN32)
  target_link_libraries(OpenEgg_backend PUBLIC CURL::libcurl advapi32 shell32)
  target_compile_definitions(OpenEgg_backend PRIVATE OPENEGG_HAS_CURL=1)
else()
  target_link_libraries(OpenEgg_backend PUBLIC PkgConfig::CURL)
  target_compile_definitions(OpenEgg_backend PRIVATE OPENEGG_HAS_CURL=1)
  if(TARGET PkgConfig::LIBSECRET)
    target_link_libraries(OpenEgg_backend PUBLIC PkgConfig::LIBSECRET)
    target_compile_definitions(OpenEgg_backend PRIVATE OPENEGG_HAS_LIBSECRET=1)
  endif()
endif()

if(NOT WIN32)
  target_compile_options(OpenEgg_backend PRIVATE ${GLEW_CFLAGS_OTHER})
endif()

# --- native host frontend and executable bootstrap ---
# The frontend can be replaced independently of the runtime.
add_library(OpenEgg_frontend STATIC ${GE3_PLATFORM_FRONTEND_SOURCE})
target_include_directories(OpenEgg_frontend PRIVATE src)
if(GE3_USE_SDL_FRONTEND)
  if(WIN32)
    # Use main.cpp's entry point, not SDL2main.
    target_compile_definitions(OpenEgg_frontend PRIVATE SDL_MAIN_HANDLED)
    target_link_libraries(OpenEgg_frontend PRIVATE ${GE3_SDL2_TARGET} ${GE3_FREETYPE_TARGET})
  else()
    target_link_libraries(OpenEgg_frontend PRIVATE PkgConfig::SDL2 ${GE3_FREETYPE_TARGET})
  endif()
endif()

add_executable(OpenEgg src/platform/main.cpp)
target_link_libraries(OpenEgg PRIVATE OpenEgg_frontend OpenEgg_backend)
set_property(TARGET OpenEgg APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/CONTROLS.txt")
add_custom_command(TARGET OpenEgg POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/CONTROLS.txt" "$<TARGET_FILE_DIR:OpenEgg>/CONTROLS.txt"
  COMMENT "Copying keyboard controls beside OpenEgg")
if(UNIX AND NOT APPLE)
  # Keep the vendored version private when desktop libraries use system FreeType.
  target_link_options(OpenEgg PRIVATE "LINKER:--exclude-libs,libopengg_freetype.a")
endif()
if(WIN32)
  # Launch as a GUI app; main.cpp supplies WinMain.
  set_target_properties(OpenEgg PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# Copy optional desktop compatibility overlays beside the executable.
set(GE3_DESKTOP_PATCH_OVERLAY
  "${CMAKE_CURRENT_SOURCE_DIR}/desktop_overrides/patch_data004")
if(EXISTS "${GE3_DESKTOP_PATCH_OVERLAY}")
  # Refresh overlays on build, even when C++ targets are unchanged.
  file(GLOB_RECURSE GE3_DESKTOP_PATCH_FILES CONFIGURE_DEPENDS
    "${GE3_DESKTOP_PATCH_OVERLAY}/*")
  set_property(TARGET OpenEgg APPEND PROPERTY LINK_DEPENDS
    ${GE3_DESKTOP_PATCH_FILES})
  add_custom_command(TARGET OpenEgg POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${GE3_DESKTOP_PATCH_OVERLAY}"
      "$<TARGET_FILE_DIR:OpenEgg>/patch_data004"
    COMMENT "Copying local desktop compatibility overlay beside OpenEgg")
endif()

if(WIN32 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  # Bundle MinGW runtimes.
  target_link_options(OpenEgg PRIVATE -static -static-libgcc -static-libstdc++)
  # Strip debug sections from release archives.
  target_link_options(OpenEgg PRIVATE
    "$<$<OR:$<CONFIG:Release>,$<CONFIG:MinSizeRel>>:-Wl,--strip-debug>")
endif()

# Game data is supplied separately; the build does not bundle it.
