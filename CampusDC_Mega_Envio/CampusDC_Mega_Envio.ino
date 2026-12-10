/*
  ============================================================
   Campus DC Natal — DEI / CV Telecom
   MEGA 2560: ENVIA ESTADO E PAINEL SOLAR PARA O LCD
  ============================================================
   Este programa corre no Arduino Mega 2560 e manda, pelo Serial1
   (TX1 = D18), as linhas que o programa do LCD entende:

     ESTADO:ABRINDO   ESTADO:ABERTO   ESTADO:FECHANDO   ESTADO:ERRO
     SOLAR:painel_mV,bateria_mV,percentagem,nivel   (a cada 5 s)
        nivel: F = sol forte, R = fraco, N = noite

   Usar com o LCD no Uno/Nano (CampusDC_LCD_Uno) ou no Due
   (CampusDC_LCD_Due). O LCD no proprio Mega (CampusDC_LCD_Mega)
   nao precisa deste programa.

   LIGACOES
   ----------------------------------------------------------
   Para o LCD:
     Mega TX1 (D18) -> Uno/Nano D8               (fio direto, 5 V)
     Mega TX1 (D18) -> 1k -> Due D19, D19 -> 2k -> GND  (divisor!)
     Mega GND       -> GND da placa do LCD

   Painel solar (A0) e bateria (A1), cada um com um divisor
   10k / 10k (mede ate 10 V):
     + do painel  --[10k]--+--> A0        + da bateria --[10k]--+--> A1
                           |                                    |
                         [10k]                                [10k]
                           |                                    |
                          GND                                  GND
     O - do painel e o - da bateria ligam ao GND do Mega.

   Botao do portao: entre D22 e GND (usa o pull-up interno).
     1 toque: abre (ABRINDO -> ABERTO). Outro toque: fecha.
   Fim de curso (opcional): entre D24 e GND. Se ficar ativo
     durante o movimento, envia ESTADO:ERRO.
   LED do Mega (D13) aceso = portao aberto.

   COMANDOS PELO USB (Serial Monitor a 9600 baud), para testar:
     ABRIR, FECHAR, ERRO  -> envia o estado ao LCD
     SOLAR                -> mostra as leituras do painel aqui
     MSG:linha1|linha2, LIMPAR, LISTA -> reencaminhados ao LCD
  ============================================================
*/
#if !defined(__AVR_ATmega2560__)
#error "Placa errada: este projeto e para o Arduino Mega 2560. Escolha 'Arduino Mega or Mega 2560' na barra do vMicro."
#endif

#define LCD Serial1                 // TX1 = D18: vai para a placa do LCD

// ---------- configuracao (ajustar a montagem real) ----------
const uint8_t PIN_PAINEL   = A0;
const uint8_t PIN_BATERIA  = A1;
const uint8_t PIN_BOTAO    = 22;    // botao para GND
const uint8_t PIN_FIM      = 24;    // fim de curso / alarme para GND (opcional)
const uint8_t PIN_LED_ABERTO = LED_BUILTIN;   // aceso = portao aberto

const uint8_t  DIV_PAINEL  = 2;     // divisor 10k/10k -> tensao real = 2 x pino
const uint8_t  DIV_BATERIA = 2;
const uint16_t VREF_MV     = 5000;  // referencia do ADC do Mega (5 V)

const uint16_t BAT_VAZIA_MV = 3300; // 0 %   (bateria de litio 1 celula)
const uint16_t BAT_CHEIA_MV = 4200; // 100 %
const uint16_t SOL_FORTE_MV = 4500; // acima disto: FORTE
const uint16_t SOL_FRACO_MV = 1000; // acima disto: FRACO; abaixo: NOITE

const unsigned long PERIODO_SOLAR_MS = 5000UL;
const unsigned long TEMPO_MOVIMENTO_MS = 3000UL;   // quanto demora a abrir/fechar
const bool USAR_FIM_DE_CURSO = false;               // true se ligar o D24
// ------------------------------------------------------------

// estados do portao (constantes simples: o IntelliSense do Visual Micro
// nao gosta de enum nos parametros das funcoes)
const uint8_t FECHADO = 0, ABRINDO = 1, ABERTO = 2, FECHANDO = 3, ERRO = 4;
uint8_t       estado = FECHADO;
unsigned long tEstado = 0, tSolar = 0;

// le um pino analogico (media de 16 leituras) e devolve mV reais
uint16_t lerMv(uint8_t pino, uint8_t divisor) {
  uint32_t soma = 0;
  for (uint8_t i = 0; i < 16; i++) soma += analogRead(pino);
  return (uint16_t)((soma * VREF_MV * divisor) / (16UL * 1023UL));
}

uint8_t percentagem(uint16_t mv) {
  if (mv <= BAT_VAZIA_MV) return 0;
  if (mv >= BAT_CHEIA_MV) return 100;
  return (uint8_t)(((uint32_t)(mv - BAT_VAZIA_MV) * 100UL) / (BAT_CHEIA_MV - BAT_VAZIA_MV));
}

char nivel(uint16_t painelMv) {
  if (painelMv >= SOL_FORTE_MV) return 'F';
  if (painelMv >= SOL_FRACO_MV) return 'R';
  return 'N';
}

// monta "SOLAR:painel,bateria,pct,nivel" em buf
void textoSolar(char* buf, size_t tam) {
  uint16_t p = lerMv(PIN_PAINEL, DIV_PAINEL);
  uint16_t b = lerMv(PIN_BATERIA, DIV_BATERIA);
  snprintf(buf, tam, "SOLAR:%u,%u,%u,%c", p, b, percentagem(b), nivel(p));
}

void enviarSolar() {
  char buf[40];
  textoSolar(buf, sizeof(buf));
  LCD.println(buf);
}

void mudarEstado(uint8_t e) {
  estado = e;
  tEstado = millis();
  const char* txt = nullptr;
  switch (e) {
    case ABRINDO:  txt = "ESTADO:ABRINDO";  break;
    case ABERTO:   txt = "ESTADO:ABERTO";   break;
    case FECHANDO: txt = "ESTADO:FECHANDO"; break;
    case ERRO:     txt = "ESTADO:ERRO";     break;
    case FECHADO:  break;                   // o LCD volta sozinho ao ciclo
  }
  if (txt) { LCD.println(txt); Serial.print(F("Enviado: ")); Serial.println(txt); }
  else Serial.println(F("Portao fechado"));
  digitalWrite(PIN_LED_ABERTO, (e == ABERTO) ? HIGH : LOW);
}

// botao: abre se esta fechado, fecha se esta aberto
void carregouBotao() {
  if (estado == FECHADO || estado == ERRO) mudarEstado(ABRINDO);
  else if (estado == ABERTO)               mudarEstado(FECHANDO);
}

// botao com anti-ressalto (atua ao carregar)
void lerBotao() {
  static bool ultimo = HIGH, estavel = HIGH;
  static unsigned long tMuda = 0;
  bool agora = digitalRead(PIN_BOTAO);
  if (agora != ultimo) { ultimo = agora; tMuda = millis(); }
  if (millis() - tMuda > 30 && agora != estavel) {
    estavel = agora;
    if (estavel == LOW) carregouBotao();
  }
}

void processarUsb(const char* m) {
  if      (!strcmp(m, "ABRIR"))  mudarEstado(ABRINDO);
  else if (!strcmp(m, "FECHAR")) mudarEstado(FECHANDO);
  else if (!strcmp(m, "ERRO"))   mudarEstado(ERRO);
  else if (!strcmp(m, "SOLAR"))  { char buf[40]; textoSolar(buf, sizeof(buf)); Serial.println(buf); }
  else if (!strncmp(m, "MSG:", 4) || !strcmp(m, "LIMPAR") || !strcmp(m, "LISTA")) {
    LCD.println(m); Serial.print(F("Reencaminhado ao LCD: ")); Serial.println(m);
  }
  else Serial.println(F("Comandos: ABRIR, FECHAR, ERRO, SOLAR, MSG:l1|l2, LIMPAR, LISTA"));
}

void lerUsb() {
  static char buf[40];
  static uint8_t pos = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (pos) { buf[pos] = 0; processarUsb(buf); pos = 0; }
    } else if (pos < sizeof(buf) - 1) {
      buf[pos++] = c;
    }
  }
}

void setup() {
  Serial.begin(9600);                  // USB: PC / testes
  LCD.begin(9600);                     // TX1 (D18): placa do LCD
  pinMode(PIN_BOTAO, INPUT_PULLUP);
  pinMode(PIN_FIM, INPUT_PULLUP);
  pinMode(PIN_LED_ABERTO, OUTPUT);
  Serial.println(F("Campus DC Natal - Mega envio. Comandos: ABRIR, FECHAR, ERRO, SOLAR"));
  enviarSolar();
  tSolar = millis();
}

void loop() {
  unsigned long agora = millis();
  lerUsb();
  lerBotao();

  // fim do movimento
  if ((estado == ABRINDO || estado == FECHANDO) && agora - tEstado > TEMPO_MOVIMENTO_MS)
    mudarEstado(estado == ABRINDO ? ABERTO : FECHADO);

  // alarme: fim de curso ativo durante o movimento
  if (USAR_FIM_DE_CURSO && (estado == ABRINDO || estado == FECHANDO) && digitalRead(PIN_FIM) == LOW)
    mudarEstado(ERRO);

  if (agora - tSolar >= PERIODO_SOLAR_MS) {
    tSolar = agora;
    enviarSolar();
  }
}
