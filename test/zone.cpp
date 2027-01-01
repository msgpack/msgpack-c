#include <msgpack.hpp>

#define BOOST_TEST_MODULE zone
#include <boost/test/unit_test.hpp>

#include <limits>
#include <new>
#include <stdexcept>

BOOST_AUTO_TEST_CASE(allocate_align)
{
    msgpack::zone z;
    char* start = (char*)z.allocate_align(1);
    BOOST_CHECK_EQUAL(0ul, reinterpret_cast<std::size_t>(start) % sizeof(int));
    for (std::size_t s = 1; s < sizeof(int); s <<= 1) {
        z.allocate_no_align(s);
        char* buf_a = (char*)z.allocate_align(1);
        BOOST_CHECK_EQUAL(0ul, reinterpret_cast<std::size_t>(buf_a) % sizeof(int));
    }
}

BOOST_AUTO_TEST_CASE(allocate_align_custom)
{
    msgpack::zone z;
    for (std::size_t align = 1; align < 64; align <<= 1) {
        char* start = (char*)z.allocate_align(1, align);
        BOOST_CHECK_EQUAL(0ul, reinterpret_cast<std::size_t>(start) % align);
        for (std::size_t s = 1; s < align; s <<= 1) {
            z.allocate_no_align(s);
            char* buf_a = (char*)z.allocate_align(1, align);
            BOOST_CHECK_EQUAL(0ul, reinterpret_cast<std::size_t>(buf_a) % align);
        }
    }
}

class myclass {
public:
    myclass() : num(0), str("default") { }

    myclass(int num, const std::string& str) :
        num(num), str(str) { }

    ~myclass() { }

    int num;
    std::string str;

private:
    myclass(const myclass&);
};


BOOST_AUTO_TEST_CASE(allocate)
{
    msgpack::zone z;
    myclass* m = z.allocate<myclass>();
    BOOST_CHECK_EQUAL(m->num, 0);
    BOOST_CHECK_EQUAL(m->str, "default");
}


BOOST_AUTO_TEST_CASE(allocate_constructor)
{
    msgpack::zone z;
    myclass* m = z.allocate<myclass>(7, "msgpack");
    BOOST_CHECK_EQUAL(m->num, 7);
    BOOST_CHECK_EQUAL(m->str, "msgpack");
}


static void custom_finalizer_func(void* user)
{
    myclass* m = (myclass*)user;
    delete m;
}

BOOST_AUTO_TEST_CASE(push_finalizer)
{
    msgpack::zone z;
    myclass* m = new myclass();
    z.push_finalizer(custom_finalizer_func, (void*)m);
}


BOOST_AUTO_TEST_CASE(push_finalizer_unique_ptr)
{
    msgpack::zone z;
    msgpack::unique_ptr<myclass> am(new myclass());
    z.push_finalizer(msgpack::move(am));
}


BOOST_AUTO_TEST_CASE(allocate_no_align)
{
    msgpack::zone z;
    char* buf1 = reinterpret_cast<char*>(z.allocate_no_align(4));
    char* buf2 = reinterpret_cast<char*>(z.allocate_no_align(4));
    BOOST_CHECK_EQUAL(reinterpret_cast<void*>(buf1+4), reinterpret_cast<void*>(buf2));
}

BOOST_AUTO_TEST_CASE(allocate_size_overflow)
{
    msgpack::zone z;
    const std::size_t max = std::numeric_limits<std::size_t>::max();

    // size + the alignment padding would wrap around: the request has to be
    // rejected without any allocation attempt.
    BOOST_CHECK_THROW(z.allocate_align(max - 2), std::bad_alloc);
    BOOST_CHECK_THROW(z.allocate_align(max - 2, 64), std::bad_alloc);
    // sizeof(chunk) + size would wrap around in the expansion.
    BOOST_CHECK_THROW(z.allocate_no_align(max), std::bad_alloc);

    // The zone stays usable afterwards.
    char* buf = reinterpret_cast<char*>(z.allocate_align(1));
    BOOST_CHECK(buf != MSGPACK_NULLPTR);
    BOOST_CHECK_EQUAL(0ul, reinterpret_cast<std::size_t>(buf) % MSGPACK_ZONE_ALIGN);
}

BOOST_AUTO_TEST_CASE(constructor_chunk_size_overflow)
{
    const std::size_t max = std::numeric_limits<std::size_t>::max();

    // sizeof(chunk) + chunk_size would wrap around in the constructor: the
    // request has to be rejected without any allocation attempt. The chunk
    // header is one pointer, so max - (sizeof(void*) - 1) is the smallest
    // chunk size that wraps.
    BOOST_CHECK_THROW(msgpack::zone z(max), std::bad_alloc);
    BOOST_CHECK_THROW(msgpack::zone z(max - (sizeof(void*) - 1)), std::bad_alloc);

    // A zone with the default chunk size is still constructible.
    msgpack::zone z;
    BOOST_CHECK(z.allocate_align(1) != MSGPACK_NULLPTR);
}

// Counts the objects that are alive.
struct counted {
    static int& alive()
    {
        static int value = 0;
        return value;
    }
    counted() : num(42) { ++alive(); }
    ~counted() { --alive(); num = 0; }
    int num;
private:
    counted(const counted&);
};

// Allocates from the same zone in its constructor.
struct nested {
    nested(msgpack::zone* z, std::size_t pad, bool do_throw)
    {
        if (pad != 0) z->allocate_no_align(pad);
        child = z->allocate<counted>();
        last_child() = child;
        if (do_throw) throw std::runtime_error("nested");
    }
    ~nested() { BOOST_CHECK_EQUAL(child->num, 42); }

    static counted*& last_child()
    {
        static counted* value = MSGPACK_NULLPTR;
        return value;
    }

    counted member;
    counted* child;
private:
    nested(const nested&);
};

BOOST_AUTO_TEST_CASE(allocate_nested)
{
    {
        msgpack::zone z;
        // The child is alive when the destructor of the object runs.
        z.allocate<nested>(&z, 0u, false);
        BOOST_CHECK_EQUAL(counted::alive(), 2);
    }
    BOOST_CHECK_EQUAL(counted::alive(), 0);
}

BOOST_AUTO_TEST_CASE(allocate_nested_throw)
{
    // The second size needs a new chunk.
    const std::size_t pads[] = { 0, MSGPACK_ZONE_CHUNK_SIZE };
    for (std::size_t i = 0; i < 2; ++i) {
        {
            msgpack::zone z;
            BOOST_CHECK_THROW(z.allocate<nested>(&z, pads[i], true), std::runtime_error);
            BOOST_CHECK_EQUAL(counted::alive(), 1);

            // The zone does not use the memory of the child again.
            const counted* child = nested::last_child();
            for (int j = 0; j < 100; ++j) {
                *z.allocate<int>() = -1;
            }
            BOOST_CHECK_EQUAL(child->num, 42);
        }
        // The destructor of the object that was not constructed does not run.
        BOOST_CHECK_EQUAL(counted::alive(), 0);
    }
}

struct throwing {
    throwing() { throw std::runtime_error("throwing"); }
};

BOOST_AUTO_TEST_CASE(allocate_throw_reuses_memory)
{
    msgpack::zone z;
    char* before = static_cast<char*>(z.allocate_align(1));
    BOOST_CHECK_THROW(z.allocate<throwing>(), std::runtime_error);
    char* after = static_cast<char*>(z.allocate_align(1, 1));
    BOOST_CHECK(after - before <= static_cast<std::ptrdiff_t>(MSGPACK_ZONE_ALIGN));
}

static void throwing_finalizer_func(void* user)
{
    ++*static_cast<int*>(user);
    throw std::runtime_error("finalizer");
}

static void counting_finalizer_func(void* user)
{
    ++*static_cast<int*>(user);
}

BOOST_AUTO_TEST_CASE(clear_finalizer_throw)
{
    int calls[3] = { 0, 0, 0 };
    msgpack::zone z;
    z.push_finalizer(counting_finalizer_func, &calls[0]);
    z.push_finalizer(throwing_finalizer_func, &calls[1]);
    z.push_finalizer(counting_finalizer_func, &calls[2]);

    BOOST_CHECK_THROW(z.clear(), std::runtime_error);
    BOOST_CHECK_EQUAL(calls[0], 0);
    BOOST_CHECK_EQUAL(calls[1], 1);
    BOOST_CHECK_EQUAL(calls[2], 1);

    // Only the finalizers that did not run yet are called.
    z.clear();
    BOOST_CHECK_EQUAL(calls[0], 1);
    BOOST_CHECK_EQUAL(calls[1], 1);
    BOOST_CHECK_EQUAL(calls[2], 1);
}
