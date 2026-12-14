#ifndef DRI_GAME_IDENTITY_H
#define DRI_GAME_IDENTITY_H
#include <string.h>

/* Both December 10 captures share the same guarded DRI+ 3.1 runtime.
   Every launch must still pass the runtime hash and all native checks. */
static const char GAME_HASH[] = "90ccbc56dc1b491d977e70bcb056fe508be943458fa0ef79315a32eb85a4c8cf";
static const char GAME_HASH_STEAM[] = "4775ba59bf6990e882b971082baa837a0aa3850717d9c40648e357bddd7705bd";

static int supported_game_hash(const char *digest) {
    return digest && (!strcmp(digest,GAME_HASH) || !strcmp(digest,GAME_HASH_STEAM));
}
#endif
