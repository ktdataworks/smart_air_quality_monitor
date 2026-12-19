
#include <DHT.h>

// ---------- Pins ----------
const int MQ_PIN     = A0;
const int DHT_PIN    = 2;
const int GREEN_LED  = 8;
const int YELLOW_LED = 9;
const int RED_LED    = 10;

#define DHTTYPE DHT11
DHT dht(DHT_PIN, DHTTYPE);

// ---------- Settings you may need to edit ----------
const float RL_KOHM = 10.0;           // load resistor on the MQ-135 module (see Part 5)
const float ADC_MAX = 1023.0;
const unsigned long WARMUP_SEC = 180; // 3 minutes warm-up at every start
const int CAL_SAMPLES = 60;           // calibration readings (about 30 s)

// LED thresholds on the corrected ratio. Replace with your own data later.
const float GREEN_MIN  = 0.85;        // ratio >= 0.85  -> green
const float YELLOW_MIN = 0.60;        // 0.65 to 0.85   -> yellow, below -> red

// CO2-equivalent estimate: ppm = CLEAN_PPM * ratio^(-CURVE_B)
const float CLEAN_PPM = 400.0;
const float CURVE_B   = 2.77;

// ---------- Variables ----------
float R0_raw  = 20.0;   // Rs in clean air, no correction
float R0_corr = 20.0;   // Rs in clean air, after correction

// ---------- Helper functions ----------
float readAdcAverage() {
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(MQ_PIN);
    delay(5);
  }
  return sum / 10.0;
}

float rsFromAdc(float adc) {
  if (adc > 1022.0) adc = 1022.0;       // prevent division by zero at max ceiling
  // Inverted formula for modules that output high voltage in clean air
  return RL_KOHM * ((ADC_MAX - adc)/ adc); 
}

// Temperature and humidity correction factor for the MQ-135
float correctionFactor(float t, float h) {
  if (t < 20.0) {
    return 0.00035 * t * t - 0.02718 * t + 1.39538 - (h - 33.0) * 0.0018;
  }
  return -0.003333333 * t - 0.001923077 * h + 1.130128205;
}

void readDht(float &t, float &h) {
  t = dht.readTemperature();
  h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {  // sensor read failed, use safe defaults
    t = 25.0;
    h = 50.0;
  }
}

void setLeds(bool g, bool y, bool r) {
  digitalWrite(GREEN_LED, g);
  digitalWrite(YELLOW_LED, y);
  digitalWrite(RED_LED, r);
}

void calibrate() {
  Serial.println(F("Calibrating R0 in clean air... keep the sensor in fresh air."));
  float t, h;
  readDht(t, h);
  float cf = correctionFactor(t, h);
  float sumRaw = 0, sumCorr = 0;
  for (int i = 0; i < CAL_SAMPLES; i++) {
    float rs = rsFromAdc(readAdcAverage());
    sumRaw  += rs;
    sumCorr += rs / cf;
    digitalWrite(YELLOW_LED, i % 2);   // yellow blinks while calibrating
    delay(500);
  }
  R0_raw  = sumRaw  / CAL_SAMPLES;
  R0_corr = sumCorr / CAL_SAMPLES;
  setLeds(LOW, LOW, LOW);
  Serial.print(F("R0_raw (kohm) = "));  Serial.println(R0_raw, 2);
  Serial.print(F("R0_corr (kohm) = ")); Serial.println(R0_corr, 2);
}

// ---------- Setup ----------
void setup() {
  Serial.begin(9600);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  dht.begin();

  // LED test
  setLeds(HIGH, LOW, LOW);  delay(400);
  setLeds(LOW, HIGH, LOW);  delay(400);
  setLeds(LOW, LOW, HIGH);  delay(400);
  setLeds(LOW, LOW, LOW);

  Serial.println(F("Warming up the MQ-135 heater..."));
  for (unsigned long s = 0; s < WARMUP_SEC; s++) {
    if (s % 10 == 0) {
      Serial.print(F("Warm-up seconds left: "));
      Serial.println(WARMUP_SEC - s);
    }
    digitalWrite(GREEN_LED, (s % 2) == 0);   // green blinks during warm-up
    delay(1000);
  }
  digitalWrite(GREEN_LED, LOW);

  calibrate();
  Serial.println(F("Type c in the Serial Monitor and press Enter to recalibrate."));
  Serial.println(F("time_s,temp_C,hum_pct,adc,Rs_kohm,ratio_raw,ratio_corr,ppm_est,status"));
}

// ---------- Main loop ----------
void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'c' || c == 'C') calibrate();
  }

  float t, h;
  readDht(t, h);

  float adc = readAdcAverage();
  float rs = rsFromAdc(adc);
  float rsCorr = rs / correctionFactor(t, h);

  float ratioRaw  = rs / R0_raw;
  float ratioCorr = rsCorr / R0_corr;
  if (ratioCorr < 0.05) ratioCorr = 0.05;   // keeps the power law sensible
  float ppm = CLEAN_PPM * pow(ratioCorr, -CURVE_B);

  const char* status;
  if (ratioCorr >= GREEN_MIN) {
    setLeds(HIGH, LOW, LOW);
    status = "GREEN";
  } else if (ratioCorr >= YELLOW_MIN) {
    setLeds(LOW, HIGH, LOW);
    status = "YELLOW";
  } else {
    setLeds(LOW, LOW, HIGH);
    status = "RED";
  }

  Serial.print(millis() / 1000); Serial.print(',');
  Serial.print(t, 1);            Serial.print(',');
  Serial.print(h, 0);            Serial.print(',');
  Serial.print(adc, 0);          Serial.print(',');
  Serial.print(rs, 2);           Serial.print(',');
  Serial.print(ratioRaw, 3);     Serial.print(',');
  Serial.print(ratioCorr, 3);    Serial.print(',');
  Serial.print(ppm, 0);          Serial.print(',');
  Serial.println(status);

  delay(2000);   // the DHT11 cannot be read faster than every 2 seconds
}
