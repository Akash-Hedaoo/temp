#include "common.h"

int main(){
    int s = socket(AF_INET , SOCK_STREAM , 0);
    struct sockaddr_in addr ={AF_INET , htons(8080) , inet_addr("127.0.0.1")};

    connect(s ,(struct sockaddr*)&addr , sizeof(addr));

    char msg[100]="hello from client\n";
    printf("sent msg to server..\n");
    send(s ,msg , sizeof(msg) , 0);
    char buf[100]={0};
    recv(s ,buf ,sizeof(buf) , 0);
    printf("server : %s\n" , buf);
    close(s);
    return 0;

}