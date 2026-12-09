#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

void print_window(int base, int window_size, int no_of_packets)
{
    printf("Window: [ ");
    for (int i = base; i < base + window_size && i <= no_of_packets; i++)
        printf("%d ", i);
    printf("]\n");
}

int main()
{
    int tt, tp, window_size, no_of_packets, nth_lost;
    int base = 1;
    int packets_sent;
    int check_packet;
    int ack_no;
    int currtime = 0, total_time = 0;
    int data[2];

    printf("TT TP: ");
    scanf("%d %d", &tt, &tp);
    // printf("Enter window size: ");
    // scanf("%d", &window_size);

    // ws = min(1 + 2a, 2^k - 1), a = TP/TT 
    if (tt <= 0)
    {
        printf("TT should be greater than 0\n");
        return 1;
    }

    // ceil of 1+2a
    int opt_ws = (tt + 2 * tp + tt - 1) / tt;

    //  2^k - 1 >= 1 + 2a
    int k = 1;
    while ((1 << k) - 1 < opt_ws)
        k++;

    int max_ws = (1 << k) - 1;
    window_size = (opt_ws < max_ws) ? opt_ws : max_ws;

    printf("a = TP/TT = %.2f\n", (float)tp / tt);
    printf("1 + 2a = %d, k = %d, 2^k - 1 = %d\n", opt_ws, k, max_ws);
    printf("Window size = %d\n", window_size);


    printf("Enter no of packets: ");
    scanf("%d", &no_of_packets);
    printf("Every nth packet lost (0 = none): ");
    scanf("%d", &nth_lost);

    int rtt = 2 * tt + 2 * tp;
    int to = 3 * rtt;

    int tt_end[no_of_packets + 2];   // jab packet ka TT khatam hua (timer yahin se start)
    int ack_time[no_of_packets + 2]; // ACK sender tak kab pahunchega

    int client_socket = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in server_address;
    memset(&server_address, 0, sizeof(server_address));
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(8080);
    server_address.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(client_socket, (struct sockaddr *)&server_address, sizeof(server_address)) < 0)
    {
        perror("connect");
        return 1;
    }

    int cfg[5] = {window_size, no_of_packets, nth_lost, tt, tp};
    send(client_socket, cfg, sizeof(cfg), 0);

    while (base <= no_of_packets)
    {
        printf("\n");
        print_window(base, window_size, no_of_packets);
        printf("\n");

        packets_sent = 0;
        int next_to_send = base;

        // Send initial window
        while (next_to_send < base + window_size && next_to_send <= no_of_packets)
        {
            printf("Packet %d\n", next_to_send);
            printf("  TT : %d -> %d\n", currtime, currtime + tt);
            currtime += tt;
            printf("  TP : %d -> %d\n\n", currtime, currtime + tp);

            tt_end[next_to_send] = currtime;
            ack_time[next_to_send] = currtime + tp + tt + tp;

            data[0] = next_to_send;
            data[1] = currtime + tp;     // receiver pe arrival time
            send(client_socket, data, sizeof(data), 0);

            next_to_send++;
            packets_sent++;
        }

        // Process replies
        check_packet = base;
        for (int i = 0; i < packets_sent; i++)
        {
            recv(client_socket, &ack_no, sizeof(ack_no), MSG_WAITALL);

            if (ack_no != -1)
            {
                printf("  ACK %d received at %d\n", ack_no, ack_time[ack_no]);

                if (currtime < ack_time[ack_no])
                    currtime = ack_time[ack_no];
                if (ack_time[ack_no] > total_time)
                    total_time = ack_time[ack_no];

                base = ack_no + 1;

                if (base <= no_of_packets)
                {
                    printf("\n");
                    print_window(base, window_size, no_of_packets);
                    printf("\n");
                }

                // Send next packet entering the window
                if (next_to_send < base + window_size && next_to_send <= no_of_packets)
                {
                    printf("Packet %d\n", next_to_send);
                    printf("  TT : %d -> %d\n", currtime, currtime + tt);
                    currtime += tt;
                    printf("  TP : %d -> %d\n\n", currtime, currtime + tp);

                    tt_end[next_to_send] = currtime;
                    ack_time[next_to_send] = currtime + tp + tt + tp;

                    data[0] = next_to_send;
                    data[1] = currtime + tp;
                    send(client_socket, data, sizeof(data), 0);

                    next_to_send++;
                    packets_sent++;
                }
            }
            else
            {
                printf("  Packet %d not acked (lost or out of order)\n", check_packet);
            }

            check_packet++;
        }

        // Timer: base ack nahi hua to timeout ke baad Go Back N
        if (base <= no_of_packets)
        {
            int expiry = tt_end[base] + to;
            if (currtime < expiry)
                currtime = expiry;

            printf("\nTimeout for packet %d at %d\n", base, currtime);
            printf("Go back to packet %d\n", base);
        }
    }

    if (currtime > total_time)
        total_time = currtime;

    printf("\nAll packets sent and acknowledged!\n");
    printf("Total time = %d\n", total_time);
    close(client_socket);
    return 0;
}