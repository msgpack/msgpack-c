#include <msgpack.hpp>

#define BOOST_TEST_MODULE limit
#include <boost/test/unit_test.hpp>

#include <sstream>

BOOST_AUTO_TEST_CASE(unpack_array_no_over)
{
    std::stringstream ss;
    std::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    msgpack::pack(ss, v);
    try {
        msgpack::object_handle oh =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(3, 0, 0, 0, 0));
        BOOST_CHECK(true);
    }
    catch(msgpack::array_size_overflow const&) {
        BOOST_CHECK(false);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_array_over)
{
    std::stringstream ss;
    std::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    msgpack::pack(ss, v);
    try {
        msgpack::object_handle oh =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(2, 0, 0, 0, 0));
        BOOST_CHECK(false);
    }
    catch(msgpack::array_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_map_no_over)
{
    std::stringstream ss;
    std::map<int, int> m;
    m[1] = 1;
    m[2] = 2;
    m[3] = 3;
    msgpack::pack(ss, m);
    try {
        msgpack::object_handle oh =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(0, 3, 0, 0, 0));
        BOOST_CHECK(true);
    }
    catch(msgpack::map_size_overflow const&) {
        BOOST_CHECK(false);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_map_over)
{
    std::stringstream ss;
    std::map<int, int> m;
    m[1] = 1;
    m[2] = 2;
    m[3] = 3;
    msgpack::pack(ss, m);
    try {
        msgpack::object_handle oh =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(0, 2, 0, 0, 0));
        BOOST_CHECK(false);
    }
    catch(msgpack::map_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_str_no_over)
{
    std::stringstream ss;
    std::string s("123");
    msgpack::pack(ss, s);
    try {
        msgpack::object_handle oh =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(0, 0, 3, 0, 0));
        BOOST_CHECK(true);
    }
    catch(msgpack::str_size_overflow const&) {
        BOOST_CHECK(false);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_str_over)
{
    std::stringstream ss;
    std::string s("123");
    msgpack::pack(ss, s);
    try {
        msgpack::object_handle oh =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(0, 0, 2, 0, 0));
        BOOST_CHECK(false);
    }
    catch(msgpack::str_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_bin_no_over)
{
    std::stringstream ss;
    std::vector<char> v;
    v.push_back('1');
    v.push_back('2');
    v.push_back('3');
    msgpack::pack(ss, v);
    try {
        msgpack::object_handle oh =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(0, 0, 0, 3, 0));
        BOOST_CHECK(true);
    }
    catch(msgpack::bin_size_overflow const&) {
        BOOST_CHECK(false);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_bin_over)
{
    std::stringstream ss;
    std::vector<char> v;
    v.push_back('1');
    v.push_back('2');
    v.push_back('3');
    msgpack::pack(ss, v);
    try {
        msgpack::object_handle oh =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(0, 0, 0, 2, 0));
        BOOST_CHECK(false);
    }
    catch(msgpack::bin_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_ext_no_over)
{
    std::stringstream ss;
    msgpack::packer<std::stringstream> packer(ss);
    char const buf [] = { 1, 2, 3 };
    packer.pack_ext(sizeof(buf), 1);
    packer.pack_ext_body(buf, sizeof(buf));
    try {
        msgpack::object_handle oh =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(0, 0, 0, 0, 3+1));
        BOOST_CHECK(true);
    }
    catch(msgpack::ext_size_overflow const&) {
        BOOST_CHECK(false);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_ext_over)
{
    std::stringstream ss;
    msgpack::packer<std::stringstream> packer(ss);
    char const buf [] = { 1, 2, 3 };
    packer.pack_ext(sizeof(buf), 1);
    packer.pack_ext_body(buf, sizeof(buf));
    try {
        msgpack::object_handle oh =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(0, 0, 0, 0, 2+1));
        BOOST_CHECK(false);
    }
    catch(msgpack::ext_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_ext_over_32_bit)
{
    if (sizeof(std::size_t) == 4) {
        char const buf [] = {
            static_cast<char>(0xc9u),
            static_cast<char>(0xffu),
            static_cast<char>(0xffu),
            static_cast<char>(0xffu),
            static_cast<char>(0xffu),
            static_cast<char>(0x01u),
        };
        try {
            msgpack::object_handle unp;
            msgpack::unpack(unp, buf, sizeof(buf), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                            msgpack::unpack_limit(0, 0, 0, 0, 0xffffffff));
            BOOST_CHECK(false);
        }
        catch(msgpack::ext_size_overflow const&) {
            BOOST_CHECK(true);
        }
        catch(...) {
            BOOST_CHECK(false);
        }
    }
}

BOOST_AUTO_TEST_CASE(unpack_ext_no_over_64_bit)
{
    if (sizeof(std::size_t) == 8) {
        char const buf [] = {
            static_cast<char>(0xc9u),
            static_cast<char>(0xffu),
            static_cast<char>(0xffu),
            static_cast<char>(0xffu),
            static_cast<char>(0xffu),
            static_cast<char>(0x01u),
        };
        try {
            msgpack::object_handle unp;
            msgpack::unpack(unp, buf, sizeof(buf), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                            msgpack::unpack_limit(0, 0, 0, 0, 0xffffffff));
            BOOST_CHECK(false);
        }
        catch(msgpack::ext_size_overflow const&) {
            BOOST_CHECK(false);
        }
        catch(msgpack::insufficient_bytes const&) {
            BOOST_CHECK(true);
        }
        catch(...) {
            BOOST_CHECK(false);
        }
    }
}

BOOST_AUTO_TEST_CASE(unpack_depth_no_over)
{
    std::stringstream ss;
    std::vector<int> inner;
    inner.push_back(1);
    std::vector<std::vector<int> > outer;
    outer.push_back(inner);
    msgpack::pack(ss, outer);
    try {
        msgpack::object_handle unp;
        msgpack::unpack(unp, ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(1, 0, 0, 0, 0, 2));
        BOOST_CHECK(true);
    }
    catch(msgpack::depth_size_overflow const&) {
        BOOST_CHECK(false);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_depth_over)
{
    std::stringstream ss;
    std::vector<int> inner;
    inner.push_back(1);
    std::vector<std::vector<int> > outer;
    outer.push_back(inner);
    msgpack::pack(ss, outer);
    try {
        msgpack::object_handle unp;
        msgpack::unpack(unp, ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(1, 0, 0, 0, 0, 1));
        BOOST_CHECK(false);
    }
    catch(msgpack::depth_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}



#if !defined(MSGPACK_USE_CPP03)

BOOST_AUTO_TEST_CASE(unpack_array_over_cpp11_no_off_no_ref)
{
    std::stringstream ss;
    std::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    msgpack::pack(ss, v);
    try {
        msgpack::object_handle unp =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                            msgpack::unpack_limit(2, 0, 0, 0, 0));
        BOOST_CHECK(false);
    }
    catch(msgpack::array_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_array_over_cpp11_no_off_ref)
{
    std::stringstream ss;
    std::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    msgpack::pack(ss, v);
    try {
        bool ref;
        msgpack::object_handle unp =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), ref, MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                            msgpack::unpack_limit(2, 0, 0, 0, 0));
        BOOST_CHECK(false);
    }
    catch(msgpack::array_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_array_over_cpp11_off_no_ref)
{
    std::stringstream ss;
    std::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    msgpack::pack(ss, v);
    try {
        std::size_t off = 0;
        msgpack::object_handle unp =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), off, MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                            msgpack::unpack_limit(2, 0, 0, 0, 0));
        BOOST_CHECK(false);
    }
    catch(msgpack::array_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_array_over_cpp11_off_ref)
{
    std::stringstream ss;
    std::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    msgpack::pack(ss, v);
    try {
        bool ref;
        std::size_t off = 0;
        msgpack::object_handle unp =
            msgpack::unpack(ss.str().c_str(), ss.str().size(), off, ref, MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                            msgpack::unpack_limit(2, 0, 0, 0, 0));
        BOOST_CHECK(false);
    }
    catch(msgpack::array_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

#endif // !defined(MSGPACK_USE_CPP03)

BOOST_AUTO_TEST_CASE(unpack_array_over_no_off_no_ref)
{
    std::stringstream ss;
    std::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    msgpack::pack(ss, v);
    try {
        msgpack::object_handle unp;
        msgpack::unpack(unp, ss.str().c_str(), ss.str().size(), MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(2, 0, 0, 0, 0));
        BOOST_CHECK(false);
    }
    catch(msgpack::array_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_array_over_no_off_ref)
{
    std::stringstream ss;
    std::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    msgpack::pack(ss, v);
    try {
        bool ref;
        msgpack::object_handle unp;
        msgpack::unpack(unp, ss.str().c_str(), ss.str().size(), ref, MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(2, 0, 0, 0, 0));
        BOOST_CHECK(false);
    }
    catch(msgpack::array_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_array_over_off_no_ref)
{
    std::stringstream ss;
    std::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    msgpack::pack(ss, v);
    try {
        std::size_t off = 0;
        msgpack::object_handle unp;
        msgpack::unpack(unp, ss.str().c_str(), ss.str().size(), off, MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(2, 0, 0, 0, 0));
        BOOST_CHECK(false);
    }
    catch(msgpack::array_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpack_array_over_off_ref)
{
    std::stringstream ss;
    std::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    msgpack::pack(ss, v);
    try {
        bool ref;
        std::size_t off = 0;
        msgpack::object_handle unp;
        msgpack::unpack(unp, ss.str().c_str(), ss.str().size(), off, ref, MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(2, 0, 0, 0, 0));
        BOOST_CHECK(false);
    }
    catch(msgpack::array_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

// obsolete
#if MSGPACK_DEFAULT_API_VERSION == 1

BOOST_AUTO_TEST_CASE(unpack_array_over_off_ref_pointer)
{
    std::stringstream ss;
    std::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    msgpack::pack(ss, v);
    try {
        bool ref;
        std::size_t off = 0;
        msgpack::object_handle unp;
#if defined(__GNUC__) && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 2))
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif // defined(__GNUC__) && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 2))
        msgpack::unpack(&unp, ss.str().c_str(), ss.str().size(), &off, &ref, MSGPACK_NULLPTR, MSGPACK_NULLPTR,
                        msgpack::unpack_limit(2, 0, 0, 0, 0));
#if defined(__GNUC__) && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 2))
#pragma GCC diagnostic pop
#endif // defined(__GNUC__) && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 2))
        BOOST_CHECK(false);
    }
    catch(msgpack::array_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

#endif // MSGPACK_DEFAULT_API_VERSION == 1

BOOST_AUTO_TEST_CASE(unpacker_array_over)
{
    std::stringstream ss;
    std::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    msgpack::pack(ss, v);
    try {
        msgpack::unpacker u(MSGPACK_NULLPTR, MSGPACK_NULLPTR, MSGPACK_UNPACKER_INIT_BUFFER_SIZE,
                            msgpack::unpack_limit(2, 0, 0, 0, 0));
        u.reserve_buffer(ss.str().size());
        memcpy(u.buffer(), ss.str().c_str(), ss.str().size());
        u.buffer_consumed(ss.str().size());
        msgpack::object_handle unp;
        u.next(unp);
        BOOST_CHECK(false);
    }
    catch(msgpack::array_size_overflow const&) {
        BOOST_CHECK(true);
    }
    catch(...) {
        BOOST_CHECK(false);
    }
}

BOOST_AUTO_TEST_CASE(unpacker_reserve)
{
    msgpack::unpacker u(MSGPACK_NULLPTR, MSGPACK_NULLPTR, MSGPACK_UNPACKER_INIT_BUFFER_SIZE,
                        msgpack::unpack_limit());
    std::size_t original_capacity = u.buffer_capacity();
    u.reserve_buffer(original_capacity + 1u);
    BOOST_CHECK_EQUAL((original_capacity + COUNTER_SIZE) * 2 - COUNTER_SIZE, u.buffer_capacity());
}

BOOST_AUTO_TEST_CASE(unpacker_reserve_more_than_twice)
{
    msgpack::unpacker u(MSGPACK_NULLPTR, MSGPACK_NULLPTR, MSGPACK_UNPACKER_INIT_BUFFER_SIZE,
                        msgpack::unpack_limit());
    std::size_t original_capacity = u.buffer_capacity();
    u.reserve_buffer(original_capacity * 3);
    BOOST_CHECK_EQUAL((original_capacity + COUNTER_SIZE) * 4 - COUNTER_SIZE, u.buffer_capacity());
}

// Every object takes at least one byte, so containers that declare more elements
// than the input has bytes must be refused before their storage is allocated.

namespace {

enum unpack_result {
    unpack_ok,
    unpack_insufficient,
    unpack_other_error
};

unpack_result try_unpack(std::string const& buf, std::size_t& off)
{
    try {
        msgpack::object_handle oh;
        msgpack::unpack(oh, buf.data(), buf.size(), off);
        return unpack_ok;
    }
    catch (msgpack::insufficient_bytes const&) {
        return unpack_insufficient;
    }
    catch (...) { // e.g. std::bad_alloc
        return unpack_other_error;
    }
}

unpack_result try_unpack(std::string const& buf)
{
    std::size_t off = 0;
    return try_unpack(buf, off);
}

// The number of bytes that unpacking into `z` takes from the zone chunk.
std::size_t zone_bytes(msgpack::zone& z, std::string const& buf)
{
    char* const before = static_cast<char*>(z.allocate_no_align(1));
    BOOST_CHECK_THROW(msgpack::unpack(z, buf.data(), buf.size()), msgpack::insufficient_bytes);
    char* const after = static_cast<char*>(z.allocate_no_align(1));
    return static_cast<std::size_t>(after - before) - 1;
}

} // namespace

BOOST_AUTO_TEST_CASE(unpack_array_more_elements_than_input)
{
    BOOST_CHECK_EQUAL(try_unpack(std::string("\xdd\xff\xff\xff\xff", 5)), unpack_insufficient);
    BOOST_CHECK_EQUAL(try_unpack(std::string("\xdd\xff\xff\xff\xff\x01\x02", 7)), unpack_insufficient);
    BOOST_CHECK_EQUAL(try_unpack(std::string("\xdc\xff\xff\x01", 4)), unpack_insufficient);
    BOOST_CHECK_EQUAL(try_unpack(std::string("\x93\x01\x02", 3)), unpack_insufficient);
}

BOOST_AUTO_TEST_CASE(unpack_map_more_elements_than_input)
{
    BOOST_CHECK_EQUAL(try_unpack(std::string("\xdf\xff\xff\xff\xff", 5)), unpack_insufficient);
    BOOST_CHECK_EQUAL(try_unpack(std::string("\xdf\xff\xff\xff\xff\x01\x02", 7)), unpack_insufficient);
    BOOST_CHECK_EQUAL(try_unpack(std::string("\xde\xff\xff\x01\x02", 5)), unpack_insufficient);
    BOOST_CHECK_EQUAL(try_unpack(std::string("\x82\x01\x02\x03", 4)), unpack_insufficient);
}

BOOST_AUTO_TEST_CASE(unpack_truncated_container_allocates_nothing)
{
    // 100 elements fit into the chunk of the zone, so an allocation is visible.
    msgpack::zone z(64 * 1024);
    BOOST_CHECK_EQUAL(zone_bytes(z, std::string("\xdc\x00\x64\x01", 4)), 0u);
    BOOST_CHECK_EQUAL(zone_bytes(z, std::string("\xde\x00\x64\x01", 4)), 0u);
}

BOOST_AUTO_TEST_CASE(unpack_nested_containers_share_the_bound)
{
    // Each header declares fewer elements than the input has bytes, but all of
    // them together declare far more.
    std::string buf;
    for (int i = 0; i < 100; ++i) buf.append("\xdc\x00\xc8", 3); // array 16, 200 elements
    BOOST_CHECK_EQUAL(buf.size(), 300u);

    msgpack::zone z(4 * 1024 * 1024);
    // Only the first one is allocated.
    BOOST_CHECK(zone_bytes(z, buf) < 300 * sizeof(msgpack::object));
}

BOOST_AUTO_TEST_CASE(unpack_bound_accepts_smallest_complete_input)
{
    // All elements take one byte, so nothing is left of the bound at the end.
    BOOST_CHECK_EQUAL(try_unpack(std::string("\x93\x01\x02\x03", 4)), unpack_ok);
    BOOST_CHECK_EQUAL(try_unpack(std::string("\x82\x01\x02\x03\x04", 5)), unpack_ok);
    BOOST_CHECK_EQUAL(try_unpack(std::string("\x92\x91\x90\x81\x01\x90", 6)), unpack_ok);
    BOOST_CHECK_EQUAL(try_unpack(std::string("\x90", 1)), unpack_ok);
    BOOST_CHECK_EQUAL(try_unpack(std::string("\x80", 1)), unpack_ok);
}

BOOST_AUTO_TEST_CASE(unpack_bound_counts_from_offset)
{
    // [1, 2] followed by an array that lacks two elements
    std::string const buf("\x92\x01\x02\x93\x01", 5);
    std::size_t off = 0;
    BOOST_CHECK_EQUAL(try_unpack(buf, off), unpack_ok);
    BOOST_CHECK_EQUAL(off, 3u);
    BOOST_CHECK_EQUAL(try_unpack(buf, off), unpack_insufficient);
}

BOOST_AUTO_TEST_CASE(unpacker_has_no_input_bound)
{
    // The rest of the message can still arrive, so the unpacker has to wait.
    std::string const buf("\x93\x01\x02\x03", 4);
    msgpack::unpacker pac;
    msgpack::object_handle oh;
    for (std::size_t i = 0; i < buf.size(); ++i) {
        BOOST_CHECK(!pac.next(oh));
        pac.reserve_buffer(1);
        pac.buffer()[0] = buf[i];
        pac.buffer_consumed(1);
    }
    BOOST_CHECK(pac.next(oh));
    BOOST_CHECK_EQUAL(oh.get().via.array.size, 3u);
}
