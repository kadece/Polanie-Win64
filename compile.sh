#!/bin/bash

osdep=$1
binext=

if [ -z "$1" ]; then
  #osdep=sdl12
  osdep=allegro

fi;

echo "***** build $osdep *******"

CC=g++
LINK=g++
CFLAGS="-Warray-bounds -fbounds-check -g -Wno-write-strings -funsigned-char -c "
LIBS="-Warray-bounds -fbounds-check -g "

case "x$osdep" in
  x-h)
    echo "usage: ./compile.sh -h|[<platform>]
  PLATFORM:
    sdl12
    allegro (= default)
    mingw-allegro
    watcom-win32-sdl12 
    dummy
"
    exit 1
    ;;

  xwatcom-win32-sdl12)
    # broken; don't work
    osdep=sdl12
    sdlBase=$WATCOM/SDL12/win32
    source $sdlBase/setenv 
    CC=wpp386
    CFLAGS="-zq -6r -s -DWIN32 -D_WINDOWS -DENABLE_DIRECTX -DNO_STDIO_REDIRECT -D_WIN32_WINNT=0x0400 -DNDEBUG -DHAVE_OPENGL -DSCREENSHOT -I$sdlBase/include -zq -w3 -ei -j -fp6 -fpi87 -bt=nt -bm -d0 -oaxt "
    LIBS=
    LINK=watcomWin32Link
    binext=.exe 
    ;;

  xmingw-allegro)
    allegDir=/home/strasser/prv/more/polanie/allegro-4.4.2-mingw-4.5.2

    # -mwindows
    # ALLEGRO_NO_MAGIC_MAIN, ALLEGRO_USE_CONSOLE: https://liballeg.org/stabledocs/en/alleg042.html
    #works> CFLAGS+="-mconsole -DALLEGRO_USE_CONSOLE -DWITH_LOGG_LIB -I$allegDir/include"
    CFLAGS+="-mconsole -DALLEGRO_USE_CONSOLE -DWITH_LOGG_LIB -I$allegDir/include" 
    #CFLAGS+="-mwindows -DALLEGRO_NO_MAGIC_MAIN -DWITH_LOGG_LIB -I$allegDir/include" # works, but is Console Prog

    #CFLAGS+="-mwindows -DALLEGRO_USE_CONSOLE -DALLEGRO_NO_MAGIC_MAIN -DWITH_LOGG_LIB -I$allegDir/include"
    #CFLAGS+="-mwindows -DALLEGRO_NO_MAGIC_MAIN -DWITH_LOGG_LIB -I$allegDir/include"

    # allegro-xxx-md and logg needs libgcc_s_dw2-1.dll !!!

    LIBS+="-L$allegDir/lib -static-libgcc -static-libstdc++ -lallegro-4.4.2-mt -llogg-1.0-mt -Xlinker -Map=polanie-allegro.map"

    CC=i686-w64-mingw32-g++
    LINK=$CC
    osdep=allegro
    binext=.exe 
    ;;

  xallegro)
    CFLAGS+=$(allegro-config --cflags)
    LIBS+=$(allegro-config --libs)
    ;;

  xsdl12)
    CFLAGS+=$(sdl-config --cflags)
    LIBS+=$(sdl-config --libs)
    ;;
esac

# https://stackoverflow.com/questions/32352661/is-it-wrong-to-use-a-for-loop-variable-outside-the-loop/32352759
#  Option: -fpermissive
#   don't work

function compile() {
  # -fwriteable-strings : doesn't exist

  fn=$1
  shift
  objFn=obj/$(basename $fn .cpp).o

  set -xe
  $CC -Iosdep -Isrc -Ixbrz $CFLAGS $fn "$@" -o $objFn
  set +xe
}

function watcomWin32Link() {
  shift # -o
  ofn=$1
  shift

  cmd="wlink SYS nt NAM polanie-win32.exe OP quiet LIBR {kernel32.lib user32.lib winmm.lib opengl32.lib}"
  for fn in $*; do
    cmd+=" FIL $fn"
  done;
  cmd+=" LIBF $sdlBase/SDLmain.lib LIBR $sdlBase/SDL.lib"

  set -xe
  $cmd
  set +xe
}

rm -rf obj
mkdir obj

pwd

if [ $osdep "=" sdl12 ]; then
  sdlAudio=sdlaudio
  CFLAGS+=" -I$sdlAudio/include"
  compile $sdlAudio/sdlaudio.c
fi;
compile xbrz/xbrz.cpp
compile osdep/$osdep.cpp
compile osdep/menegdma-$osdep.cpp
compile osdep/common.cpp
compile osdep/cd-emu.cpp
compile src/main.cpp
compile src/battle.cpp
compile src/mover1.cpp
compile src/graphics.cpp
compile src/image13h.cpp
compile src/world.cpp
compile src/mouse.cpp
compile src/mapa.cpp
compile src/ladowani.cpp
compile src/playfli.cpp

set -xe
$LINK -o polanie-$osdep$binext obj/*.o $LIBS
set +xe

ls -lhS polanie-$osdep$binext

