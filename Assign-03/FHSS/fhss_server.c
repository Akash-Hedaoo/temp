#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 9999

int freqBands[8] = {200, 300, 400, 500, 600, 700, 800, 900};
int hopSequence[8] = {0, 4, 2, 7, 1, 5, 3, 6};

typedef struct {
    int seqNo;
    int frequency;
    char data[4];
} Packet;

int main() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in server = {0}, client;
    socklen_t len = sizeof(client);

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    bind(sock, (struct sockaddr *)&server, sizeof(server));
    printf("FHSS Server listening on port %d...\n\n", PORT);

    char chunks[100][4];
    int count = 0;
    Packet p;

    while (1) {
        recvfrom(sock, &p, sizeof(p), 0, (struct sockaddr *)&client, &len);

        if (p.seqNo == -1) {
            break;
        }

        int expectedFreq = freqBands[hopSequence[p.seqNo % 8]];
        if (p.frequency != expectedFreq) {
            printf("Rejected Seq %d (Wrong frequency)\n", p.seqNo);
            continue;
        }

        strcpy(chunks[p.seqNo], p.data);
        if (p.seqNo + 1 > count) {
            count = p.seqNo + 1;
        }

        printf("Received Seq %d | Freq = %d Hz | Data = %s\n", p.seqNo, p.frequency, p.data);
    }

    char spread[300] = "", original[100];
    for (int i = 0; i < count; i++) {
        strcat(spread, chunks[i]);
        if (strcmp(chunks[i], "111") == 0) {
            original[i] = '1';
        } else {
            original[i] = '0';
        }
    }
    original[count] = '\0';

    printf("\nSpread Data    : %s\n", spread);
    printf("Recovered Data : %s\n", original);

    close(sock);
    return 0;
}