#include <Servo.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>

Servo servo1;
SoftwareSerial BTSerial(10, 11); // RX, TX

int sensorP1 = 2;   // Final de carrera piso 1
int sensorP2 = A7;  // Fototransistor piso 2
int sensorP3 = 4;   // Final de carrera piso 3
int vel = 100;      // Velocidad servo

LiquidCrystal_I2C lcd(0x27, 16, 2);  // LCD I2C

int pul_0 = 6;  // Pulsador Piso 1
int pul_1 = 7;  // Pulsador Piso 2
int pul_2 = 8;  // Pulsador Piso 3

int pul[] = { 6, 7, 8 };
int vpul[] = { 1, 1, 1 };  // Ninguno pulsado
int actual = 0;            // Piso actual: desconocido

int sen[] = { 2, A7, 4 };
int vsen[] = { 1, 580, 1 };  // Ascensor en ningún piso: inicializa variables

int detener = 90;  // Detener servo
int subir = 30;    // Ajustado para mayor fuerza al subir
int bajar = 150;   // Ajustado para mayor fuerza al bajar

void setup() {
  // Pullup para pulsadores
  pinMode(pul[0], INPUT_PULLUP);
  pinMode(pul[1], INPUT_PULLUP);
  pinMode(pul[2], INPUT_PULLUP);

  // Pullup para sensores
  pinMode(sensorP1, INPUT_PULLUP);
  pinMode(sensorP2, INPUT);
  pinMode(sensorP3, INPUT_PULLUP);

  pinMode(3, OUTPUT);  // Pin para Servo
  pinMode(5, OUTPUT);  // Pin para Buzzer

  pinMode(A1, OUTPUT);  // Pin para Led Verde
  pinMode(A2, OUTPUT);  // Pin para Led Amarillo
  pinMode(A3, OUTPUT);  // Pin para Led Rojo

  servo1.attach(3);
  servo1.write(detener);  // No girar servo

  // Inicializar LCD
  lcd.begin(16, 2);
  lcd.clear();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("No. de piso: ");
  delay(100);

  Serial.begin(9600);
  BTSerial.begin(9600);  // Velocidad de comunicación con el módulo Bluetooth
  servo1.write(detener);
  lcd.setCursor(13, 0);

  // Identificar en qué piso se encuentra la cabina actualmente
  vsen[0] = digitalRead(sen[0]);  // Leer final de carrera primer piso (1 open)
  if (vsen[0] == 0) {
    actual = 1;
    digitalWrite(A1, HIGH);
  }
  vsen[1] = analogRead(sen[1]);  // Leer IRs segundo piso (567 open, 508 close UMBRAL:545) Si este sensor no funciona debes cambiar el umbral
  if (vsen[1] < 545) {           // Umbral
    actual = 2;
    digitalWrite(A2, HIGH);
  }
  vsen[2] = digitalRead(sen[2]);  // Leer final de carrera tercer piso (1 open)
  if (vsen[2] == 0) {
    actual = 3;
    digitalWrite(A3, HIGH);
  }

  lcd.print("P");
  lcd.print(actual);
}

void loop() {
  // Leer pulsadores
  vpul[0] = digitalRead(pul[0]);
  vpul[1] = digitalRead(pul[1]);
  vpul[2] = digitalRead(pul[2]);

  // Enviar señal de pulsador presionado
  if (vpul[0] == 0) {
    BTSerial.write("1");
    moveToFloor(1);
  } else if (vpul[1] == 0) {
    BTSerial.write("2");
    moveToFloor(2);
  } else if (vpul[2] == 0) {
    BTSerial.write("3");
    moveToFloor(3);
  }

  // Leer sensores
  vsen[0] = digitalRead(sen[0]);  // 1 open
  vsen[1] = analogRead(sen[1]);   // 567 open, 508 close UMBRAL:530
  vsen[2] = digitalRead(sen[2]);  // 1 open

  // Encender Led del piso actual
  if (vsen[0] == 0) {
    actual = 1;
    digitalWrite(A1, HIGH);
    digitalWrite(A2, LOW);
    digitalWrite(A3, LOW);
  }
  if (vsen[1] < 545) {
    actual = 2;
    digitalWrite(A1, LOW);
    digitalWrite(A2, HIGH);
    digitalWrite(A3, LOW);
  }
  if (vsen[2] == 0) {
    actual = 3;
    digitalWrite(A1, LOW);
    digitalWrite(A2, LOW);
    digitalWrite(A3, HIGH);
  }

  // Escribir el piso actual en el LCD
  lcd.setCursor(13, 0);
  lcd.print("P");
  lcd.print(actual);
  lcd.print(" ");

  // Control del ascensor vía Bluetooth
  if (BTSerial.available()) {
    char command = BTSerial.read();
    if (command == '1') {
      moveToFloor(1);
    } else if (command == '2') {
      moveToFloor(2);
    } else if (command == '3') {
      moveToFloor(3);
    }
  }

  delay(100);
}

void moveToFloor(int floor) {
  switch (floor) {
    case 1:
      goToFloor1();
      break;
    case 2:
      goToFloor2();
      break;
    case 3:
      goToFloor3();
      break;
  }
}

void goToFloor1() {
  lcd.setCursor(0, 1);
  lcd.print("Subiendo a P1    "); // Limpia el mensaje después
  if (actual == 1) {
    lcd.setCursor(0, 1);
    lcd.print("Ya estas en P1   ");
    tone(5, 450, 250);
    delay(100);
    servo1.write(detener);  // Detener
  } else {
    while (actual != 1) {
      if (actual > 1) {
        servo1.write(bajar);  // Servo sentido Horario: Bajar
        lcd.setCursor(0, 1);
        lcd.print("Bajando a P1    ");
      } else {
        servo1.write(subir);  // Horario: Subir
        lcd.setCursor(0, 1);
        lcd.print("Subiendo a P1   ");
      }
      vsen[0] = digitalRead(sen[0]);
      if (vsen[0] == 0) {
        actual = 1;
        servo1.write(detener);
        digitalWrite(A1, HIGH);  // Indicador Piso 1
        lcd.setCursor(0, 1);
        lcd.print("Ya estas en P1   ");
        tone(5, 450, 250);
        delay(100);
        break;
      } else {
        // Hacer parpadear el LED mientras se mueve
        digitalWrite(A1, HIGH);
        delay(50);
        digitalWrite(A1, LOW);
        delay(50);
      }
      delay(100);
    }
  }
}

void goToFloor2() {
  lcd.setCursor(0, 1);
  lcd.print("Subiendo a P2    "); // Limpia el mensaje después
  if (actual == 2) {
    lcd.setCursor(0, 1);
    lcd.print("Ya estas en P2   ");
    tone(5, 450, 250);
    delay(100);
    servo1.write(detener);  // Detener
  } else {
    while (actual != 2) {
      if (actual > 2) {
        servo1.write(bajar);  // Servo sentido Horario: Bajar
        lcd.setCursor(0, 1);
        lcd.print("Bajando a P2    ");
      } else {
        servo1.write(subir);  // Horario: Subir
        lcd.setCursor(0, 1);
        lcd.print("Subiendo a P2   ");
      }
      vsen[1] = analogRead(sen[1]);
      if (vsen[1] < 545) {
        actual = 2;
        servo1.write(detener);
        digitalWrite(A2, HIGH);  // Indicador Piso 2
        lcd.setCursor(0, 1);
        lcd.print("Ya estas en P2   ");
        tone(5, 450, 250);
        delay(100);
        break;
      } else {
        // Hacer parpadear el LED mientras se mueve
        digitalWrite(A2, HIGH);
        delay(50);
        digitalWrite(A2, LOW);
        delay(50);
      }
      delay(100);
    }
  }
}

void goToFloor3() {
  lcd.setCursor(0, 1);
  lcd.print("Subiendo a P3    "); // Limpia el mensaje después
  if (actual == 3) {
    lcd.setCursor(0, 1);
    lcd.print("Ya estas en P3   ");
    tone(5, 450, 250);
    delay(100);
    servo1.write(detener);  // Detener
  } else {
    while (actual != 3) {
      if (actual > 3) {
        servo1.write(bajar);  // Servo sentido Horario: Bajar
        lcd.setCursor(0, 1);
        lcd.print("Bajando a P3    ");
      } else {
        servo1.write(subir);  // Horario: Subir
        lcd.setCursor(0, 1);
        lcd.print("Subiendo a P3   ");
      }
      vsen[2] = digitalRead(sen[2]);
      if (vsen[2] == 0) {
        actual = 3;
        servo1.write(detener);
        digitalWrite(A3, HIGH);  // Indicador Piso 3
        lcd.setCursor(0, 1);
        lcd.print("Ya estas en P3   ");
        tone(5, 450, 250);
        delay(100);
        break;
      } else {
        // Hacer parpadear el LED mientras se mueve
        digitalWrite(A3, HIGH);
        delay(50);
        digitalWrite(A3, LOW);
        delay(50);
      }
      delay(100);
    }
  }
}