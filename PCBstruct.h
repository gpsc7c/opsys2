#include <unistd.h>
struct PCB {
	int occupied;	//either true or false
	pid_t pid;	//process id of this child
	int startSeconds;	//time when it was forked in seconds
	int startNano;	//time when it was forked in nanoseconds
};
