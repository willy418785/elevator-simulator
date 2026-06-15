#ifndef ELEVATOR_H
#define ELEVATOR_H

#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>

enum class ElevatorState {
    Idle,
    Moving
};

struct ElevatorRequest {
    int from_floor;
    int to_floor;
};

struct ElevatorStatus {
    int elevator_id;
    int current_floor;
    int destination_floor;
    ElevatorState state;
};

class Elevator {
public:
    using StatusCallback = std::function<void(const ElevatorStatus&)>;

    Elevator(int id, int starting_floor, int min_floor, int max_floor, int milliseconds_per_floor = 1000);
    ~Elevator();

    Elevator(const Elevator&) = delete;
    Elevator& operator=(const Elevator&) = delete;

    void start();
    void stop();
    void add_request(const ElevatorRequest& request);
    void display_floor() const;
    void move(int current, int floor);
    ElevatorStatus get_status() const;
    int pending_requests() const;
    void set_status_callback(StatusCallback callback);

private:
    void run();
    void move_to(int floor);
    void publish_status();
    void validate_floor(int floor) const;

    int id_;
    int current_floor_;
    int destination_floor_;
    ElevatorState state_;
    int min_floor_;
    int max_floor_;
    int milliseconds_per_floor_;
    bool running_;
    bool accepting_requests_;
    StatusCallback status_callback_;
    std::queue<ElevatorRequest> queue_;
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    std::thread worker_;
};

#endif
