#include <msgpack.hpp>

#define BOOST_TEST_MODULE security_fixes
#include <boost/test/unit_test.hpp>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstring>
#include <limits>
#include <new>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#if MSGPACK_CPP_VERSION > 201703
#include <span>
#endif // MSGPACK_CPP_VERSION > 201703

// Regression tests for memory-safety / correctness fixes.
// See the audit that accompanied the msgpack_unpacker_expand_buffer overflow fix.

// A1: convert of an empty msgpack array into a C array must not dereference a
// null/oversized pointer. size < N leaves the remaining elements untouched;
// size > N throws.
BOOST_AUTO_TEST_CASE(carray_empty_array_no_crash)
{
    msgpack::object_handle oh = msgpack::unpack("\x90", 1); // empty fixarray
    int v[3] = {7, 8, 9};
    oh.get().convert(v); // must not crash
    BOOST_CHECK_EQUAL(v[0], 7);

    msgpack::object_handle oh2 = msgpack::unpack("\x94\x01\x02\x03\x04", 5); // 4 elems
    int v2[3];
    BOOST_CHECK_THROW(oh2.get().convert(v2), msgpack::type_error);
}

// A2: convert of an empty array into msgpack::type::tuple must not dereference
// a null pointer (the N==1 base specialization was missing the size guard).
BOOST_AUTO_TEST_CASE(msgpack_tuple_convert_empty_array)
{
    msgpack::object_handle oh = msgpack::unpack("\x90", 1);
    msgpack::type::tuple<int> t;
    oh.get().convert(t); // must not crash
    BOOST_CHECK(true);
}

// A3: as<tuple> on an array shorter than the tuple must throw, not read OOB
// (index computation size - sizeof...(Args) - 1 used to underflow).
BOOST_AUTO_TEST_CASE(tuple_as_short_array_throws)
{
    using tp = std::chrono::system_clock::time_point;
    const char b[] = "\x91\x01"; // [1]
    msgpack::object_handle oh = msgpack::unpack(b, 2);
    BOOST_CHECK_THROW((oh.get().as<std::tuple<tp, tp, tp> >()), msgpack::type_error);
    BOOST_CHECK_THROW((oh.get().as<msgpack::type::tuple<tp, tp, tp> >()), msgpack::type_error);
}

// A4: converting a short STR into std::array<char, N> must copy only str.size
// bytes, not N (which over-read the source).
BOOST_AUTO_TEST_CASE(array_char_str_no_overread)
{
    msgpack::sbuffer sb;
    msgpack::pack(sb, std::string("ab"));
    msgpack::object_handle oh = msgpack::unpack(sb.data(), sb.size());
    std::array<char, 8> a;
    a.fill('Z');
    oh.get().convert(a);
    BOOST_CHECK_EQUAL(a[0], 'a');
    BOOST_CHECK_EQUAL(a[1], 'b');
    BOOST_CHECK_EQUAL(a[2], 'Z'); // untouched
}

// A5: as<std::array<T, N>> reads exactly N elements through as_impl, so a wire
// array shorter than N (or empty) must throw instead of reading past the end.
BOOST_AUTO_TEST_CASE(array_as_short_array_throws)
{
    using tp = std::chrono::system_clock::time_point;
    msgpack::object_handle oh0 = msgpack::unpack("\x90", 1); // [] -> would deref null
    BOOST_CHECK_THROW((oh0.get().as<std::array<tp, 2> >()), msgpack::type_error);

    const char b1[] = "\x91\xd6\xff\x00\x00\x00\x00"; // [ts32] -> would read ptr[1..2]
    msgpack::object_handle oh1 = msgpack::unpack(b1, sizeof(b1) - 1);
    BOOST_CHECK_THROW((oh1.get().as<std::array<tp, 3> >()), msgpack::type_error);
}

// B1: moving a (v2) unpacker must not leave the parser referencing the
// moved-from object's buffer hook.
BOOST_AUTO_TEST_CASE(unpacker_move_buffer_hook)
{
    msgpack::unpacker u1(MSGPACK_NULLPTR, MSGPACK_NULLPTR, 64);
    msgpack::unpacker u2(std::move(u1));
    const char m[] = "\x92\xa3" "abc"; // array(2) + referencing str, 2nd elem missing
    u2.reserve_buffer(5);
    std::memcpy(u2.buffer(), m, 5);
    u2.buffer_consumed(5);
    msgpack::object_handle oh;
    u2.next(oh);
    u2.reserve_buffer(1 << 20); // exercises the referenced-buffer hook
    BOOST_CHECK(true);

    // move-assignment and self-move-assignment
    msgpack::unpacker u3(MSGPACK_NULLPTR, MSGPACK_NULLPTR, 64);
    u3 = std::move(u2);
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wself-move"
#endif
    u3 = std::move(u3); // self-move must not crash
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
    BOOST_CHECK(true);
}

// B2: zone move-assignment must run finalizers before freeing chunks.
BOOST_AUTO_TEST_CASE(zone_move_assignment)
{
    msgpack::zone z1;
    z1.allocate<std::string>("a fairly long string that lives in the chunk");
    msgpack::zone z2;
    z1 = std::move(z2); // must not use-after-free
    BOOST_CHECK(true);
}

// B4: vrefbuffer::migrate must grow the destination iovec array when needed.
BOOST_AUTO_TEST_CASE(vrefbuffer_migrate)
{
    // Use distinct 256-byte buffers so each write becomes its own iovec and
    // fills the initial iovec array of both buffers, forcing migrate() to grow
    // the destination array.
    std::vector<std::string> bufs;
    for (std::size_t i = 0; i < 8; ++i) bufs.push_back(std::string(256, static_cast<char>('a' + i)));
    msgpack::vrefbuffer from;
    msgpack::vrefbuffer to;
    for (std::size_t i = 0; i < 4; ++i) from.write(bufs[i].data(), bufs[i].size());
    for (std::size_t i = 4; i < 8; ++i) to.write(bufs[i].data(), bufs[i].size());
    const size_t from_n = from.vector_size();
    const size_t to_n = to.vector_size();
    from.migrate(&to); // must not overflow to's iovec array
    BOOST_CHECK_EQUAL(to.vector_size(), from_n + to_n);
}

// B5: an impossibly large zone allocation must throw, not wrap the malloc size.
BOOST_AUTO_TEST_CASE(zone_allocate_overflow)
{
    msgpack::zone z;
    BOOST_CHECK_THROW(
        z.allocate_no_align(std::numeric_limits<std::size_t>::max() - 4),
        std::bad_alloc);
}

// B6: vrefbuffer::clear keeps only the head chunk and treats it as
// m_chunk_size bytes, so after migrate the head must still be one of the
// destination's own chunks, not a smaller chunk taken from the source.
BOOST_AUTO_TEST_CASE(vrefbuffer_clear_after_migrate)
{
    const std::string payload(256, 'a');
    msgpack::vrefbuffer from(MSGPACK_VREFBUFFER_REF_SIZE, 64);
    msgpack::vrefbuffer to;
    from.append_copy(payload.data(), 8);
    const void* from_chunk = from.vector()[0].iov_base;

    from.migrate(&to);
    to.clear();

    to.append_copy(payload.data(), 1);
    BOOST_REQUIRE(to.vector()[0].iov_base != from_chunk);
    to.append_copy(payload.data() + 1, payload.size() - 1);
    BOOST_REQUIRE_EQUAL(to.vector_size(), 1u);
    BOOST_CHECK_EQUAL(to.vector()[0].iov_len, payload.size());
    BOOST_CHECK(std::memcmp(to.vector()[0].iov_base, payload.data(), payload.size()) == 0);
}

// C1: ext_ref comparison must include the whole payload (used to drop the last
// byte via memcmp(..., m_size)).
BOOST_AUTO_TEST_CASE(ext_ref_full_payload_compare)
{
    char ba[] = {7, 'x', 'y', 'A'};
    char bb[] = {7, 'x', 'y', 'B'};
    msgpack::type::ext_ref ra(ba, sizeof(ba));
    msgpack::type::ext_ref rb(bb, sizeof(bb));
    BOOST_CHECK(!(ra == rb));
    BOOST_CHECK(ra != rb);
    BOOST_CHECK((ra < rb) || (rb < ra));
}

// C2: array_ref<T[N]> relational operators must compare element-wise.
BOOST_AUTO_TEST_CASE(array_ref_carray_compare)
{
    int x[3] = {1, 2, 3};
    int y[3] = {1, 2, 4};
    msgpack::type::array_ref<int[3]> rx = msgpack::type::make_array_ref(x);
    msgpack::type::array_ref<int[3]> ry = msgpack::type::make_array_ref(y);
    BOOST_CHECK(rx == rx);
    BOOST_CHECK(rx != ry);
    BOOST_CHECK(rx < ry);
    BOOST_CHECK(ry > rx);
    BOOST_CHECK(rx <= rx);
    BOOST_CHECK(ry >= rx);
}

// C3: v1 unpacker must enforce the str limit even on the reference path.
BOOST_AUTO_TEST_CASE(v1_unpacker_reference_path_limit)
{
    msgpack::sbuffer sb;
    msgpack::pack(sb, std::string("0123456789"));
    // array, map, str=2, ...
    msgpack::v1::unpacker u(MSGPACK_NULLPTR, MSGPACK_NULLPTR, 64,
                            msgpack::unpack_limit(0xffffffff, 0xffffffff, 2));
    u.reserve_buffer(sb.size());
    std::memcpy(u.buffer(), sb.data(), sb.size());
    u.buffer_consumed(sb.size());
    msgpack::object_handle oh;
    BOOST_CHECK_THROW(u.next(oh), msgpack::str_size_overflow);
}

// D1: v4raw_ref relational operators must not hand memcmp a null pointer.
// An empty fixstr decodes to via.str.ptr == MSGPACK_NULLPTR, so comparing two
// such refs called memcmp(NULL, NULL, 0); operator== was already guarded.
BOOST_AUTO_TEST_CASE(v4raw_ref_empty_compare)
{
    msgpack::object_handle oh1 = msgpack::unpack("\xa0", 1); // empty fixstr
    msgpack::object_handle oh2 = msgpack::unpack("\xa0", 1);
    BOOST_CHECK(oh1.get().via.str.size == 0);

    msgpack::type::v4raw_ref a = oh1.get().as<msgpack::type::v4raw_ref>();
    msgpack::type::v4raw_ref b = oh2.get().as<msgpack::type::v4raw_ref>();
    BOOST_CHECK(a == b);
    BOOST_CHECK(!(a != b));
    BOOST_CHECK(!(a < b));
    BOOST_CHECK(!(a > b));
}

// D2: converting a zero-length str or bin into a fixed-size destination must
// not hand memcpy a null source. The v1 unpacker reports an empty str or bin
// as a null pointer, as does an object built by hand.
BOOST_AUTO_TEST_CASE(carray_empty_payload_null_ptr)
{
    msgpack::object str_obj;
    str_obj.type = msgpack::type::STR;
    str_obj.via.str.ptr = MSGPACK_NULLPTR;
    str_obj.via.str.size = 0;

    msgpack::object bin_obj;
    bin_obj.type = msgpack::type::BIN;
    bin_obj.via.bin.ptr = MSGPACK_NULLPTR;
    bin_obj.via.bin.size = 0;

    char c[4] = {'a', 'b', 'c', 'd'};
    str_obj.convert(c);
    BOOST_CHECK_EQUAL(c[0], '\0');
    bin_obj.convert(c);

    unsigned char u[4] = {1, 2, 3, 4};
    str_obj.convert(u);
    BOOST_CHECK_EQUAL(u[0], '\0');
    bin_obj.convert(u);

    std::array<char, 4> ac;
    ac.fill('x');
    str_obj.convert(ac);
    bin_obj.convert(ac);
    BOOST_CHECK_EQUAL(ac[0], 'x');

    std::array<unsigned char, 4> au;
    au.fill(1);
    str_obj.convert(au);
    bin_obj.convert(au);
    BOOST_CHECK_EQUAL(au[0], 1);

#if MSGPACK_CPP_VERSION >= 201703
    std::byte b[4] = {};
    str_obj.convert(b);
    BOOST_CHECK(b[0] == std::byte{'\0'});
    bin_obj.convert(b);
#endif // MSGPACK_CPP_VERSION >= 201703
}

// D3: copying an empty ext_ref must not leave the copy pointing into the
// source object. m_ptr used to alias the source's own m_size, so the copy
// read freed memory once the source was gone.
BOOST_AUTO_TEST_CASE(ext_ref_empty_copy_does_not_alias_source)
{
    alignas(msgpack::type::ext_ref) unsigned char storage[sizeof(msgpack::type::ext_ref)];
    msgpack::type::ext_ref* src = new (storage) msgpack::type::ext_ref();
    msgpack::type::ext_ref copied(*src);
    msgpack::type::ext_ref assigned;
    assigned = *src;
    src->~ext_ref();
    std::memset(storage, 0x7f, sizeof(storage));

    msgpack::type::ext_ref empty;
    BOOST_CHECK_EQUAL(copied.size(), 0u);
    BOOST_CHECK_EQUAL(copied.type(), 0);
    BOOST_CHECK(copied == empty);
    BOOST_CHECK_EQUAL(assigned.size(), 0u);
    BOOST_CHECK_EQUAL(assigned.type(), 0);
    BOOST_CHECK(assigned == empty);

    std::vector<msgpack::type::ext_ref> v;
    v.push_back(msgpack::type::ext_ref());
    v.push_back(msgpack::type::ext_ref());
    BOOST_CHECK(v[0] == empty);
    BOOST_CHECK(v[1] == empty);
}

// D4: converting an empty array into a std::vector<bool> must clear the
// destination. resize() sat inside the size > 0 branch, so a vector reused
// across messages kept the elements decoded from the previous one.
BOOST_AUTO_TEST_CASE(vector_bool_empty_array_clears_destination)
{
    msgpack::object_handle filled = msgpack::unpack("\x93\xc3\xc2\xc3", 4); // [true, false, true]
    std::vector<bool> v;
    filled.get().convert(v);
    BOOST_CHECK_EQUAL(v.size(), 3ul);

    msgpack::object_handle empty = msgpack::unpack("\x90", 1); // empty fixarray
    empty.get().convert(v);
    BOOST_CHECK(v.empty());
}

// D5: stringizing a STR that carries a control byte must leave the destination
// stream alone. setfill() is not part of fmtflags, so restoring only the flags
// left the caller's fill character set to zero, and a caller that had set
// showbase got a corrupted escape sequence.
BOOST_AUTO_TEST_CASE(stringize_control_byte_leaves_stream_state_alone)
{
    msgpack::object_handle oh = msgpack::unpack("\xa3\x61\x01\x62", 4); // "a\x01b"

    std::ostringstream os;
    os << oh.get();
    BOOST_CHECK_EQUAL(os.str(), "\"a\\u0001b\"");
    BOOST_CHECK_EQUAL(os.fill(), ' ');

    std::ostringstream decorated;
    decorated << std::showbase << std::uppercase;
    decorated << oh.get();
    BOOST_CHECK_EQUAL(decorated.str(), "\"a\\u0001b\"");

    // adjustfield is part of fmtflags, but the old code set width/fill after
    // saving them, so std::left padded the escape on the right and emitted
    // \u1000 for 0x01. Unformatted output ignores adjustfield entirely.
    std::ostringstream left;
    left << std::left;
    left << oh.get();
    BOOST_CHECK_EQUAL(left.str(), "\"a\\u0001b\"");
}


// D6: an empty std::vector<char>/<unsigned char>/<std::byte>,
// std::array<std::byte, N> or std::span<byte-like> published as a BIN object
// must carry a null data pointer. The assignment sat inside the size != 0
// branch, so an object reused for a second payload kept the first payload's
// pointer and a freshly built one carried whatever its union happened to hold.
namespace {

template <typename T>
void check_empty_bin_pointer(const T& empty)
{
    static const char stale[] = "stale";

    msgpack::object o;
    o.type = msgpack::type::BIN;
    o.via.bin.ptr = stale;
    o.via.bin.size = sizeof(stale) - 1;
    msgpack::operator<<(o, empty);
    BOOST_CHECK_EQUAL(o.via.bin.size, 0u);
    BOOST_CHECK(o.via.bin.ptr == MSGPACK_NULLPTR);

    msgpack::zone z;
    msgpack::object::with_zone oz(z);
    oz.type = msgpack::type::BIN;
    oz.via.bin.ptr = stale;
    oz.via.bin.size = sizeof(stale) - 1;
    msgpack::operator<<(oz, empty);
    BOOST_CHECK_EQUAL(oz.via.bin.size, 0u);
    BOOST_CHECK(oz.via.bin.ptr == MSGPACK_NULLPTR);
}

} // namespace

BOOST_AUTO_TEST_CASE(empty_bin_adaptors_null_the_data_pointer)
{
    check_empty_bin_pointer(std::vector<char>());
    check_empty_bin_pointer(std::vector<unsigned char>());

#if MSGPACK_CPP_VERSION >= 201703
    check_empty_bin_pointer(std::vector<std::byte>());
    check_empty_bin_pointer(std::array<std::byte, 0>());
#endif // MSGPACK_CPP_VERSION >= 201703

#if MSGPACK_CPP_VERSION > 201703
    check_empty_bin_pointer(std::span<char>());
    check_empty_bin_pointer(std::span<const char>());
    check_empty_bin_pointer(std::span<unsigned char>());
    check_empty_bin_pointer(std::span<std::byte>());
#endif // MSGPACK_CPP_VERSION > 201703
}
