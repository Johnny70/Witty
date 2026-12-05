// MODULE: update/update_worker
// RESPONSIBILITY: Implementation of UpdateWorker. Threads are detached and keep the shared state alive themselves.
// DEPENDS ON: update/update_worker.h, update/update_steps.h, update/http_client.h, update/executable_swap.h
// EXPOSES: see update_worker.h
#include "update/update_worker.h"

#include <thread>
#include <utility>

#include "update/executable_swap.h"
#include "update/http_client.h"
#include "update/update_steps.h"

namespace witty {

UpdateWorker::UpdateWorker(std::function<void()> notify) : shared_(std::make_shared<Shared>()) {
    shared_->notify = std::move(notify);
}

void UpdateWorker::close() {
    std::lock_guard<std::mutex> lock(shared_->mutex);
    shared_->closed = true;
}

void UpdateWorker::push_event(const std::shared_ptr<Shared>& shared, UpdateEvent event) {
    std::lock_guard<std::mutex> lock(shared->mutex);
    if (shared->closed) {
        return;
    }
    shared->events.push_back(std::move(event));
    shared->notify();
}

void UpdateWorker::start_check(const std::string& manifest_url, const std::string& current_version) {
    std::shared_ptr<Shared> shared = shared_;
    std::thread([shared, manifest_url, current_version] {
        std::string error;
        std::optional<UpdateOffer> offer = find_newer_version(manifest_url, current_version, https_get, error);
        if (offer.has_value()) {
            push_event(shared, UpdateEvent{UpdateEvent::Kind::OfferFound, *offer, ""});
        }
    }).detach();
}

void UpdateWorker::start_install(const UpdateOffer& offer, const std::wstring& exe_path) {
    std::shared_ptr<Shared> shared = shared_;
    std::thread([shared, offer, exe_path] {
        std::string bytes;
        std::string error;
        bool installed = download_verified_update(offer, https_get, bytes, error) &&
                         install_executable(exe_path, bytes, error);
        UpdateEvent::Kind kind = installed ? UpdateEvent::Kind::Installed : UpdateEvent::Kind::InstallFailed;
        push_event(shared, UpdateEvent{kind, offer, error});
    }).detach();
}

std::deque<UpdateEvent> UpdateWorker::take_events() {
    std::lock_guard<std::mutex> lock(shared_->mutex);
    std::deque<UpdateEvent> events;
    events.swap(shared_->events);
    return events;
}

}  // namespace witty
