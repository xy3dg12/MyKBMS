
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "include/wttc_types.h"
#include "main.h"
#include "app_error.h"

extern PRODUCT_CONFIG_T                *g_pstProductCfg;
extern RUNSTA_VAR_T                    *g_pstRunstaVarl;

//////////////////////////////////////////////////////////////////////////
void leds_init( void )
{
    if( g_pstProductCfg->m_u8CapPin != 0xff )
    {   // x220
        gpio_cfg_output( 34 );  // LEDVCC
        gpio_pin_set   ( 34 );

        gpio_cfg_output( 33 );  // PWRLED
        gpio_pin_clear ( 33 );

        gpio_cfg_output(  4 );  // CAPSLED
        gpio_pin_clear (  4 );
    }

    gpio_cfg_output(  35 );  // LED2
    gpio_pin_clear (  35 );

    gpio_cfg_output(  36 );  // LED3
    gpio_pin_clear (  36 );
}

void leds_event( uint32 u32Event, uint32 u32Val )
{
    switch( u32Event )
    {
    case LED_EVENT_NUM:
        if( u32Val )
        {
            gpio_pin_clear ( 35 );  // LED2
        }
        else
        {
            gpio_pin_set   ( 35 );  // LED2
        }
        break;

    case LED_EVENT_CAPS:
        if( u32Val )
        {
            gpio_pin_clear ( 36 );  // LED3
        }
        else
        {
            gpio_pin_set   ( 36 );  // LED3
        }

        if( g_pstProductCfg->m_u8CapPin != 0xff )
        {   // x220
            if( u32Val )
            {
                gpio_pin_clear ( 4 );
            }
            else
            {
                gpio_pin_set   ( 4 );
            }
        }
        
        break;

    default:
        break;
    }
}

void led_bl_set( uint8 u8Pwm )
{
}
