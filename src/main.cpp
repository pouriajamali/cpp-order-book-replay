// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Pouria Jamali

#include <charconv>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using Sequence = std::uint64_t;
enum class Side { bid, ask };
enum class SnapshotProfile { single_book, route };

struct Level {
    Side side;
    int price_ticks;
    int quantity;
    bool operator==(const Level&) const = default;
};

struct Quote {
    int bid_ticks;
    int bid_quantity;
    int ask_ticks;
    int ask_quantity;

    bool crossed() const { return bid_ticks > ask_ticks; }
};

class Replay {
    enum class State { waiting, synchronized, crossed_snapshot };

public:
    std::string_view snapshot(Sequence sequence, const std::vector<Level>& levels,
                              SnapshotProfile profile = SnapshotProfile::single_book) {
        if (sequence < snapshot_floor_ || (synchronized() && sequence <= last_sequence_)) {
            return "stale-snapshot";
        }

        Replay replacement;
        for (const Level& level : levels) {
            if (level.price_ticks <= 0 || level.quantity <= 0 ||
                !replacement.levels_for(level.side).emplace(level.price_ticks, level.quantity).second) {
                return "invalid-snapshot";
            }
        }
        replacement.last_sequence_ = sequence;
        replacement.snapshot_floor_ = sequence;
        replacement.state_ = State::synchronized;
        if (profile == SnapshotProfile::route) {
            const auto quote = replacement.quote();
            if (!quote) {
                return "incomplete-snapshot";
            }
            if (quote->crossed()) {
                // Do not keep quoting a book superseded by a newer crossed snapshot.
                // Preserve an existing sequence stop and advance its recovery floor.
                snapshot_floor_ = sequence;
                if (synchronized()) {
                    state_ = State::crossed_snapshot;
                }
                return "crossed-snapshot";
            }
        }
        *this = std::move(replacement);
        return "snapshot";
    }

    std::string_view update(Sequence sequence, Level level) {
        if (!synchronized()) {
            if (sequence > snapshot_floor_) {
                snapshot_floor_ = sequence;
            }
            return "waiting-for-snapshot";
        }
        if (sequence < last_sequence_ || (sequence == last_sequence_ && !last_update_)) {
            return "stale-update";
        }
        if (sequence == last_sequence_) {
            if (level == *last_update_) {
                return "duplicate";
            }
            return lose_sync(sequence, "conflicting-update");
        }
        if (sequence - last_sequence_ != 1) {
            return lose_sync(sequence, "gap");
        }
        if (level.price_ticks <= 0 || level.quantity < 0) {
            return lose_sync(sequence, "invalid-update");
        }

        auto& book_side = levels_for(level.side);
        if (level.quantity == 0) {
            book_side.erase(level.price_ticks);
        } else {
            book_side.insert_or_assign(level.price_ticks, level.quantity);
        }
        last_sequence_ = sequence;
        last_update_ = level;
        return "update";
    }

    bool synchronized() const { return state_ == State::synchronized; }
    bool stopped_by_crossed_snapshot() const { return state_ == State::crossed_snapshot; }

    std::optional<Quote> quote() const {
        if (!synchronized() || bids_.empty() || asks_.empty()) {
            return std::nullopt;
        }
        const auto& [bid_ticks, bid_quantity] = *bids_.rbegin();
        const auto& [ask_ticks, ask_quantity] = *asks_.begin();
        return Quote{bid_ticks, bid_quantity, ask_ticks, ask_quantity};
    }

private:
    std::map<int, int>& levels_for(Side side) {
        return side == Side::bid ? bids_ : asks_;
    }

    std::string_view lose_sync(Sequence sequence, std::string_view reason) {
        snapshot_floor_ = sequence;
        state_ = State::waiting;
        return reason;
    }

    std::map<int, int> bids_;
    std::map<int, int> asks_;
    std::optional<Level> last_update_;
    Sequence last_sequence_ = 0;
    Sequence snapshot_floor_ = 0;
    State state_ = State::waiting;
};

std::vector<std::string_view> split(std::string_view text, char delimiter) {
    std::vector<std::string_view> fields;
    auto end = text.find(delimiter);
    while (end != std::string_view::npos) {
        fields.push_back(text.substr(0, end));
        text.remove_prefix(end + 1);
        end = text.find(delimiter);
    }
    fields.push_back(text);
    return fields;
}

template <typename Integer>
Integer parse_integer(std::string_view field, const char* error) {
    Integer value{};
    const auto end = field.data() + field.size();
    const auto result = std::from_chars(field.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end) {
        throw std::runtime_error(error);
    }
    return value;
}

Level parse_level(std::string_view field) {
    const auto parts = split(field, ':');
    if (parts.size() != 3 || (parts[0] != "bid" && parts[0] != "ask")) {
        throw std::runtime_error("expected bid:price:quantity or ask:price:quantity");
    }
    return {parts[0] == "bid" ? Side::bid : Side::ask,
            parse_integer<int>(parts[1], "invalid price tick count"),
            parse_integer<int>(parts[2], "invalid quantity")};
}

void replay(std::istream& input, std::ostream& output) {
    Replay book;
    std::string line;
    std::size_t number = 0;
    output << "line,sequence,result,synchronized,bid_ticks,bid_quantity,ask_ticks,ask_quantity\n";
    while (std::getline(input, line)) {
        ++number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty() || line.front() == '#') {
            continue;
        }

        try {
            const auto fields = split(line, ',');
            if (fields.size() < 2) {
                throw std::runtime_error("expected event type and sequence");
            }
            const auto sequence = parse_integer<Sequence>(fields[1], "invalid sequence");
            std::string_view result;
            if (fields[0] == "snapshot") {
                std::vector<Level> levels;
                for (std::size_t index = 2; index < fields.size(); ++index) {
                    levels.push_back(parse_level(fields[index]));
                }
                result = book.snapshot(sequence, levels);
            } else if (fields[0] == "update" && fields.size() == 3) {
                result = book.update(sequence, parse_level(fields[2]));
            } else {
                throw std::runtime_error("expected snapshot or a single-level update");
            }

            output << number << ',' << sequence << ',' << result << ','
                   << (book.synchronized() ? "true" : "false");
            if (const auto quote = book.quote()) {
                output << ',' << quote->bid_ticks << ',' << quote->bid_quantity
                       << ',' << quote->ask_ticks << ',' << quote->ask_quantity << '\n';
            } else {
                output << ",,,,\n";
            }
        } catch (const std::runtime_error& error) {
            throw std::runtime_error("line " + std::to_string(number) + ": " + error.what());
        }
    }
    if (!input.eof() || input.bad()) {
        throw std::runtime_error("input read failed");
    }
}

#include "routes.inc"

}  // namespace

int main(int argc, char* argv[]) {
    constexpr auto usage = "Usage: order-book-replay <events.csv> | "
                           "--routes <route-events.csv> | --route-quotes <route-events.csv>\n";
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        std::cout << usage;
        return 0;
    }
    const bool route_quotes = argc == 3 && std::string_view(argv[1]) == "--route-quotes";
    const bool route_mode = route_quotes || (argc == 3 && std::string_view(argv[1]) == "--routes");
    if (argc != 2 && !route_mode) {
        std::cerr << usage;
        return 2;
    }
    try {
        std::ifstream input(route_mode ? argv[2] : argv[1], std::ios::binary);
        if (!input) {
            throw std::runtime_error("cannot open input file");
        }
        if (route_mode) replay_routes(input, std::cout, route_quotes);
        else replay(input, std::cout);
        std::cout.flush();
        if (!std::cout) {
            throw std::runtime_error("output write failed");
        }
    } catch (const std::runtime_error& error) {
        std::cerr << "order-book-replay: " << error.what() << '\n';
        return 2;
    }
}
