#include<stdio.h>
#include<string.h>
#include<arpa/inet.h>

int main(){
    int sockfd;
    char buffer[100];

    struct sockaddr_in client ,server;
    socklen_t = sizeof(client);

    sockfd =socket(AF_INET , SOCK_DGRAM ,0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(sockfd , (struct sockaddr*)&server , sizeof(server));

    recvfrom(sockfd , )


    

}