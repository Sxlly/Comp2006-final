//Comp2006 Assignment 
//Simple Sorting Algorithm
// C
// Shae Sullivan
// 20643731

//import all needed libraries header files to be able to use their methods
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

#define MAX_SIZE 200 //define global maximum size of array A

int A[MAX_SIZE]; //define A array give size of MAX_SIZE
int n = 0; //define n integer variable for file reading 
int swapsTotal = 0; //define integer variable holding total amount of swaps made to sort ARRAY A
int t1_done = 0, t2_done = 0; //T1 & T2 done variables 
int iteration = 0; // int variable iteration

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER; //init mutex lock variable from pthreads
pthread_cond_t cond_t1 = PTHREAD_COND_INITIALIZER; //init T1 conditons variable from pthreads
pthread_cond_t cond_t2 = PTHREAD_COND_INITIALIZER; //init T2 conditions variable from pthreads
pthread_cond_t cond_main = PTHREAD_COND_INITIALIZER; //init main {parent} process conditions from pthreads

int turn = 1; //init turn integer variable to allow program to know if its T1 or T2 turn
int T1Swaps = 0, T2Swaps = 0; //init two variables to hold the amount of times each thread made a swap within the A array during sorting

void* sort(void* arg) { //sort() method that both threads use to sort the array "A" {critical section}
    int threadID = *(int*)arg; //init ThreadID variable 
    int currentSwaps; //init currentSwaps int variable 

    while (1) { //inf loop ***
        pthread_mutex_lock(&mutex); //lock mutex variable with pthread mutex lock method {mutual exclusion}
        while ((turn != threadID) && !(t1_done && t2_done)) { //while turn not equal to threadID and T1 and T2 are not done
            if (threadID == 1) //if thread ID equals 1 wait until Threads turn 
                pthread_cond_wait(&cond_t1, &mutex);
            else //else statement
                pthread_cond_wait(&cond_t2, &mutex);
        }

        if (t1_done && t2_done) { //if T1 and T2 are done then no one is in critical section -> unlock mutex lock to avoid deadlock
            pthread_mutex_unlock(&mutex);
            break;
        }

        currentSwaps = 0; //set current swaps made to 0
        int i; //init integer I variable for indexing
        if (threadID == 1) {  // T1: even index pairs
            for (i = 0; i + 1 < n; i += 2) { //for index 0 through to < n index every second integer
                if (A[i] > A[i + 1]) { // if A[index] > A[index + 1] {integer next to it} -> make swap
                    int tmp = A[i];
                    A[i] = A[i + 1];
                    A[i + 1] = tmp;
                    currentSwaps++; //add one to current swaps made
                }
            }
            T1Swaps += currentSwaps; // add current swaps made count to T1 swaps made count
        } else {  // T2: odd index pairs
            for (i = 1; i + 1 < n; i += 2) { //repeat same algorithm on odd indexed integers 
                if (A[i] > A[i + 1]) {
                    int tmp = A[i];
                    A[i] = A[i + 1];
                    A[i + 1] = tmp;
                    currentSwaps++; //add one to current swaps made
                }
            }
            T2Swaps += currentSwaps; // add current swaps made count to T2 swaps made count
        }

        swapsTotal += currentSwaps; //add the current swaps made count value to swaps made in total value

        if (threadID == 1) { // if threadID -> 1 , set turn to 2 -> allows T1 to enter critical section
            t1_done = (currentSwaps == 0);
            turn = 2;
            pthread_cond_signal(&cond_t2);
        } else { // else turn -> 1 and T1 enters critical section
            t2_done = (currentSwaps == 0);
            turn = 1;
            pthread_cond_signal(&cond_t1);
        }

        // Notify main thread only if both are done
        if (t1_done && t2_done) {
            pthread_cond_signal(&cond_main); //signal to main to go ahead 
        }

        pthread_mutex_unlock(&mutex); //default unlock of mutex lock at end of method to avoid deadlock
    }

    printf("Threads ID %ld: number of swaps made = %d\n", pthread_self(), threadID== 1 ? T1Swaps : T2Swaps); //print string with total number of swaps made and threads ID
    pthread_exit(NULL); //exit pthread method
}

int main(int argc, char* argv[]) { //declare main method -> takes terminal conditions
    if (argc != 2) { // if terminal args not equal to 2 display usage prompt and exit
        fprintf(stderr, "Usage: %s ToSort\n", argv[0]);
        exit(1);
    }

    FILE* file = fopen(argv[1], "r"); // open file in read mode with the second terminal argument
    if (!file) { //if file cant be opened 
        perror("Failed to open file"); //err msg
        exit(1); //exit 
    }

    while (fscanf(file, "%d", &A[n]) == 1 && n < MAX_SIZE) { //while file is valid and file has data scan txt file and read all as integers and assign to index A[n]
        n++;
    }
    fclose(file); // close file when processing done

    pthread_t t1, t2; //init threads T1 & T2 with pthreads
    int id1 = 1, id2 = 2; //init integer variables id1 and 2

    pthread_create(&t1, NULL, sort, &id1); //create thread to run sort -> T1
    pthread_create(&t2, NULL, sort, &id2); //create thread to run sort -> T2

    pthread_mutex_lock(&mutex); //lock mutex variable to ensure mutual exclusion
    while (!(t1_done && t2_done)) { //continue while both threads arent done
        pthread_cond_wait(&cond_main, &mutex);
    }
    pthread_mutex_unlock(&mutex); // unlock mutex variable to ensure mutual exclusion -> avoid deadlock

    pthread_join(t1, NULL); // join thread T1
    pthread_join(t2, NULL); // join thread T2

    printf("Final Array: "); // print final array string to terminal
    for (int i = 0; i < n; i++) {
        printf("%d ", A[i]); // print all indexes in array -> A
    }
    printf("\nSwaps made to sort array A = %d\n", swapsTotal); // output string to terminal refrencing swapsTotal
    return 0; // return 0 end main
}




      
    
          
