
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 4096
#define MAX_RETRIES 10      
#define TIMEOUT_SEC 2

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


int send_with_ack(int sock, struct sockaddr_in *addr, Packet *pkt) {
    Packet ack;
    int tries = 0;

    while (tries < MAX_RETRIES) {
        if (sendto(sock, pkt, sizeof(Packet), 0,
                   (struct sockaddr *)addr, sizeof(*addr)) < 0) {
            perror("Send failed");
            return -1;
        }

       
        while (1) {
            int n = recvfrom(sock, &ack, sizeof(Packet), 0, NULL, NULL);

            if (n < 0) {
                break;      
            }
            if (n == (int)sizeof(Packet) && ack.type == TYPE_ACK && ack.seq == pkt->seq) {
                return 0;  
            }
           
        }

        tries++;
        printf("Timeout: resending seq %d (try %d)\n", pkt->seq, tries);
    }

    return -1;
}

int main() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    // // ACK ka wait kitni der karna hai
    // struct timeval timeout;
    // timeout.tv_sec = TIMEOUT_SEC;
    // timeout.tv_usec = 0;
    // setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

  
    char filepath[256];
    printf("Enter the file path: ");
    if (fgets(filepath, sizeof(filepath), stdin) == NULL) {
        close(sock);
        return 1;
    }
    filepath[strcspn(filepath, "\n")] = '\0';

    FILE *fp = fopen(filepath, "rb");
    if (fp == NULL) {
        perror("File open failed");
        close(sock);
        return 1;
    }

    
    char *filename = strrchr(filepath, '/');
    if (filename != NULL) {
        filename = filename + 1;
    } else {
        filename = filepath;
    }

    
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    rewind(fp);

    Packet pkt;

    // ---- Step 1: START packet (filename + file size) ----
    memset(&pkt, 0, sizeof(pkt));
    pkt.type = TYPE_START;
    pkt.seq = 0;
    pkt.file_size = file_size;
    strcpy(pkt.data, filename);
    pkt.size = (int)strlen(filename) + 1;

    if (send_with_ack(sock, &server_addr, &pkt) < 0) {
        printf("didnt recieve response from server\n");
        fclose(fp);
        close(sock);
        return 1;
    }

    //sending chunks
    long total_sent = 0;
    int seq = 1;

    while (total_sent < file_size) {
        int bytes_read = (int)fread(pkt.data, 1, BUFFER_SIZE, fp);
        if (bytes_read <= 0) {
            break;
        }

        pkt.type = TYPE_DATA;
        pkt.seq = seq;
        pkt.size = bytes_read;

        if (send_with_ack(sock, &server_addr, &pkt) < 0) {
            printf("Transfer failed at seq %d\n", seq);
            fclose(fp);
            close(sock);
            return 1;
        }

        total_sent += bytes_read;
        seq++;
    }

    fclose(fp);
    close(sock);

    if (total_sent == file_size) {
        printf("File sent successfully!\n");
    } else {
        printf("Warning: file poori read nahi hui\n");
    }
    printf("Total bytes sent: %ld\n", total_sent);

    return 0;
}