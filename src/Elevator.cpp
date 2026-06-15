#include "Elevator.h"

#include <chrono>
#include <iostream>
#include <stdexcept>

Elevator::Elevator(int id, int starting_floor, int min_floor, int max_floor, int milliseconds_per_floor)
    : id_(id)
    , current_floor_(starting_floor)
    , destination_floor_(starting_floor)
    , state_(ElevatorState::Idle)
    , min_floor_(min_floor)
    , max_floor_(max_floor)
    , milliseconds_per_floor_(milliseconds_per_floor)
    , running_(false)
    , accepting_requests_(true)
{
    if (min_floor_ > max_floor_) {
        throw std::invalid_argument("minimum floor cannot be greater than maximum floor");
    }

    validate_floor(starting_floor);
}

Elevator::~Elevator()
{
    stop();
}

void Elevator::start()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (running_) {
        return;
    }

    running_ = true;
    accepting_requests_ = true;
    worker_ = std::thread(&Elevator::run, this);
}

void Elevator::stop()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!running_) {
            return;
        }

        accepting_requests_ = false;
        running_ = false;
    }

    condition_.notify_all();

    if (worker_.joinable()) {
        worker_.join();
    }
}

void Elevator::add_request(const ElevatorRequest& request)
{
    validate_floor(request.from_floor);
    validate_floor(request.to_floor);

    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!accepting_requests_) {
            throw std::runtime_error("elevator is not accepting requests");
        }

        queue_.push(request);
    }

    condition_.notify_one();
}

void Elevator::display_floor() const
{
    const ElevatorStatus status = get_status();
    std::cout << "Elevator " << status.elevator_id << " is on floor "
              << status.current_floor << '\n';
}

void Elevator::move(int current, int floor)
{
    validate_floor(current);
    validate_floor(floor);

    {
        std::lock_guard<std::mutex> lock(mutex_);
        current_floor_ = current;
    }

    move_to(floor);
}

ElevatorStatus Elevator::get_status() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return ElevatorStatus {id_, current_floor_, destination_floor_, state_};
}

int Elevator::pending_requests() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<int>(queue_.size());
}

void Elevator::set_status_callback(StatusCallback callback)
{
    std::lock_guard<std::mutex> lock(mutex_);
    status_callback_ = std::move(callback);
}

void Elevator::run()
{
    while (true) {
        ElevatorRequest request {};

        {
            std::unique_lock<std::mutex> lock(mutex_);
            condition_.wait(lock, [this] {
                return !running_ || !queue_.empty();
            });

            if (!running_ && queue_.empty()) {
                break;
            }

            request = queue_.front();
            queue_.pop();
        }

        move_to(request.from_floor);
        move_to(request.to_floor);
    }
}

void Elevator::move_to(int floor)
{
    validate_floor(floor);

    {
        std::lock_guard<std::mutex> lock(mutex_);
        destination_floor_ = floor;
        state_ = current_floor_ == floor ? ElevatorState::Idle : ElevatorState::Moving;
    }

    publish_status();

    while (true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds_per_floor_));

        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!running_ || current_floor_ == floor) {
                break;
            }

            current_floor_ += current_floor_ < floor ? 1 : -1;
        }

        publish_status();
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (current_floor_ == floor) {
            state_ = ElevatorState::Idle;
            destination_floor_ = current_floor_;
        }
    }

    publish_status();
}

void Elevator::publish_status()
{
    StatusCallback callback;
    ElevatorStatus status {};

    {
        std::lock_guard<std::mutex> lock(mutex_);
        callback = status_callback_;
        status = ElevatorStatus {id_, current_floor_, destination_floor_, state_};
    }

    if (callback) {
        callback(status);
    } else {
        display_floor();
    }
}

void Elevator::validate_floor(int floor) const
{
    if (floor < min_floor_ || floor > max_floor_) {
        throw std::out_of_range("floor is outside the building range");
    }
}
