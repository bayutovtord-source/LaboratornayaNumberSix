#include "hardw.h"
#if defined(USE_DSP)
#include "..\dsp_prj\Release\_test1_dsp_prg.h"
#endif


uint8_t uart_buf[128]; // size should be power of 2
uint8_t uart_buf_rdpos = 0;
volatile uint8_t uart_buf_wrpos = 0;


void hardw_init(void)
{
  /* Enable HSE */
  RST_CLK_HSEconfig(RST_CLK_HSE_ON);		// HSE_ON
  if (RST_CLK_HSEstatus() != SUCCESS)		// Ждем старта HSE
    while (1) {};

  /* CPU_C1_SEL = HSE */
  RST_CLK_CPU_PLLconfig(RST_CLK_CPU_PLLsrcHSEdiv1, RST_CLK_CPU_PLLmul10); // LL_out=80MHz
  RST_CLK_CPU_PLLcmd(ENABLE);
  if (RST_CLK_CPU_PLLstatus() != SUCCESS)
    while (1) {};

  /* CPU_C3_SEL = CPU_C2_SEL */
  RST_CLK_CPUclkPrescaler(RST_CLK_CPUclkDIV1);
  /* CPU_C2_SEL = PLL */
  RST_CLK_CPU_PLLuse(ENABLE);
  /* HCLK_SEL = CPU_C3_SEL */
  RST_CLK_CPUclkSelection(RST_CLK_CPUclkCPU_C3);	

  MDR_EEPROM->CMD = 0x0018;                                     // 3 такта ожидания Flash-памяти для частоты 75..100MHz

	// Init SysTick (used e.g. by LCD)
  SysTick->LOAD  = 0xFFFFFF;
  SysTick->CTRL  = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;                    
					
	// Set PORTs Clock
  RST_CLK_PCLKcmd(RST_CLK_PCLK_PORTA | RST_CLK_PCLK_PORTB | RST_CLK_PCLK_PORTC | RST_CLK_PCLK_PORTD | RST_CLK_PCLK_PORTE | RST_CLK_PCLK_PORTF, ENABLE);
	
	// Init LEDS
	PORT_InitTypeDef ps;
  PORT_StructInit(&ps);
	ps.PORT_Pin = (LED1_PIN | LED2_PIN | LED3_PIN | LED4_PIN | LED5_PIN | LED6_PIN | LED7_PIN | LED8_PIN);
  ps.PORT_OE = PORT_OE_OUT;
  ps.PORT_SPEED = PORT_SPEED_FAST; 
  ps.PORT_MODE = PORT_MODE_DIGITAL;
	PORT_Init(LED_PORT, &ps);
			
	// Init Joystick
  PORT_StructInit(&ps);
	ps.PORT_Pin = (UP_PIN | DOWN_PIN | LEFT_PIN | RIGHT_PIN | SEL_PIN);
  ps.PORT_MODE = PORT_MODE_DIGITAL;
	PORT_Init(KEYS_PORT, &ps);
	
	// Init UART
  PORT_StructInit(&ps);
	ps.PORT_Pin = (PORT_Pin_0 | PORT_Pin_1);
  ps.PORT_SPEED = PORT_SPEED_FAST;
  ps.PORT_MODE = PORT_MODE_DIGITAL;
  ps.PORT_FUNC = PORT_FUNC_ALTER;
	PORT_Init(MDR_PORTF, &ps);	// PORTF.0, PORTF.1

  RST_CLK_PCLKcmd(RST_CLK_PCLK_UART3, ENABLE);
  UART_BRGInit(MDR_UART3, UART_HCLKdiv1);
	UART_InitTypeDef us = {
		.UART_BaudRate = 115200,
		.UART_WordLength = UART_WordLength8b,
		.UART_StopBits = UART_StopBits1,
		.UART_Parity = UART_Parity_No,
		.UART_FIFOMode = UART_FIFO_OFF,
		.UART_HardwareFlowControl = UART_HardwareFlowControl_RXE | UART_HardwareFlowControl_TXE
	};
	UART_Init_Patched(MDR_UART3, &us);
	uart_purgerx();
	UART_ITConfig(MDR_UART3, UART_IT_RX, ENABLE);
	UART_Cmd(MDR_UART3, ENABLE);
	
  NVIC_EnableIRQ(UART3_IRQn);
	
	// Init ADC
  PORT_StructInit(&ps);
	ps.PORT_Pin = (PORT_Pin_5);
	PORT_Init(MDR_PORTD, &ps);	// PORTD.5

  RST_CLK_PCLKcmd(RST_CLK_PCLK_ADC, ENABLE);
  ADC_DeInit();
	ADC_InitTypeDef adcs;
  ADC_StructInit(&adcs);
  ADC_Init(&adcs);
	
	ADCx_InitTypeDef adcxs;
  ADCx_StructInit(&adcxs);
	adcxs.ADC_SamplingMode = ADC_SAMPLING_MODE_SINGLE_CONV;
	adcxs.ADC_ChannelNumber = ADC_CH_ADC5;
	adcxs.ADC_Prescaler = ADC_CLK_div_256; // sample time=Fclk/ADC_Prescaler/28 (500000 max)
  ADC1_Init(&adcxs);
	ADC1_Cmd(ENABLE);
	
	// Init Timer
  RST_CLK_PCLKcmd(RST_CLK_PCLK_TIMER1, ENABLE);
  TIMER_BRGInit(MDR_TIMER1, TIMER_HCLKdiv1);
	TIMER_CntInitTypeDef tmrs;
	TIMER_CntStructInit(&tmrs);
	tmrs.TIMER_Prescaler = 0; 
	//tmrs.TIMER_Period = 16000-1;
	
	// LL_out=80MHz
	// 1/80MHz=0,0000000125 с
	// fs=10000 Гц, T= 1/fs=1/10000 = 0,0001 c
	// 0,0000000125 с * 8000 = 0,0001 c
	tmrs.TIMER_Period = 8000;
	
	
	TIMER_CntInit(MDR_TIMER1, &tmrs);
	TIMER_Cmd(MDR_TIMER1, ENABLE);
  TIMER_ITConfig(MDR_TIMER1, TIMER_STATUS_CNT_ZERO, ENABLE);
	NVIC_EnableIRQ(TIMER1_IRQn);
	
	// Init DAC
	RST_CLK_PCLKcmd(RST_CLK_PCLK_DAC, ENABLE);
  PORT_StructInit(&ps);
	ps.PORT_Pin = (PORT_Pin_0);
	PORT_Init(MDR_PORTE, &ps); // PORTE.0

	DAC2_Init(DAC2_AVCC);
	DAC2_Cmd(ENABLE); 
	
	// Init LCD
	PORT_StructInit(&ps);
	ps.PORT_Pin = (PORT_Pin_0 | PORT_Pin_1 | PORT_Pin_2 | PORT_Pin_3 | PORT_Pin_4 | PORT_Pin_5 | PORT_Pin_6 | PORT_Pin_7);
	ps.PORT_SPEED = PORT_SPEED_FAST; 
	ps.PORT_MODE = PORT_MODE_DIGITAL;
  PORT_Init(MDR_PORTA, &ps);

  ps.PORT_Pin = PORT_Pin_4 | PORT_Pin_5 | PORT_Pin_11; // PORTE.4,PORTE.5,PORTE.11 - E1,E2,A0
	ps.PORT_SPEED = PORT_SPEED_FAST; 
	ps.PORT_OE = PORT_OE_OUT;
  PORT_Init(MDR_PORTE, &ps);

  ps.PORT_Pin = PORT_Pin_2; // PORTC.2 - /WE
  ps.PORT_SPEED = PORT_SPEED_FAST; 
  PORT_Init(MDR_PORTC, &ps);

  ps.PORT_Pin = PORT_Pin_7; // PORTC.7 - CLOCK (E)
  ps.PORT_SPEED = PORT_SPEED_FAST; // was PORT_SPEED_FAST
  PORT_Init(MDR_PORTC, &ps);

  ps.PORT_Pin = PORT_Pin_9; // PORTD.9 - MRS (RESET)
  ps.PORT_SPEED = PORT_SPEED_FAST; 
  PORT_Init(MDR_PORTD, &ps);
  LCD_MRS_PORT->SETTX = LCD_MRS_PIN;

  LCD_INIT();
	
#if defined(USE_DSP)
	dsp_init();
	dsp_clear_data_memory();
	dsp_download_program();
#endif
}

void waitKeyUp(int32_t key)
{
	int cntr = 0;
	do {
		PAUSE_SYSTICK(F_CLK/10);
		if ((PORT_ReadInputDataBit(KEYS_PORT, key)) == RESET) 
			cntr = 0;
		else 
			cntr += 1;
	} while (cntr != 5);
}

void uart_senddata(char *data, int32_t len)
{
	while (len--) {
		while (!UART_GetFlagStatus(MDR_UART3, UART_FLAG_TXFE))
			;
		UART_SendData(MDR_UART3, *data++);
	}
}

void uart_sendtext(char *data)
{
	while (*data) {
		while (!UART_GetFlagStatus(MDR_UART3, UART_FLAG_TXFE))
			;
		UART_SendData(MDR_UART3, *data++);
	}
}

void uart_purgerx(void)
{
	uart_buf_wrpos = uart_buf_rdpos;
}

int32_t uart_read()
{
	if (uart_buf_wrpos != uart_buf_rdpos) {
		int32_t rslt = uart_buf[uart_buf_rdpos];
		uart_buf_rdpos = (uart_buf_rdpos + 1) & (sizeof(uart_buf)-1);
		return rslt;
	}
	else
		return -1;
}

uint32_t uart_rvcount(void) 
{
	return (uart_buf_wrpos - uart_buf_rdpos) & (sizeof(uart_buf)-1);
}

void UART3_IRQHandler(void)
{
	uint32_t tmp_ris = MDR_UART3->RIS;
  MDR_UART3->ICR |= (tmp_ris & (~UART_IT_RX)); // Clear all pending bits except for UART_IT_RX
	uart_buf[uart_buf_wrpos] = UART_ReceiveData(MDR_UART3); // bits 11:8 are error flags
	uart_buf_wrpos = (uart_buf_wrpos + 1) & (sizeof(uart_buf)-1);
	if (uart_buf_wrpos == uart_buf_rdpos)                   // overload
		uart_buf_wrpos = (uart_buf_wrpos - 1) & (sizeof(uart_buf)-1);
}


// Данная функция - замена UART_Init из SPL, т.к. SPL до версии 2.0.3 включительно неверно инициализирует UART3
ErrorStatus UART_Init_Patched(MDR_UART_TypeDef* UARTx, UART_InitTypeDef* UART_InitStruct)
{
#define CR_FC_Mask                ((uint16_t)0xFF80)  /*!< UART CR Flow control Bits Mask */

#define FBRD_Fract_Mask           ((uint16_t)0x003F)  /*!< Fractional divider Mask */

#define UART1_BRG_Mask            ((uint32_t)0x0007)  /*!< UART1 clock divider Mask */
#define UART2_BRG_Mask            ((uint32_t)0x0700)  /*!< UART2 clock divider Mask */
#define UART2_BRG_Offs            ((uint32_t)0x0008)  /*!< UART2 clock divider Offset */

#if defined (USE_MDR1901VC1T)
    #define UART3_BRG_Mask            ((uint32_t)0x70000) /*!< UART3 clock divider Mask */
    #define UART3_BRG_Offs            ((uint32_t)0x0010)  /*!< UART3 clock divider Offset */
#endif /* #if defined (USE_MDR1901VC1T) */
	
    uint32_t tmpreg, cpuclock;
    uint32_t realspeed;
    uint32_t divider;
    uint32_t integerdivider;
    uint32_t fractionaldivider;
    int32_t speederror;
    RST_CLK_FreqTypeDef RST_CLK_Clocks;

    /* Check the parameters */
    assert_param(IS_UART_ALL_PERIPH(UARTx));
    assert_param(IS_UART_BAUDRATE(UART_InitStruct->UART_BaudRate));
    assert_param(IS_UART_WORD_LENGTH(UART_InitStruct->UART_WordLength));
    assert_param(IS_UART_STOPBITS(UART_InitStruct->UART_StopBits));
    assert_param(IS_UART_PARITY(UART_InitStruct->UART_Parity));
    assert_param(IS_UART_FIFOMODE(UART_InitStruct->UART_FIFOMode));
    assert_param(IS_UART_HARDWARE_FLOW_CONTROL(UART_InitStruct->UART_HardwareFlowControl));

    /* Configure the UART Baud Rate */
    RST_CLK_GetClocksFreq(&RST_CLK_Clocks);
    cpuclock = RST_CLK_Clocks.CPU_CLK_Frequency;
#if defined (USE_MDR1986VE3)
    if((UARTx == MDR_UART3) || (UARTx == MDR_UART4))
        tmpreg = MDR_RST_CLK->UART_SSP_CLOCK;
    else if((UARTx == MDR_UART1) || (UARTx == MDR_UART2))
#endif /* #if defined (USE_MDR1986VE3) */
        tmpreg = MDR_RST_CLK->UART_CLOCK;

    if (UARTx == MDR_UART1)
    {
        cpuclock /= (1 << (tmpreg & UART1_BRG_Mask));
    }
    else if (UARTx == MDR_UART2)
    {
        cpuclock /= (1 << ((tmpreg & UART2_BRG_Mask) >> UART2_BRG_Offs));
    }
#if defined (USE_MDR1986VE3) || defined (USE_MDR1901VC1T)
    else if (UARTx == MDR_UART3)
    {
        cpuclock /= (1 << ((tmpreg & UART3_BRG_Mask) >> UART3_BRG_Offs));
    }
#endif /* #if defined (USE_MDR1986VE3) || defined (USE_MDR1901VC1T) */
#if defined (USE_MDR1986VE3)
    else if (UARTx == MDR_UART4)
    {
        cpuclock /= (1 << ((tmpreg & UART2_BRG_Mask) >> UART4_BRG_Offs));
    }
#endif /* #if defined (USE_MDR1986VE3) */

    /* Determine the integer part */
    divider = cpuclock / (UART_InitStruct->UART_BaudRate >> 2);
    integerdivider = divider >> 6;
    /* Determine the fractional part */
    fractionaldivider = (divider & FBRD_Fract_Mask);
    /* Determine the speed error */
    realspeed = (cpuclock * 4) / ((integerdivider * 64) + fractionaldivider);
    speederror = ((realspeed - UART_InitStruct->UART_BaudRate) * 128)
            / UART_InitStruct->UART_BaudRate;

    if ((speederror > 2) || (speederror < -2))
    {
#if defined (MDR_LEGACY_SUPPORT) && (MDR_LEGACY_SUPPORT) == 153
        return BaudRateInvalid;
#else
        return ERROR;
#endif
    }

    /* Write UART Baud Rate */
    UARTx->IBRD = integerdivider;
    UARTx->FBRD = fractionaldivider;

    /* UART LCR_H configuration */
    /* Set the WLEN bits according to UART_WordLength value */
    /* Set STP2 bit according to UART_StopBits value */
    /* Set PEN, EPS and SPS bits according to UART_Parity value */
    /* Set FEN bit according to UART_FIFOMode value */
    tmpreg = UARTx->LCR_H;
    tmpreg |= UART_InitStruct->UART_WordLength | UART_InitStruct->UART_StopBits
            | UART_InitStruct->UART_Parity     | UART_InitStruct->UART_FIFOMode;
    UARTx->LCR_H = tmpreg;

    /* UART CR configuration */
    tmpreg = UARTx->CR;
    /* Clear UART CR Flow control bits */
    tmpreg &= ~CR_FC_Mask;
    /* Set UART CR Flow control bits */
    tmpreg |= UART_InitStruct->UART_HardwareFlowControl;
    /* Write to UART CR */
    UARTx->CR = tmpreg;

#if defined (MDR_LEGACY_SUPPORT) && (MDR_LEGACY_SUPPORT) == 153
    return BaudRateValid;
#else
    return SUCCESS;
#endif
}

#if defined(USE_DSP)
// _DDD
//void dsp_init(void) // from Internet
//{
//	MDR_RST_CLK->PER_CLOCK = 0xFFFFFFFF;
//  MDR_RST_CLK->DSP_CONTROL_STATUS = 0x001F;

//  MDR_RST_CLK->DSP_CLOCK = 0x0102; 
//  MDR_RST_CLK->DSP_CONTROL_STATUS = 0x8012;

//  MDR_RST_CLK->ADC_MCO_CLOCK = 0;
//  MDR_RST_CLK->ADC_MCO_CLOCK = (0b1UL<<17)|(0b1UL<<31)| (0x9UL << 24);
//  MDR_DSP_CORE->CLKCMD = 0xFFF8;

//  
//	MDR_AUDIO_IP->POWCTL = 0x00; 
//	MDR_AUDIO_IP->DACCTL = 0x0;  
//	MDR_AUDIO_IP->ADCCTL = 0x0;  

//	MDR_AUDIO_IP->ADCCTL = 0x0700|42; //INP2/INM2
//	MDR_AUDIO_IP->DACCTL = 0x8380|42; //обратная петля
//	MDR_AUDIO_IP->DACREG =0xFFFF;

//	MDR_AUDIO_IP->POWCTL = 0x07; 
//}

void dsp_init(void)
{
  RST_CLK_DSP_Selection(DSP_C1_CLOCK_HSE);
	RST_CLK_DSPPLLConfig(DSP_PLL_MUL10); 
	RST_CLK_DSPPLL_CMD(ENABLE);
	if (RST_CLK_DSP_PLLStatus() != SUCCESS)
    while (1) {};
	RST_CLK_DSP_PLLUse(ENABLE);
	RST_CLK_DSPPrescaler(DSP_PRESCALER1);
  RST_CLK_DSPCmd(ENABLE);
	// EnableDSP
	DSP_DeInit();						// Reset all DSP
	DSP_MEM_Cmd(ENABLE);		// memory
  DSP_PER_Cmd(ENABLE);		// periph
  DSP_RST_Cmd(ENABLE);		// enable common dsp (but not dsp cpu)
	while (DSP_GetStatus(DSP_FLAG_XF) == RESET) {};
	DSP_CLKPCLKCmd(DSP_CORE_CLKCMD_CDM | DSP_CORE_CLKCMD_CPM, ENABLE); // Enable programm-area clock, enable ram clock
	dsp_wait_write_op_complete();
	// EnableCoreDSP
	DSP_ReadBufferCmd(ENABLE); // Разрешение предвыборки чтения адресного пространства
	MDR_RST_CLK->DSP_CONTROL_STATUS |= RST_CLK_DSP_CONTROL_STATUS_HOLD; // штатный режим (нет запроса не остановку конвейера)
	DSP_CLKPCLKCmd(DSP_CORE_CLKCMD_CPU | DSP_CORE_CLKCMD_CDC, ENABLE);  // enable cpu clock and codec
}

void dsp_start_cpu(void)
{
	DSP_CPU_Cmd(ENABLE);		// enable dsp cpu
}

void dsp_clear_data_memory(void)
{
	for (uint16_t *ptr = (uint16_t*)DSP_DM_START_ADDR_FREE_AREA; ptr < (uint16_t*)DSP_PM_START_ADDR; ptr++)	
		*ptr = 0;
}

void dsp_download_block(uint32_t dest_address, uint32_t size, uint32_t src_address)
{
	uint32_t temp;
	uint16_t *ptr, *buffer;

	ptr = (uint16_t*)dest_address;
	buffer = (uint16_t*)src_address;

	for(temp = size; temp > 0; temp--)	
		*ptr++ = *buffer++;
}

void dsp_download_program(void)
{
#if	NUM_OF_SEC != 3
#error unexpected "NUM_OF_SEC" value
#else
	dsp_download_block(DSP_PM_ADDR(ADDRESS_SEG_00), SIZE_SEG_00, (uint32_t)(&Seg_00));
	dsp_download_block(DSP_PM_ADDR(ADDRESS_SEG_01), SIZE_SEG_01, (uint32_t)(&Seg_01));
	dsp_download_block(DSP_PM_ADDR(ADDRESS_SEG_02), SIZE_SEG_02, (uint32_t)(&Seg_02));
//	dsp_download_block(DSP_PM_ADDR(ADDRESS_SEG_03), SIZE_SEG_03, (uint32_t)(&Seg_03));
//	dsp_download_block(DSP_DM_ADDR(ADDRESS_SEG_04), SIZE_SEG_04, (uint32_t)(&Seg_04)); // в Data Memory может располагаться секция .const программы DSP
#endif	
	dsp_wait_write_op_complete();
}

void dsp_wait_write_op_complete(void) 
{
	while (DSP_GetStatus(DSP_FLAG_BRTRD) == RESET) {};
}
#endif
