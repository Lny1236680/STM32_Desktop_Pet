/*在这里定义所有的变量，并允许外部引用*/
#include "stm32f10x.h"                  // Device header
#include "Variable.h"


/*动作相关*/
uint16_t PAnumbers=Chongfunumber;//动作重复次数
uint16_t TiaoTurn=0;             //向前跳
uint16_t TiaoTurn2=0;            //向后跳
uint16_t Action_Mode=2;   /* action mode */
volatile uint16_t Action_CmdSeq=0; /* command sequence: ++ on every new action command */
uint16_t SpeedDelay=200;  //运动速度
uint16_t SwingDelay=6;    //摇摆速度
uint16_t Face_Mode=5;     //表情切换，上电是两个眼睛表情
uint8_t WeiBa_Bit=0;      //摇尾巴判断
uint8_t WeiBa_Value=90;   //摇尾巴的compare值
int8_t WeiBa_Dir=1;       //摇尾巴方向判断
uint16_t Sustainedmove=0; //持续运动
uint16_t RxData_Voice=0;        //语音串口接收数据变量
uint16_t RxData_Blue=0;   //蓝牙串口接收数据变量

/*WiFi AI对话相关*/
uint8_t AI_Mode=0;               //AI对话模式: 0=关闭, 1=AI对话中
uint8_t AI_ResponseReady=0;      //有新AI回复标志
char AI_TextBuf[128]={0};        //AI回复文本缓冲区
volatile uint16_t AI_Timeout=0;           //AI超时计数 (20ms/tick, 500=10秒)
uint8_t AI_FacePick=0;           //AI回复时的随机表情选择 (0~4)


/*呼吸灯相关*/
uint16_t Time;            //呼吸灯间隔时间
uint16_t HuXi;            //呼吸灯输出脉冲数
uint16_t PanDuan=1;       //呼吸灯模式
uint16_t Wait=0;          //间隔时间
uint16_t AllLed=1;        //开启灯光
uint16_t BreatheLed=0;    //开启呼吸灯

/*测电量相关*/
float Battery_Value=0;
uint16_t temp;            //每200ms测得的当前电量
uint16_t temp1=0;         //每20ms测得的当前电量
uint16_t CurBattery;      //当前电量
uint8_t Battery_num=0;    //获取电量滤波系数
uint8_t Battery_Bit=1;
