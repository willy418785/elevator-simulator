#ifndef TEST_SUPPORT_H
#define TEST_SUPPORT_H

#include "Elevator.h"

#include <chrono>
#include <atomic>
#include <cstdlib>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace test {

using Test = std::function<void()>;

constexpr int kFastFloorMs = 10;

class TestFailure : public std::runtime_error {
public:
    explicit TestFailure(const std::string& message)
        : std::runtime_error(message)
    {
    }
};

inline void require(bool condition, const std::string& message)
{
    if (!condition) {
        throw TestFailure(message);
    }
}

inline void require_contains(const std::string& value, const std::string& expected, const std::string& message)
{
    if (value.find(expected) == std::string::npos) {
        throw TestFailure(message + " (missing: " + expected + ")");
    }
}

template <typename Exception, typename Function>
void require_throws(Function function, const std::string& message)
{
    try {
        function();
    } catch (const Exception&) {
        return;
    } catch (const std::exception& error) {
        throw TestFailure(message + " (wrong exception: " + error.what() + ")");
    }

    throw TestFailure(message + " (no exception)");
}

inline bool wait_until_floor(const Elevator& elevator, int floor, int timeout_ms)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);

    while (std::chrono::steady_clock::now() < deadline) {
        if (elevator.get_status().current_floor == floor) {
            return true;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    return elevator.get_status().current_floor == floor;
}

inline bool wait_until_state(const Elevator& elevator, ElevatorState state, int timeout_ms)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);

    while (std::chrono::steady_clock::now() < deadline) {
        if (elevator.get_status().state == state) {
            return true;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    return elevator.get_status().state == state;
}

inline bool wait_until_count_at_least(const std::atomic<int>& count, int minimum, int timeout_ms)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);

    while (std::chrono::steady_clock::now() < deadline) {
        if (count.load() >= minimum) {
            return true;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    return count.load() >= minimum;
}

inline std::shared_ptr<Elevator> make_elevator(int id, int starting_floor)
{
    auto elevator = std::make_shared<Elevator>(id, starting_floor, 1, 10, kFastFloorMs);
    elevator->set_status_callback([](const ElevatorStatus&) {});
    return elevator;
}

class CoutCapture {
public:
    CoutCapture()
        : original_(std::cout.rdbuf(output_.rdbuf()))
    {
    }

    ~CoutCapture()
    {
        std::cout.rdbuf(original_);
    }

    std::string str() const
    {
        return output_.str();
    }

private:
    std::ostringstream output_;
    std::streambuf* original_;
};

inline int run_test(const std::string& name, const Test& test)
{
    try {
        test();
        std::cout << "[PASS] " << name << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << name << ": " << error.what() << '\n';
        return 1;
    }
}

inline int run_tests(const std::vector<std::pair<std::string, Test>>& tests)
{
    int failures = 0;
    for (const auto& test : tests) {
        failures += run_test(test.first, test.second);
    }

    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

} // namespace test

#endif
