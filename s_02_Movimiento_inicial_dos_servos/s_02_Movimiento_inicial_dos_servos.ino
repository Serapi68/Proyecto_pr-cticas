#include <Servo.h>
#define N 3

#define CH2 2

int ch[N];

// Definición de pines
const int pinPWMJoystick = 2;  // Pin digital para leer PWM del joystick (usar interrupción)
const int pinServo1 = 9;       // Pin digital para el primer servomotor
const int pinServo2 = 10;      // Pin digital para el segundo servomotor

// Variables para PWM
volatile unsigned long inicioPulso = 0;
volatile unsigned long duracionPulso = 1500;  // Valor por defecto (centro)
const int minPWM = 1000;       // Ancho de pulso mínimo esperado 
const int maxPWM = 2000;       // Ancho de pulso máximo esperado
const int deadZone = 50;       // Zona muerta en µs

Servo miServo1;  // Primer objeto Servo
Servo miServo2;  // Segundo objeto Servo

// Función de interrupción para medir PWM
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

void setup() {
  Serial.begin(9600);

  pinMode(CH2, INPUT);
  pinMode(pinPWMJoystick, INPUT);
  
  // Configura interrupción para medir PWM
  attachInterrupt(digitalPinToInterrupt(pinPWMJoystick), medirPWM, CHANGE);
  
  miServo1.attach(pinServo1);  // Adjunta el primer servo al pin 9
  miServo2.attach(pinServo2);  // Adjunta el segundo servo al pin 10
  
  // Posición inicial
  miServo1.writeMicroseconds(1500);
  miServo2.writeMicroseconds(1500);
}

void loop() {
  // Filtra valores fuera de rango
  duracionPulso = constrain(duracionPulso, minPWM, maxPWM);
  
  // Aplica zona muerta alrededor del centro (1500 ± deadZone)
  int pulsoServo;
  if (abs(duracionPulso - 1500) < deadZone) {
    pulsoServo = 1500;  
  } else {
    // Mapea directamente el PWM de entrada al PWM de salida
    pulsoServo = duracionPulso;
  }

  // Control de ambos servomotores
  miServo1.writeMicroseconds(pulsoServo);
  miServo2.writeMicroseconds(pulsoServo);  // Mismo valor para ambos servos
  
  // Depuración
  static unsigned long ultimoReporte = 0;
  if (millis() - ultimoReporte > 100) {
    Serial.print("PWM Entrada: ");
    Serial.print(duracionPulso);
    Serial.print(" µs | PWM Salida Servo1: ");
    Serial.print(pulsoServo);
    Serial.print(" µs | PWM Salida Servo2: ");
    Serial.print(pulsoServo);
    Serial.println(" µs");
    ultimoReporte = millis();
  }
  
  ch[1] = pulseIn(CH2, HIGH);

  Serial.print(ch[0]);
  Serial.print(",");
  Serial.print(ch[1]);
  Serial.print(",");
  Serial.println(ch[2]);
  
  delay(100);  // Reducido el delay para mejor respuesta
}