# Muuntaja 0.1.0

Kahdeksanääninen hurinasoitin soinnuille ja hitaille kuvioille. Pohjana on Newstuffin Voimalasta irrotettu muuntajan hurina ja Iltavirta-kokeilun viisi säädintä. Valokaari, releet ja Geiger jäivät Voimalaan. Muuntaja toimii itsenäisesti ja VST3-instrumenttina.

## Windows x64

Pura GitHub Actionsin Muuntaja-Windows-paketti.

* Avaa Muuntaja.exe ja valitse MIDI-koskettimisto ääniasetuksissa. Voit myös soittaa hiirellä paneelin koskettimilla.
* Kopioi koko Muuntaja.vst3-kansio hakemistoon `C:\Program Files\Common Files\VST3\`. Käynnistä Renoise tai skannaa VST3-instrumentit uudelleen.
* Kokeile hidasta G–C–E–C-kuviota. Anna sävelten jäädä päällekkäin ja vaihda Perusäänestä Iltavirtaan. Pedaali toimii MIDI CC64:llä ja sävelpyörän alue on ±2 puolisävelaskelta.

## Paneeli

Äänensävyvalikko muuttaa vain ylärivin nuppeja. Kaksoisnapsautus palauttaa yhden säätimen alkuarvoon. Kaikki yhdeksän säädintä voi automatisoida ja niiden asennot tallentuvat isännän projektiin.

| Säädin | Mitä kannattaa kuunnella |
| --- | --- |
| Hehku | Pitkään soivan soinnun yläsävelet kirkastuvat vähitellen. |
| Kytkentä | Yhtä aikaa soivat äänet vaikuttavat toistensa parillisiin yläsäveliin. |
| Jälkimagnetismi | Sävelen vapauttamisen jälkeen esiin nousee vaimea jälkisointi. |
| Verkkojännite | Sävelkorkeus ja voimakkuus vaeltavat hitaasti yhdessä. |
| Kuormitus | Särö ja pehmeä puristus kasvavat, kun sointuun lisätään säveliä. |

Nousu ja Hiipuminen ovat eksponentiaalisen verhokäyrän aikavakioita. Leveys säätää äänten hajontaa stereokuvassa. Taso ohjaa lähtövahvistusta ennen pehmeää huippujen rajoitusta. Kuorma-mittari seuraa lähdön huipputasoa.

| Äänensävy | Kohta Iltavirta-demossa |
| --- | --- |
| Perusääni | 0 s |
| Hehku | 15 s |
| Iltavirta | 32 s |
| Täysi kuorma | 57 s |
| Jälki | 68 s |

Valinnat palauttavat säätimien asennot. Soitettujen nuottien historia, lämpeneminen ja jälkisointi kehittyvät soiton mukana.

## Kääntäminen ja testit

CMake 3.22+, Visual Studio 2022 tai uudempi ja C++17. CMake hakee JUCE-kirjaston ensimmäisellä kerralla.

```sh
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```

RenderTest tarkistaa MIDI-ajoituksen, tilan palautuksen ja nuotin sammumisen sekä piirtää käyttöliittymän tiedostoon build/Muuntaja.png.

Äänimoottorin voi testata ilman JUCEa myös Linuxissa.

```sh
g++ -std=c++17 -O2 tests/Engine.cpp -o build-engine && ./build-engine
```
