#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "frame.h"
#include "checksum.h"

#define SERVER_PORT 8080
#define ASSOCIATION_ID 0x1234

// MAC addresses (Dishant Hirpara)
uint8_t CLIENT_MAC[6] = {0x44, 0x48, 0x01, 0x02, 0x03, 0x04};
uint8_t AP_MAC[6] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x44};

int sockfd;

void init_frame_control(FrameControl *fc, uint8_t type, uint8_t subtype, uint8_t to_ds, uint8_t from_ds) {
    fc->protocol_version = 0;
    fc->type = type;
    fc->subtype = subtype;
    fc->to_ds = to_ds;
    fc->from_ds = from_ds;
    fc->more_frag = 0;
    fc->retry = 0;
    fc->power_mgmt = 0;
    fc->more_data = 0;
    fc->wep = 0;
    fc->order = 0;
}

void init_frame(IEEE80211Frame *frame, uint8_t type, uint8_t subtype, uint16_t duration,
                uint8_t *addr1, uint8_t *addr2, uint8_t *addr3, uint8_t to_ds, uint8_t from_ds) {
    memset(frame, 0, sizeof(IEEE80211Frame));
    init_frame_control(&frame->frame_control, type, subtype, to_ds, from_ds);
    frame->duration_id = duration;
    memcpy(frame->address1, addr1, 6);
    memcpy(frame->address2, addr2, 6);
    memcpy(frame->address3, addr3, 6);
    frame->sequence_control = 0;
    memset(frame->address4, 0, 6);
    memset(frame->payload, 0xFF, MAX_PAYLOAD_SIZE);
}

void calculate_fcs(IEEE80211Frame *frame) {
    frame->fcs = getCheckSumValue(frame, sizeof(IEEE80211Frame), 0, 4);
}

void send_frame(UDPPayload *payload, struct sockaddr_in *client_addr) {
    payload->start_of_frame = htons(START_OF_FRAME);
    payload->end_of_frame = htons(END_OF_FRAME);

    sendto(sockfd, payload, sizeof(UDPPayload), 0,
           (struct sockaddr*)client_addr, sizeof(*client_addr));
}

int verify_fcs(IEEE80211Frame *frame) {
    uint32_t received_fcs = frame->fcs;
    uint32_t calculated_fcs = getCheckSumValue(frame, sizeof(IEEE80211Frame), 0, 4);

    return (received_fcs == calculated_fcs);
}

void print_frame_info(IEEE80211Frame *frame, const char *frame_name) {
    printf("AP: Received %s\n", frame_name);
    printf("    Type: %d, Subtype: %d, Duration: %d\n",
           frame->frame_control.type, frame->frame_control.subtype, frame->duration_id);
}

void handle_association_request(UDPPayload *recv_payload, struct sockaddr_in *client_addr) {
    print_frame_info(&recv_payload->frame, "Association Request");

    if (!verify_fcs(&recv_payload->frame)) {
        printf("FCS (Frame Check Sequence) Error\n");
        return;
    }

    UDPPayload send_payload;
    init_frame(&send_payload.frame, FRAME_TYPE_MANAGEMENT, SUBTYPE_ASSOCIATION_RESPONSE,
               ASSOCIATION_ID, CLIENT_MAC, AP_MAC, AP_MAC, 0, 1);
    calculate_fcs(&send_payload.frame);

    printf("AP: Sending Association Response (ID: 0x%04X)\n", ASSOCIATION_ID);
    send_frame(&send_payload, client_addr);
}

void handle_probe_request(UDPPayload *recv_payload, struct sockaddr_in *client_addr) {
    print_frame_info(&recv_payload->frame, "Probe Request");

    if (!verify_fcs(&recv_payload->frame)) {
        printf("FCS (Frame Check Sequence) Error\n");
        return;
    }

    UDPPayload send_payload;
    init_frame(&send_payload.frame, FRAME_TYPE_MANAGEMENT, SUBTYPE_PROBE_RESPONSE,
               0x5678, CLIENT_MAC, AP_MAC, AP_MAC, 0, 1);
    calculate_fcs(&send_payload.frame);

    printf("AP: Sending Probe Response\n");
    send_frame(&send_payload, client_addr);
}

void handle_rts(UDPPayload *recv_payload, struct sockaddr_in *client_addr) {
    print_frame_info(&recv_payload->frame, "RTS");

    if (!verify_fcs(&recv_payload->frame)) {
        printf("FCS (Frame Check Sequence) Error\n");
        return;
    }

    uint16_t duration = recv_payload->frame.duration_id - 1;

    UDPPayload send_payload;
    init_frame(&send_payload.frame, FRAME_TYPE_CONTROL, SUBTYPE_CTS,
               duration, CLIENT_MAC, AP_MAC, AP_MAC, 0, 1);
    calculate_fcs(&send_payload.frame);

    printf("AP: Sending CTS (Duration: %d)\n", duration);
    send_frame(&send_payload, client_addr);
}

void handle_data(UDPPayload *recv_payload, struct sockaddr_in *client_addr) {
    print_frame_info(&recv_payload->frame, "Data Frame");

    if (!verify_fcs(&recv_payload->frame)) {
        printf("FCS (Frame Check Sequence) Error\n");
        return;
    }

    uint16_t duration = recv_payload->frame.duration_id > 0 ? recv_payload->frame.duration_id - 1 : 0;

    UDPPayload send_payload;
    init_frame(&send_payload.frame, FRAME_TYPE_CONTROL, SUBTYPE_ACK,
               duration, CLIENT_MAC, AP_MAC, AP_MAC, 0, 1);
    calculate_fcs(&send_payload.frame);

    printf("AP: Sending ACK\n");
    send_frame(&send_payload, client_addr);
}

void process_frame(UDPPayload *payload, struct sockaddr_in *client_addr) {
    IEEE80211Frame *frame = &payload->frame;
    uint8_t type = frame->frame_control.type;
    uint8_t subtype = frame->frame_control.subtype;

    if (type == FRAME_TYPE_MANAGEMENT) {
        if (subtype == SUBTYPE_ASSOCIATION_REQUEST) {
            handle_association_request(payload, client_addr);
        } else if (subtype == SUBTYPE_PROBE_REQUEST) {
            handle_probe_request(payload, client_addr);
        }
    } else if (type == FRAME_TYPE_CONTROL) {
        if (subtype == SUBTYPE_RTS) {
            handle_rts(payload, client_addr);
        }
    } else if (type == FRAME_TYPE_DATA) {
        if (subtype == SUBTYPE_DATA) {
            handle_data(payload, client_addr);
        }
    }
}

int main() {
    struct sockaddr_in server_addr, client_addr;
    UDPPayload recv_payload;
    socklen_t addr_len = sizeof(client_addr);

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(SERVER_PORT);

    if (bind(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Access Point started on port %d\n", SERVER_PORT);
    printf("AP MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
           AP_MAC[0], AP_MAC[1], AP_MAC[2],
           AP_MAC[3], AP_MAC[4], AP_MAC[5]);
    printf("Waiting for frames from client...\n\n");

    while (1) {
        int n = recvfrom(sockfd, &recv_payload, sizeof(UDPPayload), 0,
                        (struct sockaddr*)&client_addr, &addr_len);

        if (n > 0) {
            if (ntohs(recv_payload.start_of_frame) == START_OF_FRAME &&
                ntohs(recv_payload.end_of_frame) == END_OF_FRAME) {
                process_frame(&recv_payload, &client_addr);
                printf("\n");
            } else {
                printf("AP: Invalid frame received (incorrect frame markers)\n\n");
            }
        }
    }

    close(sockfd);
    return 0;
}
