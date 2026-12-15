// A tutorial of two steps for the harness's own tests: the second runs from the saved result of the first (R-APP-906 TC-4).
#include "../harness/driver.h"
#include "tutorials.h"

using Qt::StringLiterals::operator""_s;

Tutorial sample() {
    return {u"Sample"_s,
            {{u"Create a 3D print project named two-steps"_s,
              [](Driver &member) {
                  return member.click(u"type-print3d"_s) && member.type(u"projectName"_s, u"two-steps"_s) &&
                         member.click(u"SCR-SHELL-01.E5"_s) && member.expectShown(u"Model workspace"_s) &&
                         member.expect(u"project"_s, u"units"_s, R"("mm")");
              }},
             {u"Show lengths in decimal inches"_s, [](Driver &member) {
                  return member.expectShown(u"Model workspace"_s) && member.expect(u"project"_s, u"name"_s, R"("two-steps")") &&
                         member.choose(u"SCR-SHELL-04.E2"_s, u"units-in_decimals"_s) &&
                         member.expect(u"project"_s, u"units"_s, R"("in_decimals")");
              }}}};
}
