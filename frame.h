#ifndef FRAME_H
#define FRAME_H

#include <stdint.h>

// Frame identifiers
#define START_OF_FRAME 0xFFFF
#define END_OF_FRAME 0xFFFF

// Maximum payload size
#define MAX_PAYLOAD_SIZE 2312

// Frame Control field structure (2 bytes)
typedef struct __attribute__((packed)) {
    uint8_t protocol_version:2;
    uint8_t type:2;
    uint8_t subtype:4;
    uint8_t to_ds:1;
    uint8_t from_ds:1;
    uint8_t more_frag:1;
    uint8_t retry:1;
    uint8_t power_mgmt:1;
    uint8_t more_data:1;
    uint8_t wep:1;
    uint8_t order:1;
} FrameControl;

// IEEE 802.11 Frame structure
typedef struct __attribute__((packed)) {
    FrameControl frame_control;
    uint16_t duration_id;
    uint8_t address1[6];
    uint8_t address2[6];
    uint8_t address3[6];
    uint16_t sequence_control;
    uint8_t address4[6];
    uint8_t payload[MAX_PAYLOAD_SIZE];
    uint32_t fcs;
} IEEE80211Frame;

// UDP Payload structure
typedef struct __attribute__((packed)) {
    uint16_t start_of_frame;
    IEEE80211Frame frame;
    uint16_t end_of_frame;
} UDPPayload;

// Frame types
#define FRAME_TYPE_MANAGEMENT 0x00
#define FRAME_TYPE_CONTROL 0x01
#define FRAME_TYPE_DATA 0x02

// Management frame subtypes
#define SUBTYPE_ASSOCIATION_REQUEST 0x00
#define SUBTYPE_ASSOCIATION_RESPONSE 0x01
#define SUBTYPE_PROBE_REQUEST 0x04
#define SUBTYPE_PROBE_RESPONSE 0x05

// Control frame subtypes
#define SUBTYPE_RTS 0x0B
#define SUBTYPE_CTS 0x0C
#define SUBTYPE_ACK 0x0D

// Data frame subtypes
#define SUBTYPE_DATA 0x00

#endif
