#include "UI.h"

#include <cctype>
#include <iostream>
#include <istream>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <termios.h>
#include <unistd.h>

namespace {

const char* state_name(ElevatorState state)
{
    return state == ElevatorState::Idle ? "IDLE" : "MOVING";
}

const char* derive_direction(const ElevatorStatus& status)
{
    if (status.state == ElevatorState::Idle || status.destination_floor == status.current_floor) {
        return "IDLE";
    }

    if (status.destination_floor > status.current_floor) {
        return "UP";
    }

    return "DOWN";
}

bool is_quit_command(const std::string& value)
{
    return value == "q" || value == "quit";
}

} // namespace

class UI::RawTerminal {
public:
    explicit RawTerminal(bool enabled)
        : enabled_(false)
    {
        if (!enabled) {
            return;
        }

        if (!isatty(STDIN_FILENO)) {
            return;
        }

        if (tcgetattr(STDIN_FILENO, &original_) != 0) {
            return;
        }

        termios raw = original_;
        raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
        raw.c_cc[VMIN] = 1;
        raw.c_cc[VTIME] = 0;

        if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == 0) {
            enabled_ = true;
        }
    }

    ~RawTerminal()
    {
        if (enabled_) {
            tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_);
        }
    }

private:
    termios original_ {};
    bool enabled_;
};

UI::UI(std::size_t elevator_count, int min_floor, int max_floor)
    : UI(elevator_count, min_floor, max_floor, std::cin, std::cout)
{
    use_raw_terminal_ = true;
}

UI::UI(std::size_t elevator_count, int min_floor, int max_floor, std::istream& input, std::ostream& output)
    : statuses_(elevator_count)
    , min_floor_(min_floor)
    , max_floor_(max_floor)
    , message_("Enter current floor and desired floor. Type q to quit.")
    , input_(&input)
    , output_(&output)
    , use_raw_terminal_(false)
{
    if (min_floor_ > max_floor_) {
        throw std::invalid_argument("minimum floor cannot be greater than maximum floor");
    }

    for (std::size_t i = 0; i < statuses_.size(); ++i) {
        statuses_[i] = ElevatorStatus {
            static_cast<int>(i + 1),
            min_floor_,
            min_floor_,
            ElevatorState::Idle
        };
    }
}

void UI::update_status(const ElevatorStatus& status)
{
    std::lock_guard<std::mutex> lock(mutex_);
    statuses_.at(static_cast<std::size_t>(status.elevator_id - 1)) = status;
    render();
}

void UI::show_message(const std::string& message)
{
    std::lock_guard<std::mutex> lock(mutex_);
    message_ = message;
    render();
}

bool UI::read_request(ElevatorRequest& request)
{
    RawTerminal terminal(use_raw_terminal_);

    {
        std::lock_guard<std::mutex> lock(mutex_);
        render();
    }

    while (true) {
        char input = '\0';
        if (!input_->get(input)) {
            return false;
        }

        std::lock_guard<std::mutex> lock(mutex_);

        if (input == '\n' || input == '\r') {
            const std::string submitted = input_buffer_;
            input_buffer_.clear();

            if (is_quit_command(submitted)) {
                message_ = "Stopping simulator.";
                render();
                return false;
            }

            if (parse_request(submitted, request)) {
                message_ = "Dispatching request " + submitted + ".";
                render();
                return true;
            }

            message_ = "Invalid request. Use two floors from "
                + std::to_string(min_floor_) + " to " + std::to_string(max_floor_)
                + ", for example: 3 8.";
            render();
            continue;
        }

        if (input == 127 || input == '\b') {
            if (!input_buffer_.empty()) {
                input_buffer_.pop_back();
            }
            render();
            continue;
        }

        if (std::isprint(static_cast<unsigned char>(input))) {
            input_buffer_.push_back(input);
            render();
        }
    }
}

bool UI::parse_request(const std::string& line, ElevatorRequest& request) const
{
    std::istringstream input(line);
    std::string trailing;

    return (input >> request.from_floor >> request.to_floor)
        && !(input >> trailing)
        && request.from_floor >= min_floor_
        && request.from_floor <= max_floor_
        && request.to_floor >= min_floor_
        && request.to_floor <= max_floor_;
}

void UI::render() const
{
    std::ostream& output = *output_;

    output << "\033[2J\033[H";
    output << "Elevator Simulator\n";
    output << "Floors " << min_floor_ << " through " << max_floor_ << "\n\n";
    output << "ID  Floor  Destination  Direction  State\n";

    for (const ElevatorStatus& status : statuses_) {
        output << status.elevator_id << "   "
                  << status.current_floor << "      "
                  << status.destination_floor << "            "
                  << derive_direction(status) << "        "
                  << state_name(status.state) << '\n';
    }

    output << "\n" << message_ << "\n\n";
    output << "+--------------------------------+\n";
    output << "| Request: " << input_buffer_;

    const std::size_t used_width = input_buffer_.size() + 10;
    const std::size_t total_width = 32;
    if (used_width < total_width) {
        output << std::string(total_width - used_width, ' ');
    }

    output << "|\n";
    output << "+--------------------------------+\n";
    output << "\033[2A\033[" << (11 + input_buffer_.size()) << "C";
    output.flush();
}
