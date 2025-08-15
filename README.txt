///////////////////////////////////////////////////////////////////////////////
//Programmer:		Gregory Shelton
//Class:		CS 4760
//Instructor:		Mark Hauschild
//Date Started:		09/09/2024
//Date Readme 1st cmplt:09/17/2024
//Notes:		2nd project, timer shared memory communication.
//Invocation:		./oss [hn:s:t:i:]
//			./oss -n 7 -s 2 -t 4 -i 3
//			would activate 7 workers, allowing 2 to run at a time,
//			for 4 seconds each, with one being launched every 3
//			seconds.
//			(Note that all arguments must be numbers, h is optional
//			for help manual.)
///////////////////////////////////////////////////////////////////////////////
Purpose is to fork several executables [user] off of initial executable [oss].
		-h: Calls help manual
		-n: Sets number of processes to fork off
		-s: Sets number of processes to allow to run at a time
		-t: Sets amount of time in seconds the children will run for on
		    the simulated clock.
		-i: interval in seconds between forking new worker processes
///////////////////////////////////////////////////////////////////////////////
Actions taken:
		Unhappy with the amount of code in oss, would like to section
		it off further into more headers in the future. PCBStruct.h is
		not included in make as nothing needs to touch it.
		Had trouble getting gdb to follow exec, or more accurately I
		still haven't succeeded, fortunately for now the issue was
		solvable entirely within oss, but I'm going to need to
		request assistance for the next project
		Had an issue with getting intervals to trip, but it was
		because int i wasn't actually being set.
		Multiple stepthroughs that check if something is occupied are
		actually used to find the first thing that's unoccupied. These
		could probably be tidied up somehow to make the action take
		place in the loop.
