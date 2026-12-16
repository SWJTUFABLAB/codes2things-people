
// 舵机与 esp32 引脚接线图, 数据口方向为后 (tail)
// 
//     前 (head)
//         -----               -----
//         |  2  |             |  3  |
//         |Pin25|             |Pin18|
//         ----- -----   ----- -----
//             |  0  | |  1  |
//             |Pin12| |Pin16|
//              -----   -----
//             |  4  | |  5  |
//             |Pin13| |Pin17|
//         ----- -----   ----- -----
//         |  6  |             |  7  |
//         |Pin26|             |Pin19|
//         -----               -----
//    后 (tail)
//
// 爪子引脚: 23
// 
// 依赖开发板:
// 1. esp32 (by Espressif Systems) 版本要求: V3.0+
//
// 依赖库:
// 1. ESP32Servo
// 2. Ps3Controller

#include <Arduino.h>
#include <ESP32Servo.h>
#include <Ps3Controller.h>
#include "minikame.h"


MiniKame robot;

String command = "home";

// P3手柄蓝牙配对码
const char *ssid = "a0:5a:5d:00:53:7f";  // (默认值), 如有需要根据P3手柄的出厂设置修改
int moveSpeed = 800;  // 根据需要修改, 设置移动速度, 数值越小, 速度越快, 范围: [500, 2000] 


void notify() {

    //--------------- 前后左右 --------------
    if( Ps3.event.button_down.up ) {
      Serial.println("前进");
      command = "forward";
    }

    if( Ps3.event.button_down.right ) {
        Serial.println("右转");
        command = "turnR";
    }

    if( Ps3.event.button_down.down ) {
        Serial.println("后退");
        command = "backward";
    }

    if( Ps3.event.button_down.left ) {
        Serial.println("左转");
        command = "turnL";
    }

    if( Ps3.event.button_up.up || 
        Ps3.event.button_up.down || 
        Ps3.event.button_up.left ||
        Ps3.event.button_up.right ||
        Ps3.event.button_up.l1  ||
        Ps3.event.button_up.r1
        ) {
          Serial.println("donothing");
          command = "donothing";
        }

    //--- Digital cross/square/triangle/circle button events ---

    if( Ps3.event.button_down.square ) {  // 正方形, 右左, 复位
        Serial.println("复位");
        command = "home";
    }

    if( Ps3.event.button_down.circle ) {  // 圆形, 右右, 自定义动作
        Serial.println("moonwalkL");
        command = "moonwalkL";
    }
  
    if( Ps3.event.button_down.triangle ) {  // 三角形, 右上, 上下
        Serial.println("upDown");
        command = "upDown";
    }

    if( Ps3.event.button_down.cross ) {  // 交叉形, 右下, 退后
        Serial.println("frontBack");
        command = "frontBack";
    }

    // l1 左平移, r1 右平移
    if( Ps3.event.button_down.l1 ) {
      Serial.println("左平移");
      command = "driftL";
    }

    if( Ps3.event.button_down.r1 ) {
      Serial.println("右平移");
      command = "driftR";
    }


}

void onConnect() {
    Serial.println("Connected.");
}

void setup(void) {
 
  Serial.begin(9600);// 启动串口通讯

  Ps3.attach(notify);
  Ps3.attachOnConnect(onConnect);
  Ps3.begin(ssid);

  Serial.println("Ready.");

  delay(10);
  robot.init();

}

void loop() {

  if(!Ps3.isConnected())
        return;
  
  if (command == "home") {
    robot.home();
  } else if (command == "forward") {
    robot.forward(1, moveSpeed);
  }
  else if (command == "backward") {
    robot.backward(1, moveSpeed);
  }
  else if (command == "turnL") {
    robot.turnL(1, moveSpeed);
  }
  else if (command == "turnR") {
    robot.turnR(1, moveSpeed);
  } 
  else if (command == "moonwalkL") {
    robot.moonwalkL(1, moveSpeed);
  } 
  else if (command == "upDown") {
    robot.upDown(1, moveSpeed);
  } 
  else if (command == "frontBack") {
    robot.frontBack(1, moveSpeed);
  }
  else if (command == "driftL") {
    robot.driftL(1, moveSpeed);
  } 
  else if (command == "driftR") {
    robot.driftL(1, moveSpeed);
  } else {
    // robot.home();
    // nothing
    delay(10);
  }

  delay(10);
}    