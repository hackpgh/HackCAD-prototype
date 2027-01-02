/**
 * @file
 * HEIC and JPEG on macOS, by its own Image I/O; Objective-C++ because Apple's headers do not go with the names that cmake/portability_prelude.h takes away in C++ files. The head is read first, and only a small upright picture is decoded.
 */
#include "photo_file.h"
#include "photo_system.h"

#include <QCoreApplication>

#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>

#include <memory>
#include <type_traits>

namespace {

struct Release {
    void operator()(CFTypeRef object) const { CFRelease(object); }
};
template <typename Ref> using Owned = std::unique_ptr<std::remove_pointer_t<Ref>, Release>;

int numberIn(CFDictionaryRef from, CFStringRef key) {
    int number = 0;
    const auto *found = static_cast<CFNumberRef>(CFDictionaryGetValue(from, key));
    return found && CFGetTypeID(found) == CFNumberGetTypeID() && CFNumberGetValue(found, kCFNumberIntType, &number) ? number : 0;
}

QImage failed(QString &problem) {
    problem = QCoreApplication::translate("PhotoFile", "The photo is damaged or not complete.");
    return {};
}

} // namespace

bool photo_system::reads(const QByteArray &kind) { return kind == "heic" || kind == "jpeg"; }

QImage photo_system::read(const QByteArray &bytes, QString &problem) {
    const Owned<CFDataRef> data(CFDataCreate(nullptr, reinterpret_cast<const UInt8 *>(bytes.constData()), bytes.size()));
    const Owned<CGImageSourceRef> source(data ? CGImageSourceCreateWithData(data.get(), nullptr) : nullptr);
    if (!source || CGImageSourceGetStatus(source.get()) != kCGImageStatusComplete)
        return failed(problem);
    const Owned<CFDictionaryRef> head(CGImageSourceCopyPropertiesAtIndex(source.get(), CGImageSourceGetPrimaryImageIndex(source.get()), nullptr));
    if (!head)
        return failed(problem);
    problem = photo_file::refusalFor({numberIn(head.get(), kCGImagePropertyPixelWidth), numberIn(head.get(), kCGImagePropertyPixelHeight)});
    if (!problem.isEmpty())
        return {};

    const int longest = photo_file::LONGEST_EDGE;
    const Owned<CFNumberRef> edge(CFNumberCreate(nullptr, kCFNumberIntType, &longest));
    const void *keys[] = {kCGImageSourceCreateThumbnailFromImageAlways, kCGImageSourceCreateThumbnailWithTransform, kCGImageSourceThumbnailMaxPixelSize};
    const void *values[] = {kCFBooleanTrue, kCFBooleanTrue, edge.get()};
    const Owned<CFDictionaryRef> wanted(CFDictionaryCreate(nullptr, keys, values, 3, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));
    const Owned<CGImageRef> reduced(CGImageSourceCreateThumbnailAtIndex(source.get(), CGImageSourceGetPrimaryImageIndex(source.get()), wanted.get()));
    if (!reduced)
        return failed(problem);
    QImage image(int(CGImageGetWidth(reduced.get())), int(CGImageGetHeight(reduced.get())), QImage::Format_RGB32);
    if (image.isNull())
        return failed(problem);
    image.fill(Qt::white);
    const Owned<CGColorSpaceRef> colours(CGColorSpaceCreateWithName(kCGColorSpaceSRGB));
    const Owned<CGContextRef> context(CGBitmapContextCreate(image.bits(), image.width(), image.height(), 8, image.bytesPerLine(), colours.get(),
                                                            CGBitmapInfo(kCGImageAlphaNoneSkipFirst) | CGBitmapInfo(kCGBitmapByteOrder32Host)));
    if (!context)
        return failed(problem);
    CGContextDrawImage(context.get(), CGRectMake(0, 0, image.width(), image.height()), reduced.get());
    return image;
}
