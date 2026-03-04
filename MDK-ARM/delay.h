#ifndef __DELAY_H
#define __DELAY_H

#include "main.h" // 包含必要的 HAL 库头文件，获取 SystemCoreClock

#ifdef __cplusplus
extern "C" {
#endif

// 函数声明
void delay_init(void); // 修改：不再需要传入 SYSCLK，直接从 SystemCoreClock 获取
void delay_ms(uint32_t nms); // 修正：参数类型改为 uint32_t，以支持更大的延时值
void delay_us(uint32_t nus);

#ifdef __cplusplus
}
#endif

#endif /* __DELAY_H */




































