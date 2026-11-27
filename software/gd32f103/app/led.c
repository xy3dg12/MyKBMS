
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
        gpio_cfg_output( 0x22 );  // LEDVCC
        gpio_pin_set   ( 0x22 );

        gpio_cfg_output( 0x04 );  // CAPSLED
        if( g_pstRunstaVarl->m_u8LedNumCapScr & BIT8( 1 ) )
        {
            gpio_pin_clear (  0x04 );
        }
        else
        {
            gpio_pin_set   (  0x04 );
        }
    }

    gpio_cfg_output(  0x27 );  // LED1
    if( g_pstRunstaVarl->m_u8LedNumCapScr & BIT8( 2 ) )
    {
        gpio_pin_clear (  0x27 );
    }
    else
    {
        gpio_pin_set   (  0x27 );
    }

    gpio_cfg_output(  0x23 );  // LED2
    if( g_pstRunstaVarl->m_u8LedNumCapScr & BIT8( 0 ) )
    {
        gpio_pin_clear (  0x23 );
    }
    else
    {
        gpio_pin_set   (  0x23 );
    }

    gpio_cfg_output(  0x24 );  // LED3
    if( g_pstRunstaVarl->m_u8LedNumCapScr & BIT8( 1 ) )
    {
        gpio_pin_clear (  0x24 );
    }
    else
    {
        gpio_pin_set   (  0x24 );
    }
}

void leds_event( uint32 u32Event, uint32 u32Val )
{
    switch( u32Event )
    {
    case LED_EVENT_NUM:
        if( u32Val )
        {
            gpio_pin_clear ( 0x23 );  // LED2
            g_pstRunstaVarl->m_u8LedNumCapScr |= BIT8( 0 );
        }
        else
        {
            gpio_pin_set   ( 0x23 );  // LED2
            g_pstRunstaVarl->m_u8LedNumCapScr &= ~BIT8( 0 );
        }
        break;

    case LED_EVENT_CAPS:
        if( u32Val )
        {
            gpio_pin_clear ( 0x24 );  // LED3
            g_pstRunstaVarl->m_u8LedNumCapScr |= BIT8( 1 );
        }
        else
        {
            gpio_pin_set   ( 0x24 );  // LED3
            g_pstRunstaVarl->m_u8LedNumCapScr &= ~BIT8( 1 );
        }

        if( g_pstProductCfg->m_u8CapPin != 0xff )
        {   // x220
            if( u32Val )
            {
                gpio_pin_clear ( 0x04 );
            }
            else
            {
                gpio_pin_set   ( 0x04 );
            }
        }
        
        break;

    case LED_EVENT_SCR:
        if( u32Val )
        {
            gpio_pin_clear ( 0x27 );  // LED1
            g_pstRunstaVarl->m_u8LedNumCapScr |= BIT8( 2);
        }
        else
        {
            gpio_pin_set   ( 0x27 );  // LED1
            g_pstRunstaVarl->m_u8LedNumCapScr &= ~BIT8( 2 );
        }
        break;

    default:
        break;
    }
}

//////////////////////////////////////////////////////////////////////////
static int s_iPwmCnt;
static int s_iPwm;

void led_bl_set( uint8 u8Pwm )
{
    if( g_pstProductCfg->m_u8BlPwmPin != 0xff )
    {
        gpio_cfg_output( 0x26 );
        s_iPwm = u8Pwm/10;
    }
    else
    {
        gpio_cfg_input( 0x26 );
    }
}

void led_bl_pwm( void )
{
    if( g_pstProductCfg->m_u8BlPwmPin != 0xff )
    {
        s_iPwmCnt ++;
        if( s_iPwmCnt == 10 )
        {
            s_iPwmCnt = 0;
        }
    
        if( s_iPwmCnt >= s_iPwm )
        {
            gpio_pin_clear( 0x26 );
        }
        else
        {
            gpio_pin_set( 0x26 );
        }
    }
}
