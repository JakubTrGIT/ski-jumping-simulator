# Rozbudowana symulacja sezonu PŚ w skokach narciarskich z dynamicznym modelem formy zawodników i warunków wiatrowych

Symulator sezonu Pucharu Świata w skokach narciarskich napisany w C++23. Program wykorzystuje metodę Monte Carlo do szacowania szans zawodników na Kryształową Kulę, podium i liczbę zwycięstw w 27-konkursowym kalendarzu. Parametry startowe skoczków wyznaczane są przez skrypt w Pythonie na podstawie oficjalnych wyników z bazy FIS.

## Możliwości programu

- symulacja pełnego sezonu - 27 konkursów indywidualnych wraz z kwalifikacjami, dwiema seriami i punktacją Pucharu Świata,
- liczba zakwalifikowanych do konkursu zależna od rodzaju obiektu - 50 skoczków na skoczni dużej i normalnej, 40 skoczków na skoczni mamuciej,
- ciągła zmiana warunków wiatrowych między kolejnymi skokami w określonym przedziale (w celu uniknięcia drastycznych zmian kierunku i siły wiatru) modelowana procesami autoregresyjnymi AR(1),
- wahania formy zawodników w trakcie sezonu modelowane procesami autoregresyjnymi AR(1),
- dobór belki bazowej przed serią, dynamiczne korekty rozbiegu po dalekich skokach (powyżej 98,5% rozmiaru skoczni) oraz oceny od 5 sędziów z odrzuceniem skrajnych not. Noty za styl zależą także od odległości - krótkie skoki są niżej punktowane, tak samo lądowania kilka metrów za HS (w rzeczywistości często lądowane na dwie nogi czy podparte),
- trzy tryby działania z linii poleceń: zbiorcza symulacja Monte Carlo z eksportem do CSV, podgląd przebiegu jednego sezonu (`--sample`) oraz pełny protokół z pojedynczego konkursu (`--comp`).

## Wymagania i kompilacja

Wymagane narzędzia:
- kompilator wspierający standard **C++23** (GCC/MinGW, Clang lub MSVC),
- **CMake** $\ge 3.20$,
- opcjonalnie – **Python 3.10+** do ponownego pobrania i przeliczenia danych wejściowych z bazy FIS.

Kompilacja z poziomu głównego katalogu projektu:

```bash
# Windows 
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Linux / macOS
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```
Plik wykonywalny powstaje jako `build/ski_sim.exe`.

## Architektura projektu

Przygotowanie danych i silnik symulacyjny są od siebie oddzielone. Kod jest podzielony na osobne moduły, które mają różne przeznaczenia i odpowiadają kolejnym etapom: od symulacji pojedynczego skoku (`jump_simulator`), przez zawody (`competition_simulator`) i cały sezon (`season_simulator`), po agregację Monte Carlo (`monte_carlo`), obsługę CSV (`csv_loader`) oraz formatowanie wyjścia w konsoli (`print`). 

```text
ski-jumping-simulator/
├── CMakeLists.txt
├── data/
│   ├── athletes.csv
│   ├── athletes_current.csv
│   ├── athletes_historical.csv
│   ├── calendar.csv
│   └── hills.csv
├── include/
│   ├── competition_simulator.hpp
│   ├── csv_loader.hpp
│   ├── jump_simulator.hpp
│   ├── models.hpp
│   ├── monte_carlo.hpp
│   ├── print.hpp
│   └── season_simulator.hpp
├── src/
│   ├── competition_simulator.cpp
│   ├── csv_loader.cpp
│   ├── jump_simulator.cpp
│   ├── main.cpp
│   ├── monte_carlo.cpp
│   ├── print.cpp
│   └── season_simulator.cpp
└── scripts/
    └── fis_data.py
```
*Do utworzenia skryptu pobierającego dane (`scripts/fis_data.py`) oraz przy formatowaniu tabel i protokołów konkursowych (`include/print.hpp`, `src/print.cpp`) wykorzystano narzędzia AI. Wygenerowany kod został przejrzany, przetestowany i dostosowany do reszty projektu.*


## Uruchamianie i parametry wiersza poleceń

Program należy uruchamiać z głównego folderu repozytorium (ścieżki domyślne wskazują na katalogi `data/` i `output/`).

| Flaga | Opis | Domyślnie |
| :--- | :--- | :--- |
| `--athletes <plik>` | Plik CSV z zawodnikami | `data/athletes_current.csv` |
| `--output <plik>` | Wyjściowy CSV z wynikami Monte Carlo | `output/monte_carlo_results.csv` |
| `--simulations <N>` | Liczba symulowanych sezonów | `1000` |
| `--seed <liczba>` | Ziarno generatora `std::mt19937` | losowe |
| `--sample` | Wypisuje TOP 3 z każdego konkursu w 1 przykładowym sezonie | wyłączone |
| `--comp <skocznia>` | Symuluje 1 konkurs na danej skoczni i drukuje pełny protokół | wyłączone |

Przykłady uruchomienia:

```powershell
# Domyślne uruchomienie
.\build\ski_sim.exe

# Symulacja Monte Carlo dla obu zestawów danych
.\build\ski_sim.exe --athletes data/athletes_historical.csv --output output/mc_historical.csv --simulations 1000 --seed 42 --sample
.\build\ski_sim.exe --athletes data/athletes_current.csv --output output/mc_current.csv --simulations 1000 --seed 42 --sample

# Protokół pojedynczego konkursu
.\build\ski_sim.exe --athletes data/athletes_current.csv --comp Planica --seed 42
```

## Pliki wejściowe i wyjściowe

Przykładowe dane wejściowe znajdują się w folderze `data/`:
- `data/hills.csv` - parametry skoczni PŚ (id, nazwa, kraj, typ skoczni, punkt `K`, rozmiar `HS`, punkty za metr oraz współczynniki wiatru `wind_factor_head` i `wind_factor_tail`) - plik utworzony ręcznie, na podstawie oficjalnych danych FIS z protokołów konkursowych,
- `data/calendar.csv` - kalendarz 27 konkursów indywidualnych obecnego sezonu (2026/27),
- `data/athletes_historical.csv` - baza zawodników z sezonów 2024/25 (waga 30%) i 2025/26 (waga 70%),
- `data/athletes_current.csv` - baza aktywnych zawodników łącząca sezon 2026/27 (stan na 13.12.2026 z uwzględnieniem niedzielnego konkursu w Titisee-Neustadt) z bazą historyczną (30%),
- `data/athletes.csv` - mniejszy plik z danymi przykładowymi, używany podczas testowania działania kodu na etapie jego tworzenia.

Plik wyjściowy (`output/monte_carlo_results.csv` lub ścieżka z `--output`) zawiera pełne zestawienie wyników dla całej stawki: średnią liczbę punktów PŚ, procent wygranych Kryształowych Kul, procent miejsc w TOP 3 generalki oraz średnią liczbę zwycięstw i podiów.

## Model i założenia

**Wiatr – AR(1)**  
Przed konkursem losowany jest wiatr bazowy $w_{\text{base}} \sim \mathcal{N}(0,\ 0{,}7^2)$ w zakresie $[-1{,}8,\ 1{,}8]\ \text{m/s}$. Przed każdym kolejnym skokiem warunki zmieniają się w sposób ciągły:

$$w_t = w_{\text{base}} + 0{,}7 \cdot (w_{t-1} - w_{\text{base}}) + \varepsilon_t, \quad \varepsilon_t \sim \mathcal{N}(0,\ 0{,}25^2)$$

Wartość jest przycinana do $[-2{,}5,\ 2{,}5]\ \text{m/s}$. Rekompensata punktowa korzysta z osobnych przeliczników dla wiatru pod narty i w plecy przypisanych do konkretnej skoczni w `hills.csv`.

**Forma w sezonie – AR(1)**  
Każdy zawodnik zaczyna sezon z $f_0 = 0$. Po każdym konkursie forma aktualizuje się według wzoru:

$$f_{t+1} = \text{clamp}\big(0{,}88 \cdot f_t + \eta_t,\ -0{,}045,\ 0{,}045\big), \quad \eta_t \sim \mathcal{N}(0,\ 0{,}011^2)$$

Stacjonarne odchylenie standardowe wynosi ok. $0{,}023$, co pozwala odtworzyć kilkukonkursowe serie lepszej lub słabszej dyspozycji bez rozbijania realizmu klasyfikacji generalnej.

**Odległość, belka i styl**  
Punkt odniesienia na skoczni to $D_{\text{ref}} = K + \alpha (HS - K)$ ($\alpha = 0{,}35$ dla NH/LH, $0{,}55$ dla FH). Odległość skoku wyznaczana jest jako:

$$D = D_{\text{ref}} \cdot S + \Delta D_{\text{wind}} + \Delta D_{\text{base gate}} + \Delta D_{\text{jury gate}}$$

gdzie $S \sim \mathcal{N}(\text{base skill} + f_t + \text{flying bonus},\ \text{consistency}^2)$. Belka bazowa kompensuje 85% wpływu wiatru bazowego (limit $\pm 12\%$ HS, zero punktów rekompensaty). W trakcie serii jury może obniżyć rozbieg do 4 stopni po przekroczeniu $98{,}5\%$ HS i podnieść go z powrotem przy osłabieniu wiatru. Lądowanie przed punktem K lub za HS obniża noty za styl.

**Uproszczenia**
- Przeliczniki za zmianę belki w trakcie serii są uśrednione dla kategorii skoczni (`1,8 m` na normalnej, `2,3 m` na dużej, `4,5 m` na mamuciej), zamiast indywidualnych wartości z homologacji każdego obiektu.
- Wszystkie zawody mają ten sam format - bez par KO w Turnieju Czterech Skoczni, dyskwalifikacji sprzętowych i kontuzji.
- Dane pochodzą wyłącznie z konkursów PŚ, więc debiutanci nie mają historii i są zaniżani przez wygładzanie `+5`. W pliku `athletes_historical.csv` mogą pojawiać się też zawodnicy nieaktywni w sezonie 2026/27 (dopiero `athletes_current.csv` zawęża listę do skoczków startujących tej zimy).

## Dane wejściowe (`scripts/fis_data.py`)

Skrypt pobiera wyniki indywidualnych konkursów PŚ z `fis-ski.com` dla sezonów 2024/25, 2025/26 oraz początku 2026/27 (stan na 15.12.2026). Surowe dane zapisywane są w lokalnym cache (`data/fis_raw_cache.csv`, wykluczonym w `.gitignore`), więc kolejne przeliczenia parametrów nie wymagają ponownego scrapowania.

Średnia punktowa zawodnika w sezonie jest wygładzana przez dodanie 5 wirtualnych startów:

$$\bar{p} = \frac{\sum \text{punkty}}{\text{liczba startów} + 5}$$

Ogranicza to wpływ pojedynczych wyskoków przy małej liczbie występów. Średnia punktowa mapowana jest na `base_skill` w przedziale $[0{,}925,\ 1{,}055]$, odchylenie standardowe miejsc wyznacza `consistency`, a różnica wyników na mamutach względem pozostałych skoczni daje `flying_bonus`.

## Przykładowe wyniki

### Monte Carlo: 1000 sezonów (`--seed 42`)

**Wariant `historical` (70% sezon 2025/26 + 30% sezon 2024/25)**

| Poz. | Zawodnik | Śr. pkt | Kula % | Top 3 % | Śr. zwyc. |
| :---: | :--- | :---: | :---: | :---: | :---: |
| 1 | Domen Prevc | 1831.1 | 87.0% | 98.6% | 10.6 |
| 2 | Daniel Tschofenig | 1151.3 | 6.5% | 61.2% | 2.9 |
| 3 | Jan Hörl | 1077.6 | 3.3% | 53.6% | 2.5 |
| 4 | Ryōyū Kobayashi | 964.3 | 1.5% | 37.1% | 1.9 |
| 5 | Anže Lanišek | 879.1 | 1.6% | 27.2% | 1.4 |
| 6 | Ren Nikaidō | 675.6 | 0.1% | 7.1% | 0.9 |
| 7 | Johann A. Forfang | 637.6 | 0.0% | 5.6% | 0.9 |
| 8 | Stefan Kraft | 615.7 | 0.0% | 5.0% | 0.6 |
| 9 | Stephan Embacher | 528.1 | 0.0% | 1.5% | 0.5 |
| 10 | Philipp Raimund | 473.8 | 0.0% | 0.9% | 0.4 |

**Wariant `current` (70% sezon 2026/27 + 30% baza historyczna)**

| Poz. | Zawodnik | Śr. pkt | Kula % | Top 3 % | Śr. zwyc. |
| :---: | :--- | :---: | :---: | :---: | :---: |
| 1 | Stephan Embacher | 1359.0 | 63.3% | 88.5% | 5.7 |
| 2 | Ryōyū Kobayashi | 897.1 | 9.8% | 41.6% | 2.2 |
| 3 | Jan Hörl | 824.1 | 5.6% | 30.5% | 1.8 |
| 4 | Anže Lanišek | 808.1 | 5.7% | 29.3% | 1.6 |
| 5 | Marius Lindvik | 746.4 | 3.4% | 21.6% | 1.5 |
| 6 | Maximilian Ortner | 733.2 | 3.5% | 21.8% | 1.4 |
| 7 | Domen Prevc | 710.9 | 2.1% | 17.9% | 1.7 |
| 8 | Ren Nikaidō | 676.9 | 2.0% | 13.4% | 1.2 |
| 9 | Daniel Tschofenig | 628.4 | 1.4% | 11.3% | 1.0 |
| 10 | Raffael Zimmermann | 611.7 | 1.3% | 9.0% | 1.1 |

W wariancie historycznym wyraźnie dominuje Domen Prevc (87% szans na Kulę po sezonie 2025/26). Po dołożeniu danych z obecnej zimy (70% wagi) na prowadzenie wychodzi Stephan Embacher (63.3%), a stawka za jego plecami robi się znacznie ciaśniejsza – wynika to częściowo z wyrównanego początku sezonu, a częściowo z wygładzania `+5`, które na mniejszej próbie konkursów mocniej spłaszcza różnice w `base_skill`. Próbna symulacja dla `100 000` sezonów potwierdziła zbieżność wyników (kolejność TOP 14 bez zmian, różnice w szansach na Kulę poniżej 0,5 p.p.).

### Fragment protokołu pojedynczego konkursu (`--comp Planica`)

```text
===========================================================================================================================
PROTOKOL KONKURSU: Planica | K-200 / HS-240 | Wiatr bazowy: +0.26 m/s | Korekta belki bazowej: -2.6 m
===========================================================================================================================
Lp | Zawodnik             | S |   Odl. | Wiatr | Pkt W | Bl | Pkt B | Noty sedziowskie         | Styl | Seria | Razem |  PS
---------------------------------------------------------------------------------------------------------------------------
 1 | S. Embacher      AUT | 1 | 237.5m | +0.70 | -10.1 |  0 |  +0.0 | 18.5 18.5 17.5 17.5 18.0 | 54.0 | 208.9 | 409.7 | 100
   |                      | 2 | 216.0m | -0.10 |  +2.2 | -1 |  +5.4 | 18.0 19.0 18.0 18.0 17.5 | 54.0 | 200.8 |       |
---------------------------------------------------------------------------------------------------------------------------
 2 | M. Lindvik       NOR | 1 | 219.0m | -0.44 |  +9.5 |  0 |  +0.0 | 18.0 17.5 18.5 18.0 17.5 | 53.5 | 205.8 | 408.0 |  80
   |                      | 2 | 218.0m | -0.10 |  +2.2 | -1 |  +5.4 | 17.5 18.0 17.5 17.5 18.0 | 53.0 | 202.2 |       |
---------------------------------------------------------------------------------------------------------------------------
 3 | I. Langmo        NOR | 1 | 216.0m | +0.42 |  -6.0 |  0 |  +0.0 | 17.5 18.0 18.0 18.0 18.0 | 54.0 | 187.2 | 404.5 |  60
   |                      | 2 | 244.0m | +0.42 |  -6.0 |  0 |  +0.0 | 17.0 17.0 16.5 17.0 16.5 | 50.5 | 217.3 |       |
---------------------------------------------------------------------------------------------------------------------------
 4 | R. Kobayashi     JPN | 1 | 221.0m | +0.45 |  -6.5 | -1 |  +5.4 | 17.0 18.0 18.5 17.5 18.0 | 53.5 | 197.6 | 385.3 |  50
   |                      | 2 | 208.0m | +0.09 |  -1.3 | -1 |  +5.4 | 18.0 18.0 17.5 18.0 18.5 | 54.0 | 187.7 |       |
---------------------------------------------------------------------------------------------------------------------------
 5 | C. Aigner        AUT | 1 | 215.0m | +0.51 |  -7.3 | -1 |  +5.4 | 17.5 17.5 17.5 17.5 18.0 | 52.5 | 188.6 | 384.3 |  45
   |                      | 2 | 217.0m | +0.18 |  -2.6 | -1 |  +5.4 | 17.0 17.5 17.5 17.5 17.5 | 52.5 | 195.7 |       |
===========================================================================================================================
...
---------------------------------------------------------------------------------------------------------------------------
28 | P. Zyla          POL | 1 | 194.0m | -0.12 |  +2.6 | -1 |  +5.4 | 17.5 18.0 17.5 16.5 16.0 | 51.5 | 172.3 | 342.2 |   3
   |                      | 2 | 201.0m | +0.23 |  -3.3 |  0 |  +0.0 | 17.0 17.5 18.0 17.0 17.5 | 52.0 | 169.9 |       |    
---------------------------------------------------------------------------------------------------------------------------
29 | I. Mizernykh     KAZ | 1 | 202.5m | +0.14 |  -2.0 | -1 |  +5.4 | 18.0 17.0 18.0 17.0 17.5 | 52.5 | 178.9 | 339.6 |   2
   |                      | 2 | 193.5m | +0.21 |  -3.0 |  0 |  +0.0 | 17.0 15.5 17.5 17.0 17.5 | 51.5 | 160.7 |       |    
---------------------------------------------------------------------------------------------------------------------------
30 | P. Paschke       GER | 1 | 193.0m | -0.62 | +13.4 |  0 |  +0.0 | 16.0 17.0 16.0 16.5 17.0 | 49.5 | 174.5 | 327.7 |   1
   |                      | 2 | 188.0m | +0.13 |  -1.9 |  0 |  +0.0 | 16.5 17.0 16.5 16.5 16.0 | 49.5 | 153.2 |       |    
---------------------------------------------------------------------------------------------------------------------------
----------------------------------------- POZA SERIA FINALOWA (31-40) -----------------------------------------
31 | T. Frantz        USA | 1 | 192.0m | -0.28 |  +6.0 | -1 |  +5.4 | 17.0 16.5 17.5 16.5 16.5 | 50.0 | 171.8 | 171.8 |   -
32 | A. Gundersrud    NOR | 1 | 198.0m | -0.09 |  +1.9 |  0 |  +0.0 | 17.0 17.0 17.5 17.0 18.0 | 51.5 | 171.0 | 171.0 |   -
33 | J. Chervet       FRA | 1 | 192.5m | -0.15 |  +3.2 | -1 |  +5.4 | 17.0 16.5 16.5 17.0 16.5 | 50.0 | 169.6 | 169.6 |   -
34 | R. Imhof         SUI | 1 | 197.5m | -0.03 |  +0.6 |  0 |  +0.0 | 17.5 18.0 17.0 17.5 17.0 | 52.0 | 169.6 | 169.6 |   -
35 | V. Zografski     BUL | 1 | 196.5m | +0.31 |  -4.5 | -1 |  +5.4 | 16.5 18.0 17.0 17.0 17.5 | 51.5 | 168.2 | 168.2 |   -
36 | P. Wasek         POL | 1 | 196.5m | +0.35 |  -5.0 | -1 |  +5.4 | 16.5 17.5 17.0 17.0 17.5 | 51.5 | 167.7 | 167.7 |   -
37 | M. Kot           POL | 1 | 190.0m | -0.11 |  +2.4 | -1 |  +5.4 | 16.5 16.5 17.0 16.0 16.0 | 49.0 | 164.8 | 164.8 |   -
38 | E. Nousiainen    FIN | 1 | 191.5m | +0.22 |  -3.2 | -1 |  +5.4 | 16.5 16.5 17.0 16.5 16.0 | 49.5 | 161.5 | 161.5 |   -
39 | M. Ortner        AUT | 1 | 185.0m | -0.35 |  +7.6 |  0 |  +0.0 | 16.5 16.5 17.0 16.0 16.5 | 49.5 | 159.1 | 159.1 |   -
40 | K. Vagul         EST | 1 | 177.0m | -0.22 |  +4.8 | -1 |  +5.4 | 15.0 15.5 15.5 15.0 15.5 | 46.0 | 148.6 | 148.6 |   -
===========================================================================================================================

```

Widać tu działanie mechanizmu belki i kar za styl: po skoku I. Langmo na 244.0 m (4 m za HS) jego noty spadają do 50.5 pkt, a jury obniża belkę (`Bl = -1`, `+5.4 pkt`) kolejnym zawodnikom. Podobnie przy krótkich skokach zawodników, którzy nie dostali się do drugiej serii - noty za styl są niższe.


## Dalsze plany na rozwój projektu

- **Turniej Czterech Skoczni (system KO)** - obsługa rywalizacji w parach, 5 Lucky Loserów oraz osobna klasyfikacja sumująca punkty z 4 konkursów,
- **Indywidualna historia zawodników** - pobieranie pełnych profili startowych skoczków z bazy FIS z uwzględnieniem Pucharu Kontynentalnego, FIS Cup i Letniego Grand Prix (przeliczanych odpowiednią wagą rangi zawodów), co wyeliminuje problem braku danych dla debiutantów w PŚ,
- **Klasyfikacja PŚ w Lotach Narciarskich** - wyodrębnienie osobnego rankingu dla konkursów na skoczniach mamucich i szacowanie szans na Małą Kryształową Kulę,
- **Indywidualne parametry homologacji i wiatr 2D** - przypisanie dokładnych przeliczników belki z homologacji FIS do każdej skoczni osobno oraz rozbudowa modelu wiatru o składową boczną.