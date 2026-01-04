#include "main.h"

/**************************************************/
/****************** VARIABLES *********************/
/**************************************************/
float lastTemp;
float temperature;
float lastHum;
float humidity;
uint8_t nNoUpdatesTemp;
uint8_t nNoUpdatesHum;
bool swState = false;
AM2320_asukiaaa mySensor;
Adafruit_NeoPixel strip = Adafruit_NeoPixel(2, LED_PIN, NEO_GRB + NEO_KHZ800);
uint32_t Led1Color = COLOR_OFF;
uint32_t Led2Color = COLOR_YELLOW;

// Temperature control variables
float minTemp;
float maxTemp;

/**************************************************/
/****************** MESSAGES **********************/
/**************************************************/

MyMessage msgTemp(CHILD_ID_TEMP, V_TEMP);
MyMessage msgHum(CHILD_ID_HUM, V_HUM);
MyMessage msgMinTemp(CHILD_ID_MIN_TEMP, V_HVAC_SETPOINT_HEAT);
MyMessage msgMaxTemp(CHILD_ID_MAX_TEMP, V_HVAC_SETPOINT_COOL);

void presentation()
{
  present(CHILD_ID_TEMP, S_TEMP);
  present(CHILD_ID_HUM, S_HUM);
  present(CHILD_ID_MIN_TEMP, S_HVAC, "Min Temperature");
  present(CHILD_ID_MAX_TEMP, S_HVAC, "Max Temperature");
}

/**************************************************/
/****************** SETUP & LOOP ******************/
/**************************************************/

void setup()
{
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);

  digitalWrite(RELAY1_PIN, HIGH);
  digitalWrite(RELAY2_PIN, HIGH);

  strip.begin();
  strip.show(); // Initialize all pixels to 'off'

  Serial.begin(115200);
  while (!Serial)
  {
    delay(10);
  }

  delay(2000); // Wait 2 seconds before starting sequence

  Wire.begin();
  mySensor.setWire(&Wire);
  
  // Load temperature limits from EEPROM
  LoadTemperatureLimits();
  
  ShowLeds();
}

void loop()
{
  Serial.println("Looping...");

  SendTemperatureSensor();
  
  // Control relay and LED based on temperature
  ControlTemperature();

  ShowLeds();

  wait(UPDATE_INTERVAL);
}

/**************************************************/
/****************** MySensors *********************/
/**************************************************/

void receive(const MyMessage &message)
{
  if (message.type == V_STATUS && message.destination == MY_NODE_ID)
  {
    swState = message.getBool();

    int level = swState ? HIGH : LOW;

    if (message.sensor == 1)
    {
      digitalWrite(RELAY1_PIN, level);
    }
    else if (message.sensor == 2)
    {
      digitalWrite(RELAY2_PIN, level);
    }
    Serial.print("Set Relay ");
    Serial.print(message.sensor);
    Serial.print(" to ");
    Serial.println(swState ? "ON" : "OFF");
  }
  else if (message.sensor == CHILD_ID_MIN_TEMP && message.type == V_HVAC_SETPOINT_HEAT)
  {
    float newMinTemp = message.getFloat();
    if (newMinTemp > 0 && newMinTemp < maxTemp)
    {
      minTemp = newMinTemp;
      SaveTemperatureLimits(SAVE_MIN);
      Serial.print("Min Temperature set to: ");
      Serial.println(minTemp);
    }
    else
    {
      Serial.println("Invalid min temperature value");
    }
  }
  else if (message.sensor == CHILD_ID_MAX_TEMP && message.type == V_HVAC_SETPOINT_COOL)
  {
    float newMaxTemp = message.getFloat();
    if (newMaxTemp > minTemp)
    {
      maxTemp = newMaxTemp;
      SaveTemperatureLimits(SAVE_MAX);
      Serial.print("Max Temperature set to: ");
      Serial.println(maxTemp);
    }
    else
    {
      Serial.println("Invalid max temperature value");
    }
  }

  // Serial.println("received something: ");
  // Serial.print("message.sender= "); // Node ID of the Sender
  // Serial.println(message.sender);
  // Serial.print("message.destination= ");
  // Serial.println(message.destination);
  // Serial.print("message.type= ");   // Message type, the number assigned
  // Serial.println(message.type);     // V_TEMP is 0 zero. etc.
  // Serial.print("message.sensor= "); // Child ID of the Sensor/Device
  // Serial.println(message.sensor);
  // Serial.print("message.getFloat= "); // This is where the wheels fall off
  // Serial.println(message.getFloat()); // This works great!
  // Serial.print("message.getBool()= ");
  // Serial.println(message.getBool());   // I think this does too
  // Serial.print("message.payload= ");   // This is where the wheels fall off
  // Serial.println(message.getString()); // This works great!
}

void ShowLeds()
{
  strip.setPixelColor(0, Led1Color);
  strip.setPixelColor(1, Led2Color);
  strip.show();
}

/**************************************************/
/**************** AUX. FUNCTIONS ******************/
/**************************************************/

void SendTemperatureSensor()
{
  if (mySensor.update() != 0)
  {
    Serial.println("Error: Cannot update sensor values.");
  }
  else
  {
    temperature = mySensor.temperatureC;
    humidity = mySensor.humidity;

    if (isnan(temperature))
    {
      Serial.println("Failed reading temperature from device!");
    }
    else if (temperature != lastTemp || nNoUpdatesTemp == FORCE_UPDATE_N_READS)
    {
      lastTemp = temperature;
      nNoUpdatesTemp = 0;
      send(msgTemp.set(temperature, 1));

#ifdef MY_DEBUG
      Serial.print("T: ");
      Serial.println(temperature);
#endif
    }
    else
    {
      nNoUpdatesTemp++;
#ifdef MY_DEBUG
      Serial.println("No Temp change ");
#endif
    }

    if (isnan(humidity))
    {
      Serial.println("Failed reading humidity from device!");
    }
    else if (humidity != lastHum || nNoUpdatesHum == FORCE_UPDATE_N_READS)
    {
      lastHum = humidity;
      nNoUpdatesHum = 0;
      send(msgHum.set(humidity, 1));

#ifdef MY_DEBUG
      Serial.print("H: ");
      Serial.println(humidity);
#endif
    }
    else
    {
      nNoUpdatesHum++;
#ifdef MY_DEBUG
      Serial.println("No Humidity change ");
#endif
    }
  }
}

/**************************************************/
/************ TEMPERATURE CONTROL *****************/
/**************************************************/

void LoadTemperatureLimits()
{
  // Check if EEPROM has been initialized
  byte initFlag;
  EEPROM.get(EEPROM_INIT_FLAG_ADDR, initFlag);
  
  if (initFlag != 0xAA)
  {
    // EEPROM not initialized, use default values (don't save to EEPROM)
    minTemp = DEFAULT_MIN_TEMP;
    maxTemp = DEFAULT_MAX_TEMP;
    
    Serial.println("Using default temperature values (not saved to EEPROM)");
    Serial.print("Min Temp: ");
    Serial.println(minTemp);
    Serial.print("Max Temp: ");
    Serial.println(maxTemp);
  }
  else
  {
    // Load values from EEPROM
    EEPROM.get(EEPROM_MIN_TEMP_ADDR, minTemp);
    EEPROM.get(EEPROM_MAX_TEMP_ADDR, maxTemp);
    
    Serial.println("Loaded temperature limits from EEPROM");
    Serial.print("Min Temp: ");
    Serial.println(minTemp);
    Serial.print("Max Temp: ");
    Serial.println(maxTemp);
  }
}

void SaveTemperatureLimits(ParameterSaveMode mode)
{
  if (mode == SAVE_MIN || mode == SAVE_BOTH)
  {
    EEPROM.put(EEPROM_MIN_TEMP_ADDR, minTemp);
    Serial.print("Min Temperature saved to EEPROM: ");
    Serial.println(minTemp);
  }
  
  if (mode == SAVE_MAX || mode == SAVE_BOTH)
  {
    EEPROM.put(EEPROM_MAX_TEMP_ADDR, maxTemp);
    Serial.print("Max Temperature saved to EEPROM: ");
    Serial.println(maxTemp);
  }
  
  // Only set init flag when saving both values
  if (mode == SAVE_BOTH)
  {
    EEPROM.put(EEPROM_INIT_FLAG_ADDR, (byte)0xAA);
    Serial.println("EEPROM initialized");
  }
}

void ControlTemperature()
{
  if (!isnan(temperature))
  {
    if (temperature < minTemp)
    {
      digitalWrite(RELAY1_PIN, LOW);
      Led1Color = COLOR_BLUE;
      Serial.print("Relay1 ON - Temp below min: ");
      Serial.print(temperature);
      Serial.print(" < ");
      Serial.println(minTemp);
    }
    else if (temperature > maxTemp)
    {
      digitalWrite(RELAY1_PIN, HIGH);
      Led1Color = COLOR_RED;
      Serial.print("Relay1 OFF - Temp above max: ");
      Serial.print(temperature);
      Serial.print(" > ");
      Serial.println(maxTemp);
    }
    else
    {
      Led1Color = COLOR_GREEN;
    }
  }
}
