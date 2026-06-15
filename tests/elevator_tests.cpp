#include "Elevator.h"
#include "TestSupport.h"

#include <atomic>
#include <vector>

namespace {

void constructor_initializes_status()
{
    Elevator elevator(7, 4, 1, 10, test::kFastFloorMs);
    const ElevatorStatus status = elevator.get_status();

    test::require(status.elevator_id == 7, "constructor should store elevator id");
    test::require(status.current_floor == 4, "constructor should store starting floor");
    test::require(status.destination_floor == 4, "constructor should initialize destination to current floor");
    test::require(status.state == ElevatorState::Idle, "constructor should initialize elevator as idle");
}

void constructor_validates_floor_range()
{
    test::require_throws<std::invalid_argument>([] {
        Elevator elevator(1, 1, 10, 1, test::kFastFloorMs);
    }, "constructor should reject inverted building floor range");

    test::require_throws<std::out_of_range>([] {
        Elevator elevator(1, 0, 1, 10, test::kFastFloorMs);
    }, "constructor should reject starting floor below range");

    test::require_throws<std::out_of_range>([] {
        Elevator elevator(1, 11, 1, 10, test::kFastFloorMs);
    }, "constructor should reject starting floor above range");
}

void start_processes_requests_and_is_idempotent()
{
    auto elevator = test::make_elevator(1, 1);

    elevator->start();
    elevator->start();
    elevator->add_request({1, 3});

    test::require(test::wait_until_floor(*elevator, 3, 200), "started elevator should process queued request");
    elevator->stop();
}

void stop_is_idempotent_and_prevents_new_requests()
{
    auto elevator = test::make_elevator(1, 1);

    elevator->start();
    elevator->stop();
    elevator->stop();

    test::require_throws<std::runtime_error>([&elevator] {
        elevator->add_request({1, 3});
    }, "stopped elevator should reject new requests");
}

void add_request_validates_pickup_and_destination()
{
    Elevator elevator(1, 1, 1, 10, test::kFastFloorMs);
    elevator.set_status_callback([](const ElevatorStatus&) {});

    test::require_throws<std::out_of_range>([&elevator] {
        elevator.add_request({0, 4});
    }, "add_request should reject pickup floor below range");

    test::require_throws<std::out_of_range>([&elevator] {
        elevator.add_request({3, 11});
    }, "add_request should reject destination floor above range");
}

void add_request_increments_pending_count()
{
    Elevator elevator(1, 1, 1, 10, test::kFastFloorMs);
    elevator.set_status_callback([](const ElevatorStatus&) {});

    elevator.add_request({1, 3});
    elevator.add_request({3, 5});

    test::require(elevator.pending_requests() == 2, "add_request should increase pending request count before worker starts");
}

void elevator_processes_queued_requests_in_order()
{
    auto elevator = test::make_elevator(1, 1);
    elevator->start();

    elevator->add_request({1, 4});
    elevator->add_request({4, 2});

    test::require(test::wait_until_floor(*elevator, 4, 200), "elevator should reach first queued destination");
    test::require(test::wait_until_floor(*elevator, 2, 300), "elevator should reach second queued destination");
    test::require(test::wait_until_state(*elevator, ElevatorState::Idle, 100), "elevator should become idle after queue drains");
    test::require(elevator->pending_requests() == 0, "pending request count should return to zero after queue drains");

    elevator->stop();
}

void move_goes_up_down_and_noops_on_same_floor()
{
    auto elevator = test::make_elevator(1, 1);
    elevator->start();

    elevator->move(1, 3);
    test::require(elevator->get_status().current_floor == 3, "move should move upward to target floor");

    elevator->move(3, 2);
    test::require(elevator->get_status().current_floor == 2, "move should move downward to target floor");

    elevator->move(2, 2);
    const ElevatorStatus status = elevator->get_status();
    test::require(status.current_floor == 2, "move should keep current floor for same-floor no-op");
    test::require(status.state == ElevatorState::Idle, "move should leave elevator idle for same-floor no-op");

    elevator->stop();
}

void move_rejects_invalid_floors()
{
    auto elevator = test::make_elevator(1, 1);
    elevator->start();

    test::require_throws<std::out_of_range>([&elevator] {
        elevator->move(0, 3);
    }, "move should reject invalid current floor");

    test::require_throws<std::out_of_range>([&elevator] {
        elevator->move(1, 11);
    }, "move should reject invalid target floor");

    elevator->stop();
}

void display_floor_prints_current_floor()
{
    Elevator elevator(3, 5, 1, 10, test::kFastFloorMs);
    test::CoutCapture capture;

    elevator.display_floor();

    test::require_contains(capture.str(), "Elevator 3 is on floor 5", "display_floor should print elevator id and floor");
}

void get_status_reports_moving_state()
{
    auto elevator = test::make_elevator(1, 1);
    elevator->start();
    elevator->add_request({1, 5});

    test::require(test::wait_until_state(*elevator, ElevatorState::Moving, 100), "status should report moving state during travel");
    const ElevatorStatus status = elevator->get_status();
    test::require(status.destination_floor == 5, "status should report active destination while moving");

    elevator->stop();
}

void set_status_callback_receives_updates_and_can_be_replaced()
{
    auto elevator = test::make_elevator(1, 1);
    std::atomic<int> first_callback_count {0};
    std::atomic<int> second_callback_count {0};

    elevator->set_status_callback([&first_callback_count](const ElevatorStatus&) {
        ++first_callback_count;
    });
    elevator->set_status_callback([&second_callback_count](const ElevatorStatus&) {
        ++second_callback_count;
    });

    elevator->start();
    elevator->add_request({1, 3});

    test::require(test::wait_until_count_at_least(second_callback_count, 1, 100), "replacement callback should receive status updates");
    test::require(first_callback_count.load() == 0, "replaced callback should not receive status updates");

    elevator->stop();
}

void destructor_stops_running_worker()
{
    {
        auto elevator = test::make_elevator(1, 1);
        elevator->start();
        elevator->add_request({1, 10});
    }

    test::require(true, "destructor should stop worker without hanging");
}

} // namespace

int main()
{
    return test::run_tests({
        {"constructor_initializes_status", constructor_initializes_status},
        {"constructor_validates_floor_range", constructor_validates_floor_range},
        {"start_processes_requests_and_is_idempotent", start_processes_requests_and_is_idempotent},
        {"stop_is_idempotent_and_prevents_new_requests", stop_is_idempotent_and_prevents_new_requests},
        {"add_request_validates_pickup_and_destination", add_request_validates_pickup_and_destination},
        {"add_request_increments_pending_count", add_request_increments_pending_count},
        {"elevator_processes_queued_requests_in_order", elevator_processes_queued_requests_in_order},
        {"move_goes_up_down_and_noops_on_same_floor", move_goes_up_down_and_noops_on_same_floor},
        {"move_rejects_invalid_floors", move_rejects_invalid_floors},
        {"display_floor_prints_current_floor", display_floor_prints_current_floor},
        {"get_status_reports_moving_state", get_status_reports_moving_state},
        {"set_status_callback_receives_updates_and_can_be_replaced", set_status_callback_receives_updates_and_can_be_replaced},
        {"destructor_stops_running_worker", destructor_stops_running_worker},
    });
}
