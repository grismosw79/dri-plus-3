/* The portable fixture replaces only the game's typed record and finance services.
   Collection, owner order, receipt lookup, settlement, readback and rollback use
   the shipped C code. Real Test F destination/price inputs are kept in the fixture. */
#include <assert.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uintptr_t U;
typedef struct Record *Rec;
struct Record {
    unsigned char padding[16];
    U table;
    unsigned row, fields[384];
    Rec player, recruit, season, board, list, commits, teams;
    Rec *entries;
    unsigned count, capacity;
};
_Static_assert(offsetof(struct Record,table)==16, "record identity layout");
enum { SO_TEAMS=138, SO_SIGNED=6, SO_SPEND=225, SO_CASH=227, SO_BID=2,
       MAX_BOARD=128, PORTAL_SIGN_SLOTS=16384, PORTAL_CLEANUP_SLOTS=16384 };
typedef struct { U table; uint32_t rid; int owner,stage,used; } PortalCleanupOwner;
typedef struct { Rec team; unsigned board_points,refund,spent,cash; int approved,started; } SignedOfferSchool;

static Rec franchise, school[SO_TEAMS], break_record;
static int break_field, touches, reserve_by_team[SO_TEAMS], debit, credit;
static unsigned next_row;
static U q(U address) { return *(U *)address; }
static unsigned row(Rec r) { return r->row; }
static unsigned scalar(Rec r, int field, int type) {
    (void)type; assert(r && field>=0 && field<384); return r->fields[field];
}
static Rec reference(Rec r, int field) {
    assert(r);
    if (field==5) return r->player;
    if (field==10) return r->recruit;
    assert(field==44); return r->season;
}
static Rec array_field(Rec r, int field) {
    if (field==13) return r->list;
    if (field==33) return r->commits;
    assert(field==45); return r->teams;
}
static void release(Rec r) { (void)r; }
static U array_count(Rec r) { return r->count; }
static Rec array_at(Rec r, U i) { assert(i<r->count); return r->entries[i]; }
static Rec context_ref(U eval, int i) { assert(eval && i==6); return franchise; }
static Rec board_array(Rec r) { return r->board; }
static Rec portal_team_by_id(U eval, unsigned tid) { assert(eval && tid<SO_TEAMS); return school[tid]; }
static int portal_same_record(Rec a, Rec b) { return a && b && a->table==b->table && a->row==b->row; }
static int transfer_recruit(Rec r) { return r && r->fields[2]>=4 && r->fields[2]<=7; }
static int portal_recovery_scalar(Rec r, int field, unsigned value) {
    if (r==break_record && field==break_field) { break_record=NULL; return 0; }
    r->fields[field]=value; return 1;
}
static void log_line(const char *format, ...) { (void)format; }
static U t36_finance_for_manager(U manager) { return manager; }
static int t36_recruit_reserve(U finance, Rec team) {
    assert(finance); return reserve_by_team[team->fields[383]];
}
static void wallet_move(Rec team, int delta) {
    int before=(int)team->fields[SO_SPEND], after=before+delta;
    int reserve=t36_recruit_reserve(1,team);
    int draw=(after>reserve ? after-reserve : 0)-(before>reserve ? before-reserve : 0);
    team->fields[SO_SPEND]=(unsigned)after;
    team->fields[SO_CASH]=(unsigned)((int32_t)team->fields[SO_CASH]-draw);
}
static int t36_take_recruit_funds(U finance, Rec team, int amount) {
    assert(finance && amount>0); ++touches; debit+=amount; wallet_move(team,amount); return 1;
}
static void t36_return_recruit_funds(U finance, Rec team, int amount) {
    assert(finance && amount>0); ++touches; credit+=amount; wallet_move(team,-amount);
}
#define __declspec(x)
#define __try if (1)
#define __except(x) else
#include "winning_dependencies.inc"
#include "winning_nil.inc"

static Rec record(U table) {
    Rec r=calloc(1,sizeof(*r)); assert(r); r->table=table; r->row=++next_row; return r;
}
static Rec list(void) { return record(16); }
static void add(Rec a, Rec value) {
    if (a->count==a->capacity) {
        a->capacity=2*a->capacity+4;
        a->entries=realloc(a->entries,sizeof(*a->entries)*a->capacity); assert(a->entries);
    }
    a->entries[a->count++]=value;
}
static void world(void) {
    winner_nil_end(); franchise=record(32); franchise->season=record(48); franchise->teams=list();
    franchise->fields[28]=2; franchise->season->fields[2]=2026;
    for (unsigned t=0; t<SO_TEAMS; t++) {
        Rec s=school[t]=record(64); s->fields[383]=t; s->board=list(); s->commits=list();
        s->fields[SO_CASH]=1000; reserve_by_team[t]=0; add(franchise->teams,s);
    }
}
static Rec target(Rec team, Rec recruit, unsigned amount, unsigned ask, unsigned earned) {
    Rec t=record(80); t->recruit=recruit; t->fields[SO_BID]=amount; t->fields[4]=ask;
    t->fields[8]=earned; t->fields[12]=3; add(team->board,t);
    team->fields[SO_SPEND]+=amount; return t;
}
static Rec interest(unsigned school_id, unsigned points) {
    Rec i=record(96); i->fields[0]=school_id; i->fields[1]=points; return i;
}
static Rec prospect(unsigned rid, unsigned pid) {
    Rec r=record(112); r->row=rid; r->fields[2]=7; r->player=record(128);
    r->player->fields[228]=pid; r->list=list(); return r;
}
static void sign(Rec r, unsigned tid) { r->fields[9]=SO_SIGNED; add(school[tid]->commits,r->player); }

static void boundaries(void) {
    WinningNilWallet w;
    assert(winning_nil_wallet(60,100,50,60,40,1,&w) && w.change==40 && w.cash_after==60);
    assert(winning_nil_wallet(80,50,90,60,40,1,&w) && w.change==20 && w.cash_after==40);
    assert(winning_nil_wallet(100,0,0,60,40,1,&w) && w.change==0 && w.cash_after==0);
    assert(winning_nil_wallet(100,20,60,100,-30,1,&w) && w.change==-30 && w.cash_after==50);
    assert(!winning_nil_wallet(72,10,0,60,40,1,&w));
    assert(!winning_nil_wallet(80,100,0,60,40,0,&w));
    assert(!winning_nil_wallet(110,100,0,60,40,1,&w));
    assert(!winning_nil_wallet(59,100,0,60,40,1,&w));
    assert(!winning_nil_wallet(20000,30000,0,20000,1,1,&w));
    assert(winning_nil_wallet(30,-5,90,30,40,1,&w) && w.cash_after==-5);
}
static void exceptions(void) {
    world(); unsigned tid=68, rival=2;
    Rec r=prospect(3175,29131), s=school[tid];
    for (unsigned i=0; i<50; ++i) target(s,prospect(9000+i,12000+i),0,0,0);
    Rec t=target(s,r,50,70,289); /* Accepted native signing on a full user board. */
    Rec loser=target(school[rival],r,90,85,314);
    add(r->list,interest(rival,314)); add(r->list,interest(tid,289)); add(r->list,interest(49,126));
    Rec amateur=prospect(4012,1243); amateur->fields[2]=1;
    assert(winner_nil_begin(1)); assert(winner_nil_capture(franchise,amateur,amateur->player,s));
    assert(!winner_nil_slot(amateur,0));
    Rec no_offer=prospect(4013,1244); assert(winner_nil_capture(franchise,no_offer,no_offer->player,s));
    assert(!winner_nil_slot(no_offer,0));
    assert(winner_nil_capture(franchise,r,r->player,s));
    t->fields[SO_BID]=0; assert(winner_nil_capture(franchise,r,r->player,s)); t->fields[SO_BID]=50;
    assert(winner_nil->captures==1 && winner_nil_slot(r,0)->bid==50 && winner_nil->incomplete==1);
    assert(!winner_nil_prepare(t,tid,1)); sign(r,tid);
    break_record=array_at(r->list,1); break_field=0;
    assert(!winner_nil_prepare(t,tid,1) && signed_offer_leader(r)==(int)rival);
    assert(array_at(r->list,0)->fields[1]==314 && array_at(r->list,1)->fields[0]==tid);
    Rec wrapper=record(80); wrapper->recruit=r; wrapper->fields[SO_BID]=999;
    assert(!winner_nil_prepare(wrapper,rival,1) && winner_nil_prepare(wrapper,tid,1));
    assert(signed_offer_leader(r)==(int)tid && array_at(r->list,0)->fields[1]==289);
    /* Emulate the game's losing-bid cleanup with the owner's signed interest now visible. */
    if (signed_offer_leader(r)!=(int)rival && loser->fields[SO_BID]) {
        t36_return_recruit_funds(1,school[rival],(int)loser->fields[SO_BID]); loser->fields[SO_BID]=0;
    }
    assert(!loser->fields[SO_BID] && !school[rival]->fields[SO_SPEND]);
    t->fields[SO_BID]=0; wallet_move(s,-50); int cash=(int)s->fields[SO_CASH];
    break_record=r->player; break_field=139;
    assert(!winner_nil_finish(franchise,1));
    assert(!s->fields[SO_SPEND] && (int)s->fields[SO_CASH]==cash && !t->fields[SO_BID] && !r->player->fields[139]);
    s->fields[SO_CASH]=5;
    assert(!winner_nil_finish(franchise,1) && !t->fields[SO_BID] && !s->fields[SO_SPEND]);
    s->fields[SO_CASH]=cash; s->commits->count=0; add(school[13]->commits,r->player);
    assert(!winner_nil_finish(franchise,1)); school[13]->commits->count=0; add(s->commits,r->player);
    r->player->fields[228]++; assert(!winner_nil_finish(franchise,1)); r->player->fields[228]--;
    ++franchise->season->fields[2]; assert(!winner_nil_finish(franchise,1)); --franchise->season->fields[2];
    assert(winner_nil_finish(franchise,1)); assert(t->fields[SO_BID]==50 && r->player->fields[139]==50);
    assert(s->fields[SO_SPEND]==50 && s->fields[SO_CASH]==1000 && school[rival]->fields[SO_CASH]==1090);
    int calls=touches; assert(winner_nil_finish(franchise,1) && calls==touches);
    winner_nil_end(); assert(winner_nil_finish(franchise,1) && calls==touches);
    /* A later save/session cannot inherit a matching player row's old agreement. */
    assert(winner_nil_begin(1) && !winner_nil_slot(r,0)); winner_nil_end();
    puts("PASS: discount, no scholarship, HS, repeat callback, alternate queue wrapper, rival refund, reserve/cash limits, ownership/identity, failed-write rollback, session isolation and idempotence");
}
static void zero_price(void) {
    world();
    Rec r=prospect(5000,6000), s=school[20], t=target(s,r,0,85,200);
    add(r->list,interest(20,200)); reserve_by_team[20]=40;
    assert(winner_nil_begin(1) && winner_nil_capture(franchise,r,r->player,s));
    sign(r,20); assert(winner_nil_prepare(t,20,1));
    /* A real zero won. Exercise rollback of an unagreed native figure too. */
    t->fields[SO_BID]=85; r->player->fields[139]=85; wallet_move(s,85);
    assert(s->fields[SO_CASH]==955);
    int returned=credit; assert(winner_nil_finish(franchise,1));
    assert(!t->fields[SO_BID] && !r->player->fields[139] && credit-returned==85);
    assert(!s->fields[SO_SPEND] && s->fields[SO_CASH]==1000);
    int calls=touches; assert(winner_nil_finish(franchise,1) && calls==touches);
    winner_nil_end();
    puts("PASS: a true zero with an 85-point ask clears a wrong charge, including its reserve-funded share, exactly once");
}
typedef struct {
    Rec recruit, target;
    unsigned tid, price, paid, ask, earned, rank, count, ids[SO_TEAMS], points[SO_TEAMS];
} Case;
static void full_replay(void) {
    world(); unsigned teams=0, rows=0;
    assert(scanf("%u %u",&teams,&rows)==2 && teams==SO_TEAMS && rows==1690);
    unsigned saved_spent[SO_TEAMS], saved_paid[SO_TEAMS]={0}, opening[SO_TEAMS], cash[SO_TEAMS];
    Case *cases=calloc(rows,sizeof(*cases)); assert(cases);
    for (unsigned t=0; t<teams; t++) {
        unsigned id; assert(scanf("%u %u %u",&id,&saved_spent[t],&cash[t])==3 && id==t);
        school[t]->fields[SO_CASH]=cash[t];
    }
    unsigned first=0, later=0, unlisted=0, greer=0, genuine_zero=0;
    for (unsigned i=0; i<rows; i++) {
        Case *c=&cases[i]; unsigned rid,pid;
        assert(scanf("%u %u %u %u %u %u %u",&rid,&pid,&c->tid,&c->paid,&c->ask,&c->earned,&c->count)==7);
        assert(c->tid<teams && c->count && c->count<=SO_TEAMS);
        Rec r=c->recruit=prospect(rid,pid);
        for (unsigned j=0; j<c->count; j++) {
            assert(scanf("%u %u",&c->ids[j],&c->points[j])==2);
            add(r->list,interest(c->ids[j],c->points[j]));
            if (c->ids[j]==c->tid) c->rank=j+1;
        }
        c->price=c->paid; saved_paid[c->tid]+=c->paid;
        if (c->rank==1) { ++first; genuine_zero+=!c->price; }
        else {
            unsigned k=later++; unlisted+=!c->rank; assert(!c->paid);
            /* The .17 save lost these exact winning bids. Inject known acceptance
               amounts for the handoff test, never present them as historical prices. */
            c->price=k%3==0 ? c->ask : k%3==1 ? c->ask/2 : 0;
            if (rid==3175) { assert(pid==29131 && c->tid==68 && c->rank==2 && c->ask==70); c->price=50; ++greer; }
        }
        assert(c->price<=1023);
        c->target=target(school[c->tid],r,c->price,c->ask,c->earned);
    }
    assert(first==1571 && later==119 && unlisted==3 && greer==1 && genuine_zero==89);
    for (unsigned t=0; t<teams; t++) {
        assert(saved_spent[t]>=saved_paid[t]); unsigned other=saved_spent[t]-saved_paid[t];
        while (other) {
            unsigned amount=other>1023 ? 1023 : other;
            Rec hs=prospect(20001+next_row,30000+next_row); hs->fields[2]=0;
            target(school[t],hs,amount,amount,100); other-=amount;
        }
        opening[t]=school[t]->fields[SO_SPEND]; reserve_by_team[t]=(t%3==0) ? (int)opening[t]-10 : 0;
        if (reserve_by_team[t]<0) reserve_by_team[t]=0;
    }
    assert(winner_nil_begin(1));
    for (unsigned i=0; i<rows; i++) {
        Case *c=&cases[i]; Rec r=c->recruit;
        assert(winner_nil_capture(franchise,r,r->player,school[c->tid]));
        sign(r,c->tid); assert(winner_nil_prepare(c->target,c->tid,1));
        assert(signed_offer_leader(r)==(int)c->tid);
        unsigned earned=c->rank ? c->points[c->rank-1] : c->earned;
        assert(array_at(r->list,0)->fields[1]==earned);
        for (unsigned j=1; j<c->count; j++) {
            unsigned old=(!c->rank || j<c->rank) ? j-1 : j;
            assert(array_at(r->list,j)->fields[0]==c->ids[old] && array_at(r->list,j)->fields[1]==c->points[old]);
        }
    }
    assert(winner_nil->captures==rows && winner_nil->redirects==119);
    unsigned outstanding=0, held=0, full=0, part=0;
    for (unsigned i=0; i<rows; i++) {
        Case *c=&cases[i]; Rec s=school[c->tid];
        if (c->rank==1 || !c->price) { c->recruit->player->fields[139]=c->price; continue; }
        c->target->fields[SO_BID]=0;
        unsigned refund=0;
        switch (c->tid%3) {
            case 0: ++held; break;
            case 1: refund=c->price; ++full; break;
            default: refund=c->price/2; ++part; break;
        }
        wallet_move(s,-(int)refund); outstanding+=refund;
    }
    int prior_debit=debit, prior_credit=credit;
    assert(winner_nil_finish(franchise,1));
    assert(held && full && part && winner_nil->verified==rows && (unsigned)(debit-prior_debit)==outstanding && prior_credit==credit);
    for (unsigned i=0; i<rows; i++) {
        Case *c=&cases[i]; assert(c->recruit->player->fields[139]==c->price && c->target->fields[SO_BID]==c->price);
        assert(signed_offer_leader(c->recruit)==(int)c->tid);
    }
    for (unsigned t=0; t<teams; t++) {
        assert(school[t]->fields[SO_SPEND]==opening[t] && school[t]->fields[SO_CASH]==cash[t]);
    }
    int calls=touches; assert(winner_nil_finish(franchise,1) && calls==touches && !winner_nil->repairs);
    printf("PASS: %u Test F offer-backed placements across %u schools; %u first-choice, %u lower/unlisted (%u unlisted); all %u original first-choice zero bids preserved.\n",
           rows,teams,first,later,unlisted,genuine_zero);
    printf("PASS: previously unpriced cases used explicit test bids; retained=%u, fully released=%u, partly released=%u positive cases. Recaptured %u points once, all 138 wallets balanced, second pass charged zero.\n",held,full,part,outstanding);
    winner_nil_end(); free(cases);
}
int main(void) { boundaries(); exceptions(); zero_price(); full_replay(); return 0; }
