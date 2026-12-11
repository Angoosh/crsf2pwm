#include "crsf.hpp"
#include "stm32l0xx_hal.h"

//channel init function for timer based channel
void Channel::Init(TIM_HandleTypeDef *htim, int timer_channel){
	init = true;
    timer = htim;
    channel = timer_channel;
    HAL_TIM_PWM_Start(timer, channel);
}
//channel init function for gpio based channel
void Channel::Init(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin){
    init = true;
    gpio = GPIOx;
    gpio_pin = GPIO_Pin;
    is_gpio = true;
    HAL_GPIO_WritePin(GPIOx, GPIO_Pin, GPIO_PIN_RESET);
}
//set channel value. ccr pwm value for timers and gpio 1 or 0 for gpios if signal is above 1700
void Channel::Set(int ccr_value){
    if(init == false){
        return;
    }
    if(is_gpio == false){
        switch (channel){
            case TIM_CHANNEL_1:
            {
                timer->Instance->CCR1 = ccr_value;
            }
            case TIM_CHANNEL_2:
            {
                timer->Instance->CCR2 = ccr_value;
            }
            case TIM_CHANNEL_3:
            {
                timer->Instance->CCR3 = ccr_value;
            }
            case TIM_CHANNEL_4:
            {
                timer->Instance->CCR4 = ccr_value;
            }
            default:
                break;
        }
    }
    else{
        if(ccr_value > 1700){
            HAL_GPIO_WritePin(gpio, gpio_pin, GPIO_PIN_SET);
        }
        else{
            HAL_GPIO_WritePin(gpio, gpio_pin, GPIO_PIN_RESET);
        }
    }
}
//crossfire init function, specify crossfire uart
void CRSF::Init(UART_HandleTypeDef *huart){
    uart = huart;
        
    HAL_UART_Abort(uart);
	HAL_UART_Receive_IT(uart, rx, 1);
}
//init function for channels in crossfire
void CRSF::Channel_Init(uint8_t channel, TIM_HandleTypeDef *htim, int timer_channel){
    channels[channel].Init(htim, timer_channel);
}
//map function form crossfire protocol to PWM
int CRSF::map(int value){
	return pwm_range_low + map_slope * (value - range_low);
}
//read saved message buffer and apply ccr conversion, after that, apply channel values to pwm/gpio
void CRSF::Process(){
	uint8_t bitcntr = 0;
	uint8_t chcntr = 0;
	uint16_t tmp_channel[18];

	if(rx_msg.type == 0x16){
		for(int i = 0; i < 22; i++){
			for(int b = 0; b < 8; b++){
				if((((rx_msg.payload[i] & (1 << b)) >> b)) == 1){
					tmp_channel[chcntr] |= 1 << bitcntr;
				}
				else{
					tmp_channel[chcntr] &= ~ (1 << bitcntr);
				}
				bitcntr ++;
				if(bitcntr == 11){
					if(tmp_channel[chcntr] > 150){
						channels[chcntr].ccr = map(tmp_channel[chcntr]);
					}
					chcntr ++;
					bitcntr = 0;
				}
			}
		}
	}
    for(int ch = 0; ch < 18; ch++){
        channels[ch].Set(channels[ch].ccr);
    }
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
}
//message buffer filling function. sets message length, type and so on
void CRSF::FillBuffer(uint8_t byte){
	if(rcv){
		if(rx_bytes == 0){
			rx_msg.len = byte;
		}
		else if(rx_bytes == 1){
			rx_msg.type = byte;
		}
		else{
			if(rx_bytes < (rx_msg.len - 3)){
				rx_msg.payload[rx_bytes - 2] = byte;
			}
			else{
				rx_msg.crc = byte;
				rcv = false;
				msg_done = true;
			}
		}
		rx_bytes ++;
	}
	else{
		if(byte == 0xc8){
			rcv = true;
			rx_bytes = 0;
		}
	}
}
//this must be run in while(1) loop, ideally without any delays. It checks, if message was received and if yes, it will start it's processing
void CRSF::Check_State(){
	if(msg_done){
		lock = true;
		Process();
		msg_done = false;
		lock = false;
	}
}
//crossfire uart callback, basically for filling the buffer
void CRSF::UART_Callback(UART_HandleTypeDef *huart){
	if(huart->Instance == uart->Instance){
		if(!lock){
			FillBuffer(rx[0]);
		}
		HAL_UART_Receive_IT(uart, rx, 1);
	}
}
