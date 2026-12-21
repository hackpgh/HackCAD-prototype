/**
 * @file
 * What reading and writing STEP files share. It includes Open CASCADE: nothing outside this folder may include it.
 */
#pragma once

#include "core/kernel/step.h"

#include <Message_ProgressIndicator.hxx>
#include <Message_ProgressScope.hxx>
#include <TDocStd_Document.hxx>

#include <mutex>

namespace kernel {

/** Held for as long as the kernel's STEP modules work: they keep tables and settings for the whole program. */
std::unique_lock<std::mutex> step_lock();

/** An empty document of the kernel, in millimetres, that lives in memory only. */
occ::handle<TDocStd_Document> step_document();

/** Hands the kernel's progress to a Watch, as the part of the work from `from` to 1. */
class WatchedProgress : public Message_ProgressIndicator {
  public:
    WatchedProgress(const Watch &watch, double from) : watch_(watch), from_(from) {}
    /** Whether the Watch asked to stop. */
    bool stopped() const { return stopped_; }

  protected:
    bool UserBreak() override {
        if (!stopped_ && watch_)
            stopped_ = watch_(from_ + (1 - from_) * GetPosition());
        return stopped_;
    }
    void Show(const Message_ProgressScope &, const bool) override {}

  private:
    const Watch &watch_;
    double from_;
    bool stopped_ = false;
};

} // namespace kernel
