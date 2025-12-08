
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <signal.h>

struct message {
	char source[50];
	char target[50]; 
	char msg[200]; // message body
};

void terminate(int sig) {
	printf("Exiting....\n");
	fflush(stdout);
	exit(0);
}

int main() {
	int server;
	int target;
	int dummyfd;
	struct message req;
	signal(SIGPIPE,SIG_IGN);
	signal(SIGINT,terminate);
	server = open("serverFIFO",O_RDONLY);
	dummyfd = open("serverFIFO",O_WRONLY);

	while (1) {
		// TODO:
		// read requests from serverFIFO
		// ssize_t similar to size_t in C++, used because n is comparing with sizeof() function
		ssize_t n = read(server, &req, sizeof(struct message));
		if (n != sizeof(struct message)){ // do this to check if the 
        	continue;
		}

		printf("Received a request from %s to send the message %s to %s.\n",req.source,req.msg,req.target);

		// TODO:
		// open target FIFO and write the whole message struct to the target FIFO
		// close target FIFO after writing the message
		int targetFIFO;
		targetFIFO = open(req.target, O_WRONLY);
		write(targetFIFO,&req,sizeof(struct message));
		//close(targetFIFO); // if stuff starts failing, check this

	}
	close(server);
	close(dummyfd);
	return 0;
}

