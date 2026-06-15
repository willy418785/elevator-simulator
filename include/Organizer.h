#ifndef ORGANIZER_H
#define ORGANIZER_H

#include "Elevator.h"

#include <memory>
#include <vector>

class Organizer {
public:
    explicit Organizer(std::vector<std::shared_ptr<Elevator>> elevators);

    int dispatch(const ElevatorRequest& request);

private:
    std::shared_ptr<Elevator> choose_elevator(const ElevatorRequest& request) const;
    int score(const Elevator& elevator, const ElevatorRequest& request) const;

    std::vector<std::shared_ptr<Elevator>> elevators_;
};

#endif
