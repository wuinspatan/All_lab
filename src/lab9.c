/* lab9.c – Bank Management System (from Lab9) wrapped for Lab10
 * WSL/Linux compatible: uses termios.h for password masking
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <errno.h>
#include <termios.h>
#include <unistd.h>
#include "lab9.h"

/* ── Constants ─────────────────────────────────────────────────── */
#define L9_MAX_STR    64
#define L9_MAX_PHONE  16
#define L9_MAX_ACC    13
#define L9_DATA_DIR   "data/"
#define L9_F_USERS    "data/users.csv"
#define L9_F_ACCOUNTS "data/accounts.csv"
#define L9_F_TRANS    "data/transactions.csv"
#define L9_ADMIN_USER "admin"
#define L9_ADMIN_PASS "admin1234"

typedef enum { L9_ACC_SAVING=0, L9_ACC_FIXED=1 } L9_AccType;
typedef struct { int uid; char uname[L9_MAX_STR]; char pwd[L9_MAX_STR]; int active; } L9_User;
typedef struct { char accno[L9_MAX_ACC]; char fname[L9_MAX_STR]; char lname[L9_MAX_STR]; char phone[L9_MAX_PHONE]; L9_AccType type; double bal; int owner; int active; } L9_Account;
typedef enum { L9_TXN_DEP=0, L9_TXN_WD=1, L9_TXN_TR=2 } L9_TxnType;
typedef struct { long id; char accno[L9_MAX_ACC]; char ref[L9_MAX_ACC]; L9_TxnType type; double amt; double bal_after; time_t ts; } L9_Txn;

/* ── Utility ─────────────────────────────────────────────────── */
static void l9_scopy(char *d, const char *s, size_t n) { size_t l=strlen(s); if(l>=n)l=n-1; memcpy(d,s,l); d[l]='\0'; }
static void l9_clr(void) { fputs("\033[H\033[2J",stdout); fflush(stdout); }
static void l9_enter(void) { printf("\n  Press Enter to continue..."); while(getchar()!='\n'); }
static int l9_readint(const char *p) { int v; char b[32]; while(1){printf("%s",p);if(fgets(b,sizeof(b),stdin)){if(sscanf(b,"%d",&v)==1)return v;}printf("  [!] Please enter a valid number\n");} }
static void l9_readline(const char *p, char *b, int m) { printf("%s",p); if(fgets(b,m,stdin)){b[strcspn(b,"\n")]='\0';} }

static void l9_readpwd(char *buf, int maxlen) {
    struct termios oldt, newt;
    int idx = 0;
    int c;

    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= (tcflag_t)~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    while ((c = getchar()) != '\n' && c != EOF && idx < maxlen - 1) {
        if (c == 127 || c == '\b') {
            if (idx > 0) { idx--; printf("\b \b"); fflush(stdout); }
        } else {
            buf[idx++] = (char)c;
            printf("*");
            fflush(stdout);
        }
    }
    buf[idx] = '\0';
    printf("\n");
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
}

/* ── User I/O ────────────────────────────────────────────────── */
static int l9_uload(L9_User **arr) {
    FILE *fp=fopen(L9_F_USERS,"r"); if(!fp){*arr=NULL;return 0;}
    int cap=16; *arr=(L9_User*)malloc((size_t)cap*sizeof(L9_User)); if(!*arr){fclose(fp);return 0;}
    int cnt=0; char line[256];
    while(fgets(line,sizeof(line),fp)){
        if(line[0]=='#'||line[0]=='\n')continue;
        L9_User u; memset(&u,0,sizeof(u));
        if(sscanf(line,"%d,%63[^,],%63[^,],%d",&u.uid,u.uname,u.pwd,&u.active)!=4)continue;
        if(cnt>=cap){cap*=2;L9_User*t=(L9_User*)realloc(*arr,(size_t)cap*sizeof(L9_User));if(!t){free(*arr);*arr=NULL;fclose(fp);return 0;}*arr=t;}
        (*arr)[cnt++]=u;
    }
    fclose(fp); if(cnt==0){free(*arr);*arr=NULL;} return cnt;
}
static void l9_usave(L9_User *a, int c) {
    FILE *fp=fopen(L9_F_USERS,"w"); if(!fp){perror("users");return;}
    fprintf(fp,"# user_id,username,password,active\n");
    for(int i=0;i<c;i++)fprintf(fp,"%d,%s,%s,%d\n",a[i].uid,a[i].uname,a[i].pwd,a[i].active);
    fclose(fp);
}
static int l9_ufindname(L9_User *a, int c, const char *n) { for(int i=0;i<c;i++)if(a[i].active&&strcmp(a[i].uname,n)==0)return i; return -1; }
static int l9_ufindid(L9_User *a, int c, int id) { for(int i=0;i<c;i++)if(a[i].uid==id)return i; return -1; }
static int l9_unextid(L9_User *a, int c) { int m=0; for(int i=0;i<c;i++)if(a[i].uid>m)m=a[i].uid; return m+1; }
static void l9_utable(L9_User *a, int c) {
    printf("  %-8s %-32s\n","UserID","Username"); printf("  %-8s %-32s\n","------","--------");
    int s=0; for(int i=0;i<c;i++){if(!a[i].active)continue;printf("  %-8d %-32s\n",a[i].uid,a[i].uname);s++;} if(s==0)printf("  (no users)\n");
}
static void l9_uadd(void) {
    printf("\n-- Add User --\n"); char un[L9_MAX_STR],pw[L9_MAX_STR],pw2[L9_MAX_STR];
    l9_readline("  Username: ",un,L9_MAX_STR); if(strlen(un)==0){printf("  [!] Empty\n");l9_enter();return;}
    L9_User *a=NULL; int c=l9_uload(&a);
    if(l9_ufindname(a,c,un)>=0){printf("  [!] Exists\n");free(a);l9_enter();return;}
    printf("  Password: ");l9_readpwd(pw,L9_MAX_STR); printf("  Confirm : ");l9_readpwd(pw2,L9_MAX_STR);
    if(strcmp(pw,pw2)!=0){printf("  [!] Mismatch\n");free(a);l9_enter();return;}
    L9_User*na=(L9_User*)realloc(a,(size_t)(c+1)*sizeof(L9_User));if(!na){free(a);return;}a=na;
    L9_User*u=&a[c];memset(u,0,sizeof(L9_User));u->uid=l9_unextid(a,c);l9_scopy(u->uname,un,L9_MAX_STR);l9_scopy(u->pwd,pw,L9_MAX_STR);u->active=1;c++;
    int new_uid = u->uid;
    l9_usave(a,c);
    printf("  User '%s' (ID:%d) added\n",un,new_uid);
    free(a);
    l9_enter();
}
static void l9_udel(void) {
    printf("\n-- Delete User --\n"); L9_User*a=NULL;int c=l9_uload(&a);l9_utable(a,c);printf("\n");
    int uid=l9_readint("  User ID to delete: ");int idx=l9_ufindid(a,c,uid);
    if(idx<0||!a[idx].active){printf("  [!] Not found\n");free(a);l9_enter();return;}
    printf("  Confirm delete '%s'? (y/n): ",a[idx].uname);char ch=(char)getchar();while(getchar()!='\n');
    if(ch!='y'&&ch!='Y'){printf("  Cancelled\n");free(a);l9_enter();return;}
    a[idx].active=0;l9_usave(a,c);free(a);printf("  Deleted\n");l9_enter();
}
static void l9_uedit(void) {
    printf("\n-- Edit User --\n");L9_User*a=NULL;int c=l9_uload(&a);l9_utable(a,c);printf("\n");
    int uid=l9_readint("  User ID to edit: ");int idx=l9_ufindid(a,c,uid);
    if(idx<0||!a[idx].active){printf("  [!] Not found\n");free(a);l9_enter();return;}
    printf("  Current username: %s\n",a[idx].uname);char nn[L9_MAX_STR];
    l9_readline("  New username (Enter skip): ",nn,L9_MAX_STR);
    if(strlen(nn)>0){int d=l9_ufindname(a,c,nn);if(d>=0&&d!=idx){printf("  [!] Taken\n");free(a);l9_enter();return;}l9_scopy(a[idx].uname,nn,L9_MAX_STR);}
    printf("  Change password? (y/n): ");char ch=(char)getchar();while(getchar()!='\n');
    if(ch=='y'||ch=='Y'){char pw[L9_MAX_STR],pw2[L9_MAX_STR];printf("  New password: ");l9_readpwd(pw,L9_MAX_STR);printf("  Confirm: ");l9_readpwd(pw2,L9_MAX_STR);
    if(strcmp(pw,pw2)!=0){printf("  [!] Mismatch\n");free(a);l9_enter();return;}l9_scopy(a[idx].pwd,pw,L9_MAX_STR);}
    l9_usave(a,c);free(a);printf("  Updated\n");l9_enter();
}
static void l9_ulist(void) { printf("\n-- User List --\n");L9_User*a=NULL;int c=l9_uload(&a);l9_utable(a,c);int s=0;for(int i=0;i<c;i++)if(a[i].active)s++;printf("  Total: %d\n",s);free(a);l9_enter(); }

/* ── Account I/O ─────────────────────────────────────────────── */
static int l9_aload(L9_Account **arr) {
    FILE*fp=fopen(L9_F_ACCOUNTS,"r");if(!fp){*arr=NULL;return 0;}
    int cap=16;*arr=(L9_Account*)malloc((size_t)cap*sizeof(L9_Account));if(!*arr){fclose(fp);return 0;}
    int cnt=0;char line[512];
    while(fgets(line,sizeof(line),fp)){if(line[0]=='#'||line[0]=='\n')continue;L9_Account a;memset(&a,0,sizeof(a));int ti=0;
    if(sscanf(line,"%12[^,],%63[^,],%63[^,],%15[^,],%d,%lf,%d,%d",a.accno,a.fname,a.lname,a.phone,&ti,&a.bal,&a.owner,&a.active)!=8)continue;
    a.type=(L9_AccType)ti;if(cnt>=cap){cap*=2;L9_Account*t=(L9_Account*)realloc(*arr,(size_t)cap*sizeof(L9_Account));if(!t){free(*arr);*arr=NULL;fclose(fp);return 0;}*arr=t;}(*arr)[cnt++]=a;}
    fclose(fp);if(cnt==0){free(*arr);*arr=NULL;}return cnt;
}
static void l9_asave(L9_Account *a, int c) {
    FILE*fp=fopen(L9_F_ACCOUNTS,"w");if(!fp){perror("accounts");return;}
    fprintf(fp,"# account_number,first_name,last_name,phone,type,balance,owner_id,active\n");
    for(int i=0;i<c;i++)fprintf(fp,"%s,%s,%s,%s,%d,%.2f,%d,%d\n",a[i].accno,a[i].fname,a[i].lname,a[i].phone,(int)a[i].type,a[i].bal,a[i].owner,a[i].active);
    fclose(fp);
}
static int l9_afind(L9_Account *a, int c, const char *n) { for(int i=0;i<c;i++)if(a[i].active&&strcmp(a[i].accno,n)==0)return i; return -1; }
static void l9_agennum(char *buf) {
    L9_Account*a=NULL;int c=l9_aload(&a);int mx=0;
    for(int i=0;i<c;i++){int s=0;sscanf(a[i].accno+8,"%d",&s);if(s>mx)mx=s;}free(a);
    int sq=(mx+1)%1000;time_t t=time(NULL);struct tm*tm=localtime(&t);
    char tmp[32];snprintf(tmp,sizeof(tmp),"%04d%02d%02d%03d",tm->tm_year+1900,tm->tm_mon+1,tm->tm_mday,sq);
    l9_scopy(buf,tmp,L9_MAX_ACC);
}
static void l9_aprintmy(int oid) {
    L9_Account*a=NULL;int c=l9_aload(&a);
    printf("  %-13s %-14s %-14s %-8s %12s\n","Account No.","First Name","Last Name","Type","Balance");
    printf("  %-13s %-14s %-14s %-8s %12s\n","------------","-------------","-------------","-------","-----------");
    int s=0;for(int i=0;i<c;i++){if(!a[i].active)continue;if(oid>=0&&a[i].owner!=oid)continue;
    printf("  %-13s %-14s %-14s %-8s %12.2f\n",a[i].accno,a[i].fname,a[i].lname,a[i].type==L9_ACC_SAVING?"Saving":"Fixed",a[i].bal);s++;}
    if(s==0) printf("  (no accounts)\n");
    free(a);
}
static void l9_acreate(int oid) {
    printf("\n-- Open New Account --\n");L9_Account ac;memset(&ac,0,sizeof(ac));l9_agennum(ac.accno);
    printf("  Account number: %s\n",ac.accno);l9_readline("  First name : ",ac.fname,L9_MAX_STR);l9_readline("  Last name  : ",ac.lname,L9_MAX_STR);l9_readline("  Phone      : ",ac.phone,L9_MAX_PHONE);
    int t=l9_readint("  Type (1=Saving,2=Fixed): ");ac.type=(t==2)?L9_ACC_FIXED:L9_ACC_SAVING;
    printf("  Initial deposit: ");double amt=0;if(scanf("%lf",&amt)!=1)amt=0;while(getchar()!='\n');
    if(amt < 0){printf("  [!] Negative\n");l9_enter();return;}
    ac.bal=amt;ac.owner=oid;ac.active=1;
    L9_Account*a=NULL;int c=l9_aload(&a);L9_Account*na=(L9_Account*)realloc(a,(size_t)(c+1)*sizeof(L9_Account));if(!na){free(a);return;}a=na;a[c++]=ac;l9_asave(a,c);free(a);
    printf("  Account %s opened\n",ac.accno);l9_enter();
}
static void l9_adel(int oid) {
    printf("\n-- Close Account --\n");l9_aprintmy(oid);printf("\n");char an[L9_MAX_ACC];l9_readline("  Account to close: ",an,L9_MAX_ACC);
    L9_Account*a=NULL;int c=l9_aload(&a);int idx=l9_afind(a,c,an);
    if(idx<0){printf("  [!] Not found\n");free(a);l9_enter();return;}
    if(a[idx].owner!=oid){printf("  [!] Not yours\n");free(a);l9_enter();return;}
    printf("  Confirm? (y/n): ");char ch=(char)getchar();while(getchar()!='\n');
    if(ch!='y'&&ch!='Y'){printf("  Cancelled\n");free(a);l9_enter();return;}
    a[idx].active=0;l9_asave(a,c);free(a);printf("  Closed\n");l9_enter();
}
static void l9_aedit(int oid) {
    printf("\n-- Edit Account --\n");l9_aprintmy(oid);printf("\n");char an[L9_MAX_ACC];l9_readline("  Account to edit: ",an,L9_MAX_ACC);
    L9_Account*a=NULL;int c=l9_aload(&a);int idx=l9_afind(a,c,an);
    if(idx<0||a[idx].owner!=oid){printf("  [!] Not found\n");free(a);l9_enter();return;}
    char buf[L9_MAX_STR];printf("  Current first name: %s\n",a[idx].fname);l9_readline("  New (Enter skip): ",buf,L9_MAX_STR);if(strlen(buf)>0)l9_scopy(a[idx].fname,buf,L9_MAX_STR);
    printf("  Current last name: %s\n",a[idx].lname);l9_readline("  New (Enter skip): ",buf,L9_MAX_STR);if(strlen(buf)>0)l9_scopy(a[idx].lname,buf,L9_MAX_STR);
    printf("  Current phone: %s\n",a[idx].phone);l9_readline("  New (Enter skip): ",buf,L9_MAX_PHONE);if(strlen(buf)>0)l9_scopy(a[idx].phone,buf,L9_MAX_PHONE);
    l9_asave(a,c);free(a);printf("  Updated\n");l9_enter();
}
static void l9_asearch(void) {
    printf("\n-- Search Account --\n");char an[L9_MAX_ACC];l9_readline("  Account number: ",an,L9_MAX_ACC);
    L9_Account*a=NULL;int c=l9_aload(&a);int idx=l9_afind(a,c,an);
    if(idx<0)printf("  [!] Not found\n");
    else{printf("\n  Account: %s\n  Name: %s %s\n  Phone: %s\n  Type: %s\n  Balance: %.2f\n",a[idx].accno,a[idx].fname,a[idx].lname,a[idx].phone,a[idx].type==L9_ACC_SAVING?"Saving":"Fixed",a[idx].bal);}
    free(a);l9_enter();
}
static void l9_alist(int oid) { printf("\n-- %s --\n",(oid<0)?"All Accounts":"My Accounts");l9_aprintmy(oid);l9_enter(); }

/* ── Transaction I/O ─────────────────────────────────────────── */
static int l9_tload(L9_Txn **arr) {
    FILE*fp=fopen(L9_F_TRANS,"r");if(!fp){*arr=NULL;return 0;}
    int cap=32;*arr=(L9_Txn*)malloc((size_t)cap*sizeof(L9_Txn));if(!*arr){fclose(fp);return 0;}
    int cnt=0;char line[512];
    while(fgets(line,sizeof(line),fp)){if(line[0]=='#'||line[0]=='\n')continue;L9_Txn t;memset(&t,0,sizeof(t));int ti=0;char rb[L9_MAX_ACC]="";
    if(sscanf(line,"%ld,%12[^,],%12[^,],%d,%lf,%lf,%ld",&t.id,t.accno,rb,&ti,&t.amt,&t.bal_after,(long*)&t.ts)==7){if(strcmp(rb,"-")!=0)l9_scopy(t.ref,rb,L9_MAX_ACC);t.type=(L9_TxnType)ti;}else continue;
    if(cnt>=cap){cap*=2;L9_Txn*tmp=(L9_Txn*)realloc(*arr,(size_t)cap*sizeof(L9_Txn));if(!tmp){free(*arr);*arr=NULL;fclose(fp);return 0;}*arr=tmp;}(*arr)[cnt++]=t;}
    fclose(fp);if(cnt==0){free(*arr);*arr=NULL;}return cnt;
}
static void l9_tsave(L9_Txn *a, int c) {
    FILE*fp=fopen(L9_F_TRANS,"w");if(!fp){perror("trans");return;}
    fprintf(fp,"# txn_id,account_number,ref_account,type,amount,balance_after,timestamp\n");
    for(int i=0;i<c;i++){const char*r=(a[i].ref[0]!='\0')?a[i].ref:"-";fprintf(fp,"%ld,%s,%s,%d,%.2f,%.2f,%ld\n",a[i].id,a[i].accno,r,(int)a[i].type,a[i].amt,a[i].bal_after,(long)a[i].ts);}
    fclose(fp);
}
static void l9_trecord(const char *an, const char *ref, L9_TxnType ty, double amt, double ba) {
    L9_Txn*a=NULL;int c=l9_tload(&a);L9_Txn*na=(L9_Txn*)realloc(a,(size_t)(c+1)*sizeof(L9_Txn));if(!na){free(a);return;}a=na;
    L9_Txn*t=&a[c];memset(t,0,sizeof(L9_Txn));long mx=0;for(int i=0;i<c;i++)if(a[i].id>mx)mx=a[i].id;t->id=mx+1;
    l9_scopy(t->accno,an,L9_MAX_ACC);l9_scopy(t->ref,ref,L9_MAX_ACC);t->type=ty;t->amt=amt;t->bal_after=ba;t->ts=time(NULL);c++;
    l9_tsave(a,c);free(a);
}
static void l9_aprintcompact(int oid) {
    L9_Account*a=NULL;int c=l9_aload(&a);
    printf("  %-13s %-14s %-14s %12s\n","Account No.","First Name","Last Name","Balance");
    printf("  %-13s %-14s %-14s %12s\n","------------","-------------","-------------","-----------");
    int s=0;for(int i=0;i<c;i++){if(!a[i].active||a[i].owner!=oid)continue;printf("  %-13s %-14s %-14s %12.2f\n",a[i].accno,a[i].fname,a[i].lname,a[i].bal);s++;}
    if(s==0) printf("  (no accounts)\n");
    free(a);
}
static void l9_dep(int oid) {
    printf("\n-- Deposit --\n");l9_aprintcompact(oid);printf("\n");char an[L9_MAX_ACC];l9_readline("  Account: ",an,L9_MAX_ACC);
    L9_Account*a=NULL;int c=l9_aload(&a);int idx=l9_afind(a,c,an);
    if(idx<0||a[idx].owner!=oid){printf("  [!] Not found\n");free(a);l9_enter();return;}
    printf("  Balance: %.2f\n  Amount: ",a[idx].bal);double amt=0;if(scanf("%lf",&amt)!=1)amt=0;while(getchar()!='\n');
    if(amt<=0){printf("  [!] Invalid\n");free(a);l9_enter();return;}
    a[idx].bal+=amt;l9_asave(a,c);l9_trecord(an,"",L9_TXN_DEP,amt,a[idx].bal);
    printf("  Deposited %.2f | New: %.2f\n",amt,a[idx].bal);free(a);l9_enter();
}
static void l9_wd(int oid) {
    printf("\n-- Withdraw --\n");l9_aprintcompact(oid);printf("\n");char an[L9_MAX_ACC];l9_readline("  Account: ",an,L9_MAX_ACC);
    L9_Account*a=NULL;int c=l9_aload(&a);int idx=l9_afind(a,c,an);
    if(idx<0||a[idx].owner!=oid){printf("  [!] Not found\n");free(a);l9_enter();return;}
    printf("  Balance: %.2f\n  Amount: ",a[idx].bal);double amt=0;if(scanf("%lf",&amt)!=1)amt=0;while(getchar()!='\n');
    if(amt<=0){printf("  [!] Invalid\n");free(a);l9_enter();return;}
    if(amt>a[idx].bal){printf("  [!] Insufficient (%.2f)\n",a[idx].bal);free(a);l9_enter();return;}
    a[idx].bal-=amt;l9_asave(a,c);l9_trecord(an,"",L9_TXN_WD,amt,a[idx].bal);
    printf("  Withdrawn %.2f | New: %.2f\n",amt,a[idx].bal);free(a);l9_enter();
}
static void l9_transfer(int oid) {
    printf("\n-- Transfer --\n");l9_aprintcompact(oid);printf("\n");
    char fn[L9_MAX_ACC];l9_readline("  From account: ",fn,L9_MAX_ACC);
    L9_Account*a=NULL;int c=l9_aload(&a);int fi=l9_afind(a,c,fn);
    if(fi<0||a[fi].owner!=oid){printf("  [!] Not found\n");free(a);l9_enter();return;}
    printf("  Balance: %.2f\n",a[fi].bal);char tn[L9_MAX_ACC];l9_readline("  To account: ",tn,L9_MAX_ACC);
    if(strcmp(fn,tn)==0){printf("  [!] Same account\n");free(a);l9_enter();return;}
    int ti=l9_afind(a,c,tn);if(ti<0){printf("  [!] Dest not found\n");free(a);l9_enter();return;}
    printf("  Dest: %s %s\n  Amount: ",a[ti].fname,a[ti].lname);double amt=0;if(scanf("%lf",&amt)!=1)amt=0;while(getchar()!='\n');
    if(amt<=0||amt>a[fi].bal){printf("  [!] Invalid amount\n");free(a);l9_enter();return;}
    printf("  Confirm? (y/n): ");char ch=(char)getchar();while(getchar()!='\n');
    if(ch!='y'&&ch!='Y'){printf("  Cancelled\n");free(a);l9_enter();return;}
    a[fi].bal-=amt;a[ti].bal+=amt;l9_asave(a,c);
    l9_trecord(fn,tn,L9_TXN_TR,amt,a[fi].bal);l9_trecord(tn,fn,L9_TXN_TR,amt,a[ti].bal);
    printf("  Done. %s=%.2f %s=%.2f\n",fn,a[fi].bal,tn,a[ti].bal);free(a);l9_enter();
}
static void l9_history(int oid) {
    printf("\n-- Transaction History --\n");l9_aprintcompact(oid);printf("\n");char an[L9_MAX_ACC];l9_readline("  Account: ",an,L9_MAX_ACC);
    L9_Account*ac=NULL;int acnt=l9_aload(&ac);int ai=l9_afind(ac,acnt,an);
    if(ai<0||ac[ai].owner!=oid){printf("  [!] Not found\n");free(ac);l9_enter();return;}free(ac);
    L9_Txn*a=NULL;int c=l9_tload(&a);
    printf("\n  %-6s %-10s %12s %-13s %-22s\n","TxID","Type","Amount","Ref","Timestamp");
    printf("  %-6s %-10s %12s %-13s %-22s\n","-----","---------","-----------","------------","---------------------");
    int s=0;for(int i=0;i<c;i++){if(strcmp(a[i].accno,an)!=0)continue;char tb[32];struct tm*tm=localtime(&a[i].ts);strftime(tb,sizeof(tb),"%Y-%m-%d %H:%M:%S",tm);
    const char*ts;switch(a[i].type){case L9_TXN_DEP:ts="Deposit";break;case L9_TXN_WD:ts="Withdraw";break;case L9_TXN_TR:ts="Transfer";break;default:ts="Unknown";}
    const char*r=(a[i].ref[0]!='\0')?a[i].ref:"-";printf("  %-6ld %-10s %12.2f %-13s %-22s\n",a[i].id,ts,a[i].amt,r,tb);s++;}
    if(s==0) printf("  (no transactions)\n");
    printf("  Total: %d\n",s);
    free(a);
    l9_enter();
}

/* ── Auth ────────────────────────────────────────────────────── */
static int l9_admin_login(void) {
    char un[L9_MAX_STR],pw[L9_MAX_STR];int att=3;
    while(att--){printf("\n-- Admin Login --\n");l9_readline("  Username: ",un,L9_MAX_STR);printf("  Password: ");l9_readpwd(pw,L9_MAX_STR);
    if(strcmp(un,L9_ADMIN_USER)==0&&strcmp(pw,L9_ADMIN_PASS)==0){printf("  Login OK\n");l9_enter();return 1;}
    printf("  Invalid (%d left)\n",att);}printf("  Failed\n");l9_enter();return 0;
}
static int l9_user_login(L9_User *out) {
    char un[L9_MAX_STR],pw[L9_MAX_STR];int att=3;
    while(att--){printf("\n-- User Login --\n");l9_readline("  Username: ",un,L9_MAX_STR);printf("  Password: ");l9_readpwd(pw,L9_MAX_STR);
    L9_User*a=NULL;int c=l9_uload(&a);int idx=l9_ufindname(a,c,un);
    if(idx>=0&&a[idx].active&&strcmp(a[idx].pwd,pw)==0){*out=a[idx];free(a);printf("  Welcome, %s\n",out->uname);l9_enter();return 1;}
    free(a);printf("  Invalid (%d left)\n",att);}printf("  Failed\n");l9_enter();return 0;
}

/* ── Menus ───────────────────────────────────────────────────── */
static void l9_menu_admin(void) {
    int ch;while(1){l9_clr();printf("\n================================\n         ADMIN MENU\n================================\n\n");
    printf("  1. Add User\n  2. Delete User\n  3. Edit User\n  4. List Users\n  5. List All Accounts\n  0. Logout\n");
    ch=l9_readint("\n  Select: ");
    switch(ch){case 1:l9_uadd();break;case 2:l9_udel();break;case 3:l9_uedit();break;case 4:l9_ulist();break;case 5:l9_alist(-1);break;case 0:return;default:printf("  [!] Invalid\n");l9_enter();}}
}
static void l9_menu_user(L9_User *u) {
    int ch;while(1){l9_clr();printf("\n================================\n    USER MENU  [%s]\n================================\n\n",u->uname);
    printf("  1. Open Account\n  2. Close Account\n  3. Edit Account\n  4. Search Account\n  5. List My Accounts\n  6. Deposit\n  7. Withdraw\n  8. History\n  9. Transfer\n  0. Logout\n");
    ch=l9_readint("\n  Select: ");
    switch(ch){case 1:l9_acreate(u->uid);break;case 2:l9_adel(u->uid);break;case 3:l9_aedit(u->uid);break;case 4:l9_asearch();break;case 5:l9_alist(u->uid);break;
    case 6:l9_dep(u->uid);break;case 7:l9_wd(u->uid);break;case 8:l9_history(u->uid);break;case 9:l9_transfer(u->uid);break;case 0:return;default:printf("  [!] Invalid\n");l9_enter();}}
}

static void l9_ensure_data(void) {
    mkdir(L9_DATA_DIR, 0755);
    const char *fs[]={L9_F_USERS,L9_F_ACCOUNTS,L9_F_TRANS};
    for(int i=0;i<3;i++){FILE*fp=fopen(fs[i],"ab");if(fp)fclose(fp);}
}

void run_lab9(void) {
    l9_ensure_data();
    int ch;
    while(1){
        l9_clr();
        printf("\n================================\n    BANK MANAGEMENT SYSTEM\n================================\n\n");
        printf("  1. Admin Login\n  2. User Login\n  3. Back to Main Menu\n");
        ch=l9_readint("\n  Select: ");
        switch(ch){
            case 1:if(l9_admin_login())l9_menu_admin();break;
            case 2:{L9_User u;if(l9_user_login(&u))l9_menu_user(&u);break;}
            case 3:return;
            default:printf("  [!] Invalid\n");l9_enter();
        }
    }
}
