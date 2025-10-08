# Laboratorio 3 – Capa de Transporte y Sockets (TCP)

En este laboratio se implementa un sistema de publicador-suscriptor usando sockets TCP en C en donde se simula una aplicación de noticias deportivas, la cual funciona de  la siguiente manera:
1. **Publishers:**  Los cuales representan periodistas deportivos que envían eventos sobre los partidos.
2. **Suscribers:** Los cuales representan aficionados futbolistics que reciben actualizaciones de los partidos.
3. **Broker:** Los cuales actuan como intermediarios  centrales que distribuyen los mensajes.  

# Pasos para Compilación:
1. Desde una terminal de linux ejecutar los siguientes ccomandos para activar cada uno de los archivos y asegurar que esten actualizados (No se copian los *): 
**gcc -o broker_tcp broker_tcp.c -pthread** 
**gcc -o publisher_tcp publisher_tcp.c**
**gcc -o subscriber_tcp subscriber_tcp.c -pthread**
2. Iniciar el broker en una terminal: **./broker_tcp 9000**
3. Iniciar el numero de suscripotres que se desee en una terminal diferente: **./subscriber_tcp 127.0.0.1 9000 partidoA sub1**Ç
4. Iniciar el numeor de publicaadores que se desee en una terminal diferente: **./publisher_tcp 127.0.0.1 9000 partidoA pub1**

# Explicación del codigo:
Existen 3 archivos diferentes y cada uno representa uno de los 3 diferentes agentes que tenemos y explicamos anteriormente, analizaremos cada uno a continuaión:

Para empezar se explicaran las librerias usadas y su impacto en el codigo:
1. **stdio.h** se utiliza para poder imprimir mensjaes en consola y así conocer el flujo y lo que está sucediendo.
2. **stdlib.h**  se utiliza para reservar memoria dinámica para estructura usando malloc, así mismo se utiliza para liberar memoria, ayudar a terminar el proceso por errores fatales.
3. **string.h** se utiliza para realizar operaciones con cadenas de string.
4. **unistd.h** se utiliza para cerrar descriptores de socket.
5. **arpa/inet.h** se utiliza para convertir direciones y funciones de red en espacios de direcciones IPv4/IPv6.
6. **sys/socket.h** Se utiliza para la creación y manejo de sockets TCP, es decir, ayuda a manejar la recepcion y el envio de datos.
7. **netinet/in.h** Se utiliza para convertir el puerto de conexion a orden de bytes de red. 
8. **pthread.h** Se utiliza paraa manejar la concurrencia de clientes mediante hilos y sincronizar la lista global de susccriptores. 

Cabe aclarar que estas librerias o son 100% nativas de el lenguaje C, o son nativas del lenguaje C para linux. 

## broker_tcp.c
Luego de importar las libreriass se establecen constantes fijas para el manejo de la memoria y controlar los errores: 
1. **MAX_CLIENTES** determina el numero maximo de clientes que el broker podría manejjar de manera simultanea.
2. **TAMANO_BUFFER** define el tamaño en bytes que el buffer tendrá para enviaar o recibir datos mediante los sockets.
3. **MAX_LONG** define la longiud maxima que puedde tener un partido por ejemplo: "partidoA".

Luego de esto se declara una estructura llamada **suscriptor** con un campo el cual guarda el socket del mismo **fd** y un campo que guarada elnombre del partido **topic** y luego se declara un alias a esta estructura que se usara directammente al declarar las variables como **suscriptor_t**, así mismo, se inicializa la lista dde suscriptores vacia y un mutex para roteger el acceso concurrente a la lista.

La función **agregar_suscrptor** recibe el descrptor del socket de l suscriptor y su topico y se encarga de todo lo relacionado con agrgar el mismo, se reserva un espacio en la  memoria dinámica para este nuevo suscriptor, guarda su descriptor para lluego enviar mensajes, bloque el mutex global para que la lista de suscriptores este protegida de otros hilos, inserta el suscriptor y actualiza la lista y finalmente libera el mutex global. 

la función **eliminar_suscriptor_fd** recibe el descriptor del socket del suscriptor y se encarga de uscarlo en la lista y eliminarlo, para esto bloque el mutex global, busca en la lista el suscriptor comprandolo uno a uno, o elimina y libera su memoria y finalmente libera el mutex global. 

la funión **enviar_a_topic** se encraga de reenviar los mensajes a todos los suscriptores que este suscritos al topic especifico, como es constumbre bloquea el acceso a la lista global para así reccorrela sin ningun problema comparando el topico de interes y envía el mensaje a los que coincidan con el tema en esppecifico, también revisa la conexion del ciente y si este se cayó lo elimina, y finalmente libera la memoria y el candado del mutex. 

la función **conexion_broker** se carga de la conexion entrate al broker ya se de un suscriptor o un publicador, entonces cada vez que el broker acepta una conexión crea un hilo para dicho cliente y cada cliente la estara ejecutando en un hilo difeente simultaneamente y lo que hace s que obtiene el descriptor del cliente y lo identifica , si es publicador recibe los mensajes y los reenvia y si es suscriptor este se registra y espera los mensajes utiliza el bloque del mutex para evitar acceso a la lista no deseados y cuando termina lo libera y finalmente cierra el socket.

la función **main** es la encargada de verificar quee hexista un puert para la conexión, crea un socket y lo asocia con el puuerto y comienza a escuchar conexiones y alaceprlas crea un hilo para cada cliente diferente mantiendo el broker activo hasta que este ya no recia más conexiones y finalmente realiza una limpieza final de memoria. 

## suscriber_tcp.c
Luego de importar las libreriass se establecen constantes fijas para el manejo de la memoria y controlar los errores: 
1. **TAMANO_BUFFER** define el tamaño en bytes que el buffer tendrá para enviaar o recibir datos mediante los sockets.

la función **conexion_thread** se encrga de esuchar permanentemente el socke TCP conectado al broker y mostrar cualquier mensaje que llegue al topico suscito, inicilamente obtien el descriptor de TCP, crea un buffer para el espacio temporal de los mensajes, esepra los mensajes y los lee convirtiendo los bytes en texto luego muestra el mensaje , notifica el cierre y cierra el hio.

La función **main** se encarga de la conexión del cliente "suscriptor" con el broker en donce se suscribe a un topico y recibe los mensajes relaacionados coon el mismo, incialmente recibe la ip, el puerto y el tema del susccriptor, luego crea uun socket inicializando el canal TCP, se establecce una conexión con el broker identificandosee como suuscriptor y espera los mensajes, luego crea un hilo al recibir los mensajes y finalmente se cierra el socket y el hilo correspondientemente.

## publisher_tcp.c

Luego de importar las libreriass se establecen constantes fijas para el manejo de la memoria y controlar los errores: 
1. **TAMANO_BUFFER** define el tamaño en bytes que el buffer tendrá para enviaar o recibir datos mediante los sockets.

la función  **main** se encarga de la conexión del cliente "publicador" con  el broker y consecutivamente enviar los mensjees necesarios al broker, inicialmente lee la ip, el puerto, el topico y el id del ublicador, luego cra un socket TCP , prepara la ip y elpuerto destino, see identifica ante el broker y envia 10 mensajes relacionados con el  topico ymuestra en consola estos mensaje s para confirmar que fueron enviados y finalmente cierra la conexion.

