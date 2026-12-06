#include "game.h"
#include "gpio.h"
#include "systick.h"
#include <stdbool.h>
#include "display.h"
#include "i2c.h"
#include <stdlib.h>
#include "alarm.h"



#define SHIFT_TIME 200
#define MAX_LEVEL 32


//General variables
static uint8_t level=1; //Current level of the user
static uint8_t LEDs[MAX_LEVEL]; //Current level of the user
static bool led_on_phase = true;
static bool sequence_initialized = false;
static const uint8_t ButtonPins[8] = {8, 9, 10, 11, 12, 13, 14, 15};
static bool button_released = true;



static uint32_t Time_on = 800; //Increase Speed based on level TB change
static uint32_t Time_off = 200; //Increase speed based on level TB change
static Time_t timeShift;   // Time LED position was last shifted
static uint32_t direction=0; //optimatization?
static uint32_t position=0;
static uint8_t current_led=0;








static enum {TITLE_SCREEN, GAME_LED, GAME_USER, END} state;











void Init_Game (void) {

	state=TITLE_SCREEN;

    GPIO_PortEnable(GPIOX);
    timeShift = TimeNow();


}



void DisplayBinaryOnLEDs(uint8_t n) {

	uint8_t mask = 0;
	    for (uint8_t j = 0; j < 8; j++) {
	        if (n & (1 << j)) {
	            mask |= (1 << j);  // Accumulate bits
	        }
	    }

	    GPIO_PortOutput(GPIOX, mask);

}

void Task_Game (void) {



switch(state){

	case TITLE_SCREEN:
		DisplayColor(ALARM,WHITE);
		DisplayPrint(ALARM,1, "Test your Memory");
		Time_on=800*1.25;
		Time_off=200*1.25;

		//Init setup of LED
		if (TimePassed(timeShift) >= SHIFT_TIME) {//Bounce back and forth
			 if (position == (direction ? 7 : 0)){
				 direction^=1; //toggle direction
			 }
			 else{
				 position += direction ? +1 : -1;
			 }

			 GPIO_PortOutput(GPIOX, 1 << position); // Update LEDs
			 timeShift = TimeNow();

		}

		//Once user press start, go to GAME_LED
		if(GPIO_PortInput(GPIOX) & 1<<11){
			GPIO_PortOutput(GPIOX,  0x00); // Turn OFF LEDs
			DisplayColor(ALARM, RED);
			DisplayPrint(ALARM, 0, "Follow the LEDs!");
			state=GAME_LED;
		}

		break;

	case GAME_LED:
		DisplayColor(ALARM,YELLOW);
	    DisplayPrint(ALARM, 1, "Level: %d", level);
		/*
		 * -As Long as the user hit the right button, increase the level
		 *
		 * -Each Level use random LED form 0 to 7 and the previous ones
		 *
		 */

		//Turn on current_led if sequence started

		// Initialize the LED sequence once per level
		    if (!sequence_initialized) {
				Time_on=Time_on/1.25;
				Time_off=Time_off/1.25;
		        LEDs[level-1] = TimeNow()*rand() % 8;
		        current_led = 0;
		        led_on_phase = true;
		        timeShift = TimeNow();
		        sequence_initialized = true;
		        GPIO_PortOutput(GPIOX, 1 << LEDs[current_led]);
		    }




		    // LED ON phase
		    if (led_on_phase && TimePassed(timeShift) >= Time_on) {
		        GPIO_PortOutput(GPIOX, 0 << LEDs[current_led]);  // Turn OFF current LED (active-low)
		        timeShift = TimeNow();
		        led_on_phase = false;
		    }

		    // LED OFF phase
		    else if (!led_on_phase && TimePassed(timeShift) >= Time_off) {
		        current_led++;
		        if (current_led >= level) {
		            // Sequence complete — move to user input phase
		            state = GAME_USER;
		            sequence_initialized = false;
		            current_led = 0;
		            break;
		        }
		        GPIO_PortOutput(GPIOX, 1 << LEDs[current_led]);  // Turn ON next LED
		        timeShift = TimeNow();
		        led_on_phase = true;
		    }





		break;

	case GAME_USER:
	    DisplayColor(ALARM,YELLOW);
	    DisplayPrint(ALARM, 1, "Your turn Level: %d", level);

	    uint16_t input = GPIO_PortInput(GPIOX);

	    if (input == 0) {
	        // No button pressed — reset release flag
	        button_released = true;
	    } else if (button_released) {
	        // Button was just pressed — check if it's correct
	        for (uint8_t i = 0; i < 8; i++) {
	            if (input & (1 << ButtonPins[i])) {
	                if (i == LEDs[current_led]) {
	                    current_led++;
	                    if (current_led >= level) {
	                        level++;
	                        current_led = 0;
	                        state = GAME_LED;
	                    }
	                } else {
	                    state = END;
	                }
	                button_released = false; // Block further input until release
	                break;
	            }
	        }
	    }
	    break;

	case END:


		DisplayColor(ALARM, RED);
		DisplayPrint(ALARM,1, "You lost level %d", level);
	    DisplayBinaryOnLEDs(level);

	    // Wait for button release before allowing restart
	    uint16_t input2 = GPIO_PortInput(GPIOX);
	    if (input2 == 0) {
	        button_released = true;
	    } else if (button_released) {
	        // Button was just pressed — restart game
	        level = 1;
	        current_led = 0;
	        sequence_initialized = false;
	        GPIO_PortOutput(GPIOX, 0x00); // Turn off LEDs
	        state = TITLE_SCREEN;
	        button_released = false;
	    }

	    break;
		}



			//
}






