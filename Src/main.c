#include <stdio.h>

// Device driver headers
#include "systick.h"
#include "i2c.h"
#include "gpio.h"
#include "display.h"
#include "touchpad.h"
#include "spi.h"

// App headers
#include "alarm.h"
#include "game.h"
#include "calc.h"
#include "clock.h"     // <-- REQUIRED for RTC Clock App
#include "enviro.h"
#include "motor.h"

int main(void)
{
    // Initialize apps
    Init_Alarm();
    Init_Game();
    Init_Calc();
    Init_Clock();      // <-- REQUIRED: Initialize RTC + clock app

    Init_Enviro();
    Init_Motor();

    // Enable system services
    StartSysTick();

    while (1)
    {
        // Run apps
        Task_Alarm();
        Task_Game();
        Task_Calc();
        Task_Clock();     // <-- REQUIRED: Updates time/date + UI

        Task_Enviro();
        Task_Motor();

        // Housekeeping
        UpdateIOExpanders();
        UpdateDisplay();
        ScanTouchpad();

        ServiceI2CRequests();
        ServiceSPIRequests();

        WaitForSysTick();
    }
}
