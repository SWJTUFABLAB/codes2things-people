/*
 * usbd_cdc_if.h - CDC 类应用接口
 */

#ifndef __USBD_CDC_IF_H
#define __USBD_CDC_IF_H

#include "usbd_cdc.h"

extern USBD_CDC_ItfTypeDef USBD_Interface_fops_FS;

// 通过 USB CDC 发送数据；未枚举/忙时返回非 0
uint8_t CDC_Transmit_FS(uint8_t *Buf, uint16_t Len);

#endif // __USBD_CDC_IF_H
