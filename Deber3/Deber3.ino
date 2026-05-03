#define PIN_BTN_INICIO      23
#define PIN_BTN_CLASIF      22
#define PIN_BTN_REINICIO    21

#define PIN_LED_PROCESO     18
#define PIN_LED_INSPECCION  19
#define PIN_LED_FINAL       5
#define PIN_LED_DEBUG       2

typedef enum {
  ESTADO_IDLE,
  ESTADO_AUTH,
  ESTADO_CLASS,
  ESTADO_PROCESS,
  ESTADO_INSPECT,
  ESTADO_READY
} EstadosSistema;

volatile EstadosSistema estadoActual = ESTADO_IDLE;
volatile bool flagIniciarSistema = false;
volatile bool flagRealizarClasific = false;
volatile bool flagReiniciarSistema = false;
volatile bool flagTickTimer = false;
volatile int contadorTicks = 0;
volatile int tiempoObjetivo = 0;

hw_timer_t* timerHardware = NULL;

void IRAM_ATTR isrBotonInicio() {
  if (estadoActual == ESTADO_IDLE) {
    flagIniciarSistema = true;
  }
}

void IRAM_ATTR isrBotonClasificacion() {
  if (estadoActual == ESTADO_AUTH) {
    flagRealizarClasific = true;
  }
}

void IRAM_ATTR isrBotonReinicio() {
  if (estadoActual == ESTADO_READY) {
    flagReiniciarSistema = true;
  }
}

void IRAM_ATTR isrTimerTick() {
  flagTickTimer = true;
}

void iniciarTimerHardware() {
  timerHardware = timerBegin(1000000);
  if (timerHardware == NULL) {
    Serial.println("Error: No se pudo crear el timer");
    return;
  }
  timerAttachInterrupt(timerHardware, &isrTimerTick);
  timerAlarm(timerHardware, 1000000, true, 0);
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n--- Inicializando Celda Robotica ---");

  pinMode(PIN_BTN_INICIO, INPUT_PULLUP);
  pinMode(PIN_BTN_CLASIF, INPUT_PULLUP);
  pinMode(PIN_BTN_REINICIO, INPUT_PULLUP);
  pinMode(PIN_LED_PROCESO, OUTPUT);
  pinMode(PIN_LED_INSPECCION, OUTPUT);
  pinMode(PIN_LED_FINAL, OUTPUT);
  pinMode(PIN_LED_DEBUG, OUTPUT);

  digitalWrite(PIN_LED_PROCESO, LOW);
  digitalWrite(PIN_LED_INSPECCION, LOW);
  digitalWrite(PIN_LED_FINAL, LOW);
  digitalWrite(PIN_LED_DEBUG, LOW);

  attachInterrupt(digitalPinToInterrupt(PIN_BTN_INICIO), isrBotonInicio, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN_CLASIF), isrBotonClasificacion, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN_REINICIO), isrBotonReinicio, FALLING);

  iniciarTimerHardware();

  Serial.println("--- Sistema Listo. Estado: IDLE ---");
}

void loop() {
  if (flagTickTimer) {
    flagTickTimer = false;
    digitalWrite(PIN_LED_DEBUG, !digitalRead(PIN_LED_DEBUG));

    if (estadoActual == ESTADO_PROCESS || estadoActual == ESTADO_INSPECT) {
      contadorTicks++;
      
      if (contadorTicks >= tiempoObjetivo) {
        if (estadoActual == ESTADO_PROCESS) {
          digitalWrite(PIN_LED_PROCESO, LOW);
          estadoActual = ESTADO_INSPECT;
          tiempoObjetivo = 3;
          contadorTicks = 0;
          digitalWrite(PIN_LED_INSPECCION, HIGH);
        } 
        else if (estadoActual == ESTADO_INSPECT) {
          digitalWrite(PIN_LED_INSPECCION, LOW);
          estadoActual = ESTADO_READY;
          digitalWrite(PIN_LED_PROCESO, LOW);
          digitalWrite(PIN_LED_INSPECCION, LOW);
          digitalWrite(PIN_LED_FINAL, HIGH);
          tiempoObjetivo = 0;
          contadorTicks = 0;
        }
      }
    }
  }

  if (flagIniciarSistema) {
    flagIniciarSistema = false;
    if (estadoActual == ESTADO_IDLE) {
      estadoActual = ESTADO_AUTH;
      digitalWrite(PIN_LED_PROCESO, LOW);
      digitalWrite(PIN_LED_INSPECCION, LOW);
      digitalWrite(PIN_LED_FINAL, LOW);
    }
  }
  
  if (flagRealizarClasific) {
    flagRealizarClasific = false;
    if (estadoActual == ESTADO_AUTH) {
      estadoActual = ESTADO_CLASS;
      delay(50);
      estadoActual = ESTADO_PROCESS;
      tiempoObjetivo = 5;
      contadorTicks = 0;
      digitalWrite(PIN_LED_PROCESO, HIGH);
      digitalWrite(PIN_LED_INSPECCION, LOW);
    }
  }
  
  if (flagReiniciarSistema) {
    flagReiniciarSistema = false;
    if (estadoActual == ESTADO_READY) {
      estadoActual = ESTADO_IDLE;
      digitalWrite(PIN_LED_PROCESO, LOW);
      digitalWrite(PIN_LED_INSPECCION, LOW);
      digitalWrite(PIN_LED_FINAL, LOW);
      tiempoObjetivo = 0;
      contadorTicks = 0;
    }
  }
}