#include "Organizer.h"

#include <cstdlib>
#include <limits>
#include <stdexcept>

Organizer::Organizer(std::vector<std::shared_ptr<Elevator>> elevators)
    : elevators_(std::move(elevators))
{
    if (elevators_.empty()) {
        throw std::invalid_argument("organizer needs at least one elevator");
    }
}

int Organizer::dispatch(const ElevatorRequest& request)
{
    std::shared_ptr<Elevator> elevator = choose_elevator(request);
    elevator->add_request(request);
    return elevator->get_status().elevator_id;
}

std::shared_ptr<Elevator> Organizer::choose_elevator(const ElevatorRequest& request) const
{
    std::shared_ptr<Elevator> best_elevator = elevators_.front();
    int best_score = score(*best_elevator, request);

    for (const std::shared_ptr<Elevator>& elevator : elevators_) {
        const int candidate_score = score(*elevator, request);
        if (candidate_score < best_score) {
            best_score = candidate_score;
            best_elevator = elevator;
        }
    }

    return best_elevator;
}

int Organizer::score(const Elevator& elevator, const ElevatorRequest& request) const
{
    const ElevatorStatus status = elevator.get_status();
    const int distance_to_pickup = std::abs(status.current_floor - request.from_floor);
    const int queue_penalty = elevator.pending_requests() * 20;

    if (status.state == ElevatorState::Idle) {
        return distance_to_pickup + queue_penalty;
    }

    const bool moving_toward_pickup =
        (status.destination_floor > status.current_floor && request.from_floor >= status.current_floor)
        || (status.destination_floor < status.current_floor && request.from_floor <= status.current_floor);

    const int movement_penalty = moving_toward_pickup ? 5 : 50;
    return distance_to_pickup + movement_penalty + queue_penalty;
}
