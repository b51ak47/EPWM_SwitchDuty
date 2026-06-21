/**************************************************************************//**
 * @file    main.c
 * @brief   使用 EPWM0 CH4(PB.1) 與 CH5(PB.0) 同時控制兩隻舵機自動來回擺動
 *****************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include "NuMicro.h"

/* 強制將 printf 導向 UART5 */
#undef DEBUG_PORT
#define DEBUG_PORT UART5

/* 複寫標準輸出函數，強制將 printf 導向 UART5 */
int fputc(int ch, FILE *stream)
{
    /* 遇到換行字元時，自動補上歸位字元 \r */
    if (ch == '\n') {
        uint8_t cr = '\r';
        UART_Write(UART5, &cr, 1);
    }
    UART_Write(UART5, (uint8_t *)&ch, 1);
    return ch;
}

static void SYS_Init(void)
{
    /* 解鎖受保護的暫存器 */
    SYS_UnlockReg();

    /*---------------------------------------------------------------------------------------------------------*/
    /* 系統時鐘設定                                                                                            */
    /*---------------------------------------------------------------------------------------------------------*/
    /* 啟用 PLL0 220MHZ (來自 HIRC)，並將系統時脈切換到 PLL0 */
    CLK_SetBusClock(CLK_SCLKSEL_SCLKSEL_APLL0, CLK_APLLCTL_APLLSRC_HIRC, FREQ_220MHZ);
    SystemCoreClockUpdate();

    /*---------------------------------------------------------------------------------------------------------*/
    /* UART5 設定                                                                                              */
    /*---------------------------------------------------------------------------------------------------------*/
    /* 1. 啟用 UART5 的時鐘 */
    CLK_EnableModuleClock(UART5_MODULE);
    /* 2. 設定 UART5 時鐘來源為 HIRC */
    CLK_SetModuleClock(UART5_MODULE, CLK_UARTSEL0_UART5SEL_HIRC, CLK_UARTDIV0_UART5DIV(1));
    /* 3. 設定多功能腳位: PB.4 (RXD), PB.5 (TXD) */
    SET_UART5_RXD_PB4();
    SET_UART5_TXD_PB5();

    /*---------------------------------------------------------------------------------------------------------*/
    /* EPWM0 設定 (變更為 CH4 與 CH5)                                                                          */
    /*---------------------------------------------------------------------------------------------------------*/
    /* 選擇 EPWM0 模組時鐘來源 */
    CLK_SetModuleClock(EPWM0_MODULE, CLK_EPWMSEL_EPWM0SEL_PCLK0, 0);
    /* 啟用 EPWM0 模組時鐘 */
    CLK_EnableModuleClock(EPWM0_MODULE);
    
    /* 啟用 GPIOB 時鐘 (PB.0 與 PB.1 需要) */
    CLK_EnableModuleClock(GPIOB_MODULE);
    
    /* 設定多功能腳位: PB.1 為 CH4, PB.0 為 CH5 */
    SET_EPWM0_CH4_PB1();
    SET_EPWM0_CH5_PB0();

    /* 上鎖受保護的暫存器 */
    SYS_LockReg();
}

int main(void)
{
    uint32_t u32HighTime_us = 1500; 
    uint32_t u32NewCMR = 0;

    /* 初始化系統時鐘與腳位 */
    SYS_Init();
    
    /* 初始化 UART5，Baud rate 設為 115200 */
    UART_Open(UART5, 115200);

    printf("\n\nCPU @ %dHz\n", SystemCoreClock);
    printf("+-------------------------------------------------------------------+\n");
    printf("|          EPWM Dual Servo Auto-Swing Control (UART5)               |\n");
    printf("+-------------------------------------------------------------------+\n");
    printf("  UART5 : PB.5 (TX), PB.4 (RX)\n");
    printf("  Servo 1 (CH4) : PB.1\n");
    printf("  Servo 2 (CH5) : PB.0\n");
    printf("\nSetting EPWM0 CH4 and CH5 to 50Hz (20ms period)...\n");

    /* 設定 EPWM0 通道 4 與 通道 5 頻率為 50Hz，初始 duty 為 0 */
    EPWM_ConfigOutputChannel(EPWM0, 4, 50, 0);
    EPWM_ConfigOutputChannel(EPWM0, 5, 50, 0);

    /* 取得底層計數器最大值 (CNR) */
    uint32_t u32CNR = EPWM_GET_CNR(EPWM0, 4);

    /* 啟用 EPWM0 通道 4 與 通道 5 的波形輸出 */
    EPWM_EnableOutput(EPWM0, EPWM_CH_4_MASK | EPWM_CH_5_MASK);
    
    /* 啟動 EPWM0 計數器開始輸出訊號 */
    EPWM_Start(EPWM0, EPWM_CH_4_MASK | EPWM_CH_5_MASK);

    printf("Starting auto swing loop (0 <-> 90 degrees)...\n");

    while (1)
    {
        /* ------------------ 步驟 1: 切換到 0 度 (500us 高電位) ------------------ */
        u32HighTime_us = 500;
        u32NewCMR = (u32CNR * u32HighTime_us) / 20000;
        
        /* 同時寫入 CH4 與 CH5 的比較暫存器 */
        EPWM_SET_CMR(EPWM0, 4, u32NewCMR);
        EPWM_SET_CMR(EPWM0, 5, u32NewCMR);
        printf("[PB.1 & PB.0] -> 0 Degree (500us)\n");
        
        /* 延遲 1 秒 (500ms * 2) */
        CLK_SysTickDelay(500000);
        CLK_SysTickDelay(500000);

        /* ------------------ 步驟 2: 切換到 90 度 (1500us 高電位) ------------------ */
        u32HighTime_us = 1500;
        u32NewCMR = (u32CNR * u32HighTime_us) / 20000;
        
        /* 同時寫入 CH4 與 CH5 的比較暫存器 */
        EPWM_SET_CMR(EPWM0, 4, u32NewCMR);
        EPWM_SET_CMR(EPWM0, 5, u32NewCMR);
        printf("[PB.1 & PB.0] -> 90 Degree (1500us)\n");
        
        /* 延遲 1 秒 (500ms * 2) */
        CLK_SysTickDelay(500000);
        CLK_SysTickDelay(500000);
    }
}