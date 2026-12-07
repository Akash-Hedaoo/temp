#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

void print_arr(const char *name, int arr[], int n) {
    printf("%-13s: [ ", name);
    for (int i = 0; i < n; i++) printf("%d ", arr[i]);
    printf("]\n");
}

int main() {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr = { AF_INET, htons(8080), inet_addr("127.0.0.1") };

    connect(s, (struct sockaddr *)&addr, sizeof(addr));

    int n;
    float tt, tp;
    printf("Enter number of frames (max 50): ");
    scanf("%d", &n);
    printf("Enter Transmission Time (Tt in ms): ");
    scanf("%f", &tt);
    printf("Enter Propagation Time (Tp in ms): ");
    scanf("%f", &tp);

    send(s, &n, sizeof(n), 0);
    send(s, &tt, sizeof(tt), 0);
    send(s, &tp, sizeof(tp), 0);

    int transmitted[50] = {0}, outstanding[50] = {0}, acknowledged[50] = {0};
    float total_time = 0;
    float timer = tt + 2 * tp;

    for (int i = 0; i < n; i++) {
        int seq = i % 2;

        // Before ACK arrives: frame is transmitted & outstanding
        transmitted[i] = 1;
        outstanding[i] = 1;

        printf("\n--- SENDER WINDOW (Sending Frame %d | Seq: %d) ---\n", i, seq);
        printf("Timer Started  : %.2f ms | Total Time: %.2f ms\n", timer, total_time);
        print_arr("Transmitted", transmitted, n);
        print_arr("Outstanding", outstanding, n);
        print_arr("Acknowledged", acknowledged, n);

        send(s, &i, sizeof(i), 0);
        send(s, &seq, sizeof(seq), 0);

        // Wait for ACK
        int ack;
        recv(s, &ack, sizeof(ack), 0);
        total_time += timer;

        if (ack == seq) {
            outstanding[i] = 0;
            acknowledged[i] = 1;
            printf("ACK %d Received! Updated Sender Window:\n", ack);
            printf("Timer Stopped  : %.2f ms | Total Time: %.2f ms\n", timer, total_time);
            print_arr("Transmitted", transmitted, n);
            print_arr("Outstanding", outstanding, n);
            print_arr("Acknowledged", acknowledged, n);
        }
    }

    printf("\nAll %d frames acknowledged. Final Sender Total Time: %.2f ms\n", n, total_time);
    close(s);
    return 0;
}