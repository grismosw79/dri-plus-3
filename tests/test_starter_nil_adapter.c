/* Offline records for the production end-of-season callback. */
#include <assert.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uintptr_t U;
typedef void *Rec;
typedef int LONG;
typedef unsigned DWORD;
typedef int SRWLOCK;
#define DRI_STARTER_NIL 1
#define T36_MAX_PLAYERS 32768
#define HEAP_ZERO_MEMORY 1
typedef struct Record {
    U pad[2],table;
    int id,n,pos,year,ovr,owner,pay,price,base,clock;
    struct Record *members[30];
} Record;
static Record school,finance,franchise,season,chart,human,roster,signees,lists[35],kids[8];
static void *GetProcessHeap(void){return 0;}
static void *HeapAlloc(void *h,int f,size_t n){(void)h;(void)f;return calloc(1,n);}
static void HeapFree(void *h,int f,void *p){(void)h;(void)f;free(p);}
static DWORD GetCurrentThreadId(void){return 19;}
static LONG InterlockedCompareExchange(volatile LONG *p,LONG v,LONG c){int old=*p;if(old==c)*p=v;return old;}
static LONG InterlockedExchange(volatile LONG *p,LONG v){int old=*p;*p=v;return old;}
static void AcquireSRWLockExclusive(SRWLOCK *p){assert(!*p);*p=1;}
static void ReleaseSRWLockExclusive(SRWLOCK *p){assert(*p);*p=0;}
static int mode=1,faulted,user,closed,broken,inject_failure,nested,again,applied,skipped,rolled,quotes,charges,original,repeat_rows;
static int m[6],original_pay[]={0,100,160,200,20,50};
static const int teamfields[]={170,217,225,227,238,286};
static const int prior_pay[]={125,75,90,60,10,50},fixed[]={270,100,90,0,20,50};
static U q(U address){U u;memcpy(&u,(void*)address,sizeof(u));return u;}
static unsigned row(Rec p){return ((Record*)p)->id;}
static int portal_same_record(Rec a,Rec b){return a==b;}
static void release(Rec p){(void)p;}
static Rec reference(Rec p,int field){
    if(p==&school&&field==407)return user?&human:0;
    if(p==&school&&field==63)return &chart;
    if(p==&franchise&&field==44)return &season;
    abort();
}
static Rec context_ref(U p,int field){
    assert(p==(U)&finance);
    if(field==9)return &season;
    assert(field==1);return &franchise;
}
static Rec array_field(Rec p,int field){
    if(p==&school){if(field==33)return &signees;assert(field==239);return &roster;}
    assert(p==&chart&&field>=0&&field<35);return lists+field;
}
static U array_count(Rec a){return ((Record*)a)->n;}
static Rec array_at(Rec a,U i){Record *r=a;assert(i<(U)r->n);return r->members[i];}
static unsigned scalar(Rec r,int f,int method){
    (void)method;
    if(r==&school){if(f==383)return 66;for(int i=0;i<6;i++)if(f==teamfields[i])return m[i];abort();}
    if(r==&season){assert(f==2);return season.clock;}
    Record *p=r;
    switch(f){case 3:return p->pos;case 191:return p->ovr;case 139:return p->pay;case 261:return p->owner;case 126:return p->base;default:abort();}
}
static void log_line(const char *fmt,...){
    char line[450];va_list ap;va_start(ap,fmt);vsnprintf(line,sizeof(line),fmt,ap);va_end(ap);
    if(!strncmp(line,"STN_TEAM,",9)){applied++;if(strstr(line,"repeat=1"))repeat_rows++;}
    if(!strncmp(line,"STN_SKIPPED,",12))skipped++;
    if(!strncmp(line,"STN_ROLLBACK,",13)){rolled++;assert(strstr(line,"verified=1"));}
}
static int t36_year(Rec p){return ((Record*)p)->year;}
static int t36_config(Rec t,int *ideal,int *starter,int *useful,int minimum){
    assert(t==&school&&!minimum);memset(ideal,0,22*sizeof(int));memset(starter,0,22*sizeof(int));memset(useful,0,22*sizeof(int));
    starter[5]=starter[6]=starter[16]=starter[0]=1;return !broken;
}
static int t36_pay_quote(U f,Rec *p,Rec *t){
    assert(f==(U)&finance&&*t==&school);quotes++;return ((Record*)*p)->price;
}
int Rm18PayRosterNIL(U f,Rec p,Rec t,int target,unsigned char notify){
    Record *x=p;int delta=target-x->pay;assert(f==(U)&finance&&t==&school&&!notify&&x->year<5&&target>=0&&m[3]>=delta);
    x->pay=target;m[0]+=delta;m[3]-=delta;charges++;
    if(inject_failure&&charges==2){inject_failure=0;return 0;}
    return 1;
}
static void portal_fault(const char *s){(void)s;closed=1;}
static U fake_original(U,Rec *);
#include "eos_adapter.inc"
static U fake_original(U f,Rec *team){
    assert(f==(U)&finance&&*team==&school);original++;
    if(nested==1){nested=2;t36_retention_pay(f,team);}
    for(int i=0;i<6;i++){
        int newpay=original_pay[i];if(again&&i==4)newpay=0;
        int d=newpay-kids[i].pay;kids[i].pay=newpay;m[0]+=d;m[3]-=d;
    }
    return 731;
}
static void setup(void){
    const int positions[]={16,5,6,16,16,0,16},ovrs[]={92,93,85,82,60,99,84};
    const int prices[]={270,100,160,200,20,50,0};
    nil_last[66]=(NilLast){0};memset(t36_eos_pay,0,sizeof(t36_eos_pay));
    memset(m,0,sizeof(m));m[1]=3000;m[3]=1500;season.clock=2031;
    school.table=2;franchise.table=3;roster.n=6;signees.n=1;signees.members[0]=kids+6;
    for(int i=0;i<7;i++){
        kids[i]=(Record){.table=1,.id=150+i,.pos=positions[i],.ovr=ovrs[i],.owner=66,.year=i==5?5:2,.price=prices[i],.pay=i<6?prior_pay[i]:0};
        if(i<6){roster.members[i]=kids+i;m[0]+=kids[i].pay;}
    }
    lists[16].n=3;lists[16].members[0]=kids;lists[16].members[1]=kids+3;lists[16].members[2]=kids+4;
    original=charges=quotes=applied=skipped=rolled=closed=repeat_rows=user=broken=nested=again=inject_failure=faulted=0;
}
static void run(void){Rec team=&school;assert(t36_retention_pay((U)&finance,&team)==731);}
static void check(const int *p){int sum=0;for(int i=0;i<6;i++){assert(kids[i].pay==p[i]);sum+=p[i];}assert(m[0]==sum&&m[3]+sum==1910&&!closed);}
int main(void){
    setup();run();check(fixed);assert(applied==1&&quotes==1&&original==1&&t36_eos_pay[150].before==125&&t36_eos_pay[150].after==270);
    again=1;run();check(fixed);assert(repeat_rows==1&&applied==2&&original==2&&quotes==3&&t36_eos_pay[150].before==125);
    setup();user=1;run();check(original_pay);assert(original==1&&!quotes&&!charges&&!applied);
    setup();broken=1;run();check(original_pay);assert(original==1&&skipped==1&&!charges);
    setup();inject_failure=1;run();check(original_pay);assert(original==1&&rolled==1&&!applied);
    setup();nested=1;run();check(original_pay);assert(original==2&&skipped==1&&!charges);
    puts("Production EOS adapter passed CPU settlement, exact repeat after a changed native pass, user exclusion, unsupported inputs, rollback after a partial payment, and nested calls.");
}
