// receiver_fixed.c
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include "./utils.h"
#include "./cacheutils.h"
#include <unistd.h>
#include <sched.h>
#include <sched.h>
#include <sys/mman.h>
#include <x86intrin.h>

//---------------------------------Write your code--------------------------
#define CACHE_LINE 64UL   // 64 bytes per cache line

typedef struct Node {
    struct Node *next;
    char padding[CACHE_LINE - sizeof(struct Node *)]; // Ensure each node is in a separate cache line
} Node;

char binaryToChar(const char *bin) {
    char value = 0;
    for (int i = 0; i < 8; i++) {
        value = (value << 1) | (bin[i] - '0'); 
    }
   // printf("%c",value);
    return value;
}

struct timespec ts;

uint64_t getTime()
{
  clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
uint64_t now_ns = (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;
return now_ns;
}

int main()
{
  char* received_msg = NULL;
    int received_msg_size = 0;
  
   char bits[2000]={'\0'};
   int loc=0;
   
//-----------------------setup for pointer chasing-----------------------------------------------

   size_t size_bytes = 6*1024* 1024; // 6 MB for LLC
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
//-------------------------------------------------------------------------------------------------  
      // Warm-up to fill caches
    Node *current = &nodes[0];
    for (size_t i = 0; i < n_nodes; i++) {
        current = current->next;
    }
  _mm_mfence();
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
   int count=0;

      printf("Accessing\n");
   
      usleep(2*102236.66); //initial wait
   while(count<40)
   {        int value_counter=0;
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
               if((getTime()-now)>10*10223616)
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
               if(value_counter<1500000)
               {
               printf("[Recieved]:1\n");
               bits[loc++]='1';
               count=0;
               }
               else
               {
               printf("[Recieved]:0\n");
                if( ((loc)%8==0 && count==0 && loc>0) || count>0)
                   count++;
               bits[loc++]='0';
              
             
               }
               printf("----------------------------------------------------------\n");
               usleep(2*153354.24);//gap between consecutive accesses
               
               
      }
   
  
   bits[loc-40]='\0';
   for(int i=0;i<strlen(bits);i++)
   {   if(i>0 && i%8==0)
     printf(" ");
     printf("%c",bits[i]);
  
   }
    

   
     int arr_size=strlen(bits);
    char received_ms[2000]={'\0'};
    int m=0; 
    for(int i=0;i<arr_size;i+=8)
    {   char ch=binaryToChar(&bits[i]);
        if(ch=='\0')
        {received_ms[m++]='*';
        }
        else
        received_ms[m++]=ch;
    }
    
     printf("\n");
    
    received_ms[m-1]='\0'; 
    received_msg=received_ms;
    received_msg_size=strlen(received_ms);
    
    printf("\nMessage is:\n%s",received_msg);
    printf("\nAccuracy (%%): %f\n", check_accuracy(received_msg, received_msg_size)*100);
   
    return 0;
}
