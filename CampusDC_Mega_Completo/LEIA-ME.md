# Campus DC Natal — Mega 2560 completo (LCD, abertura da maquete, porta do DC e torre)

Um só programa para o **Arduino Mega 2560**, que junta:

- `CampusDC_LCD_Mega` — mensagens no LCD 1602, comandos do tablet, EEPROM;
- abertura da maquete pelo corredor com **1 motor de passo NEMA 17 (STEPPERONLINE 17HE15-1504S) e driver TB6600**, calibrada em mm, **automática** (cartão ou visitante) e com botões;
- **LEDs na torre** (árvore de Natal + estrela);
- painéis solares e unidades AC da maquete são só ilustrativos (sem ligações).
- controlo de acesso da **porta do DC**: 1 leitor de cartões de 125 kHz com saída Wiegand (12 V), 1 relé da fechadura e 1 micro-interruptor como contacto da porta.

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
| **D22** | botão da maquete: **desligado** (`USAR_BOTAO_D22 = false`); só o cartão mexe a maquete |
| **D46** | botão de saída: abre a porta do DC por dentro (ao GND) |
| **D47** | botão parar: corta logo os pulsos do motor e apaga as luzes (ao GND) |
| **D48** | botão mensagem seguinte no LCD (ao GND) |
| **D24** | fim de curso, opcional (ao GND) — ativar `USAR_FIM_DE_CURSO` |
| **GND** | preto do leitor **e** −V da fonte de 12 V (GND comum) |
| **20** | verde (D0) do leitor |
| **21** | branco (D1) do leitor |
| **26 / 28** | azul (LED) / amarelo (BEEP) do leitor — opcional, `USAR_SINAIS_LEITOR` |
| **38, 39, 40** | TB6600: **PUL+ → 38, DIR+ → 39, ENA+ → 40**; PUL−, DIR−, ENA− → GND do Mega (41 não se usa) |
| **42, 43, 44, 45** | IN1..IN4 da placa ULN2003 do motor 2 (só com `USAR_MOTOR2 = true`; por defeito está **1 motor só**) |
| **30** | IN do módulo de relé da fechadura (VCC 5V, GND) |
| ~~34~~ | sensor de presença PIR: **código comentado**, não ligar |
| **36** | contacto da porta: micro-interruptor COM → 36, NO → GND |
| ~~35~~ | 2.º sensor de presença: **código comentado**, não ligar |
| **6, 7, 8, 9** | LEDs da torre, de baixo para cima (cada um com 220 Ω ao GND) |
| **10** | LED da estrela (220 Ω ao GND) |
| **D19 (RX1)** | opcional: outra placa a enviar `ESTADO:`/`MSG:` |

### Abertura automática da maquete

- Cartões já autorizados no programa (`CARTOES_FIXOS`): **0010511316** e **0010512820**. Outros: `APRENDER` ou `ADD:`.
- O motor abre a maquete ao aproximar um **cartão gravado** (autorizado) do leitor. Cartões não gravados não abrem nada (`QUALQUER_CARTAO_ABRE_MAQUETE = false`; pôr `true` para qualquer cartão abrir a maquete).
- O código do **sensor de aproximação (PIR)** está comentado no programa (não faz nada).
- A maquete **não fecha sozinha**: o motor só roda ao contrário com o cartão (ou o comando `FECHAR` pelo USB).
- Se aparecer alguém enquanto fecha, volta a abrir.

### Abertura: voltas, mm e velocidade

**Mecânica: varão roscado M8, passo 1,25 mm.** O motor roda o varão e a porca (presa a uma metade da maquete, sem poder rodar) avança **1,25 mm por volta** (`MM_POR_VOLTA = 1.25`). Pôr massa / óleo de silicone no varão.
Eixo do motor (5 mm) ao varão (8 mm): acoplador flexível 5×8 mm.

Por defeito a maquete abre **29 voltas** do motor = **36,25 mm** = 46 400 impulsos (TB6600 a 1/8): o motor trabalha **~40 s** com `VEL:800` (≈ 47 rpm). Máximo: 15 cm (`ABERTURA_MAX_MM = 150`, 120 voltas, ~2 min 37 s). Mais tempo/abertura: `VOLTAS:40` (~54 s), `VOLTAS:60` (~1 min 20 s).

**Tempo fixo (`TEMPO_ABRIR_S = 40`):** o motor trabalha **sempre ~40 s** a abrir (e a fechar), seja qual for a abertura. Se abrir demais, reduza as voltas (ex.: `VOLTAS:15`): abre menos, anda mais devagar e continua a demorar 40 s. A velocidade é calculada sozinha (`CAL` mostra-a). `TEMPO:30` muda o tempo; `VEL:800` volta à velocidade manual e desliga o tempo fixo.

> Mais rápido: varão trapezoidal T8 (`ROSCA:8`, 10 cm em ~25 s), correia GT2 com polia de 20 dentes (`ROSCA:40`, ~5 s), ou motor NEMA 17 com A4988 (o M10 a ~300 rpm abre 10 cm em ~12 s).

| Comando | Efeito |
|---|---|
| `VOLTAS:29` | abertura em voltas do motor (29 × 1,25 = 36 mm; máximo 120 = 150 mm); demora sempre o `TEMPO` |
| `TEMPO:40` | o motor trabalha sempre 40 s (velocidade automática) |
| `ABERTURA:70` | quanto cada metade se afasta (mm) |
| `ROSCA:1.75` | passo do varão roscado (mm por volta; M10 = 1.75, M8 = 1.25, M6 = 1, T8 = 8) |
| `CARRETO:12` | só se trocar o varão por um carreto: diâmetro em mm |
| `VEL:1500` | velocidade máxima (µs por passo; menor = mais rápido) |
| `CAL` | mostra passos/mm, passos totais, tempo, posição e velocidade |
| `MOVER:5` / `MOVER:-5` | anda 5 mm para acertar a posição |
| `ZERO` | a posição atual passa a ser "fechada" |

Os valores ficam na EEPROM. 1 volta = 4075,77 meios passos (28BYJ-48: 64 × 63,68). Varão M10: 1 volta = 1,75 mm.

### Motor atual: NEMA 17 17HE15-1504S + driver TB6600 (`DRIVER = DRIVER_TB6600`, por defeito)

Motor: 1,8° (200 passos/volta), 1,5 A, 4 fios. Driver alimentado com a fonte de 12 V.

| TB6600 | Liga a |
|---|---|
| **PUL+** | D38 |
| **PUL−** | GND do Mega |
| **DIR+** | D39 |
| **DIR−** | GND do Mega |
| **ENA+** | D40 |
| **ENA−** | GND do Mega |
| **A+ / A−** | fio **preto** / fio **verde** do motor |
| **B+ / B−** | fio **vermelho** / fio **azul** do motor |
| **VCC** | +12 V da fonte |
| **GND** | − da fonte |

Interruptores DIP do TB6600 (confirmar com a tabela impressa no driver):

| | S1 | S2 | S3 | S4 | S5 | S6 |
|---|---|---|---|---|---|---|
| micropasso **1/8** (1600 pulsos/volta) | OFF | ON | OFF | | | |
| corrente **1,5 A** (pico 1,7 A) | | | | ON | ON | OFF |

- Se escolher outro micropasso nos DIP, mudar `MICROPASSOS` no programa (1, 2, 4, 8, 16 ou 32), senão a abertura sai errada.
- Impulsos PUL largos (`PULSO_US = 50` µs), arranque lento (5000 µs ≈ 7,5 rpm) e o driver fica 20 ms ligado antes do 1.º impulso.
- Velocidade por defeito `VEL:800` ≈ 47 rpm: **29 voltas (36 mm) em ~40 s**. Mais devagar: `VEL:1200` (~3 min 50 s); mais rápido: `VEL:400` (~1 min 19 s).
- **Motor zumbe mas não roda:** quase sempre os pares de fios do motor estão trocados. Com o driver desligado, medir com o multímetro: os 2 fios de uma bobina dão ~2 Ω (esses vão a A+/A−), os outros 2 a B+/B−. Testar também com o motor solto do varão.
- **ENA a GND enquanto trabalha:** `ENA_LIGADO = LOW` — este TB6600 só trabalha com o ENA a 0 V. O D40 vai a 0 V antes do 1.º impulso e fica a 0 V durante todo o movimento. Se o motor não arrancar, confirmar os interruptores de corrente (1,5 A) e os pares de fios do motor (preto/verde, vermelho/azul).
- Com o motor parado e no botão **D47** o D40 fica a 5 V: o driver deixa de dar corrente (não aquece) e não recebe pulsos.
- Se rodar ao contrário (abre quando devia fechar): trocar `INVERTER_M1`, ou trocar os fios A+ e A− no driver (com o driver **desligado**).
- Nunca ligar/desligar os fios do motor com o driver ligado.
- A calibração antiga (VEL:1500 do 28BYJ-48) é ignorada nesta versão; os valores por defeito voltam a valer.

### Modo antigo: 28BYJ-48 com placas ULN2003 (`DRIVER = DRIVER_ULN2003`)

**Motor (etiqueta): 28BYJ-48 5VDC**, com as placas ULN2003 e a fonte de 12 V.

**Ligação a 12 V (`ALIMENTACAO = ALIM_12V_RESISTENCIA`):**
- **+12 V da fonte → resistência de potência → + da placa ULN2003** (uma resistência por placa); − da placa → − da fonte e GND do Mega.
- **Resistência = 0,7 × resistência de uma bobina, 5 W.** Medir com o multímetro entre o fio vermelho e o laranja: 50 Ω → **33 Ω 5 W**; 25 Ω → **18 Ω 5 W**.
- O motor anda em **passo inteiro** (2 bobinas sempre ligadas). A resistência deixa passar só a corrente normal do motor; os 12 V fazem a corrente subir mais depressa em cada passo → **mais velocidade sem aquecer**.
- **Sem a resistência, o motor de 5 V queima a 12 V.** A resistência aquece (normal): longe do cartão e do esferovite.
- Velocidade por defeito `VEL:1500` ≈ 20 rpm (passo inteiro). 12 cm com o varão M10 ≈ **3 min 30 s**. Se o motor vibrar sem rodar: pulsos mais lentos (`VEL:2000`), confirmar IN1..IN4 → D38, D39, D40, D41 por esta ordem e a resistência (com resistência alta demais o motor fica sem força).
- Encontrar o máximo: `VEL:850`, `VEL:800`… até começar a falhar; depois voltar ao último que funcionou + 50.

**Outros modos** (mudar no início do programa):
- `ALIMENTACAO = ALIM_5V`: placas a 5 V (conversor 12→5 V), meio passo, `VEL:700` ≈ 21 rpm.
- `DRIVER = DRIVER_A4988`: drivers A4988 a 12 V (28BYJ-48 modificado para bipolar ≈ 42 rpm, ou NEMA 17 ≈ 300 rpm: 10 cm em ~12 s). Ligações no comentário do programa.
- As bobinas desligam-se com o motor parado (não aquece; a caixa redutora segura a posição).

### Torre

- Torre normal: LEDs a cintilar; a abrir/fechar: luz a subir/descer; aberta: acesos; cartão aceite: piscam; alarme: estrela a piscar.

### Abrir maquete (2 motores)

- Cada motor 28BYJ-48 liga à sua placa ULN2003 (ficha de 5 fios).
- `+` e `−` das placas ULN2003: fonte com a tensão do motor (ver a etiqueta do motor: **5V** ou **12V**).
  O `−` também ao GND do Mega. **Não** alimentar os motores pelo 5V do Mega.
- Ligar o Mega com a maquete **fechada**: é a posição de partida.
- A distância de abertura define-se em voltas ou em mm, e a velocidade com `INTERVALO_MIN_US` (ver acima).
- Se uma folha rodar ao contrário, trocar `INVERTER_M1` ou `INVERTER_M2`.
- O fim de curso (D24), se ativado, para os motores e mostra ALARME.
- O botão **parar** (D47) ou o comando `PARAR` funcionam **sempre**: deixam de mandar pulsos ao driver do motor (bobinas desligadas) e apagam as luzes (D31/D33 a 0). O cartão volta a mexer a maquete e as luzes voltam a acender.

### Porta do DC

- O cartão autorizado **só abre/fecha a maquete**: a fechadura fica trancada (`CARTAO_ABRE_PORTA = false`).
  Para abrirem também a porta (durante 5 s, `TEMPO_PORTA_MS`), pôr estas opções a `true`.
- A porta abre pelo botão de saída (D46) e pelo comando `ABRIR1`.
- A fechadura de 12 V tem fonte própria e liga aos contactos COM/NO do relé.
- **Contacto da porta** (micro-interruptor): montado de forma a ficar carregado com a porta fechada.
  - porta aberta sem cartão → `ALARME:DC:PORTA FORCADA` e "Porta forcada!" no LCD;
  - porta aberta mais de 30 s (`TEMPO_ABERTA_ALARME_MS`) → aviso a cada 30 s;
  - porta volta a fechar → tranca logo (`TRANCAR_AO_FECHAR`);
  - fio partido conta como porta aberta. Sem interruptor ligado: `USAR_CONTACTO = false`.
- O vermelho do leitor (+12 V) vai **só** à fonte de 12 V, nunca ao Mega.
- Antes de ligar D0/D1 ao Mega, medir com o leitor ligado: devem ter ~5 V. Se tiverem 12 V, usar um divisor 10k/4,7k em cada fio.
- As cores são as habituais dos leitores Wiegand: confirmar na etiqueta do leitor.
- Funciona com cartões de 125 kHz (EM4100) em formato Wiegand 26 ou 34. O número aparece como está impresso no cartão (ex.: `0010512820`).
- O leitor é lido por código próprio no `.ino` (sem biblioteca).

## Comandos pelo USB (tablet ou PC, 9600 baud)

| Comando | Efeito |
|---|---|
| `MSG:linha1\|linha2` | guarda e mostra uma mensagem (até 3, ficam na EEPROM) |
| `LIMPAR` / `LISTA` | apaga / lista as mensagens guardadas |
| `ABRIR` / `FECHAR` / `PARAR` / `ERRO` | abre / fecha a maquete pelo USB |
| `APRENDER` | o próximo cartão passado fica autorizado (20 s para o passar) |
| `CARTOES` | lista os cartões autorizados (até 20, ficam na EEPROM) |
| `ADD:0010512820` / `DEL:0010512820` | junta / apaga um cartão pelo número |
| `APAGAR_CARTOES` | apaga todos os cartões |
| `ABRIR1` | abre a porta pelo tablet |
| `PORTA` | mostra se a porta está aberta/fechada e a fechadura |
| `AJUDA` | mostra os comandos |

Mensagens enviadas pelo Mega: `ENTRADA:DC:0010512820`, `NEGADO:DC:0010512820`, `PRESENCA:DC`, `PORTA:DC:ABERTA`, `PORTA:DC:FECHADA`, `FECHADURA:DC:TRANCADA`, `ALARME:DC:PORTA FORCADA`.

## Compilar e carregar

1. Abra `CampusDC_Mega_Completo.sln`, escolha **Release** e **x86**.
2. vMicro: placa **Arduino Mega or Mega 2560**, porta **COM3** (ou a que aparecer).
3. Feche o Serial Monitor e *vMicro → Build & Upload*.

Uso de memória: ~24 KB de programa (9 %) e ~2,2 KB de RAM (27 %).

### Só 1 motor
`USAR_MOTOR2 = false` (por defeito): só o motor 1 (IN1..IN4 → D38..D41) recebe pulsos. Quando ligar o 2.º motor, pôr `true`.

### Botões não respondem? (diagnóstico)
- Cada toque aparece no Monitor Série como `BOTAO D22`, `BOTAO D46`, … Se não aparecer nada, o problema é a ligação.
- Comando `ENTRADAS`: mostra se cada botão está `solto` ou `carregado`. Se estiver `carregado` sem lhe tocar, o botão está mal posto (ao arrancar aparece `AVISO: botao Dxx esta sempre carregado`).
- Botão de 4 pernas na breadboard: tem de **atravessar a calha do meio** (2 pernas de cada lado). Se ficar todo de um lado, as pernas ficam em curto na mesma fila: rodar 90°.
- Uma perna do botão → pino do Mega; a perna do lado oposto (na diagonal) → linha azul (−) ligada ao **GND do Mega**.
- PIR (D34/D35): código comentado. Contacto da porta (D36): `USAR_CONTACTO = false`.

### Cartão (o botão D22 está desligado)
- Maquete fechada (ou parada): o cartão **abre**. Maquete aberta (ou a meio da abertura): o cartão fecha e tranca a porta. O botão D22 não faz nada (`USAR_BOTAO_D22 = false`). O botão D32 e o fecho automático foram removidos.
- Ao fechar, a maquete **recua sempre exatamente o que avançou** e para na posição fechada. No Monitor Série aparece `A recuar X mm (~Y s), o mesmo que avancou`.
- O leitor ignora o mesmo cartão durante 3 s (para não abrir e fechar de seguida).

### Luzes LED da maquete (fio de cobre com pilhas) — placa ULN2003A
- Acendem quando a maquete **começa a abrir** e apagam quando **acaba de fechar**.
- Placa ULN2003A (igual à dos motores, sem motor): **IN1 → D31** (luzes 1), **IN2 → D33** (luzes 2), **+ → 5V** do Mega, **− → GND** do Mega.
- Cada caixa de pilhas fica com o interruptor em **ON**. Cortar o fio **negativo** entre a caixa e o fio de luzes:
  - lado da caixa (− das pilhas) → GND do Mega (− da placa);
  - lado das luzes → saída da ULN2003A (OUT1 para as luzes 1, OUT2 para as luzes 2), nos pinos do conector branco (o pino do fio vermelho é o +, não usar).
- A ULN2003A liga a saída ao GND quando o pino está HIGH (`LUZES_LIGADO = HIGH`). Os LEDs A e B da placa acendem ao mesmo tempo que as luzes.
- As luzes seguem a **posição real do motor**: apagam sempre que o motor está parado na posição fechada (0 mm), seja qual for a forma de fechar. O botão **D47** apaga-as logo, mesmo com a maquete aberta.
- Teste pelo Monitor Série: `LUZES:1` acende, `LUZES:0` apaga (até ao próximo movimento). `ENTRADAS` mostra `Luzes: D31=… D33=…`.
- Se o Monitor Série disser `LUZES:APAGADAS` e `ENTRADAS` mostrar `D31=0 D33=0` mas as luzes continuarem acesas, o problema é da ligação: os LEDs A e B da placa devem estar apagados; confirmar que o fio negativo das luzes foi mesmo cortado e que só passa pela saída OUT1/OUT2.

## Só o cartão inverte o motor

- **Só o cartão faz o motor rodar ao contrário.** A abrir → cartão: **inverte e passa a fechar**. A fechar → cartão: **inverte e passa a abrir**. Aberta → cartão: fecha.
- Botão D22: **desligado** (Monitor Série: `D22 desligado: use o cartao`). Para voltar a ligar: `USAR_BOTAO_D22 = true` (só abre) e, se quiser que também inverta, `BOTAO_D22_INVERTE = true`.
- O motor trava suavemente (cerca de 1 volta = 1,25 mm) antes de inverter, para não perder passos.
- O impulso PUL é terminado pelo temporizador (sem esperas dentro da interrupção), por isso o leitor de cartões é sempre atendido com o motor a andar.
- Se o cartão não inverter: abrir o Monitor Série (9600) e passar o cartão com o motor a andar. `CARTAO:DC:…` = lido; `Leitura com erro (n bits)` = ruído do motor nos fios do leitor (afastar os fios D0/D1 dos fios do motor, GND comum, condensador 1000 µF nos 12 V do leitor); nada = o leitor não recebeu o cartão (alimentação 12 V do leitor a cair quando o motor anda).
- **Só os cartões autorizados** mexem a maquete (`QUALQUER_CARTAO_ABRE_MAQUETE = false`). Uma leitura com ruído (número desconhecido) aparece como `NEGADO:DC:…` e **não fecha** a maquete.
- Depois de um cartão aceite, as leituras dos **3 s seguintes são ignoradas** (`TEMPO_ENTRE_CARTOES_MS`; Monitor Série: `Cartao ignorado`).
- Se a maquete ainda fechar sozinha: ver no Monitor Série o que apareceu antes de `ESTADO:FECHANDO` (`CARTAO:DC:…` = cartão autorizado lido; `FECHAR` = comando pelo USB/tablet).
