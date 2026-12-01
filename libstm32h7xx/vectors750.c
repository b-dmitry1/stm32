#ifdef STM32H750xx

#include "vectors.inc"

// Prototypes
extern void Reset_Handler(void);
void WEAK NMI_Handler(void);
void WEAK HardFault_Handler(void);
void WEAK MemManage_Handler(void);
void WEAK BusFault_Handler(void);
void WEAK UsageFault_Handler(void);
void WEAK SVC_Handler(void);
void WEAK DebugMon_Handler(void);
void WEAK PendSV_Handler(void);
void WEAK SysTick_Handler(void);
void WEAK WWDG_IRQHandler(void);
void WEAK PVD_AVD_IRQHandler(void);
void WEAK TAMP_STAMP_IRQHandler(void);
void WEAK RTC_WKUP_IRQHandler(void);
void WEAK FLASH_IRQHandler(void);
void WEAK RCC_IRQHandler(void);
void WEAK EXTI0_IRQHandler(void);
void WEAK EXTI1_IRQHandler(void);
void WEAK EXTI2_IRQHandler(void);
void WEAK EXTI3_IRQHandler(void);
void WEAK EXTI4_IRQHandler(void);
void WEAK DMA1_Stream0_IRQHandler(void);
void WEAK DMA1_Stream1_IRQHandler(void);
void WEAK DMA1_Stream2_IRQHandler(void);
void WEAK DMA1_Stream3_IRQHandler(void);
void WEAK DMA1_Stream4_IRQHandler(void);
void WEAK DMA1_Stream5_IRQHandler(void);
void WEAK DMA1_Stream6_IRQHandler(void);
void WEAK ADC_IRQHandler(void);
void WEAK FDCAN1_IT0_IRQHandler(void);
void WEAK FDCAN2_IT0_IRQHandler(void);
void WEAK FDCAN1_IT1_IRQHandler(void);
void WEAK FDCAN2_IT1_IRQHandler(void);
void WEAK EXTI9_5_IRQHandler(void);
void WEAK TIM1_BRK_IRQHandler(void);
void WEAK TIM1_UP_IRQHandler(void);
void WEAK TIM1_TRG_COM_IRQHandler(void);
void WEAK TIM1_CC_IRQHandler(void);
void WEAK TIM2_IRQHandler(void);
void WEAK TIM3_IRQHandler(void);
void WEAK TIM4_IRQHandler(void);
void WEAK I2C1_EV_IRQHandler(void);
void WEAK I2C1_ER_IRQHandler(void);
void WEAK I2C2_EV_IRQHandler(void);
void WEAK I2C2_ER_IRQHandler(void);
void WEAK SPI1_IRQHandler(void);
void WEAK SPI2_IRQHandler(void);
void WEAK USART1_IRQHandler(void);
void WEAK USART2_IRQHandler(void);
void WEAK USART3_IRQHandler(void);
void WEAK EXTI15_10_IRQHandler(void);
void WEAK RTC_Alarm_IRQHandler(void);
void WEAK TIM8_BRK_TIM12_IRQHandler(void);
void WEAK TIM8_UP_TIM13_IRQHandler(void);
void WEAK TIM8_TRG_COM_TIM14_IRQHandler(void);
void WEAK TIM8_CC_IRQHandler(void);
void WEAK DMA1_Stream7_IRQHandler(void);
void WEAK FMC_IRQHandler(void);
void WEAK SDMMC1_IRQHandler(void);
void WEAK TIM5_IRQHandler(void);
void WEAK SPI3_IRQHandler(void);
void WEAK UART4_IRQHandler(void);
void WEAK UART5_IRQHandler(void);
void WEAK TIM6_DAC_IRQHandler(void);
void WEAK TIM7_IRQHandler(void);
void WEAK DMA2_Stream0_IRQHandler(void);
void WEAK DMA2_Stream1_IRQHandler(void);
void WEAK DMA2_Stream2_IRQHandler(void);
void WEAK DMA2_Stream3_IRQHandler(void);
void WEAK DMA2_Stream4_IRQHandler(void);
void WEAK ETH_IRQHandler(void);
void WEAK ETH_WKUP_IRQHandler(void);
void WEAK FDCAN_CAL_IRQHandler(void);
void WEAK DMA2_Stream5_IRQHandler(void);
void WEAK DMA2_Stream6_IRQHandler(void);
void WEAK DMA2_Stream7_IRQHandler(void);
void WEAK USART6_IRQHandler(void);
void WEAK I2C3_EV_IRQHandler(void);
void WEAK I2C3_ER_IRQHandler(void);
void WEAK OTG_HS_EP1_OUT_IRQHandler(void);
void WEAK OTG_HS_EP1_IN_IRQHandler(void);
void WEAK OTG_HS_WKUP_IRQHandler(void);
void WEAK OTG_HS_IRQHandler(void);
void WEAK DCMI_IRQHandler(void);
void WEAK CRYP_IRQHandler(void);
void WEAK HASH_RNG_IRQHandler(void);
void WEAK FPU_IRQHandler(void);
void WEAK UART7_IRQHandler(void);
void WEAK UART8_IRQHandler(void);
void WEAK SPI4_IRQHandler(void);
void WEAK SPI5_IRQHandler(void);
void WEAK SPI6_IRQHandler(void);
void WEAK SAI1_IRQHandler(void);
void WEAK LTDC_IRQHandler(void);
void WEAK LTDC_ER_IRQHandler(void);
void WEAK DMA2D_IRQHandler(void);
void WEAK SAI2_IRQHandler(void);
void WEAK QUADSPI_IRQHandler(void);
void WEAK LPTIM1_IRQHandler(void);
void WEAK CEC_IRQHandler(void);
void WEAK I2C4_EV_IRQHandler(void);
void WEAK I2C4_ER_IRQHandler(void);
void WEAK SPDIF_RX_IRQHandler(void);
void WEAK OTG_FS_EP1_OUT_IRQHandler(void);
void WEAK OTG_FS_EP1_IN_IRQHandler(void);
void WEAK OTG_FS_WKUP_IRQHandler(void);
void WEAK OTG_FS_IRQHandler(void);
void WEAK DMAMUX1_OVR_IRQHandler(void);
void WEAK HRTIM1_Master_IRQHandler(void);
void WEAK HRTIM1_TIMA_IRQHandler(void);
void WEAK HRTIM1_TIMB_IRQHandler(void);
void WEAK HRTIM1_TIMC_IRQHandler(void);
void WEAK HRTIM1_TIMD_IRQHandler(void);
void WEAK HRTIM1_TIME_IRQHandler(void);
void WEAK HRTIM1_FLT_IRQHandler(void);
void WEAK DFSDM1_FLT0_IRQHandler(void);
void WEAK DFSDM1_FLT1_IRQHandler(void);
void WEAK DFSDM1_FLT2_IRQHandler(void);
void WEAK DFSDM1_FLT3_IRQHandler(void);
void WEAK SAI3_IRQHandler(void);
void WEAK SWPMI1_IRQHandler(void);
void WEAK TIM15_IRQHandler(void);
void WEAK TIM16_IRQHandler(void);
void WEAK TIM17_IRQHandler(void);
void WEAK MDIOS_WKUP_IRQHandler(void);
void WEAK MDIOS_IRQHandler(void);
void WEAK JPEG_IRQHandler(void);
void WEAK MDMA_IRQHandler(void);
void WEAK SDMMC2_IRQHandler(void);
void WEAK HSEM1_IRQHandler(void);
void WEAK ADC3_IRQHandler(void);
void WEAK DMAMUX2_OVR_IRQHandler(void);
void WEAK BDMA_Channel0_IRQHandler(void);
void WEAK BDMA_Channel1_IRQHandler(void);
void WEAK BDMA_Channel2_IRQHandler(void);
void WEAK BDMA_Channel3_IRQHandler(void);
void WEAK BDMA_Channel4_IRQHandler(void);
void WEAK BDMA_Channel5_IRQHandler(void);
void WEAK BDMA_Channel6_IRQHandler(void);
void WEAK BDMA_Channel7_IRQHandler(void);
void WEAK COMP1_IRQHandler(void);
void WEAK LPTIM2_IRQHandler(void);
void WEAK LPTIM3_IRQHandler(void);
void WEAK LPTIM4_IRQHandler(void);
void WEAK LPTIM5_IRQHandler(void);
void WEAK LPUART1_IRQHandler(void);
void WEAK CRS_IRQHandler(void);
void WEAK ECC_IRQHandler(void);
void WEAK SAI4_IRQHandler(void);
void WEAK WAKEUP_PIN_IRQHandler(void);

// Default handlers
#pragma weak NMI_Handler = Default_Handler
#pragma weak HardFault_Handler = Default_Handler
#pragma weak MemManage_Handler = Default_Handler
#pragma weak BusFault_Handler = Default_Handler
#pragma weak UsageFault_Handler = Default_Handler
#pragma weak SVC_Handler = Default_Handler
#pragma weak DebugMon_Handler = Default_Handler
#pragma weak PendSV_Handler = Default_Handler
#pragma weak SysTick_Handler = Default_Handler
#pragma weak WWDG_IRQHandler = Default_Handler
#pragma weak PVD_AVD_IRQHandler = Default_Handler
#pragma weak TAMP_STAMP_IRQHandler = Default_Handler
#pragma weak RTC_WKUP_IRQHandler = Default_Handler
#pragma weak FLASH_IRQHandler = Default_Handler
#pragma weak RCC_IRQHandler = Default_Handler
#pragma weak EXTI0_IRQHandler = Default_Handler
#pragma weak EXTI1_IRQHandler = Default_Handler
#pragma weak EXTI2_IRQHandler = Default_Handler
#pragma weak EXTI3_IRQHandler = Default_Handler
#pragma weak EXTI4_IRQHandler = Default_Handler
#pragma weak DMA1_Stream0_IRQHandler = Default_Handler
#pragma weak DMA1_Stream1_IRQHandler = Default_Handler
#pragma weak DMA1_Stream2_IRQHandler = Default_Handler
#pragma weak DMA1_Stream3_IRQHandler = Default_Handler
#pragma weak DMA1_Stream4_IRQHandler = Default_Handler
#pragma weak DMA1_Stream5_IRQHandler = Default_Handler
#pragma weak DMA1_Stream6_IRQHandler = Default_Handler
#pragma weak ADC_IRQHandler = Default_Handler
#pragma weak FDCAN1_IT0_IRQHandler = Default_Handler
#pragma weak FDCAN2_IT0_IRQHandler = Default_Handler
#pragma weak FDCAN1_IT1_IRQHandler = Default_Handler
#pragma weak FDCAN2_IT1_IRQHandler = Default_Handler
#pragma weak EXTI9_5_IRQHandler = Default_Handler
#pragma weak TIM1_BRK_IRQHandler = Default_Handler
#pragma weak TIM1_UP_IRQHandler = Default_Handler
#pragma weak TIM1_TRG_COM_IRQHandler = Default_Handler
#pragma weak TIM1_CC_IRQHandler = Default_Handler
#pragma weak TIM2_IRQHandler = Default_Handler
#pragma weak TIM3_IRQHandler = Default_Handler
#pragma weak TIM4_IRQHandler = Default_Handler
#pragma weak I2C1_EV_IRQHandler = Default_Handler
#pragma weak I2C1_ER_IRQHandler = Default_Handler
#pragma weak I2C2_EV_IRQHandler = Default_Handler
#pragma weak I2C2_ER_IRQHandler = Default_Handler
#pragma weak SPI1_IRQHandler = Default_Handler
#pragma weak SPI2_IRQHandler = Default_Handler
#pragma weak USART1_IRQHandler = Default_Handler
#pragma weak USART2_IRQHandler = Default_Handler
#pragma weak USART3_IRQHandler = Default_Handler
#pragma weak EXTI15_10_IRQHandler = Default_Handler
#pragma weak RTC_Alarm_IRQHandler = Default_Handler
#pragma weak TIM8_BRK_TIM12_IRQHandler = Default_Handler
#pragma weak TIM8_UP_TIM13_IRQHandler = Default_Handler
#pragma weak TIM8_TRG_COM_TIM14_IRQHandler = Default_Handler
#pragma weak TIM8_CC_IRQHandler = Default_Handler
#pragma weak DMA1_Stream7_IRQHandler = Default_Handler
#pragma weak FMC_IRQHandler = Default_Handler
#pragma weak SDMMC1_IRQHandler = Default_Handler
#pragma weak TIM5_IRQHandler = Default_Handler
#pragma weak SPI3_IRQHandler = Default_Handler
#pragma weak UART4_IRQHandler = Default_Handler
#pragma weak UART5_IRQHandler = Default_Handler
#pragma weak TIM6_DAC_IRQHandler = Default_Handler
#pragma weak TIM7_IRQHandler = Default_Handler
#pragma weak DMA2_Stream0_IRQHandler = Default_Handler
#pragma weak DMA2_Stream1_IRQHandler = Default_Handler
#pragma weak DMA2_Stream2_IRQHandler = Default_Handler
#pragma weak DMA2_Stream3_IRQHandler = Default_Handler
#pragma weak DMA2_Stream4_IRQHandler = Default_Handler
#pragma weak ETH_IRQHandler = Default_Handler
#pragma weak ETH_WKUP_IRQHandler = Default_Handler
#pragma weak FDCAN_CAL_IRQHandler = Default_Handler
#pragma weak DMA2_Stream5_IRQHandler = Default_Handler
#pragma weak DMA2_Stream6_IRQHandler = Default_Handler
#pragma weak DMA2_Stream7_IRQHandler = Default_Handler
#pragma weak USART6_IRQHandler = Default_Handler
#pragma weak I2C3_EV_IRQHandler = Default_Handler
#pragma weak I2C3_ER_IRQHandler = Default_Handler
#pragma weak OTG_HS_EP1_OUT_IRQHandler = Default_Handler
#pragma weak OTG_HS_EP1_IN_IRQHandler = Default_Handler
#pragma weak OTG_HS_WKUP_IRQHandler = Default_Handler
#pragma weak OTG_HS_IRQHandler = Default_Handler
#pragma weak DCMI_IRQHandler = Default_Handler
#pragma weak CRYP_IRQHandler = Default_Handler
#pragma weak HASH_RNG_IRQHandler = Default_Handler
#pragma weak FPU_IRQHandler = Default_Handler
#pragma weak UART7_IRQHandler = Default_Handler
#pragma weak UART8_IRQHandler = Default_Handler
#pragma weak SPI4_IRQHandler = Default_Handler
#pragma weak SPI5_IRQHandler = Default_Handler
#pragma weak SPI6_IRQHandler = Default_Handler
#pragma weak SAI1_IRQHandler = Default_Handler
#pragma weak LTDC_IRQHandler = Default_Handler
#pragma weak LTDC_ER_IRQHandler = Default_Handler
#pragma weak DMA2D_IRQHandler = Default_Handler
#pragma weak SAI2_IRQHandler = Default_Handler
#pragma weak QUADSPI_IRQHandler = Default_Handler
#pragma weak LPTIM1_IRQHandler = Default_Handler
#pragma weak CEC_IRQHandler = Default_Handler
#pragma weak I2C4_EV_IRQHandler = Default_Handler
#pragma weak I2C4_ER_IRQHandler = Default_Handler
#pragma weak SPDIF_RX_IRQHandler = Default_Handler
#pragma weak OTG_FS_EP1_OUT_IRQHandler = Default_Handler
#pragma weak OTG_FS_EP1_IN_IRQHandler = Default_Handler
#pragma weak OTG_FS_WKUP_IRQHandler = Default_Handler
#pragma weak OTG_FS_IRQHandler = Default_Handler
#pragma weak DMAMUX1_OVR_IRQHandler = Default_Handler
#pragma weak HRTIM1_Master_IRQHandler = Default_Handler
#pragma weak HRTIM1_TIMA_IRQHandler = Default_Handler
#pragma weak HRTIM1_TIMB_IRQHandler = Default_Handler
#pragma weak HRTIM1_TIMC_IRQHandler = Default_Handler
#pragma weak HRTIM1_TIMD_IRQHandler = Default_Handler
#pragma weak HRTIM1_TIME_IRQHandler = Default_Handler
#pragma weak HRTIM1_FLT_IRQHandler = Default_Handler
#pragma weak DFSDM1_FLT0_IRQHandler = Default_Handler
#pragma weak DFSDM1_FLT1_IRQHandler = Default_Handler
#pragma weak DFSDM1_FLT2_IRQHandler = Default_Handler
#pragma weak DFSDM1_FLT3_IRQHandler = Default_Handler
#pragma weak SAI3_IRQHandler = Default_Handler
#pragma weak SWPMI1_IRQHandler = Default_Handler
#pragma weak TIM15_IRQHandler = Default_Handler
#pragma weak TIM16_IRQHandler = Default_Handler
#pragma weak TIM17_IRQHandler = Default_Handler
#pragma weak MDIOS_WKUP_IRQHandler = Default_Handler
#pragma weak MDIOS_IRQHandler = Default_Handler
#pragma weak JPEG_IRQHandler = Default_Handler
#pragma weak MDMA_IRQHandler = Default_Handler
#pragma weak SDMMC2_IRQHandler = Default_Handler
#pragma weak HSEM1_IRQHandler = Default_Handler
#pragma weak ADC3_IRQHandler = Default_Handler
#pragma weak DMAMUX2_OVR_IRQHandler = Default_Handler
#pragma weak BDMA_Channel0_IRQHandler = Default_Handler
#pragma weak BDMA_Channel1_IRQHandler = Default_Handler
#pragma weak BDMA_Channel2_IRQHandler = Default_Handler
#pragma weak BDMA_Channel3_IRQHandler = Default_Handler
#pragma weak BDMA_Channel4_IRQHandler = Default_Handler
#pragma weak BDMA_Channel5_IRQHandler = Default_Handler
#pragma weak BDMA_Channel6_IRQHandler = Default_Handler
#pragma weak BDMA_Channel7_IRQHandler = Default_Handler
#pragma weak COMP1_IRQHandler = Default_Handler
#pragma weak LPTIM2_IRQHandler = Default_Handler
#pragma weak LPTIM3_IRQHandler = Default_Handler
#pragma weak LPTIM4_IRQHandler = Default_Handler
#pragma weak LPTIM5_IRQHandler = Default_Handler
#pragma weak LPUART1_IRQHandler = Default_Handler
#pragma weak CRS_IRQHandler = Default_Handler
#pragma weak ECC_IRQHandler = Default_Handler
#pragma weak SAI4_IRQHandler = Default_Handler
#pragma weak WAKEUP_PIN_IRQHandler = Default_Handler

__attribute__((used, section(".isr_vector")))
static void (* const vectors[]) (void) =
{
	(void*)&stack[STACK_SIZE],
	Reset_Handler,
	NMI_Handler,
	HardFault_Handler,
	MemManage_Handler,
	BusFault_Handler,
	UsageFault_Handler,
	0,0,0,0,
	SVC_Handler,
	DebugMon_Handler,
	0,
	PendSV_Handler,
	SysTick_Handler,

	WWDG_IRQHandler,  // 0
	PVD_AVD_IRQHandler,  // 1
	TAMP_STAMP_IRQHandler,  // 2
	RTC_WKUP_IRQHandler,  // 3
	FLASH_IRQHandler,  // 4
	RCC_IRQHandler,  // 5
	EXTI0_IRQHandler,  // 6
	EXTI1_IRQHandler,  // 7
	EXTI2_IRQHandler,  // 8
	EXTI3_IRQHandler,  // 9
	EXTI4_IRQHandler,  // 10
	DMA1_Stream0_IRQHandler,  // 11
	DMA1_Stream1_IRQHandler,  // 12
	DMA1_Stream2_IRQHandler,  // 13
	DMA1_Stream3_IRQHandler,  // 14
	DMA1_Stream4_IRQHandler,  // 15
	DMA1_Stream5_IRQHandler,  // 16
	DMA1_Stream6_IRQHandler,  // 17
	ADC_IRQHandler,  // 18
	FDCAN1_IT0_IRQHandler,  // 19
	FDCAN2_IT0_IRQHandler,  // 20
	FDCAN1_IT1_IRQHandler,  // 21
	FDCAN2_IT1_IRQHandler,  // 22
	EXTI9_5_IRQHandler,  // 23
	TIM1_BRK_IRQHandler,  // 24
	TIM1_UP_IRQHandler,  // 25
	TIM1_TRG_COM_IRQHandler,  // 26
	TIM1_CC_IRQHandler,  // 27
	TIM2_IRQHandler,  // 28
	TIM3_IRQHandler,  // 29
	TIM4_IRQHandler,  // 30
	I2C1_EV_IRQHandler,  // 31
	I2C1_ER_IRQHandler,  // 32
	I2C2_EV_IRQHandler,  // 33
	I2C2_ER_IRQHandler,  // 34
	SPI1_IRQHandler,  // 35
	SPI2_IRQHandler,  // 36
	USART1_IRQHandler,  // 37
	USART2_IRQHandler,  // 38
	USART3_IRQHandler,  // 39
	EXTI15_10_IRQHandler,  // 40
	RTC_Alarm_IRQHandler,  // 41
	0,  // 42
	TIM8_BRK_TIM12_IRQHandler,  // 43
	TIM8_UP_TIM13_IRQHandler,  // 44
	TIM8_TRG_COM_TIM14_IRQHandler,  // 45
	TIM8_CC_IRQHandler,  // 46
	DMA1_Stream7_IRQHandler,  // 47
	FMC_IRQHandler,  // 48
	SDMMC1_IRQHandler,  // 49
	TIM5_IRQHandler,  // 50
	SPI3_IRQHandler,  // 51
	UART4_IRQHandler,  // 52
	UART5_IRQHandler,  // 53
	TIM6_DAC_IRQHandler,  // 54
	TIM7_IRQHandler,  // 55
	DMA2_Stream0_IRQHandler,  // 56
	DMA2_Stream1_IRQHandler,  // 57
	DMA2_Stream2_IRQHandler,  // 58
	DMA2_Stream3_IRQHandler,  // 59
	DMA2_Stream4_IRQHandler,  // 60
	ETH_IRQHandler,  // 61
	ETH_WKUP_IRQHandler,  // 62
	FDCAN_CAL_IRQHandler,  // 63
	0,  // 64
	0,  // 65
	0,  // 66
	0,  // 67
	DMA2_Stream5_IRQHandler,  // 68
	DMA2_Stream6_IRQHandler,  // 69
	DMA2_Stream7_IRQHandler,  // 70
	USART6_IRQHandler,  // 71
	I2C3_EV_IRQHandler,  // 72
	I2C3_ER_IRQHandler,  // 73
	OTG_HS_EP1_OUT_IRQHandler,  // 74
	OTG_HS_EP1_IN_IRQHandler,  // 75
	OTG_HS_WKUP_IRQHandler,  // 76
	OTG_HS_IRQHandler,  // 77
	DCMI_IRQHandler,  // 78
	CRYP_IRQHandler,  // 79
	HASH_RNG_IRQHandler,  // 80
	FPU_IRQHandler,  // 81
	UART7_IRQHandler,  // 82
	UART8_IRQHandler,  // 83
	SPI4_IRQHandler,  // 84
	SPI5_IRQHandler,  // 85
	SPI6_IRQHandler,  // 86
	SAI1_IRQHandler,  // 87
	LTDC_IRQHandler,  // 88
	LTDC_ER_IRQHandler,  // 89
	DMA2D_IRQHandler,  // 90
	SAI2_IRQHandler,  // 91
	QUADSPI_IRQHandler,  // 92
	LPTIM1_IRQHandler,  // 93
	CEC_IRQHandler,  // 94
	I2C4_EV_IRQHandler,  // 95
	I2C4_ER_IRQHandler,  // 96
	SPDIF_RX_IRQHandler,  // 97
	OTG_FS_EP1_OUT_IRQHandler,  // 98
	OTG_FS_EP1_IN_IRQHandler,  // 99
	OTG_FS_WKUP_IRQHandler,  // 100
	OTG_FS_IRQHandler,  // 101
	DMAMUX1_OVR_IRQHandler,  // 102
	HRTIM1_Master_IRQHandler,  // 103
	HRTIM1_TIMA_IRQHandler,  // 104
	HRTIM1_TIMB_IRQHandler,  // 105
	HRTIM1_TIMC_IRQHandler,  // 106
	HRTIM1_TIMD_IRQHandler,  // 107
	HRTIM1_TIME_IRQHandler,  // 108
	HRTIM1_FLT_IRQHandler,  // 109
	DFSDM1_FLT0_IRQHandler,  // 110
	DFSDM1_FLT1_IRQHandler,  // 111
	DFSDM1_FLT2_IRQHandler,  // 112
	DFSDM1_FLT3_IRQHandler,  // 113
	SAI3_IRQHandler,  // 114
	SWPMI1_IRQHandler,  // 115
	TIM15_IRQHandler,  // 116
	TIM16_IRQHandler,  // 117
	TIM17_IRQHandler,  // 118
	MDIOS_WKUP_IRQHandler,  // 119
	MDIOS_IRQHandler,  // 120
	JPEG_IRQHandler,  // 121
	MDMA_IRQHandler,  // 122
	0,  // 123
	SDMMC2_IRQHandler,  // 124
	HSEM1_IRQHandler,  // 125
	0,  // 126
	ADC3_IRQHandler,  // 127
	DMAMUX2_OVR_IRQHandler,  // 128
	BDMA_Channel0_IRQHandler,  // 129
	BDMA_Channel1_IRQHandler,  // 130
	BDMA_Channel2_IRQHandler,  // 131
	BDMA_Channel3_IRQHandler,  // 132
	BDMA_Channel4_IRQHandler,  // 133
	BDMA_Channel5_IRQHandler,  // 134
	BDMA_Channel6_IRQHandler,  // 135
	BDMA_Channel7_IRQHandler,  // 136
	COMP1_IRQHandler,  // 137
	LPTIM2_IRQHandler,  // 138
	LPTIM3_IRQHandler,  // 139
	LPTIM4_IRQHandler,  // 140
	LPTIM5_IRQHandler,  // 141
	LPUART1_IRQHandler,  // 142
	0,  // 143
	CRS_IRQHandler,  // 144
	ECC_IRQHandler,  // 145
	SAI4_IRQHandler,  // 146
	0,  // 147
	0,  // 148
	WAKEUP_PIN_IRQHandler,  // 149
};

#endif
