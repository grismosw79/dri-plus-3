#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../source/r3/starter_nil.h"

typedef struct {int pay[192],cash,total,start_cash,start_total,calls,fail_after,fail_before;} TestBank;
static int balance(void *ctx,int i){return ((TestBank *)ctx)->pay[i];}
static int pay(void *ctx,int i,int target){
    TestBank *b=ctx;int delta=target-b->pay[i];b->calls++;
    if(b->fail_before==b->calls)return 0;
    if(b->cash<delta||b->total+delta<0)return 0;
    b->pay[i]=target;b->cash-=delta;b->total+=delta;
    return b->fail_after!=b->calls;
}
static int audit(void *ctx,const NilPlayer *p,int count,int native){
    TestBank *b=ctx;int total=0;
    for(int i=0;i<count;i++){
        if(b->pay[i]!=(native?p[i].native:p[i].target))return 0;
        total+=b->pay[i];
    }
    return total==b->total&&total+b->cash==b->start_total+b->start_cash;
}
static int saved(void){
    int year,tid,n,add,cap,want;
    int schools=0,people=0,incoming=0,gained=0,zeroed=0,elite=0,priced=0;
    NilPlayer p[NIL_PEOPLE_MAX];
    while(scanf("%d %d %d %d %d %d",&year,&tid,&n,&add,&cap,&want)==6){
        assert(n+add<=NIL_PEOPLE_MAX);memset(p,0,sizeof(p));
        int slots[22],match[NIL_PEOPLE_MAX][5];
        TestBank b={.total=cap,.start_total=cap};NilAccount bank={&b,balance,pay,audit};
        for(int k=0;k<22;k++)assert(scanf("%d",slots+k)==1);
        for(int i=0;i<n+add;i++){
            NilPlayer *v=p+i;int *m=match[i];v->slot=i;v->incoming=i>=n;
            assert(scanf("%d %d %d %d %d %d %d %d %d %d %d %d %d %d",
                &v->id,&v->pos,&v->year,&v->ovr,&v->chart,&v->covered,&v->prior,&v->native,&v->quote,m,m+1,m+2,m+3,m+4)==14);
            if(i<n)b.pay[i]=v->native;
        }
        assert(nil_plan(p,n+add,n,slots,cap)==want);
        assert(nil_settle(bank,p,n,0));
        int once=b.calls;
        assert(nil_settle(bank,p,n,0)&&b.calls==once);
        for(int i=0;i<n;i++){
            NilPlayer *v=p+i;int *m=match[i];
            assert(v->target==m[0]&&v->starter==m[1]&&v->gap==m[2]&&v->review==m[3]);
            if(v->year==5)assert(v->native==v->target);
            if(v->starter&&v->native>0&&v->target==0){assert(v->prior==0);zeroed++;}
            if(v->starter&&v->native==0&&v->target>0)gained++;
            if(m[4]){priced++;elite+=v->target==v->quote;}
            if(year==2031&&tid==66&&v->id==7303)assert(v->target==270&&v->review==3&&v->slot==55);
        }
        assert(nil_settle(bank,p,n,1)&&b.cash==b.start_cash&&b.total==cap);
        if(once>1){
            for(int after=0;after<2;after++){
                b.fail_before=after?0:b.calls+(once+1)/2;b.fail_after=after?b.calls+(once+1)/2:0;
                assert(!nil_settle(bank,p,n,0));assert(nil_settle(bank,p,n,1));
                assert(b.total==cap&&audit(&b,p,n,1));
            }
        }
        schools++;people+=n;incoming+=add;
    }
    assert(schools==685&&people==61050&&gained==1262&&zeroed==170&&priced==60&&elite==48);
    printf("Verified %d CPU school-seasons, %d roster player-seasons, %d incoming signees. All projected roles, ties, offers and final payrolls matched. %d of %d elite asks funded. %d new paid starters and %d first-stipend starters at zero. Repeated settlement and rollback before and after a simulated failed charge passed.\n",schools,people,incoming,elite,priced,gained,zeroed);
    return 0;
}
int main(void){return saved();}
