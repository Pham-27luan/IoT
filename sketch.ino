#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>

Adafruit_SSD1306 oled(128,64,&Wire,-1);
const int BPM_PIN=34, OXY_PIN=35, TEMP_PIN=32, SOS_PIN=33;
const int LED_PIN=25, BUZZER=27;
bool screenOK=false, synced=false, pressed=false, latched=false;
unsigned long lastFrame=0, lastPrint=0;

// Các ngưỡng chỉ phục vụ kịch bản trình diễn.
bool warning(int bpm,int oxygen,int temp10) {
  return bpm<55 || bpm>110 || oxygen<94 || temp10>=380;
}
int scaleDemo(int raw,int low,int high) {
  return low+(raw*(high-low)+2047)/4095;
}
void setup(){
  Serial.begin(115200);
  pinMode(SOS_PIN,INPUT_PULLUP);
  pinMode(LED_PIN,OUTPUT);
  pinMode(BUZZER,OUTPUT);
  analogReadResolution(12);
  Wire.begin(21,22);
  screenOK=oled.begin(SSD1306_SWITCHCAPVCC,0x3C);
  if(!screenOK) Serial.println("OLED error");
  WiFi.begin("Wokwi-GUEST","",6);
  Serial.println("DEMO - Du lieu gia lap. Nhan SOS de bat/tat.");
}
void loop(){
  unsigned long now=millis();
  bool down=digitalRead(SOS_PIN)==LOW;
  if(down && !pressed) latched=!latched;
  pressed=down;
  delay(10);
  if(now-lastFrame<200) return;
  lastFrame=now;
  int bpm=scaleDemo(analogRead(BPM_PIN),40,140);
  int oxygen=scaleDemo(analogRead(OXY_PIN),85,100);
  int t=scaleDemo(analogRead(TEMP_PIN),340,410);
  bool alert=latched || warning(bpm,oxygen,t);
  digitalWrite(LED_PIN,alert);
  if(alert && now%1000<400) tone(BUZZER,1000);
  else noTone(BUZZER);
  bool online=WiFi.status()==WL_CONNECTED;
  if(online && !synced){
    configTime(7*3600,0,"pool.ntp.org","time.google.com");
    synced=true;
  }
  char clockText[12]="--:--:--";
  struct tm vn;
  if(getLocalTime(&vn,0)) strftime(clockText,sizeof(clockText),"%H:%M:%S",&vn);
  const char* state=latched?"SOS":(alert?"CANH BAO":"OK");
  if(screenOK){
    oled.clearDisplay();
    oled.setCursor(0,0);
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);
    oled.printf("%s %s",online?"WiFi":"Offline",clockText);
    oled.setCursor(0,13);
    oled.setTextSize(2);
    oled.printf("BPM  %3d",bpm);
    oled.setCursor(0,32);
    oled.printf("SpO2  %2d%%",oxygen);
    oled.setTextSize(1);
    oled.setCursor(0,54);
    oled.printf("T %d.%d C   %s",t/10,t%10,state);
    oled.display();
  }
  if(now-lastPrint>=1000){
    lastPrint=now;
    Serial.printf("%s | DEMO | BPM %d | SpO2 %d%% | %d.%d C | %s | %s\n",
      clockText,bpm,oxygen,t/10,t%10,state,online?"WiFi":"Offline");
  }
}
