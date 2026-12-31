#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/rand.h>
#include <openssl/err.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define KEM_NAME "ML-KEM-768"
#define NONCE_LEN 12
#define TAG_LEN 16

static void fail(const char *message)
{
    fprintf(stderr, "%s\n", message);
    ERR_print_errors_fp(stderr);
    exit(1);
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s PUBLIC.pem 'string to encrypt'\n", argv[0]);
        return 2;
    }

    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        perror(argv[1]);
        return 1;
    }

    EVP_PKEY *pub = PEM_read_PUBKEY(f, NULL, NULL, NULL);
    fclose(f);
    if (!pub) fail("Could not read public key");

    EVP_PKEY_CTX *kctx = EVP_PKEY_CTX_new_from_pkey(NULL, pub, NULL);
    if (!kctx || EVP_PKEY_encapsulate_init(kctx, NULL) <= 0)
        fail("ML-KEM initialization failed");

    size_t kem_len = 0, secret_len = 0;
    if (EVP_PKEY_encapsulate(kctx, NULL, &kem_len, NULL, &secret_len) <= 0)
        fail("Could not determine ML-KEM output sizes");

    unsigned char *kem_ct = OPENSSL_malloc(kem_len);
    unsigned char *secret = OPENSSL_malloc(secret_len);
    if (!kem_ct || !secret) fail("Allocation failed");

    if (EVP_PKEY_encapsulate(kctx, kem_ct, &kem_len,
                             secret, &secret_len) <= 0)
        fail("ML-KEM encapsulation failed");
    if (secret_len != 32) fail("Unexpected shared-secret size");

    const unsigned char *text = (const unsigned char *)argv[2];
    size_t text_len = strlen(argv[2]);
    if (text_len > 1000000) fail("Input is too long");

    unsigned char nonce[NONCE_LEN], tag[TAG_LEN];
    if (RAND_bytes(nonce, sizeof nonce) != 1)
        fail("Random nonce generation failed");

    unsigned char *ciphertext = OPENSSL_malloc(text_len + 1);
    EVP_CIPHER_CTX *cctx = EVP_CIPHER_CTX_new();
    if (!ciphertext || !cctx) fail("Allocation failed");

    int n = 0, ciphertext_len = 0;
    if (EVP_EncryptInit_ex(cctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1 ||
        EVP_CIPHER_CTX_ctrl(cctx, EVP_CTRL_GCM_SET_IVLEN, NONCE_LEN, NULL) != 1 ||
        EVP_EncryptInit_ex(cctx, NULL, NULL, secret, nonce) != 1 ||
        EVP_EncryptUpdate(cctx, ciphertext, &n, text, (int)text_len) != 1)
        fail("AES-GCM encryption failed");

    ciphertext_len = n;
    if (EVP_EncryptFinal_ex(cctx, ciphertext + ciphertext_len, &n) != 1 ||
        EVP_CIPHER_CTX_ctrl(cctx, EVP_CTRL_GCM_GET_TAG, TAG_LEN, tag) != 1)
        fail("AES-GCM finalization failed");
    ciphertext_len += n;

    /* Bundle layout: "PQC1", KEM length (4-byte big-endian),
       KEM ciphertext, nonce, AES-GCM ciphertext, authentication tag. */
    size_t raw_len = 8 + kem_len + NONCE_LEN + (size_t)ciphertext_len + TAG_LEN;
    unsigned char *raw = OPENSSL_malloc(raw_len);
    if (!raw) fail("Allocation failed");

    memcpy(raw, "PQC1", 4);
    uint32_t k = (uint32_t)kem_len;
    raw[4] = (unsigned char)(k >> 24);
    raw[5] = (unsigned char)(k >> 16);
    raw[6] = (unsigned char)(k >> 8);
    raw[7] = (unsigned char)k;

    size_t p = 8;
    memcpy(raw + p, kem_ct, kem_len); p += kem_len;
    memcpy(raw + p, nonce, NONCE_LEN); p += NONCE_LEN;
    memcpy(raw + p, ciphertext, (size_t)ciphertext_len); p += (size_t)ciphertext_len;
    memcpy(raw + p, tag, TAG_LEN);

    size_t encoded_len = 4 * ((raw_len + 2) / 3);
    unsigned char *encoded = OPENSSL_malloc(encoded_len + 1);
    if (!encoded) fail("Allocation failed");

    EVP_EncodeBlock(encoded, raw, (int)raw_len);
    encoded[encoded_len] = '\0';
    puts((char *)encoded);

    OPENSSL_free(encoded);
    OPENSSL_free(raw);
    OPENSSL_free(ciphertext);
    EVP_CIPHER_CTX_free(cctx);
    OPENSSL_free(secret);
    OPENSSL_free(kem_ct);
    EVP_PKEY_CTX_free(kctx);
    EVP_PKEY_free(pub);
    return 0;
}
