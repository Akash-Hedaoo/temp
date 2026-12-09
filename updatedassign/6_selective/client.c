
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

void print_window(int base, int W, int N)
{
    printf("Window: [ ");

    for (int i = base; i < base + W && i <= N; i++)
        printf("%d ", i);

    printf("]\n");
}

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
    int TT, TP, W, N, loss_count;

    printf("Enter TT and TP: ");
    scanf("%d %d", &TT, &TP);

    printf("Enter window size: ");
    scanf("%d", &W);

    printf("Enter total number of packets: ");
    scanf("%d", &N);

    printf("Enter total number of packets lost: ");
    scanf("%d", &loss_count);

    if (TT <= 0 || TP < 0 || W <= 0 ||
        N <= 0 || loss_count < 0 || loss_count > N)
    {
        printf("Invalid input\n");
        return 1;
    }

    int lost[loss_count > 0 ? loss_count : 1];

    if (loss_count > 0)
    {
        printf("Enter lost packet numbers: ");

        for (int i = 0; i < loss_count; i++)
        {
            scanf("%d", &lost[i]);

            if (lost[i] < 1 || lost[i] > N)
            {
                printf("Invalid packet number\n");
                return 1;
            }

            for (int j = 0; j < i; j++)
            {
                if (lost[i] == lost[j])
                {
                    printf("Duplicate lost packet number\n");
                    return 1;
                }
            }
        }
    }

    int RTT = 2 * TT + 2 * TP;
    int timeout = 3 * RTT;

    int acked[N + 1];
    int sent[N + 1];
    int tt_end[N + 1];
    int ack_time[N + 1];

    memset(acked, 0, sizeof(acked));
    memset(sent, 0, sizeof(sent));
    memset(tt_end, 0, sizeof(tt_end));
    memset(ack_time, 0, sizeof(ack_time));

    int sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("socket");
        return 1;
    }

    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server,
                sizeof(server)) < 0)
    {
        perror("connect");
        close(sock);
        return 1;
    }

    int cfg[5] = {TT, TP, W, N, loss_count};

    if (send_all(sock, cfg, sizeof(cfg)) < 0)
    {
        perror("send");
        close(sock);
        return 1;
    }

    if (loss_count > 0 &&
        send_all(sock, lost, loss_count * sizeof(int)) < 0)
    {
        perror("send");
        close(sock);
        return 1;
    }

    int base = 1;
    int currtime = 0;
    int total_time = 0;

    while (base <= N)
    {
        printf("\n--------------------------------\n");
        print_window(base, W, N);
        printf("--------------------------------\n\n");

        int end = base + W - 1;

        if (end > N)
            end = N;

        int count = 0;
        int packets[W];

        // 1. Send all packets in the current window
        for (int i = base; i <= end; i++)
        {
            if (acked[i])
                continue;

            printf("Sending Packet %d\n", i);

            printf("  TT : %d -> %d\n",
                   currtime, currtime + TT);

            currtime += TT;

            printf("  TP : %d -> %d\n\n",
                   currtime, currtime + TP);

            tt_end[i] = currtime;
            ack_time[i] = currtime + 2 * TP + TT;

            int data[2] = {i, currtime + TP};

            if (send_all(sock, data, sizeof(data)) < 0)
            {
                perror("send");
                close(sock);
                return 1;
            }

            sent[i] = 1;
            packets[count++] = i;
        }

        // 2. Receive individual ACKs
        for (int i = 0; i < count; i++)
        {
            int ack;

            if (recv_all(sock, &ack, sizeof(ack)) < 0)
            {
                printf("Server disconnected\n");
                close(sock);
                return 1;
            }

            int packet = packets[i];

            if (ack == packet)
            {
                printf("ACK %d received at %d\n",
                       ack, ack_time[packet]);

                acked[packet] = 1;

                if (ack_time[packet] > currtime)
                    currtime = ack_time[packet];

                if (ack_time[packet] > total_time)
                    total_time = ack_time[packet];
            }
            else
            {
                printf("Packet %d not acknowledged\n", packet);
            }
        }

        // 3. Retransmit only sent packets without ACK
        for (int i = base; i <= end; i++)
        {
            if (sent[i] && !acked[i])
            {
                int expiry = tt_end[i] + timeout;

                if (currtime < expiry)
                    currtime = expiry;

                printf("\nTimeout for Packet %d at %d\n",
                       i, currtime);

                printf("Retransmitting Packet %d\n", i);

                printf("  TT : %d -> %d\n",
                       currtime, currtime + TT);

                currtime += TT;

                printf("  TP : %d -> %d\n\n",
                       currtime, currtime + TP);

                int data[2] = {i, currtime + TP};

                if (send_all(sock, data, sizeof(data)) < 0)
                {
                    perror("send");
                    close(sock);
                    return 1;
                }

                // Wait for individual ACK of retransmitted packet
                int ack;

                if (recv_all(sock, &ack, sizeof(ack)) < 0)
                {
                    printf("Server disconnected\n");
                    close(sock);
                    return 1;
                }

                ack_time[i] = currtime + 2 * TP + TT;

                if (ack == i)
                {
                    printf("ACK %d received at %d after retransmission\n",
                           ack, ack_time[i]);

                    acked[i] = 1;

                    currtime = ack_time[i];

                    if (currtime > total_time)
                        total_time = currtime;
                }
                else
                {
                    printf("Retransmission failed for Packet %d\n", i);
                }
            }
        }

        // 4. Slide sender window only over consecutive ACKs
        while (base <= N && acked[base])
        {
            base++;
        }
    }

    printf("\n--------------------------------\n");
    printf("All packets sent and acknowledged!\n");
    printf("Total transmission time = %d\n", total_time);
    printf("--------------------------------\n");

    close(sock);

    return 0;
}
