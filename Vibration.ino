/*
 * Vibration Sensor Module Test
 * Tests vibration/shock detection sensors
 * 
 * Connections:
 * Vibration Switch -> Pin 15
 * Hit Sensor -> Pin 16
 * Gyro X -> Pin A9
 * Gyro Y -> Pin A10  
 * Gyro Z -> Pin A11
 * All VCC -> 5V, All GND -> GND
 */

#define VIBRATION_SWITCH 15
#define HIT_SENSOR 16
#define GYRO_X A9
#define GYRO_Y A10
#define GYRO_Z A11
#define LED_PIN 13
#define BUZZER_PIN 9

// Vibration detection variables
bool vibrationDetected = false;
bool hitDetected = false;
bool lastVibrationState = false;
bool lastHitState = false;

// Gyro readings
int gyroX = 0, gyroY = 0, gyroZ = 0;
int baselineX = 512, baselineY = 512, baselineZ = 512;
int vibrationThreshold = 50;

// Movement analysis
int totalMovement = 0;
bool significantMovement = false;
String movementType = "NONE";

// Statistics
int totalVibrations = 0;
int totalHits = 0;
int totalSignificantMovements = 0;
int maxMovementIntensity = 0;
unsigned long lastVibrationTime = 0;
unsigned long lastHitTime = 0;

// Earthquake/seismic detection simulation
int seismicLevel = 0;
String seismicScale[] = {"NONE", "MINOR", "LIGHT", "MODERATE", "STRONG", "VERY STRONG"};

void setup() {
  Serial.begin(9600);
  Serial.println("Vibration Sensor Test Starting...");
  
  pinMode(VIBRATION_SWITCH, INPUT_PULLUP);
  pinMode(HIT_SENSOR, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  
  Serial.println("=== Multi-Sensor Vibration Detection Test ===");
  Serial.println("Testing vibration switch, hit sensor, and gyroscope");
  Serial.println();
  
  // Calibrate gyroscope baseline
  calibrateGyroscope();
  
  Serial.println("Vibration Detection Ready!");
  Serial.println("Tap, shake, or move the sensor to test...");
  Serial.println();
  Serial.println("Vib | Hit | Gyro Movement | Type      | Seismic | Total Events | Status");
  Serial.println("----|-----|---------------|-----------|---------|--------------|--------");
}

void loop() {
  // Read all vibration sensors
  readVibrationSensors();
  
  // Analyze gyroscope data for movement
  analyzeMovement();
  
  // Detect vibration events
  detectVibrationEvents();
  
  // Classify movement type and intensity
  classifyMovement();
  
  // Update alerts and feedback
  updateVibrationAlerts();
  
  // Display sensor data
  displayVibrationData();
  
  delay(100);  // Fast sampling for vibration detection
}

// Function to calibrate gyroscope baseline
void calibrateGyroscope() {
  Serial.println("Calibrating gyroscope baseline...");
  Serial.println("Keep sensor still for 3 seconds...");
  
  long sumX = 0, sumY = 0, sumZ = 0;
  int readings = 0;
  
  // Flash LED during calibration
  for(int i = 0; i < 30; i++) {
    gyroX = analogRead(GYRO_X);
    gyroY = analogRead(GYRO_Y);
    gyroZ = analogRead(GYRO_Z);
    
    sumX += gyroX;
    sumY += gyroY;
    sumZ += gyroZ;
    readings++;
    
    digitalWrite(LED_PIN, i % 2);  // Blink during calibration
    delay(100);
  }
  
  baselineX = sumX / readings;
  baselineY = sumY / readings;
  baselineZ = sumZ / readings;
  
  digitalWrite(LED_PIN, LOW);
  
  Serial.print("Gyroscope baselines - X: ");
  Serial.print(baselineX);
  Serial.print(", Y: ");
  Serial.print(baselineY);
  Serial.print(", Z: ");
  Serial.println(baselineZ);
  Serial.println("Calibration complete!");
  Serial.println();
}

// Function to read all vibration sensors
void readVibrationSensors() {
  // Read digital vibration sensors
  vibrationDetected = !digitalRead(VIBRATION_SWITCH);  // Active LOW
  hitDetected = digitalRead(HIT_SENSOR);               // Active HIGH
  
  // Read gyroscope analog values
  gyroX = analogRead(GYRO_X);
  gyroY = analogRead(GYRO_Y);
  gyroZ = analogRead(GYRO_Z);
}

// Function to analyze movement from gyroscope
void analyzeMovement() {
  // Calculate deviation from baseline
  int deltaX = abs(gyroX - baselineX);
  int deltaY = abs(gyroY - baselineY);
  int deltaZ = abs(gyroZ - baselineZ);
  
  // Total movement magnitude
  totalMovement = deltaX + deltaY + deltaZ;
  
  // Update maximum movement intensity
  if (totalMovement > maxMovementIntensity) {
    maxMovementIntensity = totalMovement;
  }
  
  // Determine if movement is significant
  significantMovement = (totalMovement > vibrationThreshold);
}

// Function to detect vibration events
void detectVibrationEvents() {
  // Vibration switch event
  if (vibrationDetected && !lastVibrationState) {
    totalVibrations++;
    lastVibrationTime = millis();
    Serial.println(">>> Vibration switch triggered!");
    triggerVibrationAlert(1);
  }
  
  // Hit sensor event
  if (hitDetected && !lastHitState) {
    totalHits++;
    lastHitTime = millis();
    Serial.println(">>> Impact/hit detected!");
    triggerVibrationAlert(2);
  }
  
  // Significant gyro movement
  static bool lastSignificantMovement = false;
  if (significantMovement && !lastSignificantMovement) {
    totalSignificantMovements++;
    Serial.print(">>> Significant movement detected! Intensity: ");
    Serial.println(totalMovement);
    triggerVibrationAlert(3);
  }
  
  lastVibrationState = vibrationDetected;
  lastHitState = hitDetected;
  lastSignificantMovement = significantMovement;
}

// Function to classify movement type
void classifyMovement() {
  if (!significantMovement && !vibrationDetected && !hitDetected) {
    movementType = "STABLE";
    seismicLevel = 0;
    return;
  }
  
  // Determine primary movement axis
  int deltaX = abs(gyroX - baselineX);
  int deltaY = abs(gyroY - baselineY);
  int deltaZ = abs(gyroZ - baselineZ);
  
  if (hitDetected) {
    movementType = "IMPACT";
    seismicLevel = min(5, totalMovement / 100);
  } else if (vibrationDetected) {
    movementType = "VIBRATION";
    seismicLevel = min(5, totalMovement / 80);
  } else if (deltaZ > deltaX && deltaZ > deltaY) {
    movementType = "VERTICAL";
    seismicLevel = min(5, totalMovement / 60);
  } else if (deltaX > deltaY) {
    movementType = "TILT-X";
    seismicLevel = min(5, totalMovement / 70);
  } else {
    movementType = "TILT-Y";
    seismicLevel = min(5, totalMovement / 70);
  }
}

// Function to update vibration alerts
void updateVibrationAlerts() {
  // LED intensity based on movement
  if (significantMovement || vibrationDetected || hitDetected) {
    // Flash LED with intensity based on movement level
    static unsigned long lastFlash = 0;
    int flashRate = map(totalMovement, 0, 200, 1000, 100);  // Faster flash for more movement
    
    if (millis() - lastFlash > flashRate) {
      digitalWrite(LED_PIN, !digitalRead(LED_PIN));
      lastFlash = millis();
    }
  } else {
    digitalWrite(LED_PIN, LOW);
  }
  
  // Seismic level alerts
  if (seismicLevel >= 3) {  // Moderate or higher
    static unsigned long lastSeismicAlert = 0;
    if (millis() - lastSeismicAlert > 3000) {  // Alert every 3 seconds
      Serial.print("*** SEISMIC ALERT: ");
      Serial.print(seismicScale[seismicLevel]);
      Serial.println(" LEVEL DETECTED! ***");
      lastSeismicAlert = millis();
    }
  }
}

// Function to trigger vibration alert
void triggerVibrationAlert(int alertType) {
  switch(alertType) {
    case 1: // Vibration switch
      for(int i = 0; i < 2; i++) {
        digitalWrite(BUZZER_PIN, HIGH);
        delay(100);
        digitalWrite(BUZZER_PIN, LOW);
        delay(100);
      }
      break;
      
    case 2: // Hit sensor
      digitalWrite(BUZZER_PIN, HIGH);
      delay(300);
      digitalWrite(BUZZER_PIN, LOW);
      break;
      
    case 3: // Significant movement
      for(int i = 0; i < 3; i++) {
        digitalWrite(BUZZER_PIN, HIGH);
        delay(50);
        digitalWrite(BUZZER_PIN, LOW);
        delay(50);
      }
      break;
  }
}

// Function to display vibration data
void displayVibrationData() {
  static unsigned long lastDisplay = 0;
  
  if (millis() - lastDisplay >= 500) {  // Update every 500ms
    
    // Vibration switch
    Serial.print(vibrationDetected ? " ON" : "OFF");
    Serial.print(" | ");
    
    // Hit sensor
    Serial.print(hitDetected ? " ON" : "OFF");
    Serial.print(" | ");
    
    // Gyro movement magnitude
    Serial.print("      ");
    if (totalMovement < 100) Serial.print(" ");
    if (totalMovement < 10) Serial.print(" ");
    Serial.print(totalMovement);
    Serial.print("      | ");
    
    // Movement type
    Serial.print(movementType);
    for(int i = movementType.length(); i < 9; i++) {
      Serial.print(" ");
    }
    Serial.print(" | ");
    
    // Seismic level
    Serial.print(seismicScale[seismicLevel]);
    for(int i = seismicScale[seismicLevel].length(); i < 7; i++) {
      Serial.print(" ");
    }
    Serial.print(" | ");
    
    // Total events
    int totalEvents = totalVibrations + totalHits + totalSignificantMovements;
    Serial.print("      ");
    if (totalEvents < 100) Serial.print(" ");
    if (totalEvents < 10) Serial.print(" ");
    Serial.print(totalEvents);
    Serial.print("     | ");
    
    // Status
    if (seismicLevel >= 4) {
      Serial.println("DANGER");
    } else if (seismicLevel >= 2) {
      Serial.println("CAUTION");
    } else if (significantMovement || vibrationDetected || hitDetected) {
      Serial.println("ACTIVE");
    } else {
      Serial.println("STABLE");
    }
    
    lastDisplay = millis();
  }
  
  // Detailed statistics every 25 total events
  static int lastStatCount = 0;
  int totalEvents = totalVibrations + totalHits + totalSignificantMovements;
  if (totalEvents > 0 && totalEvents % 25 == 0 && totalEvents != lastStatCount) {
    displayDetailedStatistics();
    lastStatCount = totalEvents;
  }
}

// Function to display detailed statistics
void displayDetailedStatistics() {
  Serial.println();
  Serial.println("=== VIBRATION DETECTION STATISTICS ===");
  Serial.print("Vibration switch triggers: ");
  Serial.println(totalVibrations);
  Serial.print("Hit sensor triggers: ");
  Serial.println(totalHits);
  Serial.print("Significant movements: ");
  Serial.println(totalSignificantMovements);
  Serial.print("Maximum movement intensity: ");
  Serial.println(maxMovementIntensity);
  Serial.print("Current gyro readings - X: ");
  Serial.print(gyroX);
  Serial.print(", Y: ");
  Serial.print(gyroY);
  Serial.print(", Z: ");
  Serial.println(gyroZ);
  Serial.print("Movement threshold: ");
  Serial.println(vibrationThreshold);
  Serial.println("======================================");
  Serial.println();
}