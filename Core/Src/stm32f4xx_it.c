/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   Interrupt Service Routines.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2022 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_it.h"
#include "seg7.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "battleship.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/
extern HCD_HandleTypeDef hhcd_USB_OTG_FS;
extern TIM_HandleTypeDef htim7;
/* USER CODE BEGIN EV */

/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M4 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
  while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
  * @brief This function handles Pre-fetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
  /* USER CODE BEGIN SVCall_IRQn 0 */

  /* USER CODE END SVCall_IRQn 0 */
  /* USER CODE BEGIN SVCall_IRQn 1 */

  /* USER CODE END SVCall_IRQn 1 */
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
  /* USER CODE BEGIN PendSV_IRQn 0 */

  /* USER CODE END PendSV_IRQn 0 */
  /* USER CODE BEGIN PendSV_IRQn 1 */

  /* USER CODE END PendSV_IRQn 1 */
}

/**
  * @brief This function handles System tick timer.
  */
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */

if (Animate_On > 0)
{
	Delay_counter++;
	if (Delay_counter > Delay_msec)
	{
		Delay_counter = 0;
		Seven_Segment_Digit(7,*(Message_Pointer),0);
		Seven_Segment_Digit(6,*(Message_Pointer+1),0);
		Seven_Segment_Digit(5,*(Message_Pointer+2),0);
		Seven_Segment_Digit(4,*(Message_Pointer+3),0);
		Seven_Segment_Digit(3,*(Message_Pointer+4),0);
		Seven_Segment_Digit(2,*(Message_Pointer+5),0);
		Seven_Segment_Digit(1,*(Message_Pointer+6),0);
		Seven_Segment_Digit(0,*(Message_Pointer+7),0);
		Message_Pointer++;
		if ((Message_Pointer - Save_Pointer) >= (Message_Length-8)) Message_Pointer = Save_Pointer;

	}
}
  /* USER CODE END SysTick_IRQn 0 */
  HAL_IncTick();
  /* USER CODE BEGIN SysTick_IRQn 1 */

  /* USER CODE END SysTick_IRQn 1 */
}

/******************************************************************************/
/* STM32F4xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32f4xx.s).                    */
/******************************************************************************/

/**
  * @brief This function handles TIM7 global interrupt.
  */
// Frequency (Hz) and duration (ms)
typedef struct { unsigned frequency; unsigned duration; } audioNote;
static const audioNote hit[] = {
    {950, 12},
    {420, 15},
    {180, 25},
    {310, 12},
    {140, 30},
    {210, 20},
    {95, 45},
    {130, 25},
    {80, 60},
    {55, 100},
    {35, 120},
    {0, 0}
};
static const audioNote miss[] = {
    {1800, 10},
    {1400, 15},
    {1050, 20},
    {750, 20},
    {450, 30},
    {850, 15},
    {350, 25},
    {600, 15},
    {250, 40},
    {150, 50},
    {0, 0}
};
static const audioNote victory[] = {
    {392, 150},   // G4
    {523, 150},   // C5
    {523, 100},   // C5
    {659, 150},   // E5
    {784, 300},   // G5

    {659, 150},   // E5
    {523, 150},   // C5
    {587, 150},   // D5
    {392, 300},   // G4

    {440, 150},   // A4
    {523, 150},   // C5
    {698, 300},   // F5
    {659, 150},   // E5
    {587, 150},   // D5

    {392, 150},   // G4
    {523, 150},   // C5
    {659, 150},   // E5
    {784, 300},   // G5
    {1047, 600},  // C6

    {0, 0}
};
static const audioNote * volatile song;
static unsigned index, duration, counter;

// Start a sound safely
static void play_sound(const audioNote *audioNotes)
{
    uint32_t irq = __get_PRIMASK();
    __disable_irq();
    index = duration = counter = 0;
    GPIOD->BSRR = 1u << 16;
    song = audioNotes;
    __set_PRIMASK(irq);
}
void play_hit(void) { play_sound(hit); }
void play_miss(void) { play_sound(miss); }
void play_victory(void) { play_sound(victory); }
void stop_sound(void) { play_sound(0); }

static void audio_step(void)
{
    if (!song)
        return;

    if (!song[index].duration) {
        stop_sound();
        return;
    }

    if ((GPIOC->IDR & (1u << 15)) &&
        song[index].frequency) {

        if (++counter >= 10000u / song[index].frequency) {
            GPIOD->BSRR = (GPIOD->ODR & 1)
                         ? (1 << 16) : 1;
            counter = 0;
        }
    }
    else {
        GPIOD->BSRR = 1u << 16;
        counter = 0;
    }

    if (++duration >= song[index].duration * 20u) {
        index++;
        duration = counter = 0;
        GPIOD->BSRR = 1u << 16;
    }
}
void TIM7_IRQHandler(void)
{
//    TIM7->SR &= ~1u;

    audio_step();

    // Existing LED dimming code goes hereif (DIM_Enable > 0)
	// {
	// 	if (RED_BRT <= ramp)
	// 	{
	// 		GPIOD->ODR |= (1 << 15);
	// 	}
	// 	else
	// 	{
	// 		GPIOD->ODR &= ~(1 << 15);
	// 	}
	// 	if (BLUE_BRT <= ramp)
	// 	{
	// 		GPIOD->ODR |= (1 << 14);
	// 	}
	// 	else
	// 	{
	// 		GPIOD->ODR &= ~(1 << 14);
	// 	}
	// 	if (GREEN_BRT <= ramp)
	// 	{
	// 		GPIOD->ODR |= (1 << 13);
	// 	}
	// 	else
	// 	{
	// 		GPIOD->ODR &= ~(1 << 13);
	// 	}
	// }

    HAL_TIM_IRQHandler(&htim7);
}


/**
  * @brief This function handles USB On The Go FS global interrupt.
  */
void OTG_FS_IRQHandler(void)
{
  /* USER CODE BEGIN OTG_FS_IRQn 0 */

  /* USER CODE END OTG_FS_IRQn 0 */
  HAL_HCD_IRQHandler(&hhcd_USB_OTG_FS);
  /* USER CODE BEGIN OTG_FS_IRQn 1 */

  /* USER CODE END OTG_FS_IRQn 1 */
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
