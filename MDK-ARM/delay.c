#include "delay.h"

static uint32_t fac_us = 0;  // us 延时倍乘数

void delay_init(void)
{
    // 计算每微秒需要的时钟周期数 (基于 HCLK)
    fac_us = SystemCoreClock / 1000000U;
}

// 辅助函数：执行核心的 SysTick 延时循环
static void systick_wait(uint32_t load_val) {
    if (load_val == 0) return; // 如果负载值为0，则不等待

    SysTick->LOAD = load_val;
    SysTick->VAL = 0x00;
    SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;

    // 等待计数器递减到0 (COUNTFLAG 标志被置位)
    while (!(SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk));

    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk; // 关闭 SysTick
}

void delay_us(uint32_t nus)
{
    systick_wait(nus * fac_us);
}

void delay_ms(uint32_t nms)
{
    // 直接调用 delay_us 来实现毫秒延时
    // 注意：如果 nms * 1000 * fac_us 可能溢出 uint32_t，则需要额外检查
    delay_us(nms * 1000U);
}
