/**
  ******************************************************************************
  * @file           : ws281x.h
  * @brief          : WS281X LED Driver Header File
  * @author         : SYEtronix Inc.
  * @version        : V1.4
  * @date           : 2026/02/21
  * @attention      : 广州市胜意游乐设备有限公司
  *
  * <h2><center>&copy; Copyright (c) 2026 SYEtronix Inc.
  * 未经作者许可，不得用于其它任何用途
  * 版权所有，盗版必究。
  * Copyright(C) 广州市胜意游乐设备有限公司 SYEtronix Inc.
  * All rights reserved
  ******************************************************************************
  */

#ifndef _WS281X_H
#define _WS281X_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* ==================== 硬件配置 ==================== */
#define PIXEL_NUM       64                  /**< LED 灯珠数量 */
#define NUM             (24*PIXEL_NUM + 300) /**< 发送缓冲区大小 */
#define WS1             61                  /**< 逻辑 1 的 PWM 占空比值 */
#define WS0             28                  /**< 逻辑 0 的 PWM 占空比值 */

/* ==================== 全局变量 ==================== */
extern uint16_t send_Buf[NUM];              /**< DMA 发送缓冲区 */

/* ==================== 基础驱动函数 ==================== */
void WS_Load(void);                         /**< 启动 DMA 发送 */
void WS_CloseAll(void);                     /**< 关闭所有 LED */
void WS_WriteAll_RGB(uint8_t n_R, uint8_t n_G, uint8_t n_B);  /**< 所有 LED 设置同一 RGB 颜色 */

uint32_t WS281x_Color(uint8_t red, uint8_t green, uint8_t blue);  /**< 生成 GRB 颜色值 */
void WS281x_SetPixelColor(uint16_t n, uint32_t GRBColor);           /**< 设置单个像素颜色 (GRB 格式) */
void WS281x_SetPixelRGB(uint16_t n, uint8_t red, uint8_t green, uint8_t blue);  /**< 设置单个像素 RGB 颜色 */

/* ==================== 内置效果函数 ==================== */
uint32_t Wheel(uint8_t WheelPos);           /**< 色轮函数 */
void rainbow(uint8_t wait);                 /**< 彩虹效果 */
void rainbowCycle(uint8_t wait);            /**< 彩虹循环效果 */

/* ==================== 扩展效果系统 ==================== */
/** @brief 效果类型枚举 */
typedef enum
{
    EFFECT_NONE = 0,                        /**< 无效果，关闭所有 LED */
    EFFECT_RAINBOW,                         /**< 彩虹效果 - 整体颜色循环 */
    EFFECT_RAINBOW_CYCLE,                   /**< 彩虹循环 - 色带移动 */
    EFFECT_BREATHING,                       /**< 呼吸灯 - 明暗渐变 */
    EFFECT_CHASE,                           /**< 流水灯 - 单点移动 */
    EFFECT_DUAL_CHASE,                      /**< 双跑马灯 - 两端向中间 */
    EFFECT_COMET,                           /**< 彗星效果 - 带拖尾 */
    EFFECT_TWINKLE,                         /**< 随机闪烁 - 星空效果 */
    EFFECT_SCANNER,                         /**< 扫描效果 - 霹雳游侠 */
    EFFECT_HEARTBEAT,                       /**< 心跳效果 - 心跳节奏 */
    EFFECT_FILL,                            /**< 填充效果 - 逐渐填满 */
    EFFECT_COLOR_FADE,                      /**< 颜色渐变 - 平滑过渡 */
    EFFECT_FIRE,                            /**< 火焰效果 - 火焰模拟 */
    EFFECT_NEURAL_PULSE,                    /**< 神经脉冲 - 原创效果 */
	
	EFFECT_PENTAGRAM_STAR,      /* ← 新增：第 14 种效果 (二维五角星) */
	
    EFFECT_MAX                              /**< 效果数量标识 */
} EffectType_t;

/* 效果管理函数 */
void Effect_Init(void);                     /**< 初始化效果系统 */
void Effect_Start(void);                    /**< 启动效果 */
void Effect_Stop(void);                     /**< 停止效果 */
void Effect_Update(void);                   /**< 效果更新函数 (主循环调用) */
void Effect_SetType(EffectType_t effect);   /**< 设置效果类型 */
void Effect_SetWait(uint8_t wait);          /**< 设置刷新间隔 (ms) */
void Effect_Switch(EffectType_t effect, uint8_t wait);  /**< 快捷切换效果 */

/* 独立效果函数 */
void Effect_Breathing(uint8_t wait, uint32_t color);      /**< 呼吸灯 */
void Effect_Chase(uint8_t wait, uint32_t color);          /**< 流水灯 */
void Effect_DualChase(uint8_t wait, uint32_t color1, uint32_t color2);  /**< 双跑马灯 */
void Effect_Comet(uint8_t wait, uint32_t color, uint8_t tailLength);    /**< 彗星 */
void Effect_Twinkle(uint8_t wait, uint8_t density);       /**< 随机闪烁 */
void Effect_Scanner(uint8_t wait, uint32_t color, uint8_t width);       /**< 扫描 */
void Effect_Heartbeat(uint8_t wait, uint32_t color);      /**< 心跳 */
void Effect_Fill(uint8_t wait, uint32_t color, uint8_t reverse);        /**< 填充 */
void Effect_ColorFade(uint8_t wait);        /**< 颜色渐变 */
void Effect_Fire(uint8_t wait);             /**< 火焰 */
void Effect_NeuralPulse(uint8_t wait);      /**< 神经脉冲 */

#ifdef __cplusplus
}
#endif

#endif /* _WS281X_H */

/************************ (C) COPYRIGHT SYEtronix Inc. *****END OF FILE****/
