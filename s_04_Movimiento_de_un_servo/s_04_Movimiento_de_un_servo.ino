#include <Servo.h>

// Definición de pines
const int pinPWMJoystick = 2;  // Pin digital para leer PWM del joystick (usar interrupción)
const int pinServo = 9;        // Pin digital para el servomotor

// Variables para PWM
volatile unsigned long inicioPulso = 0;
volatile unsigned long duracionPulso = 1500;  // Valor por defecto (centro)
const int minPWM = 1000;       // Ancho de pulso mínimo esperado 
const int maxPWM = 2000;        // Ancho de pulso máximo esperado 
const int deadZone = 50;        // Zona muerta en 

Servo miServo;  // Crea un objeto Servo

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
  pinMode(pinPWMJoystick, INPUT);
  
  // Configura interrupción para medir PWM
  attachInterrupt(digitalPinToInterrupt(pinPWMJoystick), medirPWM, CHANGE);
  
  miServo.attach(pinServo);  // Adjunta el servo al pin
  
  Serial.begin(9600);  // Inicia comunicación serial para depuración
}

void loop() {
  // Filtra valores fuera de rango
  duracionPulso = constrain(duracionPulso, minPWM, maxPWM);
  
  // Aplica zona muerta alrededor del centro (1500 ± deadZone)
  int pulsoServo;
  if (abs(duracionPulso - 1500) < deadZone) {
    pulsoServo = 1500;  // Posición central
  } else {
    // Mapea directamente el PWM de entrada al PWM de salida
    pulsoServo = duracionPulso;
  }
  
  // Escribe el valor al servo
  miServo.writeMicroseconds(pulsoServo);
  
  // Para depuración (opcional)
  static unsigned long ultimoReporte = 0;
  if (millis() - ultimoReporte > 100) {
    Serial.print("PWM Entrada: ");
    Serial.print(duracionPulso);
    Serial.print(" µs | PWM Salida: ");
    Serial.print(pulsoServo);
    Serial.println(" µs");
    ultimoReporte = millis();
  }
  
  delay(10);  // Pequeña pausa
}
