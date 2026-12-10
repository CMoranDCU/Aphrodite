#include "../../Kernel/Headers/despair_stdint.h"

#define AES_NB  4
#define AES_NK  8
#define AES_NR  14

typedef uint8_t aes_cipherkey[4 * AES_NK];
typedef uint8_t aes_roundkeys[AES_NB * (AES_NR + 1) * 4];

#define AES_ROTATEWORD(x) ((x << 8) | (x >> 24))

static uint8_t RCON[10] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1B, 0x36};

void AESkeyExpansion256(aes_cipherkey CipherKey, aes_roundkeys RoundKeys)
{
    //Says Word in the fucking spec but its not a word because whoever wroite the spec has more braindamage than me and it's making me very angry kitten >:(
    uint8_t Temp[4] = { 0 };
    size_t i = 0;

    for(i = 0; i < AES_NK; i++)
    {
        RoundKeys[i * 4] = CipherKey[i * 4];
        RoundKeys[i * 4 + 1] = CipherKey[i * 4 + 1];
        RoundKeys[i * 4 + 2] = CipherKey[i * 4 + 2];
        RoundKeys[i * 4 + 3] = CipherKey[i * 4 + 3];
    }

    for(i = AES_NK; i < AES_NB * (AES_NR + 1); i++)
    {
        for(size_t x = 0; x < 4; x++)        
            Temp[x] = RoundKeys[i - 1 + x];

        if(!(i % AES_NK)) Temp = 0; //SubWord(RotWord(temp)) ^ RCON[i / NK]
        else if(AES_NK == 8) Temp = 0; //SubWord(Temp);

        RoundKeys[i] = RoundKeys[i - AES_NK] ^ Temp;
    }

    return;
}