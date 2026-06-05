#include <WiFi.h>
#include <FastLED.h>

#define NUM_DANCERS 5
#define NUM_LEDS_PER 470
#define LED_TYPE WS2812B
#define COLOR_ORDER RGB
#define BRIGHTNESS 80
#define BUILTIN_LED 2

const char* ssid = "akash";
const char* password = "10570012";
WiFiServer server(4210);

const uint8_t dancerPins[NUM_DANCERS] = {5, 4, 12, 14, 13}

CRGB leds[NUM_DANCERS][NUM_LEDS_PER];

struct Segment { const char* name; int startLED; int endLED; };

Segment segmentsRudra[] = {
  {"Cap",91,130}, {"LeftHand",130,187}, {"RightHand",30,91},
  {"LeftLeg",213,316}, {"RightLeg",316,415}, {"LeftFront",187,213},
  {"RightFront",0,30}, {"Belt",415,452}
};

Segment segmentsSwanik[]  = {{"Cap",89,152}, {"LeftHand",152,207}, {"RightHand",30,89},
  {"LeftLeg",237,308}, {"RightLeg",308,413}, {"LeftFront",207,237},
  {"RightFront",0,30}, {"Belt",413,465}};

Segment segmentsHarsh[]   = {{"Cap",92,133}, {"LeftHand",133,199}, {"RightHand",30,92},
  {"LeftLeg",225,327}, {"RightLeg",327,426}, {"LeftFront",199,225},
  {"RightFront",0,30}, {"Belt",426,467}};

Segment segmentsSwapnil[] = {{"Cap",72,103}, {"LeftHand",103,161}, {"RightHand",23,72},
  {"LeftLeg",187,290}, {"RightLeg",290,391}, {"LeftFront",161,187},
  {"RightFront",0,23}, {"Belt",391,424}};

Segment segmentsAmmar[]   = {{"Cap",92,129}, {"LeftHand",129,194}, {"RightHand",32,92},
  {"LeftLeg",226,326}, {"RightLeg",326,422}, {"LeftFront",194,226},
  {"RightFront",0,32}, {"Belt",422,430}};

Segment* segmentSets[NUM_DANCERS] = { segmentsRudra, segmentsSwanik, segmentsHarsh, segmentsSwapnil, segmentsAmmar };
const uint8_t segCount[NUM_DANCERS] = {8,8,8,8,8};

enum Mode {
  MODE_OFF = 0, MODE_FLICKER = 1, MODE_RAINBOW_1_4 = 2, MODE_RAINBOW_1_2_4 = 3,
  MODE_RAINBOW_ALL = 4, MODE_MULTI_123 = 5, MODE_TRAVEL_SEQ = 6,
  MODE_D2_COLORFADE = 7, MODE_D3_SPARKLE = 8, MODE_D1_WAVE = 9,
  MODE_D4_SOLO = 10, MODE_HANDS_ONLY_D4 = 11, MODE_D5_SOFTFADE = 12,
  MODE_FINALE = 13,MODE_FIREWORKS = 14
};

volatile Mode currentMode = MODE_OFF;

uint32_t lastUpdateFlicker = 0, lastUpdateRainbow = 0, lastMulti = 0, lastTravel = 0;
int fadeB = 0, fadeDir = 1;
uint16_t rainbowOffsets[NUM_DANCERS] = {0};

inline void fillDancer(int d, const CRGB &c){ fill_solid(leds[d], NUM_LEDS_PER, c); }
inline void clearAll(){ for(int d=0; d<NUM_DANCERS; d++) fillDancer(d, CRGB::Black); FastLED.show(); }
inline void fillSegmentInt(int dancer, int start, int end, const CRGB &c){ for(int i=start;i<=end;i++) leds[dancer][i]=c; }
inline int segIndexByName(int dancer, const char* name){ for(int s=0;s<segCount[dancer];s++) if(strcmp(segmentSets[dancer][s].name,name)==0) return s; return -1; }

void clearNonActiveDancers(uint8_t activeList[], uint8_t count){
    for(int d=0; d<NUM_DANCERS; d++){
        bool isActive = false;
        for(int k=0;k<count;k++) if(activeList[k]==d){isActive=true; break;}
        if(!isActive) fillDancer(d, CRGB::Black);
    }
}

void updateFlicker(){
  if(millis()-lastUpdateFlicker<40) return;
  for(int d=0; d<NUM_DANCERS; d++)
    for(int i=0;i<NUM_LEDS_PER;i++)
      leds[d][i] = CRGB(200+random8(55), 80+random8(120), random8(30)) + (random8()<20?CRGB::White:CRGB::Black);
  FastLED.show();
  lastUpdateFlicker=millis();
}

void updateRainbowFor(uint8_t dancersList[], uint8_t count, uint8_t speedMultiplier){
  if(millis()-lastUpdateRainbow<20) return;
  for(uint8_t k=0;k<count;k++){
    uint8_t d=dancersList[k];
    for(int i=0;i<NUM_LEDS_PER;i++){
      uint8_t hue=(i*255/NUM_LEDS_PER + rainbowOffsets[d]) & 255;
      leds[d][i]=CHSV(hue,255,255); if(random8()<16) leds[d][i]+=CRGB::White;
    }
    rainbowOffsets[d]+=speedMultiplier*2;
  }
  FastLED.show();
  lastUpdateRainbow=millis();
}

void updateRainbowAll(uint8_t speedMultiplier){
  if(millis()-lastUpdateRainbow<20) return;
  static uint16_t globalOffset=0;
  for(int d=0;d<NUM_DANCERS;d++)
    for(int i=0;i<NUM_LEDS_PER;i++){
      uint8_t hue=(i*255/NUM_LEDS_PER+globalOffset)&255;
      leds[d][i]=CHSV(hue,255,255); if(random8()<14) leds[d][i]+=CRGB::White;
    }
  globalOffset+=speedMultiplier*2;
  FastLED.show(); lastUpdateRainbow=millis();
}

void updateMulti123(){
  if(millis()-lastMulti<350) return;
  for(int d=0;d<3;d++)
    for(int s=0;s<segCount[d];s++){
      CRGB c=CHSV(random8(),220+random8(35),200+random8(55));
      for(int i=segmentSets[d][s].startLED;i<=segmentSets[d][s].endLED;i++) leds[d][i]=c;
    }
  FastLED.show(); lastMulti=millis();
}

void updateTravelSeq() {
    static uint8_t dancerStep = 0;     
    static unsigned long lastUpdate = 0;
    static bool firstRun = true;         
    const unsigned long stepDelay = 1500; 
    if(firstRun){
        clearAll();
        firstRun = false;
    }

    if(millis() - lastUpdate < stepDelay) return;

    const char* order[] = {"LeftHand","RightHand","Cap","LeftFront","RightFront","LeftLeg","RightLeg","Belt"};

    int dancerIndex = dancerStep / 8;  
    int partIndex = dancerStep % 8;     
    int segIdx = segIndexByName(dancerIndex, order[partIndex]);
    if(segIdx >= 0) {
        for(int i=segmentSets[dancerIndex][segIdx].startLED; i<=segmentSets[dancerIndex][segIdx].endLED; i++){
            leds[dancerIndex][i] = CHSV((dancerStep*30) % 255, 255, 255); 
        }
    }

    FastLED.show();

    dancerStep++;
    if(dancerStep >= NUM_DANCERS * 8) dancerStep = 0; 

    lastUpdate = millis();
}









void updateFireworks() {
    static CRGB ledsFade[NUM_DANCERS][NUM_LEDS_PER];
    
    // Fade all LEDs slightly for decay
    for(int d=0; d<NUM_DANCERS; d++){
        for(int i=0; i<NUM_LEDS_PER; i++){
            leds[d][i].nscale8(200); 
        }
    }

    for(int b=0; b<8; b++){ 
        int d = random(NUM_DANCERS);               
        int led = random(NUM_LEDS_PER);            
        leds[d][led] = CHSV(random8(), 255, 255); 
    }

    FastLED.show();
}


void updateD2ColorFade(){ static uint8_t hue=0; for(int i=0;i<NUM_LEDS_PER;i++) leds[1][i]=CHSV(hue+(i/8),255,255); FastLED.show(); hue+=2; }
void updateD3Sparkle(){ for(int i=0;i<NUM_LEDS_PER;i++) leds[2][i]= (random8()<12?CRGB::White:CRGB::Black); FastLED.show(); }
void updateD1Wave(){ static uint16_t offset=0; for(int i=0;i<NUM_LEDS_PER;i++) leds[0][i]=CHSV((offset+i/3)&255,255,255); FastLED.show(); offset+=8; }
void updateD4Solo(){ static uint16_t offset=0; for(int i=0;i<NUM_LEDS_PER;i++) leds[3][i]=CHSV((offset+i/2)&255,255,255); FastLED.show(); offset+=10; }

void updateHandsOnlyD4(){
  for(int d=0;d<NUM_DANCERS;d++) fillDancer(d, CRGB::Black);
  fillDancer(3, CRGB::White);
  for(int d=0;d<NUM_DANCERS;d++){
    if(d==3) continue;
    int idxL=segIndexByName(d,"LeftHand"), idxR=segIndexByName(d,"RightHand");
    if(idxL>=0) for(int j=segmentSets[d][idxL].startLED;j<=segmentSets[d][idxL].endLED;j++) leds[d][j]=CRGB(0,200,255);
    if(idxR>=0) for(int j=segmentSets[d][idxR].startLED;j<=segmentSets[d][idxR].endLED;j++) leds[d][j]=CRGB(0,200,255);
  }
  FastLED.show();
}

void updateD5SoftFade(){ fadeB+=fadeDir*3; if(fadeB>220) fadeDir=-1; if(fadeB<10) fadeDir=1; fillDancer(4, CRGB(fadeB/2,fadeB,fadeB)); FastLED.show(); }
void updateFinale(){ updateRainbowAll(8); }

void setup(){
  Serial.begin(115200);
  pinMode(BUILTIN_LED, OUTPUT);
  delay(50);
  FastLED.addLeds<LED_TYPE, 5, COLOR_ORDER>(leds[0], NUM_LEDS_PER);
  FastLED.addLeds<LED_TYPE, 4, COLOR_ORDER>(leds[1], NUM_LEDS_PER);
  FastLED.addLeds<LED_TYPE, 12, COLOR_ORDER>(leds[2], NUM_LEDS_PER);
  FastLED.addLeds<LED_TYPE, 14, COLOR_ORDER>(leds[3], NUM_LEDS_PER);
  FastLED.addLeds<LED_TYPE, 13, COLOR_ORDER>(leds[4], NUM_LEDS_PER);
  FastLED.setBrightness(BRIGHTNESS); clearAll();

  Serial.print("Connecting to WiFi ");
  WiFi.begin(ssid,password);
  while(WiFi.status()!=WL_CONNECTED){ Serial.print("."); delay(400); }
  Serial.println(); Serial.println("WiFi connected!"); Serial.print("IP: "); Serial.println(WiFi.localIP());
  server.begin(); Serial.println("Server started on port 4210");
}

void loop(){
  WiFiClient client=server.available();
  if(client){
    while(client.connected()){
      if(client.available()){
        int cmd=client.parseInt();
        if(cmd==0){ String s=client.readStringUntil('\n'); s.trim(); if(s.length()>0) cmd=s.toInt(); } else { client.readStringUntil('\n'); }
        if(cmd>=0 && cmd<=13) currentMode=(Mode)cmd;
        digitalWrite(BUILTIN_LED,HIGH); delay(60); digitalWrite(BUILTIN_LED,LOW);
      }

      switch(currentMode){
        case MODE_OFF: clearAll(); break;
        case MODE_FLICKER: { uint8_t list[]={0,1,2,3,4}; clearNonActiveDancers(list,5); updateFlicker(); } break;
        case MODE_RAINBOW_1_4: { uint8_t list[]={0,3}; clearNonActiveDancers(list,2); updateRainbowFor(list,2,8); } break;
        case MODE_RAINBOW_1_2_4: { uint8_t list[]={0,1,3}; clearNonActiveDancers(list,3); updateRainbowFor(list,3,8); } break;
        case MODE_RAINBOW_ALL: { uint8_t list[]={0,1,2,3,4}; clearNonActiveDancers(list,5); updateRainbowAll(8); } break;
        case MODE_MULTI_123: { uint8_t list[]={0,1,2}; clearNonActiveDancers(list,3); updateMulti123(); } break;
        case MODE_TRAVEL_SEQ: { uint8_t list[]={0,1,2}; clearNonActiveDancers(list,3); updateTravelSeq(); } break;
        case MODE_D2_COLORFADE: { uint8_t list[]={1}; clearNonActiveDancers(list,1); updateD2ColorFade(); } break;
        case MODE_D3_SPARKLE: { uint8_t list[]={2}; clearNonActiveDancers(list,1); updateD3Sparkle(); } break;
        case MODE_D1_WAVE: { uint8_t list[]={0}; clearNonActiveDancers(list,1); updateD1Wave(); } break;
        case MODE_D4_SOLO: { uint8_t list[]={3}; clearNonActiveDancers(list,1); updateD4Solo(); } break;
        case MODE_HANDS_ONLY_D4: { uint8_t list[]={0,1,2,3,4}; clearNonActiveDancers(list,5); updateHandsOnlyD4(); } break;
        case MODE_D5_SOFTFADE: { uint8_t list[]={4}; clearNonActiveDancers(list,1); updateD5SoftFade(); } break;
        case MODE_FINALE: { uint8_t list[]={0,1,2,3,4}; clearNonActiveDancers(list,5); updateFinale(); } break;
        case MODE_FIREWORKS: updateFireworks(); break;

        default: clearAll(); break;
      }
      delay(5);
    }
    client.stop();
  } else {
    delay(5);
  }
}
