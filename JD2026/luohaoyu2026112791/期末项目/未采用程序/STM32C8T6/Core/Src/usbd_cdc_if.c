/*
 * usbd_cdc_if.c - CDC 类应用实现
 * 接收字节送入 Console 环形缓冲；发送采用静态缓冲，忙时丢弃不阻塞。
 */

#include "usbd_cdc_if.h"
#include "usb_device.h"
#include "console.h"

#include <string.h>

#define APP_RX_DATA_SIZE   64U
#define APP_TX_DATA_SIZE   256U

static uint8_t UserRxBufferFS[APP_RX_DATA_SIZE];
static uint8_t UserTxBufferFS[APP_TX_DATA_SIZE];

static int8_t CDC_Init_FS(void);
static int8_t CDC_DeInit_FS(void);
static int8_t CDC_Control_FS(uint8_t cmd, uint8_t *pbuf, uint16_t length);
static int8_t CDC_Receive_FS(uint8_t *Buf, uint32_t *Len);

USBD_CDC_ItfTypeDef USBD_Interface_fops_FS =
{
    CDC_Init_FS,
    CDC_DeInit_FS,
    CDC_Control_FS,
    CDC_Receive_FS,
    NULL,
};

static int8_t CDC_Init_FS(void)
{
    (void)USBD_CDC_SetTxBuffer(&hUsbDeviceFS, UserTxBufferFS, 0U);
    (void)USBD_CDC_SetRxBuffer(&hUsbDeviceFS, UserRxBufferFS);
    return (int8_t)USBD_OK;
}

static int8_t CDC_DeInit_FS(void)
{
    return (int8_t)USBD_OK;
}

static int8_t CDC_Control_FS(uint8_t cmd, uint8_t *pbuf, uint16_t length)
{
    (void)length;

    switch (cmd) {
        case CDC_SET_LINE_CODING:
            break;
        case CDC_GET_LINE_CODING:
            pbuf[0] = 0x00; pbuf[1] = 0xC2; pbuf[2] = 0x01; pbuf[3] = 0x00; // 115200
            pbuf[4] = 0x00;   // 1 stop bit
            pbuf[5] = 0x00;   // no parity
            pbuf[6] = 0x08;   // 8 data bits
            break;
        case CDC_SET_CONTROL_LINE_STATE:
            break;
        case CDC_SEND_BREAK:
            break;
        default:
            break;
    }
    return (int8_t)USBD_OK;
}

static int8_t CDC_Receive_FS(uint8_t *Buf, uint32_t *Len)
{
    uint32_t i;

    for (i = 0U; i < *Len; i++) {
        Console_PushRx(Buf[i]);
    }

    (void)USBD_CDC_SetRxBuffer(&hUsbDeviceFS, UserRxBufferFS);
    (void)USBD_CDC_ReceivePacket(&hUsbDeviceFS);
    return (int8_t)USBD_OK;
}

uint8_t CDC_Transmit_FS(uint8_t *Buf, uint16_t Len)
{
    USBD_CDC_HandleTypeDef *hcdc;

    if (hUsbDeviceFS.dev_state != USBD_STATE_CONFIGURED) {
        return (uint8_t)USBD_FAIL;
    }

    hcdc = (USBD_CDC_HandleTypeDef *)hUsbDeviceFS.pClassData;
    if (hcdc == NULL) {
        return (uint8_t)USBD_FAIL;
    }
    if (hcdc->TxState != 0U) {
        return (uint8_t)USBD_BUSY;
    }

    if (Len > APP_TX_DATA_SIZE) {
        Len = APP_TX_DATA_SIZE;
    }
    memcpy(UserTxBufferFS, Buf, Len);

    (void)USBD_CDC_SetTxBuffer(&hUsbDeviceFS, UserTxBufferFS, Len);
    return USBD_CDC_TransmitPacket(&hUsbDeviceFS);
}
