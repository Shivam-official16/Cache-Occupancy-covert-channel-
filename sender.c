#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include "utils.h"
#include<string.h>
#include<sys/mman.h>
#include<stdint.h>
#include<fcntl.h>
#include<unistd.h>
#include<stdlib.h>
#include<x86intrin.h>
#include "./cacheutils.h"
#include <sched.h>
#define FILE_PATH "shared_file.bin"

//----------------------------------------------------------
#define CACHE_LINE 64UL   // 64 bytes per cache line

typedef struct Node {
    struct Node *next;
    char padding[CACHE_LINE - sizeof(struct Node *)]; // Ensure each node is in a separate cache line
} Node;


//-----------------------------------------------------------------


struct timespec ts;
uint64_t getTime()
{
  clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
uint64_t now_ns = (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;
return now_ns;
}
//---------------------------Write your code here-------------------------------------------------

int main()
{
  FILE *fp = fopen(MSG_FILE, "r");
    if(fp == NULL){
        printf("Error opening file\n");
        return 1;
    }

    char msg[MAX_MSG_SIZE];
    int msg_size = 0;
    char c;
  while((c = fgetc(fp)) != EOF){
        msg[msg_size++] = c;
    }
   fclose(fp);
//--------------------------------------------------MY CODE------------------------------------------------------


//-----------------------setup for pointer chasing-----------------------------------------------

   size_t size_bytes = 6UL*1024* 1024; // 6 MB for LLC
    size_t n_nodes = size_bytes / CACHE_LINE;

    Node *nodes = aligned_alloc(CACHE_LINE, n_nodes * sizeof(Node));
    if (!nodes) {
        perror("Allocation failed");
        return 1;
    }

    // Create random permutation for pointer chasing
    size_t *indices = malloc(n_nodes * sizeof(size_t));
    for (size_t i = 0; i < n_nodes; i++) indices[i] = i;

    srand(time(NULL));
    for (size_t i = n_nodes - 1; i > 0; i--) {
        size_t j = rand() % (i + 1);
        size_t tmp = indices[i];
        indices[i] = indices[j];
        indices[j] = tmp;
    }

    for (size_t i = 0; i < n_nodes - 1; i++) {
        nodes[indices[i]].next = &nodes[indices[i + 1]];
    }
    nodes[indices[n_nodes - 1]].next = &nodes[indices[0]]; // Make it circular  
//---------------------------------------------------------------------------------------------------    
const uint64_t offset_ns = 1ULL * 1000000000ULL;  // 1 seconds in ns
const uint64_t interval = 100000000ULL; 
uint64_t target_time = getTime() + offset_ns;
uint64_t next_boundary =( (target_time / interval) + 1) * interval;
printf("Synchronizing...Next Boundary is: %ld\n",next_boundary);
while (getTime() < next_boundary) {
    __asm__ __volatile__("pause");
}

//---------------------synching completed-----------------------------------------------------------

//-----------------------Starting access---------------------------------------------------------
 //int pream=1;
 Node *current = &nodes[0];
    for(int j=0;j<msg_size;j++){  
     
   for (int i = 7; i >= 0; i--)
   { 
       // unsigned long long start=rdtsc();
         int bit = (msg[j] >> i) & 1;
       /*
       if(pream==1)
       {
       printf("sent pream\n");
        //printf("SENDER:Sent 0\n");
          unsigned long long start=rdtsc();
          usleep(2*51036.59); // Match 2*10223616 ns);//mimmic sending 1 by sleeping for same time as sending 1 takes       
          unsigned long long end=rdtsc();
          pream=0;
          unsigned long long delta= end-start;
          printf("Pream took: %llu cycles\n",delta);
           printf("----------------------------------------------------------\n");
       
       }*/
       
       //printf("Accessing");
       if((bit==1))
       {        printf("SENDER:send 1\n");
               // uint64_t t0=getTime();
                int value_counter=0;
                uint64_t now=getTime();
                size_t i; 
                size_t steps = n_nodes*1000;  // Follow the chain multiple times
                unsigned long long start, end;
                start = rdtsc();
            while((getTime()-now)< 10*10223616)
            {
                // Timing loop
             
                current = &nodes[0];
               for ( i = 0; i < steps; i++) {
                  current = current->next;  // Pointer chase
                  value_counter++;
               if((getTime()-now)> 10*10223616)
                  break;
               }//end of for loop
            }//end of access in time-slot
                end = rdtsc();
                double avg_cycles = (double)(end - start) / (double)i;
    //printf("LLC Latency Test (6 MB)\n");
                printf("counter value: %d\n",value_counter);
                printf("Total steps: %zu\n", i);
                printf("Total cycles: %llu\n", end - start);
                printf("Average cycles per time-slot: %.2f\n", avg_cycles);
                 printf("----------------------------------------------------------\n");
       }
       else
       {
          printf("SENDER:Sent 0\n");
          unsigned long long start=rdtsc();
          usleep(2*51036.59); // Match 2*10223616 ns);//mimmic sending 1 by sleeping for same time as sending 1 takes       
          unsigned long long end=rdtsc();
          unsigned long long delta= end-start;
          printf("SENDER:Access took to send 0 is: %llu cycles\n",delta);
           printf("----------------------------------------------------------\n");
       
       }
      usleep(2*153354.24);//sleep between bits for receiver to check
     
     }//end ofbit loop
   }//end of msg loop
   
   
   
   
   
 
   printf("MESSAGE SENT:\n");
   for(int j=0;j<msg_size;j++)
   {
     printf("%c",msg[j]);
   }
   
     printf("\nmessage size is %d characters | in bits %d\n",msg_size,msg_size*8);
     printf("MESSAGE SENT in Binary:\n");
   for(int j=0;j<msg_size;j++)
   {
     for (int i = 7; i >= 0; i--){
     
       
       printf("%d",(msg[j] >> i) & 1);
     }
      
            printf(" ");
   }
    return 0;



    // **********************************************
}
