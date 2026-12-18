/*
  ============================================================
   Campus DC Natal — DEI / CV Telecom
   MEGA 2560 COMPLETO: LCD 16x2 + ABRIR MAQUETE + PORTA DO DC
  ============================================================
   Um so programa no Arduino Mega 2560 (5 V), que junta:
     - mensagens no LCD 1602 e comandos do tablet (EEPROM)
     - abrir maquete (motores), botoes e fim de curso
     - controlo de acesso da porta do DC: leitor de cartoes de
       125 kHz com saida Wiegand (12 V) e rele da fechadura
     - luzes LED da maquete (placa ULN2003A: D31 e D33)
   (versao sem painel solar)
   Bibliotecas: LiquidCrystal v1.0.7 (copia na pasta do projeto,
   licenca em LiquidCrystal_LICENSE.txt) e EEPROM (vem com o Mega).
   O leitor Wiegand e lido por codigo proprio (sem biblioteca).

   LIGACOES DO LCD (16 pinos, da esquerda para a direita)
   ----------------------------------------------------------
    1 VSS -> GND             9  D2  -> (nao ligar)
    2 VDD -> 5V             10  D3  -> (nao ligar)
    3 V0  -> pino do meio   11  D4  -> pino 5
             do potenciometro 12 D5  -> pino 4
             (pontas: 5V/GND)  13 D6  -> pino 3
    4 RS  -> pino 12        14  D7  -> pino 2
    5 RW  -> GND            15  A   -> 5V com resistencia 220 ohm
    6 E   -> pino 11        16  K   -> GND
    7 D0  -> (nao ligar)
    8 D1  -> (nao ligar)
   Se nao aparecer nada, rodar o potenciometro (contraste).

   ABRIR MAQUETE
   ----------------------------------------------------------
     Botoes (cada um entre o pino e GND):
       D22 maquete: DESLIGADO (USAR_BOTAO_D22 = false). A maquete so
                   abre / fecha / inverte com o CARTAO.
       D46 saida : abre a porta do DC por dentro
       D47 parar : corta logo os pulsos do motor (bobinas desligadas) e
                   apaga as luzes; funciona sempre (o cartao volta a
                   mexer a maquete)
       D48 msg   : passa logo para a mensagem seguinte no LCD
     LED do Mega (D13) = maquete aberta.
     LUZES LED (fio de cobre, caixa de 2 pilhas AA): acendem quando a
     maquete comeca a abrir e apagam quando acaba de fechar
     (apagam sempre que o motor esta parado na posicao 0 mm).
       Placa ULN2003A (a placa dos motores, sem motor):
         IN1 -> D31 (luzes 1), IN2 -> D33 (luzes 2)
         + -> 5V do Mega, - -> GND do Mega
       Cada caixa de pilhas fica com o interruptor em ON. Cortar o
       fio NEGATIVO entre a caixa e o fio de luzes:
         lado da caixa (- das pilhas) -> GND do Mega / - da placa
         lado das luzes -> saida da ULN2003A (OUT1 luzes 1, OUT2
         luzes 2; pinos do conector branco, o + e o fio vermelho)
       A ULN2003A liga a saida ao GND quando o pino do Mega esta
       HIGH -> as luzes acendem. As pilhas continuam a alimentar.
     Fim de curso (opcional) entre D24 e GND: se atuar durante o
     movimento para os motores e mostra ALARME (USAR_FIM_DE_CURSO).
     MOTOR NEMA 17 STEPPERONLINE 17HE15-1504S + DRIVER TB6600
     (DRIVER = DRIVER_TB6600, MOTOR = MOTOR_NEMA17) - o atual:
       Motor: 1,8 graus (200 passos/volta), 1,5 A, 4 fios.
       Sinais (Mega -> TB6600, "catodo comum"):
         PUL+ -> D38   PUL- -> GND do Mega
         DIR+ -> D39   DIR- -> GND do Mega
         ENA+ -> D40   ENA- -> GND do Mega
         ENA: este TB6600 so trabalha com o ENA a 0 V. O D40 vai a GND
         (0 V) antes do 1.o impulso e fica a 0 V durante todo o
         movimento. Parado e no botao D47: D40 = 5 V (motor solto,
         sem corrente). (ENA_LIGADO = LOW; HIGH para o contrario.)
       Impulsos largos (PULSO_US = 50 us), arranque lento (5000 us)
       e 20 ms com o driver ligado antes do 1.o impulso. O impulso e
       terminado pelo temporizador (sem esperas): o leitor de cartoes
       funciona sempre, tambem com o motor a andar.
       Potencia: VCC -> +12 V da fonte, GND -> - da fonte.
       Motor: A+ preto, A- verde, B+ vermelho, B- azul.
       Interruptores DIP (confirmar com a tabela do driver):
         micropasso 1/8 (1600 pulsos/volta): S1 OFF, S2 ON, S3 OFF
         corrente 1,5 A (pico 1,7 A):        S4 ON,  S5 ON, S6 OFF
         Se mudar o micropasso, mudar MICROPASSOS no programa.
       Nunca ligar/desligar os fios do motor com o driver ligado.
     MOTORES A 12 V COM AS PLACAS ULN2003 (DRIVER = DRIVER_ULN2003,
     ALIMENTACAO = ALIM_12V_RESISTENCIA) - o material que ja temos:
       motor 1: IN1..IN4 -> D38, D39, D40, D41
       motor 2: IN1..IN4 -> D42, D43, D44, D45
       +12 V da fonte -> RESISTENCIA DE POTENCIA -> + da ULN2003
       (uma resistencia por placa), - da ULN2003 -> - da fonte e
       GND do Mega.
       Resistencia: R = 0,7 x resistencia de uma bobina (medir com
       o multimetro entre o fio vermelho e o laranja), 5 W.
         bobina 50 ohm -> 33 ohm 5 W; bobina 25 ohm -> 18 ohm 5 W.
       O motor anda em passo inteiro (2 bobinas sempre ligadas): a
       resistencia deixa passar so a corrente normal do motor e os
       12 V fazem a corrente subir mais depressa -> mais velocidade.
       SEM a resistencia o motor de 5 V queima a 12 V.
       A resistencia aquece (normal): longe do cartao/esferovite.
     MOTORES A 12 V COM DRIVER A4988 (DRIVER = DRIVER_A4988):
       O A4988 limita a corrente, por isso o motor pode ter 12 V
       sem aquecer, e com 12 V roda muito mais depressa.
       Cada motor tem o seu A4988:
         motor 1: STEP -> D38, DIR -> D39, EN -> D40
         motor 2: STEP -> D42, DIR -> D43, EN -> D44
         VMOT -> +12 V da fonte (condensador 100 uF entre VMOT e GND)
         GND (ao lado do VMOT) -> - da fonte 12 V
         VDD -> 5V do Mega, GND -> GND do Mega
         RESET ligado ao SLEEP (ponte entre os dois pinos)
         1A, 1B, 2A, 2B -> as 2 bobinas do motor
       28BYJ-48 (MOTOR = MOTOR_28BYJ): tem de ser modificado para
         bipolar: abrir a tampa azul e cortar a pista do meio (a do
         fio vermelho). Vermelho fica sem ligacao.
         Bobina A = laranja + rosa -> 1A / 1B
         Bobina B = amarelo + azul -> 2A / 2B
         Meio passo: MS1 -> 5V, MS2 e MS3 sem ligacao.
         Corrente: ~70 mA. Vref = 0,07 x 8 x Rs (resistencia R100
         no A4988 -> Vref ~ 0,056 V; R050 -> 0,028 V). Medir com o
         multimetro entre o parafuso e o GND e rodar com cuidado.
       NEMA 17 (MOTOR = MOTOR_NEMA17): 1/4 de passo: MS2 -> 5V,
         MS1 e MS3 sem ligacao. Vref para a corrente da etiqueta
         (ex.: 1,0 A com R100 -> 0,8 V; usar ~70% do valor maximo).
       Nunca ligar/desligar o motor com o A4988 alimentado.
     ULN2003 a 5 V (ALIMENTACAO = ALIM_5V): + / - da placa a 5 V
       (conversor 12->5 V), meio passo, sem resistencia.
     Ligar o Mega com a maquete FECHADA (e a posicao de partida).
     A maquete abre pelo corredor: cada motor
     afasta uma metade (modulo A / modulo B) com um varao roscado
     M8 (passo 1,25 mm) e uma porca: 1 volta = 1,25 mm.
     Eixo do motor (5 mm) ao varao (10 mm): acoplador flexivel
     5x8 mm (varao M8). A porca nao pode rodar (presa a metade da maquete).

   CALIBRAR A ABERTURA EM MM
   ----------------------------------------------------------
     ABERTURA_MM = 36.25 -> 29 voltas (varao M8). Maximo:
     ABERTURA_MAX_MM = 150 (15 cm, 120 voltas).
     TEMPO FIXO (TEMPO_ABRIR_S = 40): o motor trabalha SEMPRE ~40 s a abrir
     (e a fechar), seja qual for a abertura: com VOLTAS:15 abre menos e
     anda mais devagar, mas continua a demorar 40 s. A velocidade e
     calculada sozinha. TEMPO:40 muda o tempo; VEL:800 volta a velocidade
     manual (desliga o tempo fixo); TEMPO:40 liga-o outra vez.
     Nunca abre mais de ABERTURA_MAX_MM (150 mm), seja qual for o comando.
     ABERTURA_MM = quanto cada metade se afasta; MM_POR_VOLTA =
     avanco por volta do motor (varao M8: passo 1,25 mm). Pelo USB
     (fica na EEPROM): ABERTURA:36.25, VOLTAS:29, ROSCA:1.25 (passo do
     varao) ou CARRETO:12 (se usar carreto), CAL (mostra),
     MOVER:5 / MOVER:-5 (anda 5 mm, para acertar), ZERO (posicao
     atual = fechada).

   CARTAO (o unico que inverte o motor)
   ----------------------------------------------------------
     Maquete fechada (ou parada): abre.
     Maquete aberta ou a abrir: fecha e tranca a porta do DC.
     A meio do movimento inverte logo: a abrir -> passa a fechar,
     a fechar -> passa a abrir (trava suave ~1 volta e inverte).
     So os cartoes AUTORIZADOS mexem a maquete (CARTOES_FIXOS, ADD:,
     APRENDER). Leituras com ruido (numero desconhecido) sao ignoradas
     e nao fecham a maquete. Depois de um cartao aceite, as leituras dos
     3 s seguintes sao ignoradas (TEMPO_ENTRE_CARTOES_MS).
     Ao fechar recua sempre exatamente o que avancou.
     A maquete NAO fecha sozinha: o motor so roda ao contrario quando
     e passado um cartao (ou com o comando FECHAR pelo USB).
     Botao D22: desligado (USAR_BOTAO_D22 = false).
     O codigo do sensor de aproximacao (PIR D34/D35) esta comentado
     (desligado); o contacto da porta tambem (USAR_CONTACTO = false).

   TORRE (ARVORE DE NATAL)
   ----------------------------------------------------------
     LEDs da torre (cada um com resistencia de 220 ohm ao GND):
       D6, D7, D8, D9 = arvore (de baixo para cima), D10 = estrela
       Normal: cintilam. A abrir/fechar: luz a subir. Aberta:
       acesas. Cartao aceite: piscam. Alarme: estrela a piscar.
     Paineis solares e unidades AC da maquete sao so ilustrativos.

   PORTA DO DC (1 leitor, 1 rele)
   ----------------------------------------------------------
     Leitor Wiegand (cores habituais; confirmar na etiqueta):
       vermelho +12V -> + da fonte 12 V
       preto    GND  -> - da fonte 12 V E GND do Mega (comum!)
       verde    D0   -> D20
       branco   D1   -> D21
       azul LED / amarelo BEEP -> opcional D26 / D28
     Os fios D0/D1 devem ter ~5 V sem cartao (medir antes de
     ligar ao Mega; se tiverem 12 V, usar divisor 10k/4,7k).
     Rele da fechadura: IN -> D30, VCC -> 5V, GND -> GND
     (Sensor de presenca PIR: codigo comentado, nao ligar.)
     Cartao autorizado: SO abre/fecha a maquete (a fechadura fica
     trancada). Para abrir tambem a porta: CARTAO_ABRE_PORTA = true
     (abre 10 s).
     A porta abre pelo botao de saida (D46) e pelo comando ABRIR1.
     Fechadura 12 V com fonte propria nos contactos COM/NO do rele.
     Contacto da porta (micro-interruptor): COM -> D36, NO -> GND.
       Porta fechada carrega no interruptor. Avisa se a porta for
       aberta sem cartao (PORTA FORCADA) ou ficar aberta mais de
       30 s, e tranca logo que a porta volta a fechar.
     O numero do cartao aparece como esta impresso nele
     (ex.: 0010512820). Cartoes ja autorizados no programa:
     CARTOES_FIXOS (0010511316 e 0010512820).

   COMANDOS PELO USB (tablet com cabo OTG ou PC, 9600 baud)
   ----------------------------------------------------------
     MSG:Feliz Natal|Equipa DEI  -> linha 1 | linha 2 (max 16 cada)
     LIMPAR / LISTA              -> apaga / mostra mensagens guardadas
     ABRIR / FECHAR / PARAR / ERRO -> abre / fecha a maquete
     APRENDER                    -> o proximo cartao passado fica
                                    autorizado
     CARTOES                     -> lista os cartoes autorizados
     ADD:0010512820 / DEL:0010512820 -> junta / apaga um cartao
     APAGAR_CARTOES              -> apaga todos os cartoes
     ABRIR1                      -> abre a porta do DC
     PORTA                       -> estado da porta e da fechadura
     VOLTAS:29                   -> abertura em voltas do motor (max 120; demora sempre TEMPO)
     TEMPO:40                    -> o motor trabalha sempre 40 s (velocidade automatica)
     ABERTURA:36.25 / ROSCA:1.25 -> abertura em mm (max 150) / passo do varao
     CARRETO:12                  -> (so se usar carreto em vez de varao)
     CAL / MOVER:5 / ZERO        -> ver calibracao / acertar posicao
     VEL:800                     -> velocidade manual (us por passo;
                                    menor = mais rapido, 100..10000;
                                    desliga o TEMPO fixo)
     ENTRADAS                    -> mostra botoes e sensores (diagnostico)
     LUZES:1 / LUZES:0           -> acende / apaga as luzes (teste)
     AJUDA                       -> mostra os comandos
   Guarda ate 3 mensagens e 20 cartoes na EEPROM (ficam mesmo sem
   corrente).

   ENTRADA EXTRA (opcional): Serial1, RX1 = D19, 9600 baud. Outra
   placa pode enviar as mesmas linhas (ESTADO:..., MSG:...).
   Due -> D19 liga direto (3,3 V); nunca ligar 5 V do Mega ao Due.
   O LCD nao tem acentos: textos escritos sem acentos.
  ============================================================
*/
#if !defined(__AVR_ATmega2560__)
#error "Placa errada: este projeto e para o Arduino Mega 2560. Escolha 'Arduino Mega or Mega 2560' na barra do vMicro, ou abra CampusDC_LCD_Uno / CampusDC_LCD_Due."
#endif
#include "LiquidCrystal.h"     // biblioteca incluida na pasta do projeto (v1.0.7)
#include <EEPROM.h>

#define ENTRADA Serial1                   // RX1 = D19: entrada extra opcional

// ---------- abrir maquete (ajustar a montagem real) ----------
const uint8_t  PIN_BOTAO    = 22;    // botao abrir/fechar maquete, para GND
const uint8_t  PIN_BT_SAIDA = 46;    // botao de saida da porta do DC, para GND
const uint8_t  PIN_BT_PARAR = 47;    // botao para parar a maquete, para GND
const uint8_t  PIN_BT_MSG   = 48;    // botao "mensagem seguinte", para GND
const uint8_t  PIN_FIM      = 24;    // fim de curso / alarme para GND (opcional)
const uint8_t  PIN_LED_ABERTO = LED_BUILTIN;  // aceso = maquete aberta
// luzes LED (fio de cobre com pilhas) acendem quando a maquete abre
const uint8_t  PIN_LUZES     = 31;            // IN1 da placa ULN2003A: luzes 1
const uint8_t  PIN_LUZES2    = 33;            // IN2 da placa ULN2003A: luzes 2
const uint8_t  LUZES_LIGADO  = HIGH;          // ULN2003A liga com HIGH (rele: LOW)
// ---- motores: escolher o driver e o motor ----
const uint8_t  DRIVER_ULN2003 = 0, DRIVER_A4988 = 1, DRIVER_TB6600 = 2;
const uint8_t  DRIVER = DRIVER_TB6600;        // TB6600 (o atual) / placas ULN2003 / A4988
const bool     PASSO_DIR = (DRIVER != DRIVER_ULN2003);   // driver com STEP/DIR/EN (A4988, TB6600)
const uint16_t MICROPASSOS = 8;               // TB6600: micropasso dos DIP (1, 2, 4, 8, 16, 32)
const uint8_t  PULSO_US    = 50;              // largura do impulso PUL (TB6600 >= 2,5 us; 50 us = bem largo)
const uint8_t  ENA_LIGADO  = LOW;             // D40 = GND (0 V) enquanto o motor trabalha; parado = 5 V (motor solto)
const uint8_t  ALIM_5V = 0, ALIM_12V_RESISTENCIA = 1;
const uint8_t  ALIMENTACAO = ALIM_12V_RESISTENCIA;  // ULN2003: 12 V com resistencia (mais rapido) / 5 V
const uint8_t  MOTOR_28BYJ = 0, MOTOR_NEMA17 = 1;
const uint8_t  MOTOR  = MOTOR_NEMA17;         // NEMA 17 (17HE15-1504S) ou 28BYJ-48
const bool     ULN_12V = (DRIVER == DRIVER_ULN2003 && ALIMENTACAO == ALIM_12V_RESISTENCIA);
// pinos: TB6600/A4988 -> {PUL/STEP, DIR, ENA/EN, -}; ULN2003 -> {IN1, IN2, IN3, IN4}
const uint8_t  PIN_M1[4] = {38, 39, 40, 41};  // motor 1
const uint8_t  PIN_M2[4] = {42, 43, 44, 45};  // motor 2
const bool     USAR_MOTOR2 = false;           // so 1 motor ligado (D38..D41); true quando houver 2
// 28BYJ-48: caixa 1:63,68 -> 2037,9 passos inteiros por volta do eixo; em meio passo 4075,77.
// NEMA 17: 200 passos por volta; em 1/4 de passo 800; TB6600 a 1/8: 1600.
// abertura em mm (valores iniciais; podem ser mudados pelo USB e ficam na EEPROM)
const float    ABERTURA_MM = 36.25;           // 29 voltas x 1,25 mm: motor ~40 s com VEL:800
const float    ABERTURA_MAX_MM = 150.0;       // MAXIMO: nunca abre mais de 15 cm
const float    MM_POR_VOLTA = 1.25;           // varao roscado M8: passo 1,25 mm por volta
const float    VOLTAS_ABRIR = ABERTURA_MM / MM_POR_VOLTA;  // 36,25 / 1,25 = 29 voltas
const float    PASSOS_POR_VOLTA = (DRIVER == DRIVER_TB6600) ? 200.0 * MICROPASSOS
                                : (DRIVER == DRIVER_A4988 && MOTOR == MOTOR_NEMA17) ? 800.0
                                : ULN_12V ? 2037.886      // passo inteiro (2 bobinas)
                                : 4075.77;                // meio passo
// velocidade: arranca devagar, acelera ate INTERVALO_MIN_US e trava no fim.
// Os passos sao dados pelo temporizador 5 (interrupcao): o LCD, o leitor e o
// USB nunca atrasam o motor, por isso pode ir ao maximo sem perder passos.
const unsigned long INTERVALO_INICIO_US = ULN_12V ? 3500UL : (DRIVER == DRIVER_TB6600) ? 5000UL : 2000UL;  // arranque e fim (nao perde passos)
// velocidade maxima por defeito (muda-se pelo USB: VEL:800 mais rapido / VEL:1100 mais forca):
//   ULN2003 5 V + 28BYJ  : 700 us (meio passo)    = ~21 rpm
//   ULN2003 12 V + resist: 1500 us (passo inteiro) = ~20 rpm (pulsos mais lentos: tem forca para arrancar)
//   A4988 12 V + 28BYJ   : 350 us = ~42 rpm (o dobro)
//   A4988 12 V + NEMA 17 : 250 us = 300 rpm (12 cm com varao M10 em ~14 s)
//   TB6600 12 V + NEMA 17 a 1/8: 800 us = ~47 rpm (29 voltas = 36 mm em ~40 s; 15 cm em ~2 min 35 s)
//     arranca a 5000 us (7,5 rpm, forca maxima); VEL:400 mais rapido (~1 min 19 s), VEL:1200 mais devagar (~3 min 50 s)
const unsigned long INTERVALO_MIN_US    = ULN_12V ? 1500UL : (DRIVER == DRIVER_TB6600) ? 800UL
                                        : (DRIVER == DRIVER_ULN2003) ? 700UL
                                        : (MOTOR == MOTOR_28BYJ) ? 350UL : 250UL;
const long          RAMPA_PASSOS        = ULN_12V ? 400 : (DRIVER == DRIVER_TB6600) ? 1600 : (DRIVER == DRIVER_ULN2003) ? 800 : 2000;  // acelerar / travar
const uint16_t      VEL_MIN_US = 100, VEL_MAX_US = 10000;   // limites do comando VEL
// TEMPO FIXO: o motor trabalha sempre este tempo a abrir (e a fechar), seja qual
// for a abertura (VOLTAS:). A velocidade e calculada sozinha. 0 = velocidade manual (VEL:)
const uint16_t      TEMPO_ABRIR_S = 40;
const uint16_t      TEMPO_MAX_S   = 600;      // limite do comando TEMPO (10 min)
const bool     INVERTER_M1 = false;           // trocar se o motor 1 rodar ao contrario
const bool     INVERTER_M2 = true;            // folha do outro lado: roda ao contrario
// botao D22: desligado (so o cartao mexe a maquete). true = volta a funcionar
const bool     USAR_BOTAO_D22    = false;
// (se USAR_BOTAO_D22) false = D22 so abre (fechada/parada), nunca inverte o motor
const bool     BOTAO_D22_INVERTE = false;
// cartao: abre / fecha a maquete e inverte o motor a meio do movimento
const bool     QUALQUER_CARTAO_ABRE_MAQUETE = false; // false: so os cartoes autorizados (ruido no leitor nao fecha a maquete)
const unsigned long TEMPO_ENTRE_CARTOES_MS = 3000UL; // depois de um cartao, ignora leituras durante 3 s
                                                     // (a fechadura do DC so abre com cartao autorizado)
// ---- SENSOR DE APROXIMACAO (PIR) - codigo comentado ----
// const bool     PRESENCA_ABRE_MAQUETE = true;  // o PIR da porta (D34) tambem poe o motor a abrir
// const bool     USAR_PIR_MAQUETE   = false;    // 2.o PIR (D35)
// const uint8_t  PIN_PIR_MAQUETE    = 35;
// torre (arvore de Natal)
const uint8_t  PIN_TORRE[4] = {6, 7, 8, 9};   // LEDs da arvore (PWM), de baixo para cima
const uint8_t  PIN_ESTRELA  = 10;             // LED da estrela (PWM)
const bool          USAR_FIM_DE_CURSO  = false;   // true se ligar o D24

// ---------- porta do DC (ajustar a montagem real) ----------
const uint8_t PIN_WG_D0     = 20;    // verde do leitor (pino com interrupcao)
const uint8_t PIN_WG_D1     = 21;    // branco do leitor (pino com interrupcao)
const bool    USAR_SINAIS_LEITOR = false;  // true se ligar azul/amarelo
const uint8_t PIN_LEITOR_LED = 26;   // azul: LOW = LED verde do leitor
const uint8_t PIN_LEITOR_BIP = 28;   // amarelo: LOW = apita
const uint8_t PIN_RELE      = 30;    // IN do modulo de rele
// const uint8_t PIN_PRESENCA  = 34;    // OUT do sensor PIR (comentado)
const uint8_t PIN_CONTACTO  = 36;    // micro-interruptor da porta (COM), NO ao GND
const bool    USAR_CONTACTO = false; // true quando o micro-interruptor (D36) estiver ligado
const bool    CONTACTO_FECHADA_LOW = true;  // true: porta fechada = interruptor carregado (NO)
const unsigned long TEMPO_ABERTA_ALARME_MS = 30000UL;  // aviso se ficar aberta mais tempo
const bool    TRANCAR_AO_FECHAR = true;     // tranca logo que a porta fecha
const uint8_t RELE_LIGADO   = LOW;   // a maioria dos modulos de rele liga com LOW
const unsigned long TEMPO_PORTA_MS    = 10000UL; // a fechadura tranca sozinha 10 s depois de abrir
// const bool          USAR_PRESENCA     = false;   // PIR (D34) - comentado
// const bool          PRESENCA_ABRE     = false;   // true: o PIR tambem abre a fechadura da porta
// const unsigned long AQUECER_PIR_MS    = 30000UL; // o PIR da sinais falsos ao ligar
const bool          CARTAO_ABRE_PORTA = false;   // true: o cartao tambem abre a fechadura da porta
                                                 // (false: o cartao so abre/fecha a maquete)
const unsigned long TEMPO_APRENDER_MS = 20000UL;

// estados da maquete (constantes simples: o IntelliSense do Visual Micro
// nao gosta de enum nos parametros das funcoes)
const uint8_t FECHADO = 0, ABRINDO = 1, ABERTO = 2, FECHANDO = 3, ERRO = 4, PARADO = 5;
uint8_t       estado = FECHADO;
unsigned long tEstado = 0;
// ------------------------------------------------------

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);   // RS, E, D4, D5, D6, D7

const unsigned long DURACAO_MSG_MS    = 4000UL;
const unsigned long DURACAO_EVENTO_MS = 5000UL;

// Mensagens em ciclo (16 caracteres por linha)
const char* const MSG[][2] = {
  {"  FELIZ NATAL!  ", " Equipa DEI CVT "},
  {"  CAMPUS DC 2   ", "                "},
  {"Zona AZUL:      ", "Racks / Servers "},
  {"Zona ROSA:      ", "Energia UPS+Bat "},
  {"Sala de Cabos   ", "Data Hall: racks"},
  {"UPS e Baterias  ", "Gerador + Solar "},
  {"100% reciclado: ", "isopor,toner,UTP"},
  {"Uptime de Natal:", "    99,999%     "},
  {"  FELIZ 2027!   ", "                "},
};
const uint8_t NUM_MSG = sizeof(MSG) / sizeof(MSG[0]);

// Arvore de Natal (2 caracteres) e estrela
byte arvTopo[8] = {0b00100,0b01110,0b01110,0b11111,0b01110,0b11111,0b11111,0b00100};
byte estrela[8] = {0b00100,0b10101,0b01110,0b11111,0b01110,0b10101,0b00100,0b00000};

// Mensagens do tablet (EEPROM)
const uint8_t MAX_TAB = 3, MAGIC = 0xC7;
char    tab[MAX_TAB][2][17];
uint8_t numTab = 0;

void guardarTab() {
  EEPROM.update(0, MAGIC); EEPROM.update(1, numTab);
  for (uint8_t i = 0; i < MAX_TAB; i++)
    for (uint8_t l = 0; l < 2; l++)
      for (uint8_t k = 0; k < 16; k++)
        EEPROM.update(2 + i * 32 + l * 16 + k, tab[i][l][k]);
}

void lerTab() {
  if (EEPROM.read(0) != MAGIC) { numTab = 0; return; }
  numTab = min(EEPROM.read(1), MAX_TAB);
  for (uint8_t i = 0; i < MAX_TAB; i++)
    for (uint8_t l = 0; l < 2; l++) {
      for (uint8_t k = 0; k < 16; k++) tab[i][l][k] = EEPROM.read(2 + i * 32 + l * 16 + k);
      tab[i][l][16] = 0;
    }
}

// copia texto para 16 colunas, completando com espacos
void preencher(char* dst, const char* src, uint8_t n) {
  uint8_t k = 0;
  for (; k < 16 && k < n && src[k]; k++) dst[k] = src[k];
  for (; k < 16; k++) dst[k] = ' ';
  dst[16] = 0;
}

// numero de ecras no ciclo: fixos + tablet
uint8_t totalMsg() { return NUM_MSG + numTab; }

uint8_t       msgAtual = 0;
unsigned long tMsg = 0, tEvento = 0;
bool          emEvento = false;
char          bufU[40], bufM[32];
uint8_t       posU = 0, posM = 0;

void mostrar(const char* l1, const char* l2) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print(l1);
  lcd.setCursor(0, 1); lcd.print(l2);
}

void mostrarMsg(uint8_t n) {
  if (n >= NUM_MSG) {                  // mensagens do tablet
    uint8_t k = n - NUM_MSG;
    if (k < numTab) mostrar(tab[k][0], tab[k][1]);
    return;
  }
  mostrar(MSG[n][0], MSG[n][1]);
  if (n == 0) {                        // arvores nos cantos
    lcd.setCursor(0, 0);  lcd.write(byte(0));
    lcd.setCursor(15, 0); lcd.write(byte(0));
    lcd.setCursor(0, 1);  lcd.write(byte(1));
    lcd.setCursor(15, 1); lcd.write(byte(1));
  }
}

void evento(const char* l1, const char* l2) {
  mostrar(l1, l2);
  emEvento = true;
  tEvento = millis();
}

// ---------------- motores da maquete ----------------
const uint8_t MEIO_PASSO[8] = {0b0001, 0b0011, 0b0010, 0b0110, 0b0100, 0b1100, 0b1000, 0b1001};
const uint8_t PASSO_INTEIRO[4] = {0b0011, 0b0110, 0b1100, 0b1001};   // 2 bobinas sempre ligadas
volatile long posMotor = 0;     // 0 = fechado, passosAbrir = aberto (mudado na interrupcao)
volatile long alvoMotor = 0;
volatile uint16_t intervaloMin = INTERVALO_MIN_US;  // velocidade maxima (VEL:)
float         aberturaMm = ABERTURA_MM, mmPorVolta = MM_POR_VOLTA;
long          passosAbrir = 0;
const int     EE_CAL = 300;     // EEPROM: calibracao (depois dos cartoes)
const uint8_t MAGIC_CAL = 0x83;   // mudou: valores antigos sao ignorados (volta a 29 voltas / 40 s)
uint16_t      tempoAbrirS = TEMPO_ABRIR_S;   // 0 = velocidade manual
void ajustarVelocidade();

// leituras / escritas seguras (o motor anda dentro da interrupcao)
long posAtual() { noInterrupts(); long p = posMotor; interrupts(); return p; }
void definirAlvo(long a) { noInterrupts(); alvoMotor = a; interrupts(); }
void bobinas(bool ligar);
// para o motor: sem mais pulsos e bobinas logo desligadas
void pararMotor() { noInterrupts(); alvoMotor = posMotor; bobinas(false); interrupts(); }
bool motorParado() { noInterrupts(); bool p = (posMotor == alvoMotor); interrupts(); return p; }

float passosPorMm() { return PASSOS_POR_VOLTA / mmPorVolta; }

// abertura sempre em VOLTAS EXATAS (inteiras) do motor: 36,25 mm / 1,25 = 29 voltas
// = 29 x 1600 = 46400 impulsos (~40 s com VEL:800); o motor acaba sempre na mesma posicao do eixo
const bool VOLTAS_INTEIRAS = true;
void calcularPassos() {
  if (aberturaMm > ABERTURA_MAX_MM) aberturaMm = ABERTURA_MAX_MM;   // nunca mais de 15 cm
  if (VOLTAS_INTEIRAS) {
    long voltas = max(1L, lround(aberturaMm / mmPorVolta));
    passosAbrir = lround(voltas * PASSOS_POR_VOLTA);
  } else passosAbrir = lround(aberturaMm * passosPorMm());
}

void lerCal() {
  if (EEPROM.read(EE_CAL) == MAGIC_CAL) {
    EEPROM.get(EE_CAL + 1, aberturaMm);
    EEPROM.get(EE_CAL + 5, mmPorVolta);
    uint16_t v; EEPROM.get(EE_CAL + 9, v);
    if (!(aberturaMm > 0 && aberturaMm < 5000)) aberturaMm = ABERTURA_MM;
    if (!(mmPorVolta >= 0.2 && mmPorVolta < 700)) mmPorVolta = MM_POR_VOLTA;
    if (v >= VEL_MIN_US && v <= VEL_MAX_US) intervaloMin = v;
    uint16_t t; EEPROM.get(EE_CAL + 11, t);
    if (t <= TEMPO_MAX_S) tempoAbrirS = t;
  }
  calcularPassos();
  ajustarVelocidade();
}

void guardarCal() {
  if (aberturaMm > ABERTURA_MAX_MM) aberturaMm = ABERTURA_MAX_MM;   // nunca mais de 15 cm
  calcularPassos();
  ajustarVelocidade();                       // tempo fixo: nova velocidade para a nova abertura
  EEPROM.update(EE_CAL, MAGIC_CAL);
  EEPROM.put(EE_CAL + 1, aberturaMm);
  EEPROM.put(EE_CAL + 5, mmPorVolta);
  EEPROM.put(EE_CAL + 9, (uint16_t)intervaloMin);
  EEPROM.put(EE_CAL + 11, tempoAbrirS);
}

// velocidade (passos/s) a n passos do inicio ou do fim: sobe em linha reta
float velInicio() { return 1e6 / INTERVALO_INICIO_US; }
float velMax()    { return 1e6 / max((unsigned long)intervaloMin, 1UL); }

// tempo aproximado de abertura (acelera, velocidade maxima, trava) com VEL = im
float segundosAbrir(uint16_t im) {
  if (im >= INTERVALO_INICIO_US) return passosAbrir * (im / 1e6);   // devagar: sem rampa
  float v0 = velInicio(), v1 = 1e6 / im;
  long rampa = min(RAMPA_PASSOS, passosAbrir / 2);
  float k = (v1 - v0) / RAMPA_PASSOS;
  float vTopo = v0 + k * rampa;
  float tRampa = (k > 0) ? log(vTopo / v0) / k : rampa / v0;
  return 2 * tRampa + (passosAbrir - 2 * rampa) / vTopo;
}
float segundosAbrir() { return segundosAbrir(intervaloMin); }

// tempo fixo: procura a velocidade com que a abertura demora tempoAbrirS segundos
void ajustarVelocidade() {
  if (!tempoAbrirS) return;                  // velocidade manual (VEL:)
  uint16_t lo = VEL_MIN_US, hi = VEL_MAX_US;
  if (segundosAbrir(hi) <= tempoAbrirS) lo = hi;        // abertura pequena: o mais devagar possivel
  else if (segundosAbrir(lo) >= tempoAbrirS) hi = lo;   // abertura grande: o mais depressa possivel
  while (hi - lo > 1) {
    uint16_t m = (lo + hi) / 2;
    if (segundosAbrir(m) < tempoAbrirS) lo = m; else hi = m;
  }
  uint16_t im = (tempoAbrirS - segundosAbrir(lo) < segundosAbrir(hi) - tempoAbrirS) ? lo : hi;
  noInterrupts(); intervaloMin = im; interrupts();
}

void mostrarCal() {
  Serial.print(F("Abertura: ")); Serial.print(passosAbrir / PASSOS_POR_VOLTA, 2);
  Serial.print(F(" voltas = ")); Serial.print(aberturaMm, 1);
  Serial.print(F(" mm (")); Serial.print(mmPorVolta, 2);
  Serial.print(F(" mm/volta), ")); Serial.print(passosAbrir);
  Serial.print(F(" passos, ~")); Serial.print(segundosAbrir(), 1);
  Serial.print(F(" s. Posicao: ")); Serial.print(posAtual() / passosPorMm(), 1); Serial.println(F(" mm"));
  Serial.print(F("Velocidade: VEL:")); Serial.print(intervaloMin);
  Serial.print(F(" us = ")); Serial.print(velMax(), 0);
  Serial.print(F(" passos/s = ")); Serial.print(velMax() * 60 / PASSOS_POR_VOLTA, 1); Serial.print(F(" rpm"));
  if (tempoAbrirS) { Serial.print(F(" (automatica: TEMPO:")); Serial.print(tempoAbrirS); Serial.println(F(" s)")); }
  else Serial.println(F(" (manual)"));
}
bool          bobinasLigadas = false;

void escreverMotor(const uint8_t* pinos, uint8_t bits) {
  if (pinos == PIN_M2 && !USAR_MOTOR2) return;   // motor 2 nao ligado
  for (uint8_t k = 0; k < 4; k++) digitalWrite(pinos[k], (bits >> k) & 1);
}

// liga / desliga a corrente dos motores (parado: desligado, nao aquece;
// o varao roscado nao deixa a maquete andar sozinha)
void bobinas(bool ligar) {
  if (PASSO_DIR) {
    uint8_t en = (DRIVER == DRIVER_TB6600) ? ENA_LIGADO : LOW;   // EN do A4988: LOW = ligado
    digitalWrite(PIN_M1[2], ligar ? en : !en);     // desligado = motor solto, sem corrente
    digitalWrite(PIN_M2[2], ligar ? en : !en);
  } else if (!ligar) {
    escreverMotor(PIN_M1, 0); escreverMotor(PIN_M2, 0);
  } else if (ULN_12V) {
    escreverMotor(PIN_M1, PASSO_INTEIRO[(INVERTER_M1 ? -posMotor : posMotor) & 3]);
    escreverMotor(PIN_M2, PASSO_INTEIRO[(INVERTER_M2 ? -posMotor : posMotor) & 3]);
  } else {
    escreverMotor(PIN_M1, MEIO_PASSO[(INVERTER_M1 ? -posMotor : posMotor) & 7]);
    escreverMotor(PIN_M2, MEIO_PASSO[(INVERTER_M2 ? -posMotor : posMotor) & 7]);
  }
  bobinasLigadas = ligar;
}

// pino DIR (TB6600/A4988): sentido escrito nos pinos (0 = ainda nao escrito)
int8_t dirPino = 0;
void escreverDir(int8_t dir) {
  digitalWrite(PIN_M1[1], (dir > 0) != INVERTER_M1);
  digitalWrite(PIN_M2[1], (dir > 0) != INVERTER_M2);
  dirPino = dir;
}

// um passo na direcao dir (+1 abre, -1 fecha); posMotor ja foi atualizado.
// TB6600/A4988: so sobe o PUL; o temporizador baixa-o sozinho PULSO_US depois
// (comparacao B), por isso a interrupcao nunca fica parada a espera e o
// leitor de cartoes (D20/D21) e sempre atendido, mesmo com o motor a andar.
void darPasso(int8_t dir) {
  (void)dir;
  if (PASSO_DIR) {
    digitalWrite(PIN_M1[0], HIGH); digitalWrite(PIN_M2[0], HIGH);   // impulso STEP / PUL
  } else {
    bobinas(true);
  }
}

// temporizador 5 (pinos 44/45/46 so usados como digitais): conta a 2 MHz
// comparacao A = hora do passo seguinte; comparacao B = fim do impulso PUL
void iniciarTemporizador() {
  noInterrupts();
  TCCR5A = 0;
  TCCR5B = (1 << WGM52) | (1 << CS51);   // CTC, prescaler 8 -> 0,5 us
  TCNT5  = 0;
  OCR5A  = 1999;                         // 1 ms ate ao primeiro passo
  OCR5B  = PULSO_US * 2 + 20;            // PUL fica HIGH >= PULSO_US
  TIMSK5 |= (1 << OCIE5A) | (1 << OCIE5B);
  interrupts();
}

// fim do impulso PUL (sem delay dentro das interrupcoes)
ISR(TIMER5_COMPB_vect) {
  if (PASSO_DIR) { digitalWrite(PIN_M1[0], LOW); digitalWrite(PIN_M2[0], LOW); }
}

// interrupcao: da um passo e marca a hora do passo seguinte.
// Se o alvo mudar de sentido a meio (cartao a meio do movimento),
// o motor trava suavemente, inverte e segue para o novo alvo.
volatile uint16_t nRampa = 0;   // velocidade atual: passos dentro da rampa (0 = arranque)
volatile int8_t   dirAtual = 0; // sentido em que o motor esta a andar (0 = parado)
ISR(TIMER5_COMPA_vect) {
  static uint16_t imAnt = 0;
  static unsigned long v1 = 0;
  const unsigned long v0 = 1000000UL / INTERVALO_INICIO_US;
  long falta = alvoMotor - posMotor;
  if (falta == 0) {
    if (bobinasLigadas) bobinas(false);   // parado: bobinas desligadas (nao aquece)
    nRampa = 0; dirAtual = 0;
    OCR5A = 1999;                         // volta a ver daqui a 1 ms
    return;
  }
  if (PASSO_DIR && !bobinasLigadas) {    // liga o driver e espera 20 ms antes do 1.o impulso
    bobinas(true);
    nRampa = 0; dirAtual = 0;
    OCR5A = 39999;
    return;
  }
  int8_t dirAlvo = (falta > 0) ? 1 : -1;
  if (dirAtual == 0 || nRampa == 0) dirAtual = dirAlvo;   // parado/devagar: pode inverter ja
  if (PASSO_DIR && dirAtual != dirPino) { // muda o DIR e so da o impulso no tique seguinte
    escreverDir(dirAtual);
    OCR5A = INTERVALO_INICIO_US * 2 - 1;
    return;
  }
  posMotor += dirAtual;
  darPasso(dirAtual);
  // rampa: acelera ate a velocidade maxima, trava antes do alvo e
  // trava tambem quando o alvo passou para o outro lado (depois inverte)
  long faltam = (alvoMotor - posMotor) * dirAtual;      // < 0: alvo ficou para tras
  if (dirAtual != dirAlvo || faltam <= (long)nRampa) { if (nRampa > 0) nRampa--; }
  else if (nRampa < (uint16_t)RAMPA_PASSOS) nRampa++;
  uint16_t im = intervaloMin;
  if (im != imAnt) { imAnt = im; v1 = 1000000UL / im; }  // so faz esta conta quando muda o VEL
  if (im < INTERVALO_INICIO_US && nRampa < (uint16_t)RAMPA_PASSOS) {
    unsigned long v = v0 + (v1 - v0) * nRampa / RAMPA_PASSOS;
    OCR5A = (uint16_t)(2000000UL / v) - 1;  // proximo passo daqui a 1/v segundos
  } else {
    OCR5A = im * 2 - 1;                     // velocidade maxima (sem contas)
  }
}

// ---------------- abrir maquete ----------------
void processar(const char* m);

// luzes LED da maquete (ULN2003A: D31 e D33)
void luzes(bool ligar) {
  static int8_t ant = -1;
  digitalWrite(PIN_LUZES,  ligar ? LUZES_LIGADO : !LUZES_LIGADO);
  digitalWrite(PIN_LUZES2, ligar ? LUZES_LIGADO : !LUZES_LIGADO);
  if (ant != (int8_t)ligar) { Serial.println(ligar ? F("LUZES:ACESAS") : F("LUZES:APAGADAS")); ant = ligar; }
}

// chamado sempre no loop: as luzes seguem a posicao REAL do motor.
// Apagam sempre que o motor esta parado na posicao fechada (0 mm),
// seja qual for o caminho (cartao, D22, FECHAR, PARAR, ZERO...).
int8_t luzesManual = -1;                       // LUZES:1 / LUZES:0 (teste) ate ao proximo movimento
bool   paragem = false;                        // botao PARAR (D47): luzes apagadas ate abrir/fechar outra vez
void atualizarLuzes() {
  bool aberta = (posAtual() != 0) || !motorParado();
  if (paragem) aberta = false;
  luzes(luzesManual >= 0 ? (luzesManual == 1) : aberta);
}

void mudarEstado(uint8_t e) {
  estado = e;
  tEstado = millis();
  if (e == ABRINDO)  definirAlvo(passosAbrir);
  if (e == FECHANDO) {                         // volta sempre o que avancou (ate a posicao 0)
    definirAlvo(0);
    Serial.print(F("A recuar ")); Serial.print(posAtual() / passosPorMm(), 1);
    Serial.print(F(" mm (~")); Serial.print(posAtual() * (intervaloMin / 1e6), 0); Serial.println(F(" s), o mesmo que avancou"));
  }
  if (e == ERRO || e == PARADO) pararMotor();  // para os motores
  digitalWrite(PIN_LED_ABERTO, (e == ABERTO) ? HIGH : LOW);
  luzesManual = -1;                            // luzes voltam a seguir a maquete
  if (e == ABRINDO || e == FECHANDO) paragem = false;   // novo movimento: luzes voltam
  atualizarLuzes();                            // acesas desde que comeca a abrir ate fechar
  const char* txt = nullptr;
  switch (e) {
    case ABRINDO:  txt = "ESTADO:ABRINDO";  break;
    case ABERTO:   txt = "ESTADO:ABERTO";   break;
    case FECHANDO: txt = "ESTADO:FECHANDO"; break;
    case ERRO:     txt = "ESTADO:ERRO";     break;
    case PARADO:   txt = "ESTADO:PARADO";   break;
    case FECHADO:  break;                   // o LCD volta sozinho ao ciclo
  }
  if (txt) { Serial.println(txt); processar(txt); }
  else Serial.println(F("Maquete fechada"));
}

// botao PARAR (D47) e comando PARAR: deixa de mandar pulsos ao driver do
// motor (bobinas desligadas) e apaga as luzes (saidas D31/D33 a 0).
// Funciona sempre: a abrir, a fechar ou com a maquete parada/aberta.
// D22 ou o cartao voltam a mexer a maquete (e as luzes voltam a acender).
void pararTudo() {
  paragem = true;
  if (estado == ABRINDO || estado == FECHANDO) mudarEstado(PARADO);
  else { pararMotor(); atualizarLuzes(); }
  Serial.println(F("PARAR: motor sem pulsos e luzes apagadas"));
}

// ---------------- botoes ----------------
void abrirPorta();
void saidaPorBotao();
void mensagemSeguinte();
void alternarMaquete(const char* quem);
void trancar();
extern bool fechaduraAberta;

const uint8_t NUM_BT = 4;
const uint8_t PIN_BT[NUM_BT] = {PIN_BOTAO, PIN_BT_SAIDA, PIN_BT_PARAR, PIN_BT_MSG};
bool          btUltimo[NUM_BT], btEstavel[NUM_BT];
unsigned long btMuda[NUM_BT];

void iniciarBotoes() {
  for (uint8_t i = 0; i < NUM_BT; i++) {
    pinMode(PIN_BT[i], INPUT_PULLUP);
    btUltimo[i] = btEstavel[i] = HIGH;
    btMuda[i] = 0;
  }
  delay(20);
  for (uint8_t i = 0; i < NUM_BT; i++)
    if (digitalRead(PIN_BT[i]) == LOW) {
      Serial.print(F("AVISO: botao D")); Serial.print(PIN_BT[i]);
      Serial.println(F(" esta sempre carregado (ver ligacao / rodar o botao 90 graus)"));
    }
}

// anti-ressalto: true so no momento em que o botao i e carregado
bool botaoCarregado(uint8_t i) {
  bool v = digitalRead(PIN_BT[i]);
  if (v != btUltimo[i]) { btUltimo[i] = v; btMuda[i] = millis(); }
  if (millis() - btMuda[i] > 30 && v != btEstavel[i]) {
    btEstavel[i] = v;
    if (v == LOW) { Serial.print(F("BOTAO D")); Serial.println(PIN_BT[i]); }
    return v == LOW;
  }
  return false;
}

void lerBotao() {
  if (botaoCarregado(0)) {                    // D22: desligado; so o cartao mexe a maquete
    if (!USAR_BOTAO_D22) Serial.println(F("D22 desligado: use o cartao"));
    else if (BOTAO_D22_INVERTE || estado == FECHADO || estado == PARADO || estado == ERRO)
      alternarMaquete("botao D22");
    else Serial.println(F("D22 ignorado: so o cartao inverte o motor"));
  }
  if (botaoCarregado(1)) saidaPorBotao();     // saida da porta do DC
  if (botaoCarregado(2)) pararTudo();        // D47: para motor e luzes (sempre)
  if (botaoCarregado(3)) mensagemSeguinte();  // LCD
}

// ================= TORRE E ABERTURA AUTOMATICA =================
unsigned long tFesta = 0, tAlarmeTorre = 0;

void torreFesta()  { tFesta = millis(); }        // cartao aceite: tudo a piscar
void torreAlarme() { tAlarmeTorre = millis(); }  // alarme: estrela a piscar

// onda triangular 0..255 com gama (brilho mais natural)
uint8_t onda(unsigned long t, uint16_t periodo, uint16_t desvio) {
  uint16_t f = (uint16_t)((t + desvio) % periodo);
  uint16_t v = (uint32_t)f * 510 / periodo;
  if (v > 255) v = 510 - v;
  return (uint8_t)((v * v) / 255);
}

void atualizarTorre() {
  static unsigned long tAtual = 0;
  unsigned long t = millis();
  if (t - tAtual < 20) return;              // 50 vezes por segundo chega
  tAtual = t;
  uint8_t b[4], estrelaB;
  if (tAlarmeTorre && t - tAlarmeTorre < 5000) {          // alarme
    for (uint8_t i = 0; i < 4; i++) b[i] = 0;
    estrelaB = ((t / 150) % 2) ? 255 : 0;
  } else if (tFesta && t - tFesta < 2000) {                // cartao aceite
    uint8_t v = ((t / 200) % 2) ? 255 : 0;
    for (uint8_t i = 0; i < 4; i++) b[i] = v;
    estrelaB = 255;
  } else if (estado == ABRINDO || estado == FECHANDO) {    // luz a subir / descer
    uint8_t p = (t / 120) % 4;
    if (estado == FECHANDO) p = 3 - p;
    for (uint8_t i = 0; i < 4; i++) b[i] = (i == p) ? 255 : 15;
    estrelaB = 255;
  } else if (estado == ABERTO) {                           // aberta: acesas
    for (uint8_t i = 0; i < 4; i++) b[i] = 200;
    estrelaB = 128 + onda(t, 800, 0) / 2;
  } else {                                                 // normal: cintilar
    for (uint8_t i = 0; i < 4; i++) b[i] = 10 + onda(t, 2400 + i * 370, i * 600) * 3 / 4;
    estrelaB = 60 + onda(t, 3000, 0) * 3 / 4;
  }
  for (uint8_t i = 0; i < 4; i++) analogWrite(PIN_TORRE[i], b[i]);
  analogWrite(PIN_ESTRELA, estrelaB);
}

// cartao: abre se fechada / parada, fecha (e tranca a porta) se aberta / a abrir,
// e a meio do movimento inverte o motor (a fechar -> volta a abrir)
void alternarMaquete(const char* quem) {
  Serial.print(F("MAQUETE: ")); Serial.println(quem);
  if (estado == ABERTO || estado == ABRINDO) {
    if (fechaduraAberta) trancar();
    mudarEstado(FECHANDO);                    // recua o que avancou
  } else {
    mudarEstado(ABRINDO);                     // fechada, parada, erro ou a fechar
  }
}

/* ---- SENSOR DE APROXIMACAO (PIR D35) - codigo comentado ----
void tratarAutomatico() {
  static bool pirAnt = false;
  unsigned long agora = millis();
  if (USAR_PIR_MAQUETE && agora > AQUECER_PIR_MS) {
    bool v = digitalRead(PIN_PIR_MAQUETE) == HIGH;
    if (v && !pirAnt && (estado == FECHADO || estado == FECHANDO)) mudarEstado(ABRINDO);
    pirAnt = v;
  }
}
---- fim do codigo comentado ---- */

void iniciarTorre() {
  for (uint8_t i = 0; i < 4; i++) pinMode(PIN_TORRE[i], OUTPUT);
  pinMode(PIN_ESTRELA, OUTPUT);
  // pinMode(PIN_PIR_MAQUETE, INPUT);          // PIR comentado
}

// ================= LEITOR DE CARTOES WIEGAND =================
// Cada impulso em D0 e um bit 0, em D1 um bit 1. Um cartao = 26 ou 34 bits.
volatile uint64_t      wgDados = 0;
volatile uint8_t       wgBits  = 0;
volatile unsigned long wgTempo = 0;

void wgZero() { wgDados <<= 1;                wgBits++; wgTempo = millis(); }
void wgUm()   { wgDados = (wgDados << 1) | 1; wgBits++; wgTempo = millis(); }

// paridade: true se o numero de bits a 1 for par
bool par(uint32_t v) {
  bool p = true;
  while (v) { p = !p; v &= v - 1; }
  return p;
}

// devolve o numero do cartao, ou 0 se a leitura falhou
uint32_t descodificar(uint64_t d, uint8_t n) {
  if (n == 26) {                    // P + 24 bits + P  (ex.: 160,27060 -> 0010512820)
    uint32_t alto = (uint32_t)(d >> 13) & 0x1FFF;   // paridade par + 12 bits
    uint32_t baixo = (uint32_t)d & 0x1FFF;          // 12 bits + paridade impar
    if (!par(alto) || par(baixo)) return 0;
    return (uint32_t)(d >> 1) & 0xFFFFFF;
  }
  if (n == 34) {                    // P + 32 bits + P
    uint32_t alto = (uint32_t)(d >> 17) & 0x1FFFF;
    uint32_t baixo = (uint32_t)d & 0x1FFFF;
    if (!par(alto) || par(baixo)) return 0;
    return (uint32_t)(d >> 1);
  }
  return 0;
}

// sinal no leitor: LED verde e apito (so se USAR_SINAIS_LEITOR)
// sem delay(), para nao parar os motores da maquete
unsigned long tSinal = 0, durBip = 0, durLed = 0;

void sinalLeitor(bool ok) {
  if (!USAR_SINAIS_LEITOR) return;
  if (ok) pinMode(PIN_LEITOR_LED, OUTPUT);        // LOW = LED verde
  pinMode(PIN_LEITOR_BIP, OUTPUT);                // LOW = apita
  tSinal = millis();
  durBip = ok ? 150 : 600;
  durLed = ok ? 1000 : 0;
}

void desligarSinal() {
  if (durBip && millis() - tSinal > durBip) { pinMode(PIN_LEITOR_BIP, INPUT); durBip = 0; }  // solto = desligado
  if (durLed && millis() - tSinal > durLed) { pinMode(PIN_LEITOR_LED, INPUT); durLed = 0; }
}

// ================= CARTOES AUTORIZADOS (EEPROM) =================
const uint8_t MAX_CARTOES = 20, MAGIC_C = 0x5B;
// cartoes ja autorizados no programa (numero impresso no cartao)
const uint32_t CARTOES_FIXOS[] = {
  10511316UL,   // 0010511316  160,25556
  10512820UL,   // 0010512820  160,27060
};
const int     EE_C = 128;                     // depois das mensagens do tablet
uint32_t cart[MAX_CARTOES];
uint8_t  numCartoes = 0;
bool     aprender = false;
unsigned long tAprender = 0;

void guardarCartoes() {
  EEPROM.update(EE_C, MAGIC_C); EEPROM.update(EE_C + 1, numCartoes);
  for (uint8_t i = 0; i < numCartoes; i++) EEPROM.put(EE_C + 2 + i * 4, cart[i]);
}

void lerCartoes() {
  if (EEPROM.read(EE_C) != MAGIC_C) { numCartoes = 0; return; }
  numCartoes = min(EEPROM.read(EE_C + 1), MAX_CARTOES);
  for (uint8_t i = 0; i < numCartoes; i++) EEPROM.get(EE_C + 2 + i * 4, cart[i]);
}

int8_t juntarCartao(uint32_t c);

// junta os cartoes fixos (se ainda nao estiverem na lista)
void cartoesFixos() {
  for (uint8_t i = 0; i < sizeof(CARTOES_FIXOS) / sizeof(CARTOES_FIXOS[0]); i++)
    juntarCartao(CARTOES_FIXOS[i]);
}

int8_t procurarCartao(uint32_t c) {
  for (uint8_t i = 0; i < numCartoes; i++) if (cart[i] == c) return i;
  return -1;
}

// junta um cartao; devolve o indice ou -1 se a lista estiver cheia
int8_t juntarCartao(uint32_t c) {
  int8_t i = procurarCartao(c);
  if (i >= 0) return i;
  if (numCartoes >= MAX_CARTOES) return -1;
  cart[numCartoes] = c;
  numCartoes++;
  guardarCartoes();
  return numCartoes - 1;
}

void numeroTexto(uint32_t c, char* out) { sprintf(out, "%010lu", (unsigned long)c); }

void listarCartoes() {
  if (!numCartoes) { Serial.println(F("Sem cartoes autorizados (use APRENDER)")); return; }
  char t[12];
  for (uint8_t i = 0; i < numCartoes; i++) {
    numeroTexto(cart[i], t);
    Serial.print(i + 1); Serial.print(F(": ")); Serial.println(t);
  }
}

// ================= PORTA =================
bool          fechaduraAberta = false;
unsigned long tPorta = 0;

void abrirPorta() {
  digitalWrite(PIN_RELE, RELE_LIGADO);
  fechaduraAberta = true;
  tPorta = millis();
}

void trancar() {
  digitalWrite(PIN_RELE, !RELE_LIGADO);
  fechaduraAberta = false;
  Serial.println(F("FECHADURA:DC:TRANCADA"));
}

void fecharPorta() {
  if (fechaduraAberta && millis() - tPorta > TEMPO_PORTA_MS) trancar();
}

// ---------- contacto da porta (micro-interruptor) ----------
bool          portaFisicaAberta = false;
bool          aberturaAutorizada = false;
unsigned long tAbriu = 0, tAvisoAberta = 0;

bool lerContacto() {                          // true = porta aberta
  bool low = digitalRead(PIN_CONTACTO) == LOW;
  return CONTACTO_FECHADA_LOW ? !low : low;   // fio partido = aberta
}

void tratarContacto() {
  static bool ultimo = false, inicio = true;
  static unsigned long tMuda = 0;
  if (!USAR_CONTACTO) return;
  unsigned long agora = millis();
  bool v = lerContacto();
  if (inicio) { portaFisicaAberta = ultimo = v; inicio = false; tAbriu = agora; return; }
  if (v != ultimo) { ultimo = v; tMuda = agora; }
  if (agora - tMuda > 50 && v != portaFisicaAberta) {      // anti-ressalto
    portaFisicaAberta = v;
    if (v) {                                               // abriu
      tAbriu = tAvisoAberta = agora;
      aberturaAutorizada = fechaduraAberta;
      if (aberturaAutorizada) Serial.println(F("PORTA:DC:ABERTA"));
      else {
        Serial.println(F("ALARME:DC:PORTA FORCADA"));
        evento("DC: ALARME!     ", "Porta forcada!  ");
        torreAlarme();
      }
    } else {                                               // fechou
      Serial.println(F("PORTA:DC:FECHADA"));
      aberturaAutorizada = false;
      if (TRANCAR_AO_FECHAR && fechaduraAberta) trancar();
    }
  }
  // aberta tempo demais: avisa a cada TEMPO_ABERTA_ALARME_MS
  if (portaFisicaAberta && agora - tAvisoAberta > TEMPO_ABERTA_ALARME_MS) {
    tAvisoAberta = agora;
    Serial.print(F("ALARME:DC:PORTA ABERTA HA ")); Serial.print((agora - tAbriu) / 1000); Serial.println(F(" s"));
    evento("DC: PORTA ABERTA", "Feche a porta!  ");
  }
}

void estadoPorta() {
  Serial.print(F("Porta DC: "));
  if (USAR_CONTACTO) Serial.print(portaFisicaAberta ? F("aberta") : F("fechada"));
  else Serial.print(F("sem contacto"));
  Serial.print(F(", fechadura "));
  Serial.println(fechaduraAberta ? F("aberta") : F("trancada"));
}

// cartao passado no leitor
unsigned long tCartaoAceite = 0;            // hora do ultimo cartao que mexeu a maquete
void cartaoLido(uint32_t c) {
  char t[12], l2[17];
  numeroTexto(c, t);
  if (aprender) {                             // modo aprender: grava o cartao
    aprender = false;
    int8_t i = juntarCartao(c);
    if (i < 0) {
      Serial.println(F("ERRO: lista de cartoes cheia (20)"));
      evento("Lista de cartoes", "cheia (max 20)  ");
      sinalLeitor(false);
      return;
    }
    Serial.print(F("OK, cartao ")); Serial.print(t); Serial.println(F(" autorizado"));
    snprintf(l2, sizeof(l2), "n.%d gravado", i + 1);
    evento("Cartao novo:    ", l2);
    sinalLeitor(true);
    return;
  }
  int8_t i = procurarCartao(c);
  if (i >= 0) {
    Serial.print(F("CARTAO:DC:")); Serial.println(t);
    sinalLeitor(true);
    bool vaiAbrir = !(estado == ABERTO || estado == ABRINDO);
    tCartaoAceite = millis();
    alternarMaquete("cartao");                // abre / fecha / inverte o motor
    if (vaiAbrir) {
      if (CARTAO_ABRE_PORTA) abrirPorta();
      snprintf(l2, sizeof(l2), "Cartao n.%d", i + 1);
      evento(CARTAO_ABRE_PORTA ? "DC: ENTRADA OK  " : "  BEM-VINDO!    ", l2);
      torreFesta();
    }
  } else {
    Serial.print(F("NEGADO:DC:")); Serial.println(t);
    evento("DC: NEGADO      ", t);
    sinalLeitor(false);
    if (QUALQUER_CARTAO_ABRE_MAQUETE) { tCartaoAceite = millis(); alternarMaquete("cartao"); }  // a porta continua trancada
    else torreAlarme();
  }
}

// botao de saida (do lado de dentro)
void saidaPorBotao() {
  Serial.println(F("SAIDA:DC:BOTAO"));
  abrirPorta();
  evento("DC: SAIDA       ", "Ate logo!       ");
}

/* ---- SENSOR DE APROXIMACAO (PIR D34) - codigo comentado ----
void presenca() {
  Serial.println(F("PRESENCA:DC"));
  if (PRESENCA_ABRE_MAQUETE && (estado == FECHADO || estado == FECHANDO)) mudarEstado(ABRINDO);
  if (PRESENCA_ABRE) {
    abrirPorta();
    evento("DC: SAIDA       ", "Ate logo!       ");
  }
}
---- fim do codigo comentado ---- */

void iniciarAcesso() {
  digitalWrite(PIN_RELE, !RELE_LIGADO);       // fechada antes de ser saida
  pinMode(PIN_RELE, OUTPUT);
  // pinMode(PIN_PRESENCA, INPUT);            // PIR comentado
  pinMode(PIN_CONTACTO, INPUT_PULLUP);
  pinMode(PIN_LEITOR_LED, INPUT);             // solto = desligado
  pinMode(PIN_LEITOR_BIP, INPUT);
  digitalWrite(PIN_LEITOR_LED, LOW);          // quando passar a OUTPUT fica LOW
  digitalWrite(PIN_LEITOR_BIP, LOW);
  pinMode(PIN_WG_D0, INPUT_PULLUP);
  pinMode(PIN_WG_D1, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_WG_D0), wgZero, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_WG_D1), wgUm, FALLING);
  lerCartoes();
  cartoesFixos();
  Serial.print(F("Leitor Wiegand em D20/D21. Cartoes autorizados: ")); Serial.println(numCartoes);
  Serial.println(USAR_CONTACTO ? F("Contacto da porta (D36): ligado") : F("Contacto da porta (D36): desligado"));
}

// chamado no loop
void tratarAcesso() {
  static uint32_t ultimo = 0;
  static unsigned long tUltimo = 0;
  unsigned long agora = millis();

  if (aprender && agora - tAprender > TEMPO_APRENDER_MS) {
    aprender = false;
    Serial.println(F("Modo aprender terminou sem cartao"));
  }

  // cartao completo: 30 ms sem impulsos
  noInterrupts();
  uint8_t n = wgBits;
  bool pronto = n && millis() - wgTempo > 30;
  uint64_t d = wgDados;
  if (pronto) { wgBits = 0; wgDados = 0; }
  interrupts();
  if (pronto) {
    uint32_t c = descodificar(d, n);
    if (!c) {
      Serial.print(F("Leitura com erro (")); Serial.print(n); Serial.println(F(" bits) - passe outra vez"));
    } else if (!aprender && tCartaoAceite && agora - tCartaoAceite < TEMPO_ENTRE_CARTOES_MS) {
      Serial.println(F("Cartao ignorado (menos de 3 s desde o anterior)"));
      ultimo = c; tUltimo = agora;
    } else if (c != ultimo || agora - tUltimo > 2000UL) {   // ignora repeticoes
      ultimo = c; tUltimo = agora;
      cartaoLido(c);
    } else {
      tUltimo = agora;      // cartao ainda encostado ao leitor: nao conta outra vez
    }
  }

  /* ---- SENSOR DE APROXIMACAO (PIR D34) - codigo comentado ----
  static bool pirAnt = false;
  if (USAR_PRESENCA && agora > AQUECER_PIR_MS) {
    bool v = digitalRead(PIN_PRESENCA) == HIGH;
    if (v && !pirAnt) presenca();             // so no inicio do movimento
    pirAnt = v;
  }
  ---- fim do codigo comentado ---- */

  tratarContacto();
  fecharPorta();
  desligarSinal();
}

void ajuda() {
  Serial.println(F("Comandos: MSG:linha1|linha2, LIMPAR, LISTA, ABRIR, FECHAR, PARAR, ERRO,"));
  Serial.println(F("  APRENDER, CARTOES, ADD:0010512820, DEL:0010512820, APAGAR_CARTOES, ABRIR1, PORTA,"));
  Serial.println(F("  VOLTAS:29, TEMPO:40, ABERTURA:36.25, ROSCA:1.25, CARRETO:12, VEL:800, CAL, MOVER:5, ZERO, ENTRADAS, LUZES:1, LUZES:0, AJUDA"));
}

// "0010512820" -> numero; 0 se estiver errado
uint32_t numeroDeTexto(const char* s) {
  if (!isdigit(*s)) return 0;
  return strtoul(s, nullptr, 10);
}

// comandos da porta; devolve true se o comando era deste grupo
bool comandoAcesso(const char* m) {
  if (!strcmp(m, "APRENDER")) {
    aprender = true;
    tAprender = millis();
    Serial.println(F("Passe o cartao no leitor (20 s)"));
    evento("Passe o cartao  ", "a gravar...     ");
  }
  else if (!strcmp(m, "CARTOES")) listarCartoes();
  else if (!strncmp(m, "ADD:", 4)) {
    uint32_t c = numeroDeTexto(m + 4);
    if (!c) { Serial.println(F("ERRO: use ADD:0010512820")); return true; }
    if (juntarCartao(c) < 0) Serial.println(F("ERRO: lista de cartoes cheia (20)"));
    else Serial.println(F("OK, cartao autorizado"));
  }
  else if (!strncmp(m, "DEL:", 4)) {
    int8_t i = procurarCartao(numeroDeTexto(m + 4));
    if (i < 0) { Serial.println(F("ERRO: cartao nao encontrado (ver CARTOES)")); return true; }
    for (uint8_t j = i; j + 1 < numCartoes; j++) cart[j] = cart[j + 1];
    numCartoes--;
    guardarCartoes();
    Serial.println(F("OK, cartao apagado"));
  }
  else if (!strcmp(m, "APAGAR_CARTOES")) {
    numCartoes = 0; guardarCartoes();
    Serial.println(F("OK, todos os cartoes apagados"));
  }
  else if (!strcmp(m, "ABRIR1")) {
    abrirPorta();
    Serial.println(F("OK, porta do DC aberta"));
    evento("DC: ABERTA      ", "pelo tablet     ");
  }
  else if (!strcmp(m, "PORTA")) estadoPorta();
  else if (!strncmp(m, "ABERTURA:", 9) || !strncmp(m, "ROSCA:", 6) || !strncmp(m, "CARRETO:", 8)) {
    char tipo = m[0];                          // A = abertura, R = rosca, C = carreto
    float v = atof(strchr(m, ':') + 1);
    float maximo = (tipo == 'A') ? ABERTURA_MAX_MM : (tipo == 'R') ? 50 : 199;
    if (v < 0.2 || v > maximo) { Serial.println(F("ERRO: valor em mm, ex. ABERTURA:150, ROSCA:1.25 ou CARRETO:12")); return true; }
    if (estado != FECHADO) { Serial.println(F("ERRO: feche a maquete primeiro (FECHAR)")); return true; }
    float voltas = aberturaMm / mmPorVolta;    // ao mudar a rosca mantem as voltas
    if (tipo == 'A') aberturaMm = v;
    else { mmPorVolta = (tipo == 'R') ? v : PI * v; aberturaMm = voltas * mmPorVolta; }
    guardarCal();
    Serial.print(F("OK, ")); mostrarCal();
  }
  else if (!strncmp(m, "VOLTAS:", 7)) {        // abertura em voltas do motor
    float v = atof(m + 7);
    if (v <= 0 || v * mmPorVolta > ABERTURA_MAX_MM + 0.01) { Serial.println(F("ERRO: max 15 cm (VOLTAS:120 com o varao M8)")); return true; }
    if (estado != FECHADO) { Serial.println(F("ERRO: feche a maquete primeiro (FECHAR)")); return true; }
    aberturaMm = v * mmPorVolta;
    guardarCal();
    Serial.print(F("OK, ")); mostrarCal();
  }
  else if (!strncmp(m, "VEL:", 4)) {          // velocidade maxima em us por passo
    long v = atol(m + 4);
    if (v < VEL_MIN_US || v > VEL_MAX_US) { Serial.println(F("ERRO: ex. VEL:800 (100 = mais rapido .. 10000 = devagar)")); return true; }
    tempoAbrirS = 0;                           // velocidade manual: desliga o tempo fixo
    noInterrupts(); intervaloMin = v; interrupts();
    guardarCal();
    Serial.print(F("OK, ")); mostrarCal();
  }
  else if (!strncmp(m, "TEMPO:", 6)) {        // o motor trabalha sempre N segundos
    long v = atol(m + 6);
    if (v < 1 || v > TEMPO_MAX_S) { Serial.println(F("ERRO: ex. TEMPO:40 (segundos, 1..600)")); return true; }
    tempoAbrirS = v;
    guardarCal();
    Serial.print(F("OK, ")); mostrarCal();
  }
  else if (!strcmp(m, "CAL")) mostrarCal();
  else if (!strncmp(m, "MOVER:", 6)) {        // acerto fino da posicao
    if (estado == ABRINDO || estado == FECHANDO) { Serial.println(F("ERRO: espere que pare")); return true; }
    definirAlvo(posAtual() + lround(atof(m + 6) * passosPorMm()));
    Serial.println(F("OK, a mover"));
  }
  else if (!strcmp(m, "LUZES:1")) { luzesManual = 1; atualizarLuzes(); }   // teste das luzes
  else if (!strcmp(m, "LUZES:0")) { luzesManual = 0; atualizarLuzes(); }
  else if (!strcmp(m, "ZERO")) {              // posicao atual = fechada
    noInterrupts(); posMotor = alvoMotor = 0; interrupts();
    estado = FECHADO;
    digitalWrite(PIN_LED_ABERTO, LOW);
    luzesManual = -1; atualizarLuzes();
    Serial.println(F("OK, posicao atual = fechada"));
  }
  else if (!strcmp(m, "ENTRADAS")) {          // diagnostico: estado de botoes e sensores
    for (uint8_t i = 0; i < NUM_BT; i++) {
      Serial.print(F("D")); Serial.print(PIN_BT[i]);
      Serial.print(digitalRead(PIN_BT[i]) == LOW ? F("=carregado  ") : F("=solto  "));
    }
    Serial.println();
    Serial.print(F("PIR: comentado (desligado)"));
    if (USAR_CONTACTO) { Serial.print(F("  contacto D36=")); Serial.println(digitalRead(PIN_CONTACTO)); }
    else Serial.println(F("  contacto da porta: desligado"));
    Serial.print(F("Luzes: D31=")); Serial.print(digitalRead(PIN_LUZES));
    Serial.print(F(" D33=")); Serial.print(digitalRead(PIN_LUZES2));
    Serial.println(digitalRead(PIN_LUZES) == LUZES_LIGADO ? F(" (acesas)") : F(" (apagadas)"));
    Serial.print(F("Motor: PUL D38=")); Serial.print(digitalRead(PIN_M1[0]));
    Serial.print(F(" DIR D39=")); Serial.print(digitalRead(PIN_M1[1]));
    Serial.print(F(" ENA D40=")); Serial.print(digitalRead(PIN_M1[2]));
    Serial.println(bobinasLigadas ? F(" (ENA 0 V: motor a trabalhar)") : F(" (ENA 5 V: motor parado)"));
    Serial.print(F("Estado da maquete: ")); Serial.print(estado);
    Serial.print(F(" (0 fechada, 1 a abrir, 2 aberta, 3 a fechar, 4 erro, 5 parada), posicao "));
    Serial.print(posAtual() / passosPorMm(), 1); Serial.println(F(" mm"));
  }
  else if (!strcmp(m, "AJUDA")) ajuda();
  else return false;
  return true;
}

void processar(const char* m) {
  if (comandoAcesso(m)) return;
  if      (!strcmp(m, "ESTADO:ABRINDO"))  evento("  A ABRIR...    ", "Espreite o DC!  ");
  else if (!strcmp(m, "ESTADO:ABERTO"))   evento("   ABERTO!      ", "Veja os racks   ");
  else if (!strcmp(m, "ESTADO:FECHANDO")) evento("  A FECHAR...   ", "Obrigado!       ");
  else if (!strcmp(m, "ESTADO:ERRO"))     evento("   ALARME!      ", "Pai Natal vem ai");
  else if (!strcmp(m, "ESTADO:PARADO"))   evento(" MAQUETE PARADA ", "Toque p/ seguir ");
  else if (!strncmp(m, "MSG:", 4)) {
    const char* txt = m + 4;
    const char* sep = strchr(txt, '|');
    uint8_t i;
    if (numTab < MAX_TAB) {
      i = numTab++;
    } else {                                   // cheio: descarta a mais antiga
      for (uint8_t j = 0; j + 1 < MAX_TAB; j++) memcpy(tab[j], tab[j + 1], sizeof(tab[j]));
      i = MAX_TAB - 1;
    }
    preencher(tab[i][0], txt, sep ? (uint8_t)(sep - txt) : 16);
    preencher(tab[i][1], sep ? sep + 1 : "", 16);
    guardarTab();
    Serial.print(F("OK, guardada: ")); Serial.print(tab[i][0]); Serial.print('|'); Serial.println(tab[i][1]);
    evento(tab[i][0], tab[i][1]);
  }
  else if (!strcmp(m, "ABRIR"))  mudarEstado(ABRINDO);
  else if (!strcmp(m, "FECHAR")) mudarEstado(FECHANDO);
  else if (!strcmp(m, "ERRO"))   mudarEstado(ERRO);
  else if (!strcmp(m, "PARAR")) pararTudo();
  else if (!strcmp(m, "LIMPAR")) {
    numTab = 0; guardarTab();
    if (msgAtual >= totalMsg()) msgAtual = 0;
    Serial.println(F("OK, mensagens do tablet apagadas"));
  }
  else if (!strcmp(m, "LISTA")) {
    if (!numTab) Serial.println(F("Sem mensagens do tablet"));
    for (uint8_t i = 0; i < numTab; i++) { Serial.print(i + 1); Serial.print(F(": ")); Serial.print(tab[i][0]); Serial.print('|'); Serial.println(tab[i][1]); }
  }
}

// junta caracteres numa linha e processa-a ao chegar o Enter
void lerLinha(Stream& s, char* buf, uint8_t tam, uint8_t& pos) {
  while (s.available()) {
    char c = s.read();
    if (c == '\n' || c == '\r') {
      if (pos) { buf[pos] = 0; processar(buf); pos = 0; }
    } else if (pos < tam - 1) {
      buf[pos++] = c;
    }
  }
}

// botao D48: mostra logo a mensagem seguinte
void mensagemSeguinte() {
  emEvento = false;
  msgAtual = (msgAtual + 1) % totalMsg();
  mostrarMsg(msgAtual);
  tMsg = millis();
}

void setup() {
  Serial.begin(9600);       // USB: tablet / PC
  ENTRADA.begin(9600);      // D19 (RX1): estado vindo da placa de controlo
  lerTab();
  iniciarBotoes();
  pinMode(PIN_FIM, INPUT_PULLUP);
  pinMode(PIN_LED_ABERTO, OUTPUT);
  digitalWrite(PIN_LUZES, !LUZES_LIGADO);      // apagadas antes de ser saida
  digitalWrite(PIN_LUZES2, !LUZES_LIGADO);
  pinMode(PIN_LUZES, OUTPUT);
  pinMode(PIN_LUZES2, OUTPUT);
  for (uint8_t k = 0; k < 4; k++) { pinMode(PIN_M1[k], OUTPUT); pinMode(PIN_M2[k], OUTPUT); }
  bobinas(false);
  iniciarTemporizador();
  Serial.println(F("Campus DC Natal (Mega completo)"));
  Serial.println(F("Luzes (ULN2003A): IN1 -> D31, IN2 -> D33"));
  Serial.println(USAR_MOTOR2 ? F("2 motores: D38..D41 e D42..D45")
                 : PASSO_DIR ? F("1 motor: PUL+ -> D38, DIR+ -> D39, ENA+ -> D40 (PUL-, DIR-, ENA- -> GND)")
                 : F("1 motor: IN1..IN4 -> D38, D39, D40, D41"));
  Serial.print(F("Motor: ")); Serial.print(MOTOR == MOTOR_28BYJ ? F("28BYJ-48") : F("NEMA 17"));
  Serial.println(DRIVER == DRIVER_TB6600 ? F(" (17HE15-1504S) com TB6600 a 12 V, 1/8 passo, 1,5 A")
                 : DRIVER == DRIVER_A4988 ? F(" com A4988 a 12 V")
                 : ULN_12V ? F(" com ULN2003 a 12 V + resistencia (passo inteiro)")
                 : F(" com ULN2003 a 5 V (meio passo)"));
  lerCal();
  mostrarCal();
  iniciarTorre();
  iniciarAcesso();
  ajuda();
  lcd.begin(16, 2);
  lcd.createChar(0, arvTopo);
  lcd.createChar(1, estrela);
  mostrarMsg(0);
  tMsg = millis();
}

void loop() {
  unsigned long agora = millis();
  lerLinha(Serial, bufU, sizeof(bufU), posU);
  lerLinha(ENTRADA, bufM, sizeof(bufM), posM);
  lerBotao();
  tratarAcesso();
  // tratarAutomatico();                     // PIR comentado; a maquete nao fecha sozinha
  atualizarTorre();
  atualizarLuzes();                         // luzes seguem a posicao do motor

  // fim do movimento (os passos sao dados pela interrupcao do temporizador 5)
  if ((estado == ABRINDO || estado == FECHANDO) && motorParado())
    mudarEstado(estado == ABRINDO ? ABERTO : FECHADO);
  // alarme: fim de curso ativo durante o movimento
  if (USAR_FIM_DE_CURSO && (estado == ABRINDO || estado == FECHANDO) && digitalRead(PIN_FIM) == LOW)
    mudarEstado(ERRO);

  if (emEvento && agora - tEvento > DURACAO_EVENTO_MS) {
    emEvento = false;
    mostrarMsg(msgAtual);
    tMsg = agora;
  }
  if (!emEvento && agora - tMsg > DURACAO_MSG_MS) {
    msgAtual = (msgAtual + 1) % totalMsg();
    mostrarMsg(msgAtual);
    tMsg = agora;
  }
}
