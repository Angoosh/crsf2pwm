#ifndef INC_CRSF_H_
#define INC_CRSF_H_

#include "main.h"

//crossfire message struct
struct CRSF_Msg{
    uint8_t len;			//message length
    uint8_t type;			//message type
    uint8_t payload[64];	//message payload
    uint8_t crc;			//message crc
};

//channel struct
class Channel{
public:
    bool init = false;			//true, if channel init is done
    TIM_HandleTypeDef* timer;	//timer to use for the channel
    int ccr = 1000;				//default ccr value
    int channel = -1;			//timer channel, wen initialized: 0,4,8,12.
    bool is_gpio = false;		//true, if channel is not timer pwm channel
    GPIO_TypeDef* gpio;			//which gpio bus to use for the channel
    uint16_t gpio_pin;			//which gpio pin to use for the channel
    
    void Init(TIM_HandleTypeDef *htim, int timer_channel);
    void Init(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);
    void Set(int ccr_value);
};

class CRSF{
public:
    UART_HandleTypeDef* uart;	//uart to use for this crossfire
    uint8_t rx[1];				//rx buffer
    Channel channels[18];		//channel map, crossfire has 16 analog channels and 2 binary, that's why 18 channels
    int range_low = 192;		//crossfire channel value corresponding to 1ms signal on PWM
    int pwm_range_low = 1000;	//PWM low signal
    double map_slope = 0.625; 	//slope for map function = 1.0 * (pwm_range_high - pwm_range_low) / (range_high - range_low);
    CRSF_Msg rx_msg;			//crossfire message buffer
    bool rcv = false;			//true if receiving new message
    uint8_t rx_bytes = 0;		//how much bytes have we received so far
    bool msg_done = false;		//true if message receive is done
    bool lock = false;			//message receive lock, if true, new bytes will not be put to message buffer to avoid data corruption
    
    void Init(UART_HandleTypeDef *huart);
    void Channel_Init(uint8_t channel, TIM_HandleTypeDef *htim, int timer_channel);
    int map(int value);
    void Process();
    void FillBuffer(uint8_t byte);
    void Check_State();
    void UART_Callback(UART_HandleTypeDef *huart);
};

#endif /* INC_CRSF_H_ */
