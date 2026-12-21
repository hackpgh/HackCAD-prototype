#include "core/kernel/trace.h"

#include <NCollection_List.hxx>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace kernel {

Trace::Trace(const TopoDS_Shape &result)
    : result_(parts(result, TopAbs_FACE)), faces_(static_cast<std::size_t>(result_.Extent())) {}

void Trace::add(const TopoDS_Shape &face, From from) {
    if (const int number = face.IsNull() ? 0 : result_.FindIndex(face); number > 0)
        faces_[static_cast<std::size_t>(number) - 1].push_back(from);
}

void Trace::follow(BRepBuilderAPI_MakeShape &work, const TopoDS_Shape &operand, std::uint32_t number) {
    const auto faces = parts(operand, TopAbs_FACE);
    for (int i = 1; i <= faces.Extent(); ++i) {
        const From from{From::What::face, number, static_cast<std::uint32_t>(i)};
        if (work.IsDeleted(faces(i)))
            continue;
        const NCollection_List<TopoDS_Shape> now = work.Modified(faces(i)); // a copy: the next question reuses the list
        if (now.IsEmpty())
            add(faces(i), from);
        for (const auto &face : now)
            add(face, from);
    }
}

void Trace::generated(BRepBuilderAPI_MakeShape &work, const TopoDS_Shape &operand, std::uint32_t number) {
    for (const auto what : {From::What::edge, From::What::corner}) {
        const auto from = parts(operand, what == From::What::edge ? TopAbs_EDGE : TopAbs_VERTEX);
        for (int i = 1; i <= from.Extent(); ++i) {
            const NCollection_List<TopoDS_Shape> now = work.Generated(from(i));
            for (const auto &face : now)
                add(face, {what, number, static_cast<std::uint32_t>(i)});
        }
    }
}

std::vector<std::vector<From>> Trace::faces() && {
    for (auto &list : faces_) {
        std::sort(list.begin(), list.end());
        list.erase(std::unique(list.begin(), list.end()), list.end());
    }
    return std::move(faces_);
}

Made through_cut(const Made &cut, const Made &first, const Made &second) {
    Made made{cut.shape, {}};
    for (const auto &froms : cut.faces) {
        std::vector<From> all;
        for (const From &one : froms) {
            const Made &operand = one.operand == 0 ? first : second;
            if (one.what == From::What::face && one.number >= 1 && one.number <= operand.faces.size())
                all.insert(all.end(), operand.faces[one.number - 1].begin(), operand.faces[one.number - 1].end());
        }
        std::sort(all.begin(), all.end());
        all.erase(std::unique(all.begin(), all.end()), all.end());
        made.faces.push_back(std::move(all));
    }
    return made;
}

} // namespace kernel
