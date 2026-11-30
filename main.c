/*!****************************************************************************
 * @brief
 * main.c
 *
 * @brief
 * Main program
 *
 * @date  28.11.2026
 ******************************************************************************/

/*- Header files -------------------------------------------------------------*/
#include "py32f0xx.h"


/*- Private data -------------------------------------------------------------*/
/// Banner
static const char acBanner[] = "\ec\e[7m"                   \
  "--------------------------------------------------\r\n"  \
  "        ##                                        \r\n"  \
  "                                                  \r\n"  \
  "      ##    ######                                \r\n"  \
  "     ##  ##                                       \r\n"  \
  "    ##  ##                                        \r\n"  \
  "   ##    ######  ######                 @islandc_ \r\n"  \
  "--------------------------------------------------\r\n"  \
  " MCU:  Puya Semiconductor PY32F003                \r\n"  \
  " Core: Arm Cortex-M0+                             \r\n"  \
  "--------------------------------------------------\r\n"  \
  "\e[27m\r\n"                                              \
  "This text  is  transferred  using  DMA, while  the\r\n"  \
  "LED is driven by a PWM timer.\r\n"                       \
  "\r\n"                                                    \
  "The digital oscillator  used  to  drive  the LED's\r\n"  \
  "brightness level  is computed real-time inside the\r\n"  \
  "timer ISR. The CPU sits in sleep mode for the rest\r\n"  \
  "of the time - in fact, it is sleeping right now!\r\n"    \
  "\r\n"                                                    \
  "Check out more:\r\n"                                     \
  "\e[4mhttps://github.com/islandcontroller\e[24m\r\n";



/*- Main program -------------------------------------------------------------*/
/*!****************************************************************************
 * @brief
 * Main program
 * 
 * - Initialise clock to 24 MHz HSI
 * - Configure TIM3 for PWM output
 * - Configure USART1 for 9600 Baud 8N1 transmit + DMA
 * - Configure GPIOs
 * - Start background task
 * 
 * @date  28.11.2026
 ******************************************************************************/
int main(void)
{
  // Reset everything
  RCC->AHBRSTR = 0xFFFFFFFFuL;
  RCC->AHBRSTR = 0uL;
  RCC->APBRSTR1 = 0xFFFFFFFFuL;
  RCC->APBRSTR1 = 0uL;
  RCC->APBRSTR2 = 0xFFFFFFFFuL;
  RCC->APBRSTR2 = 0uL;
  RCC->IOPRSTR = 0xFFFFFFFFuL;
  RCC->IOPRSTR = 0uL;

  // Enable peripheral clocks: DMA, TIM3, USART1, GPIO A+B, SYSCFG
  // Keep FLASH and SRAM clock active during sleep mode
  RCC->AHBENR = RCC_AHBENR_DMAEN | RCC_AHBENR_SRAMEN | RCC_AHBENR_FLASHEN;
  RCC->APBENR1 = RCC_APBENR1_TIM3EN;
  RCC->APBENR2 = RCC_APBENR2_USART1EN | RCC_APBENR2_SYSCFGEN;
  RCC->IOPENR = RCC_IOPENR_GPIOAEN | RCC_IOPENR_GPIOBEN;

  // -- Switch HSI to 24 MHz ---------------------------------------------------
  uint32_t ulHsiCal = *(const uint32_t*)0x1FFF0F10uL; // HSI calibration value
  RCC->ICSCR = (0b100uL << RCC_ICSCR_HSI_FS_Pos) | ((ulHsiCal & 0x1FFFuL) << RCC_ICSCR_HSI_TRIM_Pos);

  // Update system core clock speed variable
  SystemCoreClockUpdate();

  // -- Configure TIM3 to output single pulse ----------------------------------
  // Downcounting from 0xFFFF w/ auto-reload
  // fCK_CNT = fCK_APB1 / PRE  = 24 MHz / 1     = 24 MHz counter clock
  // f_UE    = fCK_CNT / ARR+1 = 24 MHz / 65536 = 366 Hz timer reload rate
  TIM3->CR1 = TIM_CR1_DIR | TIM_CR1_URS;
  TIM3->ARR = 0xFFFFuL;

  // TIM3_CH2 as PWM mode 1 output with inverted polarity (open-drain output)
  TIM3->CCMR1 = 0b110uL << TIM_CCMR1_OC2M_Pos;
  TIM3->CCER = TIM_CCER_CC2E | TIM_CCER_CC2P;

  // Configure timer Update interrupt
  TIM3->DIER = TIM_DIER_UIE;

  // Start timer
  TIM3->CR1 = TIM_CR1_URS | TIM_CR1_CEN;

  // -- Configure UART + DMA ---------------------------------------------------
  // DMA_CH1 transfer triggered by USART TE event
  SYSCFG->CFGR3 = 0b00101 << SYSCFG_CFGR3_DMA1_MAP_Pos;

  // DMA_CH1 from memory to USART transmit data register
  DMA1_Channel1->CMAR = (uint32_t)acBanner;
  DMA1_Channel1->CPAR = (uint32_t)&USART1->DR;
  DMA1_Channel1->CNDTR = sizeof(acBanner) - 1uL;
  DMA1_Channel1->CCR = DMA_CCR_MINC | DMA_CCR_DIR | DMA_CCR_EN;

  // 9600, 8N1 at 16x oversampling -> USARTDIV = 156.25
  USART1->BRR = (156uL << USART_BRR_DIV_Mantissa_Pos) | (4uL << USART_BRR_DIV_Fraction_Pos);

  // Enable UART
  USART1->CR1 = USART_CR1_UE | USART_CR1_TE; // do not set DMAT yet

  // -- Configure GPIOs --------------------------------------------------------
  // PA2 = USART1_TX, open drain. Transmit data fed by DMA
  GPIOA->AFR[0] = 0x1uL << GPIO_AFRL_AFSEL2_Pos;
  GPIOA->MODER = (0xEBFFFFFFuL & ~GPIO_MODER_MODE2) | (0b10 << GPIO_MODER_MODE2_Pos);
  GPIOA->OTYPER = GPIO_OTYPER_OT2;
  GPIOA->OSPEEDR = 0x0C000000uL | (0b11 << GPIO_OSPEEDR_OSPEED2_Pos);
  GPIOA->PUPDR = 0x24000000uL | (0b01 << GPIO_PUPDR_PUPD2_Pos);

  // PB5 = TIM3_CH2 output
  GPIOB->AFR[0] = 0x1uL << GPIO_AFRL_AFSEL5_Pos;
  GPIOB->MODER = (0xFFFFFFFFuL & ~GPIO_MODER_MODE5) | (0b10uL << GPIO_MODER_MODE5_Pos);

  // -- Enable interrupt-based processing --------------------------------------
  // Enable TIM3
  NVIC_EnableIRQ(TIM3_IRQn);

  // Start USART transmit DMA
  USART1->CR3 = USART_CR3_DMAT;

  // Background loop: stay in sleep mode
  while (1) __WFI();
}
