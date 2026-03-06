================================================================================
CSEN 331 Wireless & Mobile Networks Programming Assignment
IEEE 802.11 Client-AP Communication Simulator
================================================================================

AUTHOR INFORMATION:
-------------------
Name: Dishant Hirpara
Course: CSEN 331 - Wireless & Mobile Networks

PROJECT DESCRIPTION:
--------------------
This project implements a UDP-based client-server system that simulates IEEE
802.11 wireless communication between a mobile client and an Access Point (AP).
The implementation includes frame construction, FCS (Frame Check Sequence)
calculation, timeout and retry mechanisms, and error handling.

FILES INCLUDED:
---------------
1. client.c          - Client program (mobile station)
2. ap.c              - Access Point (AP) server program
3. frame.h           - IEEE 802.11 frame structure definitions
4. checksum.h        - FCS calculation functions
5. Makefile          - Compilation script
6. README.txt        - This file

COMPILATION INSTRUCTIONS:
-------------------------
To compile both programs, run:

    make

This will create two executables:
    - client (mobile client)
    - ap (Access Point server)

To compile individually:
    make client
    make ap

To clean compiled files:
    make clean

EXECUTION INSTRUCTIONS:
-----------------------
Step 1: Start the Access Point (AP) server
    Open a terminal window and run:

    ./ap

    The AP will start listening on port 8080.

Step 2: Start the Client
    Open a second terminal window and run:

    ./client

    Or to connect to a specific IP address:

    ./client <server_ip>

    Example:
    ./client 192.168.1.100

PROGRAM FEATURES:
-----------------
The implementation includes the following features as per the assignment
requirements:

1. Association Request/Response
   - Client sends association request to AP
   - AP responds with association response containing association ID

2. Probe Request/Response
   - Client sends probe request to discover AP
   - AP responds with probe response

3. RTS/CTS Exchange
   - Request To Send / Clear To Send handshake
   - Duration ID management for channel reservation

4. Data Transfer with ACK
   - Client sends data frames to AP
   - AP acknowledges with ACK frames
   - Proper payload handling (up to 2312 bytes)

5. FCS (Frame Check Sequence) Verification
   - All frames include 32-bit FCS checksum
   - Both sender and receiver verify frame integrity
   - Error detection and reporting

6. Timeout and Retry Mechanism
   - 3-second timeout for waiting for responses
   - Maximum 3 retries for each frame
   - "Access Point does not respond" error message after max retries

7. Multiple Frame Transmission
   - Sending 5 fragmented frames with proper sequencing
   - More Fragment bit management
   - Duration ID decrementing for each frame

8. Error Handling Tests
   - FCS error simulation (intentionally corrupted checksum)
   - Mixed frame test (1 correct + 4 with errors)
   - Proper error messages displayed

9. Frame Format Compliance
   - Start of Frame ID: 0xFFFF
   - End of Frame ID: 0xFFFF
   - IEEE 802.11 frame structure with all required fields
   - Proper To DS and From DS field settings

TESTING PROCEDURES:
-------------------
The client automatically performs the following test sequence:

1. Association procedure
2. Probe procedure
3. RTS/CTS exchange (single frame)
4. Data transfer with ACK
5. FCS error test (corrupted checksum)
6. Multiple frame transmission (5 correct frames)
7. Mixed frame transmission (1 correct + 4 with errors)

All three error conditions are tested:
   a) "FCS (Frame Check Sequence) Error" - when FCS validation fails
   b) "Access Point does not respond" - when no response after 3 retries
   c) "No ACK received from AP" - when ACK timeout occurs

SAMPLE OUTPUT:
--------------
AP Terminal:
    Access Point started on port 8080
    AP MAC: AA:BB:CC:DD:EE:44
    Waiting for frames from client...

    AP: Received Association Request
        Type: 0, Subtype: 0, Duration: 0
    AP: Sending Association Response (ID: 0x1234)
    ...

Client Terminal:
    Client started. Connecting to AP at 127.0.0.1:8080
    Client MAC: 44:48:01:02:03:04
    AP MAC: AA:BB:CC:DD:EE:44

    === Association Request/Response ===
    Client: Sending Association Request (Attempt 1)
    Client: Received Association Response
    ...

IMPLEMENTATION NOTES:
---------------------
1. Protocol Version: Set to 0 (current 802.11 standard)
2. MAC Addresses:
   - Client: 44:48:01:02:03:04
   - AP: AA:BB:CC:DD:EE:44
3. Port: 8080 (UDP)
4. Default Server IP: 127.0.0.1 (localhost)
5. ACK Timeout: 3 seconds
6. Maximum Retries: 3 attempts

FRAME CONTROL FIELD SETTINGS:
------------------------------
All frames use the following default settings (unless specified otherwise):
- Protocol Version: 0
- More Fragment: 0 (set to 1 for fragmented frames)
- Retry: 0
- Power Management: 0
- More Data: 0
- WEP: 0
- Order: 0
- Sequence Control: 0000 (incremented for fragments)
- Address 4: 00:00:00:00:00:00 (bridge address)

To DS and From DS settings:
- Client to AP: ToDS=1, FromDS=0
- AP to Client: ToDS=0, FromDS=1

TROUBLESHOOTING:
----------------
1. If "bind failed" error occurs:
   - Make sure port 8080 is not already in use
   - Try running with sudo: sudo ./ap

2. If client cannot connect:
   - Ensure AP is running first
   - Check firewall settings
   - Verify the IP address is correct

3. If compilation errors occur:
   - Ensure gcc is installed
   - Check that all .h files are in the same directory
   - Use make clean and recompile

ADDITIONAL NOTES:
-----------------
- The program uses packed structures (__attribute__((packed))) to avoid
  padding bytes that would affect FCS calculation
- All frame identifiers use network byte order (big-endian)
- The checksum function provided in the assignment is used without modification
- Error messages are displayed on screen as required
- All frame exchanges include proper FCS verification

================================================================================
End of README
================================================================================
