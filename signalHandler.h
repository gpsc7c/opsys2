#include <unistd.h>
#include <signal.h>
// will probably need to either add this to OS or have a global variable PCB table
void signalHandler(int sig)	
	fprintf(stderr, "ERROR: Signal Handler: Too much time passed before all workers returned.");
	exit(1);
}

int main(){
	signal(SIGALRM, signalHandler);
	alarm(60);
}
