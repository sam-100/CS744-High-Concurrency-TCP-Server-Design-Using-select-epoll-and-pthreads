#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <strings.h>
#include <time.h>

void error(const char *msg) {
	printf("%s\n", msg);
	exit(1);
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
	
	if(listen(sockfd, 100) < 0)
		error("Failed to listen");
	
	while(1)
	{
		int newfd = accept(sockfd, NULL, NULL);		// accept()
		
		char buffer[256];
		char *msg = "World";
		int n = read(newfd, buffer, 256);			// read()
		buffer[n] = '\0';

		write(newfd, msg, 5);						// write()
		
		close(newfd);								// close()
	}

	close(sockfd);
	return 0;
}
