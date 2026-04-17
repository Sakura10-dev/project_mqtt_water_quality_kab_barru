//suhu deklarasi
#include <OneWire.h>
#include <DallasTemperature.h>
#define ONE_WIRE_BUS 6
#define RELAY1  5 
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
float suhu=0;

//RTC
#include <Wire.h>
#include "RTClib.h"
RTC_DS1307 RTC;

//ph deklarasi
unsigned long int avgValue;  //Store the average value of the sensor feedback
float b;
int buf[10],temp;
float phValue;

//amoniac deklarasi

//salinitas deklarasi
int sensorValue = 0;
float salinitas = 0;

//lcd deklarasi
#include <Wire.h>
#include <LCD.h>
#include <LiquidCrystal_I2C.h> 
LiquidCrystal_I2C  lcd(0X27,2,1,0,4,5,6,7); 

#include <WiFiEspClient.h>
#include <WiFiEsp.h>
#include <WiFiEspUdp.h>
#include <PubSubClient.h>

#define WIFI_AP "MQTTUNHAS"
#define WIFI_PASSWORD "masuksaja"

#define TOKEN "YOUR_ACCESS_TOKEN"


char serverMQTT[] = "192.168.0.102";

// Initialize the Ethernet client object
WiFiEspClient espClient;

int a = 10;

PubSubClient client(espClient);


int status = WL_IDLE_STATUS;
unsigned long lastSend;

void InitWiFi()
{
 
  Serial1.begin(115200);

  WiFi.init(&Serial1);

  if (WiFi.status() == WL_NO_SHIELD) {
    Serial.println("WiFi shield not present");
   
    while (true);
  }

  Serial.println("Connecting to AP ...");
 
  while ( status != WL_CONNECTED) {
    Serial.print("Attempting to connect to WPA SSID: ");
    Serial.println(WIFI_AP);
  
    status = WiFi.begin(WIFI_AP, WIFI_PASSWORD);
    delay(3000);
  }
  Serial.println("Connected to AP");
}

void reconnect() {
 
  while (!client.connected()) {
    Serial.print("Connecting to MQTT Server ...");
    if ( client.connect("Arduino Uno Device", TOKEN, NULL) ) {
      Serial.println( "[DONE]" );
    } 
    
    else {
      Serial.print( "[FAILED] [ rc = " );
      Serial.print( client.state() );
      Serial.println( " : retrying in 5 seconds]" );
      // Wait 5 seconds before retrying
      delay( 10000 );
    }
  }
}

void setup() {

  Serial.begin(9600);
  pinMode(RELAY1, OUTPUT);  
  
  Serial.begin(9600);
  lcd.begin (20,4); // LCD 20x4
  lcd.setBacklightPin(3,POSITIVE);
  lcd.setBacklight(HIGH);
  
  InitWiFi();
  client.setServer( serverMQTT, 1883 );
  lastSend = 0;
  
  Wire.begin();
  sensors.begin();
  RTC.begin();
  
  if (! RTC.isrunning()) {
    Serial.println("RTC is NOT running!");
    // following line sets the RTC to the date & time this sketch was compiled
    RTC.adjust(DateTime(__DATE__, __TIME__));
  }
}

void loop() {


  status = WiFi.status();
  if ( status != WL_CONNECTED) {
    while ( status != WL_CONNECTED) {
      Serial.print("Attempting to connect to WPA SSID: ");
      Serial.println(WIFI_AP);
      // Connect to WPA/WPA2 network
      status = WiFi.begin(WIFI_AP, WIFI_PASSWORD);
      delay(1000);
    }
    Serial.println("Connected to AP");
  }

  if ( !client.connected() ) {
    reconnect();
  }

  if ( millis() - lastSend > 1000 ) { 
     
    getAndSendTemperatureAndHumidityData();
    lastSend = millis();
  }

  client.loop();
  delay(50);
}

void DataSuhu(){
  
  sensors.requestTemperatures(); 
  float s1 = sensors.getTempCByIndex(0);
  s1=suhu;
if(suhu > 31){ //set nilai suhu
digitalWrite(RELAY1,0);
 Serial.println("Kipas Menyala");
 //delay(1000);      
}
if(suhu <31){
digitalWrite(RELAY1,1);         
Serial.println("Kipas OFF");
}
 
}
void DataPh(){
  for(int i=0;i<10;i++)      
  { 
    buf[i]=analogRead(A0);
    delay(10);
  }
  for(int i=0;i<9;i++)        
  {
    for(int j=i+1;j<10;j++)
    {
      if(buf[i]>buf[j])
      {
        temp=buf[i];
        buf[i]=buf[j];
        buf[j]=temp;
      }
    }
  }
  avgValue=0;
  for(int i=2;i<8;i++)                   
    avgValue+=buf[i];
  phValue=(float)avgValue*5.0/1024/6; 
  phValue=(3.5*phValue) + 0.3;                 
}

void DataSalinitas(){
 sensorValue = analogRead(A1);
 salinitas = (0.3417*sensorValue)+125.58;
}

void DataWaktu(){
  DateTime now = RTC.now(); 
  Serial.print(now.day(), DEC);
  Serial.print('/');
  Serial.print(now.month(), DEC);
  Serial.print('/');
  Serial.print(now.year(), DEC);
  Serial.print(' ');
  Serial.print(now.hour(), DEC);
  Serial.print(':');
  Serial.print(now.minute(), DEC);
  Serial.print(':');
  Serial.print(now.second(), DEC);
  Serial.println();
}

void getAndSendTemperatureAndHumidityData()
{
  DataSuhu();
  DataPh();
  DataSalinitas();
  DataWaktu();
  
  Serial.println();
  Serial.println("Collecting temperature data.");
  String payload1 = ""+String(suhu);
  String payload2 = ""+String(phValue);
  String payload3 = ""+String(salinitas);
  
  char SUHU[20];
  char PH[20];
  char SALT[20];

  payload1.toCharArray( SUHU, 20 );
  client.publish( "Suhu", SUHU );
  Serial.println( SUHU );
  delay(1000);
  
  payload2.toCharArray( PH, 20 );
  client.publish( "ph", PH );
  Serial.println( PH );
  delay(1000);
  
  payload3.toCharArray( SALT, 20 );
  client.publish( "salinity", SALT );
  Serial.println( SALT );
  delay(1000);

  lcd.clear();
  lcd.home (); 
  lcd.print("Suhu    :");lcd.print(suhu);
  lcd.setCursor (0,1);
  lcd.print("PH      :");lcd.print(phValue);
  lcd.setCursor (0,2);
  lcd.print("Salinity:");lcd.print(salinitas);
  lcd.setCursor (2,3);
  DateTime now = RTC.now(); 
  lcd.print(now.day(), DEC);
  lcd.print('/');
  lcd.print(now.month(), DEC);
  lcd.print('/');
  lcd.print(now.year(), DEC);
  lcd.print(' ');
  lcd.print(now.hour(), DEC);
  lcd.print(':');
  lcd.print(now.minute(), DEC);
  lcd.print(':');
  lcd.print(now.second(), DEC);
  
}
