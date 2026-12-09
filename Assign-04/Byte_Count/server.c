#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 9000

void separateFinalFrame(char finalFrame[])
{
    int len = strlen(finalFrame);
    int i = 0, frameNo = 1;
    char msg[100];

    while (i < len)
    {
        int byteCount = 0;
        while (i < len && finalFrame[i] >= '0' && finalFrame[i] <= '9')
        {
            byteCount = byteCount * 10 + (finalFrame[i] - '0');
            i++;
        }

        if (byteCount <= 0 || i + byteCount > len)
        {
            printf("Invalid frame format.\n");
            return;
        }

        strncpy(msg, &finalFrame[i], byteCount);
        msg[byteCount] = '\0';

        printf("\nFrame %d\n", frameNo++);
        printf("Byte count : %d\n", byteCount);
        printf("Message    : %s\n", msg);

        i += byteCount;
    }
}

int main()
{
    int srv = socket(AF_INET, SOCK_STREAM, 0);

    int opt = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in server = {0};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(srv, (struct sockaddr *)&server, sizeof(server));
    listen(srv, 3);
    printf("Waiting for client...\n");

    int client = accept(srv, NULL, NULL);

    char finalFrame[1000];
    int n = recv(client, finalFrame, sizeof(finalFrame) - 1, 0);
    if (n > 0)
    {
        finalFrame[n] = '\0';
        printf("Received final frame: %s\n", finalFrame);
        separateFinalFrame(finalFrame);

        send(client, "OK", 3, 0);
    }

    close(client);
    close(srv);
    return 0;
}