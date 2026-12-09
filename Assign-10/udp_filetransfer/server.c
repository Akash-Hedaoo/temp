
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 4096

#define TYPE_START 1       
#define TYPE_DATA  2      
#define TYPE_ACK   3        


typedef struct {
    int type;
    int seq;                
    int size;               
    long file_size;         
    char data[BUFFER_SIZE];
} Packet;

void send_ack(int sock, struct sockaddr_in *addr, socklen_t len, int seq) {
    Packet ack;
    memset(&ack, 0, sizeof(ack));
    ack.type = TYPE_ACK;
    ack.seq = seq;
    sendto(sock, &ack, sizeof(ack), 0, (struct sockaddr *)addr, len);
}

int main() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len;

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(sock);
        return 1;
    }

    printf("Waiting for the client...\n");

    Packet packet;
    int n;

   //wait for start packet
    while (1) {
        client_len = sizeof(client_addr);
        n = recvfrom(sock, &packet, sizeof(packet), 0,
                     (struct sockaddr *)&client_addr, &client_len);

        if (n != (int)sizeof(Packet)) continue;
        if (packet.type != TYPE_START || packet.seq != 0) continue;

        packet.data[BUFFER_SIZE - 1] = '\0';                    // string safe karo
        if (strlen(packet.data) == 0 || strlen(packet.data) > 255) continue;
        if (strchr(packet.data, '/') != NULL) continue;         // path tricks block
        if (packet.file_size < 0) continue;

        break;      // sab theek hai
    }

    char filename[256];
    strcpy(filename, packet.data);
    long file_size = packet.file_size;

    char output_path[512];
    snprintf(output_path, sizeof(output_path), "recieved_files/%s", filename);

    FILE *fp = fopen(output_path, "wb");
    if (fp == NULL) {
        perror("File open failed");
        close(sock);
        return 1;
    }

    printf("Receiving file: %s (%ld bytes)\n", filename, file_size);
    send_ack(sock, &client_addr, client_len, 0);     // START ka ACK

    // ---- Step 2: data chunks receive karo ----
    long total_received = 0;
    int expected_seq = 1;

    while (total_received < file_size) {
        client_len = sizeof(client_addr);
        n = recvfrom(sock, &packet, sizeof(packet), 0,
                     (struct sockaddr *)&client_addr, &client_len);

        if (n != (int)sizeof(Packet)) continue;

        // Aage ka packet aa gaya (beech ka miss hai) -> ignore
        if (packet.seq > expected_seq) continue;

        // Jo packet chahiye tha wahi aaya -> file mein likho
        if (packet.seq == expected_seq) {
            if (packet.type != TYPE_DATA) continue;
            if (packet.size <= 0 || packet.size > BUFFER_SIZE) continue;
            if (packet.size > file_size - total_received) continue;

            if (fwrite(packet.data, 1, packet.size, fp) != (size_t)packet.size) {
                perror("File write failed");
                fclose(fp);
                close(sock);
                return 1;
            }

            total_received += packet.size;
            expected_seq++;
        }

    
        send_ack(sock, &client_addr, client_len, packet.seq);
    }

    fclose(fp);
    close(sock);

    printf("File received successfully!\n");
    printf("Total bytes received: %ld\n", total_received);

    return 0;
}