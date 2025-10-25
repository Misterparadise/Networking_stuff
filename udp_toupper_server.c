#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <ctype.h>
#include <string.h>



#define ISVALIDSOCKET(s) ((s) >= 0)
#define CLOSESOCKET(s) close(s)
#define SOCKET int
#define GETSOCKETERRNO() (errno)



int main()
{
    printf("Configurating local address...\n");
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_flags = AI_PASSIVE;


    struct addrinfo *bind_address;
    int status;

    if((status = getaddrinfo(0, "8080", &hints, &bind_address)) != 0)
    {
        GETSOCKETERRNO();
        return 1;
    }


    printf("Creating socket...\n");

    SOCKET udp_socket = socket(bind_address->ai_family, bind_address->ai_socktype, bind_address->ai_protocol);

    if(!ISVALIDSOCKET(udp_socket))
    {
        GETSOCKETERRNO();
        return 1;
    }


    printf("Binding_local address...\n");

    if(bind(udp_socket, bind_address->ai_addr, bind_address->ai_addrlen))
    {
         GETSOCKETERRNO();
        return 1;
    }

    freeaddrinfo(bind_address);


    fd_set current_sockets;
    FD_ZERO(&current_sockets);
    FD_SET(udp_socket, &current_sockets);

    SOCKET max_socket = udp_socket;

    printf("Waiting for connections...\n");

    while(1)
    {
        fd_set ready_sockets;
        ready_sockets = current_sockets;

        if(select(max_socket + 1, &ready_sockets, 0, 0, 0) > 0)
        {
             GETSOCKETERRNO();

             if(FD_ISSET(udp_socket, &ready_sockets))
             {
                struct sockaddr_storage client_address;
                socklen_t client_addr_len = sizeof(client_address);
                char buffer[1024];


                int bytes_received = recvfrom(udp_socket, buffer, 1024, 0, (struct sockaddr*)&client_address, &client_addr_len);

                if(bytes_received < 1)
                {
                    GETSOCKETERRNO();
                }


                int j;
                for(j = 0; j < bytes_received; j++)
                buffer[j] = toupper(buffer[j]);

                
                sendto(udp_socket, buffer, bytes_received, 0, (struct sockaddr*)&client_address, client_addr_len);

             }
        }
    }
    printf("Closing socket...");
    CLOSESOCKET(udp_socket);
}