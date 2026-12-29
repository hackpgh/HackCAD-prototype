// Instances and sub-assemblies: what the project keeps, where the parts stand, and that no geometry is copied (R-ASM-001, R-ASM-002, R-ASM-003 TC-3).
#include "core/assembly/instances.h"
#include "core/exchange/shapes.h"
#include "core/exchange/step_export.h"
#include "core/library/part.h"

#include "assembly_work.h"
#include "document_work.h"
#include "import_work.h"
#include "examples/library.h"
#include "step_text.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>

namespace {

using assembly_work::look;
using params_fixtures::refusal;
using params_fixtures::run;

constexpr const char *TURNED = "[-1,0,0,0,-1,0,0,0,1,300,0,0]";

/** A project as a file without the line breaks and indents, to replace something in it. */
std::string flat(const core::Model &model) {
    static const std::regex breaks(R"(\n *)"), gaps(R"(": )");
    return std::regex_replace(std::regex_replace(core::write(model), breaks, ""), gaps, "\":");
}

/** A plate of 200 x 120 x 12 mm in a part of its own, and what is done with it. */
struct Plates : core::Session {
    explicit Plates(core::Model model = {}) : core::Session(core::Project{std::move(model), nullptr}) {
        if (document().snapshot()->parts.empty()) {
            run(*this, commands::part("Side plate"));
            run(*this, commands::extrude("part-1", 200, 120, 12));
        }
    }

    const core::Model &model() const {
        kept_ = document().snapshot();
        return *kept_;
    }
    std::string text() const { return document_work::text(document()); }
    void act(const std::string &type, const std::string &args) { run(*this, commands::make(type, args)); }
    std::string refused(const std::string &type, const std::string &args) { return refusal(*this, commands::make(type, args)); }
    void place(const std::string &more = {}) { act("insert_instance", R"({"part":"part-1")" + more + "}"); }
    void hole(double diameter) {
        act("add_hole", R"({"part":"part-1","face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},)"
                        R"("kind":"simple","size":"custom","through":true,"positions":[{"x":60,"y":30}],"diameter":)" + std::to_string(diameter) + "}");
    }

    /** Where every part stands, by its path. */
    std::map<std::string, kernel::Motion> places() const {
        std::map<std::string, kernel::Motion> all;
        for (const auto &leaf : assembly::leaves(model()))
            all.emplace(leaf.path, leaf.at);
        return all;
    }

    eval::Results built() const {
        eval::Cache cache;
        return *eval::evaluate(eval::plan_of(model()), {.cache = cache});
    }

  private:
    mutable std::shared_ptr<const core::Model> kept_;
};

/** The farthest that a corner of a cube of 1 m around the origin of a part is from where it was. */
double apart(const kernel::Motion &a, const kernel::Motion &b) {
    double most = 0;
    for (const double x : {-500.0, 500.0})
        for (const double y : {-500.0, 500.0})
            for (const double z : {-500.0, 500.0}) {
                const auto p = kernel::applied(a, {x, y, z}), q = kernel::applied(b, {x, y, z});
                most = std::max(most, std::hypot(p.x - q.x, p.y - q.y, p.z - q.z));
            }
    return most;
}

std::size_t count(const std::string &text, const std::string &what) {
    std::size_t found = 0;
    for (auto at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
        ++found;
    return found;
}

double volume(const kernel::Shape &shape) { return kernel::volume_and_box(shape)->volume; }

// R-ASM-001 TC-1: the change of the source is in both, they stay where they are, and the file has one plate and two references.
TEST(Instances, FollowTheirSource) {
    Plates project;
    project.place();
    project.place(std::string(R"(,"at":)") + TURNED);
    const auto before = project.places();
    ASSERT_EQ(before.size(), 2u);
    project.hole(10);
    EXPECT_EQ(project.places().size(), 2u);
    for (const auto &[path, at] : project.places())
        EXPECT_LT(apart(at, before.at(path)), 1e-9) << path;
    const auto built = project.built();
    const double hole = std::numbers::pi * 25 * 12;
    for (const auto &source : core::exchange::sources(project.model(), built, assembly::all_placed(project.model()))) {
        ASSERT_TRUE(source.solid) << source.id << source.problem;
        EXPECT_NEAR(volume(source.solid->shape), 200 * 120 * 12 - hole, 0.01) << source.id;
    }
    const auto text = core::write(project.model());
    EXPECT_EQ(std::ranges::count_if(project.model().parts, [](const auto &part) { return !part->features.empty(); }), 1);
    EXPECT_EQ(project.model().instances.size(), 2u);
    EXPECT_EQ(text.find("vertices"), std::string::npos);
    EXPECT_EQ(text.find("triangles"), std::string::npos);

    // Saved and opened again: the same, byte for byte, and the next one gets a new ID.
    const auto read = core::read(text);
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    EXPECT_EQ(core::write(std::get<core::Model>(read)), text);
    Plates again(std::get<core::Model>(read));
    again.place();
    EXPECT_EQ(again.model().instances.back()->id, "inst-3");
    EXPECT_EQ(again.model().instances.back()->name, "Side plate 3");
}

// R-ASM-001 TC-2 as far as it goes without joints: the source is gone, or of a kind that this version does not know.
TEST(Instances, AreKeptWithoutTheirSource) {
    Plates project;
    project.place();
    project.place(std::string(R"(,"at":)") + TURNED);
    project.act("create_part", R"({"name":"Other"})");
    project.act("delete_part", R"({"part":"part-1"})");
    ASSERT_EQ(project.model().instances.size(), 2u);
    const auto view = look(project, "assembly");
    for (const auto &one : *view.member("instances")->as<json::Array>())
        EXPECT_NE(assembly_work::text_of(one, "missing"), "");
    EXPECT_LT(apart(project.places().at("inst-2"), assembly::motion_of({-1, 0, 0, 0, -1, 0, 0, 0, 1, 300, 0, 0})), 1e-9);
    EXPECT_TRUE(assembly::all_placed(project.model()).empty());
    // Another source at the same place mends it.
    project.act("set_instance", R"({"instance":"inst-2","part":"part-2"})");
    EXPECT_FALSE(assembly::is_missing(project.model(), *project.model().instances[1]));

    // What this version does not know is kept as it came, with fields of a later one such as its joints.
    auto text = flat(project.model());
    const std::string known = R"("source":{"id":"part-1","kind":"part"})";
    ASSERT_NE(text.find(known), std::string::npos);
    text.replace(text.find(known), known.size(), R"("grounded":true,"source":{"id":"rail.hackcad","kind":"file","sha":"12"})");
    const auto read = core::read(text);
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    Plates later(std::get<core::Model>(read));
    EXPECT_TRUE(assembly::is_missing(later.model(), *later.model().instances[0]));
    later.act("set_instance", R"({"instance":"inst-1","name":"Rail"})");
    const auto kept = flat(later.model());
    EXPECT_NE(kept.find(R"("sha":"12")"), std::string::npos);
    EXPECT_NE(kept.find(R"("grounded":true)"), std::string::npos);
}

// R-ASM-001 C6 (TC-3 without joints): every change is one step, there and back to the byte.
TEST(Instances, UndoAndRedo) {
    Plates project;
    std::vector<std::string> states{project.text()};
    const auto act = [&](const std::string &type, const std::string &args) {
        project.act(type, args);
        states.push_back(project.text());
    };
    act("insert_instance", R"({"part":"part-1"})");
    act("insert_instance", R"({"part":"part-1","name":"Right"})");
    act("move_instances", R"({"instances":["inst-1","inst-2"],"by":[0,1,0,-1,0,0,0,0,1,10,20,30]})");
    act("set_instance", R"({"instance":"inst-1","name":"Left","hidden":true,"mode":"reference"})");
    act("create_assembly", R"({"name":"Gantry","instances":["inst-1","inst-2"]})");
    act("create_assembly", R"({"name":"Spare"})");
    act("regroup_instances", R"({"instances":["inst-2"],"from":"inst-3","into":"inst-4"})");
    act("dissolve_assembly", R"({"instance":"inst-4"})");
    act("delete_instances", R"({"instances":["inst-3"]})");
    EXPECT_EQ(project.model().instances.size(), 1u);
    EXPECT_TRUE(project.model().assemblies.empty());
    for (std::size_t i = states.size() - 1; i-- > 0;) {
        EXPECT_TRUE(project.undo());
        EXPECT_EQ(project.text(), states[i]) << i;
    }
    for (std::size_t i = 1; i < states.size(); ++i) {
        EXPECT_TRUE(project.redo());
        EXPECT_EQ(project.text(), states[i]) << i;
    }
}

// R-ASM-001 C1: a component of the library becomes one part of the project, however often it is placed; another size is another part.
TEST(Instances, OfTheLibraryShareOnePart) {
    Plates project;
    const auto component = [](const std::string &more) { return R"({"library":)" + examples::inserted("ball-bearing-608", more) + "}"; };
    project.act("insert_instance", component(R"("as":"part")"));
    project.act("insert_instance", component(R"("as":"part")"));
    ASSERT_EQ(project.model().parts.size(), 2u);
    EXPECT_EQ(project.model().instances[0]->source, project.model().instances[1]->source);
    const auto &sizes = library::find_part(library::builtin_library(), "ball-bearing-608")->sizes;
    ASSERT_GT(sizes.size(), 1u);
    project.act("insert_instance", component(R"("as":"part","size":)" + json::write({sizes.back().name})));
    EXPECT_EQ(project.model().parts.size(), 3u);
    EXPECT_TRUE(project.undo());
    EXPECT_EQ(project.model().parts.size(), 2u);
}

TEST(Instances, RefuseWhatMakesNoSense) {
    Plates project;
    project.place();
    EXPECT_NE(project.refused("insert_instance", R"({"part":"part-9"})"), "");
    EXPECT_NE(project.refused("insert_instance", "{}"), "");
    EXPECT_NE(project.refused("insert_instance", R"({"part":"part-1","at":[1,0,0,0,1,0,0,0,-1,0,0,0]})"), "") << "a mirrored place";
    EXPECT_NE(project.refused("insert_instance", R"({"part":"part-1","into":"assembly-4"})"), "");
    EXPECT_NE(project.refused("set_instance", R"({"instance":"inst-1","name":" "})"), "");
    EXPECT_NE(project.refused("dissolve_assembly", R"({"instance":"inst-1"})"), "");
    EXPECT_NE(project.refused("delete_instances", R"({"instances":[]})"), "");
    project.place();
    EXPECT_NE(project.refused("set_instance", R"({"instance":"inst-1","name":"Side plate 2"})"), "");
}

// R-ASM-002 TC-1 as far as it goes without joints: a group moves as one, and its members keep their place in it.
TEST(SubAssembly, MovesAsOne) {
    Plates project;
    project.place();
    project.place(std::string(R"(,"at":)") + TURNED);
    const auto before = project.places();
    project.act("create_assembly", R"({"name":"Gantry","instances":["inst-1","inst-2"]})");
    EXPECT_LT(apart(project.places().at("inst-3/inst-1"), before.at("inst-1")), 1e-9);
    project.act("move_instances", R"({"instances":["inst-3"],"by":[1,0,0,0,1,0,0,0,1,150,0,0]})");
    for (const auto &[path, was] : before) {
        const auto now = project.places().at("inst-3/" + path);
        EXPECT_LT(apart(now, kernel::then(was, {.turn = {1, 0, 0, 0, 1, 0, 0, 0, 1}, .shift = {150, 0, 0}})), 1e-9);
        EXPECT_EQ(assembly::find(project.model(), path)->at, assembly::at_of(was));
    }
    // A second Gantry shows what is changed in the first.
    project.act("insert_instance", R"({"assembly":"assembly-1"})");
    EXPECT_EQ(project.places().size(), 4u);
    project.act("move_instances", R"({"instances":["inst-1"],"by":[1,0,0,0,1,0,0,0,1,0,0,7]})");
    EXPECT_NEAR(project.places().at("inst-4/inst-1").shift.z, 7, 1e-9);
    EXPECT_NEAR(project.places().at("inst-3/inst-1").shift.z, 7, 1e-9);
}

// R-ASM-002 TC-2: not inside itself, with the way named; 8 and more in one another work.
TEST(SubAssembly, IsNeverInsideItself) {
    Plates project;
    project.act("create_assembly", R"({"name":"A"})");                      // inst-1
    project.act("create_assembly", R"({"name":"B","into":"assembly-1"})"); // inst-2
    project.act("create_assembly", R"({"name":"C","into":"assembly-2"})"); // inst-3
    const auto was = project.text();
    EXPECT_NE(project.refused("regroup_instances", R"({"instances":["inst-1"],"into":"inst-1/inst-2/inst-3"})").find("A > B > C > A"), std::string::npos);
    EXPECT_NE(project.refused("insert_instance", R"({"assembly":"assembly-1","into":"assembly-3"})").find("A > B > C > A"), std::string::npos);
    EXPECT_NE(project.refused("insert_instance", R"({"assembly":"assembly-1","into":"assembly-1"})").find("A > A"), std::string::npos);
    EXPECT_EQ(project.text(), was);
    for (int i = 3; i < 8; ++i)
        project.act("create_assembly", R"({"name":"D)" + std::to_string(i) + R"(","into":"assembly-)" + std::to_string(i) + "\"}");
    project.place(R"(,"into":"assembly-8")");
    ASSERT_EQ(project.places().size(), 1u);
    EXPECT_EQ(count(project.places().begin()->first, "/"), 8u);
    // A file that says so is refused too, however long the way round is.
    auto text = flat(project.model());
    const std::string first = R"("id":"inst-1","mode":"part","name":"A")";
    ASSERT_NE(text.find(first), std::string::npos) << text;
    text.replace(text.find(first), first.size(), first + R"(,"parent":"assembly-8")");
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(core::read(text)));
}

// Sub-assemblies far too deep in one another are refused and not followed, in whatever order the file has them.
TEST(SubAssembly, HasALimitInDepthAndNumber) {
    for (const bool backwards : {false, true}) {
        core::Model model;
        for (int i = 1; i <= 5000; ++i) {
            const auto n = std::to_string(i);
            model.assemblies.push_back(std::make_shared<const assembly::SubAssembly>(assembly::SubAssembly{.id = "assembly-" + n, .name = n}));
            model.instances.push_back(std::make_shared<const assembly::Instance>(assembly::Instance{
                .id = "inst-" + n, .name = n, .parent = i == 1 ? "" : "assembly-" + std::to_string(i - 1), .kind = "assembly", .source = "assembly-" + n}));
        }
        if (backwards)
            std::ranges::reverse(model.assemblies);
        EXPECT_TRUE(assembly::wrong_in(model));
        EXPECT_TRUE(assembly::leaves(model).empty());
    }
    core::Model wide; // ten of each in the next: 10^9
    for (int i = 1; i <= 9; ++i) {
        const auto n = std::to_string(i);
        wide.assemblies.push_back(std::make_shared<const assembly::SubAssembly>(assembly::SubAssembly{.id = "assembly-" + n, .name = n}));
        for (int k = 0; k < 10; ++k)
            wide.instances.push_back(std::make_shared<const assembly::Instance>(assembly::Instance{.id = "inst-" + n + std::to_string(k), .name = n,
                .parent = "assembly-" + n, .kind = i == 9 ? "part" : "assembly", .source = i == 9 ? "part-1" : "assembly-" + std::to_string(i + 1)}));
    }
    EXPECT_TRUE(assembly::wrong_in(wide));
}

// R-ASM-002 TC-3 without joints: everything stays within 0.001 mm, also with turned groups and a group that stands elsewhere too.
TEST(SubAssembly, DissolvesInPlace) {
    Plates project;
    project.place();
    project.place(std::string(R"(,"at":)") + TURNED);
    project.act("create_assembly", R"({"name":"Gantry","instances":["inst-1","inst-2"]})");
    project.act("move_instances", R"({"instances":["inst-3"],"by":[0.8,0.6,0,-0.6,0.8,0,0,0,1,150,-20,3]})");
    auto before = project.places();
    project.act("dissolve_assembly", R"({"instance":"inst-3"})");
    EXPECT_LT(apart(project.places().at("inst-1"), before.at("inst-3/inst-1")), 0.001);
    EXPECT_LT(apart(project.places().at("inst-2"), before.at("inst-3/inst-2")), 0.001);
    EXPECT_TRUE(project.model().assemblies.empty());
    EXPECT_TRUE(project.undo());
    project.act("insert_instance", R"({"assembly":"assembly-1","at":[1,0,0,0,1,0,0,0,1,0,900,0]})");
    before = project.places();
    project.act("dissolve_assembly", R"({"instance":"inst-4"})");
    EXPECT_EQ(project.places().size(), 4u);
    EXPECT_EQ(project.places().at("inst-3/inst-1").shift.x, before.at("inst-3/inst-1").shift.x);
    EXPECT_LT(apart(project.places().at("inst-5"), before.at("inst-4/inst-1")), 0.001);

    // Out of a group and into it again: seen at the same place.
    before = project.places();
    project.act("regroup_instances", R"({"instances":["inst-1"],"from":"inst-3"})");
    EXPECT_LT(apart(project.places().at("inst-1"), before.at("inst-3/inst-1")), 0.001);
    project.act("regroup_instances", R"({"instances":["inst-1"],"into":"inst-3"})");
    EXPECT_LT(apart(project.places().at("inst-3/inst-1"), before.at("inst-3/inst-1")), 0.001);
}

// R-ASM-003 TC-3: the hole of 3 mm is in the STEP file, and a pin through it does not touch the plate; the names of the faces hold.
TEST(Instances, AreExportedWhole) {
    Plates project;
    project.hole(3);
    project.place(std::string(R"(,"at":)") + TURNED);
    project.place();
    project.place(R"(,"mode":"reference")");
    project.act("create_assembly", R"({"name":"Gantry","instances":["inst-1","inst-2","inst-3"]})");
    const auto names = assembly::all_placed(project.model());
    ASSERT_EQ(names, (std::vector<std::string>{"inst-4/inst-1:extrude-1", "inst-4/inst-2:extrude-1"}));
    const auto built = project.built();
    const auto sources = core::exchange::sources(project.model(), built, names);
    ASSERT_EQ(sources.size(), 2u);
    const auto &own = *built.body("extrude-1")->solid;
    for (const auto &source : sources) {
        ASSERT_TRUE(source.solid) << source.problem;
        EXPECT_EQ(source.solid->faces.size(), own.faces.size());
        EXPECT_NEAR(volume(source.solid->shape), 200 * 120 * 12 - std::numbers::pi * 2.25 * 12, 0.01);
    }
    // The same face has the same name in each, so what points at it holds.
    const auto low = [](const kernel::Shape &shape) { return kernel::bounding_box(shape)->low; };
    EXPECT_NEAR(low(sources[0].solid->shape).x - low(sources[1].solid->shape).x, 300 - (2 * low(own.shape).x + 200), 1e-6);
    for (std::size_t i = 0; i < own.faces.size(); ++i)
        EXPECT_NE(std::ranges::find(sources[0].solid->faces, own.faces[i]), sources[0].solid->faces.end());

    std::vector<const core::exchange::Source *> list;
    for (const auto &source : sources)
        list.push_back(&source);
    const auto text = step_text::written(core::exchange::step_bodies(list), kernel::StepForm::ap242, "Gantry");
    EXPECT_NE(text.find("CYLINDRICAL_SURFACE('',"), std::string::npos);
    EXPECT_EQ(count(text, "MANIFOLD_SOLID_BREP("), 1u) << "one shape at two places";
    const auto back = imports::taken("gantry.step", text);
    EXPECT_NE(json::write(back).find("Side plate"), std::string::npos);
}

} // namespace
