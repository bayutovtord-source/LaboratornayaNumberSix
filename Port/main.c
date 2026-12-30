#include "hardw.h"
#include "LCD\text.h"

uint8_t OutputByte = 0xAA;


void Byte2Leds(uint8_t state);

inline void delay_ms(int delay) 
{ 
	while (delay--) 
		PAUSE_SYSTICK(F_CLK/1000); 
}


int main(void)
{
	hardw_init();
	
	LCD_CLS();
	LCD_PUTS(0, LineMessage1, (uint8_t*)"       Port");
	for (int i = LED1_PIN; i <= LED8_PIN; i<<=1) {
		LED_PORT->SETTX = i;
		PAUSE_SYSTICK(F_CLK/20);
	}
	for (int i = LED1_PIN; i <= LED8_PIN; i<<=1) {
		LED_PORT->CLRTX = i;
		PAUSE_SYSTICK(F_CLK/20);
	}
//двоичное число 247 на свветодиодах
	Byte2Leds(247);
//мигание 8 светодиода
//	while (1) { 
//		
//		   LED_PORT->SETTX = LED8_PIN;
//			 delay_ms(1000);
//		   LED_PORT->CLRTX = LED8_PIN;
//			 delay_ms(1000);
//		
//	}
//по нажатию кнопок загораются светодиоды 1-4
    while (1) {
        // Опрос кнопки K1 -> управление LED1
        if (PORT_ReadInputDataBit(KEYS_PORT, KEY1_PIN) == RESET)
            LED_PORT->SETTX = LED1_PIN;
        else
            LED_PORT->CLRTX = LED1_PIN;

        // Опрос кнопки K2 -> управление LED2
        if (PORT_ReadInputDataBit(KEYS_PORT, KEY2_PIN) == RESET)
            LED_PORT->SETTX = LED2_PIN;
        else
            LED_PORT->CLRTX = LED2_PIN;

        // Опрос кнопки K3 -> управление LED3
        if (PORT_ReadInputDataBit(KEYS_PORT, KEY3_PIN) == RESET)
            LED_PORT->SETTX = LED3_PIN;
        else
            LED_PORT->CLRTX = LED3_PIN;

        // Опрос кнопки K4 -> управление LED4
        if (PORT_ReadInputDataBit(KEYS_PORT, KEY4_PIN) == RESET)
            LED_PORT->SETTX = LED4_PIN;
        else
            LED_PORT->CLRTX = LED4_PIN;
    }

			LED_PORT->CLRTX = LED1_PIN;
		
		if (uart_rvcount()) {
			char data = uart_read();
			uart_senddata(&data, 1);
		}
	}
}
void Byte2Leds(uint8_t state)
{
	for (int i = 0; i < 8; ++i) {
		if ( state & 0x80 ) 
			LED_PORT->SETTX = LED1_PIN << i;
		else
			LED_PORT->CLRTX = LED1_PIN << i;
		state <<= 1;
	} 
}

void TIMER1_IRQHandler(void)
{	
 MDR_TIMER1->STATUS = ~0xFFFF;
	

}
