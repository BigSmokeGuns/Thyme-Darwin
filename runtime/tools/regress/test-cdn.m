/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Exercise cache replacement and offline headers without contacting a server. */
#import <Foundation/Foundation.h>
#import <CommonCrypto/CommonDigest.h>
#include <assert.h>
#include <stdarg.h>
#include <zlib.h>
#include "husk-tl-cdn.h"

void tl_log_line(const char *fmt, ...)
{
    va_list args; va_start(args, fmt); vprintf(fmt, args); putchar('\n'); va_end(args);
}
int main(void)
{
    @autoreleasepool {
        unsigned char tar[2048] = {0};
        memcpy(tar, "test.txt", 8);
        memcpy(tar + 124, "00000000001", 11);
        memset(tar + 148, ' ', 8);
        unsigned checksum = 0;
        for (unsigned i = 0; i < 512; ++i) checksum += tar[i];
        snprintf((char *)tar + 148, 8, "%06o", checksum);
        tar[512] = 'x';
        assert(tl_cdn_valid_tar(tar, sizeof tar));
        assert(!tl_cdn_valid_tar(tar, sizeof tar - 1));
        tar[0] ^= 1;
        assert(!tl_cdn_valid_tar(tar, sizeof tar));
        assert(!tl_cdn_allowed_url("https://example.org/main.tar"));
        assert(!tl_cdn_allowed_url("file:///tmp/main.tar"));
        assert(!tl_cdn_archive("https://example.org/main.tar"));
        puts("PASS: archive validation and disabled CDN");
    }
}
