# Historia wersji (port Win64)

## 0.12.0 (2026-12-04)
- Nowa strona **Opcje portu**: przycisk w ekranie *Opcje*, F10 w misji i w menu głównym (tam też napis „Opcje portu (F10)”). Zestawy **Autentyczne 1996** i **Nowoczesne** oraz osobne przełączniki: grupy (WC3 / oryginalne), dwuklik, atak w marszu, powrót na miejsce, szukanie strzelca, dymki, portrety, tryb obrazu, kursor w oknie.
- Ustawienia zapisują się w `polanie.cfg` (także zmiany z F4 i F12). `-classic` / `-modern` ustawiają zestaw tylko na dane uruchomienie.
- W zestawie autentycznym grupy działają jak w oryginale: Shift+cyfra zapisuje (do 10 jednostek, bez budynków), cyfra wybiera.
- Poprawka: ramkę zaznaczania można zacząć także w prawej, poszerzonej części mapy.

## 0.11.0 (2026-12-03)
Zachowanie naszych jednostek (komputer bez zmian); parametr `-classic` przywraca oryginał.
- Atak w marszu: A, potem prawy klik na cel. Jednostki po drodze walczą z napotkanymi wrogami, potem idą dalej.
- Powrót na posterunek: bezczynna jednostka, która pogoniła za wrogiem, wraca na miejsce, w którym stała (jeśli droga jest zablokowana, zostaje tam, gdzie jest).
- Jednostka trafiona spoza swojego zasięgu wzroku szuka strzelca dalej (jednostki komputera robiły to od zawsze).
- Do sprawdzenia w grze: automatyczny test pokrył tylko wydawanie rozkazu i brak awarii, nie same walki.

## 0.10.0 (2026-12-03)
- Grupy jak w Warcraft III: Ctrl+cyfra zapisuje zaznaczenie (zastępuje grupę), Shift+cyfra dodaje do grupy, cyfra wybiera grupę, dwa szybkie wciśnięcia przesuwają na nią ekran. Grupa mieści do 64 jednostek (w oryginale 10; oryginał zapisywał Shiftem). Budynek można zapisać w grupie, ale tylko sam.
- Dwuklik na naszej jednostce zaznacza wszystkie nasze jednostki tego samego typu widoczne na ekranie.
- Zaznaczenie nie znika przy zmianie rozmiaru okna, pełnym ekranie ani F4.
- Poprawiony błąd z oryginału: gdy zaznaczona postać zginęła, zaznaczenie mogło przejść na nieistniejącą jednostkę (zła pętla po budynkach), a rozkazy dalej szły do martwej.
- W wersji z CI log i tytuł pokazują numer commita zamiast „local”. Brak błędów o „i001/i002.dat” w logu (dźwięk do animacji, której nie ma w paczce CD).

## 0.9.4 (2026-11-29)
- Kursor zamknięty w oknie na pełnym ekranie, w oknie zmaksymalizowanym i w trakcie misji. Nie ucieka już na drugi monitor; wcześniej gra widziała go wtedy „przyklejonego” w rogu i nie reagował. Po przełączeniu na inny program (Alt+Tab) kursor jest zwalniany. F12 wyłącza/włącza tę blokadę.

## 0.9.3 (2026-11-29)
- Przewijanie myszą przy krawędzi ekranu nie działało po rozpoczęciu misji od nowa (strzałki działały). Licznik czasu zeruje się na mapie kampanii, a zegar przewijania zostawał z poprzedniej misji i blokował przewijanie nawet na kilka minut.

## 0.9.2 (2026-11-29)
- Pełny ekran / maksymalizacja: w 0.9.1 sprawdzanie rozmiaru okna trafiło do pętli, która w trakcie misji nie obraca się, więc po powiększeniu okna (albo po wczytaniu zapisu) misja zostawała w wąskim widoku 4:3. Teraz sprawdzane naprawdę co klatkę; widok przełącza się w obie strony.
- Podpowiedź przycisku mapy nie obiecuje już „prawy: cel misji” — oryginalni autorzy wyłączyli tę funkcję w kodzie.

## 0.9.1 (2026-11-28)
- Szeroki widok: postacie w prawej, dodanej części mapy bywały niewidoczne (stary limit rysowania `xr<282`). Działały i walczyły, ale nie było ich widać.
- Szeroki widok: zaznaczanie ramką myszy było obcięte do lewych 260 pikseli. Teraz obejmuje całą mapę.
- Pełny ekran / zmiana okna: układ misji sprawdzany co klatkę, a nie tylko po zdarzeniu zmiany rozmiaru (to przy przejściu na pełny ekran bywało spóźnione i szeroki widok włączał się dopiero po przełączeniu okna).

## 0.9.0 (2026-11-28)
- Szeroki widok misji: na ekranie panoramicznym gra pokazuje szerszy wycinek mapy zamiast rozciągać obraz. Szerokość liczona z kształtu okna, w całych polach: 16:9 → 432 px (23 pola zamiast 16), 16:10 → 384, 21:9 → 512, 4:3 → klasyczne 320. Panel przy prawej krawędzi, ramka i minimapa dopasowane. Menu, opcje, zapis i opowieści w trakcie misji zostają w 320.
- Zmiana rozmiaru okna lub F4 w trakcie misji przebudowuje układ.
- F4: szeroki widok (domyślnie) / misje rozciągnięte / zawsze 4:3 / zawsze rozciągnięte / całkowite. `-fill` = misje rozciągnięte, `-aspect` = klasyczny układ.

## 0.8.0 (2026-11-28)
- Osobne foldery z grą: przy pierwszym uruchomieniu port pyta o folder Polanie CD (wymagany) i wersji dyskietkowej (opcjonalny), sprawdza je i zapamiętuje w `polanie.cfg`. Bez kopiowania, łączenia i zmieniania nazw plików. Pliki z wersji dyskietkowej (muzyka, `w001–w055`, intro, grafiki portretów) są brane z jej folderu, reszta z CD.
- `-setup`: ponowny wybór folderów; `-cd <folder>`, `-fd <folder>` z wiersza poleceń.
- Dotychczasowy układ (wszystko w jednym folderze z programem) działa bez zmian.
- Skalowanie: domyślnie misje wypełniają cały ekran/okno, menu i opowieści zostają w 4:3. F4: na cały ekran w misjach / zawsze 4:3 / zawsze rozciągnięte / całkowite. `-aspect` = zawsze 4:3.

## 0.7.3 (2026-11-28)
- Sprawdzanie danych przy starcie: brak plików wersji CD albo `graf.dat` z wersji dyskietkowej daje czytelny komunikat z listą zamiast awarii w trakcie gry (`-skipcheck` pomija).
- Strona projektu: dokładna lista potrzebnych plików z obu wydań (rozmiary, skąd je wziąć, układ katalogu).

## 0.7.2 (2026-11-28)
- Dymek nie zasłania portretu (przesuwa się pod niego).
- Strona projektu: `docs/` (GitHub Pages), tłumaczenie polanie.prv.pl przeniesione do `docs/polanie-prv-pl/`.

## 0.7.1 (2026-11-28)
- Mniejsze zużycie procesora: pętle oczekiwania gry usypiają na 1 ms zamiast kręcić się w kółko (ok. 90% → ok. 17% jednego rdzenia). Cichszy wentylator i dłuższa praca na baterii.

## 0.7.0 (2026-11-28)
- Portrety zaznaczonej jednostki/budynku w prawym górnym rogu mapy, z wersji dyskietkowej (`graf_fd.dat` + `pal_fd.dat`, kolory przeliczone na paletę CD). Pastuszek, mag i kusznik mają portrety zastępcze.

## 0.6.0 (2026-11-28)
- Intro: animacja `swiat.dat` z wersji dyskietkowej (Światowid) z muzyką, gdy brak intr z wersji CD. Klawisz/klik pomija, z płynnym wygaszeniem.
- Odtwarzacz animacji obsługuje FLC (Animator Pro), nie tylko FLI.
- Pomijanie tekstu fabularnego: zamiast skoku tekst dopisuje się ok. 10× szybciej.

## 0.5.0 (2026-11-28)
- Ekran opcji bez podwójnych napisów (grafika CD ma je wypalone).
- Dymki po najechaniu na przyciski panelu: produkcja jednostek i budynków z ceną w mleku, polecenia (Stój, czary), Opcje, Menu, Mapa.
- Obraz wypełnia okno i pełny ekran (proporcje 4:3), także przy skalowaniu Windows 125–150%. F4: dopasuj / rozciągnij / całkowita wielokrotność.
- Maksymalna szybkość gry ograniczona do 2× normalnej (wcześniej tyle, ile dał procesor).

## 0.4.0 (2026-11-28)
- Polskie napisy domyślnie (oryginalne teksty Polanie CD), `-en` dla angielskich.
- Pomijanie tekstów fabularnych: klawisz/klik = cały tekst, Esc = pomiń.
- Większe okno: największa całkowita skala mieszcząca się na pulpicie.

## 0.3.0
- Muzyka: odtwarzacz S3M AdLib (Nuked-OPL3).

## 0.2.0
- Poprawki crashy (WAV, dane CD), `sound.dat`, tempo zegara 55 ms jak w DOS.

## 0.1.0
- Pierwszy build SDL2 dla Win64.
