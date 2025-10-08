#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>         
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

#define TAMANO_BUFFER 1024

void *conexion_thread(void *arg) {
    int sockfd = *((int*)arg);
    char buf[TAMANO_BUFFER];
    ssize_t n;

    while (1) {
        n = recv(sockfd, buf, sizeof(buf) - 1, 0);

        if (n > 0) {
            buf[n] = '\0';
            printf("Mensaje recibido: %s", buf);
        } 
        else if (n == 0) {
            printf("\n🔒 Conexión cerrada por el broker.\n");
            break;
        } 
        else {
            perror("Error en recv");
            break;
        }
    }

    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc < 5) {
        fprintf(stderr, "Uso: %s <broker_ip> <broker_port> <topic> <subscriber_id>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    const char *broker_ip = argv[1];
    int port = atoi(argv[2]);
    const char *topic = argv[3];
    const char *sub_id = argv[4];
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
    send(sockfd, "SUBSCRIBER\n", strlen("SUBSCRIBER\n"), 0);
    char buf[TAMANO_BUFFER];
    ssize_t n = recv(sockfd, buf, sizeof(buf)-1, 0);
    if (n == 0) {
        printf("El broker cerró la conexión inesperadamente.\n");
        close(sockfd);
        exit(EXIT_FAILURE);
    } else if (n < 0) {
        perror("Error en recv");
        close(sockfd);
        exit(EXIT_FAILURE);
    }
    buf[n] = '\0';
    char cmd[TAMANO_BUFFER];
    snprintf(cmd, sizeof(cmd), "SUBSCRIBE %s\n", topic);
    send(sockfd, cmd, strlen(cmd), 0);
    n = recv(sockfd, buf, sizeof(buf)-1, 0);
    if (n > 0) {
        buf[n] = '\0';
        printf("Broker: %s", buf);
    }
    pthread_t tid;
    if (pthread_create(&tid, NULL, conexion_thread, &sockfd) != 0) {
        perror("pthread_create");
        close(sockfd);
        exit(EXIT_FAILURE);
    }
    printf("Subscriber %s suscrito a topic '%s'. Presione ENTER para salir.\n", sub_id, topic);
    getchar(); 
    char unsub[128];
    snprintf(unsub, sizeof(unsub), "UNSUBSCRIBE %s\n", topic);
    send(sockfd, unsub, strlen(unsub), 0);
    close(sockfd);
    pthread_join(tid, NULL);
    printf("Suscriptor %s desconectado.\n", sub_id);
    return 0;
}
