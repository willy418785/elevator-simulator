# Elevator Simulator

A C++17 console elevator simulator with two elevators and ten floors.

The main requirement is concurrent operation: each elevator owns its own worker thread and request queue, so one elevator can keep moving while the other accepts and processes a new request.

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Run

```bash
./build/elevator_simulator
```

Enter requests as:

```text
<current floor> <desired floor>
```

Example:

```text
1 6
10 4
```

Type `q` or `quit` to exit.

## Test

```bash
ctest --test-dir build --output-on-failure
```

The test verifies that dispatching is non-blocking and that two elevators can move independently under an accelerated clock.

## Design

- `Elevator` owns current floor, destination, state, request queue, and worker thread.
- `Organizer` scores elevators and enqueues requests without moving elevators itself.
- `UI` displays status updates in place, preserves the active input line while elevators move, and derives direction from elevator status.

```mermaid
classDiagram
    direction LR

    class UI {
        -statuses: vector~ElevatorStatus~
        -input_buffer: string
        -message: string
        +update_status(status: ElevatorStatus)
        +show_message(message: string)
        +read_request(request: ElevatorRequest) bool
        -parse_request(line: string, request: ElevatorRequest) bool
        -render()
    }

    class Organizer {
        -elevators: vector~Elevator~
        +dispatch(request: ElevatorRequest) int
        -choose_elevator(request: ElevatorRequest) Elevator
        -score(elevator: Elevator, request: ElevatorRequest) int
    }

    class Elevator {
        -id: int
        -current_floor: int
        -destination_floor: int
        -state: ElevatorState
        -queue: queue~ElevatorRequest~
        -worker: thread
        +start()
        +stop()
        +add_request(request: ElevatorRequest)
        +display_floor()
        +move(current: int, floor: int)
        +get_status() ElevatorStatus
    }

    class ElevatorRequest {
        +from_floor: int
        +to_floor: int
    }

    class ElevatorStatus {
        +elevator_id: int
        +current_floor: int
        +destination_floor: int
        +state: ElevatorState
    }

    class ElevatorState {
        <<enumeration>>
        Idle
        Moving
    }

    UI --> Organizer : sends request
    UI ..> ElevatorStatus : displays and derives direction
    Organizer "1" o-- "2" Elevator : manages
    Organizer --> Elevator : add_request()
    Elevator --> UI : publishes status
    Elevator --> ElevatorRequest : consumes
    Elevator --> ElevatorStatus : creates
    ElevatorStatus --> ElevatorState
```
