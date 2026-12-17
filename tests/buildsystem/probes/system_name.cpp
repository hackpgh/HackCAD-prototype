// A helper named like a function of the system, called with :: (#28 on Linux, #179).
struct Label {
    const char *text = nullptr;
};
namespace {
void write(Label &label, const char *text) { label.text = text; }
} // namespace
void say(Label &label) { ::write(label, "hello"); }
