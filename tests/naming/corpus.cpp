#include "corpus.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <sstream>

namespace corpus {
namespace {

using kernel::Part;

std::vector<kernel::Looks> looks_of(const naming::Index &index, Part part) {
    std::vector<std::uint32_t> all(index.count(part));
    for (std::uint32_t i = 0; i < all.size(); ++i)
        all[i] = i + 1;
    return *kernel::looks(index.shape(), part, all);
}

bool is_at(const kernel::Looks &looks, const At &place) {
    const auto same = [](const std::optional<double> &wanted, double is) { return !wanted || std::abs(*wanted - is) < 1e-3; };
    if (kernel::name(looks.form) != place.form || !same(place.x, looks.centre.x) || !same(place.y, looks.centre.y) ||
        !same(place.z, looks.centre.z) || !same(place.size, looks.size))
        return false;
    if (place.axis == 0)
        return true;
    if (!looks.direction)
        return false;
    const auto &d = *looks.direction;
    return std::abs(place.axis == 'x' ? d.x : place.axis == 'y' ? d.y : d.z) > 0.999;
}

std::string number(double value) {
    std::ostringstream text;
    text << std::round(value * 100) / 100;
    return text.str();
}

std::string words(const std::vector<kernel::Looks> &all, const std::vector<std::uint32_t> &numbers) {
    std::string result;
    for (const auto i : numbers) {
        const auto &one = all[i - 1];
        result += (result.empty() ? "" : " and ") + std::string(kernel::name(one.form)) + " at " + number(one.centre.x) + ", " +
                  number(one.centre.y) + ", " + number(one.centre.z);
    }
    return result;
}

std::vector<eval::Step> plain(const std::vector<Step> &all) {
    std::vector<eval::Step> result;
    for (const auto &one : all)
        result.push_back(one.step);
    return result;
}

/** A project that was saved after `count` steps, with an edit: its steps where the edit puts them, and new ones between them. */
std::vector<Step> edited(const std::vector<Step> &base, std::size_t count, const std::vector<Step> &changed) {
    const auto place = [&](const Step &one) {
        return static_cast<std::size_t>(std::find_if(base.begin(), base.end(), [&](const Step &other) { return other.step.id == one.step.id; }) -
                                        base.begin());
    };
    std::size_t end = 0;
    for (std::size_t i = 0; i < changed.size(); ++i)
        if (place(changed[i]) < count)
            end = i + 1;
    std::vector<Step> result;
    for (std::size_t i = 0; i < end; ++i)
        if (const auto at = place(changed[i]); at < count || at == base.size())
            result.push_back(changed[i]);
    return result;
}

void add(Row &row, const Row &more) {
    row.edits += more.edits;
    row.rebuilt += more.rebuilt;
    row.right += more.right;
    row.marked += more.marked;
    row.lost += more.lost;
    row.wrong += more.wrong;
}

struct Run {
    Report &report;
    const naming::Resolver &resolve;
    eval::Cache &cache;

    void faulty(const std::string &where, const eval::BodyReport &body) {
        for (const auto &step : body.steps)
            if (step.state == eval::State::failed)
                report.faults.push_back(where + " does not build: " + step.name + ": " + step.failure->reason);
    }

    // Sorts what the steps found by where it lies.
    Row sort(const std::string &where, const std::vector<Step> &all, const eval::BodyReport &body, bool is_edited) {
        Row row;
        for (std::size_t s = 0; s < all.size(); ++s) {
            const auto &picks = body.steps[s].picks;
            if (picks.empty() || all[s].step.suppressed)
                continue;
            const auto before = steps::index_of(steps::build(plain({all.begin(), all.begin() + static_cast<std::ptrdiff_t>(s)}), cache, false, resolve));
            for (std::size_t i = 0; i < picks.size(); ++i) {
                const auto &outcome = picks[i].outcome;
                const auto &place = all[s].places.at(i);
                const auto looks = looks_of(before, all[s].step.picks[i].part);
                std::vector<std::uint32_t> there;
                for (std::uint32_t n = 1; n <= looks.size(); ++n)
                    if (!place.form.empty() && is_at(looks[n - 1], place))
                        there.push_back(n);
                const auto what = where + ", " + all[s].step.name + ", " + all[s].step.picks[i].path;
                if (there.empty() && !place.form.empty())
                    report.faults.push_back(what + ": nothing is at the stated place, " + corpus::words(place));
                auto found = outcome.numbers;
                std::sort(found.begin(), found.end());
                if (outcome.state == naming::Outcome::State::likely) {
                    ++row.marked;
                } else if (outcome.state == naming::Outcome::State::lost) {
                    ++row.lost;
                } else if (found == there) {
                    ++row.right;
                } else {
                    ++row.wrong;
                    report.wrong.push_back(what + ": found " + words(looks, found) + ", must be " +
                                           (place.form.empty() ? "gone" : corpus::words(place) + " (" + words(looks, there) + ")"));
                }
            }
        }
        if (!is_edited && (row.marked > 0 || row.lost > 0 || row.wrong > 0))
            report.faults.push_back(where + ": not every reference is right before an edit");
        return row;
    }

    void model(const Model &model) {
        auto base = model.make(model.sizes);
        {
            auto all = plain(base);
            const auto body = steps::build(all, cache, true);
            faulty(model.name, body);
            steps::note(all, body);
            for (std::size_t i = 0; i < all.size(); ++i)
                base[i].step = all[i];
        }
        std::set<const Edit *> used;
        for (std::size_t count = 1; count <= base.size(); ++count) {
            ++report.saved;
            const auto saved = model.name + " after " + std::to_string(count) + " steps";
            const std::vector<Step> before(base.begin(), base.begin() + static_cast<std::ptrdiff_t>(count));
            const auto was = steps::build(plain(before), cache, false, resolve);
            sort(saved, before, was, false);
            for (const auto &edit : model.edits) {
                auto sizes = model.sizes;
                for (const auto &[name, value] : edit.changes)
                    sizes.at(name) = value;
                auto after = edited(base, count, model.make(sizes));
                for (auto &one : after)
                    for (const auto &old : before)
                        if (old.step.id == one.step.id)
                            for (std::size_t i = 0; i < one.step.picks.size(); ++i)
                                one.step.picks[i].seen = old.step.picks.at(i).seen;
                const auto is = steps::build(plain(after), cache, false, resolve);
                if (is.up_to_date && is.key == was.key)
                    continue; // It edits a step that this one does not have yet.
                used.insert(&edit);
                const auto where = saved + ", " + edit.words;
                auto row = sort(where, after, is, true);
                row.edits = 1;
                row.rebuilt = is.up_to_date ? 1 : 0;
                if (!is.up_to_date)
                    report.failed.push_back(where + ": " + is.failed);
                add(report.all, row);
                add(report.models[model.name], row);
                add(report.kinds[edit.type + " " + name(edit.kind)], row);
            }
        }
        for (const auto &edit : model.edits)
            if (!used.contains(&edit))
                report.faults.push_back(model.name + ", " + edit.words + ": changes nothing");
    }
};

std::string line(const std::string &name, const Row &row) {
    std::ostringstream text;
    text << name << ": edits " << row.edits << ", rebuilt " << row.rebuilt << ", right " << row.right << ", marked " << row.marked
         << ", lost " << row.lost << ", wrong " << row.wrong << "\n";
    return text.str();
}

int percent(int part, int all) { return all == 0 ? 100 : part * 100 / all; }

} // namespace

const char *name(Kind kind) {
    static const char *const names[] = {"resize", "divide", "merge", "draw again", "reorder", "suppress"};
    return names[static_cast<int>(kind)];
}

std::string words(const At &place) {
    std::string text = place.form.empty() ? "gone" : place.form;
    if (place.axis != 0)
        text += std::string(" along ") + place.axis;
    for (const auto &[axis, value] : {std::pair{" X = ", place.x}, {" Y = ", place.y}, {" Z = ", place.z}, {" size = ", place.size}})
        if (value)
            text += axis + number(*value);
    return text;
}

Report run(const std::vector<Model> &models, const naming::Resolver &resolve) {
    Report report;
    for (const auto &model : models) {
        eval::Cache cache;
        Run{report, resolve, cache}.model(model);
    }
    return report;
}

bool Report::passes() const { return wrong.empty() && faults.empty() && all.rebuilt * 100 >= all.edits * 95; }

std::string Report::text() const {
    std::ostringstream text;
    text << "models: " << saved << "\n" << line("all", all);
    text << "shares: " << percent(all.rebuilt, all.edits) << "% of the edits rebuilt, "
         << percent(all.right, all.right + all.marked + all.lost + all.wrong) << "% of the references right\n";
    for (const auto &[name, row] : kinds)
        text << line(name, row);
    for (const auto &[name, row] : models)
        text << line("model " + name, row);
    for (const auto &one : failed)
        text << "failed: " << one << "\n";
    for (const auto &one : wrong)
        text << "WRONG: " << one << "\n";
    for (const auto &one : faults)
        text << "FAULT: " << one << "\n";
    return text.str();
}

std::string difference(const Report &report, const std::string &accepted) {
    const auto lines = [](const std::string &text) {
        std::vector<std::string> result;
        std::istringstream in(text);
        for (std::string one; std::getline(in, one);) {
            if (!one.empty() && one.back() == '\r')
                one.pop_back();
            result.push_back(one);
        }
        return result;
    };
    const auto is = lines(report.text()), was = lines(accepted);
    std::string result;
    for (const auto &one : was)
        if (std::count(is.begin(), is.end(), one) == 0)
            result += "was " + one + "\n";
    for (const auto &one : is)
        if (std::count(was.begin(), was.end(), one) == 0)
            result += "is  " + one + "\n";
    return result;
}

std::vector<std::string> gaps(const std::vector<Model> &models) {
    std::vector<std::string> result;
    for (const auto &type : steps::features())
        for (const auto kind : {Kind::resize, Kind::divide, Kind::merge, Kind::draw_again, Kind::reorder, Kind::suppress}) {
            const bool has = std::any_of(models.begin(), models.end(), [&](const Model &model) {
                return std::any_of(model.edits.begin(), model.edits.end(), [&](const Edit &edit) { return edit.type == type && edit.kind == kind; });
            });
            if (!has)
                result.push_back(type + ": " + name(kind));
        }
    return result;
}

} // namespace corpus
