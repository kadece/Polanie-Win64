# Polanie → Win64: notatki z portu

Bazą jest snapshot SourceForge `polanie-game` (commit 198d7c, 2021-10-10, autor saufnix / Thomas Strasser).
Kod pochodzi z polanie.prv.pl i jest oznaczony jako public domain. xBRZ jest na GPL3.
**Danych gry (`*.dat`, `graf/`, `data/`) nie commitujemy.**

## Etap 1: przegląd kodu (2026-11-27)

### Rozmiar i struktura
- Około 13 tys. linii C++.
- `src/`: oryginalna gra (Watcom C++). Najważniejsze pliki: `battle.cpp` (3,9 tys. linii), `mover1.cpp` (2,7 tys.), `graphics.cpp`, `image13h.cpp`, `playfli.cpp` (intro FLC), `mouse.cpp`, `main.cpp`, `mapa.cpp`, `ladowani.cpp`, `world.cpp`.
- `osdep/`: zamienniki DOS-a. Działają warianty `allegro` (Allegro 4) i `sdl12` (SDL 1.2) oraz nieukończony `dummy`.
  - Nagłówki-zaślepki: `dos.h`, `i86.h` (union REGS), `conio.h`, `bios.h`, `graph.h`, `io.h`, `mem.h`, `process.h`.
  - `common.cpp`: logi, `myFopen` (wielkość liter w nazwach plików), parametry wiersza poleceń, ładowanie zapisu.
  - `cd-emu.cpp`: muzyka "z CD". Uruchamia zewnętrzny odtwarzacz (`adplay`/`ogg123`) przez `fork`/`execlp`/`kill`. **Tylko POSIX, do wymiany.**
  - `menegdma-*.cpp`: dźwięk (sample WAV). Wariant SDL 1.2 tylko dołącza wersję z Allegro, więc **na SDL dźwięku nie ma**.
- `sdlaudio/`: mała biblioteka audio dla SDL, na razie nieużywana przez grę.
- `xbrz/`: skaler pikseli. Na Windows w kombinacji z Allegro jest znany crash.

### Jak gra rozmawia z „DOS-em”
Cały kod asm w `src/` jest zakomentowany. Zostały wywołania emulowane w `osdep/<backend>.cpp`:
- `int386(0x10, …)`: tryb 13h/tekstowy (`image13h.cpp`).
- `int386(0x33, …)`: mysz (`mouse.cpp`).
- `outp(0x3C8/0x3C9)`: paleta VGA. `inp(0x3DA)`: oczekiwanie na vsync (`playfli.cpp`).
- `outp/inp(0x40/0x43)`: timer PIT w odtwarzaczu FLC (`playfli.cpp`).
- `get_DOS_memory(0xA000)`: wskaźnik na „pamięć ekranu”. Backend zwraca bufor 64000 B.
- `kbhit()/getch()/delay()`.
- `licznik`: globalny licznik czasu, jak tick zegara DOS (~18 ms). Backend SDL zwiększa go przez `SDL_AddTimer`.
- Ekran jest odświeżany „przy okazji”, w wywołaniach `inp/kbhit` itp. (`updateScreen`, limit `fps`).

### Przenośność na 64 bity
Test: `compile.sh dummy` z g++ 13, x86-64, `-std=gnu++14 -Wall -Wextra`.
- **Wszystkie pliki gry kompilują się bez błędów.** Linker zgłasza tylko brak `licznik`, bo backend dummy jest niekompletny.
- Nie ma ostrzeżeń o konwersjach wskaźnik↔int.
- Wymagane flagi: `-funsigned-char` (kod na tym polega: 74× `-Wchar-subscripts`), `-std=gnu++14` (`xbrz.cpp` sam definiuje `std::clamp` i gryzie się z C++17), `-Wno-write-strings`.
- `long` (playfli, zabezset.h) na Win64 ma 32 bity, tak jak w Watcom. Bez problemu.
- **Zapis gry** (`battle.cpp` ok. 2935–2960 i 3092–3131): `fwrite(&mem, sizeof(Mem))`, a `struct Mem` (`#pragma pack(1)`) zawiera wskaźnik `Castle *c`. Na 64 bitach struktura rośnie o 4 B, więc format zapisu różni się od DOS/32-bit. Wskaźnik i tak jest nadpisywany po wczytaniu (`mem.c=&castle[1]`). **Poprawka:** zamienić pole na `int32_t c_dummy` i trzymać wskaźnik osobno albo serializować pola ręcznie. Wtedy zapisy z wersji DOS będą zgodne.
- `struct Plansza` / `EditStr`: tylko `int`/`char`. Bez problemu.
- `osdep/i86.h`: `FP_SEG` = górne 32 bity wskaźnika. Używane tylko w zakomentowanym kodzie.
- Drobne: `NULL` w arytmetyce (`image13h.cpp:649,679`), brak sentinela w `execlp` (cd-emu, do wymiany i tak).

### Pliki danych (z naszej kopii gry)
- `swiat.dat`: animacja FLC (0xAF12), 320×200×8, 371 klatek. Intro, odtwarza ją `playfli.cpp`.
- `graf/graf.001–019`: moduły **S3M**, czyli muzyka. Oryginalnie leciała z CD, teraz `cd-emu` wybiera plik.
- `data/w0xx.dat`: zwykłe RIFF WAV 8-bit mono 22 kHz.
- `graf.dat`, `font.dat`: własny format grafiki (nagłówek `46 7E 3F 01 64 00`), obsługuje `image13h.cpp`.
- `pal.dat`: 14 palet po 768 B (VGA, 6 bitów). `setup.pal`: paleta instalatora.
- `level.ini`: teksty odpraw w polskim kodowaniu DOS (prawdopodobnie Mazovia, nie CP852, do sprawdzenia). `level.dat`: plansze.
- `polanie.exe` z płyty jest spakowany. Kod z Ghidry to tylko procedura rozpakowująca, bez wartości.

## Plan warstwy SDL2 (etap 2)
Nowy backend `osdep/sdl2.cpp` na wzór `sdl12.cpp` (436 linii):
1. **Obraz:** bufor 8bpp 320×200 + `SDL_Color pal[256]` → konwersja do ARGB8888 (lookup palety) → `SDL_Texture` streaming → `SDL_RenderCopy` z zachowaniem proporcji 4:3 (`SDL_RenderSetLogicalSize(320,240)` albo 320×200 + korekta). Pełny ekran i okno (Alt+Enter). Skalowanie GPU (nearest), xBRZ opcjonalnie, w osobnym wątku albo wcale.
2. **Wejście:** mapowanie `SDL_Keycode` na kody BIOS (scancode/ASCII) dla `getch()/kbhit()`, z `SDL_TEXTINPUT` dla polskich liter. Mysz z `SDL_GetMouseState` przeliczona przez logical size do 320×200, bez `SDL_WarpMouse` (albo `SDL_WarpMouseInWindow`). Liczniki kliknięć z event filtra.
3. **Czas:** `licznik` liczony z `SDL_GetTicks()` (18,2 Hz) zamiast `SDL_AddTimer`. Deterministycznie i bez wątku. PIT w `playfli` emulowany na `SDL_GetPerformanceCounter`. `delay()` = `SDL_Delay` + pompowanie zdarzeń.
4. **Prezentacja:** odświeżanie ekranu przy vsync (`inp(0x3DA)`) i w `kbhit/delay`, z limitem jak dotąd. Do tego `SDL_RENDERER_PRESENTVSYNC`.
5. **Dźwięk:** `menegdma-sdl2.cpp` na **SDL2_mixer**. Sample WAV jako `Mix_Chunk`, muzyka S3M jako `Mix_Music` (libxmp/modplug w SDL2_mixer). `cd-emu.cpp` dostaje wariant bez `fork`, w którym `Mix_PlayMusic` gra `graf/graf.%03d`.
6. **Pliki:** `myFopen` zostaje (wielkość liter). Ścieżka danych: katalog exe albo parametr `-data <dir>`.
7. **Build:** CMake (lub Makefile) + `-funsigned-char -std=gnu++14`. Win64 przez GitHub Actions: MSYS2 MINGW64 / UCRT64 z `mingw-w64-ucrt-x86_64-SDL2` i `SDL2_mixer`, statyczne libstdc++, artefakt `polanie.exe` + DLL-e SDL.

## Etap 2 (2026-11-27): backend SDL2, dźwięk, CI — ZROBIONE
- `osdep/sdl2.cpp`, `osdep/menegdma-sdl2.cpp`, gałąź `USE_SDL2` w `cd-emu.cpp`, hook opcji w `common.cpp`.
- `inp/outp` → makra na `dos_inp/dos_outp` (MinGW `intrin.h` ma własne `inp`); w plikach z SDL `#include <SDL.h>` przed `dos.h`.
- Poprawki w grze: `playfli.cpp` (zegar bez 0000:046C, `FILE*`), `battle.cpp` (`struct Mem` zapisywany w układzie 32-bit), skróty menu (`mouse.Key==4471` itp. = kody BIOS) → `lastBiosKey`.
- Mysz: upstream przekazywał maskę SDL (prawy = 4) zamiast DOS (prawy = 2) – poprawione. W oknie kursor przy krawędzi = przewijanie mapy.
- CI: GitHub Actions, Win64 (MSYS2 UCRT64, exe + DLL) i Linux x64 – oba zielone.
- Niesprawdzone w działaniu (brak ekranu w środowisku budowania) – czeka na testy.
- Do zrobienia: odchudzić DLL-e (fluidsynth itp. ciągnie SDL2_mixer), ikona, `-tick` dobrać po testach (oryginalna częstotliwość zegara nieznana – w kodzie brak obsługi przerwania zegara).

## Etap 3 (2026-11-28): grywalność
- **Dane:** kod to *Polanie CD* (1997). Wersja dyskietkowa ma inny układ (`graf/level.*`, brak `pic.dat`, `levels/`, `sound.dat`) i powodowała crash przy starcie kampanii.
  Zestaw działający: `polanie_cd.zip` („okrojona wersja Polanie CD”, strona fanów) + z wersji FD `graf/graf.0xx` (muzyka) i `data/w0xx.dat`.
- **Zegar:** oryginał zwiększał `licznik` w INT 8 (18,2 Hz, `MENEGDMA.CPP: NewTime`). Domyślnie `-tick 55`. Upstream 18 ms = 3× za szybko.
- **Dźwięk:** `sound.dat` = 183 próbki U8 mono 22222 Hz + 183×int32 długości na końcu (`MENEGDMA.CPP: LoadGlobalData`). Jeden kanał z priorytetem jak w oryginale.
- **Muzyka:** `graf.0xx` to S3M z instrumentami **AdLib (OPL2)**, a libxmp gra ciszę. Własny odtwarzacz `osdep/s3madlib.cpp` + Nuked-OPL3 (`third_party/`, LGPL-2.1) przez `Mix_HookMusic`.
- **Bugi:** heap overflow w `Mix_LoadWAV_RW` (SDL2_mixer 2.8, WAV 8-bit mono), więc konwersja jest własna. `i86.h`: `unsigned long` → `uint32_t`.
- **Testy bez ekranu:** `SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy POLANIE_SCRIPT="w2000 m75,57 l w3000 s q" ./polanie` (opis tokenów w `osdep/sdl2.cpp`). Dźwięk do pliku: `SDL_AUDIODRIVER=disk`.
  Przebieg menu → kampania 1 → misja pod valgrindem: 0 błędów.

## Dalsze etapy
- **Etap 2:** backend SDL2 + dźwięk (moje), test kompilacji na Linux x86-64.
- **Etap 3:** CMake + workflow GitHub Actions (Win64), poprawka `struct Mem`, porządki w ostrzeżeniach.
- **Etap 4:** testy w grze (użytkownik), poprawki, README dla graczy.
- **Do zlecenia na zewnątrz (Gemini, wklej i odbierz):** tłumaczenie tekstów `level.ini` po przekodowaniu do UTF-8, README/instrukcja dla graczy.
