/**
 * @file
 * Reading the preset files, finding the parts of a project that a preset means, and connecting them.
 */
#include "core/electronics/presets.h"

#include "core/electronics/join_nets.h"
#include "core/electronics/loose_wires.h"
#include "core/electronics/pin_assign.h"
#include "core/json_fields.h"
#include "core/profile_layers.h"
#include "core/schema.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using json_fields::text_of;
using json_fields::texts;

constexpr char BYTES[] = {
#include "presets.inc" // made by CMake: the files of data/presets, each with a zero at the end
};

const json::Object &object_in(const json::Value &value, std::string_view name) { return *value.member(name)->as<json::Object>(); }
const json::Array &list_in(const json::Value &value, std::string_view name) { return *value.member(name)->as<json::Array>(); }

/** A preset from its file; the tests read every one, so a fault is one of the build. */
Preset read_preset(const ProfileFile &file) {
    const auto read = json_of(file);
    const auto *content = std::get_if<json::Value>(&read);
    const auto problem = content ? schema::check(*content, *schema::definition("preset_file")) : std::optional(std::get<std::string>(read));
    if (problem)
        throw std::logic_error("The preset " + file.name + " cannot be used: " + *problem);
    Preset preset;
    preset.id = text_of(*content, "id");
    preset.name = text_of(*content, "name");
    preset.about = text_of(*content, "about");
    for (const auto &[key, kind] : object_in(*content, "kinds"))
        preset.kinds.emplace(key, PresetKind{.library = texts(kind.member("library")), .one = text_of(kind, "one"), .many = text_of(kind, "many")});
    for (const auto &one : list_in(*content, "parts"))
        preset.parts.push_back({.key = text_of(one, "key"), .kind = text_of(one, "kind"), .value = text_of(one, "value")});
    for (const auto &one : list_in(*content, "signals"))
        preset.signals.push_back({.pin = text_of(one, "pin"), .name = text_of(one, "name")});
    preset.power = texts(content->member("power"));
    preset.ground = texts(content->member("ground"));
    for (const auto &one : list_in(*content, "nets"))
        preset.nets.push_back({.name = text_of(one, "name"), .role = text_of(one, "role"), .pins = texts(one.member("pins"))});
    for (const auto &[library, pins] : object_in(*content, "controllers"))
        for (const auto &[signal, pin] : *pins.as<json::Object>())
            preset.controllers[library][signal] = *pin.as<std::string>();
    return preset;
}

std::string lower(std::string text) {
    std::ranges::transform(text, text.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; });
    return text;
}

bool wired(const Netlist &netlist, const Part &part) {
    return std::ranges::any_of(part.pins, [&](const Pin &pin) { return net_of(netlist, part.designator + "." + pin.number) != nullptr; });
}

/** The parts of a kind that a preset may use, those that nothing is connected to first; none that another controller drives. */
std::vector<const Part *> candidates(const PinBook &book, const PresetKind &kind, const Part &controller) {
    std::vector<const Part *> result;
    for (const auto &part : book.netlist().parts) {
        const bool other = std::ranges::any_of(part.pins, [&](const Pin &pin) {
            const auto on = book.controller_pin_of(part.designator + "." + pin.number);
            return !on.empty() && designator_of(on) != controller.designator;
        });
        if (!other && std::ranges::find(kind.library, part.library) != kind.library.end())
            result.push_back(&part);
    }
    std::ranges::stable_partition(result, [&](const Part *part) { return !wired(book.netlist(), *part); });
    return result;
}

/** The parts of the project that a preset means, by its keys. There are enough of them. */
std::map<std::string, std::string, std::less<>> matched(const PinBook &book, const Preset &preset, const Part &controller) {
    std::map<std::string, std::string, std::less<>> result;
    for (const auto &[name, kind] : preset.kinds) {
        auto left = candidates(book, kind, controller);
        std::vector<const PresetPart *> open;
        for (const auto &part : preset.parts)
            if (part.kind == name)
                open.push_back(&part);
        const auto take = [&](const auto &fits) {
            std::erase_if(open, [&](const PresetPart *wish) {
                const auto found = std::ranges::find_if(left, [&](const Part *part) { return fits(*wish, *part); });
                if (found == left.end())
                    return false;
                result.emplace(wish->key, (*found)->designator);
                left.erase(found);
                return true;
            });
        };
        // What a member wrote on a part counts first; one with another word on it is the last choice.
        take([](const PresetPart &wish, const Part &part) { return !wish.value.empty() && lower(wish.value) == lower(part.value); });
        take([](const PresetPart &, const Part &part) { return part.value.empty(); });
        take([](const PresetPart &, const Part &) { return true; });
    }
    return result;
}

/** The work of one preset on a model. */
class Work {
public:
    Work(Applied &result, const Preset &preset, const std::string &controller)
        : m_result(result), m_preset(preset), m_controller(controller),
          m_parts(matched(PinBook(result.model), preset, *part_named(*result.model.netlist, controller))) {}

    std::optional<Refusal> run() {
        write_values();
        for (const auto &step : {&Work::feed_parts, &Work::join_parts, &Work::signals})
            if (auto refused = (this->*step)())
                return refused;
        if (!m_changed)
            return Refusal{"Everything of the preset " + m_preset.name + " is connected already."};
        for (const auto &one : m_left)
            m_result.notices.push_back(one);
        return std::nullopt;
    }

private:
    Model &model() { return m_result.model; }
    std::string real(const std::string &pin) const {
        return m_parts.find(designator_of(pin))->second + "." + std::string(number_of_pin(pin));
    }
    const Net *net(const std::string &pin) { return net_of(*model().netlist, pin); }

    void write_values() {
        auto netlist = *model().netlist;
        for (const auto &wish : m_preset.parts)
            if (const auto part = std::ranges::find(netlist.parts, m_parts.at(wish.key), &Part::designator); part->value.empty())
                part->value = wish.value;
        model().netlist = std::make_shared<const Netlist>(std::move(netlist));
    }

    void leave(const std::string &pin) { m_left.push_back(PinBook(model()).said(pin) + " was connected already and was left as it is."); }

    std::optional<Refusal> feed_parts() {
        const PinBook book(model());
        const auto &controller = *part_named(book.netlist(), m_controller);
        const auto supply = supply_pin(book, controller), ground = ground_pin(book, controller);
        if (supply.empty() || ground.empty())
            return Refusal{"HackCAD does not know the supply pin of " + book.said_part(m_controller) + "."};
        for (const auto &[pins, to] : {std::pair(&m_preset.power, supply), std::pair(&m_preset.ground, ground)})
            for (const auto &one : *pins) {
                const auto pin = real(one);
                if (net(pin)) { // also on a net that is not the one of the controller: two supplies must not become one
                    if (net(pin) != net(to))
                        leave(pin);
                    continue;
                }
                if (auto refused = feed(model(), pin, to))
                    return refused;
                m_changed = true;
            }
        return std::nullopt;
    }

    std::optional<Refusal> join_parts() {
        for (const auto &one : m_preset.nets) {
            std::vector<std::string> pins;
            std::set<const Net *> nets;
            for (const auto &pin : one.pins) {
                pins.push_back(real(pin));
                nets.insert(net(pins.back()));
            }
            if (nets.size() == 1 && *nets.begin())
                continue;
            nets.erase(nullptr);
            // The wires of a motor on another output of its driver stay: joining them here would connect two outputs.
            if (nets.size() > 1 || (one.role.empty() && !nets.empty())) {
                leave(*std::ranges::find_if(pins, [&](const std::string &pin) { return net(pin) != nullptr; }));
                continue;
            }
            for (std::size_t i = 1; i < pins.size(); ++i)
                if (auto refused = feed(model(), pins[0], pins[i]))
                    return refused;
            if (nets.empty() && !one.name.empty())
                name_net(pins[0], one);
            m_changed = true;
        }
        return std::nullopt;
    }

    void name_net(const std::string &pin, const PresetNet &wish) {
        auto netlist = *model().netlist;
        const bool used = std::ranges::find(netlist.nets, wish.name, &Net::name) != netlist.nets.end();
        auto &made = *std::ranges::find(netlist.nets, net(pin)->id, &Net::id);
        made.name = used ? std::string() : wish.name;
        made.role = wish.role;
        model().netlist = std::make_shared<const Netlist>(std::move(netlist));
    }

    /** The signals: first those whose own pin is free, so that no other one takes it; then the rest; at last those that need an ADC. */
    std::optional<Refusal> signals() {
        const auto &pins = m_preset.controllers.find(part_named(*model().netlist, m_controller)->library)->second;
        std::vector<const PresetSignal *> moved;
        for (const auto &signal : m_preset.signals) {
            const auto pin = real(signal.pin);
            const PinBook book(model());
            if (net(pin) && (book.is_power(*net(pin)) || !book.controller_pin_of(pin).empty())) {
                leave(pin);
                continue;
            }
            const auto own = pins.find(signal.id());
            if (own == pins.end() || book.in_use(m_controller + "." + own->second)) {
                moved.push_back(&signal);
                continue;
            }
            if (auto refused = put(signal, pin, m_controller + "." + own->second))
                return refused;
        }
        for (const auto *signal : moved) {
            const auto pin = real(signal->pin);
            if (auto refused = put(*signal, pin, m_controller))
                return refused;
            if (const auto own = pins.find(signal->id()); own != pins.end()) {
                const PinBook book(model());
                m_result.notices.push_back(book.said(pin) + " went to " + book.label(book.controller_pin_of(pin)) + ", because " +
                                           book.label(m_controller + "." + own->second) + " is in use.");
            }
        }
        return std::nullopt;
    }

    std::optional<Refusal> put(const PresetSignal &signal, const std::string &pin, const std::string &to) {
        const auto made = assign(m_result, pin, to);
        if (const auto *refused = std::get_if<Refusal>(&made))
            return *refused;
        m_changed = true;
        const auto &on = std::get<std::string>(made);
        const auto &names = model().netlist->names;
        if (signal.name.empty() || designator_of(on) != m_controller || std::ranges::find(names, on, &CodeName::pin) != names.end() ||
            std::ranges::find(names, signal.name, &CodeName::name) != names.end())
            return std::nullopt;
        auto netlist = *model().netlist;
        netlist.names.push_back({.pin = on, .name = signal.name});
        model().netlist = std::make_shared<const Netlist>(std::move(netlist));
        return std::nullopt;
    }

    Applied &m_result;
    const Preset &m_preset;
    std::string m_controller;
    std::map<std::string, std::string, std::less<>> m_parts; ///< By key of the preset, the designator.
    std::vector<std::string> m_left;
    bool m_changed = false;
};

} // namespace

const std::vector<Preset> &presets() {
    static const auto loaded = [] {
        std::vector<Preset> all;
        for (const auto &file : embedded_files({BYTES, sizeof BYTES}))
            all.push_back(read_preset(file));
        return all;
    }();
    return loaded;
}

const Preset *preset_named(const std::string &id) {
    const auto found = std::ranges::find(presets(), id, &Preset::id);
    return found == presets().end() ? nullptr : &*found;
}

std::vector<Missing> missing_parts(const PinBook &book, const Preset &preset, const Part &controller) {
    std::vector<Missing> missing;
    for (const auto &[name, kind] : preset.kinds) {
        const auto needed = std::size_t(std::ranges::count(preset.parts, name, &PresetPart::kind));
        const auto there = candidates(book, kind, controller).size();
        if (there < needed)
            missing.push_back({name, needed, there});
    }
    return missing;
}

std::string missing_words(const Preset &preset, const std::vector<Missing> &missing) {
    std::string text;
    for (const auto &one : missing) {
        const auto &kind = preset.kinds.find(one.kind)->second;
        text += (text.empty() ? "This preset needs " : " It needs ") + std::to_string(one.needed) + " " + (one.needed == 1 ? kind.one : kind.many) +
                ". The project has " + (one.there == 0 ? std::string("none") : std::to_string(one.there)) + ".";
    }
    return text;
}

std::string controllers_of(const Preset &preset) {
    std::string text;
    for (const auto &[id, pins] : preset.controllers)
        if (const auto *part = library::find_part(library::builtin_library(), id))
            text += (text.empty() ? "" : ", ") + part->name;
    return text;
}

std::optional<Refusal> apply_preset(Applied &result, const Preset &preset, const std::string &controller) {
    if (!result.model.netlist || !part_named(*result.model.netlist, controller))
        return Refusal{"The circuit has no part " + controller + "."};
    {
        const PinBook book(result.model);
        const auto &part = *part_named(book.netlist(), controller);
        if (!book.is_controller(part))
            return Refusal{book.said_part(controller) + " is no controller that HackCAD knows the pins of."};
        if (!preset.controllers.contains(part.library))
            return Refusal{"The preset " + preset.name + " has no pins for " + book.said_part(controller) + ". It has them for: " + controllers_of(preset) + "."};
        if (const auto missing = missing_parts(book, preset, part); !missing.empty())
            return Refusal{missing_words(preset, missing)};
    }
    return Work(result, preset, controller).run();
}

} // namespace core::electronics
