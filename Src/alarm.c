// Alarm system app
#include <stdio.h>
#include "alarm.h"
#include "systick.h"
#include "gpio.h"
#include "display.h"
// GPIO pins

static const Pin_t BlueLED ={GPIOB, 7};
static const Pin_t RedLED ={GPIOA, 9};
static const Pin_t GreenLED = {GPIOC, 7};
static const Pin_t Button = {GPIOB, 2};
static const Pin_t MotionSensor = {GPIOB, 9};
static const Pin_t Buzzer = {GPIOA, 0};
static const Pin_t TouchPad = {GPIOB, 6};
/*GPIO_Enable(BlueLED);
*/

// ...
static enum {DISARMED, ARMED, TRIGGERED} state;
// Constants
// ...
#define FLAG_MOTION_DETECTED  (1 << 0)
#define FLAG_BUTTON_PRESSED    (1 << 1)
#define BLINK_PERIOD 1000
#define COOLDOWN_PERIOD 3000



// Variables
// ...
volatile uint32_t alarm_flags = 0;
volatile uint32_t hold_time = 0;
static Time_t lastToggle;
static Time_t cooldown_start=0;


// Declare interrupt callback functions
static void CallbackMotionDetect();
static void CallbackButtonPress();
// Initialization code
void Init_Alarm (void) {
// ...'
	state=DISARMED;
	GPIO_Enable(BlueLED);
	GPIO_Mode(BlueLED, OUTPUT);
	GPIO_Output(BlueLED, LOW);

	GPIO_Enable(RedLED);
	GPIO_Mode(RedLED, OUTPUT);
	GPIO_Output(RedLED, LOW);

	GPIO_Enable(GreenLED);
	GPIO_Mode(GreenLED, OUTPUT);
	GPIO_Output(GreenLED, LOW);

	GPIO_Enable(MotionSensor);
	GPIO_Mode(MotionSensor, INPUT);

	GPIO_Enable(Button);
	GPIO_Mode(Button, INPUT);

	GPIO_Enable(TouchPad);
	GPIO_Mode(TouchPad, INPUT);

	GPIO_Enable(Buzzer);
	GPIO_Mode(Buzzer 	, OUTPUT);
	GPIO_Callback(Button, CallbackButtonPress, RISE);

	GPIO_Callback(MotionSensor,CallbackMotionDetect, RISE);

	DisplayEnable();
	DisplayColor(ALARM,WHITE);
	DisplayPrint(ALARM,0, "ALARM: DISARMED");


}
// Task code (state machine)
void Task_Alarm (void) {
switch (state) {
case DISARMED:
	GPIO_Output(RedLED, LOW);
	GPIO_Output(BlueLED, LOW);
	GPIO_Output(GreenLED, LOW);

	if(TimeNow()-cooldown_start<COOLDOWN_PERIOD){
		break;
	}
	//CallbackButtonPress();
	if (alarm_flags & FLAG_BUTTON_PRESSED) {
		    	alarm_flags &= ~FLAG_BUTTON_PRESSED;
		    	GPIO_Output(RedLED, LOW);
		    	GPIO_Output(BlueLED, HIGH);
		    	GPIO_Output(GreenLED, LOW);
		    	DisplayColor(ALARM, YELLOW);
		    	DisplayPrint(ALARM, 0, "ALARM: ARMED");

		        lastToggle=TimeNow();
		        state = ARMED;
		        printf("System armed at time %u\n", TimeNow());
		    }



	break;

case ARMED:
// ...


	if(TimePassed(lastToggle) >= BLINK_PERIOD){
		GPIO_Toggle(BlueLED);
		GPIO_Toggle(GreenLED);
		lastToggle=TimeNow();
	}


	//Check if the button has been hold for more than 3 sec
	if((alarm_flags & FLAG_BUTTON_PRESSED) && (TimeNow() - hold_time >= 3000)){
		cooldown_start = TimeNow();
		state = DISARMED;
	    alarm_flags &= ~FLAG_BUTTON_PRESSED;  // Clear the flag
		break;
	}

	//CallbackButtonMotionDetect();
	if (alarm_flags & FLAG_MOTION_DETECTED) {
		alarm_flags &= ~FLAG_MOTION_DETECTED;
		//may be able to remove the following clearing
		alarm_flags &= ~FLAG_BUTTON_PRESSED;

		DisplayColor(ALARM, RED);
		DisplayPrint(ALARM, 0, "ALARM: TRIGGERED");
		state = TRIGGERED;
		printf("Motion detected at time %u\n", TimeNow());

	WaitForSysTick();



	}

	break;
case TRIGGERED:
// ...
	GPIO_Output(BlueLED, LOW);
	GPIO_Output(RedLED, HIGH);
	GPIO_Output(GreenLED, LOW);
	GPIO_Output(Buzzer, HIGH);

	if ((alarm_flags & FLAG_BUTTON_PRESSED) && (TimeNow() - hold_time >= 3000)) {
	    GPIO_Output(Buzzer, LOW);
	    alarm_flags &= ~FLAG_BUTTON_PRESSED;
	    cooldown_start = TimeNow();
	    state = DISARMED;

	} else if (alarm_flags & FLAG_BUTTON_PRESSED) {
	    GPIO_Output(RedLED, LOW);
	    GPIO_Output(BlueLED, HIGH);
	    GPIO_Output(GreenLED, LOW);
	    GPIO_Output(Buzzer, LOW);
	    alarm_flags &= ~FLAG_BUTTON_PRESSED;
	    state = ARMED;
	}

    break;
}

}


void CallbackMotionDetect (void) {
	//Only detect motion if in armed state
	if(state==ARMED){
		alarm_flags |= FLAG_MOTION_DETECTED;
	}
}
void CallbackButtonPress (void) {
// ...
	alarm_flags |=FLAG_BUTTON_PRESSED;
	hold_time=TimeNow();

}


