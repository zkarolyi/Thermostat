#include <Arduino.h>

//#define MY_DEBUG
#define MY_SPLASH_SCREEN_DISABLED
#define MY_TRANSPORT_UPLINK_CHECK_DISABLED
#define MY_PARENT_NODE_IS_STATIC
#define MY_PARENT_NODE_ID 0
#define MY_RADIO_RF24
#define MY_NODE_ID 5

#include <Wire.h>
#define CHILD_ID_TEMP 0
#define CHILD_ID_HUM 1

#include <MySensors.h>
#include <AM2320_asukiaaa.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 32 // OLED display height, in pixels
// Declaration for an SSD1306 display connected to I2C (SDA, SCL pins)
#define OLED_RESET -1 // Reset pin # (or -1 if sharing Arduino reset pin)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

/**************************************************/
/****************** CONSTANTS *********************/
/**************************************************/

static const uint64_t UPDATE_INTERVAL = 5000;
static const uint8_t FORCE_UPDATE_N_READS = 10;
int Relay1Pin = 3;
int Relay2Pin = 4;

int LedPin = 6;

/**************************************************/
/****************** Forward declarations **********/
/**************************************************/

// void SetResolution();
void SendTemperatureSensor();
void ShowLeds();
void ScreenRefresh();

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
Adafruit_NeoPixel strip = Adafruit_NeoPixel(2, LedPin, NEO_GRB + NEO_KHZ800);
uint32_t Led1Color = strip.Color(10, 0, 0); // Red
uint32_t Led2Color = strip.Color(0, 10, 0); // Green
int lastDisplay = 0;
/**************************************************/
/****************** MESSAGES **********************/
/**************************************************/

MyMessage msgTemp(CHILD_ID_TEMP, V_TEMP);
MyMessage msgHum(CHILD_ID_HUM, V_HUM);

void presentation()
{
  present(CHILD_ID_TEMP, S_TEMP);
  present(CHILD_ID_HUM, S_HUM);
}

void setup()
{
  pinMode(Relay1Pin, OUTPUT);
  pinMode(Relay2Pin, OUTPUT);

  digitalWrite(Relay1Pin, LOW);
  digitalWrite(Relay2Pin, LOW);

  strip.begin();
  strip.show(); // Initialize all pixels to 'off'

  Serial.begin(9600);
  while (!Serial)
  {
    delay(10);
  }
  // Wire.begin(); // join i2c bus (address optional for master)
  // SetResolution();
  delay(2000); // Wait 2 seconds before starting sequence

  Wire.begin();
  mySensor.setWire(&Wire);
  ShowLeds();
  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
  // SSD1306_EXTERNALVCC
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  { // Address 0x3C for 128x32
    Serial.println(F("SSD1306 allocation failed"));
    for (;;)
      ; // Don't proceed, loop forever
  }
}

void loop()
{
  Serial.println("Looping...");
  // digitalWrite(Relay1Pin, digitalRead(Relay1Pin) ^ 1); // toggle relay 1
  // digitalWrite(Relay2Pin, digitalRead(Relay2Pin) ^ 1); // toggle relay 2
  SendTemperatureSensor();

  ScreenRefresh();

  ShowLeds();
  wait(UPDATE_INTERVAL);
}

void receive(const MyMessage &message)
{
  if (message.type == V_STATUS && message.destination == MY_NODE_ID)
  {
    swState = message.getBool();

    int level = swState ? HIGH : LOW;

    if (message.sensor == 1)
    {
      digitalWrite(Relay1Pin, level);
    }
    else if (message.sensor == 2)
    {
      digitalWrite(Relay2Pin, level);
    }
    Serial.print("Set Relay ");
    Serial.print(message.sensor);
    Serial.print(" to ");
    Serial.println(swState ? "ON" : "OFF");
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

// void SetResolution()
// {
//   if (ResolutionBits < 9 || ResolutionBits > 12)
//     return;
//   Wire.beginTransmission(tempAddress);
//   Wire.write(B00000001);                 //addresses the configuration register
//   Wire.write((ResolutionBits - 9) << 5); //writes the resolution bits
//   Wire.endTransmission();

//   Wire.beginTransmission(tempAddress); //resets to reading the temperature
//   Wire.write((byte)0x00);
//   Wire.endTransmission();
// }

// float GetTemperature()
// {
//   Wire.requestFrom(tempAddress, 2);
//   byte MSB = Wire.read();
//   byte LSB = Wire.read();

//   int TemperatureSum = ((MSB << 8) | LSB) >> 4;

//   float celsius = TemperatureSum * 0.0625;
//   float fahrenheit = (1.8 * celsius) + 32;

//   Serial.print("Celsius: ");
//   Serial.println(celsius);
//   Serial.print("Fahrenheit: ");
//   Serial.println(fahrenheit);
//   return celsius;
// }

/**************************************************/
/**************** AUX. FUNCTIONS ******************/
/**************************************************/

void DrawData(String text, String value)
{
  Serial.print("Drawing data: ");
  Serial.print(text);
  Serial.print(" - ");
  Serial.println(value);
  Serial.println(display.getRotation());

  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(3);
  display.setTextColor(WHITE);
  display.println(value);

  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.println(text);

  display.display();
}

void ScreenRefresh()
{
  Serial.println("Screen Refresh");
  Serial.print("lastDisplay: ");
  Serial.println(lastDisplay);
  switch (lastDisplay)
  {
  case 0:
    DrawData("Humidity", isnan(lastHum) ? "--.--" : String(lastHum, 1) + "%");
    break;
  case 1:
    DrawData("Temperature", isnan(lastTemp) ? "--.--" : String(lastTemp, 1) + (char)247 + "C");
    break;
  default:
    lastDisplay = 0;
    break;
  }
  lastDisplay++;
  if (lastDisplay > 1)
  {
    lastDisplay = 0;
  }
}

// void SendTemperatureSensor()
// {
//   if (nNoUpdates < FORCE_UPDATE_N_READS)
//   {
//     nNoUpdates++;
//   }
//   else
//   {
//     nNoUpdates = 0;
//     temperature = random(20, 25); // GetTemperature();
//     humidity = random(40, 60);

//     if (isnan(temperature))
//     {
//       Serial.println("Failed reading temperature from device!");
//     }
//     send(msgTemp.set(temperature, 1));
//     send(msgHum.set(humidity, 1));
//     // Serial.print("T: ");
//     // Serial.print(temperature);
//     // Serial.print(" H: ");
//     // Serial.println(humidity);
//   }
// }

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
