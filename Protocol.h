#pragma once
#include <cstdint>


#pragma pack(push, 1)
struct MessageHeader {
    uint8_t commandId;
    uint8_t status;
    uint16_t reserved;
    uint32_t payloadSize;
};
#pragma pack(pop)


const uint8_t CMD_CONFIG     = 0x01;
const uint8_t CMD_DATA_SEND  = 0x02;
const uint8_t CMD_START_CALC = 0x03;
const uint8_t CMD_CHECK_STAT = 0x04;
const uint8_t CMD_GET_RESULT = 0x05;


const uint8_t ACK_CONFIG     = 0x11;
const uint8_t ACK_DATA       = 0x12;
const uint8_t ACK_START      = 0x13;
const uint8_t STATUS_RES     = 0x14;
const uint8_t RESULT_DATA    = 0x15;


const uint8_t STATUS_OK      = 0x00;
const uint8_t STATUS_ERROR   = 0x01;


const uint8_t CALC_IN_PROGRESS = 0x00;
const uint8_t CALC_DONE        = 0x01;
