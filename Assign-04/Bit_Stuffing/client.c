#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 9000
#define FLAG "01111110"

void bitStuff(char *bits, char *stuffed)
{
    strcpy(stuffed, FLAG);
    int j = 8, ones = 0;

    for (int i = 0; bits[i] != '\0'; i++)
    {
        stuffed[j++] = bits[i];

        if (bits[i] == '1')
        {
            ones++;
        }
        else
        {
            ones = 0;
        }

        if (ones == 5)
        {
            stuffed[j++] = '0';
            ones = 0;
        }
    }

    stuffed[j] = '\0';
    strcat(stuffed, FLAG);
}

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

    char bits[100], stuffed[250], finalFrame[1000] = "";

    for (int i = 0; i < n; i++)
    {
        printf("Enter bits for frame %d: ", i + 1);
        scanf("%s", bits);

        bitStuff(bits, stuffed);
        printf("Stuffed frame %d: %s\n", i + 1, stuffed);

        strcat(finalFrame, stuffed);
    }

    printf("\nFinal frame sent: %s\n", finalFrame);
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