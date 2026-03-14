/* lab6.c – Banker's Algorithm (from Lab6) wrapped for Lab10 */
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "lab6.h"

#define L6_MAX_P 10
#define L6_MAX_R 10

typedef struct {
    int np, nr;
    int total[L6_MAX_R];
    int alloc[L6_MAX_P][L6_MAX_R];
    int max[L6_MAX_P][L6_MAX_R];
    int need[L6_MAX_P][L6_MAX_R];
    int avail[L6_MAX_R];
    int seq[L6_MAX_P];
    bool finished[L6_MAX_P];
    int exec_order[L6_MAX_P];
} L6_Sys;

typedef struct { int proc; int wb[L6_MAX_R]; int wa[L6_MAX_R]; } L6_Step;
static L6_Step l6_steps[L6_MAX_P];
static int l6_sc = 0;

static void l6_input(L6_Sys *s) {
    int r;
    printf("->> Input state\n");
    printf("Enter number of process : "); r=scanf("%d",&s->np);
    if(r!=1){fprintf(stderr,"Error\n");return;}
    printf("Enter number of resource : "); r=scanf("%d",&s->nr);
    if(r!=1){fprintf(stderr,"Error\n");return;}
    printf("-----------------------------------------------------------\n");
    for(int j=0;j<s->nr;j++){r=scanf("%d",&s->total[j]);if(r!=1){fprintf(stderr,"Error\n");return;}}
    printf("Allocation Matrix (");
    for(int j=0;j<s->nr;j++){printf("%c",'A'+j);if(j<s->nr-1)printf(" ");}
    printf("):\n");
    for(int i=0;i<s->np;i++){printf("P%d: ",i+1);for(int j=0;j<s->nr;j++){r=scanf("%d",&s->alloc[i][j]);if(r!=1){fprintf(stderr,"Error\n");return;}}}
    printf("-----------------------------------------------------------\n");
    printf("Max Matrix (");
    for(int j=0;j<s->nr;j++){printf("%c",'A'+j);if(j<s->nr-1)printf(" ");}
    printf("):\n");
    for(int i=0;i<s->np;i++){printf("P%d: ",i+1);for(int j=0;j<s->nr;j++){r=scanf("%d",&s->max[i][j]);if(r!=1){fprintf(stderr,"Error\n");return;}}}
    printf("-----------------------------------------------------------\n\n-----------------------------------------------------------\n");
    printf("Enter all unit of resource (");
    for(int j=0;j<s->nr;j++){printf("%c",'A'+j);if(j<s->nr-1)printf(" ");}
    printf("): \n");
    printf("Total resources: ");
    for(int j=0;j<s->nr;j++){printf("%c=%d",'A'+j,s->total[j]);if(j<s->nr-1)printf(", ");}
    printf("\n-----------------------------------------------------------\n");
    printf("Calculating Available resources...\n");
    for(int j=0;j<s->nr;j++){s->avail[j]=s->total[j];for(int i=0;i<s->np;i++)s->avail[j]-=s->alloc[i][j];}
    printf("Available: ");
    for(int j=0;j<s->nr;j++){printf("%c=%d",'A'+j,s->avail[j]);if(j<s->nr-1)printf(", ");}
    printf("\n");
}

static void l6_calcNeed(L6_Sys *s) {
    for(int i=0;i<s->np;i++)for(int j=0;j<s->nr;j++)s->need[i][j]=s->max[i][j]-s->alloc[i][j];
}

static bool l6_canRun(L6_Sys *s, int p, int w[]) {
    for(int j=0;j<s->nr;j++)if(s->need[p][j]>w[j])return false;
    return true;
}

static bool l6_findSafe(L6_Sys *s) {
    int w[L6_MAX_R]; int cnt=0; l6_sc=0;
    for(int j=0;j<s->nr;j++)w[j]=s->avail[j];
    for(int i=0;i<s->np;i++){s->finished[i]=false;s->exec_order[i]=0;}
    while(cnt<s->np){
        bool found=false;
        for(int i=0;i<s->np;i++){
            if(!s->finished[i]&&l6_canRun(s,i,w)){
                l6_steps[l6_sc].proc=i;
                for(int j=0;j<s->nr;j++)l6_steps[l6_sc].wb[j]=w[j];
                for(int j=0;j<s->nr;j++)w[j]+=s->alloc[i][j];
                for(int j=0;j<s->nr;j++)l6_steps[l6_sc].wa[j]=w[j];
                l6_sc++;
                s->seq[cnt]=i; s->exec_order[i]=cnt+1; s->finished[i]=true; cnt++; found=true;
            }
        }
        if(!found)return false;
    }
    return true;
}

static void l6_display(L6_Sys *s, bool safe) {
    printf("\n->> Output state\n");
    printf("==========================================================================================\n");
    printf("Process     Alloc          Max            Need           Avail          Return         State\n");
    printf("            A  B  C       A  B  C       A  B  C       A  B  C       A  B  C\n");
    int afp[L6_MAX_P][L6_MAX_R];
    if(safe){
        for(int j=0;j<s->nr;j++)afp[0][j]=s->avail[j];
        for(int i=1;i<s->np;i++)for(int j=0;j<s->nr;j++)afp[i][j]=l6_steps[i-1].wa[j];
    }
    for(int i=0;i<s->np;i++){
        printf("P%-10d",i+1);
        for(int j=0;j<s->nr;j++) printf("%2d ",s->alloc[i][j]); 
        printf("     ");
        for(int j=0;j<s->nr;j++) printf("%2d ",s->max[i][j]); 
        printf("     ");
        for(int j=0;j<s->nr;j++) printf("%2d ",s->need[i][j]); 
        printf("     ");
        if(safe&&s->exec_order[i]>0){int ep=s->exec_order[i]-1;for(int j=0;j<s->nr;j++)printf("%2d ",afp[ep][j]);}
        else printf("         ");
        printf("     ");
        if(safe&&s->exec_order[i]>0){for(int j=0;j<s->nr;j++)printf("%2d ",s->alloc[i][j]);}
        else printf("         ");
        printf("     ");
        if(safe&&s->exec_order[i]>0)printf("%d",s->exec_order[i]);
        printf("\n");
    }
    printf("------------------------------------------------------------------------------------------\n");
    printf("%-11s","Sum");
    for(int j=0;j<s->nr;j++){int sum=0;for(int i=0;i<s->np;i++)sum+=s->alloc[i][j];printf("%2d ",sum);}
    printf("     ");
    if(safe){
        printf("\nAvailable drives = (");
        for(int j=0;j<s->nr;j++){printf("%d",s->avail[j]);if(j<s->nr-1)printf(",");}
        printf(")\n");
        for(int i=0;i<l6_sc;i++){
            int p=l6_steps[i].proc;
            printf("%s(",(i==0)?"First state allocate ":"Next state ... (");
            for(int j=0;j<s->nr;j++){printf("%d",l6_steps[i].wb[j]);if(j<s->nr-1)printf(",");}
            printf(") drives to P%d\n",p+1);
            printf("P%d completes and releases (",p+1);
            for(int j=0;j<s->nr;j++){printf("%d",s->alloc[p][j]);if(j<s->nr-1)printf(",");}
            printf(") -> Available becomes (");
            for(int j=0;j<s->nr;j++){printf("%d",l6_steps[i].wa[j]);if(j<s->nr-1)printf(",");}
            printf(")\n");
        }
        printf("Sequences state are ");
        for(int i=0;i<s->np;i++){printf("P%d",s->seq[i]+1);if(i<s->np-1)printf(",");}
        printf("\n**ALL process run to completion = SAFE STATE\n");
    } else {
        printf("\n**UNSAFE STATE - System may get deadlock!\n");
        printf("Not all processes can run to completion.\n");
    }
}

void run_lab6(void) {
    L6_Sys sys;
    memset(&sys,0,sizeof(sys));
    /* flush any leftover newline */
    int c; while((c=getchar())!='\n' && c!=EOF);
    l6_input(&sys);
    l6_calcNeed(&sys);
    bool safe = l6_findSafe(&sys);
    l6_display(&sys, safe);
    /* flush stdin */
    while((c=getchar())!='\n' && c!=EOF);
}
