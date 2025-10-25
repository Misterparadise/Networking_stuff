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

int set_up_server(char *port);

int main(int argc, char *argv[])
{

    if(argc != 2)
    {
        printf("Your input should contain port number such as 8080\n");
    }

    int tcp_socket;
    tcp_socket = set_up_server(argv[1]);
    if(tcp_socket < 0)
    {
        printf("Server set up failed\n");
    }

    fd_set current_sockets;
    FD_ZERO( &current_sockets);
    FD_SET(tcp_socket, &current_sockets);
    int max_socket = tcp_socket;

    printf("Waiting for connections...\n");
    while(1)
    {
        fd_set ready_socket = current_sockets;

        struct timeval time;

        time.tv_sec = 5;
        time.tv_usec = 0;


        if(select(max_socket + 1, &ready_socket, NULL, NULL, &time) == -1)
        {
            GETSOCKETERRNO();
        }



        for(int i = 1; i <= max_socket; i++)
        {
            if(FD_ISSET(i, &ready_socket))
            {
                if(i == tcp_socket)
                {
                    int client_socket;
                    struct sockaddr_storage client_address;
                    socklen_t client_len = sizeof(client_address);
                    client_socket = accept(tcp_socket, (struct sockaddr*)&client_address, &client_len);
                    if(!ISVALIDSOCKET(client_socket))
                    {
                           GETSOCKETERRNO();
                    }

                    FD_SET(client_socket, &current_sockets);

                    if(client_socket > max_socket)
                    {
                        max_socket = client_socket;
                    }

                    char buffer[100];

                    getnameinfo((struct sockaddr*)&client_address, client_len, buffer, sizeof(buffer), 0, 0, NI_NUMERICHOST);
                    printf("New conncetion from %s\n", buffer);
                }
                else
                {
                    char message_buffer[1000];

                    int bytes_received;
                    bytes_received = recv(i, message_buffer, 1000, 0);
                    if(bytes_received < 1)
                    {
                        FD_CLR(i, &current_sockets);
                        CLOSESOCKET(i);
                        continue;
                    }
                    printf("Message: %s  contains %d bytes\n", message_buffer, bytes_received);



                    int j;

                    for(j = 1; j <= max_socket; j++)
                    {
                        if(FD_ISSET(j, &current_sockets))
                        {
                            if(j == tcp_socket || j == i)
                            {
                                continue;
                            }
                            else
                            {
                                int bytes_send = send(j, message_buffer, bytes_received, 0);
                            }
                        }
                    }

                }


            }
        }


    }

    printf("Closing server socket...\n");
    CLOSESOCKET(tcp_socket);
    
}




int set_up_server(char *port)
{
    printf("Configuring local address...\n");
    
    
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;


    struct addrinfo *bind_address;
    int status;

    if((status = getaddrinfo(NULL, port, &hints, &bind_address)) != 0)
    {
        GETSOCKETERRNO();
    }


    SOCKET tcp_socket;

    tcp_socket = socket(bind_address->ai_family, bind_address->ai_socktype, bind_address->ai_protocol);

    if(!ISVALIDSOCKET(tcp_socket))
    {
        GETSOCKETERRNO();
    }


    printf("Binding process....\n");

    if(bind(tcp_socket, bind_address->ai_addr, bind_address->ai_addrlen))
    {
        GETSOCKETERRNO();
    }

    printf("Listening...\n");

    if(listen(tcp_socket, 10) < 0)
    {
        GETSOCKETERRNO();
    }

    freeaddrinfo(bind_address);


    return tcp_socket;
}