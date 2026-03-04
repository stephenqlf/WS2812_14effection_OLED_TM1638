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
#include "dma.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ws281x.h"
#include "TM1638.h"
#include "TM1638_platform.h"
#include "oldType.h"
#include <stdio.h>
#include "oled.h"
#include "bmp.h"
#include "delay.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define AUTO_CYCLE_TIME     5000    /* 每个效果显示 5 秒后自动切换 */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* ========== 按键映射表（根据实测数据） ========== */
typedef struct
{
    uint32_t scan_value;
    uint8_t  key_id;
} Key_Map_t;

static const Key_Map_t key_map[] =
{
    {0x00010000, 1},  /* 物理 K1 (最右侧) */
    {0x00040000, 2},  /* 物理 K2 (右数第 2) */
    {0x00100000, 3},  /* 物理 K3 (右数第 3) */
    {0x00400000, 4},  /* 物理 K4 (右数第 4) */
    {0x00020000, 5},  /* 物理 K5 (右数第 5) */
    {0x00080000, 6},  /* 物理 K6 (右数第 6) */
    {0x00200000, 7},  /* 物理 K7 (右数第 7) */
    {0x00800000, 8},  /* 物理 K8 (最左侧) */
    {0, 0}            /* 结束标记 */
};

/* 根据扫描值获取按键编号 */
uint8_t GetKeyID_FromScanValue(uint32_t scan_val)
{
    if (scan_val == 0) return 0;

    for (uint8_t i = 0; key_map[i].scan_value != 0; i++)
    {
        if (scan_val == key_map[i].scan_value)
        {
            return key_map[i].key_id;
        }
    }
    return 0;
}

/* 消抖变量 */
uint8_t key_stable_count = 0;
uint8_t key_last_value = 0;
uint8_t key_trigger_flag = 0;

/* LED 效果变量 */
uint8_t ledEffectType = 0;
uint8_t autoCycleEnable = 1;          /* 自动循环使能 (1=开启，0=手动) */
uint32_t autoCycleLastTime = 0;       /* 上次切换时间 */

/* TM1638 句柄（全局变量） */
TM1638_Handler_t TM1638_Handle = {0};

/* 效果名称表 (14 种效果) ← 第 4 项保持 "4-CHSE" 不变 */
const char *effect_names[] =
{
    "OFF   ",   /* 0: 关闭 */
    "1-RBOW",   /* 1: 彩虹 */
    "2-RBCY",   /* 2: 彩虹循环 */
    "3-BRTH",   /* 3: 呼吸灯 */
    "4-CHSE",   /* 4: 流水灯 ← 保持不变 */
    "5-2CHS",   /* 5: 双跑马 */
    "6-CMET",   /* 6: 彗星 */
    "7-TWNK",   /* 7: 星空 */
    "8-SCAN",   /* 8: 扫描 */
    "9-HRBT",   /* 9: 心跳 */
    "A-FILL",   /* 10: 填充 */
    "B-FADE",   /* 11: 颜色渐变 */
    "C-FIRE",   /* 12: 火焰 */
    "D-NRVL",   /* 13: 神经脉冲 */
    "E-STAR",   /* 14: 五角星 ← 新增 */
};

/* 切换到下一个效果 */
void Next_Effect(void)
{
    ledEffectType++;
    if (ledEffectType > 14)  /* ← 改为 14 */
    {
        ledEffectType = 1;
    }

    /* 根据效果类型切换 */
    switch(ledEffectType)
    {
    case 1:
        Effect_Switch(EFFECT_RAINBOW, 50);
        break;
    case 2:
        Effect_Switch(EFFECT_RAINBOW_CYCLE, 50);
        break;
    case 3:
        Effect_Switch(EFFECT_BREATHING, 50);
        break;
    case 4:
        Effect_Switch(EFFECT_CHASE, 50);
        break;
    case 5:
        Effect_Switch(EFFECT_DUAL_CHASE, 50);
        break;
    case 6:
        Effect_Switch(EFFECT_COMET, 50);
        break;
    case 7:
        Effect_Switch(EFFECT_TWINKLE, 80);
        break;
    case 8:
        Effect_Switch(EFFECT_SCANNER, 50);
        break;
    case 9:
        Effect_Switch(EFFECT_HEARTBEAT, 80);
        break;
    case 10:
        Effect_Switch(EFFECT_FILL, 50);
        break;
    case 11:
        Effect_Switch(EFFECT_COLOR_FADE, 50);
        break;
    case 12:
        Effect_Switch(EFFECT_FIRE, 50);
        break;
    case 13:
        Effect_Switch(EFFECT_NEURAL_PULSE, 50);
        break;
    case 14:
        Effect_Switch(EFFECT_PENTAGRAM_STAR, 40);
        break;  /* ← 五角星 */
    default:
        Effect_Switch(EFFECT_RAINBOW_CYCLE, 50);
        break;
    }

    /* 更新 TM1638 显示 */
    TM1638_SetMultipleDigit_CHAR(&TM1638_Handle, (uint8_t *)effect_names[ledEffectType], 0, 6);
    OLED_Clear();
    OLED_ShowString(25, 8, (unsigned char *)effect_names[ledEffectType], 16, 1); //文字显示
    OLED_Refresh(); //更新OLED显存
    printf("[AUTO] Switch to Effect %d: %s\r\n", ledEffectType, effect_names[ledEffectType]);
}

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
    MX_DMA_Init();
    MX_TIM4_Init();
    MX_USART1_UART_Init();
    /* USER CODE BEGIN 2 */

    TM1638_Platform_Init(&TM1638_Handle);
    TM1638_Init(&TM1638_Handle, TM1638DisplayTypeComCathode);
    TM1638_ConfigDisplay(&TM1638_Handle, 7, TM1638DisplayStateON);
    TM1638_SetMultipleDigit_CHAR(&TM1638_Handle, (uint8_t *)"HELLO ", 0, 6);

    //初始化oled显示
    OLED_Init();


    delay_ms(1000);

    //OLED_ShowChinese(u8 x,u8 y,u8 num,u8 size1,u8 mode)
    //x,y:起点坐标 num:汉字对应的序号 mode:0,反色显示;1,正常显示
    //	OLED_ShowChinese(0,32,0,16,1); //你
    //	OLED_ShowChinese(32,32,1,16,1);//好
    //	OLED_ShowChinese(64,32,2,16,1);//世
    //	OLED_ShowChinese(96,32,3,16,1);//界


    //OLED_ShowString(u8 x,u8 y,u8 *chr,u8 size1,u8 mode);
    //x,y:起点坐标 size1:字体大小 *chr:字符串起始地址 mode:0,反色显示;1,正常显示
    OLED_ShowString(0, 16, "HELLO WORLD!", 16, 1);
    printf("Start \n");

    //OLED_ShowNum(u8 x,u8 y,u32 num,u8 len,u8 size1,u8 mode);
    //x,y :起点坐标 num :要显示的数字 len :数字的位数 size:字体大小 mode:0,反色显示;1,正常显示
    //OLED_ShowNum(0,32,666,3,24,1);

    //OLED_Clear();
    //OLED_ShowPicture(u8 x,u8 y,u8 sizex,u8 sizey,u8 BMP[],u8 mode)
    //x,y：起点坐标 sizex,sizey,图片长宽 BMP[]：要写入的图片数组 mode:0,反色显示;1,正常显示
    //	OLED_ShowPicture(0,0,128,64,BMP4,0);

    HAL_Delay(1000);
    OLED_Clear();
    /* 初始化随机数种子 */
    srand(HAL_GetTick());

    /* 初始化 LED 效果系统 */
    Effect_Init();

    /* 启动第一个效果 (彩虹循环) ← 保持原样 */
    ledEffectType = 1;
    Effect_Switch(EFFECT_RAINBOW_CYCLE, 50);
    TM1638_SetMultipleDigit_CHAR(&TM1638_Handle, (uint8_t *)effect_names[1], 0, 6);
    OLED_Clear();
    OLED_ShowString(25, 8, (unsigned char *)effect_names[1], 16, 1); //文字显示：MPU6050
    OLED_Refresh(); //更新OLED显存
    autoCycleLastTime = HAL_GetTick();


    /* USER CODE END 2 */

    /* Infinite loop */
    /* USER CODE BEGIN WHILE */
    while (1)
    {
        /* USER CODE END WHILE */

        /* USER CODE BEGIN 3 */

        /* ========== 按键扫描 ========== */
        uint32_t keys = 0;
        TM1638_ScanKeys(&TM1638_Handle, &keys);
        uint8_t key_id = GetKeyID_FromScanValue(keys);

        /* 消抖处理 */
        if (key_id != 0)
        {
            if (key_id == key_last_value)
            {
                key_stable_count++;
                if (key_stable_count >= 3 && key_trigger_flag == 0)
                {
                    key_trigger_flag = 1;
                    printf("[KEY] Key %d Pressed!\r\n", key_id);

                    /* ========== 按键功能 - 效果切换 ========== */
                    switch(key_id)
                    {
                    case 1:  /* 彩虹效果 */
                        ledEffectType = 1;
                        Effect_Switch(EFFECT_RAINBOW, 50);
                        TM1638_SetMultipleDigit_CHAR(&TM1638_Handle, (uint8_t *)effect_names[1], 0, 6);
                        OLED_Clear();
                        OLED_ShowString(25, 8, (unsigned char *)effect_names[1], 16, 1); //文字显示：MPU6050
                        OLED_Refresh(); //更新OLED显存
                        autoCycleEnable = 0;
                        break;

                    case 2:  /* 彩虹循环效果 */
                        ledEffectType = 2;
                        Effect_Switch(EFFECT_RAINBOW_CYCLE, 50);
                        TM1638_SetMultipleDigit_CHAR(&TM1638_Handle, (uint8_t *)effect_names[2], 0, 6);
                        OLED_Clear();
                        OLED_ShowString(25, 8, (unsigned char *)effect_names[2], 16, 1); //文字显示：MPU6050
                        OLED_Refresh(); //更新OLED显存
                        autoCycleEnable = 0;
                        break;

                    case 3:  /* 呼吸灯效果 */
                        ledEffectType = 3;
                        Effect_Switch(EFFECT_BREATHING, 50);
                        TM1638_SetMultipleDigit_CHAR(&TM1638_Handle, (uint8_t *)effect_names[3], 0, 6);
                        OLED_Clear();
                        OLED_ShowString(25, 8, (unsigned char *)effect_names[3], 16, 1); //文字显示：MPU6050
                        OLED_Refresh(); //更新OLED显存
                        autoCycleEnable = 0;
                        break;

                    case 4:  /* 五角星效果 ← 只改这里：切换到第 14 种效果 */
                        ledEffectType = 14;
                        Effect_Switch(EFFECT_PENTAGRAM_STAR, 40);
                        TM1638_SetMultipleDigit_CHAR(&TM1638_Handle, (uint8_t *)effect_names[14], 0, 6);  /* 显示 E-STAR */
                        OLED_Clear();
                        OLED_ShowString(25, 8, (unsigned char *)effect_names[4], 16, 1); //文字显示：MPU6050
                        OLED_Refresh(); //更新OLED显存
                        autoCycleEnable = 0;
                        break;

                    case 5:  /* 双跑马效果 */
                        ledEffectType = 5;
                        Effect_Switch(EFFECT_DUAL_CHASE, 50);
                        TM1638_SetMultipleDigit_CHAR(&TM1638_Handle, (uint8_t *)effect_names[5], 0, 6);
                        OLED_Clear();
                        OLED_ShowString(25, 8, (unsigned char *)effect_names[5], 16, 1); //文字显示：MPU6050
                        OLED_Refresh(); //更新OLED显存
                        autoCycleEnable = 0;
                        break;

                    case 6:  /* 彗星效果 */
                        ledEffectType = 6;
                        Effect_Switch(EFFECT_COMET, 50);
                        TM1638_SetMultipleDigit_CHAR(&TM1638_Handle, (uint8_t *)effect_names[6], 0, 6);
                        OLED_Clear();
                        OLED_ShowString(25, 8, (unsigned char *)effect_names[6], 16, 1); //文字显示：MPU6050
                        OLED_Refresh(); //更新OLED显存
                        autoCycleEnable = 0;
                        break;

                    case 7:  /* 星空闪烁效果 */
                        ledEffectType = 7;
                        Effect_Switch(EFFECT_TWINKLE, 80);
                        TM1638_SetMultipleDigit_CHAR(&TM1638_Handle, (uint8_t *)effect_names[7], 0, 6);
                        OLED_Clear();
                        OLED_ShowString(25, 8, (unsigned char *)effect_names[7], 16, 1); //文字显示：MPU6050
                        OLED_Refresh(); //更新OLED显存
                        autoCycleEnable = 0;
                        break;

                    case 8:  /* 恢复自动循环 */
                        autoCycleEnable = 1;
                        autoCycleLastTime = HAL_GetTick();
                        TM1638_SetMultipleDigit_CHAR(&TM1638_Handle, (uint8_t *)"AUTO  ", 0, 6);
                        printf("[AUTO] Auto Cycle Restored!\r\n");
                        break;
                    }
                }
            }
            else
            {
                key_stable_count = 0;
            }
            key_last_value = key_id;
        }
        else
        {
            key_last_value = 0;
            key_stable_count = 0;
            key_trigger_flag = 0;
        }

        /* ========== 自动循环逻辑 ========== */
        if (autoCycleEnable)
        {
            if (HAL_GetTick() - autoCycleLastTime >= AUTO_CYCLE_TIME)
            {
                autoCycleLastTime = HAL_GetTick();
                Next_Effect();
            }
        }

        /* ========== 更新 LED 效果 ========== */
        Effect_Update();

        /* 小延时，控制扫描周期 */
        HAL_Delay(10);
    }
    /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /** Configure the main internal regulator output voltage
    */
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    /** Initializes the RCC Oscillators according to the specified parameters
    * in the RCC_OscInitTypeDef structure.
    */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 25;
    RCC_OscInitStruct.PLL.PLLN = 192;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 4;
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
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
    {
        Error_Handler();
    }
}

/* USER CODE BEGIN 4 */
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
    /* USER CODE BEGIN Error_Handler_Debug */
    __disable_irq();
    while (1)
    {
    }
    /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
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
    /* User can add his own implementation to report the file name and line number */
    /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
