#include "Organizer.h"
#include "TestSupport.h"

#include <chrono>
#include <memory>

namespace {

void constructor_accepts_non_empty_elevator_list()
{
    auto elevator = test::make_elevator(1, 1);
    Organizer organizer({elevator});

    test::require(true, "organizer should accept a non-empty elevator list");
}

void constructor_rejects_empty_elevator_list()
{
    test::require_throws<std::invalid_argument>([] {
        Organizer organizer({});
    }, "organizer should reject empty elevator list");
}

void dispatch_returns_selected_elevator_id_and_chooses_nearest_idle()
{
    auto elevator1 = test::make_elevator(1, 1);
    auto elevator2 = test::make_elevator(2, 10);
    elevator1->start();
    elevator2->start();

    Organizer organizer({elevator1, elevator2});

    test::require(organizer.dispatch({9, 5}) == 2, "request from floor 9 should choose nearest idle elevator 2");
    test::require(test::wait_until_floor(*elevator2, 5, 300), "selected elevator should complete dispatched request");

    elevator1->stop();
    elevator2->stop();
}

void dispatch_uses_first_elevator_on_score_tie()
{
    auto elevator1 = test::make_elevator(1, 1);
    auto elevator2 = test::make_elevator(2, 5);
    elevator1->start();
    elevator2->start();

    Organizer organizer({elevator1, elevator2});

    test::require(organizer.dispatch({3, 4}) == 1, "tie score should keep first elevator as winner");

    elevator1->stop();
    elevator2->stop();
}

void dispatch_penalizes_queued_idle_elevator()
{
    auto elevator1 = test::make_elevator(1, 5);
    auto elevator2 = test::make_elevator(2, 6);

    elevator1->add_request({5, 1});
    elevator1->add_request({1, 5});

    Organizer organizer({elevator1, elevator2});

    test::require(organizer.dispatch({5, 4}) == 2, "queued elevator should lose to nearby idle elevator");
}

void dispatch_penalizes_moving_away_elevator()
{
    auto elevator1 = test::make_elevator(1, 5);
    auto elevator2 = test::make_elevator(2, 10);
    elevator1->start();
    elevator2->start();

    elevator1->add_request({5, 1});
    test::require(test::wait_until_state(*elevator1, ElevatorState::Moving, 100), "elevator 1 should be moving before dispatch");

    Organizer organizer({elevator1, elevator2});

    test::require(organizer.dispatch({6, 3}) == 2, "elevator moving away from pickup should lose to idle elevator");

    elevator1->stop();
    elevator2->stop();
}

void dispatch_can_choose_elevator_moving_toward_pickup()
{
    auto elevator1 = test::make_elevator(1, 1);
    auto elevator2 = test::make_elevator(2, 10);
    elevator1->start();
    elevator2->start();

    elevator1->add_request({1, 10});
    test::require(test::wait_until_state(*elevator1, ElevatorState::Moving, 100), "elevator 1 should be moving before dispatch");

    Organizer organizer({elevator1, elevator2});

    test::require(organizer.dispatch({2, 7}) == 1, "elevator moving toward pickup should beat farther idle elevator");

    elevator1->stop();
    elevator2->stop();
}

void dispatch_propagates_invalid_request_errors()
{
    auto elevator = test::make_elevator(1, 1);
    Organizer organizer({elevator});

    test::require_throws<std::out_of_range>([&organizer] {
        organizer.dispatch({0, 4});
    }, "dispatch should propagate invalid request errors from elevator");
}

void dispatch_is_non_blocking()
{
    auto elevator1 = test::make_elevator(1, 1);
    auto elevator2 = test::make_elevator(2, 10);
    elevator1->start();
    elevator2->start();

    Organizer organizer({elevator1, elevator2});

    const auto start = std::chrono::steady_clock::now();
    organizer.dispatch({1, 6});
    organizer.dispatch({10, 4});
    const auto elapsed = std::chrono::steady_clock::now() - start;

    test::require(elapsed < std::chrono::milliseconds(50), "dispatch should enqueue without waiting for elevator movement");

    elevator1->stop();
    elevator2->stop();
}

} // namespace

int main()
{
    return test::run_tests({
        {"constructor_accepts_non_empty_elevator_list", constructor_accepts_non_empty_elevator_list},
        {"constructor_rejects_empty_elevator_list", constructor_rejects_empty_elevator_list},
        {"dispatch_returns_selected_elevator_id_and_chooses_nearest_idle", dispatch_returns_selected_elevator_id_and_chooses_nearest_idle},
        {"dispatch_uses_first_elevator_on_score_tie", dispatch_uses_first_elevator_on_score_tie},
        {"dispatch_penalizes_queued_idle_elevator", dispatch_penalizes_queued_idle_elevator},
        {"dispatch_penalizes_moving_away_elevator", dispatch_penalizes_moving_away_elevator},
        {"dispatch_can_choose_elevator_moving_toward_pickup", dispatch_can_choose_elevator_moving_toward_pickup},
        {"dispatch_propagates_invalid_request_errors", dispatch_propagates_invalid_request_errors},
        {"dispatch_is_non_blocking", dispatch_is_non_blocking},
    });
}
