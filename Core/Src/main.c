/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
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
#include "dac.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <stdio.h>
#include <math.h>
#include "ssd1306.h"
#include "pid_controller.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

// https://sekigon-gonnoc.github.io/web-serial-plotter/
#define SERIAL_PLOTTER_REFRESH_RATE 5 // ms
#define OLED_REFRESH_RATE 250 // ms
#define UPDATE_OLED 1

#define PWM_ARR 1000
#define PWM_MID_CCR 500

#define SAMPLING_TIME 0.1f
#define TIME_CONSTANT 0.5f
#define BETA_COEFF ( SAMPLING_TIME / TIME_CONSTANT )

#define PID_KP 2.0f
#define PID_KI 8.0f
#define PID_KD 0.0f  // OFF
#define PID_TAU 0.06f  // does not matter if OFF
#define CONTROL_SIGNAL_MAX 500.0f
#define CONTROL_SIGNAL_MIN -500.0f
#define REF_SPEED_MAX 81.0f // edges per second
#define REF_SPEED_MIN -81.0f
#define REF_SPEED_INCRENEMT 20.0f
#define REF_PRESET_STEPS 8
#define REF_PRESET_STEP_LENGTH 4000  // ms

#ifdef __GNUC__
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif /* __GNUC__ */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

uint32_t softTimerOLED;
char lcd_line[32];

uint32_t softTimerUART;
float systick_time;  // for serial plotter

uint32_t softTimerREF;
volatile uint32_t softTimerDebounce;
volatile uint8_t up_down_dir = 0;
volatile uint8_t preset_ref_sequence_flag = 1;
volatile float preset_ref_sequence[REF_PRESET_STEPS] =
{ 0, 40, 80, -80, -40, 0, 80, 0 };
uint8_t preset_idx = 0;

PID_t pid;

volatile uint16_t hal_sensor_edge_cnt = 0;
volatile float ref_speed;
volatile float motor_speed;
volatile float motor_speed_filtered;
volatile int16_t control_signal;
volatile uint16_t pwm_ccr = PWM_MID_CCR;
volatile uint16_t pwm_ccr_prev = PWM_MID_CCR;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

PUTCHAR_PROTOTYPE
{
	HAL_UART_Transmit(&huart2, (uint8_t*) &ch, 1, HAL_MAX_DELAY);
	return ch;
}

float LowPassFilter(float _in_lpf, float _beta_coeff);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{

	/* USER CODE BEGIN 1 */

	/* USER CODE END 1 */

	/* MCU Configuration--------------------------------------------------------*/

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();

	/* USER CODE BEGIN Init */

	/* USER CODE END Init */

	/* Configure the system clock */
	SystemClock_Config();

	/* USER CODE BEGIN SysInit */

	/* USER CODE END SysInit */

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_USART2_UART_Init();
	MX_I2C1_Init();
	MX_TIM1_Init();
	MX_TIM2_Init();
	MX_TIM6_Init();
	MX_DAC1_Init();
	/* USER CODE BEGIN 2 */

	HAL_TIM_Base_Start_IT(&htim6);  // control loop pacing

	HAL_TIM_Base_Start(&htim1);  // edge counting for speed calculation

	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, PWM_MID_CCR);
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2); // PWM_L
	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4, PWM_ARR - PWM_MID_CCR);
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4); // PWM_R

	HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);  // you can "send" sth to scope
	HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);  // you can "send" sth to scope

	ssd1306_Init();
	ssd1306_Fill(Black);
	ssd1306_SetCursor(20, 2);
	ssd1306_WriteString("ufnalski.edu.pl", Font_6x8, White);
	ssd1306_SetCursor(16, 12);
	ssd1306_WriteString("BMW F10 steering", Font_6x8, White);
	ssd1306_SetCursor(6, 22);
	ssd1306_WriteString("column adjust motor", Font_6x8, White);
	ssd1306_UpdateScreen();

	softTimerOLED = HAL_GetTick();
	softTimerUART = HAL_GetTick();
	softTimerREF = HAL_GetTick();

	PID_Init_Bartek_s_Lab(&pid, PID_KP, PID_KI, PID_KD, PID_TAU,
	CONTROL_SIGNAL_MIN, CONTROL_SIGNAL_MAX);

	/* USER CODE END 2 */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */

	while (1)
	{

		if (((HAL_GetTick() - softTimerREF) > REF_PRESET_STEP_LENGTH)
				&& (preset_ref_sequence_flag == 1))
		{
			softTimerREF = HAL_GetTick();

			preset_idx++;
			preset_idx %= REF_PRESET_STEPS;
			ref_speed = preset_ref_sequence[preset_idx];
		}

		if ((HAL_GetTick() - softTimerUART) > SERIAL_PLOTTER_REFRESH_RATE)
		{
			softTimerUART = HAL_GetTick();

			// Web Serial Plotter (sekigon-gonnoc)
			// https://github.com/sekigon-gonnoc/web-serial-plotter
			systick_time = ((float) HAL_GetTick()) / 1000.0f;
			printf(
					"Systick_time:%.3f,Ref_speed:%.2f,Angular_speed:%.2f,Angular_speed_filtered:%.2f,Control_signal:%d\r\n",
					systick_time,
					ref_speed * HAL_GPIO_ReadPin(SPEED_SELECT_GPIO_Port,
					SPEED_SELECT_Pin), motor_speed, motor_speed_filtered,
					control_signal);
		}

		if (((HAL_GetTick() - softTimerOLED) > OLED_REFRESH_RATE) && UPDATE_OLED)
		{
			softTimerOLED = HAL_GetTick();

			HAL_GPIO_TogglePin(LD3_GPIO_Port, LD3_Pin);

			ssd1306_Fill(Black);
			ssd1306_SetCursor(20, 2);
			ssd1306_WriteString("ufnalski.edu.pl", Font_6x8, White);
			ssd1306_SetCursor(16, 12);
			ssd1306_WriteString("BMW F10 steering", Font_6x8, White);
			ssd1306_SetCursor(6, 22);
			ssd1306_WriteString("column adjust motor", Font_6x8, White);
			ssd1306_SetCursor(6, 40);
			sprintf(lcd_line, "REF     = %.1f  ", ref_speed);
			ssd1306_WriteString(lcd_line, Font_6x8, White);
			ssd1306_SetCursor(6, 52);
			sprintf(lcd_line, "SPEED_F = %.1f  ", motor_speed_filtered);
			ssd1306_WriteString(lcd_line, Font_6x8, White);
			ssd1306_UpdateScreen();
		}
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
	}
	/* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void)
{
	RCC_OscInitTypeDef RCC_OscInitStruct =
	{ 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct =
	{ 0 };

	/** Configure the main internal regulator output voltage
	 */
	if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
	{
		Error_Handler();
	}

	/** Configure LSE Drive Capability
	 */
	HAL_PWR_EnableBkUpAccess();
	__HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSE
			| RCC_OSCILLATORTYPE_MSI;
	RCC_OscInitStruct.LSEState = RCC_LSE_ON;
	RCC_OscInitStruct.MSIState = RCC_MSI_ON;
	RCC_OscInitStruct.MSICalibrationValue = 0;
	RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
	RCC_OscInitStruct.PLL.PLLM = 1;
	RCC_OscInitStruct.PLL.PLLN = 40;
	RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
	RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
	RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
	{
		Error_Handler();
	}

	/** Enable MSI Auto calibration
	 */
	HAL_RCCEx_EnableMSIPLLMode();
}

/* USER CODE BEGIN 4 */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{

	if ((GPIO_Pin == WHITE_BUTTON_Pin)
			&& (HAL_GetTick() - softTimerDebounce > 200))
	{

		preset_ref_sequence_flag = 0;
		softTimerDebounce = HAL_GetTick();
		if (up_down_dir == 0)
		{
			if (ref_speed >= REF_SPEED_MIN + REF_SPEED_INCRENEMT)
			{
				ref_speed -= REF_SPEED_INCRENEMT;
			}
			else
			{
				up_down_dir = 1;
			}
		}
		else
		{
			if (REF_SPEED_MAX - ref_speed >= REF_SPEED_INCRENEMT)
			{
				ref_speed += REF_SPEED_INCRENEMT;
			}
			else
			{
				up_down_dir = 0;
			}
		}

	}

}

float LowPassFilter(float _in_lpf, float _beta_coeff)
{

	static float out_lpf = 0;
	if ((_in_lpf == INFINITY) || (_in_lpf == -INFINITY))
	{
		_in_lpf = 0;
	}
	out_lpf = _in_lpf * _beta_coeff + out_lpf * (1 - _beta_coeff);
	return out_lpf;

}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{

	if (htim->Instance == TIM6) // SAMPLING_TIME
	{
		hal_sensor_edge_cnt = TIM1->CNT;
		TIM1->CNT = 0;
		motor_speed = (float) hal_sensor_edge_cnt / SAMPLING_TIME;
		if (pwm_ccr_prev < PWM_MID_CCR)
		{
			motor_speed *= -1;
		}
		motor_speed_filtered = LowPassFilter(motor_speed, BETA_COEFF);

		control_signal = (int16_t) PID_Controller_Bartek_s_Lab(&pid,
				ref_speed * HAL_GPIO_ReadPin(SPEED_SELECT_GPIO_Port,
				SPEED_SELECT_Pin), motor_speed_filtered, SAMPLING_TIME);

		pwm_ccr = control_signal + PWM_MID_CCR;

		__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, pwm_ccr);
		__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4, PWM_ARR - pwm_ccr);

		pwm_ccr_prev = pwm_ccr;
	}

}
/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void)
{
	/* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1)
	{
	}
	/* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
