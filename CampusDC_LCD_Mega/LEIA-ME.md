# Campus DC Natal — LCD 16x2 (Arduino Mega 2560)

Versão do projeto do LCD para o **Arduino Mega 2560**.
Igual à versão Uno, mas as mensagens `ESTADO:` / `SOLAR:` chegam pelo **Serial1 (RX1 = D19)**
em vez do SoftwareSerial no D8.

## Conteúdo da pasta

| Ficheiro | Para que serve |
|---|---|
| `CampusDC_LCD_Mega.sln` | Solução do Visual Studio (abrir este) |
| `CampusDC_LCD_Mega.vcxproj` / `.filters` | Projeto Visual Micro, plataforma **x86** |
| `CampusDC_LCD_Mega.ino` | Programa do Arduino |
| `LiquidCrystal.h` / `LiquidCrystal.cpp` | Biblioteca LiquidCrystal 1.0.7 (já incluída) |
| `LiquidCrystal_LICENSE.txt` | Licença da biblioteca (LGPL) |

## Ligações

LCD: RS 12, E 11, D4 5, D5 4, D6 3, D7 2 — ver o esquema `ligacoes_LCD_Mega.png`.

![Ligacoes do LCD ao Mega](ligacoes_LCD_Mega.png)

Placa de controlo (ex.: Arduino Due) → Mega:

| De | Para |
|---|---|
| Due **TX1 (D18)** | Mega **RX1 (D19)** |
| Due **GND** | Mega **GND** |

O Due trabalha a **3,3 V**: este sentido (Due → Mega) liga direto.
**Nunca** ligar um pino de 5 V do Mega a um pino do Due sem divisor de tensão — estraga o Due.

## Como compilar e carregar

1. Descompacte para um caminho sem acentos, ex.: `C:\Arduino\CampusDC_LCD_Mega\`.
2. Abra `CampusDC_LCD_Mega.sln` no Visual Studio.
3. Escolha **Debug** e **x86**.
4. Na barra do vMicro: placa **Arduino Mega or Mega 2560**, processador **ATmega2560 (Mega 2560)**, porta **COM3** (ou a que aparecer).
5. Feche o Serial Monitor e *vMicro → Build & Upload*.

Uso de memória esperado: ~11 KB de programa (4 %) e ~1,6 KB de RAM (19 %).
