#ifndef DRI_WINNING_NIL_H
#define DRI_WINNING_NIL_H

/* The school has already funded individual bids while recruiting. At signing
   only the part actually released by the native ledger can be charged again. */
typedef struct {
    int change, spent_after, cash_after;
} WinningNilWallet;

static int winning_nil_wallet(int spent, int cash, int reserve, int board, int missing,
                              int opening_balanced, WinningNilWallet *out) {
    int expected = board + missing;
    int low = board < expected ? board : expected;
    int high = board > expected ? board : expected;
    if (board < 0 || expected < 0 || expected > 20000 || spent < low || spent > high ||
        spent > 20000 ||
        cash < -6000 || cash > 30000 || reserve < 0 || reserve > 20000) return 0;
    if (spent != board && !opening_balanced) return 0;
    int charge = expected - spent;
    int old_unreserved = spent > reserve ? spent - reserve : 0;
    int new_unreserved = expected > reserve ? expected - reserve : 0;
    int draw = new_unreserved - old_unreserved;
    if ((draw > 0 && draw > cash) || cash - draw > 30000) return 0;
    *out = (WinningNilWallet){charge, expected, cash - draw};
    return 1;
}
#endif
