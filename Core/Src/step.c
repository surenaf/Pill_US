#include "stm32f0xx_hal.h"
#include "stm32f0xx_hal_gpio.h"
#include "gpio.h"
#include "tim.h"
#include "usart.h"
#include "step.h"
#include "main.h"
#include "string.h"
#include "stdio.h"
#include "coordinates"
#include <math.h>


#define SRDATA_Port    	GPIOA
#define RCLK_Port   	GPIOA
#define SRCLK_Port     	GPIOA

#define reg_off		0xFF

uint8_t reg595;
extern char str[];

Stepper_t stepper[2];
extern volatile Position_t pos[];
extern Sys_flag Flag;

static inline void SRCLK_Pulse(void)
{
    HAL_GPIO_WritePin(SRCLK_Port, SRCLK_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(SRCLK_Port, SRCLK_Pin, GPIO_PIN_RESET);
}


void HC595_Write32(uint8_t data)
{
    // Send MSB first
    for (int i = 7; i >= 0; i--)
    {
        // Put data bit on SER
        HAL_GPIO_WritePin(
            SRDATA_Port,
            SRDATA_Pin,
            (data & (1 << i)) ? GPIO_PIN_SET : GPIO_PIN_RESET
        );

        // Shift it into the first 74HC595
        SRCLK_Pulse();
    }

    // Transfer shift register -> output register
    HAL_GPIO_WritePin(RCLK_Port, RCLK_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(RCLK_Port, RCLK_Pin, GPIO_PIN_RESET);
}

void Step_init(){
	reg595 = reg_off;
	HC595_Write32(reg595);
	tmc_init_all();
}

const uint8_t Mc[8]={0,8,4,12,2,10,6,14};

void StpMtr_Move(uint8_t Motor, bool DIR ,uint16_t speed, float Steps,uint8_t Micro,bool stop){

uint8_t CH = Motor<11 ? 0:1;
    if (stepper[CH].run) return;

uint32_t period = (1000000UL / (speed * 2UL)) - 1;		// Timer clock = 1 MHz
uint8_t SH;

	switch (Motor){
		case STEP1:		SH=1; break;
		case STEP2:		SH=3; break;
		case STEP3:		SH=4; break;
		case STEP4:		SH=7; break;
	}

    stepper[CH].stepx = 0;
    stepper[CH].remain = (int32_t)(Steps * 2 + 0.5);
    stepper[CH].motor = Motor;
    stepper[CH].run = 1;
    stepper[CH].stop = stop;

    reg595 |= 0x0F << (4*CH);
    reg595 &= ~(((DIR? 0x04:0x00)<< 3*CH) | (1 << SH));
    reg595 &= ~(0x41);
    HC595_Write32(reg595);

    sprintf((char*)str,"M%d" , stepper[CH].motor/2);
//    ReturnMsg(str);
//    Lcd(str,10,30,0);
    sprintf((char*)str,"uStp:%ld" , stepper[CH].remain/2);
//    ReturnMsg(str);
//	Lcd(str,10,10,1);
    switch (CH) {
        case 0:
					HAL_TIM_Base_Stop_IT(&htim6);
		            __HAL_TIM_SET_AUTORELOAD(&htim6,period);
					__HAL_TIM_SET_COUNTER(&htim6,0);
					HAL_TIM_Base_Start_IT(&htim6);
					break;
        case 1:
					HAL_TIM_Base_Stop_IT(&htim17);
		            __HAL_TIM_SET_AUTORELOAD(&htim17,period);
					__HAL_TIM_SET_COUNTER(&htim17,0);
					HAL_TIM_Base_Start_IT(&htim17);
					break;
    }
}


/* =========================================================
   STEP processing
   ========================================================= */
#define prx 	(1000000UL / (spdx * 2UL)) - 1

void Stepper_Toggle(uint8_t CH)
{

	GPIOB->ODR ^= (1UL<< stepper[CH].motor);
	stepper[CH].stepx++;
	if ( !CH && stepper[CH].stepx == 300 && stepper[CH].motor == 4 && Flag.ready ) {

			            __HAL_TIM_SET_AUTORELOAD(&htim6,prx);
		}

        if (--stepper[CH].remain == 0 || !stepper[CH].run){

            switch (CH)
            {
                case 0:
						HAL_TIM_Base_Stop_IT(&htim6);
						break;

                case 1:
						HAL_TIM_Base_Stop_IT(&htim17);
						break;
            }

            HAL_GPIO_WritePin(GPIOB, stepper[CH].motor, GPIO_PIN_RESET);
            Flag.moff=1;
            stepper[CH].run = 0;
//            sprintf((char*)str,"M%d Stops" , stepper[CH].motor);
//            Lcd(str,10,10,1);
        }
}

void Step_off(uint8_t mtr){
uint8_t SH;

if (!mtr) reg595 = reg_off;
	else {
			switch (mtr){
				case STEP1:		SH=1; break;
				case STEP2:		SH=3; break;
				case STEP3:		SH=4; break;
				case STEP4:		SH=7; break;
			}
			reg595 |= 1 << SH;
	}

	   HC595_Write32(reg595);
	   HAL_Delay(100);
}

void CalibStp(){

	pos[0].z1 = 1;
	pos[0].z2 = 1;
	HomePos();
	Flag.pos=0;
	GoBox(0);
	delay;
	Step_off(0);

}

void GoBox(uint8_t box){

	float a,b;
//
//	  pos[1].teta= teta_home - gmm[box] + acos((al*al + c[box]*c[box] - bl*bl) / (2 * c[box] * al)) * 180 /3.14;
//	  pos[1].phi= -phi_home -180.0 + acos((al*al - c[box]*c[box] + bl*bl) / (2 * al * bl)) * 180 /3.14;

	if (Flag.pos && box == 18) box++;

	pos[1].teta = teta[box];
	pos[1].phi = phi[box];

	if (!box) {

		  b = phi[17] * p_deg /25;
		  a = teta[17] * t_deg /25;
		  if (!Flag.pos){ a *=-1; b *=-1; Lcd("HomeR",40,10,1); }
			else 		  Lcd("HomeL",40,10,1);
	}

	else {
	b = (pos[1].phi - pos[0].phi) * p_deg /25  ;
	a = (pos[1].teta - pos[0].teta) * t_deg /25;
	}

//	sprintf((char*)str,"%d,%d" , (int)pos[1].phi*100,(int)pos[1].teta*100);
//	ReturnMsg(str);
//	Lcd(str,10,40,0);
	if (box <6 && box)  {
		GoPos(a,0);
		wait;
		GoPos(0,b);
		wait;
		}
	else if (box == 18 || (Flag.pos && !box)){
		GoPos(0,b);
		wait;
		GoPos(a,0);
		wait;
	}
		else
		{
			GoPos(a,b);
			wait;
		}
	delay;
	pos[0].teta = pos[1].teta;
	pos[0].phi = pos[1].phi;
// zero position recal
//	if (!box) {
//			StpMtr_Move(PHI_Motor,1,spd3/2,1000,4,1);
//			wait;
//	}

}

bool CheckSide(uint8_t box){
	if (!box) return Flag.pos;
	else if (box < 5 || (box < 13 && box > 8)) return 0;
	else return 1;
}

void GoPos(float teta,float phi){
//	sprintf((char*)str,"phi=%ld " , phi);
//	Lcd(str,10,0,1);
//
//	sprintf((char*)str,"teta=%ld " , teta);
//	Lcd(str,10,20,0);

bool d=1;
	if (teta < 0) {d=0; teta *=-1;}	else d=1;
	StpMtr_Move(TETA_Motor,d,spd3,teta+dt,2,1 );
	delay;
	delay;
	if (phi < 0) {d=1; phi *=-1;}	else d=0;
	StpMtr_Move(PHI_Motor,d,spd5,phi,2,1);
	wait;

}

//void Stir(int32_t teta,int32_t phi){
//
//	  	StpMtr_Move(PHI_Motor,1,spd4,phi,2,1);
//	  	wait;
//	  	StpMtr_Move(PHI_Motor,0,spd4,phi,2,1);
//	  	wait;
//	  	StpMtr_Move(PHI_Motor,0,spd4,phi,2,1);
//	  	wait;
//	  	StpMtr_Move(PHI_Motor,1,spd4,phi,2,1);
//	  	wait;
//	  	StpMtr_Move(TETA_Motor,1,spd4,teta,2,1 );
//	  	wait;
//	  	StpMtr_Move(TETA_Motor,0,spd4,teta,2,1);
//	  	wait;
//	  	StpMtr_Move(TETA_Motor,0,spd4,teta,2,1 );
//	  	wait;
//	  	StpMtr_Move(TETA_Motor,1,spd4,teta,2,1);
//	  	wait;
//}

void HomePos(){
	  Flag.ready=0;

	  Lcd("Z_Home",10,10,1);

	  StpMtr_Move(Z2_Motor,0,spd1,z2_0,1,1);			// (100482)
	  wait;

	  do{
		  StpMtr_Move(Z1_Motor,1,spd2,6000,1,1);		//18360 x 1 step
		  wait;
		  delay;
		  StpMtr_Move(Z1_Motor,0,spd2,1000,1,0);
		  wait;
		  delay;
		  StpMtr_Move(Z1_Motor,1,spd2,29600,1,1);
		  wait;
		  delay;

	  } while ((stepper[0].stepx)<1000);
		StpMtr_Move(Z1_Motor,0,spd2,z1_0+2000,1,1);
		wait;Step_off(Z1_Motor);
	  	StpMtr_Move(Z2_Motor,1,spd1,z2_1,1,1);
		wait;
		StpMtr_Move(Z2_Motor,0,spd1,z2_0,1,1);
		StpMtr_Move(Z1_Motor,1,spd2,2000,1,1);
		wait;
		Step_off(0);
		Lcd("Home",40,10,1);
		pos[0].z1= z1_0;
		pos[0].z2= z2_0;
//		sprintf((char*)str,"%d " , pos[0].z1);
//		Lcd(str,10,0,0);

		Flag.ready=1;
}

void GoZ1(int z,bool d){
	StpMtr_Move(Z1_Motor,d,spd2,z,1,1);
	wait;
	Step_off(Z1_Motor);
}

void GoZ2(int z,bool d){
	StpMtr_Move(Z2_Motor,d,spd2,z,1,1);
	wait;
	Step_off(Z2_Motor);
}

//void Z1Home(){
//	  Lcd("Z1_Home",10,10,1);
//	  Flag.ready=0;
//	  do{
//		  StpMtr_Move(Z1_Motor,1,spd2,14800-pos[0].z1,1,1);		//18360 x 1 step
//		  wait;
//		  delay;
//
//		  StpMtr_Move(Z1_Motor,0,spd2,500,1,0);
//		  wait;
//		  delay;
//		  StpMtr_Move(Z1_Motor,1,spd2,500,1,1);
//		  wait;
//		  delay;
//	  } while ((stepper[0].stepx)<1000);
//		StpMtr_Move(Z1_Motor,0,spd2,z1_0,1,1);
//		wait;
//		Lcd("Z1_Home_OK",10,10,1);
//		pos[0].z1= z1_0;
//  		sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
//  		Lcd(str,10,0,0);
//  		delay5;
//
//}

void Z2Home(){
	  Lcd("Z2_Home",10,10,1);

	  do {
	  StpMtr_Move(Z2_Motor,1,spd1,z2_1,1,1);			// (100482)
	  wait;
	  StpMtr_Move(Z2_Motor,0,spd1,200,1,0);
	  wait;
	  StpMtr_Move(Z2_Motor,1,spd1,210,1,1);			//	(36120)
	  wait;
	  } while((stepper[1].stepx)<150);
	  	StpMtr_Move(Z2_Motor,0,spd1,z2_0,1,1);
	  wait;
	  Step_off(Z2_Motor);
		Lcd("Z2Home",40,10,1);
		pos[0].z2= z2_0;
}

extern UART_HandleTypeDef huart2;

#define REG_GCONF       0x00
#define REG_IHOLD_IRUN  0x10
#define REG_TPOWERDOWN  0x11
#define REG_TSTEP       0x12
#define REG_TPWMTHRS    0x13
#define REG_TCOOLTHRS   0x14
#define REG_SGTHRS      0x40
#define REG_SG_RESULT   0x41
#define REG_COOLCONF    0x42
#define REG_CHOPCONF    0x6C
#define REG_PWMCONF     0x70

#define TMC_COUNT       4

static uint8_t tmc_crc(const uint8_t *d, uint8_t len)
{
    uint8_t crc = 0;
    for (uint8_t i = 0; i < len; i++) {
        uint8_t b = d[i];
        for (uint8_t j = 0; j < 8; j++) {
            if ((crc >> 7) ^ (b & 1)) crc = (crc << 1) ^ 0x07;
            else                      crc <<= 1;
            b >>= 1;
        }
    }
    return crc;
}

int tmc_write(uint8_t addr, uint8_t reg, uint32_t val)
{
    if (addr > 3) return -3;

    uint8_t tx[8], echo[8];
    tx[0] = 0x05;
    tx[1] = addr;
    tx[2] = reg | 0x80;
    tx[3] = val >> 24; tx[4] = val >> 16; tx[5] = val >> 8; tx[6] = val;
    tx[7] = tmc_crc(tx, 7);

    __HAL_UART_FLUSH_DRREGISTER(&huart2);
    HAL_UART_Transmit(&huart2, tx, 8, 10);
    HAL_UART_Receive(&huart2, echo, 8, 10);   // discard echo
    return 0;
}

int tmc_read(uint8_t addr, uint8_t reg, uint32_t *val)
{
    if (addr > 3) return -3;

    uint8_t tx[4], echo[4], rx[8];
    tx[0] = 0x05; tx[1] = addr; tx[2] = reg;
    tx[3] = tmc_crc(tx, 3);

    __HAL_UART_FLUSH_DRREGISTER(&huart2);
    HAL_UART_Transmit(&huart2, tx, 4, 10);
    HAL_UART_Receive(&huart2, echo, 4, 10);   // discard echo
    if (HAL_UART_Receive(&huart2, rx, 8, 20) != HAL_OK) return -1;
    if (rx[7] != tmc_crc(rx, 7)) return -2;

    *val = ((uint32_t)rx[3] << 24) | ((uint32_t)rx[4] << 16) |
           ((uint32_t)rx[5] << 8)  | rx[6];
    return 0;
}

uint16_t tmc_get_sg(uint8_t addr)
{
    uint32_t v = 0;
    if (tmc_read(addr, REG_SG_RESULT, &v) != 0) return 0xFFFF;
    return (uint16_t)(v & 0x3FF);
}

// microsteps: 256, 128, 64, 32, 16, 8, 4, 2, 1
int tmc_set_microsteps(uint8_t addr, uint16_t microsteps)
{
    uint8_t mres;
    switch (microsteps) {
        case 256: mres = 0; break;
        case 128: mres = 1; break;
        case 64:  mres = 2; break;
        case 32:  mres = 3; break;
        case 16:  mres = 4; break;
        case 8:   mres = 5; break;
        case 4:   mres = 6; break;
        case 2:   mres = 7; break;
        case 1:   mres = 8; break;
        default:  return -4;      // invalid value
    }

    uint32_t chop;
    int r = tmc_read(addr, REG_CHOPCONF, &chop);
    if (r != 0) return r;

    chop &= ~(0xFu << 24);        // clear MRES
    chop |= ((uint32_t)mres << 24);

    return tmc_write(addr, REG_CHOPCONF, chop);
}

typedef struct {
    uint8_t  ihold;       // 0..31
    uint8_t  irun;        // 0..31
    uint16_t microsteps;  // 256, 128, 64, 32, 16, 8, 4, 2, 1
    uint8_t  sgthrs;      // 0..255 (higher = more sensitive)
    uint32_t tcoolthrs;   // stall detection active when TSTEP <= this
} tmc_cfg_t;

static int tmc_mres(uint16_t microsteps, uint8_t *mres)
{
    switch (microsteps) {
        case 256: *mres = 0; return 0;
        case 128: *mres = 1; return 0;
        case 64:  *mres = 2; return 0;
        case 32:  *mres = 3; return 0;
        case 16:  *mres = 4; return 0;
        case 8:   *mres = 5; return 0;
        case 4:   *mres = 6; return 0;
        case 2:   *mres = 7; return 0;
        case 1:   *mres = 8; return 0;
        default:  return -4;   // invalid value
    }
}

int tmc_init(uint8_t addr, const tmc_cfg_t *cfg)
{
    uint8_t mres;
    if (tmc_mres(cfg->microsteps, &mres) != 0) return -4;

    // PDN_UART disabled, microstep resolution from register,
    // StealthChop on (StallGuard4 needs StealthChop)
    tmc_write(addr, REG_GCONF, 0x000000C0);

    tmc_write(addr, REG_IHOLD_IRUN,
              (6u << 16) | ((uint32_t)cfg->irun << 8) | cfg->ihold);
    tmc_write(addr, REG_TPOWERDOWN, 20);

    // CHOPCONF: TOFF=3, HSTRT=5, interpolation on (bit 28), MRES from config
    uint32_t chopconf = 0x10000053u | ((uint32_t)mres << 24);
    tmc_write(addr, REG_CHOPCONF, chopconf);

    tmc_write(addr, REG_PWMCONF, 0xC10D0024);
    tmc_write(addr, REG_TPWMTHRS, 0);

    // StallGuard
    tmc_write(addr, REG_COOLCONF, 0);
    tmc_write(addr, REG_TCOOLTHRS, cfg->tcoolthrs);
    tmc_write(addr, REG_SGTHRS, cfg->sgthrs);
    return 0;
}

static const tmc_cfg_t cfg[TMC_COUNT] = {
    { .ihold = 8, .irun = 16, .microsteps = 16, .sgthrs = 40, .tcoolthrs = 300 },
    { .ihold = 8, .irun = 16, .microsteps = 16, .sgthrs = 70, .tcoolthrs = 300 },
    { .ihold = 8, .irun = 20, .microsteps = 16, .sgthrs = 90, .tcoolthrs = 300 },
    { .ihold = 8, .irun = 16, .microsteps = 16, .sgthrs = 80, .tcoolthrs = 300 },
};

int tmc_init_all(void)
{
    int err = 0;
    for (uint8_t a = 0; a < TMC_COUNT; a++) {
        int r = tmc_init(a, &cfg[a]);
        if (r != 0) err = r;
    }
    return err;
}

int tmc_stallguard_off(uint8_t addr)
{
    int r = tmc_write(addr, REG_TCOOLTHRS, 0);
    if (r != 0) return r;
    return tmc_write(addr, REG_SGTHRS, 0);
}

// Re-enable later with the values from your config
int tmc_stallguard_on(uint8_t addr, const tmc_cfg_t *cfg)
{
    int r = tmc_write(addr, REG_TCOOLTHRS, cfg->tcoolthrs);
    if (r != 0) return r;
    return tmc_write(addr, REG_SGTHRS, cfg->sgthrs);
}
