# Assety panelu REV 1.00 (@3x, PNG z przezroczystością)

Wygenerowane z **układu HTML** (`mockup/panel.html`), nie z oryginalnego panelu REV100.
Każdy plik = jeden element do osobnej edycji (Photoshop / Figma / Aseprite) i podmiany.
Wymiary w tabeli to **px logiczne**; pliki mają **3× tyle pikseli** (HiDPI).

> Aktualne proporcje: **duże gałki 60 px (INPUT / MIX), gałki parametrów 52 px (DELAY / DECAY / LEVEL), przyciski 26×20 i 36×20, POWER 22×22. Etykiety L / R pod PEAK usunięte.**
> Wysokości: gałki 54–100, przyciski 53–101, POWER 66–88 (środek 77 = środek panelu), wspólna linia podpisów **104 px**.

| plik | px logiczne | plik @3x | do czego | osadzenie |
|---|---|---|---|---|
| `band_blue.png` | 668 × 24 | 2004 × 72 | Dolny pas (INT / PROGRAM SELECT / BYPASS) | kotwica (292,126) |
| `btn_blank.png` | 36 × 20 | 108 × 60 | Pusty przycisk — **36 × 20** (pod STORE / RESET) | kotwica (694,53) i (694,81) |
| `btn_blank_pressed.png` | 40 × 22 | 120 × 66 | Pusty przycisk wciśnięty | stan :active |
| `btn_down.png` | 26 × 20 | 78 × 60 | Przycisk PROGRAM ▼ — 26 × 20 | kotwica (660,81) |
| `btn_down_pressed.png` | 28 × 22 | 84 × 66 | PROGRAM ▼ wciśnięty | stan :active |
| `btn_up.png` | 26 × 20 | 78 × 60 | Przycisk PROGRAM ▲ — **26 × 20** | kotwica (660,53) |
| `btn_up_pressed.png` | 28 × 22 | 84 × 66 | PROGRAM ▲ wciśnięty | stan :active |
| `digit_0.png` | 42 × 60 | 126 × 180 | cyfra 7-seg (sprite 30×48 + 6 px marginesu na poświatę) | cyfra na (x0−6, y0−6) |
| `digit_1.png` | 42 × 60 | 126 × 180 | cyfra 7-seg (sprite 30×48 + 6 px marginesu na poświatę) | cyfra na (x0−6, y0−6) |
| `digit_2.png` | 42 × 60 | 126 × 180 | cyfra 7-seg (sprite 30×48 + 6 px marginesu na poświatę) | cyfra na (x0−6, y0−6) |
| `digit_3.png` | 42 × 60 | 126 × 180 | cyfra 7-seg (sprite 30×48 + 6 px marginesu na poświatę) | cyfra na (x0−6, y0−6) |
| `digit_4.png` | 42 × 60 | 126 × 180 | cyfra 7-seg (sprite 30×48 + 6 px marginesu na poświatę) | cyfra na (x0−6, y0−6) |
| `digit_5.png` | 42 × 60 | 126 × 180 | cyfra 7-seg (sprite 30×48 + 6 px marginesu na poświatę) | cyfra na (x0−6, y0−6) |
| `digit_6.png` | 42 × 60 | 126 × 180 | cyfra 7-seg (sprite 30×48 + 6 px marginesu na poświatę) | cyfra na (x0−6, y0−6) |
| `digit_7.png` | 42 × 60 | 126 × 180 | cyfra 7-seg (sprite 30×48 + 6 px marginesu na poświatę) | cyfra na (x0−6, y0−6) |
| `digit_8.png` | 42 × 60 | 126 × 180 | cyfra 7-seg (sprite 30×48 + 6 px marginesu na poświatę) | cyfra na (x0−6, y0−6) |
| `digit_9.png` | 42 × 60 | 126 × 180 | cyfra 7-seg (sprite 30×48 + 6 px marginesu na poświatę) | cyfra na (x0−6, y0−6) |
| `digit_dash.png` | 42 × 60 | 126 × 180 | cyfra 7-seg (sprite 30×48 + 6 px marginesu na poświatę) | cyfra na (x0−6, y0−6) |
| `knob_cap_38.png` | 38 × 38 | 114 × 114 | Kapsel gałki parametru — 38 px, wskazanie do góry | ring +7 px, obrót −140°+w×280° |
| `knob_cap_46.png` | 46 × 46 | 138 × 138 | Kapsel dużej gałki — 46 px, wskazanie do góry | ring +7 px, obrót −140°+w×280° |
| `knob_ring_52.png` | 52 × 52 | 156 × 156 | Pierścień skali gałki parametru — **52 px** (DELAY / DECAY / LEVEL) | kotwica (742|800|858, 50) |
| `knob_ring_60.png` | 60 × 60 | 180 × 180 | Pierścień skali dużej gałki — **60 px** (INPUT / MIX) | kotwica (63,44) i (160,44) |
| `led_off.png` | 21 × 21 | 63 × 63 | Dioda zgaszona | kropka na (x+7, y+7) |
| `led_on.png` | 21 × 21 | 63 × 63 | Dioda zapalona (kropka 7 px + 7 px marginesu) | kropka na (x+7, y+7) |
| `legend.png` | 140 × 86 | 420 × 258 | Legenda kategorii 1-20 … 71-99 | kotwica (528,40) |
| `panel_plate.png` | 1000 × 162 | 3000 × 486 | Płyta czołowa 1U: blacha + uszy rackowe + 4 otwory (**powrót do wersji sprzed zdjęcia — runda 10**) | tło, kotwica (0,0) |
| `power_off.png` | 22 × 22 | 66 × 66 | Włącznik POWER — bypass (niebieska obwódka + glow) | kotwica (920,66) |
| `power_on.png` | 22 × 22 | 66 × 66 | Włącznik POWER — **22 × 22**, normalny | kotwica (920,66) |
| `screen_frame.png` | 98 × 74 | 294 × 222 | Bezel wyświetlacza: ciemny plastik 5 px, jasna górna krawędź, cień wnęki, środek przezroczysty (v3) | kotwica (330,41) |
| `screen_glare.png` | 88 × 64 | 264 × 192 | Refleks światła na szybie | kotwica (425,45), nad cyframi |
| `screen_glass.png` | 88 × 64 | 264 × 192 | Szyba: **przyciemnione** tło (RGB ×0.34 + winieta) pod cyfry (v3) | kotwica (335,46) |
| `screen_glow.png` | 170 × 146 | 510 × 438 | Miękka czerwona poświata pod wyświetlaczem | środek na ramce → (384,4) |
| `seg_glow.png` | 44 × 30 | 132 × 90 | Rozmyta poświata segmentu (bloom) | pod segmentem |
| `seg_h_off.png` | 22 × 6 | 66 × 18 | Segment poziomy — zgaszony (duch) | skalowalny |
| `seg_h_on.png` | 22 × 6 | 66 × 18 | Segment poziomy — świecący | skalowalny |
| `seg_v_off.png` | 6 × 20 | 18 × 60 | Segment pionowy — zgaszony (duch) | skalowalny |
| `seg_v_on.png` | 6 × 20 | 18 × 60 | Segment pionowy — świecący | skalowalny |
| `strip_line.png` | 668 × 4 | 2004 × 12 | Cienka niebieska linia nad sekcją środkową | kotwica (292,26) |
| `wordmark.png` | 140 × 22.8 | 840 × 137 | Logo `REV1.00` wycięte z referencji (foto) + wycentrowany `DIGITAL REVERBERATOR` | kotwica (186,50) |

## Montaż (identycznie w HTML i w JUCE)

1. Tło: `panel_plate.png` na (0,0), rozciągnięte do 1008 × 162 px.
2. Wyświetlacz: `screen_glow` (0.30) → `screen_frame` (bezel) → `screen_glass` (ciemna szyba) → cyfry → `screen_glare` (0.22).
3. Cyfry: sprite 42×60 z 6 px marginesu; w szybie 88×64 pierwsza stoi na (10,8), druga +38 px.
4. Gałki: `knob_ring_60` + `knob_cap_46` (+7 px) dla INPUT/MIX; `knob_ring_52` + `knob_cap_38` (+7 px) dla DELAY/DECAY/LEVEL. Kapsel obracany `−140° + wartość × 280°`.
5. Diody: plik 21×21 z 7 px marginesu — dla kropki na (214,32) wstaw plik na (207,25).
6. STORE / RESET: korpus `btn_blank.png`, napis dorysowywany fontem (można tłumaczyć / zmieniać).
7. POWER: `power_on.png` / `power_off.png` na (920,66), napis `POWER` wyśrodkowany pod przyciskiem na (906,91).

## Pliki pomocnicze

- `_sheet.png` — arkusz podglądowy wszystkich assetów.
- `_demo_composed.png` — panel złożony **wyłącznie** z tych PNG-ów (dowód zgodności).
- `demo_build.html` — montaż w HTML (podmień pliki i odśwież).
- `../tools/make_assets.py` — generator assetów, `../tools/make_demo.py` — generator montażu.

## Paleta

| element | kolor |
|---|---|
| blacha | `#0a0a0c` → `#17171b` |
| pasek niebieski | `#7f92f0` |
| pas dolny | `#9aa9ff` → `#7185f2` → `#5d6fe0` |
| legenda | `#b7c4ff` / `#ccd5ff` |
| segment świecący | `#ff2626` |
| segment zgaszony | `#5c1620` |
| szyba | `#4c0810` → `#120206` |
| diody | `#ff2222` + glow `rgba(255,40,40,.55)` |
| tekst | `#e9e9ee` / `#b6b6c0` / `#8d8d97` |
---

## v3 — generator
`python3 tools/make_assets_v3.py` odtwarza `screen_frame.png` (bezel) i przyciemnia
`screen_glass.png`.
`python3 tools/make_wordmark_photo.py` odtwarza logo z referencji
(`uploads/image_98de6124 (1).png`): próg >215 → wycięcie białego napisu → skalowanie LANCZOS
→ wycentrowany podpis. `tools/make_wordmark_logo.py` to starszy wariant konturowy (nieużywany).

`python3 tools/make_bands_flat.py` — paski `band_blue.png` i `strip_line.png`
w płaskim kolorze `#2765FA` (linia dodatkowo z wygaszeniem na końcach).

## v4 — tło płyty z referencji (runda 9, WYCOFANE w rundzie 10)
> Uwaga: obecnie używana jest **stara** płyta (`mockup/checkpoints/pre-photo-plate/panel_plate_OLD.png`, 3000 × 486).
> Poniższy generator zostaje w repo, ale nie jest uruchamiany przy budowaniu assetów.

`python3 tools/make_plate_from_photo.py` → `assets/panel_plate.png` (3024 × 486).
Źródło: `uploads/image-17.png` (2048 × 1152). Skrypt:
1. kadruje metalowy fragment panelu `CROP = (28,100,2016,950)`,
2. mierzy pionowy i poziomy profil jasności tylko na odsłoniętym metalu (maski `BOXES`
   + piksele > 105 odrzucone),
3. bierze czysty fragment faktury `PATCH = (1300,150,1795,380)` i normalizuje go
   wysokoprzepustowo (Gauss 36 px) → samo włókno szczotkowania,
4. kafelkuje fakturę lustrzanie na 3024 × 486 i moduluje ją profilem jasności
   (jasna krawędź u góry, przyciemnienie dołem, łagodna winieta pozioma),
5. normalizuje środek panelu do ≈ 27/255 (blacha ciemna, ale faktura widoczna).

Szczegóły/`BOXES` (prostokąty elementów do wycięcia) są w skrypcie — przy zmianie
referencji wystarczy poprawić kadr, patch i listę masek.

## v5 — antyaliasing elementów wektorowych (runda 11)
W JUCE `Graphics::drawRect`, `fillRect` i `drawLine` **nie są antyaliasowane** (rysują po pikselach).
Dlatego w `paintDock` cienkie ramki i linie idą przez ścieżki:
```cpp
auto aaStroke = [&g] (juce::Rectangle<float> r, float th)
{ juce::Path p; p.addRectangle (r); g.strokePath (p, juce::PathStrokeType (th)); };
auto aaFill   = [&g] (juce::Rectangle<float> r)
{ juce::Path p; p.addRectangle (r); g.fillPath (p); };
```
Zamienione: ramka listy presetów (`drawRect` → `aaStroke`), separator w ramce strzałek
◀ ▶ i separator kolumn w liście (`fillRect` → `aaFill` / `fillPath`).
`fillRoundedRectangle` / `drawRoundedRectangle` (przyciski, dok, aktywny wiersz) i `strokePath`
(łuki gałek) są antyaliasowane z natury.

## Jeden niebieski — `#2765FA`
`kBlue (0xff2765fa)` na poziomie pliku: **ramka `LISTA 99`, pas `PROGRAM SELECT`, cienka linia,
łuki gałek**. Lista programów (ramka `#3b4763`, aktywny wiersz `#2a3450` + pasek `#8b9bf6`)
zostaje przygaszona — decyzja z rundy 12.
