#include <SPI.h>
#include <MFRC522.h>
#include <Stepper.h>

#define RST_PIN 9
#define SS_PIN 10
MFRC522 mfrc522(SS_PIN, RST_PIN);

const int stepsPerRevolution = 2048;
Stepper myStepper(stepsPerRevolution, 4, 6, 5, 7);

const int stepsPerFloor = 2850; // Pentru 12 cm
const int stepSize = 512;

// Variabile pentru urmărirea poziției
int currentFloor = 0; // 0 = Parter, 1 = Etaj 1, 2 = Etaj 2

// ID-urile cardurilor (pre-configurate)
String cardFloor1 = "AB5FC822";  // Card pentru etajul 1
String cardFloor2 = "29C9DF6E";  // Card pentru etajul 2
bool cardsConfigured = true;

// 🔹 Variabilă pentru comenzi primite din Unity
String serialCommand = "";

void setup() {
  Serial.begin(9600);
  SPI.begin();
  mfrc522.PCD_Init();
  
  myStepper.setSpeed(15);
  
  Serial.println("🏢 === LIFT CONTROLLER PORNIT ===");
  Serial.println("📍 Poziție curentă: PARTER");
  Serial.println("");
  Serial.println("🎉 === CARDURI CONFIGURATE ===");
  Serial.println("🔵 Card ETAJ 1: AB5FC822");
  Serial.println("🔴 Card ETAJ 2: 29C9DF6E");
  Serial.println("");
  Serial.println("💳 Scanează un card pentru a folosi liftul!");
  Serial.println("=====================================");
}

String getCardUID() {
  String uid = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    uid += String(mfrc522.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();
  return uid;
}

void moveLift(int totalSteps, String direction) {
  int steps = abs(totalSteps) / stepSize;
  int remainingSteps = abs(totalSteps) % stepSize;
  
  Serial.print("🚀 " + direction + " - Total pași: ");
  Serial.println(abs(totalSteps));
  
  for(int i = 0; i < steps; i++) {
    myStepper.step(stepSize * (totalSteps < 0 ? -1 : 1));
    delay(50);
  }
  
  if (remainingSteps > 0) {
    myStepper.step(remainingSteps * (totalSteps < 0 ? -1 : 1));
  }
}

void moveToFloor(int targetFloor) {
  if (targetFloor == currentFloor) {
    Serial.println("⚠️ Liftul este deja la acest etaj!");
    return;
  }
  
  String floorName;
  switch(targetFloor) {
    case 0: floorName = "PARTER"; break;
    case 1: floorName = "ETAJ 1"; break;
    case 2: floorName = "ETAJ 2"; break;
  }
  
  Serial.println("📍 Destinație: " + floorName);
  
  if (targetFloor > currentFloor) {
    int floorsToMove = targetFloor - currentFloor;
    moveLift(stepsPerFloor * floorsToMove, "URCĂ");
  } else {
    int floorsToMove = currentFloor - targetFloor;
    moveLift(-stepsPerFloor * floorsToMove, "COBOARĂ");
  }
  
  currentFloor = targetFloor;
  Serial.println("✅ Ajuns la " + floorName + "!");
  Serial.println("");

  // 🔹 Trimite mesaj către Unity
  Serial.println("FLOOR|" + String(currentFloor));
}

void configureCards() {
  Serial.println("🔵 Scanează cardul pentru ETAJUL 1:");
  while (true) {
    if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
      cardFloor1 = getCardUID();
      Serial.println("✅ Card ETAJ 1 salvat: " + cardFloor1);
      mfrc522.PICC_HaltA();
      mfrc522.PCD_StopCrypto1();
      delay(2000);
      break;
    }
    delay(100);
  }
  
  Serial.println("🔴 Scanează cardul pentru ETAJUL 2:");
  while (true) {
    if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
      cardFloor2 = getCardUID();
      Serial.println("✅ Card ETAJ 2 salvat: " + cardFloor2);
      mfrc522.PICC_HaltA();
      mfrc522.PCD_StopCrypto1();
      delay(2000);
      break;
    }
    delay(100);
  }
  
  cardsConfigured = true;
  Serial.println("");
  Serial.println("🎉 === CONFIGURARE COMPLETĂ ===");
  Serial.println("🔵 Card ETAJ 1: " + cardFloor1);
  Serial.println("🔴 Card ETAJ 2: " + cardFloor2);
  Serial.println("");
  Serial.println("💳 Scanează un card pentru a folosi liftul!");
  Serial.println("=====================================");
}

int identifyCard(String scannedUID) {
  if (scannedUID == cardFloor1) {
    return 1;
  } else if (scannedUID == cardFloor2) {
    return 2;
  } else {
    return -1;
  }
}

void handleLiftOperation(int targetFloor) {
  String floorName = (targetFloor == 1) ? "ETAJ 1" : "ETAJ 2";
  String cardColor = (targetFloor == 1) ? "🔵" : "🔴";
  
  Serial.println(cardColor + " Card " + floorName + " detectat!");
  
  if (currentFloor == 0) {
    Serial.println("📍 Liftul este la parter");
    moveToFloor(targetFloor);
  } else if (currentFloor == targetFloor) {
    moveToFloor(0);
  } else {
    moveToFloor(0);
    moveToFloor(targetFloor);
  }

  Serial.println("=====================================");
}

void loop() {
  // 🔹 Verifică dacă Unity trimite comenzi seriale
  if (Serial.available() > 0) {
    serialCommand = Serial.readStringUntil('\n');
    serialCommand.trim();
    
    if (serialCommand == "STATUS") {
      Serial.println("STATUS|" + String(currentFloor));
    }
    else if (serialCommand.startsWith("GOTO")) {
      int target = serialCommand.substring(5).toInt();
      moveToFloor(target);
      Serial.println("DONE|" + String(target));
    }
    else if (serialCommand == "RESET") {
      currentFloor = 0;
      Serial.println("RESET_DONE");
    }
  }

  // 🔹 Verifică pentru carduri RFID
  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    String scannedUID = getCardUID();
    int targetFloor = identifyCard(scannedUID);
    
    Serial.println("📱 Card scanat: " + scannedUID);
    
    if (targetFloor != -1) {
      handleLiftOperation(targetFloor);
    } else {
      Serial.println("❌ Card necunoscut!");
      Serial.println("🔵 Card ETAJ 1: " + cardFloor1);
      Serial.println("🔴 Card ETAJ 2: " + cardFloor2);
      Serial.println("💳 Te rog scanează un card valid");
    }
    
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
    delay(2000);
  }
  
  delay(100);
}
