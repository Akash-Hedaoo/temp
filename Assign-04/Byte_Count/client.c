#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 9000

int main()
{
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in server = {0};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("Connection failed");
        return 1;
    }

    int n;
    printf("Enter number of frames: ");
    scanf("%d", &n);
    getchar();

    char msg[100], frame[120], finalFrame[1000] = "";

    for (int i = 0; i < n; i++)
    {
        printf("Enter message or bits: ");
        fgets(msg, sizeof(msg), stdin);
        msg[strcspn(msg, "\n")] = '\0';

        int len = strlen(msg);
        sprintf(frame, "%d%s", len, msg);

        printf("Original message : %s\n", msg);
        printf("Byte count       : %d\n", len);
        printf("Frame            : %s\n\n", frame);

        strcat(finalFrame, frame);
    }

    printf("Final frame sent: %s\n", finalFrame);
    send(sock, finalFrame, strlen(finalFrame) + 1, 0);

    char ack[10];
    int bytes = recv(sock, ack, sizeof(ack) - 1, 0);
    if (bytes > 0)
    {
        ack[bytes] = '\0';
        printf("Server response: %s\n", ack);
    }

    close(sock);
    return 0;
}