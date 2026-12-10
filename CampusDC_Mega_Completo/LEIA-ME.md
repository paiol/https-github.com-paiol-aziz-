# Campus DC Natal — Mega 2560 completo (LCD + painel solar + portão)

Um só programa para o **Arduino Mega 2560**, que junta:

- `CampusDC_LCD_Mega` — mensagens no LCD 1602, comandos do tablet, EEPROM;
- `CampusDC_Mega_Envio` — painel solar, bateria e botão do portão.

Já não é preciso uma segunda placa nem o fio TX → RX: o Mega mede e mostra tudo.

## Conteúdo da pasta

| Ficheiro | Para que serve |
|---|---|
| `CampusDC_Mega_Completo.sln` | Solução do Visual Studio (abrir este) |
| `CampusDC_Mega_Completo.vcxproj` / `.filters` | Projeto Visual Micro, plataforma **x86** |
| `CampusDC_Mega_Completo.ino` | Programa do Arduino |
| `LiquidCrystal.h` / `.cpp` + `LiquidCrystal_LICENSE.txt` | Biblioteca do LCD (já incluída) |

## Ligações (tudo no Mega)

![Ligacoes do Mega completo](ligacoes_Mega_Completo.png)

Esquema completo em `ligacoes_Mega_Completo.png`.

| Mega | Liga a |
|---|---|
| **12, 11, 5, 4, 3, 2** | LCD RS, E, D4, D5, D6, D7 |
| **5V / GND** | LCD VDD/VSS, RW ao GND, potenciómetro, luz com 220 Ω |
| **A0** | painel solar + através de divisor 10k / 10k |
| **A1** | bateria + através de divisor 10k / 10k |
| **D22** | botão do portão (o outro lado ao GND) |
| **D24** | fim de curso, opcional (ao GND) — ativar `USAR_FIM_DE_CURSO` |
| **D19 (RX1)** | opcional: outra placa a enviar `ESTADO:`/`SOLAR:`/`MSG:` |

O − do painel e o − da bateria ligam ao GND do Mega.

**Sem painel solar (configuração atual):** o programa vem com `TEM_PAINEL = false`, por isso não
mede o A0/A1 nem mostra o ecrã solar. Esquema só com LCD e portão: `ligacoes_Mega_Completo_sem_painel.png`.
Quando ligar o painel e a bateria, mude para `TEM_PAINEL = true`.

![Ligacoes sem painel](ligacoes_Mega_Completo_sem_painel.png)

## Comandos pelo USB (tablet ou PC, 9600 baud)

| Comando | Efeito |
|---|---|
| `MSG:linha1\|linha2` | guarda e mostra uma mensagem (até 3, ficam na EEPROM) |
| `LIMPAR` / `LISTA` | apaga / lista as mensagens guardadas |
| `SOLAR` | mostra os dados do painel solar |
| `ABRIR` / `FECHAR` / `ERRO` | simula o portão (para testar sem botão) |

## Compilar e carregar

1. Abra `CampusDC_Mega_Completo.sln`, escolha **Release** e **x86**.
2. vMicro: placa **Arduino Mega or Mega 2560**, porta **COM3** (ou a que aparecer).
3. Feche o Serial Monitor e *vMicro → Build & Upload*.

Uso de memória: ~12,5 KB de programa (5 %) e ~1,6 KB de RAM (20 %).
