cmake_minimum_required(VERSION 3.16)
project(BombermanUNSA VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# 1) Usa SFML instalada en el sistema si existe...
find_package(SFML 2.5 COMPONENTS graphics window system audio QUIET)

# 2) ...y si no, la descarga y compila automaticamente (necesita internet y git).
if(NOT SFML_FOUND)
  message(STATUS "SFML no encontrada en el sistema: descargando SFML 2.6.1 ...")
  include(FetchContent)
  set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
  set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
  set(SFML_BUILD_AUDIO ON CACHE BOOL "" FORCE)
  set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 2.6.1
    GIT_SHALLOW ON)
  FetchContent_MakeAvailable(SFML)
endif()

file(GLOB_RECURSE BM_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)

add_executable(bomberman_unsa ${BM_SOURCES})
target_include_directories(bomberman_unsa PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_include_directories(bomberman_unsa SYSTEM PRIVATE ${CMAKE_SOURCE_DIR}/third_party)
target_link_libraries(bomberman_unsa PRIVATE sfml-graphics sfml-window sfml-system sfml-audio)
target_compile_definitions(bomberman_unsa PRIVATE
  BM_ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets"
  BM_MUSIC_DIR="${CMAKE_SOURCE_DIR}/musica")

if(WIN32 AND DEFINED sfml_SOURCE_DIR)
  if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(BM_OPENAL_DLL "${sfml_SOURCE_DIR}/extlibs/bin/x64/openal32.dll")
  else()
    set(BM_OPENAL_DLL "${sfml_SOURCE_DIR}/extlibs/bin/x86/openal32.dll")
  endif()
  if(EXISTS "${BM_OPENAL_DLL}")
    add_custom_command(TARGET bomberman_unsa POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different "${BM_OPENAL_DLL}" "$<TARGET_FILE_DIR:bomberman_unsa>")
  endif()
endif()

if(MSVC)
  target_compile_options(bomberman_unsa PRIVATE /W4 /utf-8)
else()
  target_compile_options(bomberman_unsa PRIVATE -Wall -Wextra -Wpedantic)
endif()
