/**
 * @file
 * From bodies to a STEP file.
 */
#include "core/kernel/inside.h"
#include "core/kernel/step_common.h"

#include <APIHeaderSection_MakeHeader.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <DESTEP_Parameters.hxx>
#include <Interface_InterfaceModel.hxx>
#include <Quantity_Color.hxx>
#include <STEPCAFControl_Writer.hxx>
#include <StepData_StepModel.hxx>
#include <StepRepr_NextAssemblyUsageOccurrence.hxx>
#include <TCollection_ExtendedString.hxx>
#include <TCollection_HAsciiString.hxx>
#include <TDF_Label.hxx>
#include <TDataStd_Name.hxx>
#include <TopLoc_Location.hxx>
#include <XCAFApp_Application.hxx>
#include <XCAFDoc_ColorTool.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <XSControl_WorkSession.hxx>
#include <gp_Trsf.hxx>

#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace kernel {
namespace {

void set_name(const TDF_Label &label, const std::string &name) {
    TDataStd_Name::Set(label, TCollection_ExtendedString(name.c_str(), true)); // from UTF-8
}

void set_colour(const occ::handle<XCAFDoc_ColorTool> &colours, const TDF_Label &label, const std::string &colour) {
    Quantity_Color value;
    if (!colour.empty() && Quantity_Color::ColorFromHex(colour.c_str(), value))
        colours->SetColor(label, value, XCAFDoc_ColorSurf);
}

gp_Trsf trsf_of(const Motion &motion) {
    const auto &m = motion.turn;
    gp_Trsf result;
    result.SetValues(m[0], m[1], m[2], motion.shift.x, m[3], m[4], m[5], motion.shift.y, m[6], m[7], m[8], motion.shift.z);
    return result;
}

/** The same shape with its place worked into its surfaces. */
TopoDS_Shape stays_put(const TopoDS_Shape &shape) {
    if (shape.Location().IsIdentity())
        return shape;
    return BRepBuilderAPI_Transform(shape.Located(TopLoc_Location()), shape.Location().Transformation(), true).Shape();
}

/** Puts the bodies into the document: one as a product, several as an assembly of products. */
void fill(const occ::handle<TDocStd_Document> &document, const std::vector<StepOut> &bodies, const std::string &assembly) {
    const auto shapes = XCAFDoc_DocumentTool::ShapeTool(document->Main());
    const auto colours = XCAFDoc_DocumentTool::ColorTool(document->Main());
    XCAFDoc_ShapeTool::SetAutoNaming(false);
    const auto add = [&](const TopoDS_Shape &shape, const StepOut &body) {
        const auto label = shapes->AddShape(shape, false);
        set_name(label, body.part);
        set_colour(colours, label, body.colour);
        return label;
    };
    if (bodies.size() == 1) {
        add(stays_put(bodies.front().shape.content().shape), bodies.front());
        return;
    }
    const auto whole = shapes->NewShape();
    set_name(whole, assembly);
    /** A product that is there, and what takes it from the place of its first body to where it stands there. */
    struct Known {
        TDF_Label label;
        gp_Trsf from_first;
        std::string colour;
    };
    std::map<std::string, Known> known;
    for (const auto &body : bodies) {
        const auto place = [&](const TDF_Label &part, const TopLoc_Location &at, const std::string &product_colour) {
            const auto label = shapes->AddComponent(whole, part, at);
            set_name(label, body.name);
            if (body.colour != product_colour)
                set_colour(colours, label, body.colour);
        };
        const auto at = trsf_of(body.at);
        if (const auto found = known.find(body.source); !body.source.empty() && found != known.end()) {
            place(found->second.label, TopLoc_Location(at * found->second.from_first), found->second.colour);
            continue;
        }
        const auto &shape = body.shape.content().shape;
        const auto stands = shape.Location().Transformation();
        const auto label = add(shape.Located(TopLoc_Location()), body); // the writer loses the colour of a shape that carries its place itself
        if (!body.source.empty())
            known.emplace(body.source, Known{label, at.Inverted() * stands, body.colour});
        place(label, TopLoc_Location(stands), body.colour);
    }
    shapes->UpdateAssemblies();
}

/** Takes out what differs from one time to the next: the clock, and a number that the kernel counts up for as long as it runs. */
void settle(const occ::handle<StepData_StepModel> &model, const std::string &assembly) {
    APIHeaderSection_MakeHeader header(model);
    const auto text = [](const std::string &words) { return occ::handle<TCollection_HAsciiString>(new TCollection_HAsciiString(words.c_str())); };
    header.SetTimeStamp(text("1970-01-01T00:00:00"));
    header.SetName(text(assembly));
    header.SetOriginatingSystem(text("HackCAD"));
    int number = 0;
    for (int i = 1; i <= model->NbEntities(); ++i)
        if (const auto use = occ::down_cast<StepRepr_NextAssemblyUsageOccurrence>(model->Value(i)); !use.IsNull())
            use->SetId(new TCollection_HAsciiString(++number));
}

Result<std::string> write(const std::vector<StepOut> &bodies, const std::string &assembly, StepForm form, const Watch &watch) {
    if (bodies.empty())
        return Failure{Error::bad_input, "There is nothing to write."};
    const auto lock = step_lock();
    const auto document = step_document();
    fill(document, bodies, assembly);

    DESTEP_Parameters how;
    how.WriteSchema = form == StepForm::ap214 ? DESTEP_Parameters::WriteMode_StepSchema_AP214IS : DESTEP_Parameters::WriteMode_StepSchema_AP242DIS;
    how.WriteUnit = UnitsMethods_LengthUnit_Millimeter;
    STEPCAFControl_Writer writer;
    writer.SetColorMode(true);
    writer.SetNameMode(true);
    writer.SetLayerMode(false);
    writer.SetPropsMode(false);
    const occ::handle<WatchedProgress> progress = new WatchedProgress(watch, 0);
    const bool done = writer.Transfer(document, how, STEPControl_AsIs, nullptr, progress->Start());
    XCAFApp_Application::GetApplication()->Close(document);
    if (progress->stopped())
        return Failure{Error::bad_input, std::string(STEP_STOPPED)};
    if (!done)
        return Failure{Error::kernel_failure, "The geometry kernel could not describe the bodies as STEP."};
    settle(occ::down_cast<StepData_StepModel>(writer.Writer().WS()->Model()), assembly);
    std::ostringstream text;
    if (writer.WriteStream(text) != IFSelect_RetDone)
        return Failure{Error::kernel_failure, "The geometry kernel could not write the STEP file."};
    return text.str();
}

} // namespace

Result<std::string> write_step(const std::vector<StepOut> &bodies, const std::string &assembly, StepForm form, const Watch &watch) {
    return guarded([&] { return write(bodies, assembly, form, watch); });
}

} // namespace kernel
