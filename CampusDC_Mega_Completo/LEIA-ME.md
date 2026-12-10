# Campus DC Natal — Mega 2560 completo (LCD + portão)

Um só programa para o **Arduino Mega 2560**, que junta:

- `CampusDC_LCD_Mega` — mensagens no LCD 1602, comandos do tablet, EEPROM;
- botão do portão e fim de curso (opcional).

Esta versão **não tem painel solar** (todo o código do painel foi retirado).

## Conteúdo da pasta

| Ficheiro | Para que serve |
|---|---|
| `CampusDC_Mega_Completo.sln` | Solução do Visual Studio (abrir este) |
| `CampusDC_Mega_Completo.vcxproj` / `.filters` | Projeto Visual Micro, plataforma **x86** |
| `CampusDC_Mega_Completo.ino` | Programa do Arduino |
| `LiquidCrystal.h` / `.cpp` + `LiquidCrystal_LICENSE.txt` | Biblioteca do LCD (já incluída) |

## Ligações (tudo no Mega)

![Ligacoes do Mega completo](ligacoes_Mega_Completo.png)

| Mega | Liga a |
|---|---|
| **12, 11, 5, 4, 3, 2** | LCD RS, E, D4, D5, D6, D7 |
| **5V / GND** | LCD VDD/VSS, RW ao GND, potenciómetro, luz com 220 Ω |
| **D22** | botão do portão (o outro lado ao GND) |
| **D24** | fim de curso, opcional (ao GND) — ativar `USAR_FIM_DE_CURSO` |
| **D19 (RX1)** | opcional: outra placa a enviar `ESTADO:`/`MSG:` |

## Comandos pelo USB (tablet ou PC, 9600 baud)

| Comando | Efeito |
|---|---|
| `MSG:linha1\|linha2` | guarda e mostra uma mensagem (até 3, ficam na EEPROM) |
| `LIMPAR` / `LISTA` | apaga / lista as mensagens guardadas |
| `ABRIR` / `FECHAR` / `ERRO` | simula o portão (para testar sem botão) |

## Compilar e carregar

1. Abra `CampusDC_Mega_Completo.sln`, escolha **Release** e **x86**.
2. vMicro: placa **Arduino Mega or Mega 2560**, porta **COM3** (ou a que aparecer).
3. Feche o Serial Monitor e *vMicro → Build & Upload*.

Uso de memória: ~9,5 KB de programa (4 %) e ~1,5 KB de RAM (19 %).
