/* Runs the exact production identity gate; no Windows or game process required. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../source/game_identity.h"

int main(void) {
    const char *current="90ccbc56dc1b491d977e70bcb056fe508be943458fa0ef79315a32eb85a4c8cf";
    const char *steam="4775ba59bf6990e882b971082baa837a0aa3850717d9c40648e357bddd7705bd";
    const char *november="3bc0317b57735ae9615051ea00c8840b0bcf895fdcfc7e8738c6565423f764c0";
    const char *november_steam="ed6b60934e818e291fd6802988f6dd64353f533d2410a2e03d95b2beeb5bc471";
    const char *rejected[]={
        november,november_steam,NULL,"","90ccbc56","90ccbc56dc1b491d977e70bcb056fe508be943458fa0ef79315a32eb85a4c8cfx","3bc0317b","ed6b6093",
        "8247e6dcc68b78672ac1c79e2deb41900925e6303a71c1e0ace02ef8602b3be2",
        "99ac5da70511c0c8ec5f8677d0e847e6443e1bfa56b22842228edae4723387f8",
        "0000000000000000000000000000000000000000000000000000000000000000",
        "ed6b60934e818e291fd6802988f6dd64353f533d2410a2e03d95b2beeb5bc471x"
    };
    int checks=0;

    for(unsigned i=0;i<sizeof(rejected)/sizeof(rejected[0]);i++){
        assert(!supported_game_hash(rejected[i]));checks++;
    }
    const char *accepted[]={current,steam};
    for(unsigned k=0;k<sizeof(accepted)/sizeof(accepted[0]);k++){
        const char *digest=accepted[k];
        assert(strlen(digest)==64 && supported_game_hash(digest));checks++;
        for(unsigned j=0;j<64;j++){
            char changed[65];memcpy(changed,digest,65);
            changed[j]=changed[j]=='0'?'1':'0';
            assert(!supported_game_hash(changed));checks++;
            changed[j]='\0';
            assert(!supported_game_hash(changed));checks++;
        }
        char extra[66];memcpy(extra,digest,64);extra[64]='0';extra[65]='\0';
        assert(!supported_game_hash(extra));checks++;
    }
    printf("PASS %d identity cases. Both December hashes accepted. Prior, unknown, truncated, extended and mutated hashes rejected.\n",checks);
    return 0;
}
