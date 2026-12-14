#ifndef DRI_STARTER_NIL_H
#define DRI_STARTER_NIL_H
#include <stdlib.h>

enum { NIL_POSITIONS=22, NIL_ROSTER_MAX=192, NIL_PEOPLE_MAX=384, NIL_PAY_MAX=1023 };
typedef struct {
    int id, pos, year, ovr, slot, incoming, chart, covered;
    int prior, native, quote, target, starter, gap, review;
} NilPlayer;

static int nil_room(int pos) {
    static const int room[NIL_POSITIONS]={0,1,2,3,4,5,6,7,6,5,10,10,12,13,14,13,16,17,18,19,20,21};
    return room[pos];
}
static int nil_depth_order(const void *a,const void *b) {
    const NilPlayer *x=*(NilPlayer *const *)a,*y=*(NilPlayer *const *)b;
    int delta=nil_room(x->pos)-nil_room(y->pos);
    if(delta)return delta;
    if(x->ovr!=y->ovr)return y->ovr-x->ovr;
    if(x->incoming!=y->incoming)return x->incoming-y->incoming;
    if(x->chart!=y->chart)return x->chart-y->chart;
    return x->id-y->id;
}
static int nil_review_order(const void *a,const void *b) {
    const NilPlayer *x=*(NilPlayer *const *)a,*y=*(NilPlayer *const *)b;
    if(x->starter!=y->starter)return y->starter-x->starter;
    if(x->ovr!=y->ovr)return y->ovr-x->ovr;
    if(x->gap!=y->gap)return y->gap-x->gap;
    if(x->covered!=y->covered)return y->covered-x->covered;
    return x->slot-y->slot;
}
/* The native ledger is the school ceiling. Fifth-year and flat or reduced
   positive renewals are fixed. Native-funded returning starters keep their
   previous pay when an increase is too expensive. */
static int nil_plan(NilPlayer *p,int n,int roster,const int slots[NIL_POSITIONS],int ceiling) {
    NilPlayer *room[NIL_PEOPLE_MAX],*review[NIL_ROSTER_MAX];
    int places[NIL_POSITIONS]={0},nr=0,nv=0,total=0,left=ceiling;
    if(roster<1||roster>NIL_ROSTER_MAX||n<roster||n>NIL_PEOPLE_MAX||ceiling<0||ceiling>20000)return -1;
    for(int i=0;i<NIL_POSITIONS;i++) {
        if(slots[i]<0||slots[i]>11)return -1;
        places[nil_room(i)]+=slots[i];
    }
    for(int i=0;i<n;i++) {
        NilPlayer *v=p+i;
        if(v->pos<0||v->pos>=NIL_POSITIONS||v->ovr<0||v->ovr>99||v->id<0||v->id>=32768||
           v->incoming!=(i>=roster)||v->slot!=i||v->chart<0||v->chart>999)return -1;
        v->starter=0;v->gap=0;v->review=0;v->target=v->native;
        if(!v->incoming) {
            if(v->year<1||v->year>5||v->native<0||v->native>NIL_PAY_MAX||
               v->prior<0||v->prior>NIL_PAY_MAX)return -1;
            total+=v->native;
            if(v->year==5)continue;
            if(v->quote<0||v->quote>NIL_PAY_MAX||(v->native>0&&v->native!=v->quote))return -1;
            review[nv++]=v;
        }
        room[nr++]=v;
    }
    if(total!=ceiling)return -1;
    qsort(room,nr,sizeof(*room),nil_depth_order);
    for(int start=0;start<nr;) {
        int pos=nil_room(room[start]->pos),end=start+1;
        while(end<nr&&nil_room(room[end]->pos)==pos)end++;
        int cut=start+places[pos];
        for(int i=start;i<end;i++) {
            room[i]->starter=i<cut;
            room[i]->gap=cut>=end?100:room[i]->ovr-room[cut]->ovr;
        }
        start=end;
    }
    for(int i=0;i<roster;i++) {
        NilPlayer *v=p+i;
        if(v->year<5&&v->native>v->prior)v->target=v->starter?v->prior:0;
        left-=v->target;
    }
    if(left<0)return -1;
    qsort(review,nv,sizeof(*review),nil_review_order);
    for(int i=0;i<nv;i++) {
        NilPlayer *v=review[i];v->review=i+1;
        int cost=v->quote-v->target;
        if(cost>0&&cost<=left){v->target=v->quote;left-=cost;}
    }
    return ceiling-left;
}
/* Settle refunds before charges, including on restoration. Read the live
   amount for each attempt so a setter that failed after writing is recoverable. */
typedef struct {
    void *ctx;
    int (*get)(void *,int);
    int (*pay)(void *,int,int);
    int (*audit)(void *,const NilPlayer *,int,int);
} NilAccount;
static int nil_settle(NilAccount bank,const NilPlayer *p,int n,int restore) {
    for(int phase=0;phase<2;phase++)for(int i=0;i<n;i++) {
        int want=restore?p[i].native:p[i].target;
        int now=bank.get(bank.ctx,i);
        if(now<0||now>NIL_PAY_MAX)return 0;
        if((phase==0&&now>want)||(phase==1&&now<want))
            if(!bank.pay(bank.ctx,i,want))return 0;
    }
    return bank.audit(bank.ctx,p,n,restore);
}
#endif
