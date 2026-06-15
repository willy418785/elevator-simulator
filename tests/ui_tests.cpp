#include "TestSupport.h"
#include "UI.h"

#include <sstream>
#include <stdexcept>
#include <string>

namespace {

void constructor_accepts_valid_floor_range()
{
    std::istringstream input;
    std::ostringstream output;
    UI ui(2, 1, 10, input, output);

    ui.show_message("ready");

    test::require_contains(output.str(), "Elevator Simulator", "constructor should create a renderable UI");
}

void constructor_rejects_inverted_floor_range()
{
    std::istringstream input;
    std::ostringstream output;

    test::require_throws<std::invalid_argument>([&input, &output] {
        UI ui(2, 10, 1, input, output);
    }, "UI constructor should reject inverted floor range");
}

void update_status_renders_current_status_and_direction()
{
    std::istringstream input;
    std::ostringstream output;
    UI ui(2, 1, 10, input, output);

    ui.update_status({1, 3, 8, ElevatorState::Moving});
    ui.update_status({2, 7, 4, ElevatorState::Moving});

    const std::string rendered = output.str();
    test::require_contains(rendered, "1   3      8            UP        MOVING", "UI should render upward moving status");
    test::require_contains(rendered, "2   7      4            DOWN        MOVING", "UI should render downward moving status");
}

void update_status_rejects_invalid_elevator_id()
{
    std::istringstream input;
    std::ostringstream output;
    UI ui(2, 1, 10, input, output);

    test::require_throws<std::out_of_range>([&ui] {
        ui.update_status({3, 1, 1, ElevatorState::Idle});
    }, "UI should reject status for an unknown elevator id");
}

void show_message_renders_message()
{
    std::istringstream input;
    std::ostringstream output;
    UI ui(2, 1, 10, input, output);

    ui.show_message("Request assigned to elevator 2.");

    test::require_contains(output.str(), "Request assigned to elevator 2.", "show_message should render the supplied message");
}

void read_request_accepts_valid_input()
{
    std::istringstream input("3 8\n");
    std::ostringstream output;
    UI ui(2, 1, 10, input, output);
    ElevatorRequest request {};

    test::require(ui.read_request(request), "read_request should accept valid request input");
    test::require(request.from_floor == 3, "read_request should parse current floor");
    test::require(request.to_floor == 8, "read_request should parse desired floor");
    test::require_contains(output.str(), "Dispatching request 3 8.", "read_request should render dispatching message");
}

void read_request_rejects_invalid_input_then_accepts_next_valid_input()
{
    std::istringstream input("abc\n0 3\n4 11\n4 5 extra\n4 5\n");
    std::ostringstream output;
    UI ui(2, 1, 10, input, output);
    ElevatorRequest request {};

    test::require(ui.read_request(request), "read_request should continue after invalid input and accept valid input");
    test::require(request.from_floor == 4, "read_request should parse valid current floor after invalid attempts");
    test::require(request.to_floor == 5, "read_request should parse valid desired floor after invalid attempts");
    test::require_contains(output.str(), "Invalid request. Use two floors from 1 to 10", "read_request should render validation error");
}

void read_request_returns_false_for_quit_commands()
{
    {
        std::istringstream input("q\n");
        std::ostringstream output;
        UI ui(2, 1, 10, input, output);
        ElevatorRequest request {};

        test::require(!ui.read_request(request), "read_request should return false for q");
        test::require_contains(output.str(), "Stopping simulator.", "read_request should render stop message for q");
    }

    {
        std::istringstream input("quit\n");
        std::ostringstream output;
        UI ui(2, 1, 10, input, output);
        ElevatorRequest request {};

        test::require(!ui.read_request(request), "read_request should return false for quit");
        test::require_contains(output.str(), "Stopping simulator.", "read_request should render stop message for quit");
    }
}

void render_includes_fixed_request_box_and_current_input_buffer()
{
    std::istringstream input("12");
    std::ostringstream output;
    UI ui(2, 1, 10, input, output);
    ElevatorRequest request {};

    test::require(!ui.read_request(request), "read_request should return false when input stream ends before a request");

    const std::string rendered = output.str();
    test::require_contains(rendered, "+--------------------------------+", "render should include fixed request box border");
    test::require_contains(rendered, "| Request: 12", "render should preserve current input buffer in request box");
}

} // namespace

int main()
{
    return test::run_tests({
        {"constructor_accepts_valid_floor_range", constructor_accepts_valid_floor_range},
        {"constructor_rejects_inverted_floor_range", constructor_rejects_inverted_floor_range},
        {"update_status_renders_current_status_and_direction", update_status_renders_current_status_and_direction},
        {"update_status_rejects_invalid_elevator_id", update_status_rejects_invalid_elevator_id},
        {"show_message_renders_message", show_message_renders_message},
        {"read_request_accepts_valid_input", read_request_accepts_valid_input},
        {"read_request_rejects_invalid_input_then_accepts_next_valid_input", read_request_rejects_invalid_input_then_accepts_next_valid_input},
        {"read_request_returns_false_for_quit_commands", read_request_returns_false_for_quit_commands},
        {"render_includes_fixed_request_box_and_current_input_buffer", render_includes_fixed_request_box_and_current_input_buffer},
    });
}
