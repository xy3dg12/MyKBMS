
#include "include/wttc_types.h"
#include "stm32f10x.h"

//////////////////////////////////////////////////////////////////////////
void gpio_dir_out( GPIO_TypeDef *ch, uint32 bit )
{
    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.GPIO_Pin     = (1<<bit);
    GPIO_InitStructure.GPIO_Mode    = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed   = GPIO_Speed_50MHz;
    GPIO_Init(ch, &GPIO_InitStructure);
}

void gpio_dir_in( GPIO_TypeDef *ch, uint32 bit )
{
    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.GPIO_Pin     = (1<<bit);
    GPIO_InitStructure.GPIO_Mode    = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed   = GPIO_Speed_50MHz;
    GPIO_Init(ch, &GPIO_InitStructure);
}

void gpio_set_bit( GPIO_TypeDef *ch, uint32 bit )
{
    GPIO_SetBits( ch, (1<<bit) );
}

void gpio_clr_bit( GPIO_TypeDef *ch, uint32 bit )
{
    GPIO_ResetBits( ch, (1<<bit) );
}

int32  gpio_get_bit( GPIO_TypeDef *ch, uint32 bit )
{
    return GPIO_ReadInputDataBit( ch, (1<<bit) );
}
