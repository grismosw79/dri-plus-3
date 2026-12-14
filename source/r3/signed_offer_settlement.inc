/* Close a funded losing bid only after another team's committed-player list
   establishes the destination. A signed recruit's first interest entry is
   used here solely to identify bids the game's normal refund would skip. */
enum { SO_TEAMS = 138, SO_SIGNED = 6, SO_SPEND = 225, SO_CASH = 227, SO_BID = 2 };

typedef struct {
    Rec team;
    unsigned board_points, refund, spent, cash;
    int approved, started;
} SignedOfferSchool;

typedef struct {
    Rec target, recruit, player;
    unsigned payer, owner, amount, player_id;
    int cleared;
} SignedOfferRefund;

static int signed_offer_leader(Rec recruit) {
    Rec interest = array_field(recruit, 13);
    U count = interest ? array_count(interest) : 0;
    Rec first = count && count <= SO_TEAMS ? array_at(interest, 0) : 0;
    int team = first ? (int)scalar(first, 0, 0x100) : -1;
    release(first);
    release(interest);
    return team;
}

static int signed_offer_owners(SignedOfferSchool *schools, Rec teams, PortalCleanupOwner *owners) {
    for (unsigned t = 0; t < SO_TEAMS; ++t) {
        Rec team = schools[t].team = array_at(teams, t);
        if (!team || scalar(team, 383, 0x100) != t) return 0;
        Rec commits = array_field(team, 33);
        U count = commits ? array_count(commits) : 201;
        int valid = count <= 200;
        for (U i = 0; valid && i < count; ++i) {
            Rec player = array_at(commits, i);
            PortalCleanupOwner *slot = player ? portal_cleanup_slot(owners, player, 1) : 0;
            valid = slot != NULL;
            if (valid) slot->owner = slot->owner == -1 ? (int)t : -2;
            release(player);
        }
        release(commits);
        if (!valid) return 0;
    }
    return 1;
}

static int signed_offer_board(SignedOfferSchool *school, unsigned t, PortalCleanupOwner *owners,
                              PortalCleanupOwner *targets, SignedOfferRefund *items, unsigned *used) {
    Rec board = board_array(school->team);
    U count = board ? array_count(board) : MAX_BOARD + 1;
    int valid = count <= MAX_BOARD;
    for (U j = 0; valid && j < count; ++j) {
        Rec target = array_at(board, j), recruit = 0, player = 0;
        unsigned amount = target ? scalar(target, SO_BID, 0x100) : 1024;
        valid = amount <= 1023;
        if (valid && amount) {
            school->board_points += amount;
            PortalCleanupOwner *unique = portal_cleanup_slot(targets, target, 1);
            valid = unique && unique->owner < 0;
            if (valid) unique->owner = (int)t;
            recruit = reference(target, 10);
            if (!recruit) valid = 0;
            if (valid && scalar(recruit, 9, 0x108) == SO_SIGNED) {
                player = reference(recruit, 5);
                valid = player != 0;
                PortalCleanupOwner *slot = player ? portal_cleanup_slot(owners, player, 0) : 0;
                if (slot && slot->owner >= 0) {
                    /* Each school is visited once. Two paid records for one
                       published player on this board are ambiguous. */
                    valid = slot->stage != (int)t + 1;
                    slot->stage = (int)t + 1;
                    if (valid && slot->owner != (int)t && signed_offer_leader(recruit) == (int)t) {
                        school->refund += amount;
                        items[(*used)++] = (SignedOfferRefund){target, recruit, player, t,
                            (unsigned)slot->owner, amount, scalar(player, 228, 0x100), 0};
                        target = recruit = player = 0; /* Plan owns these three references. */
                    }
                }
            }
        }
        release(player);
        release(recruit);
        release(target);
    }
    release(board);
    return valid;
}

/* A returning player's recruit row is never sufficient to authorize a refund. */
static int signed_offer_check_rosters(SignedOfferSchool *schools, PortalCleanupOwner *owners) {
    for (unsigned t = 0; t < SO_TEAMS; ++t) {
        Rec roster = array_field(schools[t].team, 239);
        U count = roster ? array_count(roster) : 201;
        int valid = count <= 200;
        for (U j = 0; valid && j < count; ++j) {
            Rec player = array_at(roster, j);
            valid = player != 0;
            PortalCleanupOwner *slot = player ? portal_cleanup_slot(owners, player, 0) : 0;
            if (slot) slot->stage = -1;
            release(player);
        }
        release(roster);
        if (!valid) return 0;
    }
    return 1;
}

static int signed_offer_field(Rec rec, int field_id, unsigned value) {
    if (scalar(rec, field_id, 0x100) != value) portal_recovery_scalar(rec, field_id, value);
    return scalar(rec, field_id, 0x100) == value;
}

/* The finance service handles the refund. Snapshot restoration uses the same
   typed record setters as the rest of recruiting if a balance fails readback. */
static int signed_offer_restore(SignedOfferSchool *schools, SignedOfferRefund *items, unsigned used) {
    int restored = 1;
    for (unsigned i = 0; i < used; ++i)
        if (items[i].cleared) restored &= signed_offer_field(items[i].target, SO_BID, items[i].amount);
    for (unsigned t = 0; t < SO_TEAMS; ++t) {
        SignedOfferSchool *s = &schools[t];
        if (!s->started) continue;
        restored &= signed_offer_field(s->team, SO_SPEND, s->spent);
        restored &= signed_offer_field(s->team, SO_CASH, s->cash);
    }
    return restored;
}

/* Both callers run on the game's serialized offseason path. No plan or
   completion flag survives this call, so a reload rechecks the saved data. */
int dri_settle_signed_offers(Rec franchise, U manager, int signing_day) {
    const char *phase = signing_day ? "NSD" : "ENC";
    if (mode != 1 || faulted || !franchise || !manager) return 0;
    Rec teams = array_field(franchise, 45);
    if (!teams || array_count(teams) != SO_TEAMS) { release(teams); return 0; }
    SignedOfferSchool schools[SO_TEAMS] = {0};
    unsigned used = 0;
    int result = 0;
    const char *deferred = NULL;
    PortalCleanupOwner *owners = calloc(PORTAL_CLEANUP_SLOTS, sizeof(*owners));
    PortalCleanupOwner *targets = calloc(PORTAL_CLEANUP_SLOTS, sizeof(*targets));
    SignedOfferRefund *items = calloc(SO_TEAMS * MAX_BOARD, sizeof(*items));
    if (!owners || !targets || !items) { deferred = "allocation"; goto done; }
    if (!signed_offer_owners(schools, teams, owners)) { deferred = "ownership"; goto done; }
    for (unsigned t = 0; t < SO_TEAMS; ++t)
        if (!signed_offer_board(&schools[t], t, owners, targets, items, &used)) {
            deferred = "board_identity"; goto done;
        }
    if (!used) goto done;
    if (!signed_offer_check_rosters(schools, owners)) { deferred = "roster_identity"; goto done; }
    for (unsigned i = 0; i < used; ++i) {
        SignedOfferRefund *bid = &items[i];
        PortalCleanupOwner *slot = portal_cleanup_slot(owners, bid->player, 0);
        if (!slot || slot->stage == -1) {
            schools[bid->payer].refund -= bid->amount;
            bid->amount = 0;
        }
    }
    U finance = t36_finance_for_manager(manager);
    if (!finance) { deferred = "finance"; goto done; }
    for (unsigned t = 0; t < SO_TEAMS; ++t) {
        SignedOfferSchool *s = &schools[t];
        if (!s->refund) continue;
        s->spent = scalar(s->team, SO_SPEND, 0x100);
        s->cash = scalar(s->team, SO_CASH, 0x100);
        int reserve = t36_recruit_reserve(finance, s->team);
        if (reserve != 0 || s->spent != s->board_points || s->spent > 20000 ||
            s->refund > s->spent || s->cash > 30000 || s->refund > 30000 - s->cash) {
            log_line("SIGNED_OFFER_DEFER,%s,%u,%u,%u,%u,%d",phase,t,s->board_points,s->spent,s->cash,reserve);
            continue;
        }
        s->approved = 1;
    }
    /* Recheck identities, amounts and all approved wallets before writing. */
    for (unsigned i = 0; i < used; ++i) {
        SignedOfferRefund *bid = &items[i];
        if (!bid->amount || !schools[bid->payer].approved) continue;
        Rec recruit = reference(bid->target, 10), player = recruit ? reference(recruit, 5) : 0;
        int stable = portal_cleanup_same(recruit, bid->recruit) && portal_cleanup_same(player, bid->player) &&
            scalar(bid->target, SO_BID, 0x100) == bid->amount &&
            scalar(recruit, 9, 0x108) == SO_SIGNED && signed_offer_leader(recruit) == (int)bid->payer;
        release(player); release(recruit);
        if (!stable) { deferred = "changed_target"; goto done; }
    }
    for (unsigned t = 0; t < SO_TEAMS; ++t) {
        SignedOfferSchool *s = &schools[t];
        if (s->approved && (scalar(s->team, SO_SPEND, 0x100) != s->spent ||
            scalar(s->team, SO_CASH, 0x100) != s->cash || t36_recruit_reserve(finance, s->team) != 0)) {
            deferred = "changed_wallet"; goto done;
        }
    }
    for (unsigned i = 0; i < used; ++i) {
        SignedOfferRefund *bid = &items[i];
        if (!bid->amount || !schools[bid->payer].approved) continue;
        schools[bid->payer].started = 1;
        bid->cleared = 1;
        if (!signed_offer_field(bid->target, SO_BID, 0)) goto rollback;
    }
    for (unsigned t = 0; t < SO_TEAMS; ++t) {
        SignedOfferSchool *s = &schools[t];
        if (!s->approved) continue;
        if (scalar(s->team, SO_SPEND, 0x100) != s->spent ||
            scalar(s->team, SO_CASH, 0x100) != s->cash ||
            t36_recruit_reserve(finance, s->team) != 0) goto rollback;
        t36_return_recruit_funds(finance, s->team, (int)s->refund);
        if (scalar(s->team, SO_SPEND, 0x100) != s->spent - s->refund ||
            scalar(s->team, SO_CASH, 0x100) != s->cash + s->refund) goto rollback;
    }
    for (unsigned i = 0; i < used; ++i) {
        if (items[i].cleared && scalar(items[i].target, SO_BID, 0x100) != 0) goto rollback;
    }
    for (unsigned i = 0; i < used; ++i) {
        SignedOfferRefund *bid = &items[i];
        if (!bid->cleared) continue;
        log_line("SIGNED_OFFER_REFUND,%s,player=%u,payer=%u,signed_with=%u,points=%u",
                 phase,bid->player_id,bid->payer,bid->owner,bid->amount);
        ++result;
    }
    goto done;
rollback:
    result = -1;
    log_line("SIGNED_OFFER_WRITE_FAILED,%s,restored=%d",phase,signed_offer_restore(schools,items,used));
done:
    if (deferred) log_line("SIGNED_OFFER_DEFER,%s,%s",phase,deferred);
    for (unsigned i = 0; i < used; ++i) {
        release(items[i].target); release(items[i].recruit); release(items[i].player);
    }
    for (unsigned t = 0; t < SO_TEAMS; ++t) release(schools[t].team);
    free(items); free(targets); free(owners); release(teams);
    return result;
}
