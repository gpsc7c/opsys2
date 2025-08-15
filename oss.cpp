#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include <iostream>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <string>
#include "PCBstruct.h"
#include "increment.h"
#define SHMKEY 779988 //common key
#define BUFFSZ (sizeof(int) * 2)
//typical help block
struct PCB processTable[20];
//help, could probably be in an "oss_utils" header file along with the PCB related files
void help(){
	printf("The purpose of this program is to test the fork and child program features.\n"
		"It will take in numbers based on options selected and output\n"
		"notation from each child. All options excluding h must be\n"
		"followed by a number.\n"
		"-h: Help command, view the help instructions,\n"
		"    Which is what you are viewing right now.\n"
		"-n: This number will indicate how many child\n"
		"    programs will be launched in total.\n"
		"-s: This number will indicate how many child\n"
		"    programs will be active simultaneously.\n"
		"-t: Sets amount of time in seconds the\n"
		"    children will run by simulated clock.\n"
		"-i: interval in seconds between forking new\n"
	        "    worker processes.\n");
}
//handle the alarm
void signalHandlerAlarm(int sig){
	fprintf(stderr, "Signal Handler: ALARM: Too much time passed before all workers returned.\n");
	int shmid = shmget(SHMKEY, BUFFSZ, 0777);
	if(shmid == -1){
		fprintf(stderr, "ERROR: ALARM: Error in shmget. shared memory must be deleted separately\n");
	}
	//attach the pointer to the shared block
	int * oint = (int*)(shmat(shmid, 0, 0));
	if(oint <= 0){
		fprintf(stderr, "ERROR: ALARM: Error, shm attach failed, shared memory must be deleted separately\n");
	}
	shmdt(oint);//detach from shared memory pointer
	shmctl(shmid, IPC_RMID, NULL);//free shared memory	
	exit(1);
}
//handle any interrupts
void signalHandlerInterrupt(int sig){
	fprintf(stderr, "INTERRUPT: Signal Handler: Interrupt signal sent\n");
	int shmid = shmget(SHMKEY, BUFFSZ, 0777);
	if(shmid == -1){
		fprintf(stderr, "ERROR: INTERRUPT: Error in shmget. shared memory must be deleted separately\n");
	}
	//attach the pointer to the shared block
	int * oint = (int*)(shmat(shmid, 0, 0));
	if(oint <= 0){
		fprintf(stderr, "ERROR: INTERRUPT: Error, shm attach failed, shared memory must be deleted separately\n");
	}
	shmdt(oint);//detach from shared memory pointer
	shmctl(shmid, IPC_RMID, NULL);//free shared memory	
	exit(1);
}
//checks for empty rows in the PCB table
int PCBCheck(){	
	for(int i = 0; i < 20; i++){
		if(processTable[i].occupied){
			return 0;
		}
	}
	return 1;
}
//outputs the PCB table
void PCBOut(){
	int totalRows = 20;
	fprintf(stdout, "|%-6s||%-9s||%-10s||%-7s||%-10s|\n",
			 "Entry", "Occupied", "PID", "StartS", "StartN");
	for(int i = 0; i < totalRows; i++){
		fprintf(stdout, "|%-6d||%-9d||%-10d||%-7d||%-10d|\n", 
				i, processTable[i].occupied,
				processTable[i].pid, processTable[i].startSeconds,
				processTable[i].startNano);
	}
}
//Edits the PCB entry for each process (in and out)
void PCBEdit(int entry, int occ, pid_t pid, int sec, int nano){
	processTable[entry].occupied = occ;
	processTable[entry].pid = pid;
	processTable[entry].startSeconds = sec;
	processTable[entry].startNano = nano;
}
//typical arg handler
int* argHandler(int argc, char** argv){
	if(argc > 7){
		fprintf(stderr, "Too many arguments\n");
		help();
		return NULL;
	}
	int option;

	int baseCase[] = {3, 2, 5, 3};

	int* args = baseCase;
	while((option = getopt(argc, argv, "hn:s:t:i:")) != -1){
		switch(option){
			case 'h':
				help();
				return NULL;
				break;
			case 'n':
				args[0] = std::stoi(optarg);
				break;
			case 's':
				args[1] = std::stoi(optarg);
				break;
			case 't':
				args[2] = std::stoi(optarg);
				break;
			case 'i':
				args[3] = std::stoi(optarg);
				break;
			default:
				fprintf(stderr, "ERROR: oss.cpp: argHandler:\nIncorrect invocation.\n Please view the help manual\n");
				help();
				return NULL;
				break;
		}
	}
	return args;
}

int main(int argc, char** argv){
	int* args;
	args = argHandler(argc, argv);
	if(args == NULL){
		return 0;
	}
	//convert args data to usable ints before it is used in forks and user
	int childNum = args[0];	//total number of children
	int childMax = args[1];	//child maximum at a time
	if(childMax > 20 && childNum > 20){
		fprintf(stderr, "ERROR:oss.cpp:main:\nAttempting to run too many processes can be run at once.\nThe table holds a maximum of 20.\n");
		exit(1);
	}
	int childTTL = args[2]; //child time to live/time before self-termination
	int interval = args[3]; //child interval
	int unlaunched = childNum;//counter for processes yet to be launched
	int currentLaunched = -1;  //tracks  current active programs
	int stat, prevSec, prevNano;//tracking variables for previous information and status
	//declarations for variables used in loops
	signal(SIGINT, signalHandlerInterrupt);	//signal handeler for interrupt (ctrl-c)

	//declaration of variables necessary for the working part of the
	//process and executing the workers.
	pid_t childPid = 1;
	char progName[] = "./worker";
	char* uArgs[] = {progName,const_cast<char*>(std::to_string(childTTL).c_str())}; 
	//gets the shared memory block
	int shmid = shmget(SHMKEY, BUFFSZ, 0777 | IPC_CREAT);
	if(shmid == -1){
		fprintf(stderr, "ERROR: oss.cpp: main:\n Error in shmget.\n");
	}
	//attach the pointer to the shared block
	int * oint = (int*)(shmat(shmid, 0, 0));
	if(oint <= 0){
		fprintf(stderr, "ERROR: oss.cpp: main:\n Error, shm attach failed\n");
	}
	//seconds and nanoseconds
	oint[0] = oint[1] = prevSec = prevNano = 0;
	signal(SIGALRM, signalHandlerAlarm);	//signal handler for 60 sec alarm
	alarm(60);
	while(unlaunched > 0 || currentLaunched != 0){
		if(unlaunched == childNum){
			currentLaunched = 0;
		}
		//increment clock
		incrementClock(oint);
		if(oint[1] == 500000000 || oint[1] == 0){
			PCBOut();
		}
		int emptyTable = PCBCheck();
		int ivlGood = intervalCheck(oint[0], oint[1], prevSec, prevNano, interval);
		//check to see if we're below max concurrent workers, we still need to launch more and either the table is empty or enough time has passed
		if((currentLaunched < childMax && unlaunched > 0) && (ivlGood || emptyTable)){
			childPid = fork(); //Child splits from parent here
			//on success exec, on fail error
			if(childPid == 0){
				execl(uArgs[0], uArgs[0], uArgs[1], NULL);
			}
			if(childPid == -1){
				fprintf(stderr, "ERROR: oss.cpp: main:\nFailed to fork.\n");
			}
			//entry into PCB behavior
			int i = 0;
			while(processTable[i].occupied && i != 20){	//check until unoccupied
				++i;
			}
			PCBEdit(i, 1, childPid, oint[0], oint[1]);	//input into table
			//set time for interval
			prevSec = oint[0];	
			prevNano = oint[1];

			//increments counters
			++currentLaunched;
			--unlaunched;
		}
		int chkpid = waitpid(-1, &stat, WNOHANG);
		//if child has finished
		if(chkpid != 0 && chkpid != -1){
			//find it in the process table
			int i = 0;
			while(processTable[i].pid != chkpid && i < 20){
				i++;
			}
			//makes sure it's not lost
			if(i == 20){
				fprintf(stderr, "ERROR: oss.cpp: main:\n Lost track of child, forcing termination.\n");
				signalHandlerInterrupt(1);//should probably not do this, but i'm saving space
			}
			//clear the entry and decrement
			PCBEdit(i, 0, 0, 0, 0);
			currentLaunched--;
		}
		if(chkpid == -1){
			fprintf(stderr, "ERROR: oss.cpp: main:\n Waitpid error\n");
		}
	}
	//once all remaining children finish
	shmdt(oint);//detach from shared memory pointer
	shmctl(shmid, IPC_RMID, NULL);//free shared memory	
	return 0;
}
