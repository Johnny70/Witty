// MODULE: app/application_update
// RESPONSIBILITY: Application side of self-update: start the check, ask the user, install, restart.
// DEPENDS ON: app/application.h, update/executable_swap.h, welcome/welcome_facts.h, text/text_encoding.h, log/log.h
// EXPOSES: see application.h (start_update_check, handle_update_events)
#include <string>

#include "app/application.h"
#include "log/log.h"
#include "paths/user_folders.h"
#include "text/text_encoding.h"
#include "update/executable_swap.h"
#include "welcome/welcome_facts.h"

namespace witty {

void Application::start_update_check() {
    std::wstring exe_path = own_executable_path().wstring();
    if (!exe_path.empty()) {
        remove_previous_executable(exe_path);  // left behind by the last update
    }
    if (!config_.check_for_updates || config_.update_url.empty()) {
        return;
    }
    update_worker_.start_check(config_.update_url, kWittyVersion);
}

void Application::handle_update_events() {
    for (const UpdateEvent& event : update_worker_.take_events()) {
        if (event.kind == UpdateEvent::Kind::OfferFound) {
            std::string question = "Witty " + event.offer.version + " is available (you have " + kWittyVersion +
                                   ").\n\nUpdate now? Witty restarts and reopens your session if that is switched on.";
            bool accepted = window_->ask_yes_no("Witty update", question, DialogIcon::Information);
            std::wstring exe_path = own_executable_path().wstring();
            if (accepted && !exe_path.empty()) {
                update_worker_.start_install(event.offer, exe_path);
            }
        } else if (event.kind == UpdateEvent::Kind::Installed) {
            restart_after_exit_ = true;
            window_->post_close();
        } else {
            window_->show_notice("Witty update", "The update could not be installed:\n\n" + event.message);
        }
    }
}

}  // namespace witty
