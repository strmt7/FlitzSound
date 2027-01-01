/* FlitzSound C ABI tests: round-trip, probe, corruption, bad arguments. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "flitzsound/flitzsound_c.h"

static int failures = 0;
#define CHECK(cond)                                                                            \
    do {                                                                                       \
        if (!(cond)) {                                                                         \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                    \
            ++failures;                                                                        \
        }                                                                                      \
    } while (0)

/* Independent metadata-only header fixture: no PCM or frame payload.
 * StreamInfo is mandatory, 54 bytes; probe does not require TableVersion
 * or frames. Encode little-endian geometry explicitly, not with structs. */
struct tag_fixture_row {
    const uint8_t* bytes;
    size_t length;
};

static void put32le(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static size_t metadata_header(uint8_t* out, size_t cap,
                              const struct tag_fixture_row* tags, size_t count) {
    static const uint8_t magic[8] = {'F', 'L', 'S', 'N', 'D', 0, 0, 1};
    if (cap < 86 || count > UINT32_MAX) return 0;
    memset(out, 0, cap);
    memcpy(out, magic, sizeof(magic));
    out[10] = 1;                    /* format 0.1 */
    put32le(out + 24, 0x80000001u); /* StreamInfo */
    put32le(out + 28, 54);
    put32le(out + 32, 44100);
    out[36] = 1;                    /* one channel */
    out[37] = 16;
    put32le(out + 50, 1);          /* frame_samples, no frames supplied */
    size_t at = 86;
    if (count != 0) {
        if (!tags || cap - at < 12) return 0;
        const size_t block = at;
        put32le(out + at, 2);      /* Tags */
        at += 8;
        put32le(out + at, (uint32_t)count);
        at += 4;
        for (size_t i = 0; i < count; ++i) {
            if (tags[i].length > UINT32_MAX || cap - at < 4 ||
                tags[i].length > cap - at - 4) return 0;
            put32le(out + at, (uint32_t)tags[i].length);
            at += 4;
            memcpy(out + at, tags[i].bytes, tags[i].length);
            at += tags[i].length;
        }
        if (at - block - 8 > UINT32_MAX) return 0;
        put32le(out + block + 4, (uint32_t)(at - block - 8));
    }
    if (at > UINT32_MAX) return 0;
    put32le(out + 20, (uint32_t)at);
    return at;
}

static void test_sized_tags(void) {
    const int prior_failures = failures;
    static const uint8_t title[] = "TITLE=pre\0post";
    static const uint8_t artist[] = "ARTIST=\xc2\xa2\xe2\x82\xac\xf0\x90\x80\x80"
                                    "\xf0\x9f\x98\x80\xf4\x8f\xbf\xbf";
    static const uint8_t empty[] = "COMMENT=";
    static const uint8_t name_nul[] = "N\0AME=value=with=equals";
    static const struct tag_fixture_row rows[] = {
        {title, sizeof(title) - 1},
        {artist, sizeof(artist) - 1},
        {empty, sizeof(empty) - 1},
        {name_nul, sizeof(name_nul) - 1},
    };
    uint8_t header[512];
    const size_t count = sizeof(rows) / sizeof(rows[0]);
    size_t bytes = metadata_header(header, sizeof(header), rows, count);
    CHECK(bytes > 86 && bytes < sizeof(header));
    if (bytes <= 86 || bytes >= sizeof(header)) return;
    fs_stream_info info;
    CHECK(fs_probe(header, bytes, &info) == FS_OK);
    /* Legacy ABI1 is intentionally still a C-string interface. Its
     * historical truncation is observable; do not silently change it. */
    char** legacy = NULL;
    size_t legacy_count = 0;
    CHECK(fs_read_tags(header, bytes, &legacy, &legacy_count) == FS_OK);
    CHECK(legacy != NULL && legacy_count == count);
    if (legacy && legacy_count == count) {
        CHECK(strcmp(legacy[0], "TITLE=pre") == 0);
        CHECK(strlen(legacy[0]) < rows[0].length);
        CHECK(strcmp(legacy[1], (const char*)artist) == 0);
        CHECK(strcmp(legacy[3], "N") == 0);
    }
    fs_free_tags(legacy, legacy_count);

    fs_sized_tag* result = NULL;
    size_t result_count = 0;
    CHECK(fs_read_tags_sized(header, bytes, &result, &result_count) == FS_OK);
    CHECK(result != NULL && result_count == count);
    if (result && result_count == count) {
        for (size_t i = 0; i < count; ++i) {
            CHECK(result[i].length == rows[i].length);
            CHECK(result[i].bytes != NULL);
            if (result[i].bytes && result[i].length == rows[i].length)
                CHECK(memcmp(result[i].bytes, rows[i].bytes, rows[i].length) == 0);
        }
    }
    fs_free_sized_tags(result, result_count);
    fs_free_sized_tags(NULL, 0);

    /* A metadata read uses only the declared header, not trailing bytes. */
    header[bytes] = 0xff;
    result = NULL;
    result_count = 0;
    CHECK(fs_read_tags_sized(header, bytes + 1, &result, &result_count) == FS_OK);
    CHECK(result != NULL && result_count == count);
    if (result && result_count == count)
        CHECK(result[0].bytes && result[0].length == rows[0].length &&
              memcmp(result[0].bytes, rows[0].bytes, rows[0].length) == 0);
    fs_free_sized_tags(result, result_count);

    /* Output ownership is empty on no tags and on every valid-output failure. */
    bytes = metadata_header(header, sizeof(header), NULL, 0);
    CHECK(bytes == 86);
    fs_sized_tag sentinel = {NULL, 0};
    result = &sentinel;
    result_count = 99;
    CHECK(fs_read_tags_sized(header, bytes, &result, &result_count) == FS_OK);
    CHECK(result == NULL && result_count == 0);
    CHECK(fs_read_tags_sized(header, bytes, NULL, &result_count) == FS_ERR_INVALID_ARGUMENT);
    CHECK(fs_read_tags_sized(header, bytes, &result, NULL) == FS_ERR_INVALID_ARGUMENT);
    result = &sentinel;
    result_count = 99;
    CHECK(fs_read_tags_sized(NULL, 0, &result, &result_count) == FS_ERR_INVALID_ARGUMENT);
    CHECK(result == NULL && result_count == 0);
    result = &sentinel;
    result_count = 99;
    CHECK(fs_read_tags_sized(header, 23, &result, &result_count) == FS_ERR_CORRUPT);
    CHECK(result == NULL && result_count == 0);
    put32le(header + 20, 0x04000001u);
    result = &sentinel;
    result_count = 99;
    CHECK(fs_read_tags_sized(header, sizeof(header), &result, &result_count) == FS_ERR_CORRUPT);
    CHECK(result == NULL && result_count == 0);

    /* Standard UTF-8 refusal: isolated continuation, overlong/MUTF-8
     * NUL, encoded surrogate, beyond Unicode max, truncated scalar. */
    static const uint8_t bad0[] = "X=\x80";
    static const uint8_t bad1[] = "X=\xc0\x80";
    static const uint8_t bad2[] = "X=\xed\xa0\x80";
    static const uint8_t bad3[] = "X=\xf4\x90\x80\x80";
    static const uint8_t bad4[] = "X=\xf0\x90\x80";
    static const struct tag_fixture_row invalid[] = {
        {bad0, sizeof(bad0) - 1}, {bad1, sizeof(bad1) - 1},
        {bad2, sizeof(bad2) - 1}, {bad3, sizeof(bad3) - 1},
        {bad4, sizeof(bad4) - 1},
    };
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        bytes = metadata_header(header, sizeof(header), &invalid[i], 1);
        CHECK(bytes > 86);
        result = &sentinel;
        result_count = 99;
        CHECK(fs_read_tags_sized(header, bytes, &result, &result_count) == FS_ERR_CORRUPT);
        CHECK(result == NULL && result_count == 0);
    }
    if (failures == prior_failures)
        printf("SOUND_C_ABI1_SIZED_TAGS 4 exact tags 5 invalid UTF8 controls PASS\n");
}

int main(void) {
    CHECK(fs_abi_version() == FS_ABI_VERSION);
    CHECK(fs_abi_version() == 1u);
    test_sized_tags();
    const uint64_t frames = 44100;
    int32_t* planar = (int32_t*)malloc(2 * frames * sizeof(int32_t));
    for (uint64_t n = 0; n < frames; ++n) {
        planar[n] = (int32_t)((n * 37) % 20001) - 10000;
        planar[frames + n] = (int32_t)((n * 91) % 16001) - 8000;
    }
    const char* tags[] = {"TITLE=C API test", "ARTIST=FlitzSound"};
    uint8_t* data = NULL;
    size_t size = 0;
    CHECK(fs_encode(44100, 2, 16, 0, planar, frames, 3, tags, 2, &data, &size) == FS_OK);
    CHECK(data != NULL && size > 0);

    fs_stream_info info;
    CHECK(fs_probe(data, size, &info) == FS_OK);
    CHECK(info.sample_rate == 44100 && info.channels == 2 && info.bits_per_sample == 16);
    CHECK(info.total_samples == frames);

    fs_audio audio;
    CHECK(fs_decode(data, size, &audio) == FS_OK);
    CHECK(audio.total_samples == frames && audio.channels == 2);
    CHECK(memcmp(audio.planar, planar, 2 * frames * sizeof(int32_t)) == 0);
    fs_free_audio(&audio);
    CHECK(audio.planar == NULL);

    char** read_tags = NULL;
    size_t tag_count = 0;
    CHECK(fs_read_tags(data, size, &read_tags, &tag_count) == FS_OK);
    CHECK(tag_count >= 1 && read_tags != NULL);
    int found_title = 0;
    for (size_t i = 0; i < tag_count; ++i)
        if (strcmp(read_tags[i], "TITLE=C API test") == 0) found_title = 1;
    CHECK(found_title);
    fs_free_tags(read_tags, tag_count);

    /* No embedded picture: FS_OK with NULL outputs, not an error. */
    {
        uint8_t* picture = (uint8_t*)1;
        size_t picture_size = 123;
        char* picture_mime = (char*)1;
        CHECK(fs_read_picture(data, size, &picture, &picture_size,
                              &picture_mime) == FS_OK);
        CHECK(picture == NULL && picture_size == 0 && picture_mime == NULL);
        CHECK(fs_read_picture(NULL, 0, &picture, &picture_size, &picture_mime) ==
              FS_ERR_INVALID_ARGUMENT);
        CHECK(fs_read_picture(data, size, NULL, &picture_size, &picture_mime) ==
              FS_ERR_INVALID_ARGUMENT);
    }

    /* Streaming decoder: chunked feed reconstructs the same PCM. */
    {
        fs_decoder* decoder = NULL;
        CHECK(fs_decoder_create(&decoder) == FS_OK && decoder != NULL);
        uint64_t streamed = 0;
        for (size_t at = 0; at < size; at += 997) {
            size_t chunk = size - at < 997 ? size - at : 997;
            fs_audio part;
            CHECK(fs_decoder_feed(decoder, data + at, chunk, &part) == FS_OK);
            streamed += part.total_samples;
            fs_free_audio(&part);
        }
        fs_stream_info stream_info;
        CHECK(fs_decoder_info(decoder, &stream_info) == FS_OK);
        CHECK(stream_info.sample_rate == 44100);
        CHECK(fs_decoder_finish(decoder) == FS_OK);
        CHECK(streamed == frames);
        fs_decoder_destroy(decoder);
    }

    /* Streaming encoder: chunked feed, decode back bit-exact. */
    {
        fs_encoder* encoder = NULL;
        CHECK(fs_encoder_create(44100, 2, 16, 0, 3, tags, 2, &encoder) == FS_OK &&
              encoder != NULL);
        uint8_t* stream = NULL;
        size_t stream_size = 0, stream_cap = 0;
        for (uint64_t at = 0; at < frames; at += 7000) {
            uint64_t chunk = frames - at < 7000 ? frames - at : 7000;
            int32_t* part = (int32_t*)malloc(2 * chunk * sizeof(int32_t));
            memcpy(part, planar + at, chunk * sizeof(int32_t));
            memcpy(part + chunk, planar + frames + at, chunk * sizeof(int32_t));
            uint8_t* out = NULL;
            size_t out_size = 0;
            CHECK(fs_encoder_feed(encoder, part, chunk, &out, &out_size) == FS_OK);
            free(part);
            if (stream_size + out_size > stream_cap) {
                stream_cap = (stream_size + out_size) * 2 + 1024;
                stream = (uint8_t*)realloc(stream, stream_cap);
            }
            if (out_size > 0) memcpy(stream + stream_size, out, out_size);
            stream_size += out_size;
            fs_free(out);
        }
        uint8_t* out = NULL;
        size_t out_size = 0;
        CHECK(fs_encoder_feed(encoder, NULL, 0, &out, &out_size) == FS_OK);
        CHECK(out_size == 0);
        fs_free(out);
        out = NULL;
        CHECK(fs_encoder_finish(encoder, &out, &out_size) == FS_OK);
        if (stream_size + out_size > stream_cap) {
            stream_cap = stream_size + out_size;
            stream = (uint8_t*)realloc(stream, stream_cap);
        }
        if (out_size > 0) memcpy(stream + stream_size, out, out_size);
        stream_size += out_size;
        fs_free(out);
        fs_encoder_destroy(encoder);
        fs_audio round;
        CHECK(fs_decode(stream, stream_size, &round) == FS_OK);
        CHECK(round.total_samples == frames);
        CHECK(memcmp(round.planar, planar, 2 * frames * sizeof(int32_t)) == 0);
        fs_free_audio(&round);
        free(stream);
    }

    /* Corruption must fail closed. */
    data[size - 1] ^= 0xFF;
    CHECK(fs_decode(data, size, &audio) != FS_OK);
    CHECK(fs_last_error()[0] != '\0');
    fs_free(data);
    free(planar);

    CHECK(fs_probe(NULL, 0, &info) == FS_ERR_INVALID_ARGUMENT);
    CHECK(fs_encode(44100, 2, 16, 0, NULL, 10, 3, NULL, 0, &data, &size) ==
          FS_ERR_INVALID_ARGUMENT);

    if (failures) {
        fprintf(stderr, "%d C API checks failed\n", failures);
        return 1;
    }
    printf("all C API checks passed\n");
    return 0;
}
