// Pin Relay (Active LOW: LOW = ON, HIGH = OFF)
#define RELAY1 7
#define RELAY2 6
#define RELAY3 5
#define RELAY4 4

#define RELAY_ON  LOW
#define RELAY_OFF HIGH

String dataMasuk = "";

void setup() {
  // Menggunakan Hardware Serial bawaan (Pin 0 = RX, Pin 1 = TX)
  Serial.begin(9600);

  pinMode(RELAY1, OUTPUT);
  pinMode(RELAY2, OUTPUT);
  pinMode(RELAY3, OUTPUT);
  pinMode(RELAY4, OUTPUT);

  // Kondisi awal: semua relay OFF
  setSemuaRelay(RELAY_OFF);
}

void loop() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    
    if (c == '\n') {
      dataMasuk.trim();
      if (dataMasuk.length() > 0) {
        prosesPerintah(dataMasuk);
      }
      dataMasuk = "";
    } else {
      dataMasuk += c;
    }
  }
}

void prosesPerintah(String cmd) {
  if (cmd == "R1:1") {
    digitalWrite(RELAY1, RELAY_ON);
  } else if (cmd == "R1:0") {
    digitalWrite(RELAY1, RELAY_OFF);
  } else if (cmd == "R2:1") {
    digitalWrite(RELAY2, RELAY_ON);
  } else if (cmd == "R2:0") {
    digitalWrite(RELAY2, RELAY_OFF);
  } else if (cmd == "R3:1") {
    digitalWrite(RELAY3, RELAY_ON);
  } else if (cmd == "R3:0") {
    digitalWrite(RELAY3, RELAY_OFF);
  } else if (cmd == "R4:1") {
    digitalWrite(RELAY4, RELAY_ON);
  } else if (cmd == "R4:0") {
    digitalWrite(RELAY4, RELAY_OFF);
  } else if (cmd == "ALL:1") {
    setSemuaRelay(RELAY_ON);
  } else if (cmd == "ALL:0") {
    setSemuaRelay(RELAY_OFF);
  } else {
    return;
  }

  // Kirim konfirmasi balik ke ESP32 lewat Pin 1 (TX)
  Serial.println("OK:" + cmd);
}

void setSemuaRelay(int status) {
  digitalWrite(RELAY1, status);
  digitalWrite(RELAY2, status);
  digitalWrite(RELAY3, status);
  digitalWrite(RELAY4, status);
}