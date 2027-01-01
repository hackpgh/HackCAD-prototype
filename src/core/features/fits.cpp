/**
 * @file
 * Named fits (R-FEAT-023).
 */
#include "core/features/fits.h"

#include "core/kernel/measure.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>

namespace features {
namespace {

struct About {
    Fit fit;
    std::string_view name, label, feel, gap;
    double built_in;
};

constexpr std::array<About, 4> FITS{{{Fit::clearance, "clearance", "Clearance", "falls in freely", "clear", 0.25},
                                     {Fit::running, "running", "Running", "turns or slides", "run", 0.22},
                                     {Fit::slip, "slip", "Slip", "slides in by hand", "slip", 0.2},
                                     {Fit::press, "press", "Press", "pressed in, holds", "press", 0.05}}};

const About &about(Fit fit) { return FITS[static_cast<std::size_t>(fit)]; }

/** The value of a source with this name, or null. */
const double *value_in(const core::Source *source, std::string_view name) {
    if (!source)
        return nullptr;
    const auto found = source->values.find(name);
    return found == source->values.end() ? nullptr : &found->second;
}

/** The date of the test fit that set a value of a source; empty when none did (R-FEAT-025 C4). */
std::string tested_in(const core::Source &source, std::string_view name) {
    const auto marks = source.unknown.find("testFit");
    const auto *mark = marks == source.unknown.end() ? nullptr : marks->second.member(std::string(name));
    const auto *date = mark ? mark->member("date") : nullptr;
    const auto *text = date ? date->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

} // namespace

std::optional<Fit> fit_named(std::string_view name) {
    for (const auto &one : FITS)
        if (one.name == name)
            return one.fit;
    return std::nullopt;
}

std::string_view name(Fit fit) { return about(fit).name; }
std::string_view label(Fit fit) { return about(fit).label; }
std::string_view feel(Fit fit) { return about(fit).feel; }
std::string_view gap_name(Fit fit) { return about(fit).gap; }
double built_in(Fit fit) { return about(fit).built_in; }

bool on_machine(const core::Model &model) { return model.machine && model.based_on == "machining"; }

double printer_value(const core::Model &model, const std::string &name, double otherwise) {
    if (!model.printer)
        return otherwise;
    const auto found = model.printer->values.find(name);
    return found == model.printer->values.end() ? otherwise : found->second;
}

Gap gap_of(const core::Model &model, const core::Part *part, Fit fit) {
    const auto key = gap_name(fit);
    const auto from = [&](const core::Source &source, const char *where) {
        const std::string tested = tested_in(source, key);
        const std::string said = tested.empty() ? std::string(where) + "." + std::string(key) : "Test fit " + tested;
        return Gap{*value_in(&source, key), where, source.name + " · " + said, tested};
    };
    if (part && value_in(part->stock.get(), key)) // C6: the material's own gap
        return from(*part->stock, "stock");
    if (on_machine(model) && value_in(model.machine.get(), key))
        return from(*model.machine, "machine");
    if (!on_machine(model) && value_in(model.printer.get(), key))
        return from(*model.printer, "printer");
    // C7: no printer, or one without this gap.
    return Gap{built_in(fit), "default", model.printer || on_machine(model) ? "Built-in default" : "Built-in default · Choose a printer", {}};
}

double fitted(double size, Fit fit, double gap) { return fit == Fit::press ? size - gap : size + 2 * gap; }

std::optional<double> round_size(const kernel::Shape &shape) {
    const auto count = kernel::measure(shape);
    if (!count)
        return std::nullopt;
    std::optional<double> largest;
    for (int face = 1; face <= count->faces; ++face)
        if (const auto size = kernel::size_of(shape, kernel::Part::face, static_cast<std::uint32_t>(face));
            size && size->form == kernel::Form::cylinder && size->radius && (!largest || 2 * *size->radius > *largest))
            largest = 2 * *size->radius;
    return largest;
}

std::string number_text(double value) {
    char text[32];
    std::snprintf(text, sizeof text, "%.3f", std::abs(value) < 5e-4 ? 0.0 : value);
    std::string result = text;
    while (result.back() == '0')
        result.pop_back();
    if (result.back() == '.')
        result.pop_back();
    return result;
}

std::string sum_text(double size, Fit fit, double gap, bool round) {
    const std::string mark = round ? "Ø" : "";
    const auto result = mark + number_text(fitted(size, fit, gap));
    if (fit == Fit::press)
        return mark + number_text(size) + " − " + number_text(gap) + " = " + result;
    return mark + number_text(size) + " + " + number_text(gap) + " per side = " + result;
}

} // namespace features
