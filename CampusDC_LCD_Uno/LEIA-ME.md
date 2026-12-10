# Campus DC Natal — LCD 16x2 (Arduino Uno)

Projeto Visual Studio + Visual Micro para o ecrã LCD 1602 do Campus DC Natal.

## Conteúdo da pasta

| Ficheiro | Para que serve |
|---|---|
| `CampusDC_LCD_Uno.sln` | Solução do Visual Studio (abrir este) |
| `CampusDC_LCD_Uno.vcxproj` / `.filters` | Projeto Visual Micro, plataforma **x86** |
| `CampusDC_LCD_Uno.ino` | Programa do Arduino |
| `LiquidCrystal.h` / `LiquidCrystal.cpp` | Biblioteca LiquidCrystal 1.0.7 (já incluída, não precisa de instalar) |
| `LiquidCrystal_LICENSE.txt` | Licença da biblioteca (LGPL) — manter junto dos ficheiros |

`SoftwareSerial` e `EEPROM` vêm com o núcleo do Arduino Uno; não é preciso instalar nada.

## Como compilar e carregar

1. Copie a pasta inteira para um caminho simples, sem acentos, ex.: `C:\Arduino\CampusDC_LCD_Uno\`.
2. Abra `CampusDC_LCD_Uno.sln` no Visual Studio (com a extensão Visual Micro instalada).
3. Na barra do Visual Studio escolha **Debug** e **x86**.
4. Na barra do vMicro escolha a placa **Arduino Uno** (se pedir, instale *Arduino AVR Boards*) e a porta **COM** do Uno.
5. *vMicro → IntelliSense → Reset/Rebuild IntelliSense*.
6. *vMicro → Build* e depois *Build & Upload*.

Uso de memória esperado: ~10,5 KB de programa (32 %) e ~1,2 KB de RAM (59 %).

## Ligações e comandos

![Ligacoes do LCD ao Uno](ligacoes_LCD_Uno.png)

Esquema completo em `ligacoes_LCD_Uno.png`: LCD nos pinos 12, 11, 5, 4, 3, 2 e entrada do Mega (TX1/D18) no D8, com GND comum.

Estão descritos no comentário do início de `CampusDC_LCD_Uno.ino`
(pinos do LCD, ligação ao Mega pelo D8 e comandos `MSG:`, `LIMPAR`, `LISTA`, `SOLAR` a 9600 baud).
