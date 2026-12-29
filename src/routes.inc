// Copyright (c) 2026 Pouria Jamali. SPDX-License-Identifier: MIT
// Included in main.cpp to use the same book replay and CSV parser as the original CLI.
struct Feed {
    Replay book;
    Sequence last_progress = 0;

    std::string_view observe(Sequence time, std::string_view event, Sequence sequence,
                             const std::vector<std::string_view>& fields) {
        if (event == "snapshot") {
            std::vector<Level> levels;
            for (std::size_t index = 4; index < fields.size(); ++index) {
                levels.push_back(parse_level(fields[index]));
            }
            const auto result = book.snapshot(sequence, levels, SnapshotProfile::route);
            if (result == "snapshot") last_progress = time;
            return result;
        }
        if (event == "update" && fields.size() == 5) {
            const auto result = book.update(sequence, parse_level(fields[4]));
            if (result == "update") last_progress = time;
            return result;
        }
        throw std::runtime_error("invalid instrument event");
    }

    std::string blocker(Sequence now, std::string_view name) const {
        if (book.stopped_by_crossed_snapshot()) return std::string(name) + "-crossed";
        if (!book.synchronized()) return std::string(name) + "-unsynchronized";
        const auto quote = book.quote();
        if (!quote) return std::string(name) + "-incomplete";
        if (quote->crossed()) return std::string(name) + "-crossed";
        if (now - last_progress > 2) return std::string(name) + "-stale";
        return {};
    }
};

std::string route(const std::string& blocker) {
    return blocker.empty() ? "ACTIVE" : "STOP:" + blocker;
}

void write_route_quote(std::ostream& output, const std::optional<Quote>& quote) {
    if (quote) {
        output << ',' << quote->bid_ticks << ',' << quote->bid_quantity
               << ',' << quote->ask_ticks << ',' << quote->ask_quantity;
    } else {
        output << ",,,,";
    }
}

void replay_routes(std::istream& input, std::ostream& output, bool show_quotes) {
    Feed a;
    Feed b;
    std::optional<Sequence> shared_gap;
    std::optional<Sequence> shared_cursor;
    Sequence now = 0;
    std::size_t line_number = 0;
    output << "time,feed,eventResult,A,B,spread,globalStop";
    if (show_quotes) {
        output << ",A_bid_ticks,A_bid_quantity,A_ask_ticks,A_ask_quantity"
               << ",B_bid_ticks,B_bid_quantity,B_ask_ticks,B_ask_quantity";
    }
    output << '\n';
    std::string line;
    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line.front() == '#') continue;

        try {
            const auto fields = split(line, ',');
            if (fields.size() < 4) throw std::runtime_error("expected time, feed, event, sequence");
            const auto time = parse_integer<Sequence>(fields[0], "invalid logical time");
            if (time < now) throw std::runtime_error("logical time moved backwards");
            now = time;
            const auto feed = fields[1];
            const auto event = fields[2];
            const auto sequence = parse_integer<Sequence>(fields[3], "invalid sequence");
            std::string_view result;
            if (feed == "A" || feed == "B") {
                result = (feed == "A" ? a : b).observe(now, event, sequence, fields);
            } else if (feed == "shared" && fields.size() == 4 && event == "gap") {
                if (shared_cursor && sequence <= *shared_cursor) {
                    result = "stale-gap";
                } else {
                    shared_gap = sequence;
                    shared_cursor = sequence;
                    result = "gap";
                }
            } else if (feed == "shared" && fields.size() == 4 && event == "restore") {
                if (!shared_gap || sequence < *shared_gap) {
                    result = "stale-restore";
                } else {
                    shared_cursor = sequence;
                    shared_gap.reset();
                    result = "restored";
                }
            } else {
                throw std::runtime_error("unknown route input");
            }

            const auto blocked_a = shared_gap ? "shared-gap" : a.blocker(now, "A");
            const auto blocked_b = shared_gap ? "shared-gap" : b.blocker(now, "B");
            const auto blocked_spread = shared_gap || blocked_b.empty() ? blocked_a :
                blocked_a.empty() ? blocked_b : blocked_a + "+" + blocked_b;
            output << now << ',' << feed << ',' << result << ',' << route(blocked_a) << ','
                   << route(blocked_b) << ',' << route(blocked_spread) << ','
                   << (blocked_spread.empty() ? "ACTIVE" : "STOP");
            if (show_quotes) {
                write_route_quote(output, blocked_a.empty() ? a.book.quote() : std::nullopt);
                write_route_quote(output, blocked_b.empty() ? b.book.quote() : std::nullopt);
            }
            output << '\n';
        } catch (const std::runtime_error& error) {
            throw std::runtime_error("line " + std::to_string(line_number) + ": " + error.what());
        }
    }
    if (!input.eof() || input.bad()) throw std::runtime_error("input read failed");
}
