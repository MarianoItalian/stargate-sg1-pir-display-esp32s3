# Uzgodniony pinout — Stargate SG-1 PIR Display (ESP32-S3)

## Status

To jest **proponowany pinout GPIO**. Przypisania GPIO poniżej nie oznaczają, że przewody zostały fizycznie podłączone lub potwierdzone. V04 zapisuje dla MAX98357A zewnętrzny rezystor pull-up 10 kΩ między SD/SD\_MODE a 3,3 V.

## Wyświetlacz ST7789V — SPI

|Pin wyświetlacza|Połączenie|
|-|-|
|SCK|GPIO12 (proponowany)|
|SDI/MOSI|GPIO11 (proponowany)|
|SDO/MISO|GPIO13 (proponowany)|
|CS|GPIO10 (proponowany)|
|D/C|GPIO9 (proponowany)|
|RESET|GPIO8 (proponowany)|
|VCC|5 V|
|LED|3,3 V|
|GND|Wspólna masa|

## Karta microSD w module TFT — wspólne SPI

|Pin / sygnał microSD|Połączenie|
|-|-|
|SCK|GPIO12 (proponowany) — wspólne z TFT SCK|
|MOSI|GPIO11 (proponowany) — wspólne z TFT MOSI|
|MISO|GPIO13 (proponowany) — wspólne z TFT MISO|
|SD\_CS / CS|GPIO14 (proponowany)|

TFT i microSD dzielą SCK/MOSI/MISO, ale używają osobnych linii CS: GPIO10 dla TFT i GPIO14 dla SD.

## Wzmacniacz MAX98357A — I²S

|Pin modułu|Połączenie|
|-|-|
|VIN|5 V|
|GND|Wspólna masa|
|BCLK|GPIO4 (proponowany)|
|LRC|GPIO5 (proponowany)|
|DIN|GPIO6 (proponowany)|
|SD/SD\_MODE|3,3 V przez zewnętrzny rezystor pull-up 10 kΩ|
|GAIN|NC (niepodłączony)|

Rezystor 10 kΩ łączy SD/SD\_MODE z 3,3 V, aby utrzymać SD\_MODE w stanie wysokim; nie zastępuje go bezpośrednie podłączenie SD/SD\_MODE do 3,3 V.

## Czujnik PIR HC-SR501

|Pin modułu|Połączenie|
|-|-|
|VCC|5 V|
|OUT|GPIO21 (proponowany)|
|GND|Wspólna masa|

## Wspólna masa

Połącz ze sobą GND ESP32-S3, TFT, MAX98357A i HC-SR501. W pinoucie nie przypisano pinów dotyku TFT.

