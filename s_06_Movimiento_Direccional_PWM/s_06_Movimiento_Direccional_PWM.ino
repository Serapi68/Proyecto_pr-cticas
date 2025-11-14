#include <Servo.h>

// Definición de pines
const int pinPWMJoystick = 2; // Pin para PWM del joystick principal (adelante/atrás)
const int pinPWMJoystickControl = 3; // Pin para PWM del joystick de control (dirección)
const int pinServo1 = 9; // Pin para el servo1 (rueda izquierda)
const int pinServo2 = 10; // Pin para el servo2 (rueda derecha)

// Variables para PWM del joystick principal
volatile unsigned long inicioPulso = 0;
volatile unsigned long duracionPulso = 1500; // Valor por defecto (centro)

// Variables para PWM del joystick de control
volatile unsigned long inicioPulsoControl = 0;
volatile unsigned long duracionPulsoControl = 1500; // Valor por defecto (centro)

// Constantes
const int minPWM = 1000; // Ancho de pulso mínimo 
const int maxPWM = 2000; // Ancho de pulso máximo 
const int deadZone = 50; // Zona muerta en 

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
  attachInterrupt(digitalPinToInterrupt(pinPWMJoystick), medirPWM, CHANGE);
  attachInterrupt(digitalPinToInterrupt(pinPWMJoystickControl), medirPWMControl, CHANGE);
  miServo1.attach(pinServo1);
  miServo2.attach(pinServo2);
  miServo1.writeMicroseconds(1500);
  miServo2.writeMicroseconds(1500);
}

void loop() {
  // Limita los valores PWM al rango válido
  duracionPulso = constrain(duracionPulso, minPWM, maxPWM);
  duracionPulsoControl = constrain(duracionPulsoControl, minPWM, maxPWM);

  // Determina el pulso base para adelante/atrás
  int basePulso = (abs(duracionPulso - 1500) < deadZone) ? 1500 : duracionPulso;

  // Determina la dirección del movimiento
  bool haciaAdelante = (basePulso > 1500);

  // Calcula atenuación según la dirección del movimiento y la señal de control
  float atenuacionServo1 = 1.0; // Sin atenuación por defecto
  float atenuacionServo2 = 1.0; // Sin atenuación por defecto

  if (duracionPulsoControl > 1500) {
    // Girar a la derecha
    if (haciaAdelante) {
      atenuacionServo1 = map(duracionPulsoControl, 1500, maxPWM, 100, 0) / 100.0; // Atenúa Servo1
    } else {
      atenuacionServo2 = map(duracionPulsoControl, 1500, maxPWM, 100, 0) / 100.0; // Atenúa Servo2
    }
  } else if (duracionPulsoControl < 1500) {
    // Girar a la izquierda
    if (haciaAdelante) {
      atenuacionServo2 = map(duracionPulsoControl, 1500, minPWM, 100, 0) / 100.0; // Atenúa Servo2
    } else {
      atenuacionServo1 = map(duracionPulsoControl, 1500, minPWM, 100, 0) / 100.0; // Atenúa Servo1
    }
  }

  // Asegura que la atenuación esté entre 0 y 1
  atenuacionServo1 = constrain(atenuacionServo1, 0.0, 1.0);
  atenuacionServo2 = constrain(atenuacionServo2, 0.0, 1.0);

  // Aplica el movimiento base con atenuación
  int pulsoServo1 = 1500 + (basePulso - 1500) * atenuacionServo1;
  int pulsoServo2 = 1500 + (basePulso - 1500) * atenuacionServo2;

  // Limita los valores de salida
  pulsoServo1 = constrain(pulsoServo1, minPWM, maxPWM);
  pulsoServo2 = constrain(pulsoServo2, minPWM, maxPWM);

  // Escribe los valores a los servos
  miServo1.writeMicroseconds(pulsoServo1);
  miServo2.writeMicroseconds(pulsoServo2);

  delay(20); // Pequeño retraso para estabilidad
}