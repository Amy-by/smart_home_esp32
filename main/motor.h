#ifndef __MOTOR_H_
#define __MOTOR_H_

/* A相 */
#define LA_GPIO_PIN     12
/* B相 */
#define LB_GPIO_PIN     13
/* C相 */
#define LC_GPIO_PIN     14
/* D相 */
#define LD_GPIO_PIN     27
#define RESET    0 
#define SET      1

 int LA,LB,LC,LD;

/* 私有类型定义------------------------------------------------- */
typedef enum _PIN_BIT
{
    PLA = 0x01,
    PLB = 0x02,
    PLC = 0x04,
    PLD = 0x08,
} Pin_Bit;

/* 私有变量定义------------------------------------- */
static uint8_t steps[8] = {0x01, 0x03, 0x02, 0x6, 0x04, 0x0c, 0x08, 0x09};
void Motor_Init(void);
void Step_Motor_CW(uint32_t nus);
void Step_Motor_CCW(uint32_t nus);
void curtain_close(void);
void curtain_open(void);
#endif