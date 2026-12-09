
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

int send_all(int sock, void *buffer, int size)
{
    int sent = 0;

    while (sent < size)
    {
        int n = send(sock, (char *)buffer + sent,
                     size - sent, 0);

        if (n <= 0)
            return -1;

        sent += n;
    }

    return sent;
}

int recv_all(int sock, void *buffer, int size)
{
    int received = 0;

    while (received < size)
    {
        int n = recv(sock, (char *)buffer + received,
                     size - received, 0);

        if (n <= 0)
            return -1;

        received += n;
    }

    return received;
}

int main()
{
    int server_sock, client_sock;

    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    if (server_sock < 0)
    {
        perror("socket");
        return 1;
    }

    int opt = 1;

    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_sock, (struct sockaddr *)&server,
             sizeof(server)) < 0)
    {
        perror("bind");
        close(server_sock);
        return 1;
    }

    if (listen(server_sock, 5) < 0)
    {
        perror("listen");
        close(server_sock);
        return 1;
    }

    printf("Server waiting for client...\n");

    client_sock = accept(server_sock, NULL, NULL);

    if (client_sock < 0)
    {
        perror("accept");
        close(server_sock);
        return 1;
    }

    int cfg[5];

    if (recv_all(client_sock, cfg, sizeof(cfg)) < 0)
    {
        printf("Failed to receive configuration\n");
        close(client_sock);
        close(server_sock);
        return 1;
    }

    int TT = cfg[0];
    int TP = cfg[1];
    int W = cfg[2];
    int N = cfg[3];
    int loss_count = cfg[4];

    if (TT <= 0 || TP < 0 || W <= 0 ||
        N <= 0 || loss_count < 0 || loss_count > N)
    {
        printf("Invalid configuration\n");
        close(client_sock);
        close(server_sock);
        return 1;
    }

    int lost[loss_count > 0 ? loss_count : 1];

    if (loss_count > 0)
    {
        if (recv_all(client_sock, lost,
                     loss_count * sizeof(int)) < 0)
        {
            printf("Failed to receive lost packets\n");
            close(client_sock);
            close(server_sock);
            return 1;
        }
    }

    int received[N + 1];
    int dropped[N + 1];

    memset(received, 0, sizeof(received));
    memset(dropped, 0, sizeof(dropped));

    int recv_base = 1;

    // Every lost packet is transmitted twice:
    // first transmission (lost) + retransmission.
    int total_transmissions = N + loss_count;

    printf("\n--------------------------------\n");
    printf("Selective Repeat Receiver\n");
    printf("--------------------------------\n");

    printf("TT = %d\n", TT);
    printf("TP = %d\n", TP);
    printf("Window Size = %d\n", W);
    printf("Total Packets = %d\n", N);

    printf("Lost packets: ");

    if (loss_count == 0)
        printf("None");

    for (int i = 0; i < loss_count; i++)
        printf("%d ", lost[i]);

    printf("\n");

    // Receive original packets and retransmissions
    for (int count = 0; count < total_transmissions; count++)
    {
        int data[2];

        if (recv_all(client_sock, data, sizeof(data)) < 0)
        {
            printf("Client disconnected\n");
            break;
        }

        int packet = data[0];
        int arrival = data[1];
        int ack = -1;

        if (packet < 1 || packet > N)
        {
            printf("Invalid packet received\n");
            send_all(client_sock, &ack, sizeof(ack));
            continue;
        }

        printf("\nReceived Packet %d\n", packet);

        printf("  Arrival Time: %d\n", arrival);

        // Simulate first transmission loss
        int simulate_loss = 0;

        for (int i = 0; i < loss_count; i++)
        {
            if (lost[i] == packet && !dropped[packet])
            {
                simulate_loss = 1;
                break;
            }
        }

        if (simulate_loss)
        {
            printf("Packet %d LOST during transmission!\n",
                   packet);

            dropped[packet] = 1;
        }
        else if (packet >= recv_base &&
                 packet < recv_base + W)
        {
            printf("Packet %d accepted\n", packet);

            if (!received[packet])
            {
                received[packet] = 1;

                printf("  TT : %d -> %d\n",
                       arrival, arrival + TT);

                printf("  TP : %d -> %d\n",
                       arrival + TT,
                       arrival + TT + TP);
            }
            else
            {
                printf("Duplicate packet %d received\n",
                       packet);
            }

            // Individual ACK
            ack = packet;

            printf("Sending ACK %d\n", ack);

            // Slide receiver window across consecutive packets
            while (recv_base <= N && received[recv_base])
            {
                recv_base++;
            }

            printf("Receiver Window: [ ");

            for (int i = recv_base;
                 i < recv_base + W && i <= N; i++)
            {
                printf("%d ", i);
            }

            printf("]\n");
        }
        else if (packet < recv_base)
        {
            // Duplicate old packet: send its ACK again
            printf("Duplicate old packet %d\n", packet);

            ack = packet;

            printf("Resending ACK %d\n", ack);
        }
        else
        {
            printf("Packet outside receiver window\n");
        }

        if (send_all(client_sock, &ack, sizeof(ack)) < 0)
        {
            printf("Failed to send ACK\n");
            break;
        }
    }

    printf("\nReceiver completed transmission.\n");

    close(client_sock);
    close(server_sock);

    return 0;
}
