/**********************************************
*  Filename: server.c
*  Description: Basic TCP comms
*  Author: Brody Hyland
*  Date: 12/7/2026
*  Note: gcc -o server server.c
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
#include <pthread.h>

// define some constants 
#define MAX 256
#define BUFLEN 256
#define SERVER_PORT 1234
#define MAX_VOTERS 10000
#define NUM_CONTESTANTS 4

int voterIDs[MAX_VOTERS];
int totalVoters =0;

struct sockaddr_in server_addr, client_addr;
int mysock, csock, r;
socklen_t len;
pthread_mutex_t vote_mutex = PTHREAD_MUTEX_INITIALIZER;

struct Contestant
{
    char name[20];
    int votes;
};

struct Contestant contestants[NUM_CONTESTANTS] =
{
    {"Ben", 0},
    {"Willy", 0},
    {"Jordan", 0},
    {"Lisa", 0}
};

int server_init();
void load_votes();
void *client_handler(void *arg);
int process_vote(int voterID, int contestantNum, char *response);
int receive_message(int sock, char *buffer, int size);
int send_message(int sock, char *message);

int main(void)
{
    pthread_t tid;
    load_votes();
    server_init();

    while(1)
    {
    printf("server: accepting new connection ...\n");
    len = sizeof(client_addr);
    csock = accept(mysock, (struct sockaddr *)&client_addr, &len);
    if (csock < 0)
    {
      printf("server accept error \n");
      continue;
    }
    printf("server accepted a client connection from \n");
   
    printf("Client: IP= %s port=%d \n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

    if(pthread_create(&tid, NULL, client_handler, (void *)(long)csock) != 0)
    {
      printf("pthread creation failed\n");
      close(csock);
    }
    else
    {
      pthread_detach(tid);
    }
      
    }
    close(mysock);
    return 0;
}

int server_init()
{
  printf("create stream socket\n");
  mysock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (mysock < 0)
  {
    printf("socket call failed\n");
  }
  printf("fill server address with host IP and Port number\n");

  memset(&server_addr, 0, sizeof(server_addr));

  server_addr.sin_family = AF_INET;
  //inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);
  server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
  server_addr.sin_port = htons(SERVER_PORT);
  printf("bind the socket");
  r = bind(mysock, (struct sockaddr*)&server_addr, sizeof(server_addr));
  if (r<0)
  {
    printf("bind failed\n");
  }
  printf("server is listening  ...\n");
  if(listen(mysock, 5) < 0)
  {
    perror("listen failed");
    close(mysock);
    exit(1);
  }
  printf("server init done\n");
  return 0;
}

//Loads saved voters
void load_votes()
{
    FILE *fp;
    int voterID, contestantNum;

    fp = fopen("votes.txt", "r");

    if(fp == NULL)
    {
        printf("No previous voting records found.\n");
        return;
    }

    while(fscanf(fp, "%d %d", &voterID, &contestantNum) == 2)
    {
        if(totalVoters < MAX_VOTERS &&
           contestantNum >= 1 &&
           contestantNum <= NUM_CONTESTANTS)
        {
            int duplicate = 0;

            for(int i = 0; i < totalVoters; i++)
            {
                if(voterIDs[i] == voterID)
                {
                    duplicate = 1;
                }
            }

            if(!duplicate)
            {
                voterIDs[totalVoters] = voterID;
                totalVoters++;
                contestants[contestantNum - 1].votes++;
            }
        }
    }

    fclose(fp);

    printf("Loaded %d previous votes.\n", totalVoters);
}

//Hndles voting requests from client
void *client_handler(void *arg)
{
    int client_socket = (int)(long)arg;
    char request[BUFLEN];
    char response[BUFLEN];

    int voterID, contestantNum;
    char extra;

    while(1)
    {
        memset(request, 0, sizeof(request));
        memset(response, 0, sizeof(response));

        r = receive_message(client_socket, request, BUFLEN);

        if(r <= 0)
        {
            break;
        }

        printf("Received: %s\n", request);

        if(sscanf(request, "%d %d %c",
                  &voterID, &contestantNum, &extra) != 2)
        {
            strcpy(response, "Invalid voting request.");
        }
        else
        {
            process_vote(voterID, contestantNum, response);
        }

        send_message(client_socket, response);
    }

    printf("Client disconnected.\n");

    close(client_socket);

    return NULL;
}

int process_vote(int voterID, int contestantNum, char *response)
{
    FILE *fp;

    pthread_mutex_lock(&vote_mutex);

    //check if voter id is + or 0
    if(voterID <= 0)
    {
        strcpy(response, "Invalid voter ID.");
        pthread_mutex_unlock(&vote_mutex);
        return -1;
    }

    //check if vote is ok
    if(contestantNum < 1 || contestantNum > NUM_CONTESTANTS)
    {
        strcpy(response, "Invalid contestant number.");
        pthread_mutex_unlock(&vote_mutex);
        return -1;
    }

    //check voter id
    for(int i = 0; i < totalVoters; i++)
    {
        if(voterIDs[i] == voterID)
        {
            strcpy(response, "Vote rejected. This voter has already voted.");
            pthread_mutex_unlock(&vote_mutex);
            return -1;
        }
    }

    //check max voters reached
    if(totalVoters >= MAX_VOTERS)
    {
        strcpy(response, "Voting system is full.");
        pthread_mutex_unlock(&vote_mutex);
        return -1;
    }

    fp = fopen("votes.txt", "a");

    //Check open
    if(fp == NULL)
    {
        strcpy(response, "Unable to save vote.");
        pthread_mutex_unlock(&vote_mutex);
        return -1;
    }

    //if write fails
    if(fprintf(fp, "%d %d\n", voterID, contestantNum) < 0)
    {
        fclose(fp);
        strcpy(response, "Unable to save vote.");
        pthread_mutex_unlock(&vote_mutex);
        return -1;
    }

    //checking file close
    if(fclose(fp) != 0)
    {
        strcpy(response, "Unable to save vote.");
        pthread_mutex_unlock(&vote_mutex);
        return -1;
    }

    voterIDs[totalVoters] = voterID;
    totalVoters++;

    contestants[contestantNum - 1].votes++;

    snprintf(response, BUFLEN, "Vote successfully recorded for %s!", contestants[contestantNum - 1].name);

    printf("\nVote recorded!\n");

    for(int i = 0; i < NUM_CONTESTANTS; i++)
    {
        printf("%s: %d votes\n", contestants[i].name, contestants[i].votes);
    }

    printf("Total votes: %d\n\n", totalVoters);

    pthread_mutex_unlock(&vote_mutex);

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