/*
 * usbd_conf.h - USB Device 库配置（STM32F103C8T6，全速设备 + CDC）
 */

#ifndef __USBD_CONF_H
#define __USBD_CONF_H

#include "stm32f1xx_hal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---------- 设备参数 ----------
#define USBD_MAX_NUM_INTERFACES             1U
#define USBD_MAX_NUM_CONFIGURATION          1U
#define USBD_MAX_STR_DESC_SIZ               512U
#define USBD_SELF_POWERED                   1U
#define USBD_DEBUG_LEVEL                    0U
#define USBD_SUPPORT_USER_STRING_DESC       0U
#define USBD_CLASS_USER_STRING_DESC         0U
#define USBD_LPM_ENABLED                    0U

// ---------- 静态内存分配（避免引入堆） ----------
#define USBD_malloc                         (void *)USBD_static_malloc
#define USBD_free                           USBD_static_free
#define USBD_memset                         memset
#define USBD_memcpy                         memcpy
#define USBD_Delay                          HAL_Delay

void *USBD_static_malloc(uint32_t size);
void USBD_static_free(void *p);

#endif // __USBD_CONF_H
