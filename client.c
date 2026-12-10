/**********************************************
*  Filename: client.c
*  Description: Basic TCP comms
*  Author: Brody Hyland
*  Date: 12/7/2026
*  Note: gcc -o client client.c
*        ./client
*        ./server
***********************************************/ 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>

#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "127.0.0.1"//"192.168.24.27" //"127.0.0.1" $hostname -I
#define BUFLEN 256
#define SERVER_PORT 1234

char line[BUFLEN];
struct sockaddr_in server_addr;
int sock;

int client_init();
int send_message(int sock, char *message);
int receive_message(int sock, char *buffer, int size);

int main (void)
{
  char line[MAX], ans[MAX];
  int account_number;
  int contestantNum;
  if(client_init() < 0)
  {
    return 1;
  }
  
  while (1) // processing loop
  {
    printf("Enter voting number (0 to exit):");
    scanf("%d", &account_number);
    getchar(); // consume the newline character after scanf

    if(account_number == 0) break;

    printf("Enter contestant number (1.Ben | 2.Willy | 3.Jordan | 4.Lisa): ");
    scanf("%d", &contestantNum);
    getchar();

    sprintf(line, "%d %d", account_number, contestantNum);

    send_message(sock, line);
    receive_message(sock, ans, MAX);

    printf("client read %s\n", ans);
  }

  close(sock);
  return 0;
}

int client_init()
{
  int r;
  printf("create stream socket\n");
  sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (sock < 0)
  {
    printf("socket call failed\n");
    return -1;
  }
  printf("fill server address with host IP and Port number\n");
  server_addr.sin_family = AF_INET;
  inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);
  //server_addr.sin_addr.s_addr = htonl(INADDR_ANY);//**********
  server_addr.sin_port = htons(SERVER_PORT);
  printf("connect to server");
  r = connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
  if (r<0)
  {
    printf("connect failed\n");
    close(sock);
    return -1;
  }
  printf("connected ok  ...\n");
  
  printf("client init done\n");
  return 0;
}

int receive_message(int sock, char *buffer, int size)
{
    int i = 0;
    char ch;
    int bytes;

    while(i < size - 1)
    {
        bytes = recv(sock, &ch, 1, 0);

        if(bytes <= 0)
        {
            return bytes;
        }

        if(ch == '\0')
        {
            buffer[i] = '\0';
            return i;
        }

        buffer[i] = ch;
        i++;
    }

    buffer[i] = '\0';
    return -1;
}

int send_message(int sock, char *message)
{
    int length = strlen(message) + 1;
    int sent = 0;
    int bytes;

    while(sent < length)
    {
        bytes = send(sock, message + sent, length - sent, 0);

        if(bytes <= 0)
        {
            return -1;
        }

        sent += bytes;
    }

    return 0;
}