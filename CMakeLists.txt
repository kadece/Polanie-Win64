cmake_minimum_required(VERSION 3.16)
project(polanie CXX)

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

target_include_directories(polanie PRIVATE osdep src)
target_compile_definitions(polanie PRIVATE USE_SDL2)
target_compile_options(polanie PRIVATE -funsigned-char -Wno-write-strings -Wno-char-subscripts -Wno-format)
target_link_libraries(polanie PRIVATE PkgConfig::SDL)

if(WIN32)
  # GUI app (no console window); log goes to polanie.log
  set_target_properties(polanie PROPERTIES WIN32_EXECUTABLE TRUE)
  target_link_options(polanie PRIVATE -static-libgcc -static-libstdc++)
endif()
