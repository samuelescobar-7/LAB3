# Laboratorio 3 – Capa de Transporte y Sockets (UDP)

Este repositorio implementa un sistema **publicador–suscriptor** con **sockets UDP** en C para una app de noticias deportivas en tiempo real. El **broker** recibe mensajes de los *publishers* y los reenvía a todos los *subscribers* que estén suscritos al *topic*.

---

## Archivos

- `broker_udp.c` – Intermediario central (recibe `PUB`, registra `SUB` y reenvía `MSG`).
- `publisher_udp.c` – Emisor de eventos (`PUB|topic|mensaje`).
- `subscriber_udp.c` – Cliente que se suscribe y recibe mensajes (`MSG|topic|mensaje`).

---

## Compilación

Desde Linux:

```bash
gcc -O2 -Wall -Wextra -o broker_udp     broker_udp.c
gcc -O2 -Wall -Wextra -o publisher_udp  publisher_udp.c
gcc -O2 -Wall -Wextra -o subscriber_udp subscriber_udp.c

Ejecución (ejemplo local)
Broker (escucha en el puerto 9001):
./broker_udp 9001
Subscriber (se suscribe a uno o más topics):
# subscriber_udp <ip_broker> <puerto_broker> <nombre_sub> <topic1> [topic2] ...
./subscriber_udp 127.0.0.1 9001 sub1 partidoA
Publisher (envía 10 mensajes de demo por defecto):
# publisher_udp <ip_broker> <puerto_broker> <topic> <nombre_pub>
./publisher_udp 127.0.0.1 9001 partidoA pub1
Enviar mensajes explícitos:
./publisher_udp 127.0.0.1 9001 partidoA pub1 -- "Gol al 12" "VAR en revisión"
Protocolo de texto (sobre UDP)
Suscripción: SUB|<topic>\n
Publicación: PUB|<topic>|<mensaje>\n
Entrega del broker a suscriptores: MSG|<topic>|<mensaje>
Nota: UDP no garantiza entrega, orden ni no-duplicación. El broker reenvía “en mejor esfuerzo”.
Diseño resumido
El broker mantiene una tabla en memoria: Topic -> [Subscribers] (hasta 200 topics y 256 suscriptores por topic).
Un subscriber hace bind() a un puerto efímero para poder recibir datagramas y envía SUB|topic al broker.
Un publisher envía PUB|topic|mensaje al broker, que reenvía a todos los suscriptores registrados para ese topic.
Documentación de librerías (UDP)
A continuación se listan las cabeceras utilizadas por archivo y por qué se usan en el contexto de UDP.
Comunes a sockets/UDP
<stdio.h>
I/O básico: printf, fprintf, etc., para logs y mensajes de estado.
<stdlib.h>
Utilidades del sistema: atoi, manejo de errores y (si se usara) memoria dinámica.
<string.h>
Manipulación de cadenas: strcmp, strncpy, strlen, strchr, strncmp, etc.
Se usa para parsear líneas del protocolo (SUB|..., PUB|...) y limpiar \n.
<unistd.h>
Funciones POSIX: close, sleep, usleep.
En UDP no hay streams persistentes, pero sí se necesitan esperas y cierre de descriptores.
<arpa/inet.h>
Conversión y representación de direcciones IPv4/IPv6:
inet_pton / inet_ntop (texto ↔ binario)
htons/ntohs (orden de bytes de red)
Estructuras: struct in_addr
Es esencial para preparar sockaddr_in y mostrar IPs en logs.
<sys/socket.h>
API de sockets: socket, bind, sendto, recvfrom.
En UDP se crea con socket(AF_INET, SOCK_DGRAM, 0) y se usa sendto/recvfrom (no send/recv sobre conexión).