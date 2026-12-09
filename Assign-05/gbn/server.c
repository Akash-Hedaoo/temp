#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

int main()
{
    int window_size, no_of_packets, nth_lost, tt, tp;
    int packet_no, ack_no, currtime;
    int expected_packet = 1;
    int count = 0;
    int cfg[5], data[2];

    int server_socket = socket(AF_INET, SOCK_STREAM, 0);

    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in server_address;
    memset(&server_address, 0, sizeof(server_address));
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(8080);
    server_address.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_socket, (struct sockaddr *)&server_address, sizeof(server_address)) < 0)
    {
        perror("bind");
        close(server_socket);
        return 1;
    }

    listen(server_socket, 3);
    printf("Waiting for client...\n");

    int client_socket = accept(server_socket, NULL, NULL);
    if (client_socket < 0)
    {
        perror("accept");
        close(server_socket);
        return 1;
    }

    recv(client_socket, cfg, sizeof(cfg), MSG_WAITALL);
    window_size = cfg[0];
    no_of_packets = cfg[1];
    nth_lost = cfg[2];
    tt = cfg[3];
    tp = cfg[4];

    printf("Window = %d, Packets = %d, Lost every = %d, TT=%d TP=%d\n\n",
           window_size, no_of_packets, nth_lost, tt, tp);

    while (expected_packet <= no_of_packets)
    {
        if (recv(client_socket, data, sizeof(data), MSG_WAITALL) != sizeof(data))
            break;

        packet_no = data[0];
        currtime = data[1];

        printf("\nReceived at %d\n", currtime);

        ack_no = -1;

        if (packet_no == expected_packet)
        {
            count++;

            if (nth_lost != 0 && count == nth_lost)
            {
                printf("Packet %d simulated as lost\n", packet_no);
                count = 0;
            }
            else
            {
                printf("Packet %d accepted, sending ACK\n", packet_no);
                printf("  TT : %d -> %d\n", currtime, currtime + tt);
                currtime += tt;
                printf("  TP : %d -> %d\n", currtime, currtime + tp);
                ack_no = packet_no;
                expected_packet++;
            }
        }
        else
        {
            printf("Packet %d discarded (out of order, expected %d)\n", packet_no, expected_packet);
        }

        if (send(client_socket, &ack_no, sizeof(ack_no), 0) <= 0)
            break;
    }

    close(client_socket);
    close(server_socket);
    return 0;
}