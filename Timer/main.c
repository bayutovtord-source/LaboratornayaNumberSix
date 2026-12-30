#include "hardw.h"
#include "LCD\text.h"

uint8_t OutputByte = 0;
volatile uint8_t current_mode = 1; // Текущий режим работы (по умолчанию 1)

void Byte2Leds(uint8_t state)
{
	for (int i = 0; i < 8; ++i) {
		if (state & 0x80) 
			LED_PORT->SETTX = LED1_PIN << i;
		else
			LED_PORT->CLRTX = LED1_PIN << i;
		state <<= 1;
	} 
}

int main(void)
{
	hardw_init();
	
	LCD_CLS();
	LCD_PUTS(0, LineMessage1, (uint8_t*)"        Timer");
	LCD_PUTS(0, LineMessage2, (uint8_t*)"Mode 1: Blink LED1");
	
	for (int i = LED1_PIN; i <= LED8_PIN; i <<= 1) {
		LED_PORT->SETTX = i;
		PAUSE_SYSTICK(F_CLK / 20);
	}
	for (int i = LED1_PIN; i <= LED8_PIN; i <<= 1) {
		LED_PORT->CLRTX = i;
		PAUSE_SYSTICK(F_CLK / 20);
	}

	while (1) { 
		// Кнопка K1: Мигание LED1 (п. 9)
		if ((KEYS_PORT->RXTX & KEY1_PIN) == 0) {
			if (current_mode != 1) {
				current_mode = 1;
				LED_PORT->CLRTX = 0xFF * LED1_PIN; // Гасим все светодиоды перед сменой режима
				LCD_PUTS(0, LineMessage2, (uint8_t*)"Mode 1: Blink LED1  ");
			}
			PAUSE_SYSTICK(F_CLK / 20); // Антидребезг
		}
		
		// Кнопка K2: Бегущий ноль (п. 12)
		if ((KEYS_PORT->RXTX & KEY2_PIN) == 0) {
			if (current_mode != 2) {
				current_mode = 2;
				LCD_PUTS(0, LineMessage2, (uint8_t*)"Mode 2: Running 0   ");
			}
			PAUSE_SYSTICK(F_CLK / 20);
		}
		
		// Кнопка K3: Бегущая единица (п. 17)
		if ((KEYS_PORT->RXTX & KEY3_PIN) == 0) {
			if (current_mode != 3) {
				current_mode = 3;
				LCD_PUTS(0, LineMessage2, (uint8_t*)"Mode 3: Running 1   ");
			}
			PAUSE_SYSTICK(F_CLK / 20);
		}
		
		// Кнопка K4: Двоичный счетчик 0..255 (п. 22)
		if ((KEYS_PORT->RXTX & KEY4_PIN) == 0) {
			if (current_mode != 4) {
				current_mode = 4;
				OutputByte = 0; // Сброс счетчика при включении режима
				LCD_PUTS(0, LineMessage2, (uint8_t*)"Mode 4: Bin Counter ");
			}
			PAUSE_SYSTICK(F_CLK / 20);
		}
	}
}

void TIMER1_IRQHandler(void)
{
	static uint8_t state_blink = 1;
	static uint8_t state_zero = 0x7F; // 0111 1111 (погашен LED1, т.к. 0x80 соответствует LED1 в Byte2Leds)
	static uint8_t state_one = 0x80;  // 1000 0000 (горит LED1)
	
	MDR_TIMER1->STATUS = ~0xFFFF;
	
	switch (current_mode) {
		case 1: // Пункт 9: Мигание LED1
			if (state_blink)
				LED_PORT->SETTX = LED1_PIN;
			else
				LED_PORT->CLRTX = LED1_PIN;
			state_blink = 1 - state_blink;
			break;
			
		case 2: // Пункт 12: Бегущий ноль (от LED1 к LED8)
			Byte2Leds(state_zero);
			if (state_zero & 0x01)
				state_zero = (state_zero >> 1) | 0x80;
			else
				state_zero = (state_zero >> 1);
			break;
			
		case 3: // Пункт 17: Бегущая единица (от LED1 к LED8)
			Byte2Leds(state_one);
			if (state_one & 0x01)
				state_one = (state_one >> 1) | 0x80;
			else
				state_one = (state_one >> 1);
			break;
			
		case 4: // Пункт 22: Счетчик от 0 до 255
			Byte2Leds(OutputByte);
			OutputByte++;
			break;
	}
}
