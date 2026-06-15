#include "Organizer.h"
#include "TestSupport.h"
#include "UI.h"

#include <chrono>
#include <sstream>
#include <string>

namespace {

void dispatch_is_non_blocking_and_elevators_move_concurrently()
{
    auto elevator1 = test::make_elevator(1, 1);
    auto elevator2 = test::make_elevator(2, 10);
    elevator1->start();
    elevator2->start();

    Organizer organizer({elevator1, elevator2});

    const auto start = std::chrono::steady_clock::now();
    const int first_elevator = organizer.dispatch({1, 6});
    const int second_elevator = organizer.dispatch({10, 4});
    const auto dispatch_time = std::chrono::steady_clock::now() - start;

    test::require(first_elevator == 1, "first request should be assigned to elevator 1");
    test::require(second_elevator == 2, "second request should be assigned to elevator 2");
    test::require(dispatch_time < std::chrono::milliseconds(50), "dispatch should enqueue work without waiting for movement");

    test::require(test::wait_until_floor(*elevator1, 6, 300), "elevator 1 should reach destination");
    test::require(test::wait_until_floor(*elevator2, 4, 300), "elevator 2 should reach destination");

    elevator1->stop();
    elevator2->stop();
}

void elevators_progress_independently_while_both_are_moving()
{
    auto elevator1 = test::make_elevator(1, 1);
    auto elevator2 = test::make_elevator(2, 10);
    elevator1->start();
    elevator2->start();

    Organizer organizer({elevator1, elevator2});
    organizer.dispatch({1, 8});
    organizer.dispatch({10, 3});

    test::require(test::wait_until_state(*elevator1, ElevatorState::Moving, 100), "elevator 1 should start moving");
    test::require(test::wait_until_state(*elevator2, ElevatorState::Moving, 100), "elevator 2 should start moving");

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(200);
    bool both_progressed = false;
    while (std::chrono::steady_clock::now() < deadline) {
        const ElevatorStatus status1 = elevator1->get_status();
        const ElevatorStatus status2 = elevator2->get_status();
        if (status1.current_floor > 1 && status2.current_floor < 10) {
            both_progressed = true;
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    test::require(both_progressed, "both elevators should progress independently during overlapping movement");

    elevator1->stop();
    elevator2->stop();
}

void ui_request_dispatch_updates_elevator_status_display()
{
    std::istringstream input("1 3\nq\n");
    std::ostringstream output;
    UI ui(2, 1, 10, input, output);

    auto elevator1 = test::make_elevator(1, 1);
    auto elevator2 = test::make_elevator(2, 10);
    elevator1->set_status_callback([&ui](const ElevatorStatus& status) {
        ui.update_status(status);
    });
    elevator2->set_status_callback([&ui](const ElevatorStatus& status) {
        ui.update_status(status);
    });

    elevator1->start();
    elevator2->start();
    Organizer organizer({elevator1, elevator2});

    ElevatorRequest request {};
    test::require(ui.read_request(request), "UI should read first request");
    const int elevator_id = organizer.dispatch(request);
    ui.show_message("Request assigned to elevator " + std::to_string(elevator_id) + ".");

    test::require(test::wait_until_floor(*elevator1, 3, 200), "dispatched request should move elevator");
    test::require(test::wait_until_state(*elevator1, ElevatorState::Idle, 100), "elevator should become idle at final destination");

    test::require(!ui.read_request(request), "UI should stop on quit input");

    const std::string rendered = output.str();
    test::require_contains(rendered, "Request assigned to elevator 1.", "UI should show organizer assignment");
    test::require_contains(rendered, "1   3      3            IDLE        IDLE", "UI should show final elevator status");

    elevator1->stop();
    elevator2->stop();
}

} // namespace

int main()
{
    return test::run_tests({
        {"dispatch_is_non_blocking_and_elevators_move_concurrently", dispatch_is_non_blocking_and_elevators_move_concurrently},
        {"elevators_progress_independently_while_both_are_moving", elevators_progress_independently_while_both_are_moving},
        {"ui_request_dispatch_updates_elevator_status_display", ui_request_dispatch_updates_elevator_status_display},
    });
}
