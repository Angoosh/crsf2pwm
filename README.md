# crsf2pwm

TBS crossfire protocol library for use with STM32 MCUs for decoding channel signal from RX and converting it to PWM signal or switching pins.

How To Use:
- setup all PWM channels for 50Hz period, where one CCR step is 1us. So for example on 32MHz MCU: PSC=31, ARR=19999. And also set default OC_Pulse to 1000, well somewhere between 1000 and 2000 as default pulse width after boot.
- setup UART for baudrate 420000, 8N1, parity=none, it is possible to set anything else, if your RX supports it. For slower MCUs (<64MHz) lower baudrate is advisable, else you can have overrun errors.

Initialization and loop example:
```
#include "crsf.hpp"

int main(void){
  
  HAL_INITS();

  crossfire.Init(&huart2);
  crossfire.channels[0].Init(&htim2, TIM_CHANNEL_1);
  crossfire.channels[1].Init(&htim2, TIM_CHANNEL_2);
  crossfire.channels[2].Init(&htim2, TIM_CHANNEL_3);
  crossfire.channels[3].Init(&htim2, TIM_CHANNEL_4);
  crossfire.channels[4].Init(&htim3, TIM_CHANNEL_1);
  crossfire.channels[5].Init(GPIOA, GPIO_PIN_5);

  while(1){
    crossfire.Check_State();
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart){
    crossfire.UART_Callback(huart);
}
```
