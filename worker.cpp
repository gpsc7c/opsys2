#include <iostream>
#include <stdio.h>
#include <sys/types.h>
#include <string>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <string>
#include "PCBstruct.h"
#define SHMKEY 779988 //common key
#define BUFFSZ (sizeof(int) * 2)
#define second 1000000000
int main(int argc, char** argv) {
	int timeToLive = std::stoi(argv[1]);
	pid_t worker, oss;
	oss = getppid();
	worker = getpid();
	//get shared memory block
	int shmid = shmget(SHMKEY, BUFFSZ, 0777);
	if(shmid == -1){
		fprintf(stderr, "ERROR: worker.cpp: main:\n "
				"Error in shmget.\n");
	}
	//attach to shared memory
	int * wint = (int*)(shmat(shmid, 0, 0));
	if(wint <= 0){
		fprintf(stderr, "ERROR: worker.cpp: main:\n "
				"Error, shm attach failed");
	}
	int lastSecond;
	int startClockS = lastSecond = wint[0];
	int startClockN = wint[1];
	int termTimeS = startClockS + timeToLive;
	int termTimeN = startClockN + 1;
	if(termTimeN >=	second){
		termTimeN -= second;
		termTimeS += 1;
	}
	//take actions
	fprintf(stdout, "Worker PID:%d PPID:%d SysClockS: %d SysClockNano: "
			"%d TermTimeS: %d TermTimeNano: %d\n --Just starting\n",
		       	worker, oss, wint[0], wint[1], termTimeS, termTimeN);
	while((wint[0] < termTimeS || wint[1] < termTimeN) 
			&& wint[0] < termTimeS + 1){
		//printf("%d\n", wint[0]);
		//output time every second, update the last second
		if((wint[0] > lastSecond && wint[1] > startClockN) 
				|| wint[0] > (lastSecond + 1)){
			int diff = (lastSecond + 1) - startClockS;
			fprintf(stdout, "Worker PID:%d PPID:%d SysClockS: %d" 
					"SysClockNano: %d TermTimeS: %d "
					"TermTimeNano: %d\n --%d "
					"seconds have passed since starting\n", 
					worker, oss, wint[0], wint[1], 
					termTimeS, termTimeN, diff);
			lastSecond += 1;
		}	
	}
	fprintf(stdout, "Worker PID:%d PPID:%d SysClockS: %d SysClockNano: "
			"%d TermTimeS: %d TermTimeNano: %d\n --Terminating\n", 
			worker, oss, wint[0], wint[1], termTimeS, termTimeN);
	shmdt(wint);//detach from shared memory pointer
	return(0);
}
