/**
  ******************************************************************************
  * @file    lcd_1986BE91.c
  * @author  Phyton Application Team
  * @version V2.0.0
  * @date    10.09.2010
  * @brief   This file provides all the LCD driver functions for 1986BE91_Rev0
  *          and 1986BE91_Rev1 evaluation boards (LCD is connected to EXT_BUS).
  ******************************************************************************
  * <br><br>
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, PHYTON SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTIAL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
  *
  * <h2><center>&copy; COPYRIGHT 2010 Phyton</center></h2>
  */

/* Includes ------------------------------------------------------------------*/
#include "lcd.h"
#include "..\hardw.h"
#include "types.h"
#if defined (USE_1986BE91_Rev0) || defined (USE_1986BE91_Rev1) || defined(USE_MDR1901VC1T)

/** @addtogroup __1986BE9x_Eval_Demo 1986BE9x Demonstration Example
  * @{
  */

/** @addtogroup LCD_Driver LCD Driver
  * @{
  */

/** @defgroup __1986BE91_LCD 1986BE91 evaluation boards specific
  * @{
  */

/** @defgroup __1986BE91_LCD_Private_Constants 1986BE91 LCD Private Constants
  * @{
  */


/** @} */ /* End of group __1986BE91_LCD_Private_Constants */

/** @defgroup __1986BE91_LCD_Private_Macros 1986BE91 LCD Private Macros
  * @{
  */

#define WAIT_BUSY           WhileStatus(LCD_BUSY_Msk)
#define WAIT_RESET          WhileStatus(LCD_RESET_Msk)
#define WAIT_ON             WhileStatus(LCD_ONOFF_Msk)

/** @} */ /* End of group __1986BE91_LCD_Private_Macros */

/** @defgroup __1986BE91_LCD_Variables 1986BE91 LCD Variables
  * @{
  */

/** @} */ /* End of group __1986BE91_LCD_Variables */

/** @defgroup __1986BE91_LCD_Private_Functions 1986BE91 LCD Private Functions
  * @{
  */

/* Private function prototypes -----------------------------------------------*/
static uint32_t GetStatus(void);
static void WhileStatus(uint32_t status);

static uint8_t lcd_cycle(uint8_t data)
{
	LCD_DATA_PORT->SETTX = data;
	LCD_DATA_PORT->CLRTX = data ^ 0xFF;
	PAUSE_SYSTICK(5);   // 5 is Ok for F_CLK=104MHz
	LCD_CLOCK_PORT->SETTX = LCD_CLOCK_PIN;
  PAUSE_SYSTICK(80);  // 80 is Ok for F_CLK=104MHz
	uint8_t rslt = LCD_DATA_PORT->RXTX;
  LCD_CLOCK_PORT->CLRTX = LCD_CLOCK_PIN;
	return rslt;
}

/* Private functions ---------------------------------------------------------*/

/*******************************************************************************
* Function Name  : ResetLCD
* Description    : Resets the LCD.
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
void ResetLCD(void)
{
	LCD_MRS_PORT->SETTX = LCD_MRS_PIN;
  LCD_MRS_PORT->CLRTX = LCD_MRS_PIN; 
  PAUSE_SYSTICK(2200); // 2100 is Ok for F_CLK=104MHz
	LCD_MRS_PORT->SETTX = LCD_MRS_PIN;
  WhileStatus(LCD_BUSY_Msk | LCD_RESET_Msk);
}

/*******************************************************************************
* Function Name  : SetCrystal
* Description    : Sets the current LCD crystal.
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
void SetLCDCrystal(LCD_Crystal num)
{
	if (num == LCD_CRYSTAL1) {
		LCD_E2_PORT->CLRTX = LCD_E2_PIN;
		LCD_E1_PORT->SETTX = LCD_E1_PIN;
	}
	else {
		LCD_E1_PORT->CLRTX = LCD_E1_PIN;
		LCD_E2_PORT->SETTX = LCD_E2_PIN;
	}
  WAIT_BUSY;
}

/*******************************************************************************
* Function Name  : WriteLCD_Cmd
* Description    : Writes command to the current LCD crystal.
* Input          : LCD command
* Output         : None
* Return         : None
*******************************************************************************/
void WriteLCD_Cmd(uint8_t val)
{
	LCD_A0_PORT->CLRTX = LCD_A0_PIN;
	LCD_NWE_PORT->CLRTX = LCD_NWE_PIN;
	LCD_DATA_PORT->OE |= 0x00FF; // output
	lcd_cycle(val);
	LCD_DATA_PORT->OE &= 0xFF00; // input
  WAIT_BUSY;
}

/*******************************************************************************
* Function Name  : WriteLCD_Data
* Description    : Writes data to the current LCD crystal.
* Input          : Data
* Output         : None
* Return         : None
*******************************************************************************/
void WriteLCD_Data(uint8_t val)
{
	LCD_A0_PORT->SETTX = LCD_A0_PIN;
	LCD_NWE_PORT->CLRTX = LCD_NWE_PIN;
	LCD_DATA_PORT->OE |= 0x00FF; // output
	lcd_cycle(val);
	LCD_DATA_PORT->OE &= 0xFF00; // input
  WAIT_BUSY;
}

/*******************************************************************************
* Function Name  : ReadLCD_Cmd
* Description    : Reads command from the current LCD crystal.
* Input          : None
* Output         : None
* Return         : LCD command
*******************************************************************************/
uint8_t ReadLCD_Cmd(void)
{
	LCD_A0_PORT->CLRTX = LCD_A0_PIN;
	LCD_NWE_PORT->SETTX = LCD_NWE_PIN;
	uint8_t rslt = lcd_cycle(0x00);
	return rslt;
}

/*******************************************************************************
* Function Name  : ReadLCD_Data
* Description    : Reads data from the current LCD crystal.
* Input          : None
* Output         : None
* Return         : LCD data
*******************************************************************************/
uint8_t ReadLCD_Data() 
{
	LCD_A0_PORT->SETTX = LCD_A0_PIN;
	LCD_NWE_PORT->SETTX = LCD_NWE_PIN;
	lcd_cycle(0x00);	/* First reading is necessary to get correct data */
  WAIT_BUSY; 

	LCD_A0_PORT->SETTX = LCD_A0_PIN;
	LCD_NWE_PORT->SETTX = LCD_NWE_PIN;
	uint8_t rslt = lcd_cycle(0x00);	
  WAIT_BUSY;
  return rslt;
}

/*******************************************************************************
* Function Name  : LCD_INIT
* Description    : Initializes all LCD crystals.
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
void LCD_INIT(void)
{
  uint32_t crystal;

  ResetLCD();

  for (crystal = LCD_CRYSTAL1; crystal < NUM_LCD_CRYSTALS; crystal++)
  {
    SetLCDCrystal((LCD_Crystal)crystal);
    WAIT_BUSY;
    LCD_ON;
    WAIT_ON;
    LCD_START_LINE(0);
  }
}

/*******************************************************************************
* Function Name  : LCD_CLS
* Description    : Clears the LCD screen.
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
void LCD_CLS(void)
{
  uint32_t i, j, crystal;

  for (crystal = LCD_CRYSTAL1; crystal < NUM_LCD_CRYSTALS; crystal++)
  {
    SetLCDCrystal((LCD_Crystal)crystal);
    WAIT_BUSY;
    LCD_OFF;
    LCD_SET_ADDRESS(0);
    for (i = 0; i < 8; i++)
    {
      LCD_SET_PAGE(i);
      for (j = 0; j < 64; j++)
      {
        WriteLCD_Data(0x00);
      }
    }
    LCD_ON;
  }
}

/*******************************************************************************
* Function Name  : GetStatus
* Description    : Returns the current LCD status.
* Input          : None
* Output         : None
* Return         : LCD status
*******************************************************************************/
static uint32_t GetStatus(void)
{
  uint32_t ret;

  ret = ReadLCD_Cmd();
  return ret;
}

/*******************************************************************************
* Function Name  : WhileStatus
* Description    : Wait until the specific LCD status changes.
* Input          : LCD status. This parameter can be one of the following
*                : values: LCD_BUSY, LCD_ONOFF, LCD_RESET.
* Output         : None
* Return         : None
*******************************************************************************/
static void WhileStatus(uint32_t status)
{

  uint32_t stat;
  for (stat = GetStatus(); (stat & status) != 0; stat = GetStatus())
  {
  }
}


/** @} */ /* End of group __1986BE91_LCD_Private_Functions */

/** @} */ /* End of group __1986BE91_LCD */

/** @} */ /* End of group __1986BE91_LCD_Driver */

/** @} */ /* End of group __1986BE9x_Eval_Demo */

#endif /* USE_1986BE91_Rev0 || USE_1986BE91_Rev1 */

/******************* (C) COPYRIGHT 2010 Phyton *********************************
*
* END OF FILE lcd_1986BE91.c */

