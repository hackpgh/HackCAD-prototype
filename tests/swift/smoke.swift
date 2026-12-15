// R-APP-908 TC-1: the core, packed as HackCADCore.xcframework, called from Swift. tools/ci/xcframework.sh builds and
// runs this on the Mac and in the iPadOS simulator.
import Foundation
import HackCADCore

guard let context = hc_create() else {
    print("hc_create failed: \(String(cString: hc_last_error()))")
    exit(1)
}
hc_destroy(context)
print("\(String(cString: hc_app_name())) core from Swift: hc_create and hc_destroy ok")
