#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>        
#include <arpa/inet.h>     
#include <sys/socket.h>    
#include <netinet/in.h>     
#include <pthread.h>

#define MAX_CLIENTES 256
#define TAMANO_BUFFER 1024
#define MAX_LONG 64

typedef struct suscriptor {
    int fd;
    char topic[MAX_LONG];
    struct suscriptor *next;
} suscriptor_t;

suscriptor_t *suscriptor_head = NULL;
pthread_mutex_t subs_mutex = PTHREAD_MUTEX_INITIALIZER;

void agregar_suscriptor(int fd, const char *topic) {
    suscriptor_t *s = malloc(sizeof(suscriptor_t));
    s->fd = fd;
    strncpy(s->topic, topic, MAX_LONG-1);
    s->topic[MAX_LONG-1] = '\0';
    s->next = NULL;

    pthread_mutex_lock(&subs_mutex);
    s->next = suscriptor_head;
    suscriptor_head = s;
    pthread_mutex_unlock(&subs_mutex);
}

void eliminar_suscriptor_fd(int fd) {
    pthread_mutex_lock(&subs_mutex);
    suscriptor_t **curr = &suscriptor_head;
    while (*curr) {
        if ((*curr)->fd == fd) {
            suscriptor_t *tofree = *curr;
            *curr = (*curr)->next;
            free(tofree);
            break;
        }
        curr = &(*curr)->next;
    }
    pthread_mutex_unlock(&subs_mutex);
}

void enviar_a_topic(const char *topic, const char *msg) {
    pthread_mutex_lock(&subs_mutex);
    suscriptor_t *curr = suscriptor_head;
    while (curr) {
        if (strcmp(curr->topic, topic) == 0) {
            ssize_t n = send(curr->fd, msg, strlen(msg), 0);
            if (n <= 0) {
                int fd = curr->fd;
                curr = curr->next;
                eliminar_suscriptor_fd(fd);
                close(fd);
                continue;
            }
        }
        curr = curr->next;
    }
    pthread_mutex_unlock(&subs_mutex);
}

void *conexion_broker(void *arg) {
    int client_fd = *((int*)arg);
    free(arg);
    char buf[TAMANO_BUFFER];
    ssize_t n;

    n = recv(client_fd, buf, sizeof(buf)-1, 0);
    if (n <= 0) {
        close(client_fd);
        return NULL;
    }
    buf[n] = '\0';

    if (strncmp(buf, "PUBLISHER", 9) == 0) {
        char *p = strchr(buf, '\n');
        char *remaining = p ? p+1 : NULL;
        if (remaining && *remaining) {
        }

        while ((n = recv(client_fd, buf, sizeof(buf)-1, 0)) > 0) {
            buf[n] = '\0';
            char *line = strtok(buf, "\n");
            while (line) {
                char *sep = strchr(line, '|');
                if (!sep) {
                    fprintf(stderr, "Broker: malformed message from publisher: %s\n", line);
                } else {
                    *sep = '\0';
                    char topic[MAX_LONG];
                    strncpy(topic, line, MAX_LONG-1);
                    topic[MAX_LONG-1] = '\0';
                    char *message = sep + 1;
                    char payload[TAMANO_BUFFER];
                    snprintf(payload, sizeof(payload), "%s\n", message);
                    enviar_a_topic(topic, payload);
                }
                line = strtok(NULL, "\n");
            }
        }
        close(client_fd);
        return NULL;

    } else if (strncmp(buf, "suscriptor", 10) == 0) {
        char *line_start = strchr(buf, '\n');
        if (line_start) line_start++; 
        else line_start = buf; 
        const char *ask = "SEND_SUBSCRIBE\n";
        send(client_fd, ask, strlen(ask), 0);
        n = recv(client_fd, buf, sizeof(buf)-1, 0);
        if (n <= 0) {
            close(client_fd);
            return NULL;
        }
        buf[n] = '\0';
        char cmd[16], topic[MAX_LONG];
        if (sscanf(buf, "%15s %63s", cmd, topic) == 2) {
            if (strcmp(cmd, "SUBSCRIBE") == 0) {
                agregar_suscriptor(client_fd, topic);
                char ack[128];
                snprintf(ack, sizeof(ack), "SUBSCRIBED %s\n", topic);
                send(client_fd, ack, strlen(ack), 0);
                while ((n = recv(client_fd, buf, sizeof(buf)-1, 0)) > 0) {
                    buf[n] = '\0';
                    if (strncmp(buf, "UNSUBSCRIBE", 11) == 0) {
                        char ucmd[16], utopic[MAX_LONG];
                        if (sscanf(buf, "%15s %63s", ucmd, utopic) == 2) {
                            eliminar_suscriptor_fd(client_fd);
                            close(client_fd);
                            return NULL;
                        }
                    }
                }
                eliminar_suscriptor_fd(client_fd);
                close(client_fd);
                return NULL;
            } else {
                close(client_fd);
                return NULL;
            }
        } else {
            close(client_fd);
            return NULL;
        }
    } else {
        close(client_fd);
        return NULL;
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int port = atoi(argv[1]);

    // 1) Crear socket (AF_INET, SOCK_STREAM)
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    // 2) Reusar la dirección (opcional)
    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // 3) bind a la dirección/puerto
    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(port);

    if (bind(listen_fd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("bind");
        close(listen_fd);
        exit(EXIT_FAILURE);
    }

    // 4) listen
    if (listen(listen_fd, 10) < 0) {
        perror("listen");
        close(listen_fd);
        exit(EXIT_FAILURE);
    }

    printf("Broker TCP escuchando en puerto %d...\n", port);

    // accept loop
    while (1) {
        struct sockaddr_in cli_addr;
        socklen_t cli_len = sizeof(cli_addr);
        int *client_fd = malloc(sizeof(int));
        *client_fd = accept(listen_fd, (struct sockaddr*)&cli_addr, &cli_len);
        if (*client_fd < 0) {
            perror("accept");
            free(client_fd);
            continue;
        }

        // create thread to handle client
        pthread_t tid;
        if (pthread_create(&tid, NULL, conexion_broker, client_fd) != 0) {
            perror("pthread_create");
            close(*client_fd);
            free(client_fd);
            continue;
        }
        pthread_detach(tid);
    }

    close(listen_fd);
    return 0;
}
