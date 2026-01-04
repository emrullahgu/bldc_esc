/*
 * BLDC Motor Controller - Balanced 6-Step Commutation (Open-Loop)
 * Bu kod, BEMF pinlerini (A0-A2) VEYA D12'yi HENÜZ KULLANMAZ.
 * Sadece potansiyometreden okunan bir hıza göre fazları değiştirir.
 *
 * Author: Professional Arduino Code
 * Date: 2025
 */

// ========== PIN DEFINITIONS ==========
// Phase A Pins
const int PHASE_A_LOW  = 5;    // AL -> D5
const int PHASE_A_HIGH = 3;    // AH -> D3

// Phase B Pins
const int PHASE_B_LOW  = 9;    // BL -> D9
const int PHASE_B_HIGH = 6;    // BH -> D6

// Phase C Pins
const int PHASE_C_LOW  = 10;   // CL -> D10
const int PHASE_C_HIGH = 11;   // CH -> D11

// Control Pins
const int ENABLE_PIN   = 2;    // D2 -> Motor driver enable
const int SPEED_POT    = A3;   // Speed potentiometer input

// Back-EMF Sensing Pins (BU KODDA HENÜZ KULLANILMIYOR)
const int EMF_A = A0;
const int EMF_B = A1;
const int EMF_C = A2;
// const int BEMF_REF_OR_COMP = 12; // D12 (HENÜZ KULLANILMIYOR)


// ========== GLOBAL VARIABLES ==========
uint8_t currentPhase = 1;       // Current commutation phase (1-6)
unsigned long stepInterval = 4000;  // Microseconds between phase steps
unsigned long lastStepTime = 0;   // Timestamp of last phase change


// ========== SETUP ==========
void setup() {
  Serial.begin(115200); // BAUD HIZI GÜNCELLENDİ
  
  // Configure all motor driver pins as outputs
  pinMode(PHASE_A_LOW,  OUTPUT);
  pinMode(PHASE_A_HIGH, OUTPUT);
  pinMode(PHASE_B_LOW,  OUTPUT);
  pinMode(PHASE_B_HIGH, OUTPUT);
  pinMode(PHASE_C_LOW,  OUTPUT);
  pinMode(PHASE_C_HIGH, OUTPUT);
  pinMode(ENABLE_PIN,   OUTPUT);
  
  // Configure input pins
  pinMode(SPEED_POT, INPUT);
  
  // BEMF pinleri bu "open-loop" kodda aktif olarak okunmuyor,
  // ancak BEMF'e geçiş için tanımlı bırakıldı.
  // pinMode(EMF_A, INPUT);
  // pinMode(EMF_B, INPUT);
  // pinMode(EMF_C, INPUT);
  
  // Initialize all phases OFF
  allPhasesOff();
  
  // Enable motor driver
  digitalWrite(ENABLE_PIN, HIGH);
  
  // Initialize timing
  lastStepTime = micros();
  
  Serial.println("=== BLDC Motor Controller - Open Loop Mode ===");
}

// ========== MAIN LOOP ==========
void loop() {
  unsigned long currentTime = micros();
  
  // Check if it's time for next commutation step
  if (currentTime - lastStepTime >= stepInterval) {
    lastStepTime += stepInterval;
    
    // Execute current phase commutation
    commutatePhase(currentPhase);
    
    // Move to next phase (1-6 cycle)
    currentPhase++;
    if (currentPhase > 6) {
      currentPhase = 1;
    }
    
    // Update speed from potentiometer
    updateSpeed();
  }
}

// ========== BALANCED COMMUTATION FUNCTION ==========
/*
 * 6-ADIMLI KOMÜTASYON (BALANSLI)
 * Step | Phase A | Phase B | Phase C 
 * -----|---------|---------|---------
 * 1  |    +    |    -    |   OFF
 * 2  |    +    |   OFF   |    -  
 * 3  |   OFF   |    +    |    -  
 * 4  |    -    |    +    |   OFF
 * 5  |    -    |   OFF   |    +  
 * 6  |   OFF   |    -    |    +  
 */
void commutatePhase(uint8_t phase) {
  // Turn off all phases first (prevent shoot-through)
  allPhasesOff();
  
  // Small delay to ensure MOSFETs switch safely (dead-time)
  delayMicroseconds(2); 
  
  switch(phase) {
    case 1:  // A+ B- (A=HIGH, B=LOW, C=OFF)
      digitalWrite(PHASE_A_HIGH, HIGH);
      digitalWrite(PHASE_B_LOW,  HIGH);
      break;
      
    case 2:  // A+ C- (A=HIGH, B=OFF, C=LOW)
      digitalWrite(PHASE_A_HIGH, HIGH);
      digitalWrite(PHASE_C_LOW,  HIGH);
      break;
      
    case 3:  // B+ C- (A=OFF, B=HIGH, C=LOW)
      digitalWrite(PHASE_B_HIGH, HIGH);
      digitalWrite(PHASE_C_LOW,  HIGH);
      break;
      
    case 4:  // B+ A- (A=LOW, B=HIGH, C=OFF)
      digitalWrite(PHASE_B_HIGH, HIGH);
      digitalWrite(PHASE_A_LOW,  HIGH);
      break;
      
    case 5:  // C+ A- (A=LOW, B=OFF, C=HIGH)
      digitalWrite(PHASE_C_HIGH, HIGH);
      digitalWrite(PHASE_A_LOW,  HIGH);
      break;
      
    case 6:  // C+ B- (A=OFF, B=LOW, C=HIGH)
      digitalWrite(PHASE_C_HIGH, HIGH);
      digitalWrite(PHASE_B_LOW,  HIGH);
      break;
      
    default:
      allPhasesOff();
      break;
  }
}

// ========== HELPER FUNCTIONS ==========
void allPhasesOff() {
  // Turn off all high-side switches
  digitalWrite(PHASE_A_HIGH, LOW);
  digitalWrite(PHASE_B_HIGH, LOW);
  digitalWrite(PHASE_C_HIGH, LOW);
  
  // Turn off all low-side switches
  digitalWrite(PHASE_A_LOW, LOW);
  digitalWrite(PHASE_B_LOW, LOW);
  digitalWrite(PHASE_C_LOW, LOW);
}

void updateSpeed() {
  // Read potentiometer (0-1023)
  int potValue = analogRead(SPEED_POT);
  
  // Map to step interval (5000μs = slow, 500μs = fast)
  stepInterval = map(potValue, 0, 1023, 5000, 500);
  
  // Constrain to safe limits
  stepInterval = constrain(stepInterval, 500, 10000);
}

// printBalanceReport() fonksiyonu kaldırıldı.
// emergencyStop() fonksiyonu çağrılmadığı için kaldırılabilir
// veya bir interrupt'a bağlanabilir. Şimdilik bıraktım.
void emergencyStop() {
  digitalWrite(ENABLE_PIN, LOW);
  allPhasesOff();
  Serial.println("!!! EMERGENCY STOP ACTIVATED !!!");
  while(1); // Halt program
}
