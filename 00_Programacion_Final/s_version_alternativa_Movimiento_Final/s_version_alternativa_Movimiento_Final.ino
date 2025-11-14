#include <Servo.h>

// Definición de pines
const int pinPWMJoystick = 2;       // Eje Y (principal: adelante/atrás)
const int pinPWMJoystickControl = 3; // Eje X (dirección: izquierda/derecha)
const int pinServo1 = 9;            // Servo izquierdo
const int pinServo2 = 10;           // Servo derecho
const int pinPWMFreno = 4;           // Freno de mano

// Variables para PWM
volatile unsigned long inicioPulso = 0;
volatile unsigned long duracionPulso = 1500; 
volatile unsigned long inicioPulsoControl = 0;
volatile unsigned long duracionPulsoControl = 1500; 

// Configuración
const int minPWM = 1000;
const int maxPWM = 2000;
const int deadZone = 150;            // Zona muerta en µs
const int tamanoMuestra = 10;        // Tamaño del filtro promedio
const unsigned long tiempoMuestreo = 100; // Periodo de muestreo (ms)

// Variables de filtrado
unsigned long muestrasPWMPrincipal[tamanoMuestra];
unsigned long muestrasPWMControl[tamanoMuestra];
int indiceMuestra = 0;

// Variables de movimiento
unsigned long tiempoAnterior = 0;
float distanciaRecorrida = 0.0;      // En metros
const float radioRueda = 0.05;       // Radio de la rueda (metros)
const float maxVelAngular = 2.0;     // Velocidad angular máxima (rad/s)
const float factorGiro = 1.2;        // Sensibilidad de giro (ajustable)

Servo miServo1;  // Rueda izquierda
Servo miServo2;  // Rueda derecha

// Interrupciones para lectura de PWM
void medirPWM() {
  if (digitalRead(pinPWMJoystick) == HIGH) {
    inicioPulso = micros();
  } else if (inicioPulso != 0) {
    duracionPulso = micros() - inicioPulso;
    inicioPulso = 0;
  }
}

void medirPWMControl() {
  if (digitalRead(pinPWMJoystickControl) == HIGH) {
    inicioPulsoControl = micros();
  } else if (inicioPulsoControl != 0) {
    duracionPulsoControl = micros() - inicioPulsoControl;
    inicioPulsoControl = 0;
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(pinPWMJoystick, INPUT);
  pinMode(pinPWMJoystickControl, INPUT);
  pinMode(pinPWMFreno, INPUT);
  attachInterrupt(digitalPinToInterrupt(pinPWMJoystick), medirPWM, CHANGE);
  attachInterrupt(digitalPinToInterrupt(pinPWMJoystickControl), medirPWMControl, CHANGE);
  
  miServo1.attach(pinServo1);
  miServo2.attach(pinServo2);
  miServo1.writeMicroseconds(1500);
  miServo2.writeMicroseconds(1500);
  
  tiempoAnterior = millis();
  
  // Inicializar filtros
  for (int i = 0; i < tamanoMuestra; i++) {
    muestrasPWMPrincipal[i] = 1500;
    muestrasPWMControl[i] = 1500;
  }
}

void loop() {
  // Limitar valores PWM
  duracionPulso = constrain(duracionPulso, minPWM, maxPWM);
  duracionPulsoControl = constrain(duracionPulsoControl, minPWM, maxPWM);

  // Filtrado de señales
  static unsigned long ultimoMuestreo = 0;
  if (millis() - ultimoMuestreo >= tiempoMuestreo) {
    muestrasPWMPrincipal[indiceMuestra] = duracionPulso;
    muestrasPWMControl[indiceMuestra] = duracionPulsoControl;
    indiceMuestra = (indiceMuestra + 1) % tamanoMuestra;
    ultimoMuestreo = millis();
  }

  // Calcular promedios
  float sumaPWMPrincipal = 0;
  float sumaPWMControl = 0;
  for (int i = 0; i < tamanoMuestra; i++) {
    sumaPWMPrincipal += muestrasPWMPrincipal[i];
    sumaPWMControl += muestrasPWMControl[i];
  }
  float promedioPWMPrincipal = sumaPWMPrincipal / tamanoMuestra;
  float promedioPWMControl = sumaPWMControl / tamanoMuestra;

  // Verificar freno de mano
  static unsigned long lastCheck = 0;
  static bool maquinaHabilitada = false;
  if (millis() - lastCheck >= 100) {
    unsigned long pulseWidth = pulseIn(pinPWMFreno, HIGH);
    maquinaHabilitada = (pulseWidth > 1500);
    lastCheck = millis();
  }

  float velLinealPromedio = 0;
  
  if (maquinaHabilitada) {
    // Convertir PWM a valores normalizados [-1, 1]
    float y = (duracionPulso - 1500.0) / 500.0;   // Eje Y: adelante/atrás
    float x = (duracionPulsoControl - 1500.0) / 500.0; // Eje X: izquierda/derecha

    // Aplicar zona muerta
    if (abs(y) < deadZone/500.0) y = 0;
    if (abs(x) < deadZone/500.0) x = 0;

    // Control diferencial (fórmula clave)
    float izquierda = y + (x * factorGiro);
    float derecha  = y - (x * factorGiro);

    // Limitar valores [-1, 1]
    izquierda = constrain(izquierda, -1.0, 1.0);
    derecha = constrain(derecha, -1.0, 1.0);

    // Convertir a pulsos PWM
    int pulsoServo1 = 1500 + (izquierda * 500);  // Servo izquierdo
    int pulsoServo2 = 1500 - (derecha * 500);    // Servo derecho (invertido)

    // Asegurar límites válidos
    pulsoServo1 = constrain(pulsoServo1, minPWM, maxPWM);
    pulsoServo2 = constrain(pulsoServo2, minPWM, maxPWM);

    // Enviar comandos a servos
    miServo1.writeMicroseconds(pulsoServo1);
    miServo2.writeMicroseconds(pulsoServo2);

    // Calcular velocidad para distancia (usando promedio filtrado)
    float y_prom = (promedioPWMPrincipal - 1500.0) / 500.0;
    if (abs(y_prom) < deadZone/500.0) y_prom = 0;
    velLinealPromedio = y_prom * (maxVelAngular * radioRueda);
  } else {
    // Frenar
    miServo1.writeMicroseconds(1500);
    miServo2.writeMicroseconds(1500);
  }

  // Actualizar distancia
  unsigned long tiempoActual = millis();
  float deltaTiempo = (tiempoActual - tiempoAnterior) / 1000.0;
  tiempoAnterior = tiempoActual;
  distanciaRecorrida += velLinealPromedio * deltaTiempo;

  // Reporte serial - Formato original para Serial Plotter
  static unsigned long ultimoReporte = 0;
  if (millis() - ultimoReporte > 100) {
    Serial.print(promedioPWMPrincipal); // Señal PWM principal
    Serial.print(" ");
    Serial.print(promedioPWMControl);   // Señal PWM de control
    Serial.print(" Velocidad ");
    Serial.print(velLinealPromedio);    // Velocidad lineal
    Serial.print(" Distancia ");
    Serial.println(distanciaRecorrida); // Distancia recorrida
    
    ultimoReporte = millis();
  }

  delay(30);
}