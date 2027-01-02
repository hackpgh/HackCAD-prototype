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

/** Nothing unless all of it is there. */
Owned<CGImageSourceRef> sourceOf(const QByteArray &bytes) {
    const Owned<CFDataRef> data(CFDataCreate(nullptr, reinterpret_cast<const UInt8 *>(bytes.constData()), bytes.size()));
    Owned<CGImageSourceRef> source(data ? CGImageSourceCreateWithData(data.get(), nullptr) : nullptr);
    return source && CGImageSourceGetStatus(source.get()) == kCGImageStatusComplete ? std::move(source) : nullptr;
}

/** The size in the head of a picture; empty when it has none. */
QSize sizeIn(CGImageSourceRef source, size_t index) {
    const Owned<CFDictionaryRef> head(CGImageSourceCopyPropertiesAtIndex(source, index, nullptr));
    return head ? QSize(numberIn(head.get(), kCGImagePropertyPixelWidth), numberIn(head.get(), kCGImagePropertyPixelHeight)) : QSize();
}

} // namespace

bool photo_system::reads(const QByteArray &kind) { return kind == "heic" || kind == "jpeg"; }

QImage photo_system::read(const QByteArray &bytes, QString &problem) {
    const auto source = sourceOf(bytes);
    const auto size = source ? sizeIn(source.get(), CGImageSourceGetPrimaryImageIndex(source.get())) : QSize();
    if (size.isNull())
        return failed(problem);
    problem = photo_file::refusalFor(size);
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

QImage photo_system::readExact(const QByteArray &bytes, const std::function<QString(const QSize &)> &refusalFor, QString &problem) {
    const auto source = sourceOf(bytes);
    const auto size = source ? sizeIn(source.get(), 0) : QSize();
    if (size.isEmpty())
        return failed(problem);
    problem = refusalFor(size);
    if (!problem.isEmpty())
        return {};
    const Owned<CGImageRef> picture(CGImageSourceCreateImageAtIndex(source.get(), 0, nullptr));
    auto *colours = picture ? CGImageGetColorSpace(picture.get()) : nullptr; // its own, so that nothing is converted
    const auto model = colours ? CGColorSpaceGetModel(colours) : kCGColorSpaceModelUnknown;
    if (model != kCGColorSpaceModelMonochrome && model != kCGColorSpaceModelRGB) {
        problem = QCoreApplication::translate("PhotoFile", "The picture has the colours of a printing press. Save it as a PNG picture.");
        return {};
    }
    const bool isGrey = model == kCGColorSpaceModelMonochrome;
    QImage image(size, isGrey ? QImage::Format_Grayscale8 : QImage::Format_RGB32);
    if (image.isNull() || size != QSize(int(CGImageGetWidth(picture.get())), int(CGImageGetHeight(picture.get()))))
        return failed(problem);
    const auto layout = isGrey ? CGBitmapInfo(kCGImageAlphaNone) : CGBitmapInfo(kCGImageAlphaNoneSkipFirst) | CGBitmapInfo(kCGBitmapByteOrder32Host);
    const Owned<CGContextRef> context(CGBitmapContextCreate(image.bits(), size_t(size.width()), size_t(size.height()), 8, size_t(image.bytesPerLine()), colours, layout));
    if (!context)
        return failed(problem);
    CGContextSetInterpolationQuality(context.get(), kCGInterpolationNone);
    CGContextDrawImage(context.get(), CGRectMake(0, 0, size.width(), size.height()), picture.get());
    return image;
}
