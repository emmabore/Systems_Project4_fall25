#include <stdio.h>
#include <stdlib.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <pthread.h>

#define N 13

extern char **environ;
char uName[20];

char *allowed[N] = {"cp","touch","mkdir","ls","pwd","cat","grep","chmod","diff","cd","exit","help","sendmsg"};

struct message {
	char source[50];
	char target[50]; 
	char msg[200];
};

void terminate(int sig) {
        printf("Exiting....\n");
        fflush(stdout);
        exit(0);
}

void sendmsg (char *user, char *target, char *msg) { // target and message are already split for this function
	// TODO:
	// Send a request to the server to send the message (msg) to the target user (target)
	// by creating the message structure and writing it to server's FIFO
	int server = open("serverFIFO", O_WRONLY); //check reasoning on name of server here
	// do we have to check if it didn't open correctly? how to return there?
	struct message messageSend;
	strcpy(messageSend.source, user);
	strcpy(messageSend.target, target);
	strcpy(messageSend.msg, msg);

	write(server, &messageSend, sizeof(struct message));


}

void* messageListener(void *arg) { 
	// TODO:
	// Read user's own FIFO in an infinite loop for incoming messages
	// The logic is similar to a server listening to requests
	// print the incoming message to the standard output in the
	// following format
	// Incoming message from [source]: [message]
	// put an end of line at the end of the message

	int server = open(uName,O_RDONLY); // just listening, so read only, uName = global variable
	if (server < 0) {
        pthread_exit((void*)0);;
    }

	while (1){
		struct message messageStructListen;
		// ssize_t similar to size_t in C++, used because n is comparing with sizeof() function
		ssize_t n = read(server, &messageStructListen, sizeof(struct message));
		if (n != sizeof(struct message)){ // do this to check if the 
            continue;
		}
		fprint("Incoming message from %s: %s\n", messageStructListen.source, messageStructListen.msg);

	}

	pthread_exit((void*)0);
}

int isAllowed(const char*cmd) {
	int i;
	for (i=0;i<N;i++) {
		if (strcmp(cmd,allowed[i])==0) {
			return 1;
		}
	}
	return 0;
}

int main(int argc, char **argv) {
    pid_t pid;
    char **cargv; 
    char *path;
    char line[256];
    int status;
    posix_spawnattr_t attr;

    if (argc!=2) {
	printf("Usage: ./rsh <username>\n");
	exit(1);
    }
    signal(SIGINT,terminate);

    strcpy(uName,argv[1]);

    // TODO:
    // create the message listener thread
	pthread_t tid;
	int threadCreateErr = pthread_create(&tid, NULL, messageListener, NULL);
	if (threadCreateErr != 0){ // check for error with creating a thread
		return -1;
	}


    while (1) {

	fprintf(stderr,"rsh>");

	if (fgets(line,256,stdin)==NULL) continue;

	if (strcmp(line,"\n")==0) continue;

	line[strlen(line)-1]='\0';

	char cmd[256];
	char line2[256];
	strcpy(line2,line); //***line 2 is where the rest of the message is, so the first space of line 2 will be the token
						// that includes the user name. Then the rest of the message is the message to send ***
	strcpy(cmd,strtok(line," "));

	if (!isAllowed(cmd)) {
		printf("NOT ALLOWED!\n");
		continue;
	}

	if (strcmp(cmd,"sendmsg")==0) {
		// TODO: Create the target user and
		// the message string and call the sendmsg function
		struct message messageStructure;
		char * token = strtok(NULL, " ");
		strcpy(messageStructure.target, token);
		// if the user does not specify target user
		if (messageStructure.target == NULL){
			printf("sendmsg: you have to specify target user\n");
			continue;
		}
		token = strtok(NULL, "\n");
		strcpy(messageStructure.msg, token);
		// if the user does not specify a message to send 
		if (messageStructure.msg == NULL){
			printf("sendmsg: you have to enter a message\n");
			continue
		}

		strcpy(messageStructure.source, uName);

		// now call the sendmsg function on the variables we found
		sendmsg(messageStructure.source, messageStructure.target, messageStructure.msg);

		continue;
	}

	if (strcmp(cmd,"exit")==0) break;

	if (strcmp(cmd,"cd")==0) {
		char *targetDir=strtok(NULL," ");
		if (strtok(NULL," ")!=NULL) {
			printf("-rsh: cd: too many arguments\n");
		}
		else {
			chdir(targetDir);
		}
		continue;
	}

	if (strcmp(cmd,"help")==0) {
		printf("The allowed commands are:\n");
		for (int i=0;i<N;i++) {
			printf("%d: %s\n",i+1,allowed[i]);
		}
		continue;
	}

	cargv = (char**)malloc(sizeof(char*));
	cargv[0] = (char *)malloc(strlen(cmd)+1);
	path = (char *)malloc(9+strlen(cmd)+1);
	strcpy(path,cmd);
	strcpy(cargv[0],cmd);

	char *attrToken = strtok(line2," "); /* skip cargv[0] which is completed already */
	attrToken = strtok(NULL, " ");
	int n = 1;
	while (attrToken!=NULL) {
		n++;
		cargv = (char**)realloc(cargv,sizeof(char*)*n);
		cargv[n-1] = (char *)malloc(strlen(attrToken)+1);
		strcpy(cargv[n-1],attrToken);
		attrToken = strtok(NULL, " ");
	}
	cargv = (char**)realloc(cargv,sizeof(char*)*(n+1));
	cargv[n] = NULL;

	// Initialize spawn attributes
	posix_spawnattr_init(&attr);

	// Spawn a new process
	if (posix_spawnp(&pid, path, NULL, &attr, cargv, environ) != 0) {
		perror("spawn failed");
		exit(EXIT_FAILURE);
	}

	// Wait for the spawned process to terminate
	if (waitpid(pid, &status, 0) == -1) {
		perror("waitpid failed");
		exit(EXIT_FAILURE);
	}

	// Destroy spawn attributes
	posix_spawnattr_destroy(&attr);

    }
    return 0;
}
