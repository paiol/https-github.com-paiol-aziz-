# Campus DC Natal — Mega 2560 completo (LCD + portão + portas DC1 / DC2)

Um só programa para o **Arduino Mega 2560**, que junta:

- `CampusDC_LCD_Mega` — mensagens no LCD 1602, comandos do tablet, EEPROM;
- botão do portão e fim de curso (opcional);
- controlo de acesso das portas **DC1 e DC2**: leitor de cartões RFID RC522, sensor de presença (PIR) e relé da fechadura em cada porta.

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
| **3.3V / GND** | VCC e GND dos 2 leitores RC522 (**nunca 5 V**) |
| **52 / 51 / 50** | SCK / MOSI / MISO dos 2 leitores (comuns) |
| **53 / 49** | SDA do leitor DC1 / DC2 |
| **48** | RST dos 2 leitores |
| **30 / 32** | IN do módulo de relé da fechadura DC1 / DC2 (VCC 5V, GND) |
| **34 / 36** | OUT do sensor de presença PIR DC1 / DC2 (VCC 5V, GND) |
| **D19 (RX1)** | opcional: outra placa a enviar `ESTADO:`/`MSG:` |

### Portas DC1 e DC2

- Cartão autorizado → o relé abre a fechadura durante 5 s (`TEMPO_PORTA_MS`).
- Sensor de presença (do lado de dentro) → abre para sair (`PRESENCA_ABRE`).
  Se ainda não houver PIR ligado, pôr `USAR_PRESENCA = false` (um pino solto abre a porta sozinho).
- A fechadura de 12 V tem fonte própria e liga aos contactos COM/NO do relé.
- O RC522 é de 3,3 V: é recomendado um conversor de nível 5 V → 3,3 V nos fios 53, 49, 52, 51 e 48.
  Fios do leitor curtos (menos de 1 m).
- O leitor é lido por código próprio no `.ino` (só usa a biblioteca SPI, que vem com o Mega).

## Comandos pelo USB (tablet ou PC, 9600 baud)

| Comando | Efeito |
|---|---|
| `MSG:linha1\|linha2` | guarda e mostra uma mensagem (até 3, ficam na EEPROM) |
| `LIMPAR` / `LISTA` | apaga / lista as mensagens guardadas |
| `ABRIR` / `FECHAR` / `ERRO` | simula o portão (para testar sem botão) |
| `APRENDER:12` | o próximo cartão passado fica autorizado (`1` = DC1, `2` = DC2, `12` = as duas) |
| `CARTOES` | lista os cartões autorizados (até 20, ficam na EEPROM) |
| `ADD:04A1B2C3:12` / `DEL:04A1B2C3` | junta / apaga um cartão pelo número |
| `APAGAR_CARTOES` | apaga todos os cartões |
| `ABRIR1` / `ABRIR2` | abre a porta DC1 / DC2 pelo tablet |
| `AJUDA` | mostra os comandos |

Mensagens enviadas pelo Mega: `ENTRADA:DC1:<cartão>`, `NEGADO:DC1:<cartão>`, `PRESENCA:DC1`, `PORTA:DC1:FECHADA`.

## Compilar e carregar

1. Abra `CampusDC_Mega_Completo.sln`, escolha **Release** e **x86**.
2. vMicro: placa **Arduino Mega or Mega 2560**, porta **COM3** (ou a que aparecer).
3. Feche o Serial Monitor e *vMicro → Build & Upload*.

Uso de memória: ~17,4 KB de programa (7 %) e ~2,1 KB de RAM (25 %).
