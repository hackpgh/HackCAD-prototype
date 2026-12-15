#include "report_details.h"

#include <QSysInfo>

report::Details reportDetails(const QString &workspace, const render::Device *device) {
    report::Details details;
    details.version = HACKCAD_VERSION; // from CMakeLists.txt
    details.build = HACKCAD_BUILD;     // the number of the automatic build; empty for one made by hand
    details.system = (QSysInfo::prettyProductName() + QStringLiteral(", ") + QSysInfo::currentCpuArchitecture()).toStdString();
    if (device) {
        details.graphics = device->name + (device->software ? " (drawn by the processor)" : "");
        details.driver = device->driver;
    }
    details.workspace = workspace.toStdString();
    return details;
}
