// Text, artwork and scales on a face (SCR-MODEL-14), in the whole window: the
// fence scale of the mockup, a text and a drawing file as in its other two
// pictures, nothing chosen yet (S1), a file without outlines (S2), letters with
// thin lines (S3) and a text that is longer than the face (S4).
#include "screen_states.h"

#include "artwork_mode.h"
#include "artwork_panel.h"
#include "decoration_table.h"
#include "drawing_fields.h"
#include "place_fields.h"
#include "preview_ghost.h"
#include "text_fields.h"

#include <QComboBox>

#include <memory>

namespace {

using namespace decoration_table;

const QString TEXT = u"text"_s, DRAWING = u"drawing"_s,
              EMPTY = u"nothing chosen"_s, NO_OUTLINES = u"no outlines"_s,
              THIN = u"thin lines"_s, OVER = u"over the edge"_s;

// Two closed outlines and one that has a gap.
const char *const WINGS =
    R"(<svg xmlns="http://www.w3.org/2000/svg" width="60mm" height="30mm" viewBox="0 0 60 30">
<path d="M2 14Q14 0 28 12Q26 26 16 24Q18 18 10 20Q12 15 2 14Z"/><path d="M58 14Q46 0 32 12Q34 26 44 24Q42 18 50 20Q48 15 58 14Z"/>
<path d="M29 4L31 4L30 8" fill="none" stroke="black"/></svg>)";

bool putHole(Project &project, const QJsonObject &face) {
  return run(project, u"add_hole"_s,
             {{u"part"_s, u"part-1"_s},
              {u"kind"_s, u"simple"_s},
              {u"size"_s, u"custom"_s},
              {u"diameter"_s, 38.1},
              {u"through"_s, true},
              {u"positions"_s,
               QJsonArray{QJsonObject{{u"x"_s, 300}, {u"y"_s, 230}}}},
              {u"face"_s, face}}) &&
         rebuilt(project);
}

void words(const ArtworkPanel &panel, const QString &text,
           const QString &height) {
  auto &line = panel.text().words();
  line.setFocus();
  line.insert(text);
  emit line.textEdited(line.text());
  type(panel.field(u"height"_s), height);
}

void openArtwork(Opened &opened, const QString &state) {
  opened.folder =
      std::make_unique<QTemporaryDir>(); // the member's own library: none
  opened.settings->setProfileFolder(opened.folder->path());
  opened.settings->setShowsGrid(false);
  const bool isFence = state.isEmpty();
  opened.project->create(
      Project::Start{state == THIN ? u"print3d"_s : u"woodworking"_s,
                     isFence ? u"router-table-top"_s : u"flying toaster"_s,
                     {},
                     {}});
  auto window =
      std::make_unique<StartWindow>(*opened.project, *opened.settings);
  window->resize(1440, 900);
  window->show();
  TableWindow on(*opened.project, *window);
  if (!on.panel(isFence ? 600 : 200, isFence ? 460 : 120, TOP,
                isFence ? u"Table top"_s : u"Side"_s) ||
      (isFence && !putHole(*opened.project, on.top())))
    return;
  settleLayout();
  const auto direction = render::direction(render::StandardView::top);
  if (isFence)
    on.view.setCamera(
        {{300, 230, 0}, direction.azimuth, direction.elevation, 560, false});
  else
    on.view.setCamera(
        {{100, 60, 0}, direction.azimuth, direction.elevation, 170, false});
  settleLayout();
  window->tools().start(isFence ? u"engrave"_s : u"text"_s);
  settleLayout();
  auto &mode = *window->findChild<ArtworkMode *>();
  auto &panel = mode.panel();
  const auto middle = on.seen(100, 60);
  if (isFence) {
    panel.setSource(u"scale"_s);
    panel.presetBox().setCurrentIndex(panel.presetBox().findData(u"fence"_s));
    on.click(on.seen(300 + 19.05, 230));
  } else if (state == DRAWING || state == NO_OUTLINES) {
    const auto path =
        state == DRAWING
            ? on.file(u"wings.svg"_s, WINGS)
            : on.file(
                  u"photo.svg"_s,
                  R"(<svg xmlns="http://www.w3.org/2000/svg" width="60mm" height="30mm"/>)");
    if (!on.drop(path, middle) ||
        !QTest::qWaitFor(
            [&] {
              return panel.drawing().hasDrawing() ||
                     !panel.drawing().problem().isEmpty();
            },
            10000))
      return;
    if (state == DRAWING)
      type(panel.drawing().width(), u"4 in"_s);
  } else if (state != EMPTY) {
    if (state == THIN &&
        !run(*opened.project, u"set_printer"_s,
             {{u"printer"_s,
               QJsonObject{{u"id"_s, u"P1"_s},
                           {u"name"_s, u"P1"_s},
                           {u"values"_s, QJsonObject{{u"nozzle"_s, 0.4}}}}}}))
      return;
    on.click(middle);
    words(panel, state == OVER ? u"FLYING TOASTER"_s : u"TOAST"_s,
          state == OVER   ? u"1 in"_s
          : state == THIN ? u"2 mm"_s
                          : u"1 in"_s);
  }
  if (state != EMPTY && state != NO_OUTLINES &&
      !QTest::qWaitFor(
          [&] {
            return mode.shownGhost().isCurrent() &&
                   (mode.shownGhost().body() || mode.shownGhost().isFailed());
          },
          30000))
    return;
  settleLayout();
  opened.window = std::move(window);
}

const ScreenRegistration registration([] {
  ScreenSetup screen;
  screen.id = u"SCR-MODEL-14"_s;
  screen.needsGraphics = true;
  screen.states = QStringList{TEXT, DRAWING, EMPTY, NO_OUTLINES, THIN, OVER};
  screen.pictureStates = screen.states;
  screen.open = openArtwork;
  return screen;
}());

} // namespace
