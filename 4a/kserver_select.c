#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <strings.h>
#include <sys/select.h>

void error(const char *msg) {
	printf("%s\n", msg);
	exit(1);
}

void read_and_write(int fd) {
    char buffer[256], *msg = "World";
    
    int n = read(fd, buffer, 256);
    buffer[n] = '\0';

    write(fd, msg, 5);
}

int main(int argc, char **argv) {

	if(argc < 2)
		error("Usage: <port_no>");

	int portno = atoi(argv[1]);

	int sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if(sockfd < 0) 
		error("Usage: < ... >");

	struct sockaddr_in serv_addr;
	socklen_t serv_len = sizeof(serv_addr);
	bzero(&serv_addr, serv_len);
	serv_addr.sin_family = AF_INET;
	serv_addr.sin_port = htons(portno);
	serv_addr.sin_addr.s_addr = INADDR_ANY;
	
	if(bind(sockfd, (struct sockaddr *)&serv_addr, serv_len) < 0)
		error("Failed to bind!");
	
	if(listen(sockfd, 5) < 0)
		error("Failed to listen");
    
    fd_set read_fds, ready_fds;

    FD_ZERO(&read_fds);
    FD_ZERO(&ready_fds);
    FD_SET(sockfd, &read_fds);

    int cli_cnt = 0;
	while(1)
	{
        // 1. Listen to active fds using select() system call 
        FD_ZERO(&ready_fds);
        ready_fds = read_fds;
        select(FD_SETSIZE, &ready_fds, NULL, NULL, NULL);

        // 2. Serve request for each fd
        for(int fd=0; fd < FD_SETSIZE; fd++)
        {
            if(!FD_ISSET(fd, &ready_fds))
                continue;
            
            if(fd == sockfd)
            {
                int cli_fd = accept(sockfd, NULL, NULL);
                FD_SET(cli_fd, &read_fds);
                cli_cnt++;
                // if(cli_cnt%100 == 0)
                //     printf("%d clients so far ... \n", cli_cnt);
                continue;
            }

            read_and_write(fd);
            close(fd);
            FD_CLR(fd, &read_fds);
        }
	}

    close(sockfd);
	return 0;
}
