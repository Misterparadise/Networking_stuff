#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <ctype.h>
#include <errno.h>
#include <string.h>
#include <time.h>
#include <stdio.h>

#define ISVALIDSOCKET(s) ((s) >= 0)
#define CLOSESOCKET(s) close(s)
#define SOCKET int
#define GETSOCKETERRNO() (errno)


void handle_client(int client_socket);
int tcp_server_set_up(char *port);

int main(int argc, char *argv[])
{
 
   int sockt;
   
   if((argc == 2) && (strlen(argv[1]) == 4))
   {

      sockt = tcp_server_set_up(argv[1]); //Setting up basic server structure
   }
   else
   {
      printf("You should enter valid port number\n");
      return 0;
   }

   if(sockt < 0)
   {
      printf("Server set up failed...\n");
      return 1;
   }

   printf("Server set up successfull\n");



   fd_set current_sockets;     
   FD_ZERO(&current_sockets);
   FD_SET(sockt, &current_sockets);       /*Preparetting socket file descriptors for select function*/  
   SOCKET max_socket;
   max_socket = sockt;

   

   printf("Waiting for connections...\n");
   while(1)
   {

      fd_set copy_socket;

      copy_socket = current_sockets;
      struct timeval tm;          // Struct that measuring time for response. If time out move on)
      tm.tv_sec = 1;
      tm.tv_usec = 50000;
      
      if((select(max_socket + 1, &copy_socket, NULL, NULL, &tm)) < 0)
      {
         GETSOCKETERRNO();
      }

      SOCKET i;
      for(i = 1; i <= max_socket; i++)    // Iterating throught sockets
      {
         if(FD_ISSET(i, &copy_socket))
         {
            if(i == sockt)
            {
               struct sockaddr_storage client_address;
               socklen_t client_len = sizeof(client_address);
               SOCKET client_socket = accept(sockt, (struct sockaddr*)&client_address, &client_len);

               if(ISVALIDSOCKET(client_socket))
               {
                  GETSOCKETERRNO();
               }

               FD_SET(client_socket, &current_sockets);
               if(client_socket > max_socket)
               {
                  max_socket = client_socket;
               }

               char address_buffer[100];
               getnameinfo((struct sockaddr*)&client_address, client_len, address_buffer, sizeof(address_buffer), 0 , 0, NI_NUMERICHOST);
               printf("New conncetion from %s\n", address_buffer);

            }
            else
            {
               printf("This part of code works\n");
               char read[1024];

               int bytes_received = recv(i, read, 1024, 0);
               printf("Server receive message %s that contains %d bytes\n", read, bytes_received);
               if(bytes_received < 1)
               {
                  FD_CLR(i, &current_sockets);
                  CLOSESOCKET(i);
                  continue;
               }

               SOCKET j;
               for(j = 1; j <= max_socket; j++)
               {
                  if(FD_ISSET(j, &current_sockets))
                  {
                     if(j == sockt || j == i)
                     {
                        continue;
                     }
                     else
                     {
                        send(j, read, bytes_received, 0);
                     }
                  }
               }
            }
         }
      }
   }

   CLOSESOCKET(sockt);
   printf("Closing socket...\n");
   
  

   

 

}






void handle_client(int client_socket)
{

   char buffer[1024];
   int bytes_received, bytes_send;

   bytes_received = recv(client_socket, buffer, 1024, 0);
   
      for(int i = 0; i < bytes_received; i++)
      {
         buffer[i] = toupper(buffer[i]);
      }
      
      send(client_socket, buffer, bytes_received, 0);


   printf("Client disconnected\n");

}



int tcp_server_set_up(char *port)
{
   struct addrinfo hints;
   struct addrinfo *bind_address;
   int status;

   memset(&hints, 0, sizeof(hints)); //Make empty struct


   hints.ai_family = AF_UNSPEC; //Don't care what type of IP address;
   hints.ai_socktype = SOCK_STREAM; //Type of socket
   hints.ai_flags = AI_PASSIVE;//Use the local address

  if((status =  getaddrinfo(0, port, &hints, &bind_address)) != 0)
  {
   printf("Struct set up failed...\n");
   return 1;
  }


   SOCKET sockt = socket(bind_address->ai_family, bind_address->ai_socktype, bind_address->ai_protocol);

   if(!ISVALIDSOCKET(sockt))
   {
      GETSOCKETERRNO();
      return -1;
   }

   if(bind(sockt, bind_address->ai_addr, bind_address->ai_addrlen))
   {
      GETSOCKETERRNO();
      return -1;
   }


   if(listen(sockt, 10) < 0)
   {
      GETSOCKETERRNO();
      return -1;
   }

   freeaddrinfo(bind_address);


   return sockt;
}
