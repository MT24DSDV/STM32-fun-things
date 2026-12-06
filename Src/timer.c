/*
 * timer.c
 *
 *  Created on: Nov 29, 2025
 *      Author: astep039
 */

// Timer peripheral driver
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "timer.h"      //
#include "gpio.h"       //
#include "sysclk.h"

// --------------------------------------------------------
// Initialization
// --------------------------------------------------------

// Force an update of timer registers after configuration changes
static void UpdateTimerRegisters(TIM_TypeDef *TIM) {
    TIM->EGR |= TIM_EGR_UG;       // Generate update event
    while (!(TIM->SR & 0x1)) {}   // Wait for UIF
    TIM->SR &= ~TIM_SR_UIF;       // Clear flag
}

// Enable the timer peripheral clock + configure GPIO pin
void TimerEnable(TimerIO_t timer) {
    TIM_TypeDef *TIM = timer.iface;

    // ----------------------------
    // ENABLE TIMER PERIPHERAL CLOCK
    // ----------------------------
    if (TIM == TIM1)
        RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    else if (TIM == TIM8)
        RCC->APB2ENR |= RCC_APB2ENR_TIM8EN;
    else
        RCC->APB1ENR1 |= 1 << (TIMER_NUM(TIM) - 2);

    // Enable SYSCFG peripheral clock
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;

    // Enable preload
    TIM->CR1 |= TIM_CR1_ARPE;
    UpdateTimerRegisters(TIM);

    // ----------------------------
    // CONFIGURE GPIO PIN FOR TIMER CHANNEL
    // ----------------------------
    // Enable GPIO port
    GPIO_Enable(timer.pin);

    // Alternate function mode
    GPIO_Mode(timer.pin, ALTFUNC);

    // Push-pull, high speed, no pull
    GPIO_Config(timer.pin, PP, S3, NOPUPD);

    // Alternate function assignment
    GPIO_AltFunc(timer.pin, timer.af);
}


// --------------------------------------------------------
// Timer periods
// --------------------------------------------------------
void TimerPeriod(TimerIO_t tio, uint16_t psc, uint16_t arr, uint16_t rcr) {
    TIM_TypeDef *TIM = tio.iface;
    TIM->PSC = psc;   // Prescaler
    TIM->ARR = arr;   // Auto-reload
    TIM->RCR = rcr;   // Repetition counter
    TIM->CNT = 0;     // Reset counter
    UpdateTimerRegisters(TIM);
}


// --------------------------------------------------------
// Timer operating modes
// --------------------------------------------------------
void TimerMode(TimerIO_t tio, TimerMode_t mode, TimerSelect_t sel) {
    TIM_TypeDef *TIM = tio.iface;

    // CCMR register pointer (CCMR1 for CH1/2, CCMR2 for CH3/4)
    volatile uint32_t *CCMR = &TIM->CCMR1 + (tio.chan - 1) / 2;

    if (mode == OUTCMP) {
        // Output compare (PWM or toggle)
        uint32_t shift = ((tio.chan - 1) % 2) * 8;

        // PWM1 or PWM2 selection
        uint32_t pwmMode = (sel == PWM1 ? 0b0110 : 0b0111);
        *CCMR |= (pwmMode << TIM_CCMR1_OC1M_Pos) << shift;
        *CCMR |= (TIM_CCMR1_OC1PE << shift); // preload enable

        // Enable capture/compare output
        TIM->CCER |= (TIM_CCER_CC1E << ((tio.chan - 1) * 4));

        // For advanced timers (TIM1/8), enable MOE
        TIM->BDTR |= TIM_BDTR_MOE;

    } else if (mode == INCAP) {
        // Input capture
        uint32_t shift = ((tio.chan - 1) % 2) * 8;

        // Select primary or secondary input
        uint32_t inputSel = (sel == TISEC ? 0b10 : 0b01);
        *CCMR |= (inputSel << TIM_CCMR1_CC1S_Pos) << shift;

        // Enable capture
        TIM->CCER |= (TIM_CCER_CC1E << ((tio.chan - 1) * 4));
    }
}


// --------------------------------------------------------
// Start timer
// --------------------------------------------------------
void TimerStart(TimerIO_t tio, TimerMode_t mode) {
    TIM_TypeDef *TIM = tio.iface;

    // Toggle CCxE to ensure update
    TIM->CCER &= ~(TIM_CCER_CC1E << ((tio.chan - 1) * 4));
    TIM->CCER |=  (TIM_CCER_CC1E << ((tio.chan - 1) * 4));

    // Enable counter
    TIM->CR1 |= TIM_CR1_CEN;
}


// --------------------------------------------------------
// Observation and control
// --------------------------------------------------------
void TimerOutput(TimerIO_t timer, uint16_t thresh) {
    volatile uint32_t *CCR = (&timer.iface->CCR1 + timer.chan - 1);
    *CCR = thresh;
}

uint16_t TimerInput(TimerIO_t timer) {
    volatile uint32_t *CCR = (&timer.iface->CCR1 + timer.chan - 1);
    return *CCR;
}


// --------------------------------------------------------
// Interrupt handling
// --------------------------------------------------------

// callbacks[timer][flag]
static void (*callbacks[8][5])(void);

void TimerCallback(TimerIO_t timer, void (*func)(void), TimerFlag_t flag) {
    TIM_TypeDef *TIM = timer.iface;
    int i = TIMER_NUM(TIM);

    int IRQn =
        (i == 1 ? (flag == UP ? TIM1_UP_IRQn : TIM1_CC_IRQn) :
        (i == 8 ? (flag == UP ? TIM8_UP_IRQn : TIM8_CC_IRQn) :
         TIM2_IRQn + (i - 2)));

    // Save callback
    callbacks[i - 1][flag] = func;

    // Enable interrupt
    TIM->DIER |= (1 << flag);
    UpdateTimerRegisters(TIM);

    // Enable interrupt vector
    NVIC->IPR[IRQn] = 0;
    __COMPILER_BARRIER();
    NVIC->ISER[IRQn / 32] = 1 << (IRQn % 32);
    __COMPILER_BARRIER();
}


// Common IRQ dispatcher
static void TimerIRQHandler(TIM_TypeDef *TIM, int i, int IRQn) {
    void (*fp)(void);

    // Clear pending IRQ
    NVIC->ICPR[IRQn / 32] = 1 << (IRQn % 32);

    // Check each flag
    for (int j = 0; j <= 4; j++) {
        if (TIM->SR & (1 << j)) {
            fp = callbacks[i - 1][j];
            if (fp != NULL) {
                UpdateTimerRegisters(TIM);
                fp();
            }
        }
    }
}


// IRQ definitions
void TIM1_UP_IRQHandler()  { TimerIRQHandler(TIM1, 1, TIM1_UP_IRQn); }
void TIM1_CC_IRQHandler()  { TimerIRQHandler(TIM1, 1, TIM1_CC_IRQn); }
void TIM2_IRQHandler()     { TimerIRQHandler(TIM2, 2, TIM2_IRQn); }
void TIM3_IRQHandler()     { TimerIRQHandler(TIM3, 3, TIM3_IRQn); }
void TIM4_IRQHandler()     { TimerIRQHandler(TIM4, 4, TIM4_IRQn); }
void TIM5_IRQHandler()     { TimerIRQHandler(TIM5, 5, TIM5_IRQn); }
void TIM6_IRQHandler()     { TimerIRQHandler(TIM6, 6, TIM6_IRQn); }
void TIM7_IRQHandler()     { TimerIRQHandler(TIM7, 7, TIM7_IRQn); }
void TIM8_UP_IRQHandler()  { TimerIRQHandler(TIM8, 8, TIM8_UP_IRQn); }
void TIM8_CC_IRQHandler()  { TimerIRQHandler(TIM8, 8, TIM8_CC_IRQn); }


