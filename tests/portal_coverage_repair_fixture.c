/* Exercise the production decision at the end of a real funding pass. */
#include <assert.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include "../source/r3/portal_coverage.h"
typedef uintptr_t U;
typedef struct {unsigned rid,stage;} Record;
typedef Record *Rec;
typedef struct {int unused;} R2School;
typedef struct {int week;} R2Pass;
typedef struct {uint64_t working[3];int unverified,cpu_primary;} R2Offers;
typedef struct {int stars,pursuit_percent[138];} Market29PortalRecruit;
static Market29PortalRecruit m;
static int mode=1,faulted,calls,cover,prior;
static unsigned row(Rec r){return r->rid;}
static unsigned scalar(Rec r,int a,int b){(void)a;(void)b;return r->stage;}
static uintptr_t q(uintptr_t v){return v;}
static Market29PortalRecruit *market29_portal_find(U t,unsigned r){(void)t;(void)r;return &m;}
static int market29_has(const uint64_t *bits,unsigned t){return !!(bits[t>>6]&(1ull<<(t&63)));}
static int market30_count(const uint64_t *bits){int n=0;for(unsigned t=0;t<138;t++)n+=market29_has(bits,t);return n;}
static void r2_repair_closed(Rec r,R2School *s,U e,const R2Pass *p,int portal,R2Offers *o,unsigned st,int from,int coverage) {
 (void)r;(void)s;(void)e;(void)p;(void)portal;(void)o;(void)st;calls++;cover=coverage;prior=from;
}
#include "repair_one.inc"
static void check(int stars,int wk,int portal,unsigned working,int primary,int uncertain,unsigned stage,int expected) {
 m.stars=stars;R2Pass p={wk};R2Offers o={{working,0,0},uncertain,primary};Record r={44,stage};
 calls=0;cover=-1;prior=-1;r2_repair_one(&r,0,1,&p,portal,&o);
 assert(expected<0?!calls:(calls==1 && cover==expected));
}
int main(void){
 m.pursuit_percent[1]=80;m.pursuit_percent[2]=85;
 check(3,5,1,0,0,0,0,1);
 check(3,6,1,2,0,0,2,1); /* a human or conditional offer */
 check(4,6,1,6,0,0,3,1); /* two backups still leave no CPU primary */
 check(3,5,1,2,1,0,2,-1);
 check(3,5,1,6,1,0,2,-1);
 check(3,6,1,2,0,1,2,-1);check(3,5,1,0,0,0,5,-1);
 check(3,4,1,2,0,0,2,-1);check(2,5,1,6,0,0,2,-1);
 check(4,6,0,2,0,0,2,-1);check(4,6,0,0,0,0,2,0);
 puts("PASS conditional or human-only bids reopen CPU search, valid CPU primary/uncertain reads/hard commits are respected, HS and three-star recovery retained");
}
