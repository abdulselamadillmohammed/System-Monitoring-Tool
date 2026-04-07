# Title -- Concurrent System Monitoring Tool — CSCB09 Assignment 3

## Metadata
    * Author: Abdulselam Adill Mohammed
    * Date: Thursday, April 7, 2026
    * Release/Version: 1.0

## Introduction/Rationale
In Linux, a lot of the system information is exposed though kernel interfaces such as /proc along with system calls and library functions like sysinfo() and the utmpx session API. The goal of this project is to build a montoring tool which uses said aforementioned tools to report memory utilization, CPU utilization, and currently connected users.

This project performs system montoring concurrently instead of gathering every statistic sequentially in a single process. The program launches seperate processes for memory, CPU and user session monitoring. This allows the different requested data to be fetched in parallel while the parent process keeps the final output ordered. 

The project handles signals in that it ignores Ctrl-z so the process does not suspend while running interactivley and also handes Ctrl-C by asking the user whether the process should terminate. Error handling is also included so that failures during system information reading are detected and reported. 

## Description of how you solve/approach the problem
The main idea behind the implementation is to separate data collection from output. The parent process is responsible for screen layout, output order, and cleanup, while child processes are responsible for gathering system information.

The program first parses the command line arguments in order to determine the number of samples, the delay between samples, and which reports the user wants to display. If no specific report flags are provided, the program defaults to showing memory, CPU, and users.

After parsing, the program installs the required signal behavior. SIGTSTP is ignored, and SIGINT is handled interactively so that pressing Ctrl-C does not immediately terminate the program.

Next, the parent process initializes the screen layout and creates one pipe and one child process for each requested flag. One child handles memory, one handles CPU, and one handles connected users. Each child repeatedly gathers its own type of information and sends the result back to the parent through its pipe.

For memory utilization, the worker uses sysinfo() to obtain total and free RAM and then computes used memory in gb. For connected users, the worker reads session entries using the utmpx interface. For CPU utilization, the worker follows the required A3 approach by reading /proc/stat twice, with tdelay between the two readings, and then computing utilization from the difference between the two samples.

The parent process then runs the main sampling loop where in each iteration it checks whether the user pressed Ctrl-c, and if so, it asks whether the program should quit. If the user chooses to continue, the parent reads one message from each active worker pipe in a fixed order and updates the display. This design is important because it allows the work to occur concurrently while still guaranteeing that the output always appears in the same order for every sample.

Lastly, after all samples have been processed, or if the user chooses to quit, the parent closes the pipes, waits for the child processes to finish, and exits cleanly.

## Implementation
The project is implemented in a modular manner, where different source files are responsible for different parts of the program.

Modules:
    - main.c
    - parser.c
    - proc.c
    - output.c

main.c
    This module acts as the entry point of the program and controls the overall execution flow. It parses the configuration, installs signal handling, initializes the screen layout, creates worker processes and pipes, reads the workers’ results in a fixed order, handles user prompts for Ctrl-c, and performs cleanup before exiting.

parser.c
    This module is responsible for parsing command line arguments and updating the Config structure. 

    This module also implements is_number_string(), which is used to verify that numerical inputs are actually numeric before conversion.

proc.c
    This module is responsible for interacting with the operating system in order to gather the required informaition and run the worker processes. 

    Main functions in this module:
        1. get_memory_gb() : Reads system memory information using sysinfo() and computes used and total memory in gb
        2. read_cpu_sample() : Reads CPU timing fields from /proc/stat
        3. measure_cpu_usage_percent() : Takes two CPU samples separated by tdelay and computes CPU utilization using the difference between the two readings
        4. build_users_snapshot() : Reads active user sessions using the utmpx interface and stores the formatted output in a buffer
        5. run_memory_worker() : Repeatedly gathers memory information and writes it to the parent through a pipe
        6. run_cpu_worker() : Repeatedly gathers CPU utilization information and writes it to the parent through a pipe
        7. run_users_worker : Repeatedly gathers connected-user information and writes it to the parent through a pipe

output.c
    This module is responsible for formatting and drawing the output. It includes helper functions for cursor movement, clearing parts of the terminal, drawing graph frames, and plotting graph points.

### Include a pseudo-code of your code.

parse command line arguments

install signal handling
ignore Ctrl-z
prepare Ctrl-c quit prompt handling

initialize screen layout
print headers
set graph positions

if memory requested
    create pipe
    fork memory worker

if cpu requested
    create pipe
    fork cpu worker

if users requested
    create pipe
    fork users worker

for each sample
    check if Ctrl-c was pressed
    if yes
        ask user whether to quit
        if user says yes
            stop workers
            break

    if memory requested
        read memory message from pipe
        print memory section then graph

    if cpu requested
        read cpu message from pipe
        print cpu section then graph

    if users requested
        read users message from pipe
        print users section

close pipes
wait for child processes
exit

### Include a flow chart or diagram of your program and corresponding functions' calls.
This is included as an image in the submission called: Flowchart.pdf


## Instructions in how to compile your code
make // this produces an executable: myMonitoringTool
     // use make help for all options

To run the program:
./myMonitoringTool [args]


## Expected Results
The program should correctly display the requested system information for the specified number of samples and delay interval.

Because the program collects the different statistics concurrently, the overall runtime should stay close to the requested sampling delay behavior rather than growing significantly from doing all work sequentially.

## Test Cases
1. Default behaviour
./myMonitoringTool
    
2. Memory only
./myMonitoringTool --memory
    
3. CPU only with explicit samples and delay
./myMonitoringTool 5 500000 --cpu
    
4. Users only
./myMonitoringTool --users
    
5. Multiple flags
./myMonitoringTool --memory --cpu --users
    
6. Invalid argument
./myMonitoringTool --abc
    
7. Invalid positional arguments from A1 feedback
./myMonitoringTool 1 1 1

## Disclaimers
Anything that must be disclaimed about your code.
E.g. my code will fail if the among of memory available on the system is less than 4GB.


## References
https://docs.kernel.org/filesystems/proc.html
https://www.idnt.net/en-US/kb/941772
https://man7.org/linux/man-pages/man5/proc.5.html
https://man7.org/linux/man-pages/man2/pipe.2.html
https://man7.org/linux/man-pages/man2/fork.2.html
https://man7.org/linux/man-pages/man2/waitpid.2.html
https://man7.org/linux/man-pages/man2/sysinfo.2.html
https://man7.org/linux/man-pages/man3/getutxent.3.html
https://man7.org/linux/man-pages/man2/nanosleep.2.html
https://man7.org/linux/man-pages/man2/sigprocmask.2.html 
https://man7.org/linux/man-pages/man3/sigwait.3.html
https://man7.org/linux/man-pages/man2/signal.2.html
