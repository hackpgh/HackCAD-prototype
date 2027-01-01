/**
 * @file
 * From a STEP file to bodies.
 */
#include "core/kernel/inside.h"
#include "core/kernel/shape_read.h"
#include "core/kernel/step_common.h"

#include <BRepBndLib.hxx>
#include <BRepBuilderAPI_Sewing.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <DESTEP_Parameters.hxx>
#include <Interface_Check.hxx>
#include <Interface_EntityIterator.hxx>
#include <Interface_Graph.hxx>
#include <Interface_Protocol.hxx>
#include <Message.hxx>
#include <Message_Messenger.hxx>
#include <Message_Printer.hxx>
#include <NCollection_HArray1.hxx>
#include <NCollection_Sequence.hxx>
#include <Quantity_Color.hxx>
#include <STEPCAFControl_Reader.hxx>
#include <STEPConstruct_ExternRefs.hxx>
#include <STEPControl_Reader.hxx>
#include <StepBasic_ConversionBasedUnit.hxx>
#include <StepBasic_ProductDefinition.hxx>
#include <StepData_StepModel.hxx>
#include <StepGeom_Pcurve.hxx>
#include <StepGeom_PcurveOrSurface.hxx>
#include <StepGeom_Surface.hxx>
#include <StepGeom_SurfaceCurve.hxx>
#include <StepRepr_MappedItem.hxx>
#include <StepRepr_NextAssemblyUsageOccurrence.hxx>
#include <StepRepr_Representation.hxx>
#include <StepRepr_RepresentationMap.hxx>
#include <StepShape_Edge.hxx>
#include <StepShape_FaceBound.hxx>
#include <StepShape_FaceSurface.hxx>
#include <StepShape_Loop.hxx>
#include <StepShape_Vertex.hxx>
#include <TCollection_AsciiString.hxx>
#include <TCollection_HAsciiString.hxx>
#include <TDF_Label.hxx>
#include <TDataStd_Name.hxx>
#include <TopExp_Explorer.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Solid.hxx>
#include <TransferBRep.hxx>
#include <Transfer_TransientProcess.hxx>
#include <XCAFApp_Application.hxx>
#include <XCAFDoc_ColorTool.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <XSControl_TransferReader.hxx>
#include <XSControl_WorkSession.hxx>
#include <gp_Trsf.hxx>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ios>
#include <istream>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <sstream>
#include <streambuf>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace kernel {

std::unique_lock<std::mutex> step_lock() {
    static std::mutex mutex;
    std::unique_lock lock(mutex);
    static const bool quiet = [] { // it tells a terminal about every file; a program without one has nobody to tell
        Message::DefaultMessenger()->RemovePrinters(STANDARD_TYPE(Message_Printer));
        return true;
    }();
    static_cast<void>(quiet);
    return lock;
}

occ::handle<TDocStd_Document> step_document() {
    occ::handle<TDocStd_Document> document;
    XCAFApp_Application::GetApplication()->NewDocument("BinXCAF", document);
    XCAFDoc_DocumentTool::SetLengthUnit(document, 0.001); // in metres
    return document;
}

namespace {

/** How much of the work is reading the text; making shapes is the rest. */
constexpr double TEXT_SHARE = 0.4;
/** Deeper than any real file goes, and not too deep for the stack of a thread: the kernel follows references by calling itself. */
constexpr int DEEPEST_REFERENCE = 200;
constexpr int DEEPEST_ASSEMBLY = 100;

constexpr int DEEPEST_BRACKET = 100;

/** Follows the brackets of the text as the kernel's own reader does, which calls itself for each one inside another. */
class Brackets {
  public:
    explicit Brackets(std::string_view bytes) : bytes_(bytes) {}

    /** Reads on up to `end`; false when brackets lie too deep in each other. */
    bool shallow_to(std::size_t end) {
        for (; at_ < end; ++at_) {
            const char c = bytes_[at_], next = at_ + 1 < bytes_.size() ? bytes_[at_ + 1] : '\0';
            if (within_ == Within::comment)
                within_ = c == '*' && next == '/' ? Within::nothing : within_;
            else if (within_ == Within::text)
                within_ = c == '\'' && text_ends() ? Within::nothing : within_;
            else if (c == '/' && next == '*')
                within_ = Within::comment, ++at_;
            else if (c == '\'')
                within_ = Within::text;
            else if (c == '(' && ++depth_ > DEEPEST_BRACKET)
                return false;
            else if (c == ')')
                depth_ = std::max(depth_ - 1, 0);
        }
        return true;
    }

  private:
    enum class Within : std::uint8_t { nothing, comment, text };

    /** A quote ends a text only where a comma or a bracket comes next. */
    bool text_ends() const {
        const auto next = bytes_.find_first_not_of(" \"\r\n", at_ + 1);
        return next != std::string_view::npos && (bytes_[next] == ',' || bytes_[next] == ')');
    }

    std::string_view bytes_;
    std::size_t at_ = 0;
    Within within_ = Within::nothing;
    int depth_ = 0;
};

/** The bytes of the file, a piece at a time, so that the watch is asked in between. It ends early when told to. */
class WatchedBytes : public std::streambuf {
  public:
    WatchedBytes(std::string_view bytes, const Watch &watch) : bytes_(bytes), brackets_(bytes), watch_(watch) {}
    bool stopped() const { return stopped_; }

  protected:
    int_type underflow() override {
        if (next_ >= bytes_.size() || stopped_)
            return traits_type::eof();
        if (watch_ && watch_(TEXT_SHARE * static_cast<double>(next_) / static_cast<double>(bytes_.size()))) {
            stopped_ = true;
            return traits_type::eof();
        }
        const auto piece = std::min<std::size_t>(bytes_.size() - next_, std::size_t{1} << 18);
        if (!brackets_.shallow_to(next_ + piece)) {
            next_ = bytes_.size(); // the text ends here, in the middle, which is an error
            return traits_type::eof();
        }
        auto *from = const_cast<char *>(bytes_.data()) + next_; // a stream buffer reads through a pointer that could write
        setg(from, from, from + piece);
        next_ += piece;
        return traits_type::to_int_type(*from);
    }

  private:
    std::string_view bytes_;
    Brackets brackets_;
    const Watch &watch_;
    std::size_t next_ = 0;
    bool stopped_ = false;
};

Failure unreadable(std::string reason) { return Failure{Error::bad_input, std::move(reason)}; }
Failure too_many() { return unreadable("It has more than " + std::to_string(MOST_PLACES) + " parts in its assembly."); }
Failure stopped() { return Failure{Error::bad_input, std::string(STEP_STOPPED)}; }

/** What the first and the last bytes say about a file; nothing when it can be a whole STEP file. */
std::optional<Failure> not_step(std::string_view bytes) {
    const auto start = bytes.find_first_not_of(std::string_view(" \t\r\n\xEF\xBB\xBF"));
    if (start == std::string_view::npos || bytes.substr(start, 12) != "ISO-10303-21")
        return unreadable("It isn't a STEP file.");
    constexpr std::size_t LAST = 4096; // some programs add a signature or empty lines
    if (bytes.substr(bytes.size() - std::min(bytes.size(), LAST)).find("END-ISO-10303-21") == std::string_view::npos)
        return unreadable("Its end is missing. Maybe it was not copied or downloaded completely.");
    return {};
}

/** References of things to things, numbered from 1. */
using References = std::vector<std::vector<int>>;

/** What following the references of a file shows. Found without calling itself: a bad file could make that too deep. */
struct Order {
    bool ends = true;      ///< Whether it always ends after the most steps that were allowed.
    std::vector<int> last; ///< The numbers, each after all that it refers to, except in a circle.
};

Order order_of(const References &references, int deepest) {
    enum class State : std::uint8_t { unseen, open, done };
    std::vector<State> states(references.size());
    std::vector<int> depths(references.size());
    struct Visit {
        std::size_t number, next;
    };
    std::vector<Visit> path;
    Order result;
    result.last.reserve(references.size());
    const auto deepen = [&](std::size_t number, std::size_t to) {
        depths[number] = std::max(depths[number], depths[to] + 1);
        result.ends = result.ends && depths[number] <= deepest;
    };
    for (std::size_t first = 1; first < references.size(); ++first) {
        if (states[first] != State::unseen)
            continue;
        states[first] = State::open;
        path.push_back({first, 0});
        while (!path.empty()) {
            const auto number = path.back().number;
            if (path.back().next == references[number].size()) {
                states[number] = State::done;
                result.last.push_back(static_cast<int>(number));
                path.pop_back();
                if (!path.empty())
                    deepen(path.back().number, number);
                continue;
            }
            const auto to = static_cast<std::size_t>(references[number][path.back().next++]);
            if (states[to] == State::unseen) {
                states[to] = State::open;
                path.push_back({to, 0});
            } else if (states[to] == State::done) {
                deepen(number, to);
            } else {
                result.ends = false;
            }
        }
    }
    return result;
}

/**
 * Keeps the entities of a file until the kernel has let go of them, and then lets go of each before those that it refers to. Left to
 * itself the first of a long row would take the next with it, and so on until the stack is full.
 */
class Entities {
  public:
    Entities() = default;
    ~Entities() {
        for (auto one = kept_.rbegin(); one != kept_.rend(); ++one)
            one->Nullify();
    }
    Entities(const Entities &) = delete;
    Entities &operator=(const Entities &) = delete;
    void keep(const Interface_InterfaceModel &model, const std::vector<int> &order) {
        kept_.reserve(order.size());
        for (const int number : order)
            kept_.push_back(model.Value(number));
    }

  private:
    std::vector<occ::handle<Standard_Transient>> kept_;
};

/** What each entity of the file names. */
References references_of(const Interface_Graph &graph) {
    References result(static_cast<std::size_t>(graph.Size()) + 1);
    for (int i = 1; i <= graph.Size(); ++i)
        for (auto shared = graph.Shareds(graph.Entity(i)); shared.More(); shared.Next())
            if (const int to = graph.EntityNumber(shared.Value()); to > 0)
                result[static_cast<std::size_t>(i)].push_back(to);
    return result;
}

/** Takes the curves in the surfaces of its faces from an edge, which has its curve in space too. The kernel then finds them itself. */
void without_surfaces(StepGeom_SurfaceCurve &curve) {
    curve.SetAssociatedGeometry(new NCollection_HArray1<StepGeom_PcurveOrSurface>(1, 2)); // it looks at two of a seam without counting
}

/** What damage in the entities of a file means for it. */
enum class Damage {
    none,
    in_colours, ///< Or in other things of the drawing, which are not needed.
    in_shapes,  ///< In something that every shape needs.
};

/**
 * Whether all that is wrong with an entity is that a unit made from another one, such as the degree, does not name its dimensions.
 * Files of connector makers have a `*` there; its kind and its factor say what the kernel asks for.
 */
bool only_lacks_dimensions(const occ::handle<Standard_Transient> &entity, const Interface_Check &check) {
    const auto unit = occ::down_cast<StepBasic_ConversionBasedUnit>(entity);
    return !unit.IsNull() && check.NbFails() == 1 && unit->Dimensions().IsNull() && !unit->ConversionFactor().IsNull();
}

/**
 * Keeps the kernel away from entities that were not read completely: it takes for granted that what they name is there, and ends the
 * program where it is not. A face that needs one loses its surface, which the kernel passes over and which counts it as failed.
 */
Damage set_aside(const Interface_InterfaceModel &model, const References &references) {
    std::vector<std::vector<int>> users(references.size());
    for (std::size_t i = 1; i < references.size(); ++i)
        for (const int to : references[i])
            users[static_cast<std::size_t>(to)].push_back(static_cast<int>(i));
    std::vector<int> waiting;
    std::vector<bool> seen(references.size());
    Damage damage = Damage::none;
    for (int i = 1; i <= model.NbEntities(); ++i)
        if (const auto check = model.Check(i, true); check->HasFailed() && !only_lacks_dimensions(model.Value(i), *check)) {
            waiting.push_back(i);
            seen[static_cast<std::size_t>(i)] = true;
        }
    for (int i = 1; i <= model.NbEntities(); ++i)
        if (const auto curve = occ::down_cast<StepGeom_SurfaceCurve>(model.Value(i));
            !curve.IsNull() && (curve->AssociatedGeometry().IsNull() || curve->NbAssociatedGeometry() < 2))
            without_surfaces(*curve);
    while (!waiting.empty()) {
        const int number = waiting.back();
        waiting.pop_back();
        const auto entity = model.Value(number);
        if (const auto face = occ::down_cast<StepShape_FaceSurface>(entity); !face.IsNull()) {
            face->SetFaceGeometry({});
            continue;
        }
        const std::string_view type = entity->DynamicType()->Name();
        const bool part_of_a_face = type.starts_with("StepGeom_") || entity->IsKind(STANDARD_TYPE(StepShape_Vertex)) ||
                                    entity->IsKind(STANDARD_TYPE(StepShape_Edge)) || entity->IsKind(STANDARD_TYPE(StepShape_Loop)) ||
                                    entity->IsKind(STANDARD_TYPE(StepShape_FaceBound)) || type == "StepData_UndefinedEntity";
        if (type.starts_with("StepVisual_"))
            damage = std::max(damage, Damage::in_colours);
        else if (!part_of_a_face && (type.starts_with("StepShape_") || type.starts_with("StepRepr_") || type.starts_with("StepBasic_Product") ||
                                     type.find("Unit") != std::string_view::npos))
            return Damage::in_shapes;
        else if (part_of_a_face)
            for (const int user : users[static_cast<std::size_t>(number)]) {
                const auto curve = occ::down_cast<StepGeom_SurfaceCurve>(model.Value(user));
                if (!curve.IsNull() && entity->IsKind(STANDARD_TYPE(StepGeom_Pcurve)) && !model.Check(user, true)->HasFailed()) {
                    without_surfaces(*curve); // the face on the other side of the edge may be whole
                } else if (!seen[static_cast<std::size_t>(user)]) {
                    seen[static_cast<std::size_t>(user)] = true;
                    waiting.push_back(user);
                }
            }
    }
    return damage;
}

/** Which products and drawings of shapes stand in which: both ways that a file has to put one thing at several places. */
References assembly_of(const Interface_InterfaceModel &model) {
    References result(static_cast<std::size_t>(model.NbEntities()) + 1);
    const auto add = [&](const occ::handle<Standard_Transient> &whole, const occ::handle<Standard_Transient> &part) {
        const int from = whole.IsNull() ? 0 : model.Number(whole), to = part.IsNull() ? 0 : model.Number(part);
        if (from > 0 && to > 0)
            result[static_cast<std::size_t>(from)].push_back(to);
    };
    for (int i = 1; i <= model.NbEntities(); ++i) {
        const auto entity = model.Value(i);
        if (const auto use = occ::down_cast<StepRepr_NextAssemblyUsageOccurrence>(entity); !use.IsNull())
            add(use->RelatingProductDefinition(), use->RelatedProductDefinition());
        else if (const auto drawing = occ::down_cast<StepRepr_Representation>(entity); !drawing.IsNull() && !drawing->Items().IsNull())
            for (int item = 1; item <= drawing->NbItems(); ++item)
                if (const auto copy = occ::down_cast<StepRepr_MappedItem>(drawing->ItemsValue(item));
                    !copy.IsNull() && !copy->MappingSource().IsNull())
                    add(drawing, copy->MappingSource()->MappedRepresentation());
    }
    return result;
}

/** At how many places the things of an assembly stand, counted up to a little over the most that are allowed. */
std::size_t places_of(const References &assembly, const std::vector<int> &order) {
    std::vector<std::size_t> places(assembly.size());
    std::vector<bool> within(assembly.size());
    for (const int number : order) {
        auto &own = places[static_cast<std::size_t>(number)];
        for (const int part : assembly[static_cast<std::size_t>(number)]) {
            own = std::min(own + places[static_cast<std::size_t>(part)], MOST_PLACES + 1);
            within[static_cast<std::size_t>(part)] = true;
        }
        own = std::max<std::size_t>(own, 1);
    }
    std::size_t all = 0;
    for (std::size_t i = 1; i < assembly.size(); ++i)
        if (!within[i] && !assembly[i].empty())
            all += places[i];
    return all;
}

/** Whether the kernel would open another file for this one. A project never reads what the member did not choose. */
std::optional<Failure> refers_to_files(const occ::handle<XSControl_WorkSession> &session) {
    STEPConstruct_ExternRefs others(session);
    others.LoadExternRefs();
    for (int i = 1; i <= others.NbExternRefs(); ++i) {
        const auto format = others.Format(i);
        const auto *file = others.FileName(i);
        const bool step = format.IsNull() || std::string_view(format->ToCString()).starts_with("STEP");
        if (step && file && *file)
            return unreadable("Its parts are in other files, such as \"" + std::string(file) + "\". Export it as one file, or import the parts.");
    }
    return {};
}

/** The faces that the file uses, and how many of them made no face. */
std::pair<std::uint32_t, std::uint32_t> count_faces(const occ::handle<XSControl_WorkSession> &session, const References &references) {
    const auto model = session->Model();
    const auto process = session->TransferReader()->TransientProcess();
    std::vector<bool> used(references.size());
    for (const auto &these : references)
        for (const int to : these)
            used[static_cast<std::size_t>(to)] = true;
    std::uint32_t all = 0, failed = 0;
    for (int i = 1; i <= model->NbEntities(); ++i) {
        const auto face = occ::down_cast<StepShape_FaceSurface>(model->Value(i));
        if (face.IsNull() || !used[static_cast<std::size_t>(i)])
            continue;
        ++all;
        if (TransferBRep::ShapeResult(process, face).IsNull())
            ++failed;
    }
    return {all, failed};
}

bool closed_shells(const TopoDS_Shape &shape) {
    bool any = false;
    for (TopExp_Explorer shell(shape, TopAbs_SHELL); shell.More(); shell.Next()) {
        if (!BRep_Tool::IsClosed(shell.Current()))
            return false;
        any = true;
    }
    return any;
}

/** Shapes side by side; one of them alone as it is. */
TopoDS_Shape together(const std::vector<TopoDS_Shape> &shapes) {
    if (shapes.size() == 1)
        return shapes.front();
    const BRep_Builder builder;
    TopoDS_Compound all;
    builder.MakeCompound(all);
    for (const auto &shape : shapes)
        builder.Add(all, shape);
    return all;
}

/** The solids and the loose surfaces of a product. */
struct Sorted {
    std::vector<TopoDS_Shape> solids, surfaces;
};

void add_closed(Sorted &sorted, const TopoDS_Shape &shell) {
    const BRep_Builder builder;
    TopoDS_Solid solid;
    builder.MakeSolid(solid);
    builder.Add(solid, shell);
    sorted.solids.push_back(oriented_solid(solid));
}

/** Faces that no solid holds, sewn together: closed ones become solids. */
void sew(Sorted &sorted, const std::vector<TopoDS_Shape> &faces) {
    BRepBuilderAPI_Sewing work(REPAIRED_GAP);
    for (const auto &face : faces)
        work.Add(face);
    work.Perform();
    const auto sewn = work.SewedShape().IsNull() ? together(faces) : work.SewedShape();
    std::vector<TopoDS_Shape> open;
    for (TopExp_Explorer shell(sewn, TopAbs_SHELL); shell.More(); shell.Next())
        if (BRep_Tool::IsClosed(shell.Current()))
            add_closed(sorted, shell.Current());
        else
            open.push_back(shell.Current());
    for (TopExp_Explorer face(sewn, TopAbs_FACE, TopAbs_SHELL); face.More(); face.Next())
        open.push_back(face.Current());
    if (!open.empty())
        sorted.surfaces.push_back(together(open));
}

/** Whether a face has a surface to work with: a file can have one that is only triangles. */
bool has_surface(const TopoDS_Shape &face) {
    TopLoc_Location place;
    return !BRep_Tool::Surface(TopoDS::Face(face), place).IsNull();
}

/** Takes a product apart, and repairs what is nearly closed (R-XCH-006 C7). */
Sorted sorted(const TopoDS_Shape &shape) {
    Sorted result;
    std::vector<TopoDS_Shape> loose;
    const auto keep = [&](const TopoDS_Shape &part) {
        for (TopExp_Explorer face(part, TopAbs_FACE); face.More(); face.Next())
            if (has_surface(face.Current()))
                loose.push_back(face.Current());
    };
    for (TopExp_Explorer solid(shape, TopAbs_SOLID); solid.More(); solid.Next())
        if (closed_shells(solid.Current()))
            result.solids.push_back(oriented_solid(solid.Current()));
        else
            keep(solid.Current());
    for (TopExp_Explorer face(shape, TopAbs_FACE, TopAbs_SOLID); face.More(); face.Next())
        if (has_surface(face.Current()))
            loose.push_back(face.Current());
    if (!loose.empty())
        sew(result, loose);
    return result;
}

std::string text_of(const TCollection_ExtendedString &text) { return TCollection_AsciiString(text).ToCString(); }

std::string name_of(const TDF_Label &label) {
    occ::handle<TDataStd_Name> name;
    return label.FindAttribute(TDataStd_Name::GetID(), name) ? text_of(name->Get()) : std::string();
}

std::string hex(const Quantity_Color &colour) {
    std::string text = Quantity_Color::ColorToHex(colour).ToCString();
    std::transform(text.begin(), text.end(), text.begin(), [](char c) { return c >= 'A' && c <= 'F' ? static_cast<char>(c - 'A' + 'a') : c; });
    return text;
}

class Collector {
  public:
    explicit Collector(const occ::handle<TDocStd_Document> &document)
        : shapes_(XCAFDoc_DocumentTool::ShapeTool(document->Main())), colours_(XCAFDoc_DocumentTool::ColorTool(document->Main())) {}

    /** Walks from the products that stand in no other down to those that hold shapes. */
    std::optional<Failure> collect(StepFile &file) {
        NCollection_Sequence<TDF_Label> free;
        shapes_->GetFreeShapes(free);
        std::vector<Node> waiting;
        for (int i = free.Length(); i >= 1; --i)
            waiting.push_back({free.Value(i), TopLoc_Location(), {}, {}});
        std::size_t visits = 0;
        while (!waiting.empty()) {
            auto node = std::move(waiting.back());
            waiting.pop_back();
            if (++visits > 4 * MOST_PLACES || file.places.size() > MOST_PLACES)
                return too_many();
            if (!XCAFDoc_ShapeTool::IsAssembly(node.label)) {
                add_places(file, node);
                continue;
            }
            NCollection_Sequence<TDF_Label> parts;
            XCAFDoc_ShapeTool::GetComponents(node.label, parts, false);
            for (int i = parts.Length(); i >= 1; --i) {
                TDF_Label part;
                if (!XCAFDoc_ShapeTool::GetReferredShape(parts.Value(i), part))
                    continue;
                auto colour = colour_of(parts.Value(i));
                waiting.push_back({part, node.at * XCAFDoc_ShapeTool::GetLocation(parts.Value(i)), name_of(parts.Value(i)),
                                   colour.empty() ? node.colour : colour});
            }
        }
        return {};
    }

  private:
    struct Node {
        TDF_Label label;
        TopLoc_Location at;
        std::string name, colour;
    };

    static std::string colour_of(const TDF_Label &label) {
        Quantity_Color colour;
        for (const auto type : {XCAFDoc_ColorSurf, XCAFDoc_ColorGen})
            if (XCAFDoc_ColorTool::GetColor(label, type, colour))
                return hex(colour);
        return {};
    }

    /** Of the product, or else of the first of its solids and faces that has one. */
    std::string colour_of(const TDF_Label &label, const TopoDS_Shape &shape) const {
        if (auto own = colour_of(label); !own.empty())
            return own;
        Quantity_Color colour;
        for (const auto kind : {TopAbs_SOLID, TopAbs_SHELL, TopAbs_FACE})
            for (TopExp_Explorer part(shape, kind); part.More(); part.Next())
                for (const auto type : {XCAFDoc_ColorSurf, XCAFDoc_ColorGen})
                    if (colours_->GetColor(part.Current(), type, colour))
                        return hex(colour);
        return {};
    }

    /** The bodies of a product; made the first time that it is asked for. */
    const std::vector<std::size_t> &bodies_of(StepFile &file, const TDF_Label &label) {
        const auto key = label.Tag();
        if (const auto found = bodies_.find(key); found != bodies_.end())
            return found->second;
        auto &bodies = bodies_[key];
        const auto shape = XCAFDoc_ShapeTool::GetShape(label);
        const auto parts = shape.IsNull() ? Sorted{} : sorted(shape);
        const auto add = [&](const std::vector<TopoDS_Shape> &these, bool closed) {
            if (these.empty())
                return;
            const auto one = together(these);
            Bnd_Box box;
            BRepBndLib::Add(one, box);
            if (box.IsVoid() || box.IsOpen())
                return;
            const auto low = box.CornerMin(), high = box.CornerMax();
            for (const double at : {low.X(), low.Y(), low.Z(), high.X(), high.Y(), high.Z()})
                too_far_ = too_far_ || !usable(at);
            const Shape made(std::make_shared<const Shape::Content>(Shape::Content{one}));
            bodies.push_back(file.bodies.size());
            file.bodies.push_back(StepBody{made, file.products.size(), closed, face_count(made), colour_of(label, shape)});
        };
        add(parts.solids, true);
        add(parts.surfaces, false);
        if (!bodies.empty())
            file.products.push_back(name_of(label));
        return bodies;
    }

    void add_places(StepFile &file, const Node &node) {
        const gp_Trsf at = node.at.Transformation();
        Motion motion;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                motion.turn[static_cast<std::size_t>(3 * r + c)] = at.Value(r + 1, c + 1);
        motion.shift = {at.Value(1, 4), at.Value(2, 4), at.Value(3, 4)};
        for (const double part : {motion.shift.x, motion.shift.y, motion.shift.z})
            too_far_ = too_far_ || !usable(part);
        for (const auto body : bodies_of(file, node.label))
            file.places.push_back({body, node.name, motion, node.colour});
    }

    occ::handle<XCAFDoc_ShapeTool> shapes_;
    occ::handle<XCAFDoc_ColorTool> colours_;
    std::map<int, std::vector<std::size_t>> bodies_; ///< By the number of a product's label.

  public:
    bool too_far_ = false; ///< Whether something lies farther out than the kernel is exact.
};

DESTEP_Parameters reading() {
    DESTEP_Parameters how;
    how.ReadTessellated = DESTEP_Parameters::RWMode_Tessellated_Off;
    how.ReadLayer = how.ReadProps = how.ReadMetadata = false;
    return how;
}

Result<StepFile> read(std::string_view bytes, const Watch &watch) {
    if (auto no = not_step(bytes))
        return *std::move(no);
    const auto lock = step_lock();
    WatchedBytes watched(bytes, watch);
    std::istream stream(&watched);
    Entities entities; // before the reader, so that it goes after it
    STEPCAFControl_Reader reader;
    reader.SetColorMode(true);
    reader.SetNameMode(true);
    reader.SetLayerMode(false);
    reader.SetPropsMode(false);
    reader.SetGDTMode(false);
    reader.SetMatMode(false);
    reader.SetViewMode(false);
    reader.SetMetaMode(false);
    const auto status = reader.ChangeReader().ReadStream("file", reading(), stream);
    const auto session = reader.Reader().WS();
    const auto model = session->Model();
    References references;
    Order order;
    if (!model.IsNull()) {
        references = references_of(Interface_Graph(model, session->Protocol()));
        order = order_of(references, DEEPEST_REFERENCE);
        entities.keep(*model, order.last);
    }
    if (watched.stopped() || (watch && watch(TEXT_SHARE)))
        return stopped();
    if (status != IFSelect_RetDone)
        return unreadable("Its text is damaged.");
    if (model.IsNull() || model->NbEntities() == 0)
        return unreadable("It is empty.");
    if (auto other = refers_to_files(session))
        return *std::move(other);
    const auto assembly = assembly_of(*model);
    const auto parts = order_of(assembly, DEEPEST_ASSEMBLY);
    const auto damage = set_aside(*model, references);
    if (damage == Damage::in_shapes)
        return unreadable("Its text is damaged.");
    if (damage == Damage::in_colours)
        reader.SetColorMode(false);
    if (!order.ends || !parts.ends)
        return unreadable("Its parts refer to each other in a circle.");
    if (places_of(assembly, parts.last) > MOST_PLACES)
        return too_many();

    const auto document = step_document();
    const occ::handle<WatchedProgress> progress = new WatchedProgress(watch, TEXT_SHARE);
    const bool done = reader.Transfer(document, progress->Start());
    if (progress->stopped() || (watch && watch(1)))
        return stopped();
    StepFile file;
    std::tie(file.faces, file.failed) = count_faces(session, references);
    if (done) {
        Collector collector(document);
        if (auto refusal = collector.collect(file))
            return *std::move(refusal);
        if (collector.too_far_)
            return unreadable("It is larger than 1 km, or that far from its zero point.");
    }
    XCAFApp_Application::GetApplication()->Close(document);
    if (file.places.empty())
        return unreadable(file.failed ? "None of its " + std::to_string(file.faces) + " faces could be read."
                                      : "It holds no solids or surfaces.");
    return file;
}

} // namespace

Result<StepFile> read_step(std::string_view bytes, const Watch &watch) {
    return guarded([&] { return read(bytes, watch); });
}

Result<KeptShape> kept_shape(const std::string &text) {
    return guarded([&]() -> Result<KeptShape> {
        const auto shape = shape_of(text);
        if (shape.IsNull() || !TopExp_Explorer(shape, TopAbs_FACE).More())
            return unreadable("The kept shape cannot be read.");
        return KeptShape{Shape(std::make_shared<const Shape::Content>(Shape::Content{shape})), closed_shells(shape)};
    });
}

} // namespace kernel
