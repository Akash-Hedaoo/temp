#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

int main()
{
    int srv = socket(AF_INET, SOCK_STREAM, 0);

    int opt = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));

    a.sin_family = AF_INET;
    a.sin_port = htons(9000);
    a.sin_addr.s_addr = INADDR_ANY;

    bind(srv, (struct sockaddr *)&a, sizeof(a));

    listen(srv, 3);

    int c = accept(srv, NULL, NULL);

    int cfg[3];
    int tt, tp, n;

    recv(c, cfg, sizeof(cfg), MSG_WAITALL);

    tt = cfg[0];
    tp = cfg[1];
    n = cfg[2];

    printf("Receiver ready: TT=%d TP=%d N=%d\n\n", tt, tp, n);

    int cnt = 0, currtime;
    int data[2];
    int packet_no;

    while (cnt < n)
    {
        recv(c, data, sizeof(data), MSG_WAITALL);

        packet_no = data[0];
        currtime = data[1];

        printf("\nReceived at %d\n", currtime);
        printf("Sending ACK\n");
        printf("Packet %d\n", packet_no);

        printf("  TT : %d -> %d\n", currtime, currtime + tt);
        currtime += tt;

        printf("  TP : %d -> %d\n\n", currtime, currtime + tp);
        currtime += tp;

        send(c, &packet_no, sizeof(packet_no), 0);

        cnt++;
    }

    close(c);
    close(srv);

    return 0;
}