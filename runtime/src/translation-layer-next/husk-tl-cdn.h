/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef HUSK_TL_CDN_H
#define HUSK_TL_CDN_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "../../tools/pvz2-game.h"

/* The only requests this port forwards are the mod's own versioned content.
 * The Android game constructs the URL with an extra slash. */
static inline const char *tl_cdn_resource(const char *url)
{
    static const char *const resources[] = {
        "cdn_config.json.2.2", "forceupdateconfig.json.2.2", "main.tar.2.2",
        "levels_lod.tar.2.2", "levels_challenges.tar.2.2",
        "levels_joust.tar.2.2", "levels_rifts.tar.2.2"
    };
    size_t n = strlen(PVZ2_CDN_BASE);
    if (!url || !n || strncmp(url, PVZ2_CDN_BASE, n)) return NULL;
    const char *path = url + n;
    if (*path == '/') ++path;
    for (size_t i = 0; i < sizeof resources / sizeof resources[0]; ++i)
        if (!strcmp(path, resources[i])) return resources[i];
    return NULL;
}

static inline const char *tl_cdn_archive(const char *url)
{
    const char *name = tl_cdn_resource(url);
    return name && strstr(name, ".tar.") ? name : NULL;
}

/* Verify the checksum and size of each raw tar entry before caching it.
 * The engine itself owns extraction; the host only stores the response. */
static inline bool tl_cdn_valid_tar(const unsigned char *body, size_t length)
{
    if (length < 1024 || length % 512) return false;
    size_t pos = 0;
    while (pos <= length - 512) {
        const unsigned char *header = body + pos;
        unsigned checksum = 0, actual = 0;
        bool zero = true;
        for (size_t i = 0; i < 512; ++i) {
            if (header[i]) zero = false;
            actual += i >= 148 && i < 156 ? ' ' : header[i];
        }
        if (zero) {
            if (!pos || length - pos < 1024) return false;
            for (size_t i = pos; i < length; ++i)
                if (body[i]) return false;
            return true;
        }
        for (size_t i = 148; i < 156 && header[i] != 0; ++i) {
            if (header[i] == ' ') continue;
            if (header[i] < '0' || header[i] > '7') return false;
            checksum = checksum * 8 + header[i] - '0';
        }
        if (checksum != actual) return false;
        uint64_t size = 0;
        for (size_t i = 124; i < 136 && header[i] != 0; ++i) {
            if (header[i] == ' ') continue;
            if (header[i] < '0' || header[i] > '7') return false;
            size = size * 8 + header[i] - '0';
        }
        if (size > length - pos - 512) return false;
        uint64_t padded = (size + 511) & ~(uint64_t)511;
        if (padded > length - pos - 512) return false;
        pos += 512 + (size_t)padded;
    }
    return false;
}

typedef struct tl_cdn_response {
    unsigned refs;
    int status;
    unsigned char *body;
    size_t length;
    void *headers;
} tl_cdn_response;

/* Completion owns the response, and must queue it before calling any guest code. */
typedef void (*tl_cdn_completion)(uint64_t token, tl_cdn_response *response);
bool tl_cdn_allowed_url(const char *url);
void tl_cdn_fetch(const char *url, const char *method, const void *body, size_t length,
                  const char *cache_path, uint64_t token, tl_cdn_completion completion);
char *tl_cdn_header(const tl_cdn_response *response, const char *key);
void tl_cdn_response_retain(tl_cdn_response *response);
void tl_cdn_response_free(tl_cdn_response *response);
void tl_cdn_stage(const char *bundled_path, const char *cache_path);
#endif
