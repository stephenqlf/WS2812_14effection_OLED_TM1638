/**
  ******************************************************************************
  * @file           : ws281x.c
  * @brief          : WS281X LED Driver (14 Effects Complete)
  * @author         : SYEtronix Inc.
  * @version        : V1.9
  * @date           : 2026/02/21
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "ws281x.h"
#include "tim.h"
#include <stdlib.h>
#include <string.h>

/* Private variables ---------------------------------------------------------*/
uint16_t send_Buf[NUM];

/* 效果系统静态变量 */
static EffectType_t g_currentEffect = EFFECT_NONE;
static uint8_t g_effectWait = 50;
static uint8_t g_effectRunning = 0;
static uint32_t g_lastTick = 0;

static uint8_t s_breathBrightness = 0;
static int8_t s_breathDir = 1;
static uint16_t s_chasePos = 0;
static int16_t s_cometPos = 0;
static int16_t s_scannerPos = 0;
static int8_t s_scannerDir = 1;
static uint16_t s_fillCount = 0;
static uint16_t s_hue = 0;
static uint32_t s_twinkleColors[PIXEL_NUM] = {0};
static uint8_t s_heartStep = 0;
static uint32_t s_heartLastTick = 0;
static uint8_t s_fireHeat[PIXEL_NUM] = {0};

/* 神经脉冲变量 */
#define NEURAL_PULSE_COUNT    3
#define NEURAL_REFRACTORY     15
#define NEURAL_SPEED          2
static uint8_t s_neuralActive = 0;
static int16_t s_neuralPos[NEURAL_PULSE_COUNT] = {-1};
static int8_t s_neuralDir[NEURAL_PULSE_COUNT] = {0};
static uint8_t s_neuralRefractory[PIXEL_NUM] = {0};
static uint8_t s_neuralIntensity[PIXEL_NUM] = {0};

/* 8x8 矩阵 - 五角星变量 */
static uint8_t s_starX = 1;
static uint8_t s_starY = 1;
static int8_t s_starDirX = 1;
static int8_t s_starDirY = 1;
static uint8_t s_starBright = 100;
static int8_t s_starBrightDir = 2;

/* 5x5 五角星像素模板 */
static const uint8_t starTemplate[5][5] = {
    {0, 0, 1, 0, 0},
    {0, 1, 0, 1, 0},
    {1, 0, 0, 0, 1},
    {1, 1, 1, 1, 1},
    {0, 1, 0, 1, 0}
};

/* Private functions ---------------------------------------------------------*/

static uint8_t Check_Tick(uint32_t interval)
{
    uint32_t current = HAL_GetTick();
    if (current - g_lastTick >= interval)
    {
        g_lastTick = current;
        return 1;
    }
    return 0;
}

static void Clear_All(void)
{
    WS_CloseAll();
}

void WS_Load(void) 
{ 
    HAL_TIM_PWM_Start_DMA(&htim4, TIM_CHANNEL_1, (uint32_t*)send_Buf, NUM); 
}

void WS_CloseAll(void)
{
    uint16_t i;
    for (i = 0; i < PIXEL_NUM * 24; i++)
        send_Buf[i] = WS0;
    for (i = PIXEL_NUM * 24; i < NUM; i++)
        send_Buf[i] = 0;
    WS_Load();
}

void WS_WriteAll_RGB(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t i, j;
    uint8_t dat[24];
    for (i = 0; i < 8; i++) { dat[i] = ((n_G & 0x80) ? WS1 : WS0); n_G <<= 1; }
    for (i = 0; i < 8; i++) { dat[i + 8] = ((n_R & 0x80) ? WS1 : WS0); n_R <<= 1; }
    for (i = 0; i < 8; i++) { dat[i + 16] = ((n_B & 0x80) ? WS1 : WS0); n_B <<= 1; }
    for (i = 0; i < PIXEL_NUM; i++) {
        for (j = 0; j < 24; j++) send_Buf[i * 24 + j] = dat[j];
    }
    for (i = PIXEL_NUM * 24; i < NUM; i++) send_Buf[i] = 0;
    WS_Load();
}

uint32_t WS281x_Color(uint8_t red, uint8_t green, uint8_t blue) 
{ 
    return (uint32_t)green << 16 | (uint32_t)red << 8 | (uint32_t)blue; 
}

void WS281x_SetPixelColor(uint16_t n, uint32_t GRBColor)
{
    uint8_t i;
    if (n < PIXEL_NUM) {
        for (i = 0; i < 24; ++i)
            send_Buf[24 * n + i] = (((GRBColor << i) & 0X800000) ? WS1 : WS0);
    }
}

void WS281x_SetPixelRGB(uint16_t n, uint8_t red, uint8_t green, uint8_t blue)
{
    uint8_t i;
    if (n < PIXEL_NUM) {
        for (i = 0; i < 24; ++i)
            send_Buf[24 * n + i] = (((WS281x_Color(red, green, blue) << i) & 0X800000) ? WS1 : WS0);
    }
}

/* ==================== 效果函数 ==================== */

uint32_t Wheel(uint8_t WheelPos)
{
    WheelPos = 255 - WheelPos;
    if (WheelPos < 85) return WS281x_Color(255 - WheelPos * 3, 0, WheelPos * 3);
    if (WheelPos < 170) { WheelPos -= 85; return WS281x_Color(0, WheelPos * 3, 255 - WheelPos * 3); }
    WheelPos -= 170;
    return WS281x_Color(WheelPos * 3, 255 - WheelPos * 3, 0);
}

void rainbow(uint8_t wait)
{
    if (Check_Tick(wait)) {
        static uint8_t j = 0; j++;
        for (uint16_t i = 0; i < PIXEL_NUM; i++) WS281x_SetPixelColor(i, Wheel((i + j) & 255));
        WS_Load();
    }
}

void rainbowCycle(uint8_t wait)
{
    if (Check_Tick(wait)) {
        static uint8_t j = 0; j++;
        for (uint16_t i = 0; i < PIXEL_NUM; i++) WS281x_SetPixelColor(i, Wheel(((i * 256 / PIXEL_NUM) + j) & 255));
        WS_Load();
    }
}

void Effect_Breathing(uint8_t wait, uint32_t color)
{
    if (Check_Tick(wait)) {
        s_breathBrightness += s_breathDir;
        if (s_breathBrightness >= 150) { s_breathBrightness = 150; s_breathDir = -1; }
        else if (s_breathBrightness <= 5) { s_breathBrightness = 5; s_breathDir = 1; }
        uint8_t r = ((color >> 8) & 0xFF) * s_breathBrightness / 255;
        uint8_t g = ((color >> 16) & 0xFF) * s_breathBrightness / 255;
        uint8_t b = (color & 0xFF) * s_breathBrightness / 255;
        for (uint16_t i = 0; i < PIXEL_NUM; i++) WS281x_SetPixelRGB(i, r, g, b);
        WS_Load();
    }
}

void Effect_Chase(uint8_t wait, uint32_t color)
{
    if (Check_Tick(wait)) {
        Clear_All();
        WS281x_SetPixelColor(s_chasePos, color);
        WS_Load();
        s_chasePos = (s_chasePos + 1) % PIXEL_NUM;
    }
}

void Effect_DualChase(uint8_t wait, uint32_t c1, uint32_t c2)
{
    if (Check_Tick(wait)) {
        Clear_All();
        WS281x_SetPixelColor(s_chasePos, c1);
        WS281x_SetPixelColor(PIXEL_NUM - 1 - s_chasePos, c2);
        WS_Load();
        s_chasePos = (s_chasePos + 1) % (PIXEL_NUM / 2);
    }
}

void Effect_Comet(uint8_t wait, uint32_t color, uint8_t tail)
{
    if (Check_Tick(wait)) {
        Clear_All();
        uint8_t r = (color >> 8) & 0xFF, g = (color >> 16) & 0xFF, b = color & 0xFF;
        for (uint8_t i = 0; i < tail; i++) {
            if (s_cometPos - i >= 0) {
                uint8_t br = 255 - (i * (255 / tail));
                WS281x_SetPixelRGB(s_cometPos - i, r * br / 255, g * br / 255, b * br / 255);
            }
        }
        WS_Load();
        s_cometPos++;
        if (s_cometPos >= PIXEL_NUM + tail) s_cometPos = 0;
    }
}

void Effect_Twinkle(uint8_t wait, uint8_t dens)
{
    if (Check_Tick(wait)) {
        for (uint16_t i = 0; i < PIXEL_NUM; i++) {
            if ((rand() % 100) < dens) s_twinkleColors[i] = WS281x_Color(rand() % 256, rand() % 256, rand() % 256);
            else s_twinkleColors[i] = 0;
            WS281x_SetPixelColor(i, s_twinkleColors[i]);
        }
        WS_Load();
    }
}

void Effect_Scanner(uint8_t wait, uint32_t color, uint8_t w)
{
    if (Check_Tick(wait)) {
        Clear_All();
        for (uint8_t i = 0; i < w; i++) {
            int16_t p = s_scannerPos + i;
            if (p >= 0 && p < PIXEL_NUM) WS281x_SetPixelColor(p, color);
        }
        WS_Load();
        s_scannerPos += s_scannerDir;
        if (s_scannerPos >= PIXEL_NUM - w || s_scannerPos <= 0) s_scannerDir = -s_scannerDir;
    }
}

void Effect_Heartbeat(uint8_t wait, uint32_t color)
{
    static const uint8_t pat[] = {30, 30, 100, 30, 30, 100, 30, 30, 200};
    uint32_t cur = HAL_GetTick();
    if (cur - s_heartLastTick >= pat[s_heartStep] * wait / 100) {
        s_heartLastTick = cur;
        s_heartStep = (s_heartStep + 1) % 9;
        uint8_t br = (s_heartStep % 3 == 0) ? 255 : 50;
        uint8_t r = ((color >> 8) & 0xFF) * br / 255;
        uint8_t g = ((color >> 16) & 0xFF) * br / 255;
        uint8_t b = (color & 0xFF) * br / 255;
        for (uint16_t i = 0; i < PIXEL_NUM; i++) WS281x_SetPixelRGB(i, r, g, b);
        WS_Load();
    }
}

void Effect_Fill(uint8_t wait, uint32_t color, uint8_t rev)
{
    if (Check_Tick(wait)) {
        if (s_fillCount < PIXEL_NUM) {
            if (rev) WS281x_SetPixelColor(PIXEL_NUM - 1 - s_fillCount, color);
            else WS281x_SetPixelColor(s_fillCount, color);
            WS_Load();
            s_fillCount++;
        } else { s_fillCount = 0; Clear_All(); }
    }
}

void Effect_ColorFade(uint8_t wait)
{
    if (Check_Tick(wait)) {
        s_hue = (s_hue + 1) & 255;
        for (uint16_t i = 0; i < PIXEL_NUM; i++) WS281x_SetPixelColor(i, Wheel((s_hue + i * 3) & 255));
        WS_Load();
    }
}

/**
  * @brief  火焰效果 - 完整版
  */
void Effect_Fire(uint8_t wait)
{
    if (Check_Tick(wait))
    {
        /* 热量向上传播并衰减 */
        for (uint16_t i = 0; i < PIXEL_NUM - 1; i++)
        {
            s_fireHeat[i] = s_fireHeat[i + 1] * (180 + rand() % 76) / 255;
            if (rand() % 100 < 10) s_fireHeat[i] += (rand() % 50);
        }
        
        /* 底部产生热量 */
        if (rand() % 100 < 85)
        {
            s_fireHeat[0] = 220 + rand() % 35;
        }
        else
        {
            s_fireHeat[0] = s_fireHeat[0] * 3 / 4;
        }
        
        /* 顶部消散 */
        s_fireHeat[PIXEL_NUM - 1] = s_fireHeat[PIXEL_NUM - 1] * 2 / 3;
        
        /* 根据热量设置颜色 */
        for (uint16_t i = 0; i < PIXEL_NUM; i++)
        {
            uint8_t heat = s_fireHeat[i];
            
            if (heat > 20)
            {
                if (heat < 100)
                {
                    /* 红色 (低温) */
                    WS281x_SetPixelRGB(i, 255, heat * 180 / 255, 0);
                }
                else if (heat < 180)
                {
                    /* 橙色 (中温) */
                    WS281x_SetPixelRGB(i, 255, 100 + (heat - 100) * 155 / 80, (heat - 100) * 50 / 80);
                }
                else
                {
                    /* 黄色/白色 (高温) */
                    WS281x_SetPixelRGB(i, 255, 255, 50 + (heat - 180) * 205 / 75);
                }
            }
            else
            {
                WS281x_SetPixelRGB(i, 0, 0, 0);
            }
        }
        
        WS_Load();
    }
}

/**
  * @brief  神经脉冲效果
  */
void Effect_NeuralPulse(uint8_t wait)
{
    if (Check_Tick(wait))
    {
        /* 产生新脉冲 */
        if (s_neuralActive < NEURAL_PULSE_COUNT && rand() % 100 < 15)
        {
            for (uint8_t j = 0; j < NEURAL_PULSE_COUNT; j++)
            {
                if (s_neuralPos[j] < 0)
                {
                    s_neuralPos[j] = rand() % PIXEL_NUM;
                    s_neuralDir[j] = (rand() % 2 == 0) ? 1 : -1;
                    s_neuralActive++;
                    break;
                }
            }
        }
        
        /* 更新脉冲位置 */
        for (uint8_t j = 0; j < NEURAL_PULSE_COUNT; j++)
        {
            if (s_neuralPos[j] >= 0)
            {
                s_neuralPos[j] += s_neuralDir[j] * NEURAL_SPEED;
                
                if (s_neuralPos[j] < 0 || s_neuralPos[j] >= PIXEL_NUM)
                {
                    if (rand() % 2 == 0)
                    {
                        s_neuralDir[j] = -s_neuralDir[j];
                        s_neuralPos[j] = (s_neuralPos[j] < 0) ? 0 : PIXEL_NUM - 1;
                    }
                    else
                    {
                        s_neuralPos[j] = -1;
                        s_neuralActive--;
                    }
                }
                
                if (s_neuralPos[j] >= 0 && s_neuralPos[j] < PIXEL_NUM)
                {
                    uint16_t pos = s_neuralPos[j];
                    if (s_neuralRefractory[pos] == 0)
                    {
                        s_neuralIntensity[pos] = 255;
                        s_neuralRefractory[pos] = NEURAL_REFRACTORY;
                        if (pos > 0 && s_neuralRefractory[pos-1] == 0) s_neuralIntensity[pos-1] = 150;
                        if (pos < PIXEL_NUM-1 && s_neuralRefractory[pos+1] == 0) s_neuralIntensity[pos+1] = 150;
                    }
                    else
                    {
                        s_neuralIntensity[pos] = (s_neuralIntensity[pos] > 200) ? 255 : s_neuralIntensity[pos] + 55;
                    }
                }
            }
        }
        
        /* 更新 LED 状态 */
        for (uint16_t i = 0; i < PIXEL_NUM; i++)
        {
            if (s_neuralRefractory[i] > 0) s_neuralRefractory[i]--;
            if (s_neuralIntensity[i] > 5) s_neuralIntensity[i] -= 15;
            else s_neuralIntensity[i] = 0;
            
            if (s_neuralIntensity[i] > 0)
            {
                uint8_t intens = s_neuralIntensity[i];
                if (intens > 200) WS281x_SetPixelRGB(i, 100, 150, 255);
                else if (intens > 100) WS281x_SetPixelRGB(i, 0, 255, 200);
                else WS281x_SetPixelRGB(i, 255, 200, 0);
            }
            else
            {
                WS281x_SetPixelRGB(i, 0, 0, 10);
            }
        }
        
        WS_Load();
    }
}

/* ==================== 8x8 矩阵索引映射 ==================== */

static uint16_t GetMatrixIndex(uint8_t x, uint8_t y)
{
    if (y >= 8 || x >= 8) return 0xFFFF;
    /* 逐行排列 */
    return y * 8 + x;
}

static void SetMatrixPixel(uint8_t x, uint8_t y, uint8_t r, uint8_t g, uint8_t b)
{
    uint16_t idx = GetMatrixIndex(x, y);
    if (idx < PIXEL_NUM) {
        WS281x_SetPixelRGB(idx, r, g, b);
    }
}

/**
  * @brief  五角星游动效果
  */
void Effect_PentagramStar(uint8_t wait)
{
    if (Check_Tick(wait))
    {
        Clear_All();
        
        /* 移动位置 */
        s_starX += s_starDirX;
        s_starY += s_starDirY;
        
        /* 边界反弹 */
        if (s_starX >= 3) s_starDirX = -1;
        if (s_starX == 0) s_starDirX = 1;
        if (s_starY >= 3) s_starDirY = -1;
        if (s_starY == 0) s_starDirY = 1;
        
        /* 呼吸亮度 */
        s_starBright += s_starBrightDir;
        if (s_starBright >= 255) { s_starBright = 255; s_starBrightDir = -2; }
        else if (s_starBright <= 50) { s_starBright = 50; s_starBrightDir = 2; }
        
        /* 绘制五角星 */
        for (uint8_t row = 0; row < 5; row++)
        {
            for (uint8_t col = 0; col < 5; col++)
            {
                if (starTemplate[row][col] == 1)
                {
                    uint8_t px = s_starX + col;
                    uint8_t py = s_starY + row;
                    
                    if (px < 8 && py < 8)
                    {
                        SetMatrixPixel(px, py, s_starBright, (s_starBright * 200) / 255, 0);
                    }
                }
            }
        }
        
        WS_Load();
    }
}

/* ==================== 效果管理函数 ==================== */

void Effect_Init(void)
{
    uint8_t j;
    g_currentEffect = EFFECT_NONE;
    g_effectWait = 50;
    g_effectRunning = 0;
    g_lastTick = 0;
    
    s_breathBrightness = 0; s_breathDir = 1;
    s_chasePos = 0; s_cometPos = 0; s_scannerPos = 0; s_scannerDir = 1;
    s_fillCount = 0; s_hue = 0; s_heartStep = 0;
    
    memset(s_twinkleColors, 0, sizeof(s_twinkleColors));
    memset(s_fireHeat, 0, sizeof(s_fireHeat));
    
    s_neuralActive = 0;
    for (j = 0; j < NEURAL_PULSE_COUNT; j++) { s_neuralPos[j] = -1; s_neuralDir[j] = 0; }
    memset(s_neuralRefractory, 0, sizeof(s_neuralRefractory));
    memset(s_neuralIntensity, 0, sizeof(s_neuralIntensity));
    
    s_starX = 1; s_starY = 1;
    s_starDirX = 1; s_starDirY = 1;
    s_starBright = 100; s_starBrightDir = 2;
    
    Clear_All();
}

void Effect_Start(void) { g_effectRunning = 1; g_lastTick = HAL_GetTick(); }
void Effect_Stop(void) { g_effectRunning = 0; Clear_All(); }
void Effect_SetType(EffectType_t effect) { if (effect < EFFECT_MAX) g_currentEffect = effect; }
void Effect_SetWait(uint8_t wait) { g_effectWait = wait; }

void Effect_Update(void)
{
    if (!g_effectRunning) return;
    
    switch (g_currentEffect)
    {
        case EFFECT_NONE: Clear_All(); break;
        case EFFECT_RAINBOW: rainbow(g_effectWait); break;
        case EFFECT_RAINBOW_CYCLE: rainbowCycle(g_effectWait); break;
        case EFFECT_BREATHING: Effect_Breathing(g_effectWait, WS281x_Color(0, 255, 0)); break;
        case EFFECT_CHASE: Effect_Chase(g_effectWait, WS281x_Color(0, 0, 255)); break;
        case EFFECT_DUAL_CHASE: Effect_DualChase(g_effectWait, WS281x_Color(255, 0, 0), WS281x_Color(0, 0, 255)); break;
        case EFFECT_COMET: Effect_Comet(g_effectWait, WS281x_Color(0, 255, 255), 8); break;
        case EFFECT_TWINKLE: Effect_Twinkle(g_effectWait, 10); break;
        case EFFECT_SCANNER: Effect_Scanner(g_effectWait, WS281x_Color(255, 0, 0), 3); break;
        case EFFECT_HEARTBEAT: Effect_Heartbeat(g_effectWait, WS281x_Color(255, 0, 0)); break;
        case EFFECT_FILL: Effect_Fill(g_effectWait, WS281x_Color(0, 255, 0), 0); break;
        case EFFECT_COLOR_FADE: Effect_ColorFade(g_effectWait); break;
        case EFFECT_FIRE: Effect_Fire(g_effectWait); break;
        case EFFECT_NEURAL_PULSE: Effect_NeuralPulse(g_effectWait); break;
        case EFFECT_PENTAGRAM_STAR: Effect_PentagramStar(g_effectWait); break;
        default: Clear_All(); break;
    }
}

void Effect_Switch(EffectType_t effect, uint8_t wait)
{
    Effect_SetType(effect);
    Effect_SetWait(wait);
    Effect_Start();
}

/************************ (C) COPYRIGHT SYEtronix Inc. *****END OF FILE****/