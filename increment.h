#ifndef INCREMENTER
#define INCREMENTER
//probably could shorten. but being accurate to nanoseconds
int second = 1000000000;
//increments the clock by a microsecond
void incrementClock(int *secs){
	secs[1] += 1000;
	if(secs[1] >= second){
		secs[1] = 0;
		secs[0]+= 1;
	}
}
//check if enough time has passed
int intervalCheck(int sec, int nano, int preSec, int preNano, int ivl){
	if((sec - preSec > ivl) && (preNano >= nano)){return 1;}
	if(sec - preSec > ivl + 1){return 1;}
	return 0;
}
#endif
