/* lab5.c – CPU Scheduling Simulation (from Lab5) wrapped for Lab10 */
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "lab5.h"

#define L5_N 5
#define L5_Q 4

typedef struct {
  char name[3];
  int burst_time, arrival_time, priority;
  int waiting_time, turnaround_time, remaining_time;
  int finished;
} L5_Process;

static L5_Process l5_init[L5_N] = {
  {"P1", 9, 1, 3, 0, 0, 0, 0},
  {"P2", 3, 1, 5, 0, 0, 0, 0},
  {"P3", 5, 3, 1, 0, 0, 0, 0},
  {"P4", 4, 4, 4, 0, 0, 0, 0},
  {"P5", 2, 7, 2, 0, 0, 0, 0}
};
static L5_Process l5_p[L5_N];

static void l5_reset(void) {
  for (int i = 0; i < L5_N; i++) {
    l5_p[i] = l5_init[i];
    l5_p[i].waiting_time = l5_p[i].turnaround_time = 0;
    l5_p[i].remaining_time = 0;
    l5_p[i].finished = 0;
  }
}

static void l5_print_array(const char *label) {
  printf("\n--- %s ---\n", label);
  for (int i = 0; i < L5_N; i++) {
    printf("%s  burst=%d  arrival=%d  prio=%d  wait=%d  turn=%d  remain=%d  fin=%d\n",
           l5_p[i].name, l5_p[i].burst_time, l5_p[i].arrival_time, l5_p[i].priority,
           l5_p[i].waiting_time, l5_p[i].turnaround_time, l5_p[i].remaining_time,
           l5_p[i].finished);
  }
}

static void l5_print_results(const char *alg) {
  float avg = 0;
  printf("\n## %s ##\n\n", alg);
  printf("Wait time of process (millisecond)\n");
  printf("| P1\t\t| P2\t\t| P3\t\t| P4\t\t| P5\n");
  printf("| %.2f\t\t| %.2f\t\t| %.2f\t\t| %.2f\t\t| %.2f\n",
         l5_p[0].waiting_time*1.0, l5_p[1].waiting_time*1.0,
         l5_p[2].waiting_time*1.0, l5_p[3].waiting_time*1.0,
         l5_p[4].waiting_time*1.0);
  for (int i = 0; i < L5_N; i++) avg += l5_p[i].waiting_time;
  printf("\nAverage time is %.4f ms\n", avg / L5_N);
  printf("\nTurnaround time\n");
  printf("P1=%.2f ms | P2=%.2f ms | P3=%.2f ms | P4=%.2f ms | P5=%.2f ms\n\n",
         l5_p[0].turnaround_time*1.0, l5_p[1].turnaround_time*1.0,
         l5_p[2].turnaround_time*1.0, l5_p[3].turnaround_time*1.0,
         l5_p[4].turnaround_time*1.0);
}

static void l5_sjf_np(void) {
  l5_reset(); l5_print_array("Before SJF Non-Preemptive");
  int time=0, done=0;
  printf("\nSequence process is ");
  while (done < L5_N) {
    int idx=-1, min=INT_MAX;
    for (int i=0; i<L5_N; i++)
      if (!l5_p[i].finished && l5_p[i].arrival_time<=time && l5_p[i].burst_time<min)
        { min=l5_p[i].burst_time; idx=i; }
    if (idx==-1) { time++; continue; }
    if (done>0) printf(" > ");
    printf("%s", l5_p[idx].name);
    time += l5_p[idx].burst_time;
    l5_p[idx].turnaround_time = time - l5_p[idx].arrival_time;
    l5_p[idx].waiting_time = l5_p[idx].turnaround_time - l5_p[idx].burst_time;
    l5_p[idx].finished = 1; done++;
  }
  printf("\n");
  l5_print_results("Non Preemptive SJF Scheduling");
  l5_print_array("After SJF Non-Preemptive");
}

static void l5_sjf_p(void) {
  l5_reset();
  for (int i=0; i<L5_N; i++) l5_p[i].remaining_time = l5_p[i].burst_time;
  l5_print_array("Before SJF Preemptive");
  int time=0, done=0; char last[3]="";
  printf("\nSequence process is ");
  while (done < L5_N) {
    int idx=-1, min=INT_MAX;
    for (int i=0; i<L5_N; i++)
      if (l5_p[i].arrival_time<=time && l5_p[i].remaining_time>0 && l5_p[i].remaining_time<min)
        { min=l5_p[i].remaining_time; idx=i; }
    if (idx==-1) { time++; continue; }
    if (last[0]=='\0' || last[0]!=l5_p[idx].name[0] || last[1]!=l5_p[idx].name[1]) {
      if (last[0]!='\0') printf(" > ");
      printf("%s", l5_p[idx].name);
      last[0]=l5_p[idx].name[0]; last[1]=l5_p[idx].name[1];
    }
    l5_p[idx].remaining_time--; time++;
    if (l5_p[idx].remaining_time==0) {
      l5_p[idx].turnaround_time = time - l5_p[idx].arrival_time;
      l5_p[idx].waiting_time = l5_p[idx].turnaround_time - l5_p[idx].burst_time;
      l5_p[idx].finished = 1; done++;
    }
  }
  printf("\n");
  l5_print_results("Preemptive SJF Scheduling");
  l5_print_array("After SJF Preemptive");
}

static void l5_rr(void) {
  l5_reset();
  for (int i=0; i<L5_N; i++) l5_p[i].remaining_time = l5_p[i].burst_time;
  l5_print_array("Before Round Robin");
  int time=0, done=0, first=1;
  printf("\nSequence process is ");
  while (done < L5_N) {
    int progress=0;
    for (int i=0; i<L5_N; i++) {
      if (l5_p[i].arrival_time<=time && l5_p[i].remaining_time>0) {
        progress=1;
        if (!first) printf(" > ");
        printf("%s", l5_p[i].name); first=0;
        int t = (l5_p[i].remaining_time > L5_Q) ? L5_Q : l5_p[i].remaining_time;
        time += t; l5_p[i].remaining_time -= t;
        if (l5_p[i].remaining_time==0) {
          l5_p[i].turnaround_time = time - l5_p[i].arrival_time;
          l5_p[i].waiting_time = l5_p[i].turnaround_time - l5_p[i].burst_time;
          l5_p[i].finished = 1; done++;
        }
      }
    }
    if (!progress) time++;
  }
  printf("\n");
  l5_print_results("Round Robin Scheduling (Time quantum = 4)");
  l5_print_array("After Round Robin");
}

static void l5_priority(void) {
  l5_reset(); l5_print_array("Before Priority");
  int time=0, done=0;
  printf("\nSequence process is ");
  while (done < L5_N) {
    int idx=-1, min=INT_MAX;
    for (int i=0; i<L5_N; i++)
      if (!l5_p[i].finished && l5_p[i].arrival_time<=time && l5_p[i].priority<min)
        { min=l5_p[i].priority; idx=i; }
    if (idx==-1) { time++; continue; }
    if (done>0) printf(" > ");
    printf("%s", l5_p[idx].name);
    time += l5_p[idx].burst_time;
    l5_p[idx].turnaround_time = time - l5_p[idx].arrival_time;
    l5_p[idx].waiting_time = l5_p[idx].turnaround_time - l5_p[idx].burst_time;
    l5_p[idx].finished = 1; done++;
  }
  printf("\n");
  l5_print_results("Priority Scheduling");
  l5_print_array("After Priority");
}

void run_lab5(void) {
  printf("\nMr. Natthapong Chuayjong    ID: 67543206095-1\n");
  while (1) {
    printf("\n========================================\n");
    printf("   CPU Scheduling Simulation\n");
    printf("========================================\n");
    printf("1. Non Preemptive SJF\n");
    printf("2. Preemptive SJF\n");
    printf("3. Round Robin (Q=4)\n");
    printf("4. Priority Scheduling\n");
    printf("5. Back to Main Menu\n");
    printf("========================================\n");
    printf("Enter your choice: ");
    int choice; char buffer[10];
    if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
      if (sscanf(buffer, "%d", &choice) != 1) {
        printf("Invalid input! Please enter a number.\n"); continue;
      }
    } else continue;
    switch (choice) {
      case 1: l5_sjf_np(); break;
      case 2: l5_sjf_p(); break;
      case 3: l5_rr(); break;
      case 4: l5_priority(); break;
      case 5: return;
      default: printf("\nInvalid choice! Please try again.\n");
    }
  }
}
