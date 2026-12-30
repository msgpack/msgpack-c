#include <msgpack.h>

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wconversion"
#endif //defined(__GNUC__)

#include <gtest/gtest.h>

#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif //defined(__GNUC__)

#include <stdio.h>

TEST(pack, num)
{
    msgpack_sbuffer* sbuf = msgpack_sbuffer_new();
    msgpack_packer* pk = msgpack_packer_new(sbuf, msgpack_sbuffer_write);

    EXPECT_EQ(0, msgpack_pack_int(pk, 1));

    msgpack_sbuffer_free(sbuf);
    msgpack_packer_free(pk);
}


TEST(pack, array)
{
    msgpack_sbuffer* sbuf = msgpack_sbuffer_new();
    msgpack_packer* pk = msgpack_packer_new(sbuf, msgpack_sbuffer_write);

    EXPECT_EQ(0, msgpack_pack_array(pk, 3));
    EXPECT_EQ(0, msgpack_pack_int(pk, 1));
    EXPECT_EQ(0, msgpack_pack_int(pk, 2));
    EXPECT_EQ(0, msgpack_pack_int(pk, 3));

    msgpack_sbuffer_free(sbuf);
    msgpack_packer_free(pk);
}


TEST(unpack, sequence)
{
    msgpack_sbuffer* sbuf = msgpack_sbuffer_new();
    msgpack_packer* pk = msgpack_packer_new(sbuf, msgpack_sbuffer_write);

    EXPECT_EQ(0, msgpack_pack_int(pk, 1));
    EXPECT_EQ(0, msgpack_pack_int(pk, 2));
    EXPECT_EQ(0, msgpack_pack_int(pk, 3));

    msgpack_packer_free(pk);

    msgpack_unpack_return success;
    size_t offset = 0;

    msgpack_unpacked msg;
    msgpack_unpacked_init(&msg);

    success = msgpack_unpack_next(&msg, sbuf->data, sbuf->size, &offset);
    EXPECT_EQ(MSGPACK_UNPACK_SUCCESS, success);
    EXPECT_EQ(MSGPACK_OBJECT_POSITIVE_INTEGER, msg.data.type);
    EXPECT_EQ(1u, msg.data.via.u64);

    success = msgpack_unpack_next(&msg, sbuf->data, sbuf->size, &offset);
    EXPECT_EQ(MSGPACK_UNPACK_SUCCESS, success);
    EXPECT_EQ(MSGPACK_OBJECT_POSITIVE_INTEGER, msg.data.type);
    EXPECT_EQ(2u, msg.data.via.u64);

    success = msgpack_unpack_next(&msg, sbuf->data, sbuf->size, &offset);
    EXPECT_EQ(MSGPACK_UNPACK_SUCCESS, success);
    EXPECT_EQ(MSGPACK_OBJECT_POSITIVE_INTEGER, msg.data.type);
    EXPECT_EQ(3u, msg.data.via.u64);

    success = msgpack_unpack_next(&msg, sbuf->data, sbuf->size, &offset);
    EXPECT_EQ(MSGPACK_UNPACK_CONTINUE, success);

    msgpack_sbuffer_free(sbuf);
    msgpack_unpacked_destroy(&msg);
}

static void expect_bounded_incomplete_container(const char* data, size_t size)
{
    // Room for every element the input could hold fits in the first chunk. A
    // larger allocation adds a bigger chunk and leaves a bigger remainder.
    msgpack_unpacked msg;
    msgpack_unpacked_init(&msg);
    size_t offset = 0;
    EXPECT_EQ(MSGPACK_UNPACK_CONTINUE,
              msgpack_unpack_next(&msg, data, size, &offset));
    ASSERT_TRUE(msg.zone != NULL);
    EXPECT_LE(msg.zone->chunk_list.free, static_cast<size_t>(MSGPACK_ZONE_CHUNK_SIZE));
    msgpack_unpacked_destroy(&msg);

    msgpack_zone* zone = msgpack_zone_new(MSGPACK_ZONE_CHUNK_SIZE);
    ASSERT_TRUE(zone != NULL);
    msgpack_object obj;
    offset = 0;
    EXPECT_EQ(MSGPACK_UNPACK_CONTINUE,
              msgpack_unpack(data, size, &offset, zone, &obj));
    EXPECT_LE(zone->chunk_list.free, static_cast<size_t>(MSGPACK_ZONE_CHUNK_SIZE));
    msgpack_zone_free(zone);
}

// 100000 elements stays within the optional compile-time limits used in CI.
TEST(unpack, oversized_array32_is_bounded_by_input)
{
    const char data[] = "\xdd\x00\x01\x86\xa0\xff\xff\xff\x03";
    expect_bounded_incomplete_container(data, sizeof(data) - 1);
}

TEST(unpack, oversized_map32_is_bounded_by_input)
{
    const char data[] = "\xdf\x00\x01\x86\xa0\xff\xff\xff\x03";
    expect_bounded_incomplete_container(data, sizeof(data) - 1);
}

TEST(pack, insufficient)
{
    msgpack_sbuffer* sbuf = msgpack_sbuffer_new();
    msgpack_packer* pk = msgpack_packer_new(sbuf, msgpack_sbuffer_write);

    EXPECT_EQ(0, msgpack_pack_int(pk, 255)); // uint8 (2bytes)

    msgpack_unpack_return success;
    size_t offset = 0;

    msgpack_unpacked msg;
    msgpack_unpacked_init(&msg);

    success = msgpack_unpack_next(&msg, sbuf->data, 1, &offset);
    EXPECT_EQ(MSGPACK_UNPACK_CONTINUE, success);
    EXPECT_EQ(1u, offset);

    msgpack_unpacked_destroy(&msg);

    msgpack_sbuffer_free(sbuf);
    msgpack_packer_free(pk);
}
