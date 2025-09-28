#ifndef DRV_IIC_H
#define DRV_IIC_H


#define GPIO_REG_OFFSET                 (0x10UL)
#define GPIO_PORT_OFFSET                (0x40UL)
#define GPIO_PIN_OFFSET                 (0x04UL)
#define GPIO_REG_TYPE                   uint16_t
#define GPIO_POSR_BASE                  ((uint32_t)(&CM_GPIO->POSRA))
#define GPIO_PORR_BASE                  ((uint32_t)(&CM_GPIO->PORRA))
#define GPIO_PCR_BASE                   ((uint32_t)(&CM_GPIO->PCRA0))
#define GPIO_PIDR_BASE                  ((uint32_t)(&CM_GPIO->PIDRA))
#define GPIO_POER_BASE                  ((uint32_t)(&CM_GPIO->POERA))

#define POSR_REG(x)     (*(__IO GPIO_REG_TYPE *)(GPIO_POSR_BASE + GPIO_REG_OFFSET * (x)))
#define PORR_REG(x)     (*(__IO GPIO_REG_TYPE *)(GPIO_PORR_BASE + GPIO_REG_OFFSET * (x)))
#define PIDR_REG(x)     (*(__IO GPIO_REG_TYPE *)(GPIO_PIDR_BASE + GPIO_REG_OFFSET * (x)))
#define PCR_REG(x, y)   (*(__IO uint16_t *)(GPIO_PCR_BASE +  (uint32_t)((x) * GPIO_PORT_OFFSET) + (y) * GPIO_PIN_OFFSET))
#define POER_REG(x)     (*(__IO GPIO_REG_TYPE *)(GPIO_POER_BASE + GPIO_REG_OFFSET * (x)))



extern void iic1_gpio_init(void);
extern void IIC1_Master_Send(uint8_t adr, uint8_t *const tx_buf, uint16_t tx_num);
extern void IIC1_Master_Receive(uint8_t adr, uint8_t *const rx_buf, uint16_t rx_num);

extern void iic2_gpio_init(void);
extern void IIC2_Master_Send(uint8_t adr, uint8_t *const tx_buf, uint16_t tx_num);
extern void IIC2_Master_Receive(uint8_t adr, uint8_t *const rx_buf, uint16_t rx_num);

extern void iic3_gpio_init(void);
extern void IIC3_Master_Send(uint8_t adr, uint8_t *const tx_buf, uint16_t tx_num);
extern void IIC3_Master_Receive(uint8_t adr, uint8_t *const rx_buf, uint16_t rx_num);

#endif 
