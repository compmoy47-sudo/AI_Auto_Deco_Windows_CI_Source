#pragma once

#include <algorithm>
#include <cstdint>
#include <functional>
#include <limits>
#include <queue>
#include <unordered_map>
#include <utility>
#include <vector>

namespace olver::solver {

// Discrete modes are represented from the outset so mode portals can be
// represented in a single route state. A mode is not considered calibrated
// merely because it exists in this enum.
enum class PlayerMode : std::uint8_t {
    Cube, Ship, Ball, UFO, Wave, Robot, Spider, Swing, Platformer
};

enum class InputAction : std::uint8_t { None, Press, Release };

struct State {
    // Quantized simulation coordinates/velocities. The physics adapter is
    // responsible for choosing and consistently applying the quantization.
    std::int32_t x = 0, y = 0, vx = 0, vy = 0;
    std::int8_t gravity = 1;
    PlayerMode mode = PlayerMode::Cube;
    std::uint32_t movementFlags = 0;
    std::uint64_t activatedObjects = 0;

    bool operator==(State const& rhs) const noexcept {
        return x == rhs.x && y == rhs.y && vx == rhs.vx && vy == rhs.vy
            && gravity == rhs.gravity && mode == rhs.mode
            && movementFlags == rhs.movementFlags
            && activatedObjects == rhs.activatedObjects;
    }
};

struct StateHash {
    std::size_t operator()(State const& s) const noexcept {
        std::size_t h = 0xcbf29ce484222325ULL;
        auto mix = [&h](std::uint64_t v) {
            h ^= static_cast<std::size_t>(v);
            h *= static_cast<std::size_t>(0x100000001b3ULL);
        };
        mix(static_cast<std::uint32_t>(s.x));
        mix(static_cast<std::uint32_t>(s.y));
        mix(static_cast<std::uint32_t>(s.vx));
        mix(static_cast<std::uint32_t>(s.vy));
        mix(static_cast<std::uint8_t>(s.gravity));
        mix(static_cast<std::uint8_t>(s.mode));
        mix(s.movementFlags);
        mix(s.activatedObjects);
        return h;
    }
};

struct Transition {
    State next;
    InputAction action = InputAction::None;
    std::uint32_t frames = 1;
};

struct RouteStep {
    State state;
    InputAction action = InputAction::None;
};

struct SearchOptions {
    std::size_t maxExpanded = 250000;
};

struct SearchResult {
    enum class Status { Found, NoRoute, ExpansionLimit };
    Status status = Status::NoRoute;
    std::vector<RouteStep> steps;
    std::size_t expanded = 0;
    std::uint32_t buttonPresses = 0;
    std::uint64_t frames = 0;
};

// A* over a caller-supplied, calibrated transition model. The lexicographic
// objective is the fewest Press edges first, then the fewest simulation frames.
// Heuristic must be an admissible lower bound on remaining button presses.
// This deliberately contains no guessed Geometry Dash physics.
class RoutePlanner {
public:
    using Successors = std::function<std::vector<Transition>(State const&)>;
    using Goal = std::function<bool(State const&)>;
    using Heuristic = std::function<std::uint32_t(State const&)>;

    SearchResult search(
        State const& start,
        Goal const& isGoal,
        Successors const& successors,
        Heuristic const& lowerBoundPresses = {},
        SearchOptions options = {}
    ) const {
        struct Cost {
            std::uint32_t presses = 0;
            std::uint64_t frames = 0;
        };
        struct Record {
            Cost cost;
            State parent{};
            InputAction via = InputAction::None;
            bool hasParent = false;
        };
        struct QueueEntry {
            State state;
            Cost cost;
            std::uint64_t estimate = 0;
            std::uint64_t sequence = 0;
        };
        struct Later {
            bool operator()(QueueEntry const& a, QueueEntry const& b) const {
                if (a.estimate != b.estimate) return a.estimate > b.estimate;
                if (a.cost.presses != b.cost.presses) return a.cost.presses > b.cost.presses;
                if (a.cost.frames != b.cost.frames) return a.cost.frames > b.cost.frames;
                return a.sequence > b.sequence;
            }
        };
        auto better = [](Cost const& a, Cost const& b) {
            return a.presses < b.presses
                || (a.presses == b.presses && a.frames < b.frames);
        };

        SearchResult result;
        std::priority_queue<QueueEntry, std::vector<QueueEntry>, Later> open;
        std::unordered_map<State, Record, StateHash> records;
        std::uint64_t sequence = 0;
        records.emplace(start, Record{});
        auto h0 = lowerBoundPresses ? lowerBoundPresses(start) : 0U;
        open.push({start, {}, h0, sequence++});

        while (!open.empty() && result.expanded < options.maxExpanded) {
            auto current = open.top();
            open.pop();
            auto found = records.find(current.state);
            if (found == records.end() || better(found->second.cost, current.cost)
                || better(current.cost, found->second.cost)) continue;

            if (isGoal(current.state)) {
                result.status = SearchResult::Status::Found;
                result.buttonPresses = current.cost.presses;
                result.frames = current.cost.frames;
                State cursor = current.state;
                while (true) {
                    auto const& rec = records.at(cursor);
                    result.steps.push_back({cursor, rec.via});
                    if (!rec.hasParent) break;
                    cursor = rec.parent;
                }
                std::reverse(result.steps.begin(), result.steps.end());
                return result;
            }

            ++result.expanded;
            for (auto const& edge : successors(current.state)) {
                Cost nextCost{
                    current.cost.presses + (edge.action == InputAction::Press ? 1U : 0U),
                    current.cost.frames + std::max<std::uint32_t>(1, edge.frames)
                };
                auto it = records.find(edge.next);
                if (it != records.end() && !better(nextCost, it->second.cost)) continue;
                records[edge.next] = Record{nextCost, current.state, edge.action, true};
                auto h = lowerBoundPresses ? lowerBoundPresses(edge.next) : 0U;
                const auto estimate = static_cast<std::uint64_t>(nextCost.presses) + h;
                open.push({edge.next, nextCost, estimate, sequence++});
            }
        }

        result.status = open.empty()
            ? SearchResult::Status::NoRoute
            : SearchResult::Status::ExpansionLimit;
        return result;
    }
};

} // namespace olver::solver
