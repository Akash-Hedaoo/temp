#include "common.h"

int main(){
    int s = socket(AF_INET , SOCK_STREAM , 0);
    struct sockaddr_in addr ={AF_INET , htons(8080) , INADDR_ANY };

    bind(s, (struct sockaddr*)&addr ,sizeof(addr));
    listen(s , 1);

    int c = accept(s , NULL , NULL);
    
    char buf[100] ={0};
    recv(c ,buf , sizeof(buf) , 0);
    printf("client : %s\n" , buf);
    printf("sent msg to client...\n");
    char reply[100]="hello from server\n";
    send(c , reply , sizeof(reply) , 0);
    close (c);
    close(s);
    return 0;


}