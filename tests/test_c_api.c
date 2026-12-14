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

int main(void) {
    CHECK(fs_abi_version() == FS_ABI_VERSION);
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
