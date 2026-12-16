/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include "fonts.h"
#include "string.h"
#include "stdio.h"
#include "step.h"
#include "ws2812b.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
//#define zeropos 	45
#define PT			1050 //900
#define PT0			804
#define PT1			1250
#define _ver		"3.01"
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
Sys_flag Flag;
char str[20];
uint8_t tx_buff[20],rx_buff[20],rx_data,task[20];
uint16_t Pressure;
extern volatile uint8_t ws2812_busy;
extern Stepper_t stepper[];
volatile Position_t pos[2];
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC_Init();
  MX_I2C1_Init();
  MX_TIM1_Init();
  MX_TIM14_Init();
  MX_USART1_UART_Init();
  MX_TIM3_Init();
  MX_TIM2_Init();
  MX_TIM16_Init();
  MX_TIM6_Init();
  MX_TIM17_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  SSD1306_Init();
  HAL_UART_Receive_IT(&huart1, &rx_data, 1);
  memset(rx_buff, 0, 20);
  memset(tx_buff, 0, 20);
  HAL_UART_Transmit(&huart1, tx_buff, strlen((char*)tx_buff), 1000);
  HAL_Delay(200);
  sprintf((char*)str,"Ver %s" , _ver);
  Lcd(str,10,10,1);
  ReturnMsg(str);
  HAL_Delay(500);
  Lcd("Ready", 10, 30, 1);

  Step_init();
  if (!HAL_GPIO_ReadPin (K1_GPIO_Port, K1_Pin)){
		pos[0].z1= z1_0;
		pos[0].z2= z2_0;
		Lcd("DebugMode",10,10,1);
		ReturnMsg("DebugMode");
		HAL_Delay(2000);
		Flag.ready=1;
  }
  else{

	  WS2812_Init();

	  WS2812_Fill(0,0,128);
//    CalibStp();
//	DimLed(10,100, 200);
	  Unlock();
	  Vac(30);
	  WS2812_Fill(128,0,0);
	  while (PillTrap(PT));
	  Vac(0);
	  WS2812_Clear();

	  Vibr(15); HAL_Delay(1000); Vibr(0);
	  Vibr(-15);HAL_Delay(1000); Vibr(0);
//	  Tray(15);delay5;Tray(0);
//	  Tray(-15);delay5;Tray(0);
  	  }
  	Flag.pos=0;
//  	GoBox(0);
  	delay;
//  	GoBox(18);
  	Step_off(0);
//  	delay;
//  	Flag.pos=1;
//  	GoBox(0);
//  	delay;
//  	GoBox(18);
  	UART_FlushAndStart();
    HAL_Delay(500);
  	Lcd("WFStatus",10,10,1);
  	ReturnMsg("READY\r\n");

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  if (Flag.rxtask){
		  Flag.rxtask=0;
		  if (!strncmp((char*)task,"ADD_MEDICATION(",15)) {
			  if (LoadBox(atoi((char*)task+15)) == 1){
			  ReturnMsg("SUCCESS\r\n");
			  }
			  else ReturnMsg("ERROR\r\n");
		  }

		  else if (!strncmp((char*)task,"REMOVE_MEDICATION(",18)) {
			  if (UnloadBox(atoi((char*)task+18)) == 1){
			  ReturnMsg("SUCCESS\r\n");
			  }
			  else ReturnMsg("ERROR\r\n");
		  }

		  else if (!strncmp((char*)task,"GoBox(",6)) {
			  int bx = atoi((char*)task+6);
			  if (Flag.pos != CheckSide(bx) && bx != 18) Flag.pos ^= 1;
//			  GoBox(0);
			  if (Flag.pos) GoBox(8);
			  	  else GoBox(1);
			  GoBox(bx);
			  Step_off(0);
			  ReturnMsg("SUCCESS\r\n");
		  }

		  else if (!strncmp((char*)task,"DISPENSE(",9)) {
			  if (TakePill(atoi((char*)task+9)) >0){
				  ReturnMsg("SUCCESS\r\n");
			  }
			  else {
				  ReturnMsg("ERROR\r\n");
			  }
		  }

		  else if (!strncmp((char*)task,"TAKE_CUP()",10)) {
			  LedBar_on(100);
			  ReturnMsg("SUCCESS\r\n");
		  }

		  else if (!strncmp((char*)task,"VIBR(",5)) {
			  Vibr(atoi((char*)task+5));
			  ReturnMsg("SUCCESS\r\n");
		  }

		  else if (!strncmp((char*)task,"VAC(",4)) {
			  Vac(atoi((char*)task+4));
				  ReturnMsg("SUCCESS\r\n");
			  }

		  else if (!strncmp((char*)task,"TRAY(",5)) {
			  Tray(atoi((char*)task+5));
			  delay5;
			  Tray(0);
				  ReturnMsg("SUCCESS\r\n");
			  }

		  else if (!strncmp((char*)task,"G(",2)) {
				int a,b;
				float af,bf;
				if (sscanf((char*)task, "G(%d,%d)", &a, &b) == 2){
						sprintf((char*)str,"t=%d\np=%d" , a,b);
						Lcd(str,10,20,1);
						af=(float)a * t_deg / 2.5;
					//	if (a<0) a+=100; else a-=100;
						bf=(float)b * p_deg / 2.5;
						GoPos(af,bf);
						Step_off(0);
						ReturnMsg("SUCCESS\r\n");
				}

				else ReturnMsg("ERROR\r\n");
		  }
		  else if (!strncmp((char*)task,"Z1(",3)) {
				int a,b;
				if (sscanf((char*)task, "Z1(%d,%d)", &a, &b) == 2){
						StpMtr_Move(Z1_Motor,b,spd2,a,1,1);
						while (stepper[0].run){
							sprintf((char*)str,"sg=%d", tmc_get_sg(0));
							Lcd(str,10,20,1);
							delay;}

						Step_off(Z1_Motor);
						ReturnMsg("SUCCESS\r\n");
				}

				else ReturnMsg("ERROR\r\n");
		  }
		  else if (!strncmp((char*)task,"Z2(",3)) {
				int a,b;
				if (sscanf((char*)task, "Z2(%d,%d)", &a, &b) == 2){
						sprintf((char*)str,"s=%d,d=%d" , a,b);
						Lcd(str,10,20,1);
						GoZ2(a,(bool)b);
						ReturnMsg("SUCCESS\r\n");
				}

				else ReturnMsg("ERROR\r\n");
		  }
		  else if (!strncmp((char*)task,"CUP_TAKEN()",7)) {
			  LedBar_off();
			  ReturnMsg("SUCCESS\r\n");
		  }

		  else if (!strncmp((char*)task,"ZH()",4)) {
			  	  	  HomePos();
		 			  ReturnMsg("SUCCESS\r\n");
		 		  }

		  else if (!strncmp((char*)task,"DimLed",6)) {
			  DimLed(20,70,5);
		  }

		  else if (!strncmp((char*)task,"LedBar_off",10)) {
			  LedBar_off();
			  ReturnMsg("LEDBAROFF_OK");
		  }

		  else if (!strncmp((char*)task,"Start",5)) {
			  Flag.start = 1;
			  ReturnMsg("START_OK");
		  }

		  else if (!strncmp((char*)task,"UNLOCK()",6)) {
			  Unlock();
			  ReturnMsg("SUCCESS\r\n");
		  }

		  else if (!strncmp((char*)task,"LOCK()",4)) {
			  Lock();
			  ReturnMsg("SUCCESS\r\n");
		  }
		  else if (!strncmp((char*)task,"FDS()",5)) {
			  CalibStp();
			  ReturnMsg("RESET_OK");
		  }

		  else if (!strncmp((char*)task,"STATUS()",8)) {
			  if (Flag.ready) ReturnMsg("READY\r\n");
			  Lcd("READY",40,10,1);
		  }

		  else ReturnMsg("NRC\r\n");

	  }

  }

  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_HSI14
                              |RCC_OSCILLATORTYPE_HSI48;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.HSI14State = RCC_HSI14_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.HSI14CalibrationValue = 16;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI48;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1|RCC_PERIPHCLK_USART2
                              |RCC_PERIPHCLK_I2C1;
  PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_PCLK1;
  PeriphClkInit.Usart2ClockSelection = RCC_USART2CLKSOURCE_PCLK1;
  PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_HSI;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void Lcd(const char* prompt,uint8_t x, uint8_t y, bool c){
	  if (c) SSD1306_Clear();
	  SSD1306_GotoXY (x,y); // goto 10, 10
	  sprintf(str,prompt);
	  SSD1306_Puts (str, &Font_11x18, 1);
	  SSD1306_UpdateScreen();

}


#define prsd	(1000000UL / (spd2 * 2UL)) - 1

int8_t TakePill(uint8_t box){
	return 1;
}

/*
	uint32_t zx = (box <9)? z1_1:z1_2;
	int8_t i=0,j=0;
	bool vc=0;
	sprintf((char*)str,"Take %d " , box);
	Lcd(str,10,0,1);
	pos[0].z1=0;

	if (Flag.pos != CheckSide(box) ) Flag.pos ^= 1;
	GoBox(0);
	if (Flag.pos) GoBox(8);
	  else GoBox(1);
//	if (box == 16) GoBox(15);
	GoBox(box);
	Step_off(0);
	Flag.ready = 0;
	do	  {
//		  		sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
//		  		Lcd(str,10,0,0);
//		  		delay5;
		  	  StpMtr_Move(Z1_Motor,0,spd1,zx-pos[0].z1,1,1);
			  while ((!PillTrap(PT)||!vc) && stepper[0].run){
				  if (!vc && (pos[0].z1 + stepper[0].stepx/2) > 5000 ) {
						  Vac(1);
						  vc=1;
//						  Flag.ready=0;
						  __HAL_TIM_SET_AUTORELOAD(&htim6,prsd*2);
						  delay;
				  	  }
			  }
//			  Flag.ready=1;
			  stepper[0].run = 0;
			  Step_off(Z1_Motor);
			  i++;
			  pos[0].z1 += stepper[0].stepx/2;
			  delay;
//			  		sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
//			  		Lcd(str,10,0,0);
//			  		delay5;

			  if (PillTrap(PT)) {
				  StpMtr_Move(Z1_Motor,1,spd1,(pos[0].z1),1,0);
				  while (stepper[0].run && PillTrap(PT)) delay;
				  stepper[0].run = 0;
				  Step_off(Z1_Motor);
				  pos[0].z1 -= stepper[0].stepx/2;

				  if (PillTrap(PT) && !pos[0].z1){
					  if (Flag.pos) GoBox(8);
						else  GoBox(1);
					  delay;
					  GoBox(18);
					  Step_off(0);
					  StpMtr_Move(Z1_Motor,0,spd1,5000,1,1);
					  while (stepper[0].run){
						  if (vc && (pos[0].z1 + stepper[0].stepx/2) > 2000 ) {
							  Vac(0);
							  vc=0;}
						  delay;}
					  Step_off(Z1_Motor);

					  sprintf((char*)str,"Done %d try" , i);
					  Lcd(str,10,10,1);
					  i=5;

					  HAL_Delay(8000);

					  StpMtr_Move(Z1_Motor,1,spd1,5000,1,1);
					  wait;
					  Step_off(Z1_Motor);
				  }
					  else if (++j < 3){
						  Vac(0);vc=0;
						  delay;
						  Lcd("Pill Droped",10,10,1);
						  if (i>1) i--;
						  if (pos[0].z1 > 2000) {
							  StpMtr_Move(Z1_Motor,1,spd1,2000,1,0);
							  wait;
							  Step_off(Z1_Motor);
							  pos[0].z1 -= stepper[0].stepx/2;
							  delay;
						  }
					  }
			  }
			  else {
				  sprintf((char*)str,"Fail %d" , i);
				  Lcd(str,10,10,1);
				  Vac(0);
				  vc=0;
				  int an;

			  	  StpMtr_Move(Z1_Motor,1,spd1,4000,1,0);
			  	  wait;
			  	  Step_off(Z1_Motor);
			  	  pos[0].z1 -= (stepper[0].stepx)/2;
//						sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
//						Lcd(str,10,0,0);
//						delay5;

			  //pos[0].z1 = z1_0;
				  switch (i) {
				  case 1:
					  	  	  an=150;
				  	  	  	  break;
				  case 2:
					  	  	  an=-300;
	  	  	  	  	  	  	  break;
				  case 3:
					  	  	  an=150;
	  	  	  	  	  	  	  break;
				  case 4:
					  	  	  an=0;
	  	  	  	  	  	  	  break;
				  }
				  GoPos(an,0);
				  wait;
				  Step_off(0);
				  pos[0].teta += an * 3;

//				  pos[0].z1 -= (stepper[0].stepx)/2;
				  //pos[0].z1=0;
//				  delay5;
			  }

	  } while ((i<4) && i);
	if (pos[0].z1) {
		StpMtr_Move(Z1_Motor,1,spd1,pos[0].z1,1,0);
		wait;
		pos[0].z1 -= (stepper[0].stepx)/2;
		Step_off(Z1_Motor);
		  if (Flag.pos) GoBox(8);
			  else GoBox(1);
		  GoBox(18);
	}
	Step_off(0);

		return i==5? 1:0;
}
*/
const int32_t zx[2][4]={{5100,-11000,9000,-3100},{8950,-12000,7000,-3950}};

int8_t LoadBox(uint16_t box){
	return 1;
}
/*
bool d , s = (bool)(box / 9) ;
int8_t result=0;

	sprintf((char*)str,"Load %d " , box);
	Lcd(str,10,0,1);

//	GoBox(0);
	GoBox(18);
	Step_off(TETA_Motor);
	StpMtr_Move(Z2_Motor,0,spd1,z2_1,1,0);
	wait;
	delay;
	Step_off(PHI_Motor);

	pos[0].z2 += z2_1;
	int i=0;
	d = zx[s][i]<0? 1:0;
	StpMtr_Move(Z1_Motor,d,spd1,abs(zx[s][i++]),1,1);

	while (stepper[0].run){
	  if (stepper[0].remain < 1500  && Flag.ready ) {
			  __HAL_TIM_SET_AUTORELOAD(&htim6,prsd);
			  Flag.ready=0;
		  }
	  }
	  Step_off(Z1_Motor);
//		sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
//		Lcd(str,10,0,0);
//		delay5;
	  Flag.ready=1;
	  pos[0].z1 += (stepper[0].stepx)/2;
	  Vac(1);
//	  HAL_Delay(5000);
	  delay;
	  uint32_t previous_tick = HAL_GetTick();
	  while (!PillTrap(PT1) && HAL_GetTick() - previous_tick < 5000){delay;}
	  HAL_Delay(1000);
//		sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
//		Lcd(str,10,0,0);
//		delay5;
	  d = zx[s][i]<0? 1:0;
	  StpMtr_Move(Z1_Motor,d,spd1,abs(zx[s][i]),1,1);
	  wait;
	  Step_off(0);
	  pos[0].z1 +=zx[s][i++];
//		sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
//		Lcd(str,10,0,0);
//		delay5;
//	  GoBox(0);
//	  delay;
	  if (PillTrap(PT1)){
//	  if (1){
		if (Flag.pos != CheckSide(box))  { Flag.pos ^= 1; GoBox(0);}
		if (Flag.pos) GoBox(8);
			else GoBox(1);
//		  	  else GoBox(0);
		  GoBox(box);
		  delay;
		  Step_off(0);
		  d = zx[s][i]<0? 1:0;
		  StpMtr_Move(Z1_Motor,d,spd1,abs(zx[s][i]),1,1);
		  while (stepper[0].run){if (stepper[0].remain < 3000) Vac(0);  }
		  Step_off(Z1_Motor);
		  pos[0].z1 +=zx[s][i++];
	//		sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
	//		Lcd(str,10,0,0);
	//		delay5;
	//	  Vac(0);
	//	  delay5;
		  Z2Home();
		  d = zx[s][i]<0? 1:0;
		  StpMtr_Move(Z1_Motor,d,spd1,abs(zx[s][i]),1,1);
		  pos[0].z1 +=zx[s][i];
		  wait;
		  Step_off(Z1_Motor);
	//		sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
	//		Lcd(str,10,0,0);
	//		delay5;
//		  if (box == 16) GoBox(15);
//		  Flag.pos=0;
//		  GoBox(0);
		if (Flag.pos) GoBox(8);
			else GoBox(1);
		  GoBox(18);
		  Step_off(0);
		  result = 1;
	  }
		else {
			  Vac(0);
			  Lcd("ERROR",10,10,1);
			  HomePos();
			}
	return result;
}
*/

const int32_t zc[2][4]={{4250,-10000,10200,-4450},{4150,-7000,11000,-8150}};

int8_t UnloadBox(uint16_t box){
	return 1;
}
/*

bool d , s = (bool)(box / 9) ;
int8_t result = 0;
		sprintf((char*)str,"UnLoad %d " , box);
		Lcd(str,10,0,1);

		  if (Flag.pos != CheckSide(box) )  { Flag.pos ^= 1; GoBox(0);}
		  if (Flag.pos) GoBox(8);
		  	  else GoBox(1);
		  GoBox(box);
		  Step_off(TETA_Motor);
		  StpMtr_Move(Z2_Motor,0,spd1,z2_1,1,0);
		  wait;
		  pos[0].z2 += z2_1;
		  Step_off(PHI_Motor);
		  delay;
//			sprintf((char*)str,"Z2(%ld) " , pos[0].z2);
//			Lcd(str,10,0,0);
//			delay5;
		  int i=0;
		  d = zx[s][i]<0? 1:0;
	  	  StpMtr_Move(Z1_Motor,d,spd1,abs(zc[s][i++]),1,1);
		  while (stepper[0].run){
			  if (stepper[0].remain < 1500 && Flag.ready) {
					  __HAL_TIM_SET_AUTORELOAD(&htim6,prsd);
					  Flag.ready=0;
			  	  }
		  }
		  stepper[0].run = 0;
		  Flag.ready=1;
		  pos[0].z1 += stepper[0].stepx/2;
		  Step_off(Z1_Motor);
		  Vac(1);
//			sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
//			Lcd(str,10,0,0);
//			delay5;
//		    HAL_Delay(5000);
		  delay;
		  uint32_t previous_tick = HAL_GetTick();
		  while (!PillTrap(PT1) && (HAL_GetTick() - previous_tick < 5000)){delay;}
		  HAL_Delay(1000);
//			sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
//			Lcd(str,10,0,0);
//			delay5;
		  d = zx[s][i]<0? 1:0;
		  StpMtr_Move(Z1_Motor,d,spd1,abs(zc[s][i]),1,1);
		  wait;
		  pos[0].z1 +=zx[s][i++];
		  Step_off(0);
//			sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
//			Lcd(str,10,0,0);
//			delay5;
//		  GoBox(0);
//		  delay;
		  if (PillTrap(PT1)){
//		  if(1){
			  if (Flag.pos) GoBox(8);
				else GoBox(1);
			  GoBox(18);
			  delay;
			  Step_off(0);
			  d = zx[s][i]<0? 1:0;
			  StpMtr_Move(Z1_Motor,d,spd1,abs(zc[s][i]),1,1);
			  wait;
			  pos[0].z1 +=zx[s][i++];
			  Step_off(Z1_Motor);
//				sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
//				Lcd(str,10,0,0);
//				delay5;
			  Vac(0);
			  delay5;
			  Z2Home();
			  d = zx[s][i]<0? 1:0;
			  StpMtr_Move(Z1_Motor,d,spd1,abs(zc[s][i]),1,1);
			  pos[0].z1 +=zx[s][i];
			  wait;
			  Step_off(Z1_Motor);
//					sprintf((char*)str,"Z1(%ld) " , pos[0].z1);
//					Lcd(str,10,0,0);
//					delay5;
//			  GoBox(0);
			  result = 1;
			  }
				else {
					  Vac(0);
					  Lcd("ERROR",10,10,1);
					  HomePos();
					  GoBox(0);
					  if (Flag.pos) GoBox(8);
						  else GoBox(1);
					  GoBox(18);
					  Step_off(0);
					}

		return result;
	}

*/

void LedBar_on(uint8_t prs){
	if (prs <= 100) TIM3 ->CCR1 = 600*prs-1 ;
		else TIM3 ->CCR1 = 60000-1;
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
}

void LedBar_off(){

	HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
	HAL_GPIO_WritePin(LED_BAR_GPIO_Port, LED_BAR_Pin, GPIO_PIN_RESET);

}

void DimLed(uint8_t k, uint8_t j, uint16_t d){
uint8_t i,q=1;
	Flag.done=0;
	if (j<k) {i=j;j=k;k=i;}
	do{

		for (i=k; i<j && q; i++){
			q = HAL_GPIO_ReadPin(K1_GPIO_Port, K1_Pin) & !Flag.done ;
			LedBar_on(i);
			HAL_Delay(d);
		}
		HAL_Delay(d*10*q);
		for (i=j; i>k && q; i--){
			q  = HAL_GPIO_ReadPin(K1_GPIO_Port, K1_Pin) & !Flag.done;
			LedBar_on(i);
			HAL_Delay(d);
		}
		HAL_Delay(d*10*q);

	} while(q++<10);
	LedBar_off();
	Lcd("Ok", 10, 10, 1);
}

void Vac(uint8_t val){
	if (!val) {
		HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_2);
		HAL_GPIO_WritePin(VACUME_GPIO_Port, VACUME_Pin, GPIO_PIN_RESET);

	}

	else {
		if (val <= 100) TIM3 ->CCR2 = 600*val-1 ;
		else TIM3 ->CCR2 = 60000-1;
		HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
	}
}

void Vibr(int8_t val){
	if (!val) {
		HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);
		HAL_GPIO_WritePin(VIBR_GPIO_Port, VACUME_Pin, GPIO_PIN_RESET);
		HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_2);
		HAL_GPIO_WritePin(VIBRN_GPIO_Port, VACUME_Pin, GPIO_PIN_RESET);
	}

	else if (val<0) { val *=-1;
		if (val <= 100) TIM2 ->CCR1 = 600*val-1 ;
			else TIM2 ->CCR1 = 60000-1;
		HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
		HAL_GPIO_WritePin(VIBRN_GPIO_Port, VACUME_Pin, GPIO_PIN_RESET);
	}
	else  {
		if (val <= 100) TIM2 ->CCR2 = 600*val-1 ;
			else TIM2 ->CCR1 = 60000-1;
		HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
		HAL_GPIO_WritePin(VIBR_GPIO_Port, VACUME_Pin, GPIO_PIN_RESET);
	}

}

void Tray(int8_t val){
	if (!val) {
		HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_4);
		HAL_GPIO_WritePin(ROT_GPIO_Port, ROT_Pin, GPIO_PIN_RESET);
		HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_3);
		HAL_GPIO_WritePin(ROTN_GPIO_Port, ROTN_Pin, GPIO_PIN_RESET);
	}

	else if (val<0) { val *=-1;
		if (val <= 100) TIM1 ->CCR3 = 600*val-1 ;
			else TIM2 ->CCR3 = 60000-1;
		HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);
		HAL_GPIO_WritePin(ROT_GPIO_Port, ROT_Pin, GPIO_PIN_RESET);
	}
	else  {
		if (val <= 100) TIM1 ->CCR4 = 600*val-1 ;
			else TIM2 ->CCR4 = 60000-1;
		HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4);
		HAL_GPIO_WritePin(ROTN_GPIO_Port, ROTN_Pin, GPIO_PIN_RESET);
	}

}


void Unlock(){

	HAL_GPIO_WritePin(UNLOCK_GPIO_Port, UNLOCK_Pin, GPIO_PIN_SET);
	HAL_Delay(5000);
	HAL_GPIO_WritePin(UNLOCK_GPIO_Port, UNLOCK_Pin, GPIO_PIN_RESET);

}

void Lock(){

	HAL_GPIO_WritePin(UNLOCK_GPIO_Port, UNLOCK_Pin, GPIO_PIN_SET);
	HAL_Delay(500);
	HAL_GPIO_WritePin(UNLOCK_GPIO_Port, UNLOCK_Pin, GPIO_PIN_RESET);

}

bool PillTrap(uint16_t p){

	  HAL_ADC_Start(&hadc);
	  HAL_ADC_PollForConversion(&hadc, 10);
	  Pressure = HAL_ADC_GetValue(&hadc);
	  sprintf((char*)str,"%u", Pressure);
	  Lcd(str,1,30,1);
	  if (Pressure < p) return 1;
	   else return 0;
}

void ReturnMsg(char* str){
	  sprintf((char*)tx_buff,"%s\n",str);
	  HAL_UART_Transmit(&huart1, tx_buff, strlen((char*)tx_buff), 1000);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin){
static uint8_t x0=0,x1=0;
  if(GPIO_Pin == DIAG2_Pin)
	  if(stepper[1].run && (++x1 > 2) && (stepper[1].stepx > 200)  && stepper[1].stop){
	  stepper[1].run = 0;
	  x1=0;
//	  sprintf((char*)str,"stps=%lu", stepper[1].stepx/2);
//	  Lcd(str,1,30,1);
  }
  if(GPIO_Pin == DIAG1_Pin)
	  if(stepper[0].run && (++x0 > 2) && (stepper[0].stepx > 200) && stepper[0].stop){
	  stepper[0].run = 0;
	  x0 = 0;
//	  sprintf((char*)str,"stps=%lu", stepper[0].stepx/2);
//	  Lcd(str,1,40,1);
  }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{

    if (htim == &htim2)
    {

    }

    if (htim == &htim6){
        Stepper_Toggle(0);
    }

    else if (htim == &htim17){
        Stepper_Toggle(1);
    }

}
uint8_t count=0;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	rx_buff[count++] = rx_data; // every time when interrput is happen, received 1 byte of data
	if(rx_data == '\n') //when enter is pressed go to this condition
		{
//		 HAL_UART_Transmit(huart,rx_buff,count,HAL_MAX_DELAY); //ECHO the full sentence again
		 rx_buff[count-1]=0;
		 sprintf((char*)task,"%s",(char*)rx_buff);
		 Lcd((char*)task,1,30,0);
		 memset(rx_buff, 0, 20); // empty the data buffer
		 count=0;
		 Flag.rxtask=1;
		}
	HAL_UART_Receive_IT(&huart1,&rx_data,1); //start next data receive interrupt

//	   HAL_UART_DMAStop(&huart1);
//	   HAL_UART_Receive_DMA (&huart1, rx_buff, 8);
}


void UART_FlushAndStart()
{
    HAL_UART_AbortReceive(&huart1);

    __HAL_UART_CLEAR_OREFLAG(&huart1);

    while (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE))
    {
        (void)huart1.Instance->RDR;
    }
    count = 0;
    memset(rx_buff, 0, sizeof(rx_buff));
    HAL_UART_Receive_IT(&huart1, &rx_data, 1);
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
