#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 9000
#define FLAG "FLAG"

void separateFinalFrame(char finalFrame[])
{
    int len = strlen(finalFrame);
    int inFrame = 0, frameNo = 1;
    int j = 0, k = 0;
    char stuffed[200], orig[100];

    for (int i = 0; i < len; i++)
    {
        if (inFrame == 0 && strncmp(&finalFrame[i], FLAG, 4) == 0)
        {
            inFrame = 1;
            strcpy(stuffed, FLAG);
            k = 4;
            j = 0;
            i += 3;
        }
        else if (inFrame == 1)
        {
            if (strncmp(&finalFrame[i], "ESCFLAG", 7) == 0)
            {
                strcpy(&stuffed[k], "ESCFLAG");
                k += 7;
                strcpy(&orig[j], FLAG);
                j += 4;
                i += 6;
            }
            else if (strncmp(&finalFrame[i], FLAG, 4) == 0)
            {
                stuffed[k] = '\0';
                strcat(stuffed, FLAG);
                orig[j] = '\0';

                printf("\nFrame %d\n", frameNo++);
                printf("Received Msg : %s\n", stuffed);
                printf("Original Msg : %s\n", orig);

                inFrame = 0;
                i += 3;
            }
            else
            {
                stuffed[k++] = finalFrame[i];
                orig[j++] = finalFrame[i];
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
        separateFinalFrame(finalFrame);

        send(client, "OK", 3, 0);
    }

    close(client);
    close(srv);
    return 0;
}