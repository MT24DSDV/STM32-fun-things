// Calculator app

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "calc.h"
#include "display.h"
#include "touchpad.h"

#define NMAX  10  // Maximum number of operands

static Press_t operation;      // Selected operation
static Entry_t operand[NMAX];  // Numeric operands
static bool done;              // Operand entry complete
static int count;              // Count of operands received
static Entry_t result;         // Calculation result

int nmb = 0;



static enum {MENU, PROMPT, ENTRY, RUN, SHOW, WAIT} state;

static enum {INC_DEC, ADD_SUB_MUL_DIV, GCD_FAC_FIB , AVE_SORT} op;


// Assembly subroutines to be called as functions
uint32_t Increment(uint32_t n);
uint32_t Decrement(uint32_t n);

uint32_t Add(uint32_t n1, uint32_t n2);
uint32_t Subtract(uint32_t n1, uint32_t n2);

uint32_t Multiply(uint32_t n1, uint32_t n2);
uint32_t Divide(uint32_t n1, uint32_t n2);

uint32_t GCD(uint32_t num1, uint32_t num2);
uint32_t Factorial(uint32_t n);
uint32_t Fibonacci(uint32_t n);

// Average: takes pointer to array and count
// Returns integer part in r0, decimal digit in r1 (if you keep that design)
uint32_t Average(uint32_t *arr, uint32_t count);

// Sort: sorts array in place
uint32_t Sort(uint32_t *arr, uint32_t count);


// Initialization
void Init_Calc (void) {
    DisplayEnable();
    TouchEnable();

    //init operation
    op=INC_DEC;
}

// Runtime
void Task_Calc (void) {
    switch (state) {

    case MENU:
        // Prepare for a new operation
        operation = NONE;
        for (int i = 0; i < NMAX; i++)
            operand[i] = 0;
        count = 0;
        result = 0;

        // Display menu
        switch(op){
        //could i do falgs to check which state i am in to just use the same numbers?
        case INC_DEC:
			DisplayPrint(CALC, 0, "Calculator! Shift for more");
			DisplayPrint(CALC, 1, "1:INC 2:DEC ");
			state = PROMPT;
			break;
        case ADD_SUB_MUL_DIV:
        			DisplayPrint(CALC, 0, "3:ADD 4:SUB");
        			DisplayPrint(CALC, 1, "5:MUL 6:DIV ");
        			state = PROMPT;
        			break;
        case GCD_FAC_FIB:
        			DisplayPrint(CALC, 0, "7:GCD 8:Factorial");
        			DisplayPrint(CALC, 1, "9:Fibonacci ");
        			state = PROMPT;
        			break;
        case AVE_SORT:
        			DisplayPrint(CALC, 0, "0: Average");
        			DisplayPrint(CALC, 1, "Next:Sort");
        			state = PROMPT;
        			break;
        }

        break;

    case PROMPT:
        if (operation == NONE)
            operation = TouchInput(CALC);

        switch ((int)operation) {

        case 1:   // Increment
        case 2:   // Decrement
            if (count == 1)
                state = RUN;
            else{
                DisplayPrint(CALC, 0, "Enter a number:");
                state = ENTRY;
            }
            break;

        case 3:  //input 1st num, then shift, the enter second

            if (count==0){
                DisplayPrint(CALC, 0, "1st number:");
            	state = ENTRY;
            }
            else if (count==1){
                DisplayPrint(CALC, 0, "2nd number:");
                state = ENTRY;
            }else{
            	state=RUN;
            }
            break;


        case 4:  // Do nothing
        	if (count==0){
        	    DisplayPrint(CALC, 0, "1st number:");
        	    state=ENTRY;
        	}
			else if (count==1){
				DisplayPrint(CALC, 0, "2nd number:");
				state = ENTRY;
			}else{
				state=RUN;
			}
            break;


        case 5:  // Do nothing
        	if (count==0){
        	    DisplayPrint(CALC, 0, "1st number:");
        	    state=ENTRY;
        	}
			else if (count==1){
				DisplayPrint(CALC, 0, "2nd number:");
				state = ENTRY;
			}else{
				state=RUN;
			}
            break;

        case 6:  // Divide
        	if (count==0){
        	    DisplayPrint(CALC, 0, "1st number:");
        	    state=ENTRY;
        	}
			else if (count==1){
				DisplayPrint(CALC, 0, "2nd number:");
				state = ENTRY;
			}else{
				state=RUN;
			}
            break;

        case 7:  // GCD
        	if (count==0){
        	    DisplayPrint(CALC, 0, "1st number:");
        	    state=ENTRY;
        	}
			else if (count==1){
				DisplayPrint(CALC, 0, "2nd number:");
				state = ENTRY;
			}else{
				state=RUN;
			}

            break;
        case 8:  // Factorial
            if (count == 1)
                state = RUN;
            else{
                DisplayPrint(CALC, 0, "Enter a number:");
                state = ENTRY;
            }

        case 9:  // Fibonacci
            if (count == 1)
                state = RUN;
            else{
                DisplayPrint(CALC, 0, "Enter a number:");
                state = ENTRY;
            }
            break;

        case 10: //Switch State
        	DisplayPrint(CALC, 0, "yes!");
        	switch(op){
        	case INC_DEC:
        		op=ADD_SUB_MUL_DIV;
        		state=MENU;
        		break;
        	case ADD_SUB_MUL_DIV:
        		op=GCD_FAC_FIB;
        		state=MENU;
        		break;
        	case GCD_FAC_FIB:
        		op=AVE_SORT;
        		state=MENU;
        		break;
        	case AVE_SORT:
        		op=INC_DEC;
        		state=MENU;
        		break;
        	}

        	break;

		case 0:
			if(count==0){
				DisplayPrint(CALC, 0, "Enter # nums");
				state = ENTRY;

			}
			else if (count==1 && nmb==0){
				nmb = operand[0];
				if (nmb == 0 || nmb > NMAX) {
					DisplayPrint(CALC, 0, "Invalid count (1-10)");
					nmb = 0;
					count = 0;
					operand[0]=0;
					state = ENTRY;
					break;
				}
				count=0; // reset so first number goes into operand[0]
				operand[0]=0;
				DisplayPrint(CALC, 0, "Enter numbers");
				DisplayPrint(CALC, 1, "0");
				state = ENTRY;
			}
			else if(count<nmb){
				DisplayPrint(CALC, 0, "Enter numbers");
				state=ENTRY;
			}else{
				state=RUN;
			}
			break;
        case 11:  // Sort
        	if(count==0){
				DisplayPrint(CALC, 0, "Enter # nums");
				state = ENTRY;

			}
			else if (count==1 && nmb==0){
				nmb = operand[0];
				if (nmb == 0 || nmb > NMAX) {
					DisplayPrint(CALC, 0, "Invalid count (1-10)");
					nmb = 0;
					count = 0;
					operand[0]=0;
					state = ENTRY;
					break;
				}
				count=0; // reset so first number goes into operand[0]
				operand[0]=0;
				DisplayPrint(CALC, 0, "Enter numbers");
				DisplayPrint(CALC, 1, "0");
				state = ENTRY;
			}
			else if(count<nmb){
				DisplayPrint(CALC, 0, "Enter numbers");
				state=ENTRY;
			}else{
				state=RUN;
			}
            break;
        }

        break;

    case ENTRY:
        done = TouchEntry(CALC, &operand[count]);
        DisplayPrint(CALC, 1, "%u", operand[count]);
        if (done) {
            count++;
            state = PROMPT;
        }
        break;

    case RUN:
        DisplayPrint(CALC, 0, "Calculating...");
        DisplayPrint(CALC, 1, "");
        state = SHOW;

        switch ((int)operation) {
        case 0: result = Average(operand, nmb); break; //change
        case 1: result = Increment(operand[0]); break;
        case 2: result = Decrement(operand[0]); break;
        case 3: result= Add(operand[0],operand[1]); break;
        case 4: result = Subtract(operand[0], operand[1]); break;
        case 5: result = Multiply(operand[0], operand[1]); break;
        case 6: result = Divide(operand[0], operand[1]); break;
        case 7: result = GCD(operand[0], operand[1]); break;
        case 8: result = Factorial(operand[0]); break;
        case 9: result = Fibonacci(operand[0]); break;
        case 11: result = Sort(operand, count); break;//change





        default: break;
        }
        break;

    case SHOW:
    	 DisplayPrint(CALC, 0, "Result:");
    	if((int)operation==0){
            DisplayPrint(CALC, 0, "Result:");
            DisplayPrint(CALC, 1, "%u.%u", result / 10, result % 10);
    	}else if((int)operation==11){
    		char buffer[256];   // adjust size as needed
    		int pos = 0;

    		for (int i = 0; i < count; i++) {
    		    pos += sprintf(buffer + pos, "%u ", operand[i]);
    		}

    		DisplayPrint(CALC, 1, "%s", buffer);

    	}else{

    		DisplayPrint(CALC, 0, "Result:");
			DisplayPrint(CALC, 1, "%u", result);
    	}

        for (int i = 0; i < count; i++){
            operand[i] = 0;
        }
        count=0;
        state = WAIT;
        break;

    case WAIT:
        // Press any pad to return to the menu
        if (TouchInput(CALC) != NONE)
            state = MENU;
        break;
    }
}
