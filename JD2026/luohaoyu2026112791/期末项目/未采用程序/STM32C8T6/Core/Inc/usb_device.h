/*
 * usb_device.h - USB 设备初始化
 */

#ifndef __USB_DEVICE_H
#define __USB_DEVICE_H

#include "usbd_def.h"

extern USBD_HandleTypeDef hUsbDeviceFS;

void MX_USB_DEVICE_Init(void);
uint8_t USB_IsConfigured(void);

#endif // __USB_DEVICE_H
