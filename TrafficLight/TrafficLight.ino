#include <TM1637.h>

// ================= 引脚定义 =================
// 红绿灯引脚（按你的要求修改）
#define RED_LED 4
#define GRN_LED 5
#define YEL_LED 6

// 紧急中断引脚（必须是D2或D3）
#define EMERGENCY_PIN 2 

// 数码管引脚（为了避开红绿灯，移至D7和D8）
#define CLK 7
#define DIO 8
// ============================================

// 初始化数码管对象
TM1637 tm1637(CLK, DIO);

// 状态变量
volatile bool isEmergency = false; // 中断标志位
bool lastEmergencyState = false;   // 【新增】用来记录上一次的状态，防止串口疯狂刷屏
int currentState = 0;              // 0:绿灯 1:黄灯 2:红灯
int timeLeft = 10;                 // 倒计时剩余秒数
unsigned long lastMillis = 0;      // 上一次计时的记录时间

// 【修改处 1】中断服务函数：直接读取电平
void emergencyISR() {
  // 如果D2被接到GND（低电平），则进入紧急状态；拔开（高电平）则解除
  isEmergency = (digitalRead(EMERGENCY_PIN) == LOW);
}

void setup() {
  Serial.begin(9600);
  
  // 初始化LED引脚
  pinMode(RED_LED, OUTPUT);
  pinMode(YEL_LED, OUTPUT);
  pinMode(GRN_LED, OUTPUT);
  
  // 初始化中断引脚（开启内部上拉）
  pinMode(EMERGENCY_PIN, INPUT_PULLUP);
  // 【修改处 2】触发方式改为 CHANGE（电平改变就触发，既包括插上，也包括拔开）
  attachInterrupt(digitalPinToInterrupt(EMERGENCY_PIN), emergencyISR, CHANGE);

  // 初始化数码管
  tm1637.init();
  tm1637.set(5); // 保留你的亮度设置
  
  // 初始化状态为绿灯
  changeState(0);
}

void loop() {
  // 1. 处理紧急情况
  if (isEmergency) {
    // 紧急状态：全灭（保护单电阻）
    digitalWrite(RED_LED, LOW);
    digitalWrite(YEL_LED, LOW);
    digitalWrite(GRN_LED, LOW);
    
    // 数码管显示横杠
    int8_t dash[4] = {10, 10, 10, 10}; 
    tm1637.display(dash);
    
    // 【修改处 3】只在刚进入紧急状态时打印一次，防止刷屏
    if (lastEmergencyState == false) {
      Serial.println(">>> 警告：触发紧急控制！(导线已连接GND) <<<");
      lastEmergencyState = true;
    }
    
    return; // 紧急状态下跳过后面的正常逻辑
  } else {
    // 恢复正常状态的逻辑
    if (lastEmergencyState == true) {
      Serial.println(">>> 状态恢复：交通灯正常运行 <<<");
      lastEmergencyState = false;
    }
  }

  // 2. 交通灯非阻塞倒计时逻辑
  unsigned long currentMillis = millis();
  if (currentMillis - lastMillis >= 1000) { // 每过1秒
    lastMillis = currentMillis;
    
    if (timeLeft > 0) {
      timeLeft--;
      updateDisplay(timeLeft); // 刷新数码管
    } else {
      // 倒计时结束，切换到下一个状态
      currentState = (currentState + 1) % 3;
      changeState(currentState);
    }
  }
}

// 切换交通灯状态的函数
void changeState(int state) {
  // 先全部熄灭（保护单电阻）
  digitalWrite(RED_LED, LOW);
  digitalWrite(YEL_LED, LOW);
  digitalWrite(GRN_LED, LOW);
  
  switch(state) {
    case 0: // 绿灯
      digitalWrite(GRN_LED, HIGH);
      timeLeft = 10; // 绿灯10秒
      Serial.println("当前状态：绿灯行");
      break;
    case 1: // 黄灯
      digitalWrite(YEL_LED, HIGH);
      timeLeft = 3;  // 黄灯3秒
      Serial.println("当前状态：黄灯等");
      break;
    case 2: // 红灯
      digitalWrite(RED_LED, HIGH);
      timeLeft = 10; // 红灯10秒
      Serial.println("当前状态：红灯停");
      break;
  }
  updateDisplay(timeLeft);
}

// 数码管显示更新函数
void updateDisplay(int time) {
  int8_t digits[4];
  digits[0] = 0; // 第一位不亮或显示0
  digits[1] = 0; // 第二位不亮或显示0
  digits[2] = time / 10;   // 十位
  digits[3] = time % 10;   // 个位
  
  tm1637.display(digits);
}