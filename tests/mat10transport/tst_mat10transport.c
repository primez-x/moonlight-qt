#include <assert.h>
#include <string.h>

#include "Mat10Transport.h"

static unsigned char output[MAT10_MAX_RECORD_BYTES];
static unsigned int outputBytes;

static bool sink(void* unused, const uint8_t* record, uint32_t bytes) {
    (void)unused;
    memcpy(output, record, bytes);
    outputBytes = bytes;
    return true;
}

static void put16(uint8_t* p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put32(uint8_t* p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }

static void fragment(uint8_t* p, uint32_t seq, uint32_t total, uint32_t offset, uint16_t bytes, uint16_t flags) {
    memset(p, 0, MAT10_FRAGMENT_BYTES);
    put32(p, MAT10_FRAGMENT_MAGIC); put16(p + 4, 1); put16(p + 6, MAT10_FRAGMENT_HEADER_BYTES);
    put32(p + 8, seq); put32(p + 12, total); put32(p + 16, offset); put16(p + 20, bytes); put16(p + 22, flags);
}

int main(void) {
    MAT10_REASSEMBLER r;
    uint8_t first[MAT10_FRAGMENT_BYTES], last[MAT10_FRAGMENT_BYTES];
    Mat10ReassemblerInitialize(&r);
    fragment(first, 7, 1305, 0, 1304, MAT10_FRAGMENT_FIRST);
    memset(first + MAT10_FRAGMENT_HEADER_BYTES, 0xa5, 1304);
    fragment(last, 7, 1305, 1304, 1, MAT10_FRAGMENT_LAST);
    last[MAT10_FRAGMENT_HEADER_BYTES] = 0x5a;
    assert(Mat10ReassemblerPush(&r, first, sizeof(first), 9, sink, 0));
    assert(Mat10ReassemblerPush(&r, last, sizeof(last), 9, sink, 0));
    assert(outputBytes == 1305 && output[0] == 0xa5 && output[1304] == 0x5a);
    Mat10ReassemblerInitialize(&r);
    fragment(first, 8, 2, 1, 1, MAT10_FRAGMENT_FIRST | MAT10_FRAGMENT_LAST);
    assert(!Mat10ReassemblerPush(&r, first, sizeof(first), 10, sink, 0));
    Mat10ReassemblerInitialize(&r);
    fragment(first, 9, 2, 0, 1, MAT10_FRAGMENT_FIRST);
    assert(Mat10ReassemblerPush(&r, first, sizeof(first), 11, sink, 0));
    fragment(last, 9, 2, 0, 1, MAT10_FRAGMENT_LAST);
    assert(!Mat10ReassemblerPush(&r, last, sizeof(last), 11, sink, 0));
    return 0;
}
