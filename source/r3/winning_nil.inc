/* Lives only inside the existing serialized NSD collector/publication call.
   Keys are value identities. No game record handle survives a callback. */
#include "winning_nil.h"
typedef struct {
    U recruit_table, player_table, target_table;
    uint32_t rid, player_row, target_row;
    unsigned pid, tid, bid;
    int prepared, verified;
} WinnerNilBid;

typedef struct {
    U franchise_table;
    unsigned franchise_row, league, year;
    int opening_balanced[SO_TEAMS], has_bid[SO_TEAMS];
    unsigned captures, redirects, verified, repairs, incomplete;
    WinnerNilBid bids[PORTAL_SIGN_SLOTS];
} WinnerNilSession;
static __declspec(thread) WinnerNilSession *winner_nil;

static void winner_nil_end(void) {
    free(winner_nil);
    winner_nil = NULL;
}

static int winner_nil_scope(Rec franchise) {
    if (!winner_nil || !franchise || winner_nil->franchise_table != q((U)franchise+0x10) ||
        winner_nil->franchise_row != row(franchise) || winner_nil->league != scalar(franchise,28,0x100)) return 0;
    Rec season = reference(franchise,44);
    int same = season && winner_nil->year == scalar(season,2,0x100);
    release(season);
    return same;
}

static WinnerNilBid *winner_nil_slot(Rec recruit, int create) {
    if (!winner_nil || !recruit) return NULL;
    U table = q((U)recruit+0x10);
    unsigned rid = row(recruit), index = portal_sign_hash(table,rid);
    for (unsigned n=0; n<PORTAL_SIGN_SLOTS; n++,index=(index+1)&(PORTAL_SIGN_SLOTS-1)) {
        WinnerNilBid *b = &winner_nil->bids[index];
        if (!b->recruit_table) return create ? b : NULL;
        if (b->recruit_table == table && b->rid == rid) return b;
    }
    return NULL;
}

static int winner_nil_begin(U eval) {
    winner_nil_end();
    Rec f = context_ref(eval,6), season = f ? reference(f,44) : 0;
    Rec teams = f ? array_field(f,45) : 0;
    int ok = season && teams && array_count(teams)==SO_TEAMS;
    if (ok) { winner_nil = calloc(1,sizeof(*winner_nil)); ok = winner_nil != NULL; }
    if (ok) {
        winner_nil->franchise_table=q((U)f+0x10); winner_nil->franchise_row=row(f);
        winner_nil->league=scalar(f,28,0x100); winner_nil->year=scalar(season,2,0x100);
    }
    for (unsigned t=0; ok && t<SO_TEAMS; ++t) {
        Rec team=array_at(teams,t), board=team ? board_array(team) : 0;
        U count=board ? array_count(board) : MAX_BOARD+1;
        int readable=team && scalar(team,383,0x100)==t && count<=MAX_BOARD;
        unsigned sum=0;
        for (U i=0; readable && i<count; ++i) {
            Rec target=array_at(board,i);
            unsigned amount=target ? scalar(target,SO_BID,0x100) : 0;
            readable=amount<=1023;
            sum+=amount; release(target);
        }
        if (readable) winner_nil->opening_balanced[t]=sum==scalar(team,SO_SPEND,0x100);
        release(board); release(team);
    }
    release(teams); release(season); release(f);
    if (!ok) winner_nil_end();
    return ok;
}

/* Called only at actual signing admission. Forecasts, rankings and weekly
   offers never create a payable claim. A reloaded hard commit supplies its
   current bid from its own live board at bulk signing. */
static int winner_nil_capture(Rec f, Rec recruit, Rec player, Rec team) {
    if (!winner_nil || !transfer_recruit(recruit)) return 1;
    if (!winner_nil_scope(f)) return 0;
    unsigned tid=scalar(team,383,0x100);
    Rec target=t36_target_bounded(team,recruit,MAX_BOARD);
    if (!target || scalar(target,12,0x108)<2 || scalar(target,12,0x108)>4) {
        log_line("WIN_NIL_NO_BID,rid=%u,school=%u",row(recruit),tid);
        ++winner_nil->incomplete;
        release(target);
        return 1; /* No paid scholarship can be inferred from an ask. */
    }
    unsigned bid=scalar(target,SO_BID,0x100);
    WinnerNilBid *b=winner_nil_slot(recruit,1);
    if (!b || bid>1023 || tid>=SO_TEAMS) { release(target); return 0; }
    if (b->recruit_table && b->tid==tid) {
        int same=b->player_table==q((U)player+0x10) && b->player_row==row(player) &&
                 b->pid==scalar(player,228,0x100) && b->target_table==q((U)target+0x10) &&
                 b->target_row==row(target);
        release(target);
        return same; /* A second callback must not reprice a funded acceptance. */
    }
    if (!b->recruit_table) ++winner_nil->captures;
    winner_nil->has_bid[tid]=1;
    *b=(WinnerNilBid){.recruit_table=q((U)recruit+0x10),.player_table=q((U)player+0x10),
        .target_table=q((U)target+0x10),.rid=row(recruit),.player_row=row(player),.target_row=row(target),
        .pid=scalar(player,228,0x100),.tid=tid,.bid=bid};
    log_line("WIN_NIL_ACCEPT,rid=%u,pid=%u,school=%u,bid=%u,ask=%u",
             b->rid,b->pid,tid,bid,scalar(target,4,0x100));
    release(target);
    return 1;
}

static int winner_nil_matches(const WinnerNilBid *b, Rec target, Rec player) {
    return player && b->player_table==q((U)player+0x10) && b->player_row==row(player) &&
           b->pid==scalar(player,228,0x100) && b->target_table==q((U)target+0x10) && b->target_row==row(target);
}

/* The native refund/protection test consults the first interest entry. Expose
   the agreed destination there only after the stage and .17 queue prove the
   signing. Move each school's own earned interest with its identity. */
static int winner_nil_publish_owner(Rec recruit, Rec target, WinnerNilBid *bid) {
    Rec list=array_field(recruit,13), entries[SO_TEAMS]={0};
    U n=list ? array_count(list) : 0;
    unsigned ids[SO_TEAMS], points[SO_TEAMS], seen[SO_TEAMS]={0}, changed=0;
    int found=-1, ok=0;
    if (!n || n>SO_TEAMS) goto done;
    entries[0]=array_at(list,0);
    if (!entries[0]) goto done;
    if (scalar(entries[0],0,0x100)==bid->tid) { ok=1; goto done; }
    for (unsigned i=0; i<n; ++i) {
        if (i) entries[i]=array_at(list,i);
        if (!entries[i]) goto done;
        ids[i]=scalar(entries[i],0,0x100); points[i]=scalar(entries[i],1,0x100);
        if (ids[i]>=SO_TEAMS || seen[ids[i]]++ || points[i]>65535) goto done;
        if (ids[i]==bid->tid) found=(int)i;
    }
    unsigned earned=found<0 ? scalar(target,8,0x100) : points[found];
    if (earned>65535) goto done;
    unsigned end=found<0 ? (unsigned)n-1 : (unsigned)found;
    __try {
        for (unsigned i=0; i<=end; ++i) {
            changed=i+1;
            if (!signed_offer_field(entries[i],0,i ? ids[i-1] : bid->tid) ||
                !signed_offer_field(entries[i],1,i ? points[i-1] : earned)) goto restore;
        }
        for (unsigned i=0; i<=end; ++i)
            if (scalar(entries[i],0,0x100)!=(i ? ids[i-1] : bid->tid) ||
                scalar(entries[i],1,0x100)!=(i ? points[i-1] : earned)) goto restore;
    } __except(fail_exception("winning_nil_owner_write",GetExceptionCode())) { goto restore; }
    ++winner_nil->redirects;
    log_line("WIN_NIL_OWNER,rid=%u,pid=%u,previous_first=%u,school=%u,old_rank=%d,bid=%u",
             bid->rid,bid->pid,ids[0],bid->tid,found+1,bid->bid);
    ok=1; goto done;
restore: {
    int restored=1;
    for (unsigned i=0; i<changed; ++i) {
        restored &= signed_offer_field(entries[i],0,ids[i]);
        restored &= signed_offer_field(entries[i],1,points[i]);
    }
    log_line("WIN_NIL_OWNER_FAILED,rid=%u,school=%u,restored=%d",bid->rid,bid->tid,restored);
}
done:
    for (U i=0; i<n && i<SO_TEAMS; ++i) release(entries[i]);
    release(list);
    return ok;
}

static int winner_nil_prepare(Rec target, unsigned tid, U eval) {
    Rec recruit=reference(target,10);
    WinnerNilBid *b=winner_nil_slot(recruit,0);
    int ok=1;
    if (b) {
        Rec player=reference(recruit,5), team=0, other=0;
        if (!winner_nil_matches(b,target,player)) {
            /* The native queue may retain another wrapper for this player.
               Its destination is established, but its price is not evidence. */
            team=portal_team_by_id(eval,tid);
            other=team ? t36_target_bounded(team,recruit,MAX_BOARD) : 0;
        }
        Rec live=other ? other : target;
        ok=b->tid==tid && winner_nil_matches(b,live,player) &&
           scalar(recruit,9,0x108)==SO_SIGNED && winner_nil_publish_owner(recruit,live,b);
        if (ok) b->prepared=1;
        release(other); release(team); release(player);
    }
    release(recruit);
    return ok;
}

typedef struct {
    WinnerNilBid *bid;
    Rec target, player;
    unsigned old_offer, old_pay;
} WinnerNilItem;

static int winner_nil_apply(Rec team, U finance, int reserve, WinningNilWallet wallet,
                            WinnerNilItem *items, unsigned n) {
    __try {
        if (wallet.change>0 && !t36_take_recruit_funds(finance,team,wallet.change)) return 0;
        if (wallet.change<0) t36_return_recruit_funds(finance,team,-wallet.change);
        for (unsigned i=0; i<n; ++i) {
            if (!signed_offer_field(items[i].target,SO_BID,items[i].bid->bid) ||
                !signed_offer_field(items[i].player,139,items[i].bid->bid)) return 0;
        }
        for (unsigned i=0; i<n; ++i) {
            if (scalar(items[i].target,SO_BID,0x100)!=items[i].bid->bid ||
                scalar(items[i].player,139,0x100)!=items[i].bid->bid) return 0;
        }
        return (int)scalar(team,SO_SPEND,0x100)==wallet.spent_after &&
               (int32_t)scalar(team,SO_CASH,0x100)==wallet.cash_after &&
               t36_recruit_reserve(finance,team)==reserve;
    } __except(fail_exception("winning_nil_contract_write",GetExceptionCode())) { return 0; }
}

/* Reconcile one school at a time, after publication and rival cleanup. A
   retained reservation restores only the offer. A released reservation uses
   the native recruiting wallet for exactly the outstanding difference. The
   normal enrollment step later moves the contract into roster NIL. */
static int winner_nil_school(SignedOfferSchool *school, unsigned tid, U finance, PortalCleanupOwner *owners) {
    Rec team=school->team, board=board_array(team);
    U count=board ? array_count(board) : MAX_BOARD+1;
    WinnerNilItem items[MAX_BOARD]={0};
    unsigned n=0, sum=0;
    int missing=0;
    int ok=count<=MAX_BOARD, dirty=0;
    for (U i=0; ok && i<count; ++i) {
        Rec target=array_at(board,i), recruit=target ? reference(target,10) : 0;
        unsigned amount=target ? scalar(target,SO_BID,0x100) : 0;
        ok=amount<=1023 && (recruit || !amount);
        if (ok) {
            sum+=amount;
            WinnerNilBid *b=winner_nil_slot(recruit,0);
            if (b && b->tid==tid && scalar(recruit,9,0x108)==SO_SIGNED) {
                Rec player=reference(recruit,5);
                PortalCleanupOwner *owner=player ? portal_cleanup_slot(owners,player,0) : 0;
                ok=winner_nil_matches(b,target,player) && owner && owner->owner==(int)tid && !b->verified;
                for (unsigned j=0; ok && j<n; ++j) ok=items[j].bid!=b;
                if (ok && !b->prepared) ok=winner_nil_publish_owner(recruit,target,b);
                if (ok) ok=signed_offer_leader(recruit)==(int)tid;
                if (!ok) log_line("WIN_NIL_IDENTITY,rid=%u,pid=%u,school=%u,published=%d",b->rid,b->pid,tid,
                                  owner ? owner->owner : -1);
                if (ok) {
                    unsigned pay=scalar(player,139,0x100);
                    ok=pay<=1023;
                    if (ok) {
                        items[n++]=(WinnerNilItem){b,target,player,amount,pay};
                        missing+=(int)b->bid-(int)amount;
                        dirty|=amount!=b->bid || pay!=b->bid;
                        target=player=0;
                    }
                }
                release(player);
            }
        }
        release(recruit); release(target);
    }
    release(board);
    int spent=(int)scalar(team,SO_SPEND,0x100), cash=(int32_t)scalar(team,SO_CASH,0x100);
    int reserve=0, started=0;
    WinningNilWallet wallet={0,spent,cash};
    if (ok && dirty) {
        reserve=finance ? t36_recruit_reserve(finance,team) : -1;
        ok=winning_nil_wallet(spent,cash,reserve,(int)sum,(int)missing,winner_nil->opening_balanced[tid],&wallet);
        if (ok) {
            started=1;
            ok=winner_nil_apply(team,finance,reserve,wallet,items,n);
        }
    }
    if (!ok) {
        int restored=1;
        if (started) {
            for (unsigned i=0; i<n; ++i) {
                restored &= signed_offer_field(items[i].target,SO_BID,items[i].old_offer);
                restored &= signed_offer_field(items[i].player,139,items[i].old_pay);
            }
            restored &= signed_offer_field(team,SO_SPEND,(unsigned)spent);
            restored &= signed_offer_field(team,SO_CASH,(unsigned)cash);
        }
        log_line("WIN_NIL_UNRECONCILED,school=%u,board=%u,spent=%d,cash=%d,missing=%d,reserve=%d,restored=%d",
                 tid,sum,spent,cash,missing,reserve,restored);
    } else {
        for (unsigned i=0; i<n; ++i) {
            WinnerNilItem *item=&items[i];
            item->bid->verified=1; ++winner_nil->verified;
            winner_nil->repairs+=item->old_offer!=item->bid->bid || item->old_pay!=item->bid->bid;
            log_line("WIN_NIL_SETTLED,rid=%u,pid=%u,school=%u,bid=%u,board_before=%u,pay_before=%u,board_after=%u,pay_after=%u",
                     item->bid->rid,item->bid->pid,tid,item->bid->bid,item->old_offer,item->old_pay,
                     scalar(item->target,SO_BID,0x100),scalar(item->player,139,0x100));
        }
        if (n) log_line("WIN_NIL_WALLET,school=%u,spent_before=%d,spent_after=%d,cash_before=%d,cash_after=%d,net_debit=%d,board_after=%d",
                        tid,spent,wallet.spent_after,cash,wallet.cash_after,wallet.change,(int)sum+missing);
    }
    for (unsigned i=0; i<n; ++i) { release(items[i].target); release(items[i].player); }
    return ok;
}

static int winner_nil_finish(Rec franchise, U manager) {
    if (!winner_nil) return 1;
    if (!winner_nil_scope(franchise)) return 0;
    Rec teams=array_field(franchise,45);
    SignedOfferSchool schools[SO_TEAMS]={0};
    PortalCleanupOwner *owners=calloc(PORTAL_CLEANUP_SLOTS,sizeof(*owners));
    int ok=teams && array_count(teams)==SO_TEAMS && owners && signed_offer_owners(schools,teams,owners);
    winner_nil->verified=winner_nil->repairs=0;
    for (unsigned i=0; i<PORTAL_SIGN_SLOTS; ++i) winner_nil->bids[i].verified=0;
    U finance=t36_finance_for_manager(manager);
    for (unsigned t=0; ok && t<SO_TEAMS; ++t)
        if (winner_nil->has_bid[t]) ok=winner_nil_school(&schools[t],t,finance,owners);
    for (unsigned i=0; ok && i<PORTAL_SIGN_SLOTS; ++i) {
        WinnerNilBid *b=&winner_nil->bids[i];
        if (!b->recruit_table || b->verified) continue;
        PortalCleanupOwner *owner=portal_cleanup_key(owners,b->player_table,b->player_row,0);
        if (b->prepared || (owner && owner->owner==(int)b->tid)) {
            log_line("WIN_NIL_MISSING,rid=%u,pid=%u,school=%u,bid=%u",b->rid,b->pid,b->tid,b->bid);
            ok=0;
        }
    }
    log_line("WIN_NIL_SUMMARY,captured=%u,redirects=%u,verified=%u,repairs=%u,no_board_bid=%u,ok=%d",
             winner_nil->captures,winner_nil->redirects,winner_nil->verified,winner_nil->repairs,winner_nil->incomplete,ok);
    for(unsigned t=0;t<SO_TEAMS;++t)release(schools[t].team);
    free(owners); release(teams);
    return ok;
}
