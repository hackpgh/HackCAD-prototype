// The modes of the window: the one place that lists them. A mode that an issue adds is built here, with one line, and brings its
// own files; WorkspaceFrame and StartWindow ask the list (workspace_mode.h) and are not changed for it. What only adds to the 3D view
// is built here too. The last word on the hint and the properties, when no other mode has a say, is the model's selection.
#include "artwork_mode.h"
#include "assembly_mode.h"
#include "bed_line.h"
#include "board_mode.h"
#include "bottom_view.h"
#include "cabinet_facts.h"
#include "cabinet_mode.h"
#include "cam_mode.h"
#include "circuit_export_mode.h"
#include "cut_list_mode.h"
#include "display_mode.h"
#include "drawers_mode.h"
#include "drawing_mode.h"
#include "edge_profile_mode.h"
#include "edges_mode.h"
#include "cutout_mode.h"
#include "enclosure_mode.h"
#include "export_mode.h"
#include "extrude_mode.h"
#include "fit_mode.h"
#include "fit_notice.h"
#include "fit_places.h"
#include "fit_test.h"
#include "glue_up_mode.h"
#include "ground_grid.h"
#include "history_mode.h"
#include "hole_mode.h"
#include "import_mode.h"
#include "inlay_mode.h"
#include "interface_mode.h"
#include "joint_mode.h"
#include "library_placing.h"
#include "longer_parts.h"
#include "machined_mode.h"
#include "measure_mode.h"
#include "metal_bar_mode.h"
#include "model_selection_mode.h"
#include "mill_work.h"
#include "module_check_mode.h"
#include "motion_hints.h"
#include "mounting_plate_mode.h"
#include "parameters_mode.h"
#include "pattern_mode.h"
#include "pin_map_mode.h"
#include "print_colours.h"
#include "print_feature_mode.h"
#include "print_prep.h"
#include "properties_name.h"
#include "rebuild_mode.h"
#include "reference_board_mode.h"
#include "reference_status.h"
#include "relief_mode.h"
#include "repair_mode.h"
#include "section_mode.h"
#include "see_through.h"
#include "shape_mode.h"
#include "shell_mode.h"
#include "sketch_copy_mode.h"
#include "sketch_mode.h"
#include "sketch_part.h"
#include "split_mode.h"
#include "status_block.h"
#include "step_edit.h"
#include "step_views.h"
#include "stock_cut_mode.h"
#include "stock_cuts.h"
#include "stock_mode.h"
#include "tolerance_mode.h"
#include "test_fit_mode.h"
#include "tool_register.h"
#include "travel_envelope.h"
#include "turning_mode.h"
#include "tutorial_mode.h"
#include "wiring_mode.h"
#include "workspace_frame.h"

void buildModes(const ModeHost &host) {
    new MeasureMode(host); // first: its Esc and its hint win over those of an open sketch
    new SectionMode(host); // before the sketch too, for the same reason
    auto *tolerance = new ToleranceMode(host); // and this one
    auto *sketch = new SketchPart(host);
    QObject::connect(&sketch->mode(), &SketchMode::toleranceWanted, tolerance, &ToleranceMode::openWith);
    new MachinedMode(host); // after SketchPart, whose open sketch hides its marks
    auto *named = new PropertiesName(host, sketch->mode()); // after SketchPart, so that it stays above the Constraints
    new StepEdit(host); // after SketchPart, before the tools that open steps again
    new SketchCopyMode(host); // Use here ▸ Copy of the Sketches panel
    new InterfaceMode(host); // after StepEdit, which opens its steps; the assembly finds it
    new ParametersMode(host);
    new RepairMode(host, *new RebuildMode(host));
    new ExtrudeMode(host);
    new ShapeMode(ShapeMode::Kind::Revolve, host);
    new ShapeMode(ShapeMode::Kind::Sweep, host);
    new ShapeMode(ShapeMode::Kind::Loft, host);
    new HoleMode(host);
    new ShellMode(host);
    new SplitMode(host);
    new FitMode(host);
    new PrintFeatureMode(host);
    new EdgeProfileMode(host);
    new EdgesMode(host);
    new PatternMode(host);
    new BottomView(host.viewport);
    new BedLine(host);
    new ExportMode(host);
    new CircuitExportMode(host); // Export circuit, in the File menu until the breadboard view has its menu
    new ImportMode(host); // after StepEdit, which opens its steps
    new PrintColours(host); // after ImportMode, whose filter of the view refuses every drag but files
    new TravelEnvelope(host);
    new LibraryPlacing(host); // after ImportMode too, for the parts of the library
    new PrintPrep(host); // after BedLine, whose Orient it opens, and ExportMode, whose dialog its Export 3MF opens
    new GroundGrid(host); // after SketchPart, whose open sketch hides it
    new HistoryMode(host);
    auto *status = new StatusBlock(host, sketch->mode()); // before StepViews, whose preview stands over it
    new ReferenceStatus(host, *status, sketch->mode());
    new SeeThrough(host, *status);
    new StepViews(host);
    new DisplayMode(host); // after StepViews, whose "Bring into view" comes right after "Zoom to fit"
    new MotionHints(host); // before AssemblyMode, which has a hint all the time
    new AssemblyMode(host); // after StatusBlock, where it says what is simplified
    new DrawingMode(host); // the Drawing workspace: its page over the view, its bar and the chosen view's properties
    // After ImportMode, for its cards, and after the modes that have a hint of their own for the model.
    const auto *stock = new StockMode(host);
    named->giveWayWhile([stock] { return stock->name().has_value(); });
    QObject::connect(stock, &StockMode::shownChanged, named, &PropertiesName::refresh);
    new StockCutMode(host); // after StockMode, whose sheet it draws on
    auto *bars = new MetalBarMode(host);
    QObject::connect(stock, &StockMode::barWanted, bars, &MetalBarMode::startWith);
    new StockCutFacts(host);
    new JointMode(host, *new LongerParts(host));
    auto *fit = new FitTest(host.project, &host.owner);
    auto *testFit = new TestFitMode(host, *fit);
    QObject::connect(new FitNotice(host, *fit), &FitNotice::showWanted, testFit, [testFit, &tools = host.tools](const FitPlace &place) {
        tools.start(QStringLiteral("exploded_view"));
        testFit->showPlace(place);
    });
    new CabinetMode(host);
    new DrawersMode(host);
    new CabinetFacts(host); // after StockCutFacts, under whose line its list stands
    new GlueUpMode(host);
    new TurningMode(host);
    new ArtworkMode(host); // after ImportMode, whose filter of the view would take the drawings that are dropped
    new InlayMode(host);
    new ReliefMode(host);
    new CutListMode(host);
    auto *cam = new CamMode(host);
    auto *boards = new BoardMode(host); // after StepEdit, which opens the step of a board
    new WiringMode(host);
    new PinMapMode(host);
    new MountingPlateMode(host);
    new ReferenceBoardMode(host);
    new EnclosureMode(host);
    new CutoutMode(host);
    new ModuleCheckMode(host, *boards);
    new MillWork(host, *boards, *cam);
    new TutorialMode(host);
    new ModelSelectionMode(host); // stays last, whatever joins later
}

SketchMode &WorkspaceFrame::sketchMode() const { return modes().find<SketchPart>()->mode(); }
