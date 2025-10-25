#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>



#define ISVALIDSOCKET(s) ((s) >= 0)
#define CLOSESOCKET(s) close(s)
#define SOCKET int
#define GETSOCKETERRNO() (errno)


int main()
{

    printf("Configurating local address...\n");
    struct addrinfo hints, *bind_address;
    memset(&hints, 0, sizeof(hints));

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_flags = AI_PASSIVE;
    int status;


    if( (status = getaddrinfo(0, "8080", &hints, &bind_address)) != 0)
    {
        printf("UDP server set up failed...\n");
        return 1;

    }



    printf("Creating socket...\n");

    SOCKET udp_socket;
    udp_socket = socket(bind_address->ai_family, bind_address->ai_socktype, bind_address->ai_protocol);

    if(!ISVALIDSOCKET(udp_socket))
    {
        GETSOCKETERRNO();
    }



    printf("Binding UDP_socket to local address...\n");
    if(bind(udp_socket, bind_address->ai_addr, bind_address->ai_addrlen))
    {
        GETSOCKETERRNO();
    }


    freeaddrinfo(bind_address);


    struct sockaddr_storage client_address;
    socklen_t client_address_len = sizeof(client_address);
    char read[1024];
    int bytes_received = recvfrom(udp_socket, read, 1024, 0, (struct sockaddr*)&client_address, &client_address_len);
    printf("Received (%d) bytes : %.*s\n", bytes_received, bytes_received, read);


    printf("Remote address is: ");
    char address_buffer[100];
    char service_buffer[100];
    getnameinfo(((struct sockaddr*)&client_address),
    client_address_len,
    address_buffer, sizeof(address_buffer),
    service_buffer, sizeof(service_buffer),
    NI_NUMERICHOST | NI_NUMERICSERV);
    printf("%s %s\n", address_buffer, service_buffer);



    CLOSESOCKET(udp_socket);
    printf("Proccess finished...\n");

}