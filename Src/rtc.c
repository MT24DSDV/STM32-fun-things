/*
 * rtc.c
 *
 *  Created on: Nov 29, 2025
 *      Author: marce
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include "rtc.h"
#include "stm32l5xx.h"

// RTC prescalers for 1 Hz with 32.768 kHz LSE
#define PDA (128 - 1)
#define PDS (256 - 1)

// --------------------------------------------------------
// RTC Initialization
// --------------------------------------------------------
void RTC_Enable(void) {

    // Enable PWR clock and unlock backup domain (RM0438: 9.8.19, 8.6.1)
    RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;
    PWR->CR1 |= PWR_CR1_DBP;
    while (!(PWR->CR1 & PWR_CR1_DBP)) {}

    // Enable LSE and wait for ready (RM0438: 9.8.29)
    RCC->BDCR |= RCC_BDCR_LSEON;
    while (!(RCC->BDCR & RCC_BDCR_LSERDY)) {}

    // Select LSE as RTC clock (RTCSEL = 01)
    RCC->BDCR &= ~RCC_BDCR_RTCSEL;
    RCC->BDCR |= RCC_BDCR_RTCSEL_0;

    // Enable RTC
    RCC->BDCR |= RCC_BDCR_RTCEN;

    // Enable APB clock to RTC interface (RM0438: 9.8.19, APB1ENR1)
    RCC->APB1ENR1 |= RCC_APB1ENR1_RTCAPBEN;

    // Disable RTC write protection (RM0438: 41.6.10)
    RTC->WPR = 0xCA;
    RTC->WPR = 0x53;

    // Enter initialization mode (RM0438: 41.6.4)
    RTC->ICSR |= RTC_ICSR_INIT;
    while (!(RTC->ICSR & RTC_ICSR_INITF)) {}

    // Configure prescalers (RM0438: 41.6.5)
    RTC->PRER =
        (PDA << RTC_PRER_PREDIV_A_Pos) |
        (PDS << RTC_PRER_PREDIV_S_Pos);

    // Exit init mode
    RTC->ICSR &= ~RTC_ICSR_INIT;

    // Re-enable write protection
    RTC->WPR = 0xFF;
}

// --------------------------------------------------------
// Get RTC Time (HH:MM:SS)
// --------------------------------------------------------
void RTC_GetTime(char *time) {
    uint32_t tr = RTC->TR;

    char ht  = '0' + ((tr & RTC_TR_HT_Msk)  >> RTC_TR_HT_Pos);
    char hu  = '0' + ((tr & RTC_TR_HU_Msk)  >> RTC_TR_HU_Pos);
    char mnt = '0' + ((tr & RTC_TR_MNT_Msk) >> RTC_TR_MNT_Pos);
    char mnu = '0' + ((tr & RTC_TR_MNU_Msk) >> RTC_TR_MNU_Pos);
    char st  = '0' + ((tr & RTC_TR_ST_Msk)  >> RTC_TR_ST_Pos);
    char su  = '0' + ((tr & RTC_TR_SU_Msk)  >> RTC_TR_SU_Pos);

    snprintf(time, 9, "%c%c:%c%c:%c%c", ht, hu, mnt, mnu, st, su);
}

// --------------------------------------------------------
// Get RTC Date (YYYY-MM-DD)
// --------------------------------------------------------
void RTC_GetDate(char *date) {
    uint32_t dr = RTC->DR;

    int ym = '2';
    int yc = '0';

    int yt = '0' + ((dr & RTC_DR_YT_Msk) >> RTC_DR_YT_Pos);
    int yu = '0' + ((dr & RTC_DR_YU_Msk) >> RTC_DR_YU_Pos);

    int mt = '0' + ((dr & RTC_DR_MT_Msk) >> RTC_DR_MT_Pos);
    int mu = '0' + ((dr & RTC_DR_MU_Msk) >> RTC_DR_MU_Pos);

    int dt = '0' + ((dr & RTC_DR_DT_Msk) >> RTC_DR_DT_Pos);
    int du = '0' + ((dr & RTC_DR_DU_Msk) >> RTC_DR_DU_Pos);

    snprintf(date, 11, "%c%c%c%c-%c%c-%c%c",
             ym, yc, yt, yu, mt, mu, dt, du);
}

// --------------------------------------------------------
// Set RTC Time (HH:MM:SS)
// --------------------------------------------------------
void RTC_SetTime(const char *time) {
    uint32_t tr;

    // Disable write protection
    RTC->WPR = 0xCA;
    RTC->WPR = 0x53;

    // Enter initialization
    RTC->ICSR |= RTC_ICSR_INIT;
    while (!(RTC->ICSR & RTC_ICSR_INITF)) {}

    tr = 0;
    tr |= ((time[0] - '0') << RTC_TR_HT_Pos)  & RTC_TR_HT_Msk;
    tr |= ((time[1] - '0') << RTC_TR_HU_Pos)  & RTC_TR_HU_Msk;
    tr |= ((time[3] - '0') << RTC_TR_MNT_Pos) & RTC_TR_MNT_Msk;
    tr |= ((time[4] - '0') << RTC_TR_MNU_Pos) & RTC_TR_MNU_Msk;
    tr |= ((time[6] - '0') << RTC_TR_ST_Pos)  & RTC_TR_ST_Msk;
    tr |= ((time[7] - '0') << RTC_TR_SU_Pos)  & RTC_TR_SU_Msk;

    RTC->TR = tr;

    // Force 24-hour mode
    RTC->CR &= ~RTC_CR_FMT;

    // Exit initialization
    RTC->ICSR &= ~RTC_ICSR_INIT;

    RTC->WPR = 0xFF;
}

// --------------------------------------------------------
// Set RTC Date (YYYY-MM-DD)
// --------------------------------------------------------
void RTC_SetDate(const char *date) {
    uint32_t dr;

    // Disable write protection
    RTC->WPR = 0xCA;
    RTC->WPR = 0x53;

    // Enter initialization
    RTC->ICSR |= RTC_ICSR_INIT;
    while (!(RTC->ICSR & RTC_ICSR_INITF)) {}

    dr = 0;

    dr |= ((date[2] - '0') << RTC_DR_YT_Pos) & RTC_DR_YT_Msk;
    dr |= ((date[3] - '0') << RTC_DR_YU_Pos) & RTC_DR_YU_Msk;

    dr |= ((date[5] - '0') << RTC_DR_MT_Pos) & RTC_DR_MT_Msk;
    dr |= ((date[6] - '0') << RTC_DR_MU_Pos) & RTC_DR_MU_Msk;

    dr |= ((date[8] - '0') << RTC_DR_DT_Pos) & RTC_DR_DT_Msk;
    dr |= ((date[9] - '0') << RTC_DR_DU_Pos) & RTC_DR_DU_Msk;

    RTC->DR = dr;

    // Exit initialization
    RTC->ICSR &= ~RTC_ICSR_INIT;

    RTC->WPR = 0xFF;
}

