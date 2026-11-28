# Polanie-Win64

Strona projektu: https://kadece.github.io/Polanie-Win64/

Port polskiej strategii czasu rzeczywistego **Polanie** (MDF, 1996) na 64-bitowy Windows (i Linux), oparty na oryginalnym kodzie źródłowym (projekt [polanie-game](https://sourceforge.net/p/polanie-game/), public domain) i SDL2.

## Uruchomienie (Windows)
1. Pobierz najnowszy artefakt **polanie-win64** z zakładki [Actions](../../actions) (najnowszy zielony build → *Artifacts*).
2. Rozpakuj go **do katalogu z plikami gry** (tam, gdzie są `graf.dat`, `pal.dat`, `font.dat`, katalogi `graf/` i `data/`).
3. Uruchom `polanie.exe`. Log z działania trafia do `polanie.log`.

Pliki gry nie są częścią repozytorium. Potrzebne są dane **Polanie CD (1997)**, a muzyka, intro i portrety pochodzą z wersji dyskietkowej (1996). Dokładna lista z rozmiarami: [strona projektu, „Czego potrzebujesz”](https://kadece.github.io/Polanie-Win64/#pliki). Przy starcie gra sprawdza pliki i wypisuje, czego brakuje.

## Sterowanie dodatkowe
| Klawisz | Działanie |
|---|---|
| Alt+Enter / F11 | pełny ekran / okno |
| F2 / F3 | mniejsze / większe okno |
| F7 / F8 | niższy / wyższy limit odświeżania ekranu |
| + / - | szybkość gry (z oryginału) |
| m | mapa |

## Parametry
`polanie.exe -h` pokazuje wszystkie. Najważniejsze:
- `-fullscreen` – start na pełnym ekranie
- `-tick <ms>` – długość „tyknięcia” zegara gry (domyślnie 55 ms jak w DOS; większa = wolniejsza gra)
- `-noaspect` – bez rozciągania 320×200 do proporcji 4:3
- `-linear` – wygładzone skalowanie zamiast ostrych pikseli
- `-scale <n>` – wielkość okna (domyślnie 2)

## Budowanie
CMake + SDL2 + SDL2_mixer (`-funsigned-char`, C++14). Windows: MSYS2 UCRT64, patrz `.github/workflows/build.yml`.
Notatki techniczne: [PORT_NOTES.md](PORT_NOTES.md). Oryginalne README projektu bazowego: [README-upstream.md](README-upstream.md). Tłumaczenie strony polanie.prv.pl (z projektu polanie-game): [docs/polanie-prv-pl/](docs/polanie-prv-pl/).
