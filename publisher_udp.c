// publisher_udp.c
// Compilar: gcc -O2 -Wall -Wextra -o publisher_udp publisher_udp.c
// Uso (auto 10 mensajes): ./publisher_udp <ip_broker> <puerto_broker> <topic> <nombre_pub>
// Uso (enviar argumentos como mensajes): ./publisher_udp <ip> <puerto> <topic> <nombre_pub> -- "<msg1>" "<msg2>" ...
//
// Si no se pasan mensajes tras "--", se envían 10 ejemplos con 1s de intervalo.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>

#define MAXBUF 2048

static void publish(int fd, struct sockaddr_in* broker, const char* topic, const char* msg){
    char line[MAXBUF];
    int n = snprintf(line,sizeof(line),"PUB|%s|%s\n", topic, msg);
    sendto(fd, line, n, 0, (struct sockaddr*)broker, sizeof(*broker));
}

int main(int argc, char** argv){
    if(argc < 5){
        fprintf(stderr,"Uso: %s <ip_broker> <puerto_broker> <topic> <nombre_pub> [-- msg1 msg2 ...]\n", argv[0]);
        return 1;
    }
    const char* ip = argv[1];
    int port = atoi(argv[2]);
    const char* topic = argv[3];
    const char* name  = argv[4];

    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if(fd<0){ perror("socket"); return 1; }

    struct sockaddr_in broker; memset(&broker,0,sizeof(broker));
    broker.sin_family = AF_INET;
    broker.sin_port = htons(port);
    if(inet_pton(AF_INET, ip, &broker.sin_addr)<=0){ perror("inet_pton"); return 1; }

    // ¿Modo mensajes explícitos?
    int idx_double_dash = -1;
    for(int i=5;i<argc;i++){
        if(strcmp(argv[i],"--")==0){ idx_double_dash = i; break; }
    }
    if(idx_double_dash != -1 && idx_double_dash+1 < argc){
        for(int i=idx_double_dash+1;i<argc;i++){
            char composed[MAXBUF];
            snprintf(composed,sizeof(composed),"%s: %s", name, argv[i]);
            publish(fd, &broker, topic, composed);
            printf("[PUB:%s] Enviado: %s\n", name, composed);
            usleep(200*1000);
        }
        return 0;
    }

    // Modo demo: 10 mensajes simulados
    const char* ejemplos[] = {
        "Gol del Equipo A al minuto 12",
        "Tarjeta amarilla al #5 del Equipo B",
        "Cambio: #10 entra por #20",
        "Tiro libre peligroso para Equipo A",
        "Atajada del arquero de Equipo B",
        "Fuera de lugar del #9",
        "Gol del Equipo B al 45+2",
        "Revisión VAR por posible penal",
        "Penal para Equipo A",
        "Final del primer tiempo"
    };
    int N = 10;

    for(int i=0;i<N;i++){
        char composed[MAXBUF];
        snprintf(composed,sizeof(composed),"%s: %s", name, ejemplos[i]);
        publish(fd, &broker, topic, composed);
        printf("[PUB:%s] Enviado: %s\n", name, composed);
        sleep(1); // simula tiempo real
    }
    return 0;
}
