#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define MAXBUF 2048

static void send_sub(int fd, struct sockaddr_in *broker, const char* topic){
    char line[1024];
    int n = snprintf(line,sizeof(line),"SUB|%s\n", topic);
    sendto(fd, line, n, 0, (struct sockaddr*)broker, sizeof(*broker));
}

int main(int argc, char** argv){
    if(argc < 5){
        fprintf(stderr,"Uso: %s <ip_broker> <puerto_broker> <nombre> <topic1> [topic2] ...\n", argv[0]);
        return 1;
    }
    const char* ip = argv[1];
    int port = atoi(argv[2]);
    const char* name = argv[3];

    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if(fd<0){ perror("socket"); return 1; }

    // Bind a puerto efímero para recibir
    struct sockaddr_in me; memset(&me,0,sizeof(me));
    me.sin_family = AF_INET;
    me.sin_addr.s_addr = INADDR_ANY;
    me.sin_port = 0; // efímero
    if(bind(fd,(struct sockaddr*)&me,sizeof(me))<0){ perror("bind"); return 1; }

    struct sockaddr_in broker; memset(&broker,0,sizeof(broker));
    broker.sin_family = AF_INET;
    broker.sin_port = htons(port);
    if(inet_pton(AF_INET, ip, &broker.sin_addr)<=0){ perror("inet_pton"); return 1; }

    // Suscribirse a todos los topics
    for(int i=4;i<argc;i++){
        send_sub(fd, &broker, argv[i]);
        printf("[SUB:%s] Suscrito a '%s'\n", name, argv[i]);
    }

    // Bucle de recepción
    char buf[MAXBUF];
    while(1){
        struct sockaddr_in src; socklen_t slen=sizeof(src);
        ssize_t n = recvfrom(fd, buf, sizeof(buf)-1, 0, (struct sockaddr*)&src, &slen);
        if(n<0){ perror("recvfrom"); continue; }
        buf[n]='\0';

        // Esperamos "MSG|topic|mensaje"
        char* p = buf;
        if(strncmp(p,"MSG|",4)!=0) continue;
        p += 4;
        char* bar = strchr(p,'|'); if(!bar) continue;
        *bar = '\0';
        char* topic = p;
        char* msg = bar+1;
        printf("[SUB:%s][%s] %s\n", name, topic, msg);
        fflush(stdout);
    }
    return 0;
}