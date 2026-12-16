#define STEP1			2
#define STEP2			10
#define	STEP3			11
#define STEP4			12

#define Z1_Motor		2
#define PHI_Motor		10
#define	TETA_Motor		11
#define Z2_Motor		12

#define spd1		2800
#define spd2		2400
#define spd3		2900
#define spd4		2550
#define spd5		2700
#define spdx		3000 //1600

#define z1_0			6000
#define z1_1			12100
#define z1_2			9000
//#define z1_3			12000
//#define z1_4			16000
#define z2_0			2000
#define z2_1			12000-z1_0

#define delay	HAL_Delay(500)
#define delay5	HAL_Delay(5000)
#define wait	while (stepper[0].run || stepper[1].run){}
#define p_deg  	4.97 //5.11 //4.9846
#define t_deg  	8.33 //8.43//8.42 //8.33
#define dt	   0
//#define al 80.0
//#define bl 115.0
//#define teta_home	175.0
//#define phi_home	-115.0

typedef struct
{
    uint32_t 	stepx;
    uint32_t 	remain;
    bool		run;
    uint8_t 	motor;
    bool		stop;
} Stepper_t;

typedef struct
{
    int32_t z2;
    int32_t z1;
    float teta;
    float phi;
} Position_t;

void Step_init();
void StpMtr_Move(uint8_t, bool, uint16_t, float,uint8_t,bool);
void Stepper_Toggle(uint8_t);
void Step_off(uint8_t);
void CalibStp();
void GoBox(uint8_t);
bool CheckSide(uint8_t);
void GoPos(float ,float);
//void Stir(int32_t,int32_t);
void GoZ1(int ,bool);
void GoZ2(int ,bool);
void HomePos();
//void Z1Home();
void Z2Home();
uint16_t tmc_get_sg(uint8_t);
int tmc_init_all();


