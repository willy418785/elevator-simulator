#include "Elevator.h"
#include "Organizer.h"
#include "UI.h"

#include <exception>
#include <memory>
#include <string>

namespace {

constexpr int kMinFloor = 1;
constexpr int kMaxFloor = 10;
constexpr int kElevatorCount = 2;

} // namespace

int main()
{
    UI ui(kElevatorCount, kMinFloor, kMaxFloor);

    auto elevator1 = std::make_shared<Elevator>(1, 1, kMinFloor, kMaxFloor);
    auto elevator2 = std::make_shared<Elevator>(2, 10, kMinFloor, kMaxFloor);

    elevator1->set_status_callback([&ui](const ElevatorStatus& status) {
        ui.update_status(status);
    });
    elevator2->set_status_callback([&ui](const ElevatorStatus& status) {
        ui.update_status(status);
    });

    ui.update_status(elevator1->get_status());
    ui.update_status(elevator2->get_status());

    elevator1->start();
    elevator2->start();

    Organizer organizer({elevator1, elevator2});

    ElevatorRequest request {};
    while (ui.read_request(request)) {
        try {
            const int elevator_id = organizer.dispatch(request);
            ui.show_message("Request assigned to elevator " + std::to_string(elevator_id) + ".");
        } catch (const std::exception& error) {
            ui.show_message(std::string("Could not dispatch request: ") + error.what());
        }
    }

    elevator1->stop();
    elevator2->stop();

    return 0;
}
