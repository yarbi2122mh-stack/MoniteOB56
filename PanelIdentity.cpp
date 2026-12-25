#include "PanelIdentity.h"
#include <cstdint>
#include <cstdlib>
#include <cstring>
#ifdef __APPLE__
#include <CommonCrypto/CommonDigest.h>
#else
#include <openssl/sha.h>
#endif
static volatile const char kTitle[] __attribute__((used))="OUTLAWS";
static volatile const char kChannel[] __attribute__((used))="https://t.me/freefirefilesob56";
static const uint8_t kSeal[32]={0x28,0xe4,0x6b,0x82,0x94,0xdc,0xac,0x46,0x9c,0xec,0x3c,0x24,0xe9,0xa8,0x7b,0x3c,0xe9,0xc3,0xf8,0x1b,0xe9,0xe4,0xc9,0x3d,0x93,0x20,0x36,0x1b,0x68,0xc0,0x8c,0x55};
void PanelVerifyIdentity() {
    uint8_t bytes[sizeof(kTitle)+sizeof(kChannel)],digest[32];
    for(size_t i=0;i<sizeof(kTitle);++i)bytes[i]=kTitle[i];
    for(size_t i=0;i<sizeof(kChannel);++i)bytes[sizeof(kTitle)+i]=kChannel[i];
#ifdef __APPLE__
    CC_SHA256(bytes,sizeof(bytes),digest);
#else
    SHA256(bytes,sizeof(bytes),digest);
#endif
    if(std::memcmp(digest,kSeal,sizeof(digest))) std::abort();
}
const char* PanelTitle(){PanelVerifyIdentity();return const_cast<const char*>(kTitle);}
const char* PanelChannel(){PanelVerifyIdentity();return const_cast<const char*>(kChannel);}
