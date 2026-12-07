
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
    int server_fd, client_fd;
    struct sockaddr_in addr;
    char received[SIZE];
    char data[SIZE];
    char code[] = "1011011000";
    char block[11], result[11];
    int i, k = 0;
    char ch;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(server_fd, (struct sockaddr *)&addr, sizeof(addr));
    listen(server_fd, 1);

    printf("Server waiting for client...\n");

    client_fd = accept(server_fd, NULL, NULL);

    i = 0;
    while (i < SIZE - 1)
    {
        int n = recv(client_fd, &ch, 1, 0);

        if (n <= 0 || ch == '\0')
            break;

        received[i++] = ch;
    }
    received[i] = '\0';

    printf("Received encoded data: %s\n", received);

    // Decode each 10-bit block
    for (i = 0; i + 9 < strlen(received); i += 10)
    {
        strncpy(block, received + i, 10);
        block[10] = '\0';

        xorBits(block, code, result, 10);

        data[k++] = result[0];
    }

    data[k] = '\0';

    printf("Original data: %s\n", data);

    close(client_fd);
    close(server_fd);

    return 0;
}
