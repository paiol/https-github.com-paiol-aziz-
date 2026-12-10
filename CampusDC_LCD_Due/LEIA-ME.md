# Campus DC Natal — LCD 16x2 (Arduino Due)

Versão do projeto do LCD para o **Arduino Due** (SAM3X8E, 3,3 V).
Mesmo programa das versões Uno e Mega, com duas diferenças:

- O Due **não tem EEPROM**: as mensagens do tablet ficam guardadas na **flash**
  (biblioteca DueFlashStorage, incluída na pasta).
  **Carregar um programa novo apaga as mensagens guardadas.**
- As mensagens `ESTADO:` / `SOLAR:` chegam pelo **Serial1 (RX1 = D19)**.

## Conteúdo da pasta

| Ficheiro | Para que serve |
|---|---|
| `CampusDC_LCD_Due.sln` | Solução do Visual Studio (abrir este) |
| `CampusDC_LCD_Due.vcxproj` / `.filters` | Projeto Visual Micro, plataforma **x86** |
| `CampusDC_LCD_Due.ino` | Programa do Arduino |
| `LiquidCrystal.*` + `LiquidCrystal_LICENSE.txt` | Biblioteca do LCD (LGPL) |
| `DueFlashStorage.*`, `efc.*`, `flash_efc.*` + `DueFlashStorage_LICENSE.txt` | Gravação na flash do Due (MIT / Atmel ASF) |

## Ligações — cuidado com os 3,3 V

![Ligacoes do LCD ao Due](ligacoes_LCD_Due.png)

Esquema completo em `ligacoes_LCD_Due.png`.

LCD: iguais às outras versões (RS 12, E 11, D4 5, D5 4, D6 3, D7 2; VDD e retroiluminação a 5V).
**O RW (pino 5 do LCD) tem de ir a GND**: assim o LCD só recebe sinais e nunca manda 5 V para o Due.

Placa de controlo → Due (Serial1):

| Origem | Ligação |
|---|---|
| Placa de 3,3 V | TX → Due **D19 (RX1)**, GND comum |
| Placa de 5 V (Mega, Uno) | TX → **divisor** → Due **D19**, GND comum |

Divisor para 5 V → 3,3 V:

```
Mega TX1 (D18) --[1k]--+--> Due D19 (RX1)
                       |
                     [2k]   (ou 2 resistencias de 1k em serie)
                       |
                      GND
```

**Ligar 5 V diretamente a um pino do Due estraga o Due.**

## Como compilar e carregar

1. Descompacte para um caminho sem acentos, ex.: `C:\Arduino\CampusDC_LCD_Due\`.
2. Abra `CampusDC_LCD_Due.sln` no Visual Studio e escolha **Debug** e **x86**.
3. *vMicro → Board Manager*: instale **Arduino SAM Boards (32-bits ARM Cortex-M3)** (só da primeira vez).
4. Na barra do vMicro escolha a placa **Arduino Due (Programming Port)**.
5. Ligue o USB à porta **Programming** do Due (a que fica junto da ficha de alimentação)
   e escolha a porta COM que aparecer.
6. *vMicro → Build & Upload*.

Uso de memória: ~20 KB de programa (≈4 % de 512 KB) e ~3,4 KB de RAM.
