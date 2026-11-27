
#ifndef MAIN_H
#define MAIN_H

//////////////////////////////////////////////////////////////////////////

#define SCHED_MAX_EVENT_DATA_SIZE       GZLL_MAX_PAYLOAD_LENGTH  /**< Maximum size of scheduler events. */
#define SCHED_QUEUE_SIZE                8                        /**< Maximum number of events in the scheduler queue. */


//////////////////////////////////////////////////////////////////////////
// main.c
void app_send_usb_in_data_1(uint8_t * buf, uint8_t size);
void app_send_usb_in_data_3(uint8_t * buf, uint8_t size);
void app_send_usb_in_data_4(uint8_t * buf, uint8_t size);

// led.c
void LedInit( void );
void LedOper( uint32_t u32LedOper );
#define LED_OPER_ON     0xffffffff
#define LED_OPER_TOGGLE 0xfffffffe
#define LED_OPER_OFF    0x00000000
#define LED_OPER_FAST   TIMER_MS_2_TICKS( 200  )    // 200ms
#define LED_OPER_SLOW   TIMER_MS_2_TICKS( 1000 )    // 1s

// xy_gazell.c
void RadioInit( void );
void RadioTimerStart( void );
void RadioExec( void );
void radio_send_pack(void * p_event_data, uint16_t event_size);

#endif  // MAIN_H
