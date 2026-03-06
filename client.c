#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include "frame.h"
#include "checksum.h"

#define SERVER_PORT 8080
#define ACK_TIMEOUT 3
#define MAX_RETRIES 3

// MAC addresses (Dishant Hirpara)
uint8_t CLIENT_MAC[6] = {0x44, 0x48, 0x01, 0x02, 0x03, 0x04};
uint8_t AP_MAC[6] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x44};

int sockfd;
struct sockaddr_in server_addr;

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

void send_frame(UDPPayload *payload) {
    payload->start_of_frame = htons(START_OF_FRAME);
    payload->end_of_frame = htons(END_OF_FRAME);

    sendto(sockfd, payload, sizeof(UDPPayload), 0,
           (struct sockaddr*)&server_addr, sizeof(server_addr));
}

int receive_frame_with_timeout(UDPPayload *payload, int timeout_sec) {
    struct timeval tv;
    tv.tv_sec = timeout_sec;
    tv.tv_usec = 0;
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    socklen_t addr_len = sizeof(server_addr);
    int n = recvfrom(sockfd, payload, sizeof(UDPPayload), 0,
                     (struct sockaddr*)&server_addr, &addr_len);

    if (n > 0) {
        uint32_t received_fcs = payload->frame.fcs;
        uint32_t calculated_fcs = getCheckSumValue(&payload->frame, sizeof(IEEE80211Frame), 0, 4);

        if (received_fcs == calculated_fcs) {
            return 1;
        } else {
            printf("Client: FCS mismatch in received frame\n");
            return 0;
        }
    }
    return 0;
}

int send_and_wait_for_response(UDPPayload *send_payload, UDPPayload *recv_payload,
                                const char *request_name, const char *response_name) {
    int retry_count = 0;

    while (retry_count < MAX_RETRIES) {
        printf("Client: Sending %s (Attempt %d)\n", request_name, retry_count + 1);
        send_frame(send_payload);

        if (receive_frame_with_timeout(recv_payload, ACK_TIMEOUT)) {
            printf("Client: Received %s\n", response_name);
            return 1;
        }

        retry_count++;
    }

    printf("Access Point does not respond\n");
    return 0;
}

void association_procedure() {
    UDPPayload send_payload, recv_payload;

    printf("\n=== Association Request/Response ===\n");
    init_frame(&send_payload.frame, FRAME_TYPE_MANAGEMENT, SUBTYPE_ASSOCIATION_REQUEST,
               0, AP_MAC, CLIENT_MAC, AP_MAC, 1, 0);
    calculate_fcs(&send_payload.frame);

    if (!send_and_wait_for_response(&send_payload, &recv_payload,
                                     "Association Request", "Association Response")) {
        return;
    }
}

void probe_procedure() {
    UDPPayload send_payload, recv_payload;

    printf("\n=== Probe Request/Response ===\n");
    init_frame(&send_payload.frame, FRAME_TYPE_MANAGEMENT, SUBTYPE_PROBE_REQUEST,
               0, AP_MAC, CLIENT_MAC, AP_MAC, 1, 0);
    calculate_fcs(&send_payload.frame);

    if (!send_and_wait_for_response(&send_payload, &recv_payload,
                                     "Probe Request", "Probe Response")) {
        return;
    }
}

void rts_cts_procedure(uint16_t duration) {
    UDPPayload send_payload, recv_payload;

    printf("\n=== RTS/CTS Exchange ===\n");
    init_frame(&send_payload.frame, FRAME_TYPE_CONTROL, SUBTYPE_RTS,
               duration, AP_MAC, CLIENT_MAC, AP_MAC, 1, 0);
    calculate_fcs(&send_payload.frame);

    if (!send_and_wait_for_response(&send_payload, &recv_payload,
                                     "RTS", "CTS")) {
        return;
    }
}

void data_transfer() {
    UDPPayload send_payload, recv_payload;

    printf("\n=== Data Transfer ===\n");
    init_frame(&send_payload.frame, FRAME_TYPE_DATA, SUBTYPE_DATA,
               2, AP_MAC, CLIENT_MAC, AP_MAC, 1, 0);

    for (int i = 0; i < 100; i++) {
        send_payload.frame.payload[i] = 'A' + (i % 26);
    }

    calculate_fcs(&send_payload.frame);

    if (!send_and_wait_for_response(&send_payload, &recv_payload,
                                     "Data Frame", "ACK")) {
        return;
    }
}

void test_fcs_error() {
    UDPPayload send_payload;

    printf("\n=== FCS Error Test ===\n");
    init_frame(&send_payload.frame, FRAME_TYPE_DATA, SUBTYPE_DATA,
               2, AP_MAC, CLIENT_MAC, AP_MAC, 1, 0);

    send_payload.frame.fcs = 0xDEADBEEF;

    printf("Client: Sending Data Frame with incorrect FCS\n");
    send_frame(&send_payload);

    sleep(1);
}

void send_multiple_frames() {
    UDPPayload send_payload, recv_payload;

    printf("\n=== Sending 5 Fragmented Frames ===\n");

    rts_cts_procedure(12);

    for (int i = 0; i < 5; i++) {
        printf("\nClient: Sending Fragment %d/5\n", i + 1);

        init_frame(&send_payload.frame, FRAME_TYPE_DATA, SUBTYPE_DATA,
                   10 - (i * 2), AP_MAC, CLIENT_MAC, AP_MAC, 1, 0);

        send_payload.frame.frame_control.more_frag = (i < 4) ? 1 : 0;
        send_payload.frame.sequence_control = i;

        sprintf((char*)send_payload.frame.payload, "Fragment %d data", i + 1);

        calculate_fcs(&send_payload.frame);

        send_frame(&send_payload);

        if (receive_frame_with_timeout(&recv_payload, ACK_TIMEOUT)) {
            printf("Client: Received ACK for Fragment %d\n", i + 1);
        } else {
            printf("Client: No ACK received for Fragment %d\n", i + 1);
        }
    }
}

void send_mixed_frames() {
    UDPPayload send_payload, recv_payload;

    printf("\n=== Sending 5 Frames (1 Correct, 4 with Errors) ===\n");

    rts_cts_procedure(12);

    for (int i = 0; i < 5; i++) {
        printf("\nClient: Sending Fragment %d/5\n", i + 1);

        init_frame(&send_payload.frame, FRAME_TYPE_DATA, SUBTYPE_DATA,
                   10 - (i * 2), AP_MAC, CLIENT_MAC, AP_MAC, 1, 0);

        send_payload.frame.frame_control.more_frag = (i < 4) ? 1 : 0;
        send_payload.frame.sequence_control = i;

        sprintf((char*)send_payload.frame.payload, "Fragment %d data", i + 1);

        if (i == 0) {
            calculate_fcs(&send_payload.frame);
        } else {
            send_payload.frame.fcs = 0xBADBAD00 + i;
        }

        send_frame(&send_payload);

        int retry_count = 0;
        int ack_received = 0;

        while (retry_count < MAX_RETRIES && !ack_received) {
            if (receive_frame_with_timeout(&recv_payload, ACK_TIMEOUT)) {
                printf("Client: Received ACK for Fragment %d\n", i + 1);
                ack_received = 1;
            } else {
                retry_count++;
                if (retry_count < MAX_RETRIES) {
                    printf("Client: Timeout, retransmitting Fragment %d (Attempt %d)\n", i + 1, retry_count + 1);
                    send_frame(&send_payload);
                }
            }
        }

        if (!ack_received) {
            printf("Access Point does not respond\n");
        }
    }
}

int main(int argc, char *argv[]) {
    char *server_ip = "127.0.0.1";

    if (argc > 1) {
        server_ip = argv[1];
    }

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(server_ip);

    printf("Client started. Connecting to AP at %s:%d\n", server_ip, SERVER_PORT);
    printf("Client MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
           CLIENT_MAC[0], CLIENT_MAC[1], CLIENT_MAC[2],
           CLIENT_MAC[3], CLIENT_MAC[4], CLIENT_MAC[5]);
    printf("AP MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
           AP_MAC[0], AP_MAC[1], AP_MAC[2],
           AP_MAC[3], AP_MAC[4], AP_MAC[5]);

    association_procedure();
    sleep(1);

    probe_procedure();
    sleep(1);

    rts_cts_procedure(4);
    sleep(1);

    data_transfer();
    sleep(1);

    test_fcs_error();
    sleep(2);

    send_multiple_frames();
    sleep(1);

    send_mixed_frames();

    printf("\n=== All tests completed ===\n");

    close(sockfd);
    return 0;
}
