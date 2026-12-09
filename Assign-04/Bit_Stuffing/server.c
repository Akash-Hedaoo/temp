#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 9000
#define FLAG "01111110"

void extractAndDestuff(char finalFrame[])
{
    int len = strlen(finalFrame);
    int inFrame = 0;
    int frameNo = 1;
    int j = 0, k = 0, ones = 0;
    char stuffed[250], orig[100];

    for (int i = 0; i < len; i++)
    {
        if (strncmp(&finalFrame[i], FLAG, 8) == 0)
        {
            if (inFrame == 0)
            {
                inFrame = 1;
                strcpy(stuffed, FLAG);
                k = 8;
                j = 0;
                ones = 0;
            }
            else
            {
                stuffed[k] = '\0';
                strcat(stuffed, FLAG);
                orig[j] = '\0';

                printf("\nFrame %d\n", frameNo);
                printf("Received stuffed : %s\n", stuffed);
                printf("Original bits    : %s\n", orig);

                frameNo++;
                inFrame = 0;
            }
            i += 7;
        }
        else if (inFrame == 1)
        {
            stuffed[k++] = finalFrame[i];
            orig[j++] = finalFrame[i];

            if (finalFrame[i] == '1')
            {
                ones++;
            }
            else
            {
                ones = 0;
            }

            if (ones == 5 && finalFrame[i + 1] == '0')
            {
                stuffed[k++] = finalFrame[i + 1];
                i++;
                ones = 0;
            }
        }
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
        extractAndDestuff(finalFrame);

        send(client, "OK", 3, 0);
    }

    close(client);
    close(srv);
    return 0;
}