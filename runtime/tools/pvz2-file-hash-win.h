/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef PVZ2_FILE_HASH_WIN_H
#define PVZ2_FILE_HASH_WIN_H
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdlib.h>

static inline int pvz2_sha256_stream(FILE *f, char out[65], long long *bytes)
{
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    PUCHAR obj = NULL;
    unsigned char *buf = NULL;
    int ok = 0;
    out[0] = 0;
    *bytes = 0;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0) < 0) return 0;
    DWORD obj_len = 0, got = 0;
    if (BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&obj_len, sizeof(obj_len), &got, 0) < 0) goto done;
    obj = malloc(obj_len);
    if (!obj || BCryptCreateHash(alg, &hash, obj, obj_len, NULL, 0, 0) < 0) goto done;
    buf = malloc(8u << 20);

    if (!buf || !f) goto done;
    size_t n;
    while ((n = fread(buf, 1, 8u << 20, f)) > 0) {
        if (BCryptHashData(hash, buf, (ULONG)n, 0) < 0) goto done;
        *bytes += (long long)n;
    }
    if (ferror(f)) goto done;
    unsigned char md[32];
    if (BCryptFinishHash(hash, md, sizeof(md), 0) < 0) goto done;
    for (int i = 0; i < 32; i++) snprintf(out + i * 2, 3, "%02x", md[i]);
    ok = 1;
done:
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    free(buf);
    free(obj);
    return ok;
}

#endif
