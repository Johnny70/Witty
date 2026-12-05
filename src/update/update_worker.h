// MODULE: update/update_worker
// RESPONSIBILITY: Run the update check and the install on a background thread and hand the results to the UI thread.
// DEPENDS ON: update/update_steps.h, update/http_client.h, update/executable_swap.h
// EXPOSES: UpdateEvent, UpdateWorker
#pragma once

#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>

#include "update/update_manifest.h"

namespace witty {

struct UpdateEvent {
    enum class Kind { OfferFound, Installed, InstallFailed };
    Kind kind;
    UpdateOffer offer;    // the version concerned
    std::string message;  // the reason for InstallFailed
};

class UpdateWorker {
public:
    // `notify` is called from the background thread after an event was queued; it may only post a message to the UI.
    explicit UpdateWorker(std::function<void()> notify);

    // After close() no more notify calls happen. Call it before the window goes away.
    void close();

    // Starts a thread that looks for a newer version than `current_version`. A failure is logged only.
    void start_check(const std::string& manifest_url, const std::string& current_version);

    // Starts a thread that downloads, verifies and installs `offer` over `exe_path`.
    void start_install(const UpdateOffer& offer, const std::wstring& exe_path);

    // UI thread: returns and clears the queued events.
    std::deque<UpdateEvent> take_events();

private:
    struct Shared {
        std::function<void()> notify;
        std::mutex mutex;
        std::deque<UpdateEvent> events;
        bool closed = false;
    };

    static void push_event(const std::shared_ptr<Shared>& shared, UpdateEvent event);

    std::shared_ptr<Shared> shared_;
};

}  // namespace witty
