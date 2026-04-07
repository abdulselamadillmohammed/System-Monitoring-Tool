# Title -- Recreating the System-Wide FD Tables — CSCB09 Assignment 3

## Metadata
    * Author: Abdulselam Adill Mohammed
    * Date: Thursday, April 7, 2026
    * Release/Version: 1.0


## Introduction/Rationale
In Linux, a lot of the system information is exposed though kernel interfaces such as /proc along with system calls and library functions like sysinfo() and the utmpx session API. The goal of this project is to build a montoring tool which uses said aforementioned tools to report memory utilization, CPU utilization, and currently connected users.

This project performs system montoring concurrently instead of gathering every statistic sequentially in a single process. The program launches seperate processes for memory, CPU and user session monitoring. This allows the different requested data to be fetched in parallel while the parent process keeps the final output ordered. 

The project handles signals in that it ignores Ctrl-z so the process does not suspend while running interactivley and also handes Ctrl-C by asking the user whether the process should terminate. Error handling is also included so that failures during system information reading are detected and reported. 

## Description of how you solve/approach the problem
Explain in plain English and your OWN words how did you solve the problem.
Use sentences to explain the sequence of steps you took to work in this problem.


## Implementation
i. Describe first in sentences how did you implement your code.
ii. The modules you created and functions within them.
iii. Describe the functions in sentences, e.g. this function does this and that and uses this and that sources, system calls, libraries, etc.
     DO NOT COPY the *documentation* from your code!

### Include a pseudo-code of your code.
### Include a flow chart or diagram of your program and corresponding functions' calls.
Refs.
    https://www.geeksforgeeks.org/what-is-pseudocode-a-complete-tutorial/
    https://en.wikipedia.org/wiki/Flowchart 
    https://draw.io


## Instructions in how to compile your code
make // this produces an executable: myMonitoringTool
     // use make help for all options

To run the program:
./myMonitoringTool [args]


## Expected Results
Describe the expected functioning, functionalities and output of your code demonstrating for several cases and uses.


## Test Cases
Explain what tests cases you run, what unexpected outcomes you may have, e.g. if using a mistaken CLA.


## Disclaimers
Anything that must be disclaimed about your code.
E.g. my code will fail if the among of memory available on the system is less than 4GB.


## References
You must cite ALL references used while working on this project.

https://man7.org/linux/man-pages/man2/write.2.html 