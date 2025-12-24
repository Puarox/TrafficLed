#include "stdio.h"

void timer_init(unsigned long utimer, unsigned long uprescaler, 
                unsigned long udivider, unsigned long utcntb, 
                unsigned long utcmpb);
void irq_init(void);

int main(void)
{
    // 初始化中断
    irq_init();
    
    // 初始化定时器0
    // PCLK = 66.5MHz (假设值，根据实际时钟设置调整)
    // 预分频 = 65, 分频 = 16
    // 定时器频率 = 66.5MHz / (65+1) / 16 ≈ 62.5KHz
    // 2秒定时需要计数值 = 62.5KHz × 2 = 125000
    timer_init(0, 65, 4, 125000, 0);
    
    while (1) {
        // 主循环为空，所有工作在中断中完成
    }
    
    return 0;
}