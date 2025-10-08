#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>         
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define TAMANO_BUFFER 1024

int main(int argc, char *argv[]) {
    if (argc < 5) {
        fprintf(stderr, "Usage: %s <broker_ip> <broker_port> <topic> <publisher_id>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    const char *broker_ip = argv[1];
    int port = atoi(argv[2]);
    const char *topic = argv[3];
    const char *pub_id = argv[4];
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) { perror("socket"); exit(EXIT_FAILURE); }
    struct sockaddr_in serv;
    memset(&serv, 0, sizeof(serv));
    serv.sin_family = AF_INET;
    serv.sin_port = htons(port);
    if (inet_pton(AF_INET, broker_ip, &serv.sin_addr) <= 0) {
        perror("inet_pton");
        close(sockfd);
        exit(EXIT_FAILURE);
    }
    if (connect(sockfd, (struct sockaddr*)&serv, sizeof(serv)) < 0) {
        perror("connect");
        close(sockfd);
        exit(EXIT_FAILURE);
    }
    
    send(sockfd, "PUBLISHER\n", strlen("PUBLISHER\n"), 0);
    sleep(2); 

    for (int i = 1; i <= 10; ++i) {
        char payload[TAMANO_BUFFER];
        snprintf(payload, sizeof(payload), "%s|%s: Evento %d del publicador %s\n", topic, pub_id, i, pub_id);
        send(sockfd, payload, strlen(payload), 0);
        printf("Publisher %s: enviado -> %s", pub_id, payload);
        sleep(1); 
    }

    close(sockfd);
    return 0;
}
