cmake_minimum_required(VERSION 3.16)
project(polanie VERSION 0.11.0 LANGUAGES C CXX)

# version shown in the window title, polanie.log and -h
execute_process(COMMAND git rev-parse --short HEAD
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  OUTPUT_VARIABLE POLANIE_GIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT POLANIE_GIT AND DEFINED ENV{GITHUB_SHA})
  string(SUBSTRING "$ENV{GITHUB_SHA}" 0 7 POLANIE_GIT)   # CI: git may not see the checkout
endif()
if(NOT POLANIE_GIT)
  set(POLANIE_GIT "local")
endif()

# Game code is 1996 Watcom C++: C++14 (xbrz/std::clamp clash in 17), unsigned char,
# string literals passed as char*.
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_EXTENSIONS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL REQUIRED IMPORTED_TARGET sdl2 SDL2_mixer)

add_executable(polanie
  osdep/sdl2.cpp
  osdep/menegdma-sdl2.cpp
  osdep/common.cpp
  osdep/cd-emu.cpp
  osdep/datadirs.cpp
  osdep/s3madlib.cpp
  third_party/nuked-opl3/opl3.c
  src/main.cpp
  src/battle.cpp
  src/mover1.cpp
  src/graphics.cpp
  src/image13h.cpp
  src/world.cpp
  src/mouse.cpp
  src/mapa.cpp
  src/ladowani.cpp
  src/playfli.cpp
)

target_include_directories(polanie PRIVATE osdep src third_party/nuked-opl3)
target_compile_definitions(polanie PRIVATE USE_SDL2
  POLANIE_VERSION="${PROJECT_VERSION}" POLANIE_GIT="${POLANIE_GIT}")
target_compile_options(polanie PRIVATE
  $<$<COMPILE_LANGUAGE:CXX>:-funsigned-char>
  $<$<COMPILE_LANGUAGE:CXX>:-Wno-write-strings>
  $<$<COMPILE_LANGUAGE:CXX>:-Wno-char-subscripts>
  $<$<COMPILE_LANGUAGE:CXX>:-Wno-format>)
target_link_libraries(polanie PRIVATE PkgConfig::SDL)

if(WIN32)
  # GUI app (no console window); log goes to polanie.log
  set_target_properties(polanie PROPERTIES WIN32_EXECUTABLE TRUE)
  target_link_options(polanie PRIVATE -static-libgcc -static-libstdc++)
  target_link_libraries(polanie PRIVATE ole32 uuid shell32)   # folder picker
endif()
