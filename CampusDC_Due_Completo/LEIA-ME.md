# Campus DC Natal — Arduino Due completo (LCD + painel solar + portão)

O mesmo programa do `CampusDC_Mega_Completo`, adaptado ao **Arduino Due (3,3 V)**:
LCD 1602, comandos do tablet, painel solar, bateria e botão do portão numa só placa.

Diferenças para o Mega:

- O Due **não tem EEPROM**: as mensagens do tablet ficam na **flash** (DueFlashStorage, incluída).
  **Carregar um programa novo apaga as mensagens guardadas.**
- **Nenhum pino do Due aguenta 5 V.** A0/A1 medem no máximo 3,3 V, por isso os divisores
  são **20k / 10k** (mede até 9,9 V). 20k = duas resistências de 10k em série.
- O LCD é alimentado a 5V mas só recebe sinais: **o RW (pino 5 do LCD) tem de ir a GND.**

## Ligações

![Ligacoes do Due completo](ligacoes_Due_Completo.png)

| Due | Liga a |
|---|---|
| **12, 11, 5, 4, 3, 2** | LCD RS, E, D4, D5, D6, D7 |
| **5V / GND** | LCD VDD/VSS, **RW ao GND**, potenciómetro, luz com 220 Ω |
| **A0** | painel solar + através de divisor 20k / 10k |
| **A1** | bateria + através de divisor 20k / 10k |
| **D22** | botão do portão (o outro lado ao GND) |
| **D24** | fim de curso, opcional (ao GND) — ativar `USAR_FIM_DE_CURSO` |
| **D19 (RX1)** | opcional: outra placa; se for de 5 V usar divisor 1k / 2k |

## Comandos pelo USB (porta Programming, 9600 baud)

`MSG:linha1|linha2`, `LIMPAR`, `LISTA`, `SOLAR`, `ABRIR`, `FECHAR`, `ERRO` — iguais ao Mega completo.
Sem painel ligado, ponha `TEM_PAINEL = false` no início do `.ino`.

## Compilar e carregar

1. Abra `CampusDC_Due_Completo.sln`, escolha **Release** e **x86**.
2. *vMicro → Board Manager*: instale **Arduino SAM Boards** (só da primeira vez).
3. Placa **Arduino Due (Programming Port)**; USB na porta **Programming** (junto da ficha de alimentação).
4. *vMicro → Build & Upload*.

Uso de memória: ~21 KB de programa (≈4 % de 512 KB) e ~3,4 KB de RAM.
