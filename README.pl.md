# Radar Wi-Fi na M5Stack StopWatch

**Wersja 1.1 · Autor [globsoctech.com](https://globsoctech.com) · [English](README.md)**

Przejdź z zegarkiem od routera do biurka i posłuchaj, gdzie pikanie przyspiesza. Złoty znacznik na mapie wskazuje miejsce z najlepszym średnim sygnałem. W wybranym punkcie możesz też zmierzyć prędkość pobierania i wysyłania.

| Miernik | Mapa | Test łącza |
|:---:|:---:|:---:|
| ![Poziom sygnału](docs/meter-pl.png) | ![Mapa pomiarów](docs/map-pl.png) | ![Prędkość pobierania i wysyłania](docs/speed-pl.png) |

Zrzuty interfejsu pochodzą z symulatora i pokazują przykładowe dane. Program skompilowano dla ESP32-S3. Pomiar radiowy, głośnik, wykrywanie ruchu i test łącza wymagają jeszcze sprawdzenia na fizycznym zegarku.

## Instalacja

Potrzebujesz **M5Stack StopWatch C152** z 16 MB flash, 8 MB PSRAM, kabla USB do transmisji danych oraz komputera. Wgranie programu zastępuje obecny firmware.

1. Pobierz **Code → Download ZIP** i rozpakuj archiwum. Otwórz folder z `platformio.ini` w VS Code z rozszerzeniem PlatformIO IDE lub użyj PlatformIO Core w terminalu. Zainstaluj też Git do pobrania bibliotek.
2. W terminalu PlatformIO uruchom `pio device list`. Sprawdź, który port znika po odłączeniu zegarka. Podłącz go ponownie. Zamknij monitory portu i zastąp `PORT` w poleceniach właściwą nazwą.
3. Zrób kopię pamięci w środowisku Python z zainstalowanym esptool 5. W Windows zamiast `python` możesz użyć `py`. Użyj nowej nazwy pliku poza repozytorium. Uruchamiaj polecenia pojedynczo. Kontynuuj tylko przy pamięci 16 MB i poprawnej weryfikacji. W razie błędu zatrzymaj się. Procedura jest przeznaczona do urządzeń bez szyfrowania pamięci i Secure Boot.

   ```sh
   python -m esptool --chip esp32s3 --port PORT flash-id
   python -m esptool --chip esp32s3 --port PORT read-flash 0 0x1000000 ../watch-backup.bin
   python -m esptool --chip esp32s3 --port PORT verify-flash 0 ../watch-backup.bin
   ```

4. W folderze projektu zbuduj program i wgraj go przez USB. Pierwsza kompilacja pobiera biblioteki. Nie odłączaj kabla podczas zapisu.

   ```sh
   pio run -e stopwatch
   pio run -e stopwatch -t upload --upload-port PORT
   ```

5. Wybierz sieć 2,4 GHz. Przyciski **PL / EN** znajdziesz pod listą sieci oraz w menu **…**. Zegarek zapamiętuje wybór po ponownym uruchomieniu.

Kopia może zawierać dane prywatne. Zachowaj ją lokalnie. Aby przywrócić ją na tym samym urządzeniu, użyj `python -m esptool --chip esp32s3 --port PORT write-flash 0 ../watch-backup.bin`. Polecenie ponownie zastępuje zawartość pamięci.

| Start | Sieć | Ustawienia |
|:---:|:---:|:---:|
| ![Ekran powitalny](docs/scan-pl.png) | ![Wybór sieci i języka](docs/list-pl.png) | ![Ustawienia i język](docs/options-pl.png) |

## Jak przeprowadzić pomiar

Podczas kalibracji trzymaj zegarek poziomo i nieruchomo. W czasie marszu kieruj górę ekranu przed siebie. Przy skręcie obróć również zegarek. Zatrzymaj się na 2–3 sekundy w każdym miejscu, aby zebrać kilka próbek.

- **Żółty przycisk A** lub ikona głośnika włącza i wyłącza pikanie. W menu **…** wybierzesz głośność. Przy mocniejszym sygnale dźwięki są wyższe i częstsze.
- **Niebieski przycisk B** lub środkowy przycisk na ekranie przełącza widok miernika i mapy.
- **Obwódka** zmienia długość i kolor. Wynik −45 dBm jest lepszy niż −75 dBm. Strzałka pokazuje trend ostatnich odczytów. U góry widać poziom baterii i informację o ładowaniu.
- **Niebieski punkt** oznacza przybliżoną pozycję. Złoty znacznik i TOP wskazują najlepsze pole z co najmniej dwiema próbkami. Puste miejsca nie mają pomiaru.
- **Mapa → Koryguj** pozwala wskazać pozycję i obrócić kierunek o 90°. Dotknij **Wznów**. Możesz też przełączyć kroki na ręczne w menu i wskazywać kolejne punkty przyciskiem **Pozycja**.
- **Test łącza → Podaj hasło → OK → Uruchom test** mierzy pobieranie i wysyłanie na zegarku. Dla sieci otwartej zostaw pole puste. Na czas testu zatrzymaj się.

## Ograniczenia i prywatność

Mapa opiera się na krokach i skrętach. Zegarek nie wykrywa ścian ani położenia routera. Ruchy dłoni mogą przesunąć trasę. W RAM mieści się 500 pól. Wyłączenie urządzenia, nowa mapa lub zmiana sieci usuwa pomiary. W sieci mesh pomiar dotyczy wybranego kanału aż do zaniku sygnału i ponownego skanowania. Początkowy kod regionu radia w `src/main.cpp` to NO (Norwegia). Przed użyciem w innym kraju sprawdź lokalne ustawienie.

Mierz własną sieć lub sieć, na której pomiar masz zgodę. Sama mapa nie wymaga hasła. Hasło do testu pozostaje w RAM do ponownego otwarcia klawiatury, zmiany sieci lub restartu. Wpisywanie przez USB działa tylko przy otwartej klawiaturze. Użyj zaufanego komputera.

Test korzysta z NTP i [Cloudflare](https://github.com/cloudflare/speedtest). Pobiera 1 MB i wysyła 0,5 MB danych testowych plus narzut protokołów. Usługa widzi publiczny adres IP. Mapa i hasło nie są częścią przesyłanego testu. Szybkość zależy od sprzętu, TLS i opóźnień. Nie jest to pomiar maksymalnej przepustowości łącza operatora.

Kod projektu jest udostępniony na [licencji MIT](LICENSE). Glify Lato podlegają [SIL OFL 1.1](OFL.txt). Biblioteki oraz publiczne certyfikaty TLS zachowują odrębne warunki.
