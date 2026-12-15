// S7, the bit bins (R-APP-906 TC-1).
#include "../harness/driver.h"
#include "tutorials.h"

using Qt::StringLiterals::operator""_s;

Tutorial bitBins() {
    return {u"S7"_s,
            {{u"Create a 3D print project named bit-bins"_s, [](Driver &member) {
                  return member.click(u"type-print3d"_s) && member.type(u"projectName"_s, u"bit-bins"_s) &&
                         member.click(u"SCR-SHELL-01.E5"_s) && member.expectShown(u"Model workspace"_s) &&
                         member.expect(u"project"_s, u"type"_s, R"("print3d")") &&
                         member.expect(u"project"_s, u"name"_s, R"("bit-bins")") &&
                         member.expect(u"project"_s, u"units"_s, R"("mm")") &&
                         member.expect(u"project"_s, u"toolSets"_s, "[]") && member.expect(u"outline"_s, u"parts"_s, "[]");
              }}}};
}
