#include <msgpack/fbuffer.h>
#include <msgpack/pack.h>
#include <msgpack/zbuffer.h>
#include <msgpack/sbuffer.h>
#include <msgpack/vrefbuffer.h>

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wconversion"
#endif //defined(__GNUC__)

#include <gtest/gtest.h>

#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif //defined(__GNUC__)

#include <string.h>

#if defined(unix) || defined(__unix) || defined(__linux__) || defined(__APPLE__) || defined(__OpenBSD__) || defined(__NetBSD__) || defined(__QNX__) || defined(__QNXTO__) || defined(__HAIKU__)
#define HAVE_SYS_UIO_H 1
#else
#define HAVE_SYS_UIO_H 0
#endif

TEST(buffer, zbuffer_c)
{
    msgpack_zbuffer zbuf;
    EXPECT_TRUE(msgpack_zbuffer_init(&zbuf, 1, MSGPACK_ZBUFFER_INIT_SIZE));
    EXPECT_EQ(0, msgpack_zbuffer_write(&zbuf, "a", 1));
    EXPECT_EQ(0, msgpack_zbuffer_write(&zbuf, "a", 1));
    EXPECT_EQ(0, msgpack_zbuffer_write(&zbuf, "a", 1));
    EXPECT_EQ(0, msgpack_zbuffer_write(&zbuf, "", 0));

    EXPECT_TRUE(msgpack_zbuffer_flush(&zbuf) != NULL);

    msgpack_zbuffer_destroy(&zbuf);
}

TEST(buffer, zbuffer_c_zero_init_size)
{
    msgpack_zbuffer zbuf;
    EXPECT_TRUE(msgpack_zbuffer_init(&zbuf, 1, 0));
    EXPECT_EQ(0, msgpack_zbuffer_write(&zbuf, "a", 1));

    EXPECT_TRUE(msgpack_zbuffer_flush(&zbuf) != NULL);

    msgpack_zbuffer_destroy(&zbuf);
}

TEST(buffer, zbuffer_c_flush_without_data)
{
    msgpack_zbuffer zbuf;
    EXPECT_TRUE(msgpack_zbuffer_init(&zbuf, 1, MSGPACK_ZBUFFER_INIT_SIZE));

    // nothing was packed: flush still has to finish an empty zlib stream
    const char* data = msgpack_zbuffer_flush(&zbuf);
    ASSERT_TRUE(data != NULL);

    z_stream stream;
    char out[1];
    memset(&stream, 0, sizeof(stream));
    ASSERT_EQ(Z_OK, inflateInit(&stream));
    stream.next_in = (Bytef*)data;
    stream.avail_in = (uInt)msgpack_zbuffer_size(&zbuf);
    stream.next_out = (Bytef*)out;
    stream.avail_out = (uInt)sizeof(out);
    EXPECT_EQ(Z_STREAM_END, inflate(&stream, Z_FINISH));
    EXPECT_EQ(0U, stream.total_out);
    inflateEnd(&stream);

    // same once the output buffer has been taken with release_buffer
    free(msgpack_zbuffer_release_buffer(&zbuf));
    EXPECT_TRUE(msgpack_zbuffer_reset(&zbuf));
    EXPECT_TRUE(msgpack_zbuffer_flush(&zbuf) != NULL);

    msgpack_zbuffer_destroy(&zbuf);
}

TEST(buffer, zbuffer_c_flush_after_failed_write)
{
    static const char payload[] = "hello, world!";
    msgpack_zbuffer zbuf;
    memset(&zbuf, 0, sizeof(zbuf));
    EXPECT_TRUE(msgpack_zbuffer_init(&zbuf, 1, MSGPACK_ZBUFFER_INIT_SIZE));
    EXPECT_EQ(0, msgpack_zbuffer_write(&zbuf, payload, sizeof(payload) - 1));
    EXPECT_TRUE(msgpack_zbuffer_flush(&zbuf) != NULL);

    // The stream is finished, so this write fails and leaves input behind.
    // Flushing again must report the error instead of expanding forever.
    EXPECT_EQ(-1, msgpack_zbuffer_write(&zbuf, payload, sizeof(payload) - 1));
    EXPECT_TRUE(msgpack_zbuffer_flush(&zbuf) == NULL);

    msgpack_zbuffer_destroy(&zbuf);
}

TEST(buffer, fbuffer_c)
{
#if defined(_MSC_VER)
    FILE* file;
    tmpfile_s(&file);
#else  // defined(_MSC_VER)
    FILE* file = tmpfile();
#endif // defined(_MSC_VER)

    void* fbuf = (void*)file;

    EXPECT_TRUE( file != NULL );
    EXPECT_EQ(0, msgpack_fbuffer_write(fbuf, "a", 1));
    EXPECT_EQ(0, msgpack_fbuffer_write(fbuf, "a", 1));
    EXPECT_EQ(0, msgpack_fbuffer_write(fbuf, "a", 1));

    fflush(file);
    rewind(file);
    for (size_t i=0; i < 3; ++i) {
        int ch = fgetc(file);
        EXPECT_TRUE(ch != EOF);
        EXPECT_EQ('a', (char) ch);
    }
    EXPECT_EQ(EOF, fgetc(file));
    fclose(file);
}

TEST(buffer, fbuffer_c_empty_write)
{
#if defined(_MSC_VER)
    FILE* file;
    tmpfile_s(&file);
#else  // defined(_MSC_VER)
    FILE* file = tmpfile();
#endif // defined(_MSC_VER)
    ASSERT_TRUE(file != NULL);

    EXPECT_EQ(0, msgpack_fbuffer_write(file, "", 0));

    msgpack_packer pk;
    msgpack_packer_init(&pk, file, msgpack_fbuffer_write);
    EXPECT_EQ(0, msgpack_pack_str(&pk, 0));
    EXPECT_EQ(0, msgpack_pack_str_body(&pk, "", 0));

    fflush(file);
    rewind(file);
    EXPECT_EQ(0xa0, fgetc(file));
    EXPECT_EQ(EOF, fgetc(file));
    fclose(file);
}

TEST(buffer, sbuffer_c)
{
    msgpack_sbuffer *sbuf;
    char *data;

    sbuf = msgpack_sbuffer_new();
    EXPECT_TRUE(sbuf != NULL);
    EXPECT_EQ(0, msgpack_sbuffer_write(sbuf, "a", 1));
    EXPECT_EQ(0, msgpack_sbuffer_write(sbuf, "b", 1));
    EXPECT_EQ(0, msgpack_sbuffer_write(sbuf, "c", 1));
    EXPECT_EQ(0, msgpack_sbuffer_write(sbuf, "", 0));
    EXPECT_EQ(3U, sbuf->size);
    EXPECT_EQ(0, memcmp(sbuf->data, "abc", 3));
    data = msgpack_sbuffer_release(sbuf);
    EXPECT_EQ(0, memcmp(data, "abc", 3));
    EXPECT_EQ(0U, sbuf->size);
    EXPECT_TRUE(sbuf->data == NULL);

    free(data);
    msgpack_sbuffer_free(sbuf);
}

TEST(buffer, sbuffer_c_empty_write)
{
    msgpack_sbuffer sbuf;
    msgpack_sbuffer_init(&sbuf);

    // nothing is allocated yet: data is NULL
    EXPECT_EQ(0, msgpack_sbuffer_write(&sbuf, "", 0));
    EXPECT_EQ(0U, sbuf.size);
    EXPECT_TRUE(sbuf.data == NULL);

    // release() leaves data NULL again
    EXPECT_EQ(0, msgpack_sbuffer_write(&sbuf, "a", 1));
    free(msgpack_sbuffer_release(&sbuf));
    EXPECT_EQ(0, msgpack_sbuffer_write(&sbuf, "", 0));
    EXPECT_EQ(0U, sbuf.size);
    EXPECT_TRUE(sbuf.data == NULL);

    msgpack_sbuffer_destroy(&sbuf);
}

TEST(buffer, sbuffer_c_size_overflow)
{
    msgpack_sbuffer *sbuf;

    sbuf = msgpack_sbuffer_new();
    EXPECT_TRUE(sbuf != NULL);
    EXPECT_EQ(0, msgpack_sbuffer_write(sbuf, "0123456789abcdef", 16));
    /* size + len must not wrap around: the write has to be rejected */
    EXPECT_EQ(-1, msgpack_sbuffer_write(sbuf, "a", (size_t)-1 - 8));
    EXPECT_EQ(16U, sbuf->size);
    EXPECT_EQ(0, memcmp(sbuf->data, "0123456789abcdef", 16));

    msgpack_sbuffer_free(sbuf);
}

TEST(buffer, vrefbuffer_c)
{
    const char *raw = "I was about to sail away in a junk,"
                      "When suddenly I heard"
                      "The sound of stamping and singing on the bank--"
                      "It was you and your friends come to bid me farewell."
                      "The Peach Flower Lake is a thousand fathoms deep,"
                      "But it cannot compare, O Wang Lun,"
                      "With the depth of your love for me.";
    const size_t rawlen = strlen(raw);
    msgpack_vrefbuffer *vbuf;
    const int ref_size = 24, chunk_size = 128;
    size_t slices[] = {0, 9, 10,
                    MSGPACK_VREFBUFFER_REF_SIZE,
                    MSGPACK_VREFBUFFER_REF_SIZE + 1,
                    ref_size, chunk_size + 1};
    size_t iovcnt;
    const msgpack_iovec *iov;
    size_t len = 0, i;
    char *buf;

    vbuf = msgpack_vrefbuffer_new(ref_size, 0);
    for (i = 0; i < sizeof(slices) / sizeof(slices[0]); i++) {
        msgpack_vrefbuffer_write(vbuf, raw + len, slices[i]);
        len += slices[i];
    }
    EXPECT_LT(len, rawlen);
    iov = msgpack_vrefbuffer_vec(vbuf);
    iovcnt = msgpack_vrefbuffer_veclen(vbuf);

    buf = (char *)malloc(rawlen);
#if HAVE_SYS_UIO_H
    {
        int fd;
        char filename[] = "/tmp/mp.XXXXXX";

        fd = mkstemp(filename);
        EXPECT_LT(0, fd);
        writev(fd, iov, (int)iovcnt);
        len = (size_t)lseek(fd, 0, SEEK_END);
        lseek(fd, 0, SEEK_SET);
        read(fd, buf, len);
        EXPECT_EQ(0, memcmp(buf, raw, len));
        close(fd);
        unlink(filename);
    }
#else
    {
        len = 0;
        for (i = 0; i < iovcnt; i++)
        {
            EXPECT_LT(len, rawlen);
            memcpy(buf + len, iov[i].iov_base, iov[i].iov_len);
            len += iov[i].iov_len;
        }
        EXPECT_EQ(0, memcmp(buf, raw, len));
    }
#endif
    free(buf);
    msgpack_vrefbuffer_free(vbuf);
}

TEST(buffer, vrefbuffer_c_migrate_grows_destination)
{
    static const char payload[64] = "payload";
    msgpack_vrefbuffer a, b;
    msgpack_vrefbuffer *vbuf, *to;
    const msgpack_iovec *iov;
    size_t i;

    EXPECT_TRUE(msgpack_vrefbuffer_init(&a, 0, 0));
    EXPECT_TRUE(msgpack_vrefbuffer_init(&b, 0, 0));
    for (i = 0; i < 20; ++i) {
        EXPECT_EQ(0, msgpack_vrefbuffer_append_ref(&a, payload, sizeof(payload)));
        EXPECT_EQ(0, msgpack_vrefbuffer_append_ref(&b, payload, sizeof(payload)));
    }

    /* Migrate into the buffer whose iovec array sits higher in memory.
     * With that layout a check against vbuf->end instead of to->end never
     * grows `to`, although it has no room for the 20 incoming iovecs. */
    vbuf = &a;
    to = &b;
    if ((uintptr_t)a.array > (uintptr_t)b.array) {
        vbuf = &b;
        to = &a;
    }

    EXPECT_EQ(0, msgpack_vrefbuffer_migrate(vbuf, to));
    EXPECT_EQ(0U, msgpack_vrefbuffer_veclen(vbuf));
    EXPECT_EQ(40U, msgpack_vrefbuffer_veclen(to));
    EXPECT_TRUE(to->tail <= to->end);
    iov = msgpack_vrefbuffer_vec(to);
    for (i = 0; i < 40; ++i) {
        EXPECT_EQ((const void*)payload, (const void*)iov[i].iov_base);
        EXPECT_EQ(sizeof(payload), iov[i].iov_len);
    }

    msgpack_vrefbuffer_destroy(&a);
    msgpack_vrefbuffer_destroy(&b);
}

TEST(buffer, vrefbuffer_c_clear_after_migrate)
{
    char payload[256];
    msgpack_vrefbuffer small, big;
    const msgpack_vrefbuffer_chunk* small_chunk;
    const msgpack_iovec *iov;

    memset(payload, 'a', sizeof(payload));

    /* The source's chunks are smaller than the destination's chunk_size. */
    EXPECT_TRUE(msgpack_vrefbuffer_init(&small, 0, 64));
    EXPECT_TRUE(msgpack_vrefbuffer_init(&big, 0, 0));
    EXPECT_EQ(0, msgpack_vrefbuffer_append_copy(&small, payload, 8));
    small_chunk = small.inner_buffer.head;

    EXPECT_EQ(0, msgpack_vrefbuffer_migrate(&small, &big));

    /* clear keeps only the head chunk and treats it as big.chunk_size
     * bytes, so the head must still be one of big's own chunks. */
    msgpack_vrefbuffer_clear(&big);
    ASSERT_NE(small_chunk, big.inner_buffer.head);

    EXPECT_EQ(0, msgpack_vrefbuffer_append_copy(&big, payload, sizeof(payload)));
    EXPECT_EQ(1U, msgpack_vrefbuffer_veclen(&big));
    iov = msgpack_vrefbuffer_vec(&big);
    EXPECT_EQ(sizeof(payload), iov[0].iov_len);
    EXPECT_EQ(0, memcmp(payload, iov[0].iov_base, sizeof(payload)));

    msgpack_vrefbuffer_destroy(&small);
    msgpack_vrefbuffer_destroy(&big);
}
