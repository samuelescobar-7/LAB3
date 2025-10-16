// broker_udp.c
// Compilar: gcc -O2 -Wall -Wextra -o broker_udp broker_udp.c
// Uso: ./broker_udp <puerto_escucha>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define MAXBUF 2048
#define MAX_TOPICS 200
#define MAX_SUBS_PER_TOPIC 256
#define TOPIC_LEN 128

typedef struct {
    struct sockaddr_in addr;
    int alive; // para posible GC futuro
} Subscriber;

typedef struct {
    char name[TOPIC_LEN];
    Subscriber subs[MAX_SUBS_PER_TOPIC];
    int sub_count;
} Topic;

static Topic topics[MAX_TOPICS];
static int topic_count = 0;

static int sockaddr_equal(const struct sockaddr_in *a, const struct sockaddr_in *b){
    return a->sin_family == b->sin_family &&
           a->sin_port   == b->sin_port   &&
           a->sin_addr.s_addr == b->sin_addr.s_addr;
}

static Topic* get_or_create_topic(const char* name){
    for(int i=0;i<topic_count;i++){
        if(strcmp(topics[i].name, name)==0) return &topics[i];
    }
    if(topic_count >= MAX_TOPICS) return NULL;
    strncpy(topics[topic_count].name, name, TOPIC_LEN-1);
    topics[topic_count].name[TOPIC_LEN-1]='\0';
    topics[topic_count].sub_count = 0;
    return &topics[topic_count++];
}

static void add_subscriber(Topic* t, const struct sockaddr_in* who){
    // Evitar duplicados
    for(int i=0;i<t->sub_count;i++){
        if(sockaddr_equal(&t->subs[i].addr, who)) return;
    }
    if(t->sub_count < MAX_SUBS_PER_TOPIC){
        t->subs[t->sub_count].addr = *who;
        t->subs[t->sub_count].alive = 1;
        t->sub_count++;
    }
}

static void trim_newline(char* s){
    size_t n=strlen(s);
    while(n>0 && (s[n-1]=='\n' || s[n-1]=='\r')) s[--n]='\0';
}

int main(int argc, char** argv){
    if(argc!=2){
        fprintf(stderr,"Uso: %s <puerto>\n", argv[0]);
        return 1;
    }
    int port = atoi(argv[1]);

    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if(fd<0){ perror("socket"); return 1; }

    struct sockaddr_in serv; memset(&serv,0,sizeof(serv));
    serv.sin_family = AF_INET;
    serv.sin_addr.s_addr = INADDR_ANY;
    serv.sin_port = htons(port);

    if(bind(fd,(struct sockaddr*)&serv,sizeof(serv))<0){ perror("bind"); return 1; }

    printf("[BROKER] Escuchando UDP en *:%d\n", port);

    char buf[MAXBUF];
    while(1){
        struct sockaddr_in cli; socklen_t slen=sizeof(cli);
        ssize_t n = recvfrom(fd, buf, sizeof(buf)-1, 0,
                             (struct sockaddr*)&cli, &slen);
        if(n<0){ perror("recvfrom"); continue; }
        buf[n]='\0';
        trim_newline(buf);

        // Esperamos "SUB|<topic>" o "PUB|<topic>|<msg>"
        if(strncmp(buf,"SUB|",4)==0){
            char* topic = buf+4;
            if(strlen(topic)==0){ continue; }
            Topic* t = get_or_create_topic(topic);
            if(!t){ fprintf(stderr,"[BROKER] Sin espacio para topic\n"); continue; }
            add_subscriber(t, &cli);
            char ip[64]; inet_ntop(AF_INET,&cli.sin_addr,ip,sizeof(ip));
            printf("[SUB] %s:%d -> '%s' (suscriptores:%d)\n",
                   ip, ntohs(cli.sin_port), t->name, t->sub_count);
        } else if(strncmp(buf,"PUB|",4)==0){
            // Formato: PUB|topic|mensaje
            char* p = buf+4;
            char* bar = strchr(p,'|');
            if(!bar) continue;
            *bar = '\0';
            char* topic = p;
            char* msg = bar+1;
            Topic* t = get_or_create_topic(topic);
            if(!t){ fprintf(stderr,"[BROKER] Sin espacio para topic\n"); continue; }

            // Armar entrega
            char out[MAXBUF];
            int len = snprintf(out,sizeof(out),"MSG|%s|%s", topic, msg);
            int entregas = 0;
            for(int i=0;i<t->sub_count;i++){
                sendto(fd, out, len, 0,
                    (struct sockaddr*)&t->subs[i].addr, sizeof(t->subs[i].addr));
                entregas++;
            }
            char ip[64]; inet_ntop(AF_INET,&cli.sin_addr,ip,sizeof(ip));
            printf("[PUB] %s:%d '%s' -> %d suscriptores: \"%s\"\n",
                   ip, ntohs(cli.sin_port), topic, entregas, msg);
        } else {
            // ignorar
        }
    }
    return 0;
}
