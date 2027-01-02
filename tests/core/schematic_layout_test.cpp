// The layout of the schematic (R-ELEC-046): what is where, symbols that a member moves, Tidy layout, and the two styles of symbols.
#include "core/electronics/schematic_kept.h"
#include "core/electronics/schematic_maker.h"

#include "schematic_work.h"

namespace {

using namespace schematic_work;

const DrawnPin &pin_of(const DrawnPart &part, const std::string &name) { return *std::ranges::find(part.pins, name, &DrawnPin::name); }

// How often a net drawn by lines crosses others at most; each of its lines crosses them no more often.
int most_crossings(const Drawing &sheet) {
    const auto crosses = [](const Stroke &a, const Stroke &b) {
        const bool level = a.points.front().y == a.points.back().y;
        if (level == (b.points.front().y == b.points.back().y))
            return false;
        const At cross{(level ? b : a).points.front().x, (level ? a : b).points.front().y};
        return is_on(cross, a) && is_on(cross, b) && !is_end(cross, a) && !is_end(cross, b);
    };
    int most = 0;
    for (const auto &net : sheet.nets) {
        int count = 0;
        for (const auto &other : sheet.nets)
            if (&other != &net)
                for (const auto &line : net.lines)
                    count += int(std::ranges::count_if(other.lines, [&](const Stroke &one) { return crosses(line, one); }));
        most = std::max(most, count);
    }
    return most;
}

std::string move(const std::string &part, At steps, int turn) {
    return make("move_symbol", R"({"part":")" + part + R"(","at":[)" + std::to_string(steps.x) + "," + std::to_string(steps.y) + "],\"turn\":" + std::to_string(turn) + "}");
}

Drawing shown(const core::Model &model) { return *core::electronics::schematic_of(model, false, {}); }

std::string kept(const core::Model &model) { return model.schematic ? json::write(core::electronics::to_json(*model.schematic)) : "nothing"; }
std::string netlist_of(const core::Model &model) { return json::write(core::electronics::to_json(*model.netlist)); }

} // namespace

// TC-1, C1 and C2.
TEST(schematic_layout, the_night_light_is_arranged_by_what_its_parts_do) {
    Schematic work;
    work.circuit();
    const auto sheet = work.sheet();
    EXPECT_EQ(sheet.controller, "U1");
    std::map<std::string, int> signs;
    for (const auto &net : sheet.nets)
        for (const auto &label : net.labels) {
            const auto &part = drawn(sheet, label.pin.substr(0, label.pin.find('.')));
            ASSERT_TRUE(label.style == "supply" || label.style == "ground") << label.pin << " " << label.style;
            ++signs[label.style];
            if (label.style == "supply")
                EXPECT_LT(label.box.bottom, std::min(label.at.y, (part.body.top + part.body.bottom) / 2)) << label.pin;
            else
                EXPECT_GT(label.box.top, std::max(label.at.y, (part.body.top + part.body.bottom) / 2)) << label.pin;
        }
    EXPECT_GE(signs["supply"], 2);
    EXPECT_GE(signs["ground"], 4);
    const auto &nano = drawn(sheet, "U1");
    const auto third = (sheet.bounds.right - sheet.bounds.left) / 3;
    EXPECT_GE(nano.at.x, sheet.bounds.left + third);
    EXPECT_LE(nano.at.x, sheet.bounds.right - third);
    for (const auto *name : {"S1", "LDR1"})
        EXPECT_LT(drawn(sheet, name).body.right, nano.body.left) << name;
    for (const auto *name : {"R1", "D1"})
        EXPECT_GT(drawn(sheet, name).body.left, nano.body.right) << name;
    EXPECT_EQ(pin_of(nano, "5V").group, "power");
    EXPECT_EQ(pin_of(nano, "A0").group, "analog");
    EXPECT_EQ(pin_of(nano, "D2").group, "digital");
    EXPECT_EQ(pin_of(nano, "D9").group, "digital");
    EXPECT_EQ(std::ranges::count(nano.pins, std::string("ground"), &DrawnPin::group), 2);
    // The pins of a group stand together on each side.
    for (const auto way : {Way::left, Way::right, Way::up, Way::down}) {
        std::vector<std::pair<int, std::string>> side;
        for (const auto &one : nano.pins)
            if (one.way == way)
                side.emplace_back(way == Way::left || way == Way::right ? one.at.y : one.at.x, one.group);
        std::ranges::sort(side);
        std::set<std::string> done;
        for (std::size_t at = 0; at < side.size(); ++at)
            if (at == 0 || side[at].second != side[at - 1].second)
                EXPECT_TRUE(done.insert(side[at].second).second) << side[at].second;
    }
}

// TC-1, C3.
TEST(schematic_layout, no_line_crosses_more_than_three_others) {
    Netlist bus;
    for (const auto *name : {"U1", "J1"}) {
        Part part;
        part.designator = name;
        part.prefix = part.designator.substr(0, 1);
        for (int at = 1; at <= 8; ++at)
            part.pins.push_back(pin(std::to_string(at), "B" + std::to_string(at)));
        bus.parts.push_back(part);
    }
    for (int at = 1; at <= 8; ++at)
        bus.nets.push_back({.id = "net-" + std::to_string(at), .name = {}, .role = "signal", .pins = {"U1." + std::to_string(at), "J1." + std::to_string(9 - at)}});
    const auto sheet = draw(bus, by_library);
    expect_clear(bus, sheet);
    EXPECT_LE(most_crossings(sheet), MOST_CROSSINGS);
    std::size_t by_names = 0, by_lines = 0;
    for (std::uint32_t seed = 1; seed <= 80; ++seed) {
        SCOPED_TRACE(seed);
        Dice dice{std::mt19937(seed)};
        const auto random = draw(some_circuit(dice, 4 + dice.below(30)), by_library);
        EXPECT_LE(most_crossings(random), MOST_CROSSINGS);
        for (const auto &net : random.nets)
            if (net.by_lines || (net.labels.size() > 1 && net.labels.size() < 5 && net.labels.front().style == "flag"))
                ++(net.by_lines ? by_lines : by_names);
    }
    std::printf("%zu nets by lines, %zu by names\n", by_lines, by_names);
    EXPECT_GT(by_lines * 4, by_names);
}

// TC-2, C4, C5, C7 and V1.
TEST(schematic_layout, a_moved_symbol_stays_where_it_is) {
    Schematic work;
    work.circuit();
    work.good(make("add_layout", R"({"type":"milled","width":60,"height":40})"));
    const auto before = shown(work.model());
    const auto netlist = netlist_of(work.model());
    const auto &was = drawn(before, "R1");
    const int turn = (was.turn + 1) % 4;
    At to{};
    std::string said;
    for (const At way : {At{10, 0}, At{0, 10}, At{-10, 0}, At{0, -10}}) { // 25.4 mm to where there is room
        to = {was.at.x / STEP + way.x, was.at.y / STEP + way.y};
        if (said = work.run(move("R1", to, turn)); said == "ok")
            break;
    }
    ASSERT_EQ(said, "ok");
    const auto after = shown(work.model());
    EXPECT_EQ(drawn(after, "R1").at, (At{to.x * STEP, to.y * STEP}));
    EXPECT_EQ(drawn(after, "R1").turn, turn);
    for (const auto &part : before.parts)
        if (part.designator != "R1")
            EXPECT_EQ(drawn(after, part.designator).area, part.area) << part.designator;
    expect_clear(*work.model().netlist, after);
    EXPECT_EQ(netlist_of(work.model()), netlist);

    const auto places = kept(work.model());
    work.good(make("place_on_board", R"({"layout":"layout-1","part":"R1","x":10,"y":5})"));
    EXPECT_EQ(kept(work.model()), places);
    const auto file = work.file();
    const auto again = core::from_json(*json::parse(file));
    const auto *reopened = std::get_if<core::Model>(&again);
    ASSERT_TRUE(reopened);
    EXPECT_EQ(kept(*reopened), places);
    EXPECT_EQ(shown(*reopened), after);
    EXPECT_EQ(json::write(core::to_json(*reopened)), file);

    ASSERT_EQ(work.run(make("tidy_schematic", "{}")), "ok");
    EXPECT_NE(kept(work.model()), places);
    EXPECT_EQ(shown(work.model()).parts, core::electronics::schematic_of(work.model(), true, {})->parts);
    EXPECT_EQ(netlist_of(work.model()), netlist);
    EXPECT_TRUE(work.document.undo());
    EXPECT_EQ(shown(work.model()), after);

    // A part that comes later finds room, one that goes leaves the others.
    work.good(make("add_electronic_part", R"({"library":"resistor","prefix":"R","value":"1 kΩ","pins":[{"number":"1"},{"number":"2"}]})"));
    work.good(make("connect_pins", R"({"from":"R3.1","to":"U1.D2"})"));
    const auto more = shown(work.model());
    expect_clear(*work.model().netlist, more);
    for (const auto &part : after.parts)
        EXPECT_EQ(drawn(more, part.designator).area, part.area) << part.designator;
}

// C4: what cannot be read is refused with the name of what is in the way.
TEST(schematic_layout, a_symbol_does_not_go_on_another) {
    Schematic work;
    EXPECT_EQ(work.run(move("R1", {0, 0}, 0)), "The circuit has no parts yet.");
    work.circuit();
    const auto sheet = shown(work.model());
    const auto file = work.file();
    const auto nano = drawn(sheet, "U1").at;
    EXPECT_EQ(work.run(move("R1", {nano.x / STEP, nano.y / STEP}, 0)), "There is no room for R1 here, because U1 and its names need it.");
    EXPECT_NE(work.run(move("X9", {0, 0}, 0)), "ok");
    EXPECT_NE(work.run(move("U1", {nano.x / STEP, nano.y / STEP}, 1)), "ok");
    EXPECT_EQ(work.file(), file);
}

// C4 and C5: whatever places are kept, the drawing says the netlist.
TEST(schematic_layout, kept_places_at_random_cannot_be_misread) {
    std::size_t moved = 0, refused = 0;
    for (std::uint32_t seed = 1; seed <= 120; ++seed) {
        SCOPED_TRACE(seed);
        Dice dice{std::mt19937(seed)};
        auto netlist = some_circuit(dice, 2 + dice.below(16));
        netlist.id = "netlist-1";
        core::Model model;
        model.netlist = std::make_shared<const Netlist>(netlist);
        core::Document document{model, core::builtin_commands()};
        for (int step = 0; step < 6; ++step) {
            const auto sheet = shown(*document.snapshot());
            const auto &part = sheet.parts[dice.below(sheet.parts.size())];
            const auto across = int(dice.below(21)) - 10, down = int(dice.below(21)) - 10;
            const At at{(part.at.x / STEP) + across, (part.at.y / STEP) + down};
            const auto done = document.execute(move(part.designator, at, part.turns[dice.below(part.turns.size())]));
            ++(std::holds_alternative<core::Refusal>(done) ? refused : moved);
        }
        const auto sheet = shown(*document.snapshot());
        expect_clear(netlist, sheet);
        // Places from a file may be anything, also on each other.
        Wish wish{.iec = seed % 2 == 0, .places = {}};
        for (const auto &part : netlist.parts)
            if (!dice.one_in(3)) {
                const auto across = int(dice.below(40)), down = int(dice.below(40));
                wish.places[part.designator] = {.at = {across * STEP, down * STEP}, .turn = int(dice.below(4))};
            }
        expect_clear(netlist, draw(netlist, by_library, wish));
        if (HasFailure())
            break;
    }
    std::printf("%zu moved, %zu refused\n", moved, refused);
    EXPECT_GT(moved, 100U);
    EXPECT_GT(refused, 50U);
}

// C6: a symbol of IEC stands where the American one does; only its lines differ.
TEST(schematic_layout, both_styles_have_the_same_places) {
    std::set<std::string> different;
    for (const auto &one : library::builtin_library().parts) {
        if (!one.electronic)
            continue;
        Netlist netlist;
        Part part;
        part.library = one.id;
        part.prefix = one.electronic->prefix;
        part.designator = part.prefix + "1";
        part.pins = one.electronic->pins;
        netlist.parts.push_back(part);
        const auto ansi = draw(netlist, by_library), iec = draw(netlist, by_library, {.iec = true, .places = {}});
        expect_clear(netlist, iec);
        ASSERT_FALSE(iec.parts.front().strokes.empty()) << one.id;
        ASSERT_FALSE(ansi.parts.front().strokes.empty()) << one.id;
        EXPECT_EQ(ansi.parts.front().area, iec.parts.front().area) << one.id;
        EXPECT_EQ(ansi.parts.front().pins, iec.parts.front().pins) << one.id;
        if (ansi.parts.front().strokes != iec.parts.front().strokes)
            different.insert(iec.parts.front().symbol);
    }
    EXPECT_TRUE(different.contains("resistor"));
    EXPECT_FALSE(different.contains("box"));
}

// C6: the style belongs to the project, and is no reason for a symbol to move.
TEST(schematic_layout, the_style_is_kept_with_the_project) {
    Schematic work;
    work.circuit();
    EXPECT_EQ(work.file().find("\"schematic\""), std::string::npos);
    const auto ansi = shown(work.model());
    work.good(make("set_symbol_style", R"({"style":"iec"})"));
    const auto iec = shown(work.model());
    EXPECT_NE(drawn(ansi, "R1").strokes, drawn(iec, "R1").strokes);
    for (const auto &part : ansi.parts)
        EXPECT_EQ(part.area, drawn(iec, part.designator).area);
    const auto again = core::from_json(*json::parse(work.file()));
    EXPECT_TRUE(std::get<core::Model>(again).schematic->iec);
    EXPECT_NE(work.run(make("set_symbol_style", R"({"style":"other"})")), "ok");
    EXPECT_TRUE(work.document.undo());
    EXPECT_EQ(shown(work.model()), ansi);
}

// C7: Tidy lays out a fresh drawing, and a circuit in rows says that it has no places.
TEST(schematic_layout, a_circuit_in_rows_cannot_be_moved) {
    Dice dice{std::mt19937(5)};
    auto netlist = some_circuit(dice, 501);
    netlist.id = "netlist-1";
    core::Model model;
    model.netlist = std::make_shared<const Netlist>(netlist);
    core::Document document{model, core::builtin_commands()};
    for (const auto &command : {move(netlist.parts.front().designator, {0, 0}, 0), make("tidy_schematic", "{}")}) {
        const auto done = document.execute(command);
        ASSERT_TRUE(std::holds_alternative<core::Refusal>(done));
        EXPECT_TRUE(std::get<core::Refusal>(done).reason.find("more than 500 parts") != std::string::npos);
    }
}
