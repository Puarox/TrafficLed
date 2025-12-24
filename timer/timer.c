#include "stdio.h"

#define PWMTIMER_BASE (0x7F006000)
#define TCFG0 (*((volatile unsigned long *)(PWMTIMER_BASE + 0x00)))
#define TCFG1 (*((volatile unsigned long *)(PWMTIMER_BASE + 0x04)))
#define TCON (*((volatile unsigned long *)(PWMTIMER_BASE + 0x08)))
#define TCNTB0 (*((volatile unsigned long *)(PWMTIMER_BASE + 0x0C)))
#define TCMPB0 (*((volatile unsigned long *)(PWMTIMER_BASE + 0x10)))
#define TCNTO0 (*((volatile unsigned long *)(PWMTIMER_BASE + 0x14)))
#define TINT_CSTAT (*((volatile unsigned long *)(PWMTIMER_BASE + 0x44)))

#define GPKCON0 (*((volatile unsigned long *)0x7F008800))
#define GPKDATA (*((volatile unsigned long *)0x7F008808))

#define VICOINTENABLE (*((volatile unsigned long *)0x71200010))
#define VICOINTSELECT (*((volatile unsigned long *)0x7120000C))
#define VICOADDRESS (*((volatile unsigned long *)0x71200F00))

typedef void (*isr)(void);

extern void asm_timer_irq();

// 全局变量，用于记录当前LED状态
static unsigned int led_state = 0;
static unsigned int led_pattern = 0x10; // 初始状态：LED1亮（GPK4）

void irq_init(void)
{
    /* 在中断控制器里使能timer0中断 */
    VICOINTENABLE |= (1 << 23);
    VICOINTSELECT = 0;
    
    isr **isr_array = (isr **)(0x7120015C);
    isr_array[0] = (isr *)asm_timer_irq;
    
    /* 将GPK4-GPK7配置为输出口 */
    GPKCON0 = 0x11110000;
    /* 初始状态：LED1亮 */
    GPKDATA = 0xE0; // 1110 0000，LED1亮，其他灭
}

// timer0中断的中断处理函数
void do_irq(void)
{
    unsigned long uTmp;
    
    // 跑马灯效果
    switch (led_state) {
        case 0: // LED1亮
            GPKDATA = 0xE0; // 1110 0000
            led_pattern = 0x10;
            break;
        case 1: // LED2亮
            GPKDATA = 0xD0; // 1101 0000
            led_pattern = 0x20;
            break;
        case 2: // LED3亮
            GPKDATA = 0xB0; // 1011 0000
            led_pattern = 0x40;
            break;
        case 3: // LED4亮
            GPKDATA = 0x70; // 0111 0000
            led_pattern = 0x80;
            break;
    }
    
    // 更新LED状态
    led_state = (led_state + 1) % 4;
    
    // 清timer0的中断状态寄存器
    uTmp = TINT_CSTAT;
    TINT_CSTAT = uTmp | (1 << 0); // 清除定时器0中断
    VICOADDRESS = 0x0;
}

// 初始化timer
void timer_init(unsigned long utimer, unsigned long uprescaler, 
                unsigned long udivider, unsigned long utcntb, 
                unsigned long utcmpb)
{
    unsigned long temp0;
    
    // 定时器的输入时钟 = PCLK / (prescaler value + 1) / divider value
    // 设置预分频系数
    temp0 = TCFG0;
    temp0 = (temp0 & (~(0xFF))) | ((uprescaler - 1) << 0);
    TCFG0 = temp0;
    
    // 设置分频系数
    temp0 = TCFG1;
    temp0 = (temp0 & (~(0xF << (4 * utimer)))) | (udivider << (4 * utimer));
    TCFG1 = temp0;
    
    // 设置定时器计数值（2秒定时）
    TCNTB0 = utcntb;
    TCMPB0 = utcmpb;
    
    // 手动更新
    TCON |= (1 << 1);
    // 清手动更新位
    TCON &= ~(1 << 1);
    
    // 自动加载和启动timer0
    TCON |= (1 << 0) | (1 << 3);
    
    // 使能timer0中断
    temp0 = TINT_CSTAT;
    temp0 = (temp0 & (~(1 << utimer))) | (1 << utimer);
    TINT_CSTAT = temp0;
}