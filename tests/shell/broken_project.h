// Projects with a sketch that has lost what it lies on or follows, or with a step that fails, for the tests and pictures of DLG-MODEL-01
// and SCR-HELP-03.
#pragma once

#include "../core/broken_links.h"
#include "../core/temporary.h"

#include "left_behind.h"

#include <QByteArray>
#include <QString>

#include <algorithm>
#include <string>

inline const QByteArray TOP_OF_BLOCK = "region(line-1,line-2,line-3,line-4)/end";

// A block of 40 x 20 x 10 with another one of 12 x 12 x 20 in it, a sketch with a circle on the upper side of that, and the second
// block deleted: the face is lost, and nothing is like it enough.
inline bool loseTheFace(Project &project) {
    return runCommand(project, "create_part", R"({"name":"Holder"})") &&
           runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})") &&
           runCommand(project, "add_extrude", R"({"part":"part-1","width":12,"depth":12,"distance":20})") &&
           runCommand(project, "add_sketch",
                      R"({"part":"part-1","entities":[{"id":"circle-1","kind":"circle","center":[0,0],"radius":4}],"constraints":[],"attachment":{"face":{"feature":"extrude-2","path":"extrude-2/)" +
                          TOP_OF_BLOCK + R"("}}})") &&
           runCommand(project, "delete_feature", R"({"feature":"extrude-2"})");
}

// Saves a project, changes a name in a sketch of it, and opens that.
inline bool openRenamed(Project &project, const std::string &from, const std::string &to) {
    const Temporary folder;
    const auto path = folder.path("broken.hackcad");
    if (!project.save(QString::fromStdString(path)))
        return false;
    put(path, with_other_names(opened(bytes_of(path)), "sketch-1", from, to));
    return project.open(QString::fromStdString(path)) && rebuilt(project);
}

// A block with a sketch on its right side, whose line has been drawn again since: the same side is the likely one.
inline bool doubtTheFace(Project &project) {
    return runCommand(project, "create_part", R"({"name":"Holder"})") &&
           runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})") &&
           runCommand(project, "add_sketch",
                      R"({"part":"part-1","entities":[{"id":"circle-1","kind":"circle","center":[0,0],"radius":3}],"constraints":[],"attachment":{"face":{"feature":"extrude-1","path":"extrude-1/line-2/side"}}})") &&
           openRenamed(project, "extrude-1/line-2/side", "extrude-1/line-9/side");
}

// The same with a sketch on the upper side that follows its right edge. The edge is guessed, or lost when a block that is gone made it.
inline bool loseTheEdge(Project &project, bool isLikely) {
    const QByteArray maker = isLikely ? "extrude-1" : "extrude-2";
    return runCommand(project, "create_part", R"({"name":"Holder"})") &&
           runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})") &&
           runCommand(project, "add_extrude", R"({"part":"part-1","width":12,"depth":12,"distance":20})") &&
           runCommand(project, "add_sketch", R"({"part":"part-1","entities":[],"constraints":[],"attachment":{"face":{"feature":"extrude-1","path":"extrude-1/)" + TOP_OF_BLOCK + R"("}}})") &&
           runCommand(project, "project_edges",
                      R"({"feature":"sketch-1","edges":[{"feature":")" + maker + R"(","path":")" + maker + "/line-2/side+" + maker + "/" + TOP_OF_BLOCK + R"("}]})") &&
           runCommand(project, "delete_feature", R"({"feature":"extrude-2"})") &&
           (!isLikely || openRenamed(project, "extrude-1/line-2/side+", "extrude-1/line-9/side+"));
}

// A plate of 20 x 20 x 3 in a part with another body, and a fillet on the four edges of its top: they have room for 3 mm. Steps
// after it are chamfers of 0.5 mm on single edges.
inline bool roundThePlate(Project &project, const QByteArray &size, int chamfers) {
    const auto edge = [](int line) {
        const QByteArray side = "extrude-1/line-" + QByteArray::number(line) + "/side";
        const QByteArray top = "extrude-1/" + TOP_OF_BLOCK;
        return R"({"feature":"extrude-1","path":")" + std::min(side, top) + "+" + std::max(side, top) + R"("})";
    };
    bool made = runCommand(project, "create_part", R"({"name":"Plate"})") &&
                runCommand(project, "add_extrude", R"({"part":"part-1","width":20,"depth":20,"distance":3})") &&
                runCommand(project, "create_part", R"({"name":"Lid"})") &&
                runCommand(project, "add_extrude", R"({"part":"part-2","width":10,"depth":10,"distance":2})") &&
                runCommand(project, "add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[)" + edge(1) + "," + edge(2) + "," + edge(3) +
                                                      "," + edge(4) + R"(]}],"sizeA":)" + size + "}");
    for (int i = 0; i < chamfers && made; ++i)
        made = runCommand(project, "add_chamfer", R"({"part":"part-1","groups":[{"letter":"A","edges":[)" + edge(i + 1) + R"(]}],"sizeA":0.5})");
    return made;
}
