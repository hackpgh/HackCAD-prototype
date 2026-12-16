// Projects with a sketch that has lost what it lies on or follows, for the tests and pictures of DLG-MODEL-01.
#pragma once

#include "../core/broken_links.h"
#include "../core/temporary.h"

#include "left_behind.h"

#include <QByteArray>
#include <QString>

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
    return project.open(QString::fromStdString(path)) && project.waitForRebuild();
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
