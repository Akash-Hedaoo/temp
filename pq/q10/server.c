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
    struct sockaddr_in addr = { AF_INET, htons(8080), INADDR_ANY };

    bind(s, (struct sockaddr *)&addr, sizeof(addr));
    listen(s, 1);
    printf("Receiver waiting for Sender on port 8080...\n");

    int c = accept(s, NULL, NULL);
    printf("Sender connected!\n\n");

    int n;
    float tt, tp;
    recv(c, &n, sizeof(n), 0);
    recv(c, &tt, sizeof(tt), 0);
    recv(c, &tp, sizeof(tp), 0);

    int transmitted[50] = {0}, outstanding[50] = {0}, acknowledged[50] = {0};
    for (int i = 0; i < n; i++) outstanding[i] = 1;

    float total_time = 0;
    int expected_seq = 0;

    for (int i = 0; i < n; i++) {
        int frame_no, seq;
        recv(c, &frame_no, sizeof(frame_no), 0);
        recv(c, &seq, sizeof(seq), 0);

        float rx_timer = tt + tp;
        total_time += (i == 0) ? (tt + tp) : (tt + 2 * tp);

        printf("--- RECEIVER WINDOW (Expected Seq: %d) ---\n", expected_seq);
        if (seq == expected_seq) {
            printf("Received Frame %d (Seq %d) -> Accepted!\n", frame_no, seq);
            acknowledged[i] = 1;
            outstanding[i] = 0;
            transmitted[i] = 1; // ACK transmitted
            expected_seq = 1 - expected_seq;
        }

        printf("Receiver Timer : %.2f ms | Total Time: %.2f ms\n", rx_timer, total_time);
        print_arr("Transmitted", transmitted, n);
        print_arr("Outstanding", outstanding, n);
        print_arr("Acknowledged", acknowledged, n);
        printf("\n");

        send(c, &seq, sizeof(seq), 0); // Send ACK
    }

    printf("All %d frames received. Final Receiver Time: %.2f ms\n", n, total_time);
    close(c);
    close(s);
    return 0;
}