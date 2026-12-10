/*
  ============================================================
   Campus DC Natal — DEI / CV Telecom
   MEGA 2560 COMPLETO: LCD 16x2 + PORTAO + PORTAS DC1 / DC2
  ============================================================
   Um so programa no Arduino Mega 2560 (5 V), que junta:
     - mensagens no LCD 1602 e comandos do tablet (EEPROM)
     - botao do portao e fim de curso
     - controlo de acesso das portas DC1 e DC2: leitor de cartoes
       RFID RC522, sensor de presenca (PIR) e rele da fechadura
   (versao sem painel solar)
   Bibliotecas: LiquidCrystal v1.0.7 (copia na pasta do projeto,
   licenca em LiquidCrystal_LICENSE.txt), EEPROM e SPI (vem com o
   Mega). O leitor RC522 e lido por codigo proprio (nao precisa
   da biblioteca MFRC522).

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

   PORTAO
   ----------------------------------------------------------
     Botao entre D22 e GND: 1 toque abre (A ABRIR -> ABERTO),
     outro toque fecha (A FECHAR). LED do Mega (D13) = aberto.
     Fim de curso (opcional) entre D24 e GND: se atuar durante o
     movimento mostra ALARME (ativar USAR_FIM_DE_CURSO).

   PORTAS DC1 E DC2 (uma de cada, iguais)
   ----------------------------------------------------------
     Leitor RC522 (alimentar SO com 3,3 V!)   DC1      DC2
       SDA (SS)                               D53      D49
       SCK / MOSI / MISO                      D52 / D51 / D50 (comuns)
       RST                                    D48 (comum)
       3.3V / GND                             3.3V / GND do Mega
     Rele da fechadura (IN)                   D30      D32
     Sensor de presenca PIR (OUT)             D34      D36
     Cartao autorizado -> abre a porta TEMPO_PORTA_MS (5 s).
     Sensor de presenca (do lado de dentro) -> abre para sair.
     Modulo de rele 5 V: VCC 5V, GND, IN no pino. Fechadura 12 V
     com fonte propria nos contactos COM/NO do rele.
     Sem PIR ligado: USAR_PRESENCA = false (pino solto abre a porta
     sozinho).

   COMANDOS PELO USB (tablet com cabo OTG ou PC, 9600 baud)
   ----------------------------------------------------------
     MSG:Feliz Natal|Equipa DEI  -> linha 1 | linha 2 (max 16 cada)
     LIMPAR / LISTA              -> apaga / mostra mensagens guardadas
     ABRIR / FECHAR / ERRO       -> simula o portao (para testar)
     APRENDER:12                 -> o proximo cartao passado fica
                                    autorizado (1 = DC1, 2 = DC2,
                                    12 = as duas portas)
     CARTOES                     -> lista os cartoes autorizados
     ADD:04A1B2C3:12 / DEL:04A1B2C3 -> junta / apaga um cartao
     APAGAR_CARTOES              -> apaga todos os cartoes
     ABRIR1 / ABRIR2             -> abre a porta DC1 / DC2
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
#include <SPI.h>

#define ENTRADA Serial1                   // RX1 = D19: entrada extra opcional

// ---------- portao (ajustar a montagem real) ----------
const uint8_t  PIN_BOTAO    = 22;    // botao para GND
const uint8_t  PIN_FIM      = 24;    // fim de curso / alarme para GND (opcional)
const uint8_t  PIN_LED_ABERTO = LED_BUILTIN;  // aceso = portao aberto
const unsigned long TEMPO_MOVIMENTO_MS = 3000UL;  // quanto demora a abrir/fechar
const bool          USAR_FIM_DE_CURSO  = false;   // true se ligar o D24

// ---------- portas DC1 / DC2 (ajustar a montagem real) ----------
const uint8_t NUM_PORTAS        = 2;
const char* const NOME_PORTA[NUM_PORTAS] = {"DC1", "DC2"};
const uint8_t PIN_SS[NUM_PORTAS]       = {53, 49};  // SDA do leitor RC522
const uint8_t PIN_RFID_RST             = 48;        // RST dos dois leitores
const uint8_t PIN_RELE[NUM_PORTAS]     = {30, 32};  // IN do modulo de rele
const uint8_t PIN_PRESENCA[NUM_PORTAS] = {34, 36};  // OUT do sensor PIR
const uint8_t RELE_LIGADO = LOW;       // a maioria dos modulos de rele liga com LOW
const unsigned long TEMPO_PORTA_MS   = 5000UL;  // quanto tempo a fechadura fica aberta
const bool          USAR_PRESENCA    = true;    // false se nao houver sensor PIR
const bool          PRESENCA_ABRE    = true;    // PIR do lado de dentro abre para sair
const unsigned long AQUECER_PIR_MS   = 30000UL; // o PIR da sinais falsos ao ligar
const unsigned long TEMPO_APRENDER_MS = 20000UL;

// estados do portao (constantes simples: o IntelliSense do Visual Micro
// nao gosta de enum nos parametros das funcoes)
const uint8_t FECHADO = 0, ABRINDO = 1, ABERTO = 2, FECHANDO = 3, ERRO = 4;
uint8_t       estado = FECHADO;
unsigned long tEstado = 0;
// ------------------------------------------------------

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);   // RS, E, D4, D5, D6, D7

const unsigned long DURACAO_MSG_MS    = 4000UL;
const unsigned long DURACAO_EVENTO_MS = 5000UL;

// Mensagens em ciclo (16 caracteres por linha)
const char* const MSG[][2] = {
  {"  FELIZ NATAL!  ", " Equipa DEI CVT "},
  {"CAMPUS DC NATAL ", "Dono obra: DEI  "},
  {"Prazo de entrega", "   17/12/2026   "},
  {"Sala de Cabos   ", "Data Hall: racks"},
  {"UPS e Baterias  ", "Gerador + Solar "},
  {"100% reciclado: ", "isopor,toner,UTP"},
  {"Uptime de Natal:", "    99,999%     "},
  {"Ping Pai Natal: ", "      0 ms      "},
  {"Alarmes ativos: ", "       0        "},
  {"  FELIZ 2027!   ", "Zero incidentes "},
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

// ---------------- portao ----------------
void processar(const char* m);

void mudarEstado(uint8_t e) {
  estado = e;
  tEstado = millis();
  digitalWrite(PIN_LED_ABERTO, (e == ABERTO) ? HIGH : LOW);
  const char* txt = nullptr;
  switch (e) {
    case ABRINDO:  txt = "ESTADO:ABRINDO";  break;
    case ABERTO:   txt = "ESTADO:ABERTO";   break;
    case FECHANDO: txt = "ESTADO:FECHANDO"; break;
    case ERRO:     txt = "ESTADO:ERRO";     break;
    case FECHADO:  break;                   // o LCD volta sozinho ao ciclo
  }
  if (txt) { Serial.println(txt); processar(txt); }
  else Serial.println(F("Portao fechado"));
}

// botao com anti-ressalto: abre se esta fechado, fecha se esta aberto
void lerBotao() {
  static bool ultimo = HIGH, estavel = HIGH;
  static unsigned long tMuda = 0;
  bool agora = digitalRead(PIN_BOTAO);
  if (agora != ultimo) { ultimo = agora; tMuda = millis(); }
  if (millis() - tMuda > 30 && agora != estavel) {
    estavel = agora;
    if (estavel == LOW) {
      if (estado == FECHADO || estado == ERRO) mudarEstado(ABRINDO);
      else if (estado == ABERTO)               mudarEstado(FECHANDO);
    }
  }
}

// ================= LEITOR DE CARTOES RC522 (SPI) =================
// registos do MFRC522
const uint8_t RC_COMMAND = 0x01, RC_COMIRQ = 0x04, RC_ERROR = 0x06, RC_FIFODATA = 0x09,
              RC_FIFOLEVEL = 0x0A, RC_BITFRAMING = 0x0D, RC_COLL = 0x0E, RC_MODE = 0x11,
              RC_TXMODE = 0x12, RC_RXMODE = 0x13, RC_TXCONTROL = 0x14, RC_TXASK = 0x15,
              RC_MODWIDTH = 0x24, RC_TMODE = 0x2A, RC_TPRESCALER = 0x2B,
              RC_TRELOADH = 0x2C, RC_TRELOADL = 0x2D, RC_VERSION = 0x37;
const uint8_t MAX_UID = 7;

bool          leitorOk[NUM_PORTAS];
bool          portaAberta[NUM_PORTAS];
unsigned long tPorta[NUM_PORTAS];
uint8_t       ultUid[NUM_PORTAS][MAX_UID], ultLen[NUM_PORTAS];
unsigned long tUlt[NUM_PORTAS];

void rcEscrever(uint8_t r, uint8_t reg, uint8_t v) {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_SS[r], LOW);
  SPI.transfer((reg << 1) & 0x7E);
  SPI.transfer(v);
  digitalWrite(PIN_SS[r], HIGH);
  SPI.endTransaction();
}

uint8_t rcLer(uint8_t r, uint8_t reg) {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_SS[r], LOW);
  SPI.transfer(((reg << 1) & 0x7E) | 0x80);
  uint8_t v = SPI.transfer(0);
  digitalWrite(PIN_SS[r], HIGH);
  SPI.endTransaction();
  return v;
}

// prepara o leitor; devolve true se ele responde
bool rcIniciar(uint8_t r) {
  rcEscrever(r, RC_COMMAND, 0x0F);            // soft reset
  delay(50);
  rcEscrever(r, RC_TXMODE, 0x00);
  rcEscrever(r, RC_RXMODE, 0x00);
  rcEscrever(r, RC_MODWIDTH, 0x26);
  rcEscrever(r, RC_TMODE, 0x80);              // temporizador de ~25 ms
  rcEscrever(r, RC_TPRESCALER, 0xA9);
  rcEscrever(r, RC_TRELOADH, 0x03);
  rcEscrever(r, RC_TRELOADL, 0xE8);
  rcEscrever(r, RC_TXASK, 0x40);
  rcEscrever(r, RC_MODE, 0x3D);
  rcEscrever(r, RC_TXCONTROL, rcLer(r, RC_TXCONTROL) | 0x03);  // antena ligada
  uint8_t v = rcLer(r, RC_VERSION);
  return v != 0x00 && v != 0xFF;
}

// CRC_A da norma ISO 14443-3 (2 bytes, o menos significativo primeiro)
void crcA(const uint8_t* d, uint8_t n, uint8_t* out) {
  uint16_t crc = 0x6363;
  for (uint8_t i = 0; i < n; i++) {
    uint8_t b = d[i] ^ (uint8_t)(crc & 0xFF);
    b ^= (uint8_t)(b << 4);
    crc = (crc >> 8) ^ ((uint16_t)b << 8) ^ ((uint16_t)b << 3) ^ (b >> 4);
  }
  out[0] = crc & 0xFF;
  out[1] = crc >> 8;
}

// envia bytes ao cartao e recebe a resposta
bool rcTroca(uint8_t r, const uint8_t* env, uint8_t nEnv, uint8_t bits, uint8_t* rec, uint8_t maxRec, uint8_t& nRec) {
  nRec = 0;
  rcEscrever(r, RC_COMMAND, 0x00);            // parar
  rcEscrever(r, RC_COMIRQ, 0x7F);             // limpar avisos
  rcEscrever(r, RC_FIFOLEVEL, 0x80);          // esvaziar FIFO
  for (uint8_t i = 0; i < nEnv; i++) rcEscrever(r, RC_FIFODATA, env[i]);
  rcEscrever(r, RC_BITFRAMING, bits);
  rcEscrever(r, RC_COMMAND, 0x0C);            // transceive
  rcEscrever(r, RC_BITFRAMING, bits | 0x80);  // comecar a enviar
  unsigned long t0 = millis();
  for (;;) {
    uint8_t irq = rcLer(r, RC_COMIRQ);
    if (irq & 0x30) break;                    // resposta recebida
    if ((irq & 0x01) || millis() - t0 > 40) return false;  // sem cartao
  }
  if (rcLer(r, RC_ERROR) & 0x1B) return false;  // erro ou colisao
  uint8_t n = rcLer(r, RC_FIFOLEVEL);
  if (n > maxRec) n = maxRec;
  for (uint8_t i = 0; i < n; i++) rec[i] = rcLer(r, RC_FIFODATA);
  nRec = n;
  return true;
}

// le o numero (UID) do cartao: devolve 4 ou 7 bytes, 0 = sem cartao
uint8_t rcLerUid(uint8_t r, uint8_t* uid) {
  uint8_t rec[5], n, len = 0;
  rcEscrever(r, RC_COLL, rcLer(r, RC_COLL) & 0x7F);
  uint8_t reqa = 0x26;
  if (!rcTroca(r, &reqa, 1, 0x07, rec, 2, n) || n != 2) return 0;
  for (uint8_t nivel = 0; nivel < 2; nivel++) {
    uint8_t sel = nivel ? 0x95 : 0x93;
    uint8_t ac[2] = {sel, 0x20};
    if (!rcTroca(r, ac, 2, 0x00, rec, 5, n) || n != 5) return 0;
    if ((rec[0] ^ rec[1] ^ rec[2] ^ rec[3]) != rec[4]) return 0;
    uint8_t cmd[9] = {sel, 0x70, rec[0], rec[1], rec[2], rec[3], rec[4], 0, 0};
    crcA(cmd, 7, cmd + 7);
    uint8_t sak[3];
    if (!rcTroca(r, cmd, 9, 0x00, sak, 3, n) || n != 3) return 0;
    if (nivel == 0 && rec[0] == 0x88) {       // UID de 7 bytes: continua
      if (!(sak[0] & 0x04)) return 0;
      for (uint8_t k = 1; k < 4; k++) uid[len++] = rec[k];
    } else {
      for (uint8_t k = 0; k < 4; k++) uid[len++] = rec[k];
      break;
    }
  }
  uint8_t halt[4] = {0x50, 0x00, 0, 0};       // cartao em pausa ate sair do leitor
  crcA(halt, 2, halt + 2);
  rcTroca(r, halt, 4, 0x00, rec, 0, n);
  return len;
}

// ================= CARTOES AUTORIZADOS (EEPROM) =================
// cada cartao: [tamanho][UID 7 bytes][portas: bit0 = DC1, bit1 = DC2]
const uint8_t MAX_CARTOES = 20, MAGIC_C = 0x5A, TAM_C = 9;
const int     EE_C = 128;                     // depois das mensagens do tablet
uint8_t cart[MAX_CARTOES][TAM_C];
uint8_t numCartoes = 0;
uint8_t aprenderPortas = 0;                   // 0 = nao esta a aprender
unsigned long tAprender = 0;

void guardarCartoes() {
  EEPROM.update(EE_C, MAGIC_C); EEPROM.update(EE_C + 1, numCartoes);
  for (uint8_t i = 0; i < numCartoes; i++)
    for (uint8_t k = 0; k < TAM_C; k++) EEPROM.update(EE_C + 2 + i * TAM_C + k, cart[i][k]);
}

void lerCartoes() {
  if (EEPROM.read(EE_C) != MAGIC_C) { numCartoes = 0; return; }
  numCartoes = min(EEPROM.read(EE_C + 1), MAX_CARTOES);
  for (uint8_t i = 0; i < numCartoes; i++)
    for (uint8_t k = 0; k < TAM_C; k++) cart[i][k] = EEPROM.read(EE_C + 2 + i * TAM_C + k);
}

int8_t procurarCartao(const uint8_t* uid, uint8_t len) {
  for (uint8_t i = 0; i < numCartoes; i++)
    if (cart[i][0] == len && !memcmp(&cart[i][1], uid, len)) return i;
  return -1;
}

void uidTexto(const uint8_t* uid, uint8_t len, char* out) {
  const char* hex = "0123456789ABCDEF";
  for (uint8_t i = 0; i < len; i++) { out[2 * i] = hex[uid[i] >> 4]; out[2 * i + 1] = hex[uid[i] & 15]; }
  out[2 * len] = 0;
}

// "04A1B2C3" -> bytes; devolve o tamanho (4 ou 7) ou 0 se estiver errado
uint8_t uidDeTexto(const char* s, uint8_t* uid) {
  uint8_t len = 0;
  while (isxdigit(s[0]) && isxdigit(s[1]) && len < MAX_UID) {
    char h[3] = {s[0], s[1], 0};
    uid[len++] = (uint8_t)strtoul(h, nullptr, 16);
    s += 2;
  }
  if (*s && *s != ':') return 0;
  return (len == 4 || len == 7) ? len : 0;
}

// "1" -> DC1, "2" -> DC2, "12" ou nada -> as duas
uint8_t portasDeTexto(const char* s) {
  uint8_t m = 0;
  for (; *s; s++) if (*s >= '1' && *s < '1' + NUM_PORTAS) m |= 1 << (*s - '1');
  return m ? m : (1 << NUM_PORTAS) - 1;
}

void imprimirPortas(uint8_t m) {
  bool primeira = true;
  for (uint8_t p = 0; p < NUM_PORTAS; p++)
    if (m & (1 << p)) { if (!primeira) Serial.print('+'); Serial.print(NOME_PORTA[p]); primeira = false; }
}

// junta (ou atualiza) um cartao; devolve o indice ou -1 se a lista estiver cheia
int8_t juntarCartao(const uint8_t* uid, uint8_t len, uint8_t portas) {
  int8_t i = procurarCartao(uid, len);
  if (i < 0) {
    if (numCartoes >= MAX_CARTOES) return -1;
    i = numCartoes++;
    memset(cart[i], 0, TAM_C);
    cart[i][0] = len;
    memcpy(&cart[i][1], uid, len);
  }
  cart[i][8] = portas;
  guardarCartoes();
  return i;
}

void listarCartoes() {
  if (!numCartoes) { Serial.println(F("Sem cartoes autorizados (use APRENDER:12)")); return; }
  char t[15];
  for (uint8_t i = 0; i < numCartoes; i++) {
    uidTexto(&cart[i][1], cart[i][0], t);
    Serial.print(i + 1); Serial.print(F(": ")); Serial.print(t); Serial.print(F(" -> "));
    imprimirPortas(cart[i][8]); Serial.println();
  }
}

// ================= PORTAS =================
void abrirPorta(uint8_t p) {
  digitalWrite(PIN_RELE[p], RELE_LIGADO);
  portaAberta[p] = true;
  tPorta[p] = millis();
}

void fecharPortas() {
  for (uint8_t p = 0; p < NUM_PORTAS; p++)
    if (portaAberta[p] && millis() - tPorta[p] > TEMPO_PORTA_MS) {
      digitalWrite(PIN_RELE[p], !RELE_LIGADO);
      portaAberta[p] = false;
      Serial.print(F("PORTA:")); Serial.print(NOME_PORTA[p]); Serial.println(F(":FECHADA"));
    }
}

// cartao passado no leitor da porta p
void cartaoLido(uint8_t p, const uint8_t* uid, uint8_t len) {
  char t[15], l1[17], l2[17];
  uidTexto(uid, len, t);
  if (aprenderPortas) {                       // modo aprender: grava o cartao
    int8_t i = juntarCartao(uid, len, aprenderPortas);
    if (i < 0) {
      Serial.println(F("ERRO: lista de cartoes cheia (20)"));
      evento("Lista de cartoes", "cheia (max 20)  ");
    } else {
      Serial.print(F("OK, cartao ")); Serial.print(t); Serial.print(F(" autorizado em "));
      imprimirPortas(aprenderPortas); Serial.println();
      snprintf(l2, sizeof(l2), "n.%d gravado", i + 1);
      evento("Cartao novo:    ", l2);
    }
    aprenderPortas = 0;
    return;
  }
  int8_t i = procurarCartao(uid, len);
  if (i >= 0 && (cart[i][8] & (1 << p))) {
    abrirPorta(p);
    Serial.print(F("ENTRADA:")); Serial.print(NOME_PORTA[p]); Serial.print(':'); Serial.println(t);
    snprintf(l1, sizeof(l1), "%s: ENTRADA OK", NOME_PORTA[p]);
    snprintf(l2, sizeof(l2), "Cartao n.%d", i + 1);
    evento(l1, l2);
  } else {
    Serial.print(F("NEGADO:")); Serial.print(NOME_PORTA[p]); Serial.print(':'); Serial.println(t);
    snprintf(l1, sizeof(l1), "%s: NEGADO", NOME_PORTA[p]);
    evento(l1, "Cartao invalido ");
  }
}

// sensor de presenca do lado de dentro
void presenca(uint8_t p) {
  char l1[17];
  Serial.print(F("PRESENCA:")); Serial.println(NOME_PORTA[p]);
  if (PRESENCA_ABRE) {
    abrirPorta(p);
    snprintf(l1, sizeof(l1), "%s: SAIDA", NOME_PORTA[p]);
    evento(l1, "Ate logo!       ");
  } else {
    snprintf(l1, sizeof(l1), "%s: presenca", NOME_PORTA[p]);
    evento(l1, "Passe o cartao  ");
  }
}

void iniciarAcesso() {
  for (uint8_t p = 0; p < NUM_PORTAS; p++) {
    digitalWrite(PIN_RELE[p], !RELE_LIGADO);  // fechada antes de ser saida
    pinMode(PIN_RELE[p], OUTPUT);
    pinMode(PIN_SS[p], OUTPUT);
    digitalWrite(PIN_SS[p], HIGH);
    pinMode(PIN_PRESENCA[p], INPUT);
  }
  SPI.begin();
  pinMode(PIN_RFID_RST, OUTPUT);
  digitalWrite(PIN_RFID_RST, LOW);
  delayMicroseconds(10);
  digitalWrite(PIN_RFID_RST, HIGH);
  delay(50);
  for (uint8_t p = 0; p < NUM_PORTAS; p++) {
    leitorOk[p] = rcIniciar(p);
    Serial.print(F("Leitor ")); Serial.print(NOME_PORTA[p]);
    Serial.println(leitorOk[p] ? F(": OK") : F(": NAO ENCONTRADO (ver ligacoes)"));
  }
  lerCartoes();
  Serial.print(F("Cartoes autorizados: ")); Serial.println(numCartoes);
}

// chamado no loop: le um leitor de cada vez e os sensores de presenca
void tratarAcesso() {
  static unsigned long tLeitura = 0, tProcura = 0;
  static uint8_t rAtual = 0;
  static bool pirAnt[NUM_PORTAS];
  unsigned long agora = millis();

  if (aprenderPortas && agora - tAprender > TEMPO_APRENDER_MS) {
    aprenderPortas = 0;
    Serial.println(F("Modo aprender terminou sem cartao"));
  }

  if (agora - tLeitura >= 100) {
    tLeitura = agora;
    rAtual = (rAtual + 1) % NUM_PORTAS;
    if (leitorOk[rAtual]) {
      uint8_t uid[MAX_UID];
      uint8_t len = rcLerUid(rAtual, uid);
      if (len) {
        // o mesmo cartao no mesmo leitor so conta de 3 em 3 s
        bool repetido = len == ultLen[rAtual] && !memcmp(uid, ultUid[rAtual], len) &&
                        millis() - tUlt[rAtual] < 3000UL;
        memcpy(ultUid[rAtual], uid, len); ultLen[rAtual] = len; tUlt[rAtual] = millis();
        if (!repetido) cartaoLido(rAtual, uid, len);
      }
    }
  }

  // leitor que nao respondeu: tentar outra vez a cada 10 s
  if (agora - tProcura > 10000UL) {
    tProcura = agora;
    for (uint8_t p = 0; p < NUM_PORTAS; p++)
      if (!leitorOk[p] && (leitorOk[p] = rcIniciar(p))) {
        Serial.print(F("Leitor ")); Serial.print(NOME_PORTA[p]); Serial.println(F(": OK"));
      }
  }

  if (USAR_PRESENCA && agora > AQUECER_PIR_MS)
    for (uint8_t p = 0; p < NUM_PORTAS; p++) {
      bool v = digitalRead(PIN_PRESENCA[p]) == HIGH;
      if (v && !pirAnt[p]) presenca(p);       // so no inicio do movimento
      pirAnt[p] = v;
    }

  fecharPortas();
}

void ajuda() {
  Serial.println(F("Comandos: MSG:linha1|linha2, LIMPAR, LISTA, ABRIR, FECHAR, ERRO,"));
  Serial.println(F("  APRENDER:12, CARTOES, ADD:UID:12, DEL:UID, APAGAR_CARTOES, ABRIR1, ABRIR2, AJUDA"));
}

// comandos das portas; devolve true se o comando era deste grupo
bool comandoAcesso(const char* m) {
  uint8_t uid[MAX_UID], len;
  if (!strncmp(m, "APRENDER", 8)) {
    aprenderPortas = portasDeTexto(m + 8);
    tAprender = millis();
    Serial.print(F("Passe o cartao em qualquer leitor (20 s) para "));
    imprimirPortas(aprenderPortas); Serial.println();
    evento("Passe o cartao  ", "a gravar...     ");
  }
  else if (!strcmp(m, "CARTOES")) listarCartoes();
  else if (!strncmp(m, "ADD:", 4)) {
    len = uidDeTexto(m + 4, uid);
    if (!len) { Serial.println(F("ERRO: use ADD:04A1B2C3:12")); return true; }
    const char* sep = strchr(m + 4, ':');
    uint8_t portas = portasDeTexto(sep ? sep + 1 : "");
    if (juntarCartao(uid, len, portas) < 0) Serial.println(F("ERRO: lista de cartoes cheia (20)"));
    else { Serial.print(F("OK, autorizado em ")); imprimirPortas(portas); Serial.println(); }
  }
  else if (!strncmp(m, "DEL:", 4)) {
    len = uidDeTexto(m + 4, uid);
    int8_t i = len ? procurarCartao(uid, len) : -1;
    if (i < 0) { Serial.println(F("ERRO: cartao nao encontrado (ver CARTOES)")); return true; }
    for (uint8_t j = i; j + 1 < numCartoes; j++) memcpy(cart[j], cart[j + 1], TAM_C);
    numCartoes--;
    guardarCartoes();
    Serial.println(F("OK, cartao apagado"));
  }
  else if (!strcmp(m, "APAGAR_CARTOES")) {
    numCartoes = 0; guardarCartoes();
    Serial.println(F("OK, todos os cartoes apagados"));
  }
  else if (!strncmp(m, "ABRIR", 5) && m[5] >= '1' && m[5] < '1' + NUM_PORTAS && !m[6]) {
    uint8_t p = m[5] - '1';
    char l1[17];
    abrirPorta(p);
    Serial.print(F("OK, porta ")); Serial.print(NOME_PORTA[p]); Serial.println(F(" aberta"));
    snprintf(l1, sizeof(l1), "%s: ABERTA", NOME_PORTA[p]);
    evento(l1, "pelo tablet     ");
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

void setup() {
  Serial.begin(9600);       // USB: tablet / PC
  ENTRADA.begin(9600);      // D19 (RX1): estado vindo da placa de controlo
  lerTab();
  pinMode(PIN_BOTAO, INPUT_PULLUP);
  pinMode(PIN_FIM, INPUT_PULLUP);
  pinMode(PIN_LED_ABERTO, OUTPUT);
  Serial.println(F("Campus DC Natal (Mega completo)"));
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

  // fim do movimento do portao
  if ((estado == ABRINDO || estado == FECHANDO) && agora - tEstado > TEMPO_MOVIMENTO_MS)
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
