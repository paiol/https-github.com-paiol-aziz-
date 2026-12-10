# Campus DC Natal — Mega 2560 completo (LCD + portão + porta do DC)

Um só programa para o **Arduino Mega 2560**, que junta:

- `CampusDC_LCD_Mega` — mensagens no LCD 1602, comandos do tablet, EEPROM;
- botão do portão e fim de curso (opcional);
- controlo de acesso da **porta do DC**: 1 leitor de cartões RFID RC522, 1 sensor de presença (PIR) e 1 relé da fechadura.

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
| **3.3V / GND** | 3.3V e GND do leitor RC522 (**nunca 5 V**) |
| **52 / 51 / 50** | SCK / MOSI / MISO do leitor |
| **53** | SDA do leitor |
| **48** | RST do leitor (o IRQ fica sem ligar) |
| **30** | IN do módulo de relé da fechadura (VCC 5V, GND) |
| **34** | OUT do sensor de presença PIR (VCC 5V, GND) |
| **D19 (RX1)** | opcional: outra placa a enviar `ESTADO:`/`MSG:` |

### Porta do DC

- Cartão autorizado → o relé abre a fechadura durante 5 s (`TEMPO_PORTA_MS`).
- Sensor de presença (do lado de dentro) → abre para sair (`PRESENCA_ABRE`).
  Se ainda não houver PIR ligado, pôr `USAR_PRESENCA = false` (um pino solto abre a porta sozinho).
- A fechadura de 12 V tem fonte própria e liga aos contactos COM/NO do relé.
- O RC522 é de 3,3 V: é recomendado um conversor de nível 5 V → 3,3 V nos fios 53, 52, 51 e 48.
  Fios do leitor curtos (menos de 1 m).
- O leitor é lido por código próprio no `.ino` (só usa a biblioteca SPI, que vem com o Mega).
- Cartões MIFARE de 13,56 MHz (os que vêm com o RC522). Cartões de 125 kHz não funcionam.
- Para uma segunda porta mais tarde: `NUM_PORTAS = 2` e pinos 49 (SDA), 32 (relé), 36 (PIR).

## Comandos pelo USB (tablet ou PC, 9600 baud)

| Comando | Efeito |
|---|---|
| `MSG:linha1\|linha2` | guarda e mostra uma mensagem (até 3, ficam na EEPROM) |
| `LIMPAR` / `LISTA` | apaga / lista as mensagens guardadas |
| `ABRIR` / `FECHAR` / `ERRO` | simula o portão (para testar sem botão) |
| `APRENDER` | o próximo cartão passado fica autorizado (20 s para o passar) |
| `CARTOES` | lista os cartões autorizados (até 20, ficam na EEPROM) |
| `ADD:04A1B2C3` / `DEL:04A1B2C3` | junta / apaga um cartão pelo número |
| `APAGAR_CARTOES` | apaga todos os cartões |
| `ABRIR1` | abre a porta pelo tablet |
| `AJUDA` | mostra os comandos |

Mensagens enviadas pelo Mega: `ENTRADA:DC:<cartão>`, `NEGADO:DC:<cartão>`, `PRESENCA:DC`, `PORTA:DC:FECHADA`.

## Compilar e carregar

1. Abra `CampusDC_Mega_Completo.sln`, escolha **Release** e **x86**.
2. vMicro: placa **Arduino Mega or Mega 2560**, porta **COM3** (ou a que aparecer).
3. Feche o Serial Monitor e *vMicro → Build & Upload*.

Uso de memória: ~16,7 KB de programa (6 %) e ~2 KB de RAM (25 %).
