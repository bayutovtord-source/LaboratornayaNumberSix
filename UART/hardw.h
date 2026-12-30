#ifndef __HARDW_H
#define __HARDW_H

#include "system_MDR1901VC1T.h"
#include "MDR32F9Qx_rst_clk.h"
#include "MDR32F9Qx_port.h"
#include "MDR32F9Qx_uart.h"
#include "MDR32F9Qx_adc.h"
#include "MDR32F9Qx_timer.h"
#include "MDR32F9Qx_dac.h"
#include "LCD\lcd.h"
#include "MDR32F9Qx_dsp.h"

#define F_CLK 80000000UL

#define LED1_PIN	PORT_Pin_8
#define LED2_PIN	PORT_Pin_9
#define LED3_PIN	PORT_Pin_10
#define LED4_PIN	PORT_Pin_11
#define LED5_PIN	PORT_Pin_12
#define LED6_PIN	PORT_Pin_13
#define LED7_PIN	PORT_Pin_14
#define LED8_PIN	PORT_Pin_15
#define LED_PORT	MDR_PORTB

#define UP_PIN		PORT_Pin_3
#define DOWN_PIN	PORT_Pin_4
#define LEFT_PIN	PORT_Pin_5
#define RIGHT_PIN	PORT_Pin_6
#define SEL_PIN		PORT_Pin_0
#define KEY1_PIN	UP_PIN
#define KEY2_PIN	DOWN_PIN
#define KEY3_PIN	LEFT_PIN
#define KEY4_PIN	RIGHT_PIN
#define KEYS_PORT	MDR_PORTC

#define LCD_DATA_PORT MDR_PORTA
#define LCD_DATA_PINS (PORT_Pin_0 | PORT_Pin_1 | PORT_Pin_2 | PORT_Pin_3 | PORT_Pin_4 | PORT_Pin_5 | PORT_Pin_6 | PORT_Pin_7)
#define LCD_E1_PORT 	MDR_PORTE
#define LCD_E1_PIN 		PORT_Pin_4
#define LCD_E2_PORT 	MDR_PORTE
#define LCD_E2_PIN 		PORT_Pin_5
#define LCD_A0_PORT 	MDR_PORTE
#define LCD_A0_PIN 		PORT_Pin_11
#define LCD_CLOCK_PORT MDR_PORTC
#define LCD_CLOCK_PIN PORT_Pin_7
#define LCD_NWE_PORT 	MDR_PORTC
#define LCD_NWE_PIN 	PORT_Pin_2
#define LCD_MRS_PORT 	MDR_PORTD
#define LCD_MRS_PIN 	PORT_Pin_9


void hardw_init(void);

void waitKeyUp(int32_t key);


ErrorStatus UART_Init_Patched(MDR_UART_TypeDef* UARTx, UART_InitTypeDef* UART_InitStruct);
void uart_senddata(char *data, int32_t len);
void uart_sendtext(char *data);
void uart_purgerx(void);
int32_t uart_read(void);
uint32_t uart_rvcount(void);

// адреса в памяти Cortex-процессора, соответствующий началу памяти данных DSP
#define DSP_DM_START_ADDR 0x30000000 						// размер 128кБайт
#define DSP_DM_START_ADDR_FREE_AREA 0x30000100
#define DSP_PM_START_ADDR 0x30020000						// размер 128кБайт
// вычисляет адрес в памяти Cortex-процессора, соответствующий адресу addr памяти данных DSP
#define DSP_DM_ADDR(addr) (DSP_DM_START_ADDR + ((addr) << 1))
// вычисляет адрес в памяти Cortex-процессора, соответствующий адресу addr памяти программ DSP
#define DSP_PM_ADDR(addr) (DSP_PM_START_ADDR + ((addr) << 1))
void dsp_init(void);
void dsp_start_cpu(void);
void dsp_clear_data_memory(void);
void dsp_download_block(uint32_t dest_address, uint32_t size, uint32_t src_address);
void dsp_download_program(void);
void dsp_wait_write_op_complete(void);


#endif
