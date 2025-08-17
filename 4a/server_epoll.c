#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <strings.h>
#include <sys/epoll.h>

#define MAX_EVENTS 100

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
		error("Failed to create socket.");

	struct sockaddr_in serv_addr;
	socklen_t serv_len = sizeof(serv_addr);
	
	bzero(&serv_addr, serv_len);
	serv_addr.sin_family = AF_INET;
	serv_addr.sin_port = htons(portno);
	serv_addr.sin_addr.s_addr = INADDR_ANY;
	
	if(bind(sockfd, (struct sockaddr *)&serv_addr, serv_len) < 0)
		error("Failed to bind!");
	
	if(listen(sockfd, 100) < 0)
		error("Failed to listen");

    int epfd = epoll_create(1);

    struct epoll_event ev;
    ev.data.fd = sockfd;
    ev.events = EPOLLIN;
    if(epoll_ctl(epfd, EPOLL_CTL_ADD, sockfd, &ev) < 0)
        error("Failed on epoll_ctl()");
    
    struct epoll_event ev_list[MAX_EVENTS];
    while(1)
    {
        int n_events = epoll_wait(epfd, ev_list, MAX_EVENTS, -1);
        if(n_events < 0)
            error("Failed epoll wait()");

        for(int i=0; i<n_events; i++)
        {
            int fd = ev_list[i].data.fd;

            if(fd == sockfd)
            {
                int cli_fd = accept(fd, NULL, NULL);
                if(cli_fd < 0)
                    error("Failed on accept()");
                
                struct epoll_event cli_ev;
                cli_ev.data.fd = cli_fd;
                cli_ev.events = EPOLLIN;
                if(epoll_ctl(epfd, EPOLL_CTL_ADD, cli_fd, &cli_ev) < 0)
                    error("Failed on epoll_ctl()");
                continue;
            }

            read_and_write(fd);
            if(epoll_ctl(epfd, EPOLL_CTL_DEL, fd, &ev) < 0)
                error("Failed on epoll_ctl()");
            close(fd);
        }

        
    }

    close(sockfd);
    close(epfd);

	return 0;
}
