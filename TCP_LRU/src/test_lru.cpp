#include <iostream>
#include "lru_cache.hpp"

#define CHECK(cond, label) \
    std::cout << (label) << ": " << ((cond) ? "ok" : "FAIL") << "\n"

int main() {
    LRUCache cache(3); // capacity 3

    cache.set("a", "1");
    cache.set("b", "2");
    cache.set("c", "3");
    CHECK(cache.size() == 3, "size after 3 sets");

    auto a = cache.get("a"); // touches "a" -> most recently used
    CHECK(a.has_value() && *a == "1", "get existing key");

    cache.set("d", "4"); // capacity exceeded -> evict least recently used
    CHECK(cache.size() == 3, "size stays at capacity");

    auto b = cache.get("b");
    CHECK(!b.has_value(), "b was evicted (least recently used, not a)");

    auto a2 = cache.get("a");
    CHECK(a2.has_value() && *a2 == "1", "a survived (was touched before eviction)");

    auto d = cache.get("d");
    CHECK(d.has_value() && *d == "4", "d is present (just inserted)");

    CHECK(cache.del("a") == true, "del existing key returns true");
    CHECK(cache.del("a") == false, "del again returns false");
    CHECK(!cache.get("a").has_value(), "a is gone after del");

    cache.set("c", "updated"); // update existing key, should not change size
    CHECK(cache.size() == 2, "size unchanged after updating existing key");
    auto c = cache.get("c");
    CHECK(c.has_value() && *c == "updated", "update overwrites value in place");

    return 0;
}
