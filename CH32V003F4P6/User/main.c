#include "debug.h"
// #include "ch32v00x_flash.h"
#include <stdlib.h>
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* Global define */
#define WARMUP_LED_TIME 100
#define THREAD_HOLD_VAL 40
#define NUM_ANALOG_SAMPLE 8
#define PWM_FREQ_HZ 1000   // 1 kHz


#define DRIVE_RED  PA1
#define DRIVE_GREEN  PD4 
#define DRIVE_BLUE  PD2
#define LIGHT_SIGNAL PA2

#define OUT_RED  PC7
#define OUT_GREEN  PC6
#define OUT_BLUE  PC0
#define OUT_SIGNAL  PD3
// C6  C7  D3 C0

#define MODE_SELECT PD0



/* Global Variable */
// vu8 val;
vu16 base = 0;
vu16 red = 0;
vu16 green = 0;
vu16 blue = 0;

uint32_t timer = 0;

volatile uint32_t tick_count = 0;

#define SENSOR_PWM_MODE 0
#define SENSOR_NORMAL_MODE 1

u8 mode = SENSOR_NORMAL_MODE;

/* TIM2 Interrupt Handler */
void TIM2_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void TIM2_IRQHandler(void)
{
    if(TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
    {
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
        tick_count++;
    }
}

void TIM2_Init(uint32_t freq_hz)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure = {0};
    NVIC_InitTypeDef NVIC_InitStructure = {0};

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    uint32_t timer_clock = SystemCoreClock;
    uint16_t prescaler   = (timer_clock / 10000) - 1; // down to 10kHz tick
    uint16_t period      = (10000 / freq_hz) - 1;     // set frequency

    TIM_TimeBaseInitStructure.TIM_Period = period;
    TIM_TimeBaseInitStructure.TIM_Prescaler = prescaler;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);

    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    TIM_Cmd(TIM2, ENABLE);
}

/*********************************************************************
 * @fn      ADC_Function_Init
 *
 * @brief   Initializes ADC collection.
 *
 * @return  none
 */
void ADC_Function_Init(void)
{
    ADC_InitTypeDef  ADC_InitStructure = {0};
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);   // PA2 ADC input
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
    RCC_ADCCLKConfig(RCC_PCLK2_Div8);

    // Configure PA2 as analog input (ADC channel 2)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    ADC_DeInit(ADC1);
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE; //must
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel = 1;
    ADC_Init(ADC1, &ADC_InitStructure);

    ADC_Cmd(ADC1, ENABLE);

    ADC_ResetCalibration(ADC1);
    while(ADC_GetResetCalibrationStatus(ADC1));
    ADC_StartCalibration(ADC1);
    while(ADC_GetCalibrationStatus(ADC1));
}


/* Read from ADC channel */
uint16_t analogRead()
{
    /* Select channel with sample time */
    // PA2
    ADC_RegularChannelConfig(ADC1, 0, 1, ADC_SampleTime_241Cycles);
    // ADC_RegularChannelConfig(ADC1, 2, 1, ADC_SampleTime_241Cycles);

    /* Start conversion */
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);

    /* Wait for completion */
    while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));

    /* Return result */
    return ADC_GetConversionValue(ADC1);
}

uint16_t analogReadAverage(uint8_t samples)
{
    uint32_t sum = 0;
    for(uint8_t i = 0; i < samples; i++) {
        sum += analogRead();
    }
    return (uint16_t)(sum / samples);
}

/*********************************************************************
 * @fn      USARTx_CFG
 *
 * @brief   Initializes the USART2 & USART3 peripheral.
 *
 * @return  none
 */
void USARTx_CFG(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure = {0};
    USART_InitTypeDef USART_InitStructure = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_USART1, ENABLE);

    /* USART1 TX-->D.5   RX-->D.6 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;

    USART_Init(USART1, &USART_InitStructure);
    USART_Cmd(USART1, ENABLE);
}

/*********************************************************************
 * @fn      GPIO_INIT
 *
 * @brief   Initializes GPIOA.0
 *
 * @return  none
 */
void GPIO_INIT(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;

    // DRIVE_BLUE PD2
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    // OUT RED
    // GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    // GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    // GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
    // GPIO_Init(GPIOC, &GPIO_InitStructure);

    // GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
    // GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    // DRIVE_GREEN PD4
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    //INPUT_MODE PD0
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; //INPUT PULLUP
    GPIO_Init(GPIOD, &GPIO_InitStructure);


    //DRIVE_RED PA1
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

}

// Timer and PWM init
void TIM1_PWM_RGB_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure = {0};
    TIM_OCInitTypeDef TIM_OCInitStructure = {0};

    // Enable clocks GPIO_Pin_6 unable to use
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO |RCC_APB2Periph_GPIOC |RCC_APB2Periph_GPIOD | RCC_APB2Periph_TIM1 , ENABLE);
    // GPIO_PinRemapConfig(GPIO_FullRemap_TIM1, ENABLE); // GPIO_Pin_7 GPIO_Pin_5
    GPIO_PinRemapConfig(GPIO_PartialRemap1_TIM1, ENABLE); // C6  C7  D3 C0
    // GPIO_PinRemapConfig(GPIO_PartialRemap2_TIM1, ENABLE);

    // Configure PC4, PC5, PC6, PC7 as Alternate Function Push-Pull (PWM outputs)
    // GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    // Timer base calculation
    // uint32_t timer_clk = SystemCoreClock; // 48 MHz typical
    uint16_t prescaler = 47;              // Timer tick = 1 MHz
    uint16_t arr = (1000000 / PWM_FREQ_HZ) - 1; // Auto-reload for 1 kHz

    TIM_TimeBaseInitStructure.TIM_Period = arr;
    TIM_TimeBaseInitStructure.TIM_Prescaler = prescaler;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseInitStructure);

    // PD3
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
    GPIO_Init( GPIOD, &GPIO_InitStructure );

    // Common PWM settings
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM2;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;

    // Initialize all 4 channels with 0% duty cycle
    TIM_OCInitStructure.TIM_Pulse = arr;
    TIM_OC1Init(TIM1, &TIM_OCInitStructure);
    TIM_OC2Init(TIM1, &TIM_OCInitStructure);
    TIM_OC3Init(TIM1, &TIM_OCInitStructure);
    TIM_OC4Init(TIM1, &TIM_OCInitStructure);

    // Enable preloads for smooth updates
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_OC4PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM1, ENABLE);

    TIM_CCPreloadControl(TIM1, ENABLE);//CCPC
    TIM_SelectCOM(TIM1, ENABLE);//CCUS

    // Enable PWM outputs
    TIM_Cmd(TIM1, ENABLE);

}


// Set RGB duty cycle (0-100%)
static inline void TIM1_SetDutyAll(uint8_t duty1, uint8_t duty2,
                                   uint8_t duty3, uint8_t duty4)
{
    uint16_t period = TIM1->ATRLR + 1;  // auto-reload + 1 = top count

    TIM1->CH2CVR = (uint32_t)period * (100-duty1) / 100;  // C6
    TIM1->CH1CVR = (uint32_t)period * (100-duty2) / 100;  // C7
    TIM1->CH3CVR = (uint32_t)period * (100-duty3) / 100;  // C0
    TIM1->CH4CVR = (uint32_t)period * (100-duty4) / 100;  // D3
 
}

void ledGreen(BitAction a){
    GPIO_WriteBit(GPIOD, GPIO_Pin_4, a);
}
void ledRed(BitAction a){
    GPIO_WriteBit(GPIOA, GPIO_Pin_1, a);
}
void ledBlue(BitAction a){
    GPIO_WriteBit(GPIOD, GPIO_Pin_2, a);
}

// void outRed(BitAction a){
//     GPIO_WriteBit(GPIOC, GPIO_Pin_6, a);
// }
// void outGreen(BitAction a){
//     GPIO_WriteBit(GPIOC, GPIO_Pin_5, a);
// }
// void outBlue(BitAction a){
//     GPIO_WriteBit(GPIOC, GPIO_Pin_4, a);
// }

/*********************************************************************
 * @fn      main
 *
 * @brief   Main program.
 *
 * @return  none
 */
int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();
    Delay_Init();
    // SysTick_Init();
    // TIM1_Init();
    TIM2_Init(10);
    

#if (SDI_PRINT == SDI_PR_OPEN)
    SDI_Printf_Enable();
#else
    USART_Printf_Init(115200);
#endif
    USARTx_CFG();
    printf("SystemClk:%d\r\n",SystemCoreClock);
    printf( "ChipID:%08x\r\n", DBGMCU_GetCHIPID() );

    GPIO_INIT();
    mode = GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_0) == Bit_SET;

    ADC_Function_Init();
    TIM1_PWM_RGB_Init();
    // while(1);

    // DMA_Tx_Init(DMA1_Channel1, (u32)&ADC1->RDATAR, (u32)TxBuf, 10);
    // DMA_Cmd(DMA1_Channel1, ENABLE);
    // ADC_RegularChannelConfig(ADC1, ADC_Channel_2, 1, ADC_SampleTime_241Cycles);
    // ADC_SoftwareStartConvCmd(ADC1, ENABLE);
    // Delay_Ms(50);
    // ADC_SoftwareStartConvCmd(ADC1, DISABLE);

    // u8 i = 0;
    
    uint32_t counter = 0;
    uint32_t max_counter = 0;
    uint32_t last_tick = 0;
    

    while(1)
    {
        
        // while(USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == RESET)
        // {
        //     /* waiting for receiving finish */
        // }
        // val = (USART_ReceiveData(USART1));
        // USART_SendData(USART1, ~val);
        // while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
        // {
        //     /* waiting for sending finish */
        // }
        // Delay_Ms(200);
        base = analogReadAverage(NUM_ANALOG_SAMPLE);

        ledBlue(1);
        Delay_Us(WARMUP_LED_TIME);
        blue = abs(analogReadAverage(NUM_ANALOG_SAMPLE) - base);
        ledBlue(0);

        ledGreen(1);
        Delay_Us(WARMUP_LED_TIME);
        green = abs(analogReadAverage(NUM_ANALOG_SAMPLE) - base); //(int) blue/2
        ledGreen(0);

        ledRed(1);
        Delay_Us(WARMUP_LED_TIME);
        red = abs(analogReadAverage(NUM_ANALOG_SAMPLE) - base);
        ledRed(0);
        
        Delay_Us(WARMUP_LED_TIME);


        counter+=1;

        // outRed(red > THREAD_HOLD_VAL);
        // outGreen(green > THREAD_HOLD_VAL);
        // outBlue(blue > THREAD_HOLD_VAL);
        
        // Delay_Ms(500);
        // TIM1_SetDutyAll(100, 0, 0, 0);
        // Delay_Ms(500);
        // TIM1_SetDutyAll(0, 100, 0, 0);
        // Delay_Ms(500);
        // TIM1_SetDutyAll(0, 0, 100, 0);
        // Delay_Ms(500);
        // TIM1_SetDutyAll(0, 0, 0, 100);
        // Delay_Ms(500);
        if(mode == SENSOR_PWM_MODE)
            TIM1_SetDutyAll(red, green, blue,  base);
        else{
            TIM1_SetDutyAll(red > THREAD_HOLD_VAL ? 100: 0, green > THREAD_HOLD_VAL ? 100: 0, blue > THREAD_HOLD_VAL ? 100: 0,  base);
        }

        if (tick_count != last_tick){
            last_tick = tick_count;
            max_counter = MAX(max_counter, counter*10);
            counter=0;
            printf("R%d G%d B%d base%d %d %d\r\n", red, green, blue, base, max_counter, mode);
        }

        // GPIO_WriteBit(GPIOC, GPIO_Pin_0, (i == 0));
        // Delay_Ms(250);
        // GPIO_WriteBit(GPIOD, GPIO_Pin_4, (i == 0));
        // Delay_Ms(250);
        // GPIO_WriteBit(GPIOA, GPIO_Pin_1, (i == 0));
        // Delay_Ms(250);
        // i = !i;

        // printf( "ChipID:%08x\r\n", DBGMCU_GetCHIPID() );
        // if (micros() - timer > 10000){
        //     timer = micros();
            
        // }
        // for(i = 0; i < 10; i++){
        //     printf("%04d ", TxBuf[i]);
        //     Delay_Ms(10);
        }

}
