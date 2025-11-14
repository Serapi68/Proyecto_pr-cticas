#include <Servo.h>

// Definición de pines
const int pinPWMJoystick = 2; // Pin para PWM del joystick principal (adelante/atrás)
const int pinPWMJoystickControl = 3; // Pin para PWM del joystick de control (dirección)
const int pinServo1 = 9; // Pin para el servo1 (rueda izquierda)
const int pinServo2 = 10; // Pin para el servo2 (rueda derecha)
const int pinPWMMaquina = 4; // Pin para la nueva señal PWM de estado de máquina

// Variables para PWM del joystick principal
volatile unsigned long inicioPulso = 0;
volatile unsigned long duracionPulso = 1500; // Valor por defecto (centro)

// Variables para PWM del joystick de control
volatile unsigned long inicioPulsoControl = 0;
volatile unsigned long duracionPulsoControl = 1500; // Valor por defecto (centro)

// Constantes
const int minPWM = 1000; // Ancho de pulso mínimo (µs)
const int maxPWM = 2000; // Ancho de pulso máximo (µs)
const int deadZone = 100; // Zona muerta en µs

// Parámetros de muestreo
const int tamanoMuestra = 10; // Número de muestras a almacenar en el vector
const unsigned long tiempoMuestreo = 100; // Intervalo de muestreo en ms

// Arreglos para almacenar las muestras (vectores)
unsigned long muestrasPWMPrincipal[tamanoMuestra];
unsigned long muestrasPWMControl[tamanoMuestra];
int indiceMuestra = 0;

// Variables para medición de distancia
unsigned long tiempoAnterior = 0;
float distanciaRecorrida = 0.0; // En metros
const float radioRueda = 0.05; // Radio de la rueda en metros (ajusta según tu sistema)
const float maxVelAngular = 2.0; // Velocidad angular máxima en rad/s (ajusta según servo)

Servo miServo1; // Servo1 (rueda izquierda)
Servo miServo2; // Servo2 (rueda derecha)

// Interrupción para medir PWM del joystick principal
void medirPWM() {
  if (digitalRead(pinPWMJoystick) == HIGH) {
    inicioPulso = micros();
  } else {
    if (inicioPulso != 0) {
      duracionPulso = micros() - inicioPulso;
      inicioPulso = 0;
    }
  }
}

// Interrupción para medir PWM del joystick de control
void medirPWMControl() {
  if (digitalRead(pinPWMJoystickControl) == HIGH) {
    inicioPulsoControl = micros();
  } else {
    if (inicioPulsoControl != 0) {
      duracionPulsoControl = micros() - inicioPulsoControl;
      inicioPulsoControl = 0;
    }
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(pinPWMJoystick, INPUT);
  pinMode(pinPWMJoystickControl, INPUT);
  pinMode(pinPWMMaquina, INPUT);
  attachInterrupt(digitalPinToInterrupt(pinPWMJoystick), medirPWM, CHANGE);
  attachInterrupt(digitalPinToInterrupt(pinPWMJoystickControl), medirPWMControl, CHANGE);
  miServo1.attach(pinServo1);
  miServo2.attach(pinServo2);
  miServo1.writeMicroseconds(1500);
  miServo2.writeMicroseconds(1500);
  tiempoAnterior = millis();
  // Inicializa arreglos de muestreo
  for (int i = 0; i < tamanoMuestra; i++) {
    muestrasPWMPrincipal[i] = 1500;
    muestrasPWMControl[i] = 1500;
  }
}

void loop() {
  // Limita los valores PWM al rango válido
  duracionPulso = constrain(duracionPulso, minPWM, maxPWM);
  duracionPulsoControl = constrain(duracionPulsoControl, minPWM, maxPWM);

  // Muestreo de las señales PWM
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

  // Verificar estado de la máquina
  static unsigned long lastCheck = 0;
  static bool maquinaHabilitada = false;
  if (millis() - lastCheck >= 100) {
    unsigned long pulseWidth = pulseIn(pinPWMMaquina, HIGH);
    maquinaHabilitada = (pulseWidth > 1500);
    lastCheck = millis();
  }

  float velLinealPromedio = 0;
  if (maquinaHabilitada) {
    // Zona muerta asimétrica (adelante y atrás)
    int basePulso;
    if (duracionPulso > 1500 && (duracionPulso - 1500) < deadZone) {
      basePulso = 1500; // Zona muerta para adelante
    } else if (duracionPulso < 1500 && (1500 - duracionPulso) < deadZone) {
      basePulso = 1500; // Zona muerta para atrás
    } else {
      basePulso = duracionPulso; // Fuera de zona muerta
    }

    bool haciaAdelante = (basePulso > 1500);

    // Calcula atenuación según la dirección del movimiento y la señal de control
    float atenuacionServo1 = 1.0;
    float atenuacionServo2 = 1.0;

    if (duracionPulsoControl > 1500) {
      if (haciaAdelante) {
        atenuacionServo1 = map(duracionPulsoControl, 1500, maxPWM, 100, 0) / 100.0;
      } else {
        atenuacionServo2 = map(duracionPulsoControl, 1500, maxPWM, 100, 0) / 100.0;
      }
    } else if (duracionPulsoControl < 1500) {
      if (haciaAdelante) {
        atenuacionServo2 = map(duracionPulsoControl, 1500, minPWM, 100, 0) / 100.0;
      } else {
        atenuacionServo1 = map(duracionPulsoControl, 1500, minPWM, 100, 0) / 100.0;
      }
    }

    atenuacionServo1 = constrain(atenuacionServo1, 0.0, 1.0);
    atenuacionServo2 = constrain(atenuacionServo2, 0.0, 1.0);

    // Aplica el movimiento base con atenuación
    int pulsoServo1 = 1500 + (basePulso - 1500) * atenuacionServo1;
    int pulsoServo2 = 1500 - (basePulso - 1500) * atenuacionServo2; // Invertido para servo2

    pulsoServo1 = constrain(pulsoServo1, minPWM, maxPWM);
    pulsoServo2 = constrain(pulsoServo2, minPWM, maxPWM);

    miServo1.writeMicroseconds(pulsoServo1);
    miServo2.writeMicroseconds(pulsoServo2);

    // Cálculo de velocidad
    float velAngularPromedio = (promedioPWMPrincipal - 1500.0) / 500.0 * maxVelAngular;
    velLinealPromedio = velAngularPromedio * radioRueda;
  } else {
    miServo1.writeMicroseconds(1500);
    miServo2.writeMicroseconds(1500);
  }

  // Actualizar distancia
  unsigned long tiempoActual = millis();
  float deltaTiempo = (tiempoActual - tiempoAnterior) / 1000.0; // En segundos
  tiempoAnterior = tiempoActual;
  distanciaRecorrida += velLinealPromedio * deltaTiempo;

  // Enviar datos al Serial Plotter
  static unsigned long ultimoReporte = 0;
  if (millis() - ultimoReporte > 100) {
    Serial.print(promedioPWMPrincipal); // Señal PWM principal
    Serial.print(" ");
    Serial.print(promedioPWMControl); // Señal PWM de control
    Serial.print(" Velocidad ");
    Serial.print(velLinealPromedio); // Velocidad lineal
    Serial.print(" Distancia ");
    Serial.println(distanciaRecorrida); // Distancia recorrida
    ultimoReporte = millis();
    delay(30);
  }

  delay(20);
}
