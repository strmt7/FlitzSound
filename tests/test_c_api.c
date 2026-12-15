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
