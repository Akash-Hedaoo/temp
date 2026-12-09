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
    char bits[100];
    printf("Enter binary data: ");
    scanf("%s", bits);

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in server = {0};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    Packet p;
    for (int i = 0; bits[i] != '\0'; i++) {
        p.seqNo = i;
        p.frequency = freqBands[hopSequence[i % 8]];

        if (bits[i] == '1') {
            strcpy(p.data, "111");
        } else {
            strcpy(p.data, "000");
        }

        sendto(sock, &p, sizeof(p), 0, (struct sockaddr *)&server, sizeof(server));
        printf("Sent Seq %d | Freq = %d Hz | Data = %s\n", p.seqNo, p.frequency, p.data);
        sleep(1);
    }

    // Send END signal
    p.seqNo = -1;
    sendto(sock, &p, sizeof(p), 0, (struct sockaddr *)&server, sizeof(server));

    close(sock);
    return 0;
}