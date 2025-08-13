#ifndef __MYCAN_H__
#define __MYCAN_H__

void MyCAN_Init(void);

uint8_t MyCAN_Transmit(uint32_t ID, uint8_t length, uint8_t* data);

uint8_t MyCAN_ReceiveFlag(void);

void MyCAN_Receive(uint32_t* ID, uint8_t* DLC, uint8_t* data);

#endif
