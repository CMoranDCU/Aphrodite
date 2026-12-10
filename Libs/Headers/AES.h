#include "../../Kernel/Headers/despair_stdint.h"

typedef uint32_t aes_cipherkey[4];
typedef uint32_t aes_roundkey[4];

typedef uint32_t aes_datablock[4];

typedef aes_roundkey aes128_roundkeylist[10];
typedef aes_roundkey aes192_roundkeylist[12];
typedef aes_roundkey aes256_roundkeylist[14];

uint8_t AESgetWhiteningKey(aes_cipherkey CipherKey, aes_datablock Data, aes_roundkey RoundKey0);

uint8_t AES128generateRoundKeys(aes_roundkey RoundKey0, aes128_roundkeylist RoundKeys);
uint8_t AES192generateRoundKeys(aes_roundkey RoundKey0, aes192_roundkeylist RoundKeys);
uint8_t AES256generateRoundKeys(aes_roundkey RoundKey0, aes256_roundkeylist RoundKeys);

uint8_t AES128Encrypt(aes_cipherkey CipherKey, aes_datablock Data);
uint8_t AES192Encrypt(aes_cipherkey CipherKey, aes_datablock Data);
uint8_t AES256Encrypt(aes_cipherkey CipherKey, aes_datablock Data);

uint8_t AES128Decrypt(aes_cipherkey CipherKey, aes_datablock Data);
uint8_t AES192Decrypt(aes_cipherkey CipherKey, aes_datablock Data);
uint8_t AES256Decrypt(aes_cipherkey CipherKey, aes_datablock Data);