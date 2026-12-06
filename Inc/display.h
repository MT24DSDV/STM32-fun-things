/*
 * display.h
 *
 *  Created on: Oct 31, 2025
 *      Author: marce
 */

#ifndef DISPLAY_H_
#define DISPLAY_H_

typedef enum {ALARM=0, CALC=1, ENVIRO=2, CLOCK=3, MOTOR=4} Page_t;
#define PAGES 8

typedef enum{
	RED=0xFF000, GREEN=0x00FF00, BLUE=0x0000FF, YELLOW=0xFFFF00,
	ORANGE=0xFFA500, CYAN=0x00FFFF, MAGENTA=0xFF00F, WHITE=0xFFFFFF, OFF=0x000000
}Color_t;

void DisplayEnable(void);
void DisplayPrint(const Page_t page, const int line, const char *msg,...);
void DisplayColor(const Page_t, const Color_t color);

void UpdateDisplay(void);
Page_t GetPage(void);

#endif /* DISPLAY_H_ */
