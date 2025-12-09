// Traffic Management System - ESP32 (Scaled Down for Simulation)
const int redPins[] = {19, 17, 26, 32};
const int greenPins[] = {18, 16, 25, 33};
const int pedestrianPin = 23;

// SCALED DOWN TIMINGS (approx 2-minute cycles instead of 40+ minutes)
const unsigned long YELLOW_TIME = 2000;        // 2 seconds (was 10)
const unsigned long PEDESTRIAN_TIME = 4000;    // 4 seconds (was 30)
const unsigned long MIN_GREEN_TIME = 5000;     // 5 seconds (was 60,000 = 1 min)
const unsigned long MAX_GREEN_TIME = 30000;    // 30 seconds (was 600,000 = 10 min)
const unsigned long MAX_CYCLE_TIME = 60000;    // 60 seconds total for greens (was 1,200,000 = 20 min)

int trafficDensity[4] = {0};
unsigned long greenTimes[4] = {MIN_GREEN_TIME, MIN_GREEN_TIME, MIN_GREEN_TIME, MIN_GREEN_TIME};

enum SystemState { PEDESTRIAN_PHASE, YELLOW_PHASE, GREEN_PHASE };
SystemState currentState = PEDESTRIAN_PHASE;
int currentRoad = 0;
unsigned long phaseStartTime = 0, lastDebugPrint = 0;
bool firstCycle = true;

void setup() {
  for (int i = 0; i < 4; i++) {
    pinMode(redPins[i], OUTPUT); pinMode(greenPins[i], OUTPUT);
    digitalWrite(redPins[i], LOW); digitalWrite(greenPins[i], LOW);
  }
  pinMode(pedestrianPin, OUTPUT);
  digitalWrite(pedestrianPin, LOW);
  Serial.begin(115200);
  startPedestrianPhase();
  randomSeed(analogRead(0));
}

void loop() {
  unsigned long currentTime = millis();
  
  switch (currentState) {
    case PEDESTRIAN_PHASE:
      if (currentTime - phaseStartTime >= PEDESTRIAN_TIME) {
        generateTrafficDensity(); calculateGreenTimes();
        startYellowPhase(0);
      } break;
    case YELLOW_PHASE:
      if (currentTime - phaseStartTime >= YELLOW_TIME) startGreenPhase(currentRoad);
      break;
    case GREEN_PHASE:
      if (currentTime - phaseStartTime >= greenTimes[currentRoad]) {
        turnOffAllLights();
        (++currentRoad < 4) ? startYellowPhase(currentRoad) : startPedestrianPhase();
      } break;
  }
  
  if (currentTime - lastDebugPrint >= 2000) { printDebugInfo(); lastDebugPrint = currentTime; }
}

void startPedestrianPhase() {
  currentState = PEDESTRIAN_PHASE; phaseStartTime = millis();
  setAllRoads(HIGH, LOW); digitalWrite(pedestrianPin, HIGH);
  if (!firstCycle) { generateTrafficDensity(); calculateGreenTimes(); }
  firstCycle = false;
}

void startYellowPhase(int road) {
  currentState = YELLOW_PHASE; currentRoad = road; phaseStartTime = millis();
  digitalWrite(pedestrianPin, LOW); setRoadLights(road, HIGH, HIGH);
}

void startGreenPhase(int road) {
  currentState = GREEN_PHASE; phaseStartTime = millis();
  setRoadLights(road, LOW, HIGH);
}

void setAllRoads(int redState, int greenState) {
  for (int i = 0; i < 4; i++) { digitalWrite(redPins[i], redState); digitalWrite(greenPins[i], greenState); }
}

void setRoadLights(int activeRoad, int activeRed, int activeGreen) {
  for (int i = 0; i < 4; i++) {
    digitalWrite(redPins[i], (i == activeRoad) ? activeRed : HIGH);
    digitalWrite(greenPins[i], (i == activeRoad) ? activeGreen : LOW);
  }
}

void turnOffAllLights() { setAllRoads(LOW, LOW); }

void generateTrafficDensity() { for (int i = 0; i < 4; i++) trafficDensity[i] = random(0, 400); }

void calculateGreenTimes() {
  unsigned long totalDensity = 0;
  for (int i = 0; i < 4; i++) totalDensity += trafficDensity[i];
  if (totalDensity == 0) { for (int i = 0; i < 4; i++) greenTimes[i] = MIN_GREEN_TIME; return; }
  
  // SCALED DOWN: Reduced scale factor from 2000 to 100 to match new timing ranges
  for (int i = 0; i < 4; i++) {
    unsigned long option1 = trafficDensity[i]*100; // Reduced scale factor
    unsigned long option2 = (trafficDensity[i] * MAX_CYCLE_TIME) / totalDensity;
    greenTimes[i] = min(max(MIN_GREEN_TIME, min(option1, option2)), MAX_GREEN_TIME);
  }
}

void printDebugInfo() {
  Serial.print("State: ");
  switch (currentState) {
    case PEDESTRIAN_PHASE: Serial.print("PEDESTRIAN"); break;
    case YELLOW_PHASE: Serial.print("YELLOW Road "); Serial.print(currentRoad + 1); break;
    case GREEN_PHASE: Serial.print("GREEN Road "); Serial.print(currentRoad + 1); break;
  }
  Serial.print(" | Densities: ");
  for (int i = 0; i < 4; i++) { Serial.print(trafficDensity[i]); Serial.print(" "); }
  Serial.print("| Green Times: ");
  for (int i = 0; i < 4; i++) { Serial.print(greenTimes[i]/1000); Serial.print("s "); }
  Serial.println();
}