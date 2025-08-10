/*
  wifi_packet_parsing.c
  Minimal, embeddable template for parsing IEEE 802.11 (Wi‑Fi) MAC frames.
  - Safe bounds checking
  - Optional Radiotap stripping
  - Emits parsed fields through a callback (good for UI tables / logs)
  - Optional FCS validation (CRC32)

  How to use:
    - Implement a callback of type wifi_emit_field_cb to collect fields
      (e.g., push into a vector or print).
    - Call wifi_parse_packet(...) with options and your callback.

  Notes:
    - This is a template. Trim/expand to your needs (QoS, HT/VHT, RSN, LLC/SNAP, etc.).
    - Radiotap parsing here only skips the header by its length; full
      Radiotap field parsing is out of scope for this template.
*/

#include "wifi_packet_parsing.h"
#include "wifi_common_config.h"

/* ============================ Global Variables ========================== */
bool bEndFrame = false;
static uint8_t maucWiFiRecvData[WIFI_RECV_BUF_SIZE];
static uint16_t mushWiFiRecvDataSize;

/* ============================== Public API ============================== */

#ifdef __cplusplus
extern "C" {
#endif

/*
  Main parse function.
  data,len  : input bytes (MAC frame possibly prefixed with Radiotap).
  opts      : parse options.
  emit      : callback for each parsed field (may be NULL to skip emitting).
  user      : user pointer passed to callback.
  out       : optional summary (can be NULL).
  Returns WIFI_OK on success, or negative error code.
*/
// int wifi_parse_packet(
//     const uint8_t* data,
//     size_t len,
//     const wifi_parse_opts_t* opts,
//     wifi_emit_field_cb emit,
//     void* user,
//     wifi_packet_summary_t* out
//     );

#ifdef __cplusplus
}
#endif

/* ============================== Implementation ============================== */
T_ParsingFunc FindParsingFunction(UINT8_WCL ucPacketType, uint16_t ushEventCode)
{
    uint16_t ushLoopCnt;

    mucParsingFuncCount = ( sizeof(mastParsingFuncMap) / sizeof(mastParsingFuncMap[0]) );

    for (ushLoopCnt = 0; ushLoopCnt < mucParsingFuncCount; ushLoopCnt++)
    {
        if (mastParsingFuncMap[ushLoopCnt].ucPacketType == ucPacketType && mastParsingFuncMap[ushLoopCnt].ushEventCode == ushEventCode)
        {
            return (mastParsingFuncMap[ushLoopCnt].pParsingFunc);
        }
        else
        {;
        }
    }

    return ((T_ParsingFunc) 0);
}
/* ============================== Parser ============================== */
void setEndFrame(void)
{
    bEndFrame = true;
}
void resetEndFrame(void)
{
    bEndFrame = false;
}
void Clear_RX_Packet(uint8_t* pucRxBuf)
{
    memset(pucRxBuf, 0, WIFI_RECV_BUF_SIZE);
}
uint8_t IsTwoByteLengthPacket(uint8_t* pucRxBuf)
{
#ifdef _BG_FOTA_ENABLE
    return (pucRxBuf[3] == FRAMEID_BG_FOTA_DATA_RECEIVE);
#else
    return (FALSE_WCL);
#endif
}
uint8_t IsExtendedFramePacket(uint8_t* pucRxBuf)
{
    return (pucRxBuf[3] == FRAMEID_EXTENDED_FORMAT_FROM_MODEM || pucRxBuf[3] == FRAMEID_EXTENDED_FORMAT_FROM_CLOUDLET);
}
uint16_t GetPacketSize(uint8_t* pucRxBuf)
{
    uint16_t ushLength = 0U;
    if(IsTwoByteLengthPacket(pucRxBuf) == SET_WCL)
    {
        ushLength = (((uint16_t) pucRxBuf[1] << 8) | pucRxBuf[2]);
    }
    else
    {
        ushLength = pucRxBuf[1];
    }

    return ushLength;
}
uint16_t GetExtendedPacketSize(uint8_t* pucRxBuf)
{
    return (((uint16_t) pucRxBuf[4] << 8) | pucRxBuf[5]);
}
uint8_t CheckSum_Maker(uint8_t* pucBuffer, uint16_t ushLength)
{
    uint16_t ushLoopCnt;
    uint8_t ucCheckSum = 0;
    for (ushLoopCnt = 0; ushLoopCnt < ushLength; ushLoopCnt++)
    {
        ucCheckSum += pucBuffer[ushLoopCnt];
    }
    ucCheckSum ^= 0x55;

    return (ucCheckSum);
}

uint16_t Generate_CRC_16bit(uint8_t* p_bin, uint16_t n_length)
{
    uint16_t n_i;
    uint16_t n_crc;
    uint16_t n_temp;
    uint16_t n_quick;

    n_crc = 0x0000;
    for (n_i = 0; n_i < n_length; n_i++)
    {
        n_temp = (n_crc >> 8) ^ p_bin[n_i];
        n_crc <<= 8;
        n_quick = n_temp ^ (n_temp >> 4);
        n_crc ^= n_quick;
        n_quick <<= 5;
        n_crc ^= n_quick;
        n_quick <<= 7;
        n_crc ^= n_quick;
    }
    return(n_crc);
}

void Receive_WiFi_FrameData(uint8_t ucData)
{
    static uint8_t aucRxBuf[WIFI_RECV_BUF_SIZE];
    static uint16_t ushRecvCount;
    static T_WIFI_RECV_STATE mucRecvStep;
    static uint16_t mushSize;
    uint16_t ushCheckSumIndex;
    uint16_t ushCrc16;

    if (ushRecvCount > 0 && bEndFrame)
    {
        ushRecvCount = 0;
        mucRecvStep = WIFI_RECV_STARTBYTE_CHECK;
    }

    switch (mucRecvStep)
    {
        case WIFI_RECV_STARTBYTE_CHECK:
            if (ucData == WIFI_START_BYTE)
            {
                ushRecvCount = 0;
                aucRxBuf[ushRecvCount] = ucData;
                ushRecvCount++;
                mucRecvStep = WIFI_RECV_4BYTE_CHECK;
            }
            break;

        case WIFI_RECV_4BYTE_CHECK:

            aucRxBuf[ushRecvCount] = ucData;
            ushRecvCount++;

            if(ushRecvCount == 4)
            {
                mushSize = GetPacketSize(aucRxBuf);
                if(mushSize == 0xFF && IsExtendedFramePacket(aucRxBuf) == SET_WCL)
                {
                    mucRecvStep = WIFI_RECV_6BYTE_CHECK;
                }
                else
                {
                    mucRecvStep = WIFI_RECV_DATA_CHECK;
                }
            }
            break;

        case WIFI_RECV_6BYTE_CHECK: //EXTENDED FRAMEID
            aucRxBuf[ushRecvCount] = ucData;
            ushRecvCount++;

            if(ushRecvCount == 6)
            {
                mushSize = GetExtendedPacketSize(aucRxBuf);
                mucRecvStep = WIFI_RECV_DATA_CHECK;
            }
            break;

        default: /* case WIFI_RECV_DATA_CHECK: */
            aucRxBuf[ushRecvCount] = ucData;
            ushRecvCount++;
            if(mushSize == ushRecvCount)
            {

                if(IsExtendedFramePacket(aucRxBuf) == SET_WCL)
                {
                    /* CRC16 */
                    ushCheckSumIndex = mushSize - 3;
                    ushCrc16 = (uint16_t)aucRxBuf[ushCheckSumIndex] << 8;
                    ushCrc16 |= aucRxBuf[ushCheckSumIndex+1];

                    if(Generate_CRC_16bit(aucRxBuf, mushSize - 3) == ushCrc16)
                    {
                        memcpy(maucWiFiRecvData, aucRxBuf, mushSize);
                        mushWiFiRecvDataSize = mushSize;
                    }
                }
                else
                {
                    /* CheckSum */
                    ushCheckSumIndex = mushSize - 2;
                    if(CheckSum_Maker(aucRxBuf, mushSize - 2) == aucRxBuf[ushCheckSumIndex])
                    {
                        memcpy(maucWiFiRecvData, aucRxBuf, mushSize);
                        mushWiFiRecvDataSize = mushSize;
                    }
                }

                ushRecvCount = 0;
                mucRecvStep = WIFI_RECV_STARTBYTE_CHECK;
            }
            break;
    }
}
