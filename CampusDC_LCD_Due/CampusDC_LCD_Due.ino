/*
  ============================================================
   Campus DC Natal — DEI / CV Telecom
   ECRA LCD 16x2 (1602) — Arduino Due (3,3 V)
  ============================================================
   Versao para o LCD 1602 azul do kit (sem shield TFT).
   Biblioteca: LiquidCrystal v1.0.7 (copia na pasta do projeto,
   nao precisa de instalar; licenca em LiquidCrystal_LICENSE.txt).
   Memoria: o Due nao tem EEPROM; as mensagens do tablet ficam na
   flash com DueFlashStorage (copia na pasta, licenca MIT).
   ATENCAO: carregar um programa novo apaga as mensagens guardadas.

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
   Sem potenciometro: V0 -> resistencia de 1k a 2,2k para GND.
   Se nao aparecer nada, rodar o potenciometro (contraste).
   O LCD e alimentado a 5V mas so RECEBE sinais do Due (3,3 V chega
   para ele). Por isso o RW TEM de ir a GND: assim o LCD nunca
   manda 5 V para os pinos do Due.

   ENTRADA DE ESTADO/SOLAR: Serial1 do Due (RX1 = D19), 9600 baud.
     Placa de controlo TX -> Due D19 (RX1); GND comum.
     Se a placa de controlo for de 5 V (Mega, Uno): usar divisor!
       Mega TX1 (D18) --[1k]--+--> Due D19
                              |
                            [2k]   (ou 2 x 1k em serie)
                              |
                             GND
     Ligar 5 V direto a um pino do Due ESTRAGA o Due.

   MENSAGENS DO TABLET (ou telemovel / PC)
   ----------------------------------------------------------
   Ligar o tablet a porta USB "Programming" do Due com um cabo OTG e abrir uma
   app de terminal serie (ex.: "Serial USB Terminal"), a 9600 baud.
   Escrever e enviar:
     MSG:Feliz Natal|Equipa DEI    -> linha 1 | linha 2 (max 16 cada)
     LIMPAR                         -> apaga as mensagens do tablet
     LISTA                          -> mostra as mensagens guardadas
     SOLAR                          -> mostra os dados do painel solar
   Guarda ate 3 mensagens (ficam mesmo sem corrente) e mostra-as
   no ciclo, depois das mensagens fixas.

   PAINEL SOLAR: a placa de controlo (ex.: Due) envia
   "SOLAR:painel_mV,bateria_mV,%,nivel" a cada 5 s; o LCD mostra-o num ecra proprio no ciclo, ex.:
     Sol 5,2V FORTE
     Bat 3,9V  75%
   O LCD nao tem acentos: textos escritos sem acentos.
  ============================================================
*/
#if !defined(ARDUINO_SAM_DUE)
#error "Placa errada: este projeto e para o Arduino Due. Escolha 'Arduino Due (Programming Port)' na barra do vMicro, ou abra CampusDC_LCD_Uno / CampusDC_LCD_Mega."
#endif
#include "LiquidCrystal.h"     // biblioteca incluida na pasta do projeto (v1.0.7)
#include "DueFlashStorage.h"   // EEPROM do Due (na flash), incluida na pasta

#define ENTRADA Serial1                   // RX1 = D19: estado vindo da placa de controlo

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

// Mensagens do tablet (guardadas na flash)
DueFlashStorage flash;
const uint8_t MAX_TAB = 3, MAGIC = 0xC7;
char    tab[MAX_TAB][2][17];
uint8_t numTab = 0;

// grava tudo de uma vez (cada escrita na flash apaga uma pagina)
void guardarTab() {
  byte buf[2 + MAX_TAB * 32];
  buf[0] = MAGIC; buf[1] = numTab;
  for (uint8_t i = 0; i < MAX_TAB; i++)
    for (uint8_t l = 0; l < 2; l++)
      for (uint8_t k = 0; k < 16; k++)
        buf[2 + i * 32 + l * 16 + k] = tab[i][l][k];
  flash.write(0, buf, sizeof(buf));
}

void lerTab() {
  if (flash.read(0) != MAGIC) { numTab = 0; return; }   // flash nova vem a 0xFF
  numTab = flash.read(1);
  if (numTab > MAX_TAB) numTab = MAX_TAB;
  for (uint8_t i = 0; i < MAX_TAB; i++)
    for (uint8_t l = 0; l < 2; l++) {
      for (uint8_t k = 0; k < 16; k++) tab[i][l][k] = flash.read(2 + i * 32 + l * 16 + k);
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

// Painel solar (vem da placa de controlo)
bool         temSolar = false;
unsigned int solPainel = 0, solBat = 0;
uint8_t      solPct = 0;
char         solNivel = 'N';

void textoSolar(char* l1, char* l2) {
  const char* nv = (solNivel == 'F') ? "FORTE" : (solNivel == 'R') ? "FRACO" : "NOITE";
  char a[24], b[24];                    // folga; preencher() corta a 16
  snprintf(a, sizeof(a), "Sol %u,%uV %s", solPainel / 1000, (solPainel % 1000) / 100, nv);
  snprintf(b, sizeof(b), "Bat %u,%uV  %u%%", solBat / 1000, (solBat % 1000) / 100, solPct);
  preencher(l1, a, 16);
  preencher(l2, b, 16);
}

// numero de ecras no ciclo: fixos + solar + tablet
uint8_t totalMsg() { return NUM_MSG + (temSolar ? 1 : 0) + numTab; }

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
  if (n >= NUM_MSG) {
    uint8_t k = n - NUM_MSG;
    if (temSolar) {
      if (k == 0) { char l1[17], l2[17]; textoSolar(l1, l2); mostrar(l1, l2); return; }
      k--;
    }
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

void processar(const char* m) {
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
  else if (!strncmp(m, "SOLAR:", 6)) {
    const char* p = m + 6;
    solPainel = (unsigned int)atol(p);
    p = strchr(p, ','); if (!p) return; solBat = (unsigned int)atol(++p);
    p = strchr(p, ','); if (!p) return; solPct = (uint8_t)atoi(++p);
    p = strchr(p, ','); if (!p) return; solNivel = *(++p);
    temSolar = true;
  }
  else if (!strcmp(m, "SOLAR")) {
    if (!temSolar) { Serial.println(F("Sem dados do painel solar")); return; }
    char l1[17], l2[17]; textoSolar(l1, l2);
    Serial.println(l1); Serial.println(l2);
  }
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
  Serial.println(F("Campus DC Natal - escreva MSG:linha1|linha2"));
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
