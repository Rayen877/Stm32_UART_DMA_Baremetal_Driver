#include "stm32f4xx.h"
#include <stdint.h>
#define APB1_CLK 16000000

static uint16_t compute_uart_div(uint32_t PeriphClk, uint32_t bauderate);
static void set_uart_baudrate(USART_TypeDef *USARTx,uint32_t PeriphClk,uint32_t baudrate);
static void uart_write(USART_TypeDef *USARTx,uint8_t ch);
void usart_tx_rx_init(void);
char uart_read(USART_TypeDef *USARTx);
void uart_send_string(USART_TypeDef *USARTx, const char *str);
void usart_init_dma(uint32_t src,uint32_t dst,uint32_t len);
#define LED_PIN (1U<<5)
#define DMA1EN (1U<<21)

#define CHSEL4 (1U <<27)
#define DMA_MEM_INC (1U<<10)
#define DMA_DIR (1U<<6)
#define CR_TCIE (1U<<4)
#define DMA_EN (1U<<0)
#define UART_CR3_DMAT (1U<<7)
#define HISR_TCIF6 (1U<<21)
#define HIFCR_CTCIF6 (1U<<21)

int main(void){
	RCC->AHB1ENR |= (1U<<0); //enable clock access ll gpioa
	GPIOA->MODER |= (1U<<10);
	GPIOA->MODER &= ~(1U<<11);
    char msg[30]= "Rayen zahzeh\n\r";
	usart_tx_rx_init();
	usart_init_dma((uint32_t) msg,(uint32_t)&USART2->DR,30);
	while(1){
	//	uart_send_string(USART2,"hello ");
		//uart_write(USART2,'K');
	//	for(int i=0;i<900000;i++){}
	}
}

void usart_tx_rx_init(void){
	RCC->AHB1ENR |=(1<<0);
	//PA2
	GPIOA->MODER |= (0<<4);
	GPIOA->MODER |= (1<<5);
	GPIOA->AFR[0] |= (1<<8);
	GPIOA->AFR[0] |= (1<<9);
	GPIOA->AFR[0] |= (1<<10);
	GPIOA->AFR[0] &= ~(1<<11);
	//PA3
	GPIOA->MODER |= (0<<6);
	GPIOA->MODER |= (1<<7);
	GPIOA->AFR[0] |= (1<<12);
    GPIOA->AFR[0] |= (1<<13);
	GPIOA->AFR[0] |= (1<<14);
	GPIOA->AFR[0] &=~ (1<<15);

	//configure uart
	RCC->APB1ENR |= (1<<17);
	set_uart_baudrate(USART2,APB1_CLK,115200);
	USART2->CR1 = (1<<3) |(1<<2);
	USART2->CR1 |= (1<<13);

}
void usart_init_dma(uint32_t src,uint32_t dst,uint32_t len){
	//enable clock access to dma
     RCC->AHB1ENR |= DMA1EN;
	//disable dma1 stream6
     DMA1_Stream6->CR &= ~DMA_EN;
	//clear all interrupt flags of stream6
    DMA1->HIFCR |= (1U<<16); //clear lehne ysir bl 1
    DMA1->HIFCR |= (1U<<18);
    DMA1->HIFCR |= (1U<<19);
    DMA1->HIFCR |= (1U<<20);
    DMA1->HIFCR |= (1U<<21);


	//set the destination buffer

    DMA1_Stream6->PAR =dst; //peripheral address (li howa uart)
	//set the source buffer
    DMA1_Stream6 ->M0AR =src;
	//set length
    DMA1_Stream6->NDTR = len;

	//select stream6 ch4
    DMA1_Stream6->CR =CHSEL4; //stream control register

	//enable memory increment
    DMA1_Stream6->CR |= DMA_MEM_INC;
	//configur transfer direction
    DMA1_Stream6->CR |= DMA_DIR; //memory to periph
    // enable dma trasfer complete interru
    DMA1_Stream6->CR |= CR_TCIE;
	//enable direct mode and disable fifo
    DMA1_Stream6->FCR =0;
	//enable dma1 stream6
    DMA1_Stream6->CR |=DMA_EN;
	//enable uart2 transmitter dmaa
    USART2->CR3 |=UART_CR3_DMAT;

	//dma interrupt enable in nvic
    NVIC_EnableIRQ(DMA1_Stream6_IRQn);

}
static void set_uart_baudrate(USART_TypeDef *USARTx,uint32_t PeriphClk,uint32_t baudrate){
	USARTx->BRR = compute_uart_div(PeriphClk,baudrate);
}


static uint16_t compute_uart_div(uint32_t PeriphClk, uint32_t baudrate){
	return ((PeriphClk + (baudrate/2))/baudrate);
}
static void uart_write(USART_TypeDef *USARTx,uint8_t ch){
	while(!(USARTx->SR & 1<<7));
    USARTx->DR = (ch & 0xFF);
}
char uart_read(USART_TypeDef *USARTx){
  while(!(USARTx->SR & (1<<5)));
  return (USARTx->DR);

}

void uart_send_string(USART_TypeDef *USARTx, const char *str){

    while (*str)
    {
        uart_write(USARTx, *str++);
    }
}
static void dma_callback(){
 GPIOA->ODR |= LED_PIN;
}
void DM1_Stream6_IRQHandler(void){
 if(DMA1->HISR & HISR_TCIF6){
	 //clear
	 DMA1->HIFCR |= HIFCR_CTCIF6;
	 dma_callback();
 }
}
