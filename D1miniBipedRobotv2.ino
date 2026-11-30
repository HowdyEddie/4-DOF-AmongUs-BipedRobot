#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WiFiUdp.h>
#include <Servo.h>
#include <ServoEasing.hpp>

WiFiUDP udp;
ServoEasing servo1;
ServoEasing servo2;
Servo servo3;
Servo servo4;

const char* WIFI_NAME="Creeper"; 
const char* WIFI_PASSWORD="creeper123";  
const uint16_t UDP_PORT=4211;               

const int SERVO1_PIN=D8;
const int SERVO2_PIN=D2;
const int SERVO3_PIN=D6;
const int SERVO4_PIN=D3;

const int LED_PIN = D7;

const int STAND_LEFT=90; //70
const int STAND_RIGHT=90; //120
const int WHEEL_LEFT_LEG=20;
const int WHEEL_RIGHT_LEG=160;

const int LEFT_STOP=90;
const int RIGHT_STOP=90;
const int LEFT_FORWARD=60;
const int RIGHT_FORWARD=120;
const int LEFT_BACKWARD=120;
const int RIGHT_BACKWARD=60;

enum RobotMode {
  BIPED_MODE,
  WHEEL_MODE,
  TRANSFORMING_TO_WHEEL,
  TRANSFORMING_TO_BIPED,
  DANCE_MODE
};

enum Motion {
  STOP,
  FORWARD,
  BACKWARD,
  LEFT,
  RIGHT
};

RobotMode mode=BIPED_MODE;
Motion currentMotion=STOP;

int throttleValue=0;
int steerValue=0;
int speedValue=0;
int transformValue=0;
int danceValue=0;
int blinkValue=0; 

bool lastBlink=false;
bool blinkActive = false;
bool ledState = false;
unsigned long blinkTimer = 0;
unsigned long blinkStartTime = 0;

bool lastTransform=false;
bool lastDance=false;

unsigned long lastPacket=0;

int walkStep=0;
unsigned long walkTimer=0;

int danceStep=0;
unsigned long danceTimer=0;


void movePose(int leftLeg,int rightLeg) {
  servo1.startEaseTo(leftLeg);
  servo2.startEaseTo(rightLeg);
  synchronizeAllServosAndStartInterrupt();
}

void movePoseWait(int leftLeg,int rightLeg) {
  movePose(leftLeg,rightLeg);

  while(ServoEasing::areInterruptsActive()) {
    delay(10);
    yield();
  }
}

void stopWheels() {
  servo3.write(LEFT_STOP);
  servo4.write(RIGHT_STOP);
}

void driveWheels(int throttle,int steer) {
  int left=constrain(throttle+steer,-255,255);
  int right=constrain(throttle-steer,-255,255);
  int scale = map(speedValue, 0, 100, 0, 255);

  left  = (left  * scale) / 255;
  right = (right * scale) / 255;
  if(left>10) servo3.write(map(left,10,255,91,LEFT_FORWARD));
  else if(left<-10) servo3.write(map(left,-10,-255,89,LEFT_BACKWARD));
  else servo3.write(LEFT_STOP);
  if(right>10) servo4.write(map(right,10,255,89,RIGHT_FORWARD));
  else if(right<-10) servo4.write(map(right,-10,-255,91,RIGHT_BACKWARD));
  else servo4.write(RIGHT_STOP);
}

void transformToWheel() {
  if(ServoEasing::areInterruptsActive()) return;
  movePose(WHEEL_LEFT_LEG,WHEEL_RIGHT_LEG);
  mode=TRANSFORMING_TO_WHEEL;
}

void transformToBiped() {
  stopWheels();
  if(ServoEasing::areInterruptsActive()) return;
  servo1.easeTo(90);
  delay(300);
  servo2.easeTo(90);
  mode=TRANSFORMING_TO_BIPED;
}

void walkForward() {
  switch(walkStep) {
    case 0:
      servo3.write(LEFT_STOP);
      servo4.write(RIGHT_STOP);
      movePose(45,0); // 40, 0
      delay(1000);
      walkStep=1;
      break;
    case 1:
      servo3.write(LEFT_STOP);
      servo4.write(RIGHT_STOP);
      movePose(35,0); //25,0
      delay(1000);
      walkStep=2;
      break;
    case 2:
      servo3.write(LEFT_FORWARD);
      servo4.write(RIGHT_FORWARD);
      delay(150); //150
      walkStep=3;
      break;
    case 3:
      servo3.write(LEFT_STOP);
      servo4.write(RIGHT_STOP);
      movePose(STAND_LEFT,STAND_RIGHT);
      delay(1000);
      walkStep=4;
      break;
    case 4:
      servo3.write(LEFT_STOP);
      servo4.write(RIGHT_STOP);
      movePose(180,110); // 180, 160
      delay(1000);
      walkStep=5;
      break;
    case 5:
      servo3.write(LEFT_STOP);
      servo4.write(RIGHT_STOP);
      movePose(180,125); // 180, 170
      delay(1000);
      walkStep=6;
      break;
    case 6:
      servo3.write(LEFT_FORWARD);
      servo4.write(RIGHT_FORWARD);
      delay(150); // 150
      walkStep=7;
      break;
    case 7:
      servo3.write(LEFT_STOP);
      servo4.write(RIGHT_STOP);
      movePose(STAND_LEFT,STAND_RIGHT);
      delay(1000);
      walkStep=0;
      break;
  }
}

void walkBackward() {
  switch(walkStep) {
    case 0:
      servo3.write(LEFT_STOP);
      servo4.write(RIGHT_STOP);
      movePose(5,110);
      delay(1000);
      walkStep=1;
      break;
    case 1:
      servo3.write(LEFT_STOP);
      servo4.write(RIGHT_STOP);
      movePose(70,110);
      delay(1000);
      walkStep=2;
      break;
    case 2:
      servo3.write(LEFT_BACKWARD);
      servo4.write(RIGHT_BACKWARD);
      delay(150);
      walkStep=3;
      break;
    case 3:
      servo3.write(LEFT_STOP);
      servo4.write(RIGHT_STOP);
      movePose(STAND_LEFT,STAND_RIGHT);
      delay(1000);
      walkStep=4;
      break;
    case 4:
      servo3.write(LEFT_STOP);
      servo4.write(RIGHT_STOP);
      movePose(90,175);
      delay(1000);
      walkStep=5;
      break;
    case 5:
      servo3.write(LEFT_STOP);
      servo4.write(RIGHT_STOP);
      movePose(110,175);
      delay(1000);
      walkStep=6;
      break;
    case 6:
      servo3.write(LEFT_BACKWARD);
      servo4.write(RIGHT_BACKWARD);
      delay(150);
      walkStep=7;
      break;
    case 7:
      servo3.write(LEFT_STOP);
      servo4.write(RIGHT_STOP);
      movePose(STAND_LEFT,STAND_RIGHT);
      delay(1000);
      walkStep=0;
      break;
  }
}

void turnLeft() {
  if(millis()-walkTimer<200) return;
  walkTimer=millis();
  switch(walkStep) {
    case 0:
      servo3.write(LEFT_BACKWARD);
      servo4.write(RIGHT_FORWARD);
      walkStep=1;
      break;
    case 1:
      movePose(50,120);
      walkStep=2;
      break;
    case 2:
      movePose(STAND_LEFT,STAND_RIGHT);
      walkStep=0;
      break;
  }
}

void turnRight() {
  if(millis()-walkTimer<200) return;
  walkTimer=millis();
  switch(walkStep) {
    case 0:
      servo3.write(LEFT_FORWARD);
      servo4.write(RIGHT_BACKWARD);
      walkStep=1;
      break;
    case 1:
      movePose(70,140);
      walkStep=2;
      break;
    case 2:
      movePose(STAND_LEFT,STAND_RIGHT);
      walkStep=0;
      break;
  }
}

void stopBiped() {
  stopWheels();
  if(walkStep!=0) {
    walkStep=0;
    movePose(STAND_LEFT,STAND_RIGHT);
  }
}

void dance() {
  switch(danceStep) {
    case 0:
      movePoseWait(STAND_LEFT,STAND_RIGHT); // 1
      delay(1000);
      movePoseWait(50,90);
      delay(1000);
      movePoseWait(50,140);
      delay(1000);
      movePoseWait(90,140);
      delay(1000);
      danceStep=1;
      Serial.print("Dance Step: ");
      Serial.println(danceStep);
      break;

    case 1:
      movePoseWait(STAND_LEFT,STAND_RIGHT); // 2
      delay(1000);
      movePoseWait(65,30);
      delay(1000);
      movePoseWait(50,30);
      delay(1000);
      movePoseWait(50,140);
      delay(1500);
      servo4.write(60);
      delay(4000);
      servo4.write(90);
      danceStep=2;
      Serial.print("Dance Step: ");
      Serial.println(danceStep);
      break;

    case 2:
      movePoseWait(STAND_LEFT,STAND_RIGHT); // 4 Forward moonwalk
      delay(500);
      movePoseWait(85,95);
      servo3.write(120);
      servo4.write(60);
      delay(2000);
      servo3.write(60);
      servo4.write(120);
      delay(2000);
      danceStep=3;
      Serial.print("Dance Step: ");
      Serial.println(danceStep);
      break;

    case 3:
      movePoseWait(STAND_LEFT,STAND_RIGHT); // 5 One leg rotate
      delay(1000);
      movePoseWait(90,120);
      delay(1000);
      servo4.write(140);
      delay(4000);
      servo4.write(90);
      danceStep=4;
      Serial.print("Dance Step: ");
      Serial.println(danceStep);
      break;

    case 4:
      movePoseWait(STAND_LEFT,STAND_RIGHT); // 3 "Transfer this after the moonwalk"
      delay(1000);
      movePoseWait(150,115);
      delay(1000);
      movePoseWait(150,130);
      delay(1000);
      movePoseWait(30,130);
      delay(1500);
      servo3.write(60);
      delay(4000);
      servo3.write(90);
      danceStep=5;
      Serial.print("Dance Step: ");
      Serial.println(danceStep);
      break;

    case 5:
      movePoseWait(STAND_LEFT,STAND_RIGHT); // 6 Forward moonwalk
      delay(500);
      movePoseWait(85,95);
      servo3.write(60);
      servo4.write(120);
      delay(2000);
      servo3.write(120);
      servo4.write(60);
      delay(2000);
      danceStep=6;
      Serial.print("Dance Step: ");
      Serial.println(danceStep);
      break;

    case 6:
      movePoseWait(STAND_LEFT,STAND_RIGHT); // 7 One leg rotate
      delay(1000);
      movePoseWait(60,90);
      delay(1000);
      servo3.write(140);
      delay(4000);
      servo3.write(90);
      danceStep=7;
      Serial.print("Dance Step: ");
      Serial.println(danceStep);
      break;

    case 7:
      stopWheels();
      movePoseWait(STAND_LEFT,STAND_RIGHT);

      danceStep=0;
      mode=BIPED_MODE;
      break;
  }
}

void bombBlink()
{
    if(!blinkActive) return;

    unsigned long elapsed = millis() - blinkStartTime;

    int blinkInterval;

    if(elapsed < 5000)
    {
        blinkInterval = 800;      // slow
    }
    else if(elapsed < 10000)
    {
        blinkInterval = 500;      // medium
    }
    else if(elapsed < 15000)
    {
        blinkInterval = 250;      // fast
    }
    else
    {
        blinkInterval = 100;      // very fast
    }

    if(millis() - blinkTimer >= blinkInterval)
    {
        blinkTimer = millis();

        ledState = !ledState;

        digitalWrite(LED_PIN, ledState ? LOW : HIGH);
    }
}

void readRoboLink() {
  int packetSize=udp.parsePacket();
  if(packetSize<=0) return;
  char buffer[256];
  int len=udp.read(buffer,sizeof(buffer)-1);
  if(len<=0) return;
  buffer[len]='\0';
  lastPacket=millis();
  Serial.print("RoboLink: ");
  Serial.println(buffer);
  char* item=strtok(buffer,",\n\r");
  while(item!=nullptr) {
    char* separator=strchr(item,':');
    if(separator!=nullptr) {
      *separator='\0';
      const char* key=item;
      int value=atoi(separator+1);
      if(strcmp(key,"throttle")==0) throttleValue=value;
      else if(strcmp(key,"steer")==0) steerValue=value;
      else if(strcmp(key,"speed")==0) speedValue=value;
      else if(strcmp(key,"transform")==0) transformValue=value;
      else if(strcmp(key,"dance")==0) danceValue=value;
      else if(strcmp(key,"blink")==0)blinkValue=value;
    }
    item=strtok(nullptr,",\n\r");
  }
}

bool timedOut() {
  return millis()-lastPacket>500;
}

void setup() {
  Serial.begin(115200);
  delay(200);
  servo1.attach(SERVO1_PIN);
  servo2.attach(SERVO2_PIN);
  servo3.attach(SERVO3_PIN);
  servo4.attach(SERVO4_PIN);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  servo1.setEasingType(EASE_CUBIC_IN_OUT);
  servo2.setEasingType(EASE_CUBIC_IN_OUT);
  servo1.setSpeed(50);
  servo2.setSpeed(50);
  servo3.write(LEFT_STOP);
  servo4.write(RIGHT_STOP);
  movePose(STAND_LEFT,STAND_RIGHT);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_NAME,WIFI_PASSWORD);
  udp.begin(UDP_PORT);
  lastPacket=millis();
  Serial.println();
  Serial.println("Biped Robot Ready");
  Serial.print("WiFi: ");
  Serial.println(WIFI_NAME);
  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());
  Serial.print("UDP Port: ");
  Serial.println(UDP_PORT);
  delay(3000);
}

void loop() {
  readRoboLink();

  // Speed effect
  int legSpeed = map(speedValue, 0, 100, 20, 120);

  servo1.setSpeed(legSpeed);
  servo2.setSpeed(legSpeed);

  // Button handling
  bool transformNow=transformValue>0;
  bool danceNow=danceValue>0;
  bool blinkNow=blinkValue>0;

  // Blink button toggle
  if(blinkNow && !lastBlink) {
    blinkActive = !blinkActive;

    if(blinkActive) {
      blinkStartTime = millis();
      blinkTimer = millis();
      Serial.println("Blink mode ON");
    } else {
      digitalWrite(LED_PIN, LOW);
      ledState = false;
      Serial.println("Blink mode OFF");
    }
  }
  lastBlink = blinkNow;


  // Original
  if(transformNow&&!lastTransform) {
    if(mode==BIPED_MODE||mode==DANCE_MODE) {
      stopWheels();
      movePose(WHEEL_LEFT_LEG,WHEEL_RIGHT_LEG);
      mode=TRANSFORMING_TO_WHEEL;
    } else if(mode==WHEEL_MODE) {
      stopWheels();
      movePose(STAND_LEFT,STAND_RIGHT);
      mode=TRANSFORMING_TO_BIPED;
    }
  }
  lastTransform=transformNow;
  if(danceNow&&!lastDance) {
    if(mode==BIPED_MODE) {
      stopWheels();
      danceStep=0;
      danceTimer=millis()-180;
      mode=DANCE_MODE;
    }
  }
  lastDance=danceNow;
  if(timedOut()) {
    throttleValue=0;
    steerValue=0;
    transformValue=0;
    danceValue=0;
    if(mode==WHEEL_MODE) stopWheels();
    if(mode==BIPED_MODE) stopBiped();
  }
  if(mode==TRANSFORMING_TO_WHEEL) {
    if(!ServoEasing::areInterruptsActive()) {
      mode=WHEEL_MODE;
      stopWheels();
    }
  } else if(mode==TRANSFORMING_TO_BIPED) {
    if(!ServoEasing::areInterruptsActive()) {
      mode=BIPED_MODE;
      stopWheels();
    }
  } else if(mode==WHEEL_MODE) {
    driveWheels(throttleValue,steerValue);
  } else if(mode==DANCE_MODE) {
    dance();
  } else if(mode==BIPED_MODE) {
    if(throttleValue>45) {
      if(currentMotion!=FORWARD) {
        currentMotion=FORWARD;
        walkStep=0;
        walkTimer=millis()-170;
      }
      walkForward();
    } else if(throttleValue<-45) {
      if(currentMotion!=BACKWARD) {
        currentMotion=BACKWARD;
        walkStep=0;
        walkTimer=millis()-170;
      }
      walkBackward();
    } else if(steerValue<-45) {
      if(currentMotion!=LEFT) {
        currentMotion=LEFT;
        walkStep=0;
        walkTimer=millis()-200;
      }
      turnLeft();
    } else if(steerValue>45) {
      if(currentMotion!=RIGHT) {
        currentMotion=RIGHT;
        walkStep=0;
        walkTimer=millis()-200;
      }
      turnRight();
    } else {
      if(currentMotion!=STOP) {
        currentMotion=STOP;
        stopBiped();
      }
    }
  }
  bombBlink();
  yield();
}