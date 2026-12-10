# Campus DC Natal — Mega 2560: envio de ESTADO e SOLAR para o LCD

Programa para o **Arduino Mega 2560** que mede o painel solar e a bateria,
controla o estado do portão com um botão, e envia tudo pelo **Serial1 (TX1 = D18)**
para a placa do LCD:

```
ESTADO:ABRINDO | ESTADO:ABERTO | ESTADO:FECHANDO | ESTADO:ERRO
SOLAR:painel_mV,bateria_mV,percentagem,nivel      (a cada 5 s; nivel F/R/N)
```

Usar com o LCD no **Uno/Nano** (`CampusDC_LCD_Uno`) ou no **Due** (`CampusDC_LCD_Due`).
Se o LCD estiver no próprio Mega (`CampusDC_LCD_Mega`), este programa não é usado.

## Ligações

![Ligacoes do Mega de envio](ligacoes_Mega_Envio.png)

Esquema completo em `ligacoes_Mega_Envio.png`.

| Mega | Liga a |
|---|---|
| **TX1 (D18)** | Uno/Nano **D8** (fio direto) — ou Due **D19** através do divisor 1k / 2k |
| **GND** | GND da placa do LCD |
| **A0** | painel solar + através de divisor 10k / 10k (ver o `.ino`) |
| **A1** | bateria + através de divisor 10k / 10k |
| **D22** | botão do portão (o outro lado do botão ao GND) |
| **D24** | fim de curso / alarme, opcional (ao GND) — ativar com `USAR_FIM_DE_CURSO = true` |

Os valores no início do `.ino` (divisores, bateria cheia/vazia, limites FORTE/FRACO,
tempo de abertura) devem ser ajustados à montagem real.

## Testar sem nada ligado

Abra o Serial Monitor a **9600 baud** e escreva `ABRIR`, `FECHAR`, `ERRO` ou `SOLAR`.
`MSG:linha1|linha2`, `LIMPAR` e `LISTA` são reencaminhados ao LCD.

## Compilar e carregar

1. Abra `CampusDC_Mega_Envio.sln`, escolha **Release** e **x86**.
2. vMicro: placa **Arduino Mega or Mega 2560**, porta COM do Mega.
3. *vMicro → Build & Upload*.

Uso de memória: ~8,3 KB de programa (3 %) e ~0,9 KB de RAM (10 %).
