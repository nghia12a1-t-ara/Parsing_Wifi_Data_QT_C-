#ifndef WIFI_PACKET_PARSING_H
#define WIFI_PACKET_PARSING_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#define WIFI_RECV_BUF_SIZE			(270U)

typedef enum WIFI_RECV_STATE
{
    WIFI_RECV_STARTBYTE_CHECK = 0,
    WIFI_RECV_LENGTH_CHECK,
    WIFI_RECV_4BYTE_CHECK,
    WIFI_RECV_6BYTE_CHECK, // EXTENDED FRAMEID
    WIFI_RECV_DATA_CHECK
}T_WIFI_RECV_STATE;

typedef void (*T_ParsingFunc)(void);                        /* Parsing Function Point Type */
typedef int16_t (*T_FillFrameDataFunc)(uint8_t*, uint8_t);  /* Fill Frame Data Function Point Type */

typedef struct
{
    uint8_t         ucPacketType;
    uint16_t        ushEventCode;
    T_ParsingFunc   pParsingFunc;
} T_PARSING_FUNC_MAP;

typedef struct
{
    uint8_t             ucPacketType;
    uint16_t            ushEventCode;
    T_FillFrameDataFunc pFillFunc;
} T_FILL_FRAMEDATA_FUNC_MAP;

#endif // WIFI_PACKET_PARSING_H
