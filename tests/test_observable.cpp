#include <catch2/catch_test_macros.hpp>
#include "runtime/Observable.hpp"

using namespace NightUI;

TEST_CASE("Observable: get and set", "[observable]") {
    Observable<int> obs(42);
    REQUIRE(obs.Get() == 42);
    obs.Set(100);
    REQUIRE(obs.Get() == 100);
}

TEST_CASE("Observable: subscribe and notify", "[observable]") {
    Observable<int> obs(0);
    int notified = -1;
    auto id = obs.Subscribe([&](const int& val) { notified = val; });

    obs.Set(5);
    REQUIRE(notified == 5);

    obs.Set(10);
    REQUIRE(notified == 10);

    obs.Unsubscribe(id);
    obs.Set(20);
    REQUIRE(notified == 10); // should NOT have been called
}

TEST_CASE("Observable: no notification when value unchanged", "[observable]") {
    Observable<int> obs(5);
    int callCount = 0;
    obs.Subscribe([&](const int&) { callCount++; });

    obs.Set(5); // same value
    REQUIRE(callCount == 0);

    obs.Set(6); // different
    REQUIRE(callCount == 1);
}

TEST_CASE("Observable<string>: works with strings", "[observable]") {
    Observable<std::string> obs("hello");
    std::string last;
    obs.Subscribe([&](const std::string& val) { last = val; });

    obs.Set("world");
    REQUIRE(last == "world");
}

TEST_CASE("ObservableList: add and size", "[observable]") {
    ObservableList<std::string> list;
    REQUIRE(list.Size() == 0);

    list.Add("a");
    list.Add("b");
    REQUIRE(list.Size() == 2);
    REQUIRE(list.Get(0) == "a");
    REQUIRE(list.Get(1) == "b");
}

TEST_CASE("ObservableList: subscribe to changes", "[observable]") {
    ObservableList<int> list;
    int lastAction = -1; // 0=add, 1=remove, 2=clear
    list.Subscribe([&](ListChangeEvent<int> evt) {
        lastAction = static_cast<int>(evt.action);
    });

    list.Add(42);
    REQUIRE(lastAction == 0); // Add

    list.Remove(0);
    REQUIRE(lastAction == 1); // Remove

    list.Add(1);
    list.Add(2);
    list.Clear();
    REQUIRE(lastAction == 2); // Clear
    REQUIRE(list.Size() == 0);
}
