
#ifndef GPIO_H
#define GPIO_H

//////////////////////////////////////////////////////////////////////////
void   gpio_dir_out( GPIO_TypeDef *ch, uint32 bit );
void   gpio_dir_in ( GPIO_TypeDef *ch, uint32 bit );
void   gpio_set_bit( GPIO_TypeDef *ch, uint32 bit );
void   gpio_clr_bit( GPIO_TypeDef *ch, uint32 bit );
int32  gpio_get_bit( GPIO_TypeDef *ch, uint32 bit );

#endif  //GPIO_H
