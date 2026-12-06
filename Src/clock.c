/*
 * clock.c
 *
 *  Created on: Nov 29, 2025
 *      Author: marce
 */

// Clock app
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include "clock.h"
#include "rtc.h"
#include "display.h"
#include "touchpad.h"

static char time[9]  = "HH:MM:SS";     // 8 chars + NULL
static char date[11] = "YYYY-MM-DD";   // 10 chars + NULL
static uint32_t entry;                 // Touchpad numeric entry

static enum {
    SHOW,
    SETDATE,
    SETTIME
} state;


// --------------------------------------------------------
// Facilitate numeric entry of new time or date
// Input: td points to either time[0] or date[2]
// You ALWAYS expect **6 digits** from user (HHMMSS or YYMMDD)
// --------------------------------------------------------
bool TimeDateEntry(char *td) {

    // Show what the user is typing on line 1
    DisplayPrint(CLOCK, 1, entry ? "%u" : "", entry);

    bool done = TouchEntry(CLOCK, &entry);

    // ---- 1. Limit entry length ----
    if (entry > 999999) {      // > 6 digits
        entry /= 10;           // remove last digit
    }

    // ---- 2. If user pressed OK AND 6 digits were entered ----
    if (done && entry >= 100000) {

        // We now extract digits from right to left.
        // td must have space for 6 consecutive ASCII digits.

        // Example (TIME):
        // td points to time[0]
        // time[] = HH:MM:SS
        //
        // We fill:
        // td[0] td[1] ':' td[3] td[4] ':' td[6] td[7]
        //
        // Example (DATE):
        // td points to date[2]
        // date[] = YYYY-MM-DD
        //
        // We fill:
        // date[2] date[3] '-' date[5] date[6] '-' date[8] date[9]

        // Fill 6 characters backward
        // td[0]..td[5] (caller assigns the separators ':' or '-' correctly)
        td[5] = '0' + (entry % 10); entry /= 10;
        td[4] = '0' + (entry % 10); entry /= 10;
        td[3] = '0' + (entry % 10); entry /= 10;
        td[2] = '0' + (entry % 10); entry /= 10;
        td[1] = '0' + (entry % 10); entry /= 10;
        td[0] = '0' + (entry % 10); entry /= 10;

        return true;
    }

    return false; // Still entering digits
}


// --------------------------------------------------------
// App initialization
// --------------------------------------------------------
void Init_Clock(void) {
    RTC_Enable();
}


// --------------------------------------------------------
// App execution (state machine)
// --------------------------------------------------------
void Task_Clock(void) {

    switch (state) {

    // --------------------------------------------------------
    case SHOW:
        // Read time+date from RTC and display
        RTC_GetTime(time);
        RTC_GetDate(date);

        DisplayPrint(CLOCK, 0, time);
        DisplayPrint(CLOCK, 1, date);

        // Touch selection:
        // 1 = Set time
        // 2 = Set date
        switch (TouchInput(CLOCK)) {
        case 1:
            state = SETTIME;
            entry = 0;
            break;
        case 2:
            state = SETDATE;
            entry = 0;
            break;
        default:
            break;
        }
        break;

    // --------------------------------------------------------
    case SETTIME:
        DisplayPrint(CLOCK, 0, "Set time: HHMMSS");

        // td points to time[0], so we fill HHMMSS into positions 0,1,3,4,6,7
        if (TimeDateEntry(&time[0])) {

            // Insert formatting: HH:MM:SS
            time[2] = ':';
            time[5] = ':';

            RTC_SetTime(time);
            state = SHOW;
        }
        break;

    // --------------------------------------------------------
    case SETDATE:
        DisplayPrint(CLOCK, 0, "Set date: YYMMDD");

        // td points to date[2], so we fill YYMMDD into positions 2,3,5,6,8,9
        if (TimeDateEntry(&date[2])) {

            // Insert formatting: YYYY-MM-DD
            // date[0] = '2' and date[1] = '0' already exist
            date[4] = '-';
            date[7] = '-';

            RTC_SetDate(date);
            state = SHOW;
        }
        break;
    }
}
