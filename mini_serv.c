#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>

typedef struct s_client
{
	int id;
	char msg[99999];
}	t_client;

t_client clients[1024];

fd_set active_fds, current_fds;

int maxfd, current_id;

char send_buffer[1000000], recv_buffer[1000000];

void putstr(int fd, char *str)
{
	int i = 0;
	while (str[i])
	{
		write(fd, &str[i], 1);
		i++;
	}
}

void err(int code)
{
	if (code == 0)
		putstr(2, "Wrong number of arguments\n");
	else
		putstr(2, "Fatal error\n");
	exit (1);
}

void send_broadcast(int sockfd, int send_fd)
{
	for (int fd = sockfd+1; fd <= maxfd; fd++)
	{
		if (FD_ISSET(fd, &current_fds) && fd != send_fd)
		{
			if (send(fd, &send_buffer, strlen(send_buffer), 0) < 0)
				err(1);
		}
	}
}

int main(int argc, char **argv) 
{
	if (argc != 2)
		err(0);
	int sockfd, connfd;//, len;
	struct sockaddr_in servaddr;//, cli; 

	// socket create and verification 
	sockfd = socket(AF_INET, SOCK_STREAM, 0); 
	if (sockfd == -1)
		err(1);
	bzero(&servaddr, sizeof(servaddr)); 

	FD_ZERO(&current_fds);
	FD_SET(sockfd, &current_fds);
	maxfd = sockfd;
	current_id = 0;

	// assign IP, PORT 
	servaddr.sin_family = AF_INET; 
	servaddr.sin_addr.s_addr = htonl(2130706433); //127.0.0.1
	servaddr.sin_port = htons(atoi(argv[1])); 
  
	// Binding newly created socket to given IP and verification 
	if ((bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr))) != 0) 
		err(1);
	if (listen(sockfd, 10) != 0)
		err(1);
	while (42)
	{
		active_fds = current_fds;
		if (select(maxfd+1, &active_fds, NULL, NULL, NULL) <= 0)
			err(1);
		for(int fd = sockfd; fd <= maxfd; fd++)
		{
			if (FD_ISSET(fd, &active_fds))
			{
				if (fd == sockfd) //newcli
				{
					struct sockaddr cli;
					bzero(&cli, sizeof(struct sockaddr));
					socklen_t len;
					len = sizeof(cli);
					connfd = accept(sockfd, (struct sockaddr *)&cli, &len);
					if (connfd < 0) 
						err(1);
					if (maxfd < connfd)
						maxfd = connfd;
					FD_SET(connfd, &current_fds);
					clients[connfd].id = current_id;
					bzero(&clients[connfd].msg, sizeof(clients[connfd].msg));
					current_id++;
					bzero(&send_buffer, sizeof(send_buffer));
					sprintf(send_buffer, "server: client %d just arrived\n", clients[connfd].id);
					send_broadcast(sockfd, connfd);
				}
				else
				{
					int recv_bytes = recv(fd, &recv_buffer, sizeof(recv_buffer), 0);
					if (recv_bytes <= 0)//cli disconnected
					{
						bzero(&send_buffer, sizeof(send_buffer));
						sprintf(send_buffer, "server: client %d just left\n", clients[fd].id);
						send_broadcast(sockfd, fd);
						FD_CLR(fd, &current_fds);
						close(fd);
						bzero(&clients[fd].msg, sizeof(clients[fd].msg));
						clients[fd].id = -1;
					}
					else
					{
						int i = strlen(clients[fd].msg);
						for (int j = 0; j < recv_bytes; j++)
						{
							clients[fd].msg[i] = recv_buffer[j];
							if (clients[fd].msg[i] == '\n')
							{
								clients[fd].msg[i] = '\0';
								bzero(&send_buffer, sizeof(send_buffer));
								sprintf(send_buffer, "client %d: %s\n", clients[fd].id, clients[fd].msg);
								send_broadcast(sockfd, fd);
								bzero(&clients[fd].msg, sizeof(clients[fd].msg));
								i = -1;
							}
							i++;
						}
					}
				}
			}
		}
	}
}
