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


#define SRDATA_Port    	GPIOF
#define RCLK_Port   	GPIOF
#define SRCLK_Port     	GPIOA

#define reg_off		0x28282828

uint32_t reg595;
extern char str[];

Stepper_t stepper[2];
extern volatile Position_t pos[];
extern Sys_flag Flag;

static inline void SRCLK_Pulse(void)
{
    HAL_GPIO_WritePin(SRCLK_Port, SRCLK_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(SRCLK_Port, SRCLK_Pin, GPIO_PIN_RESET);
}


void HC595_Write32(uint32_t data)
{
    // Send MSB first
    for (int i = 31; i >= 0; i--)
    {
        // Put data bit on SER
        HAL_GPIO_WritePin(
            SRDATA_Port,
            SRDATA_Pin,
            (data & (1UL << i)) ? GPIO_PIN_SET : GPIO_PIN_RESET
        );

        // Shift it into the first 74HC595
        SRCLK_Pulse();
    }

    // Transfer shift register -> output register
    HAL_GPIO_WritePin(RCLK_Port, RCLK_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(RCLK_Port, RCLK_Pin, GPIO_PIN_RESET);
}

void Stp_init(){
	reg595 = reg_off;
	HC595_Write32(reg595);
}

const uint8_t Mc[8]={0,8,4,12,2,10,6,14};

void StpMtr_Move(uint8_t Motor, bool DIR ,uint16_t speed, float Steps,uint8_t Micro,bool stop){
    if (Motor == 0 || Motor > 16 || !Steps)
        return;
uint8_t CH = Motor<8 ? 0:1;
    if (stepper[CH].run) return;

    if (Motor == STEP2 || Motor == STEP4) DIR = !DIR;
	switch (Motor){

	}

uint32_t period = (1000000UL / (speed * 2UL)) - 1;		// Timer clock = 1 MHz
uint8_t SH;

	switch (Motor){
		case STEP1:		SH=0; break;
		case STEP2:		SH=8; break;
		case STEP3:		SH=16; break;
		case STEP4:		SH=24; break;
	}

    stepper[CH].stepx = 0;
    stepper[CH].remain = (int32_t)(Steps * 2 + 0.5);
    stepper[CH].motor = Motor;
    stepper[CH].run = 1;
    stepper[CH].stop = stop;

    reg595 &= ~(0xEEULL << SH);
    reg595 |= (0x80 | (DIR * 0x40ULL) | Mc[Micro]) << SH;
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

	GPIOA->ODR ^= stepper[CH].motor;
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

            HAL_GPIO_WritePin(GPIOA, stepper[CH].motor, GPIO_PIN_RESET);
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
				case STEP1:		SH=0; break;
				case STEP2:		SH=8; break;
				case STEP3:		SH=16; break;
				case STEP4:		SH=24; break;
			}
			reg595 &= ~(0x80ULL << SH);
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


