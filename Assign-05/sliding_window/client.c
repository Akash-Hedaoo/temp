#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

void print_window(int base, int window_size, int no_of_packets)
{
    printf("\nWindow: [ ");
    for (int i = base; i < base + window_size && i <= no_of_packets; i++)
        printf("%d ", i);
    printf("]\n\n");
}

int main()
{
    int tt, tp, window_size, no_of_packets;

    printf("TT TP: ");
    scanf("%d %d", &tt, &tp);

    printf("Enter window size: ");
    scanf("%d", &window_size);

    printf("Enter no of packets: ");
    scanf("%d", &no_of_packets);

    int client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    struct sockaddr_in server_address;
    memset(&server_address, 0, sizeof(server_address));
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(9000);
    server_address.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(client_socket, (struct sockaddr *)&server_address, sizeof(server_address)) < 0)
    {
        perror("Connection failed");
        close(client_socket);
        return 1;
    }

    int cfg[3] = {tt, tp, no_of_packets};
    send(client_socket, cfg, sizeof(cfg), 0);

    int ack_time[no_of_packets + 2];
    int data[2];

    int base = 1;
    int next_to_send = 1;
    int currtime = 0;
    int total_time = 0;

    print_window(base, window_size, no_of_packets);

    // 1. Send the first 'window_size' packets
    while (next_to_send <= window_size && next_to_send <= no_of_packets)
    {
        printf("Packet %d\n", next_to_send);

        printf("  TT : %d -> %d\n", currtime, currtime + tt);
        currtime += tt;

        printf("  TP : %d -> %d\n\n", currtime, currtime + tp);

        // ACK aayega: TP (data) + TT (ack) + TP (ack)
        ack_time[next_to_send] = currtime + tp + tt + tp;

        data[0] = next_to_send;
        data[1] = currtime + tp;     // receiver pe arrival time
        send(client_socket, data, sizeof(data), 0);

        next_to_send++;
    }

    // 2. Loop to receive ACKs and send the next packet
    while (base <= no_of_packets)
    {
        int ack_no;
        if (recv(client_socket, &ack_no, sizeof(int), MSG_WAITALL) <= 0) break;

        printf("  ACK %d received at %d\n", ack_no, ack_time[ack_no]);

        if (ack_time[ack_no] > total_time)
            total_time = ack_time[ack_no];

        base++; // Slide the window forward

        if (base <= no_of_packets)
            print_window(base, window_size, no_of_packets);

        // Send the next packet in line, if any remain
        if (next_to_send <= no_of_packets)
        {
            // window slot ACK aane par hi khulta hai
            if (currtime < ack_time[ack_no])
                currtime = ack_time[ack_no];

            printf("Packet %d\n", next_to_send);

            printf("  TT : %d -> %d\n", currtime, currtime + tt);
            currtime += tt;

            printf("  TP : %d -> %d\n\n", currtime, currtime + tp);

            ack_time[next_to_send] = currtime + tp + tt + tp;

            data[0] = next_to_send;
            data[1] = currtime + tp;
            send(client_socket, data, sizeof(data), 0);

            next_to_send++;
        }
    }

    printf("\nTransmission completed\n");
    printf("Total time = %d\n", total_time);

    close(client_socket);
    return 0;
}