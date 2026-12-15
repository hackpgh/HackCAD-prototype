// S8, the flying toaster (R-APP-906 TC-2).
#include "../harness/driver.h"
#include "tutorials.h"

using Qt::StringLiterals::operator""_s;

Tutorial flyingToaster() {
    return {u"S8"_s,
            {{u"Create a 3D print project named flying-toaster, with Motion and Electronics"_s, [](Driver &member) {
                  return member.click(u"type-print3d"_s) && member.click(u"add-motion"_s) && member.click(u"add-electronics"_s) &&
                         member.type(u"projectName"_s, u"flying-toaster"_s) && member.click(u"SCR-SHELL-01.E5"_s) &&
                         member.expectShown(u"Model workspace"_s) &&
                         member.expectChoices(u"SCR-SHELL-05.E1"_s, {u"Model"_s, u"Motion"_s, u"Electronics"_s}) &&
                         member.expect(u"project"_s, u"type"_s, R"("print3d")") &&
                         member.expect(u"project"_s, u"name"_s, R"("flying-toaster")") &&
                         member.expect(u"project"_s, u"units"_s, R"("mm")") &&
                         member.expect(u"project"_s, u"toolSets"_s, R"(["motion","electronics"])");
              }}}};
}
