#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define SIZE 10000

void xorBits(char a[], char b[], char result[], int n)
{
    for (int i = 0; i < n; i++)
    {
        if (a[i] == b[i])
            result[i] = '0';
        else
            result[i] = '1';
    }

    result[n] = '\0';
}

int main()
{
    int sock;
    struct sockaddr_in server_addr;
    char data[SIZE];
    char encoded[SIZE] = "";
    char code[] = "1011011000";
    char block[11], result[11];
    int i, j;

    printf("Enter binary data: ");
    scanf("%999s", data);

    // Validate binary input
    for (i = 0; data[i] != '\0'; i++)
    {
        if (data[i] != '0' && data[i] != '1')
        {
            printf("Invalid binary data!\n");
            return 1;
        }
    }

    if (i == 0 || i * 10 >= SIZE)
    {
        printf("Input too long or empty!\n");
        return 1;
    }

    // DSSS encoding
    for (i = 0; data[i] != '\0'; i++)
    {
        for (j = 0; j < 10; j++)
            block[j] = data[i];

        block[10] = '\0';

        xorBits(block, code, result, 10);

        strcat(encoded, result);
    }

    printf("Spreading code: %s\n", code);
    printf("Encoded data: %s\n", encoded);

    sock = socket(AF_INET, SOCK_STREAM, 0);

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1",
              &server_addr.sin_addr);

    connect(sock, (struct sockaddr *)&server_addr,
            sizeof(server_addr));

    send(sock, encoded, strlen(encoded) + 1, 0);

    printf("Encoded data sent to server.\n");

    close(sock);

    return 0;
}
