#ifndef UI_H
#define UI_H

#include "Elevator.h"

#include <cstddef>
#include <iosfwd>
#include <mutex>
#include <string>
#include <vector>

class UI {
public:
    UI(std::size_t elevator_count, int min_floor, int max_floor);
    UI(std::size_t elevator_count, int min_floor, int max_floor, std::istream& input, std::ostream& output);

    void update_status(const ElevatorStatus& status);
    void show_message(const std::string& message);
    bool read_request(ElevatorRequest& request);

private:
    class RawTerminal;

    bool parse_request(const std::string& line, ElevatorRequest& request) const;
    void render() const;

    std::vector<ElevatorStatus> statuses_;
    int min_floor_;
    int max_floor_;
    std::string input_buffer_;
    std::string message_;
    std::istream* input_;
    std::ostream* output_;
    bool use_raw_terminal_;
    mutable std::mutex mutex_;
};

#endif
