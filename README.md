# Polanie-Win64

Strona projektu: https://kadece.github.io/Polanie-Win64/

Port polskiej strategii czasu rzeczywistego **Polanie** (MDF, 1996) na 64-bitowy Windows (i Linux), oparty na oryginalnym kodzie źródłowym (projekt [polanie-game](https://sourceforge.net/p/polanie-game/), public domain) i SDL2.

## Uruchomienie (Windows)
1. Pobierz najnowszą wersję: [builds.zip](https://github.com/kadece/Polanie-Win64/archive/refs/heads/builds.zip) i rozpakuj ją do **osobnego folderu**.
2. Uruchom `polanie.exe`. Program zapyta o dwa foldery: **Polanie CD (1997)**, wymagany, i **wersję dyskietkową (1996)**, opcjonalną (muzyka, intro, portrety). Wybór zapamiętuje w `polanie.cfg`, `-setup` pozwala wybrać ponownie.
3. Szczegóły (rozmiary paczek, jak rozpoznać wydanie): [strona projektu](https://kadece.github.io/Polanie-Win64/#pliki). Log z działania: `polanie.log`.

Pliki gry nie są częścią repozytorium.

## Sterowanie dodatkowe
| Klawisz | Działanie |
|---|---|
| Alt+Enter / F11 | pełny ekran / okno |
| Esc (w misji) | uwalnia mysz z okna; kliknięcie w okno zabiera ją z powrotem |
| F12 | kursor zamknięty w oknie: wł./wył. |
| F2 / F3 | mniejsze / większe okno |
| F7 / F8 | niższy / wyższy limit odświeżania ekranu |
| + / - | szybkość gry (z oryginału) |
| m | mapa |
| F10 | Opcje portu (także przycisk w ekranie Opcje i link w menu głównym) |
| Ctrl+cyfra | zapisz zaznaczenie jako grupę (zastępuje poprzednią) |
| Shift+cyfra | dodaj zaznaczenie do grupy |
| cyfra | wybierz grupę; dwa razy szybko – pokaż ją na ekranie |
| dwuklik na jednostce | zaznacz wszystkie nasze jednostki tego typu na ekranie |
| a, potem prawy klik | atak w marszu: po drodze walczy ze spotkanymi wrogami, potem idzie dalej |

## Opcje portu
Ekran *Opcje* → *Opcje portu* (albo F10). Dwa zestawy:
- **Autentyczne 1996** – jak w oryginale: grupy Shift+cyfra (do 10 jednostek), bez dwukliku, ataku w marszu, powrotu na posterunek, szukania strzelca i lepszych tras, bez dymków i portretów, obraz 4:3.
- **Nowoczesne** – wszystkie dodatki portu.

Każdą pozycję można też przełączyć osobno (wtedy zestaw „własne”). Zapis w `polanie.cfg` obok folderów z danymi.

## Parametry
`polanie.exe -h` pokazuje wszystkie. Najważniejsze:
- `-fullscreen` – start na pełnym ekranie
- `-classic` / `-modern` – zestaw „Autentyczne 1996” / „Nowoczesne” na to uruchomienie (bez zapisu)
- `-tick <ms>` – długość „tyknięcia” zegara gry (domyślnie 55 ms jak w DOS; większa = wolniejsza gra)
- `-noaspect` – bez rozciągania 320×200 do proporcji 4:3
- `-linear` – wygładzone skalowanie zamiast ostrych pikseli
- `-scale <n>` – wielkość okna (domyślnie 2)

## Budowanie
CMake + SDL2 + SDL2_mixer (`-funsigned-char`, C++14). Windows: MSYS2 UCRT64, patrz `.github/workflows/build.yml`.
Notatki techniczne: [PORT_NOTES.md](PORT_NOTES.md). Oryginalne README projektu bazowego: [README-upstream.md](README-upstream.md). Tłumaczenie strony polanie.prv.pl (z projektu polanie-game): [docs/polanie-prv-pl/](docs/polanie-prv-pl/).
