// MODULE: app/session_store
// RESPONSIBILITY: Implementation of the session file reading and writing (portable, std::filesystem).
// DEPENDS ON: app/session_store.h, paths/app_data_folder.h, log/log.h
// EXPOSES: see session_store.h
#include "app/session_store.h"

#include <fstream>
#include <iterator>
#include <system_error>

#include "log/log.h"
#include "paths/app_data_folder.h"

namespace witty {

namespace {

bool fail(const std::string& what, const std::error_code& code, std::string& error) {
    error = what + " (" + code.message() + ")";
    log_error("session_store", error);
    return false;
}

}  // namespace

std::filesystem::path default_session_path() {
    return app_state_file_path(L"session.txt");
}

bool save_session_file(const std::filesystem::path& path, const SavedSession& session, std::string& error) {
    if (path.empty()) {
        error = "no session path";
        log_error("session_store", error);
        return false;
    }
    std::error_code code;
    std::filesystem::create_directories(path.parent_path(), code);
    if (code) {
        return fail("cannot create the session folder", code, error);
    }
    std::filesystem::path temporary = path;
    temporary += L".tmp";
    std::string text = write_session_text(session);
    {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        file.write(text.data(), static_cast<std::streamsize>(text.size()));
        file.flush();
        if (!file) {
            std::filesystem::remove(temporary, code);
            return fail("cannot write the session file", std::make_error_code(std::errc::io_error), error);
        }
    }
    std::filesystem::rename(temporary, path, code);
    if (code) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        return fail("cannot replace the session file", code, error);
    }
    return true;
}

bool load_session_file(const std::filesystem::path& path, SavedSession& session, std::string& error) {
    session = SavedSession{};
    std::error_code code;
    if (path.empty() || !std::filesystem::is_regular_file(path, code)) {
        error = "no session file";
        log_info("session_store", error);
        return false;
    }
    std::uintmax_t size = std::filesystem::file_size(path, code);
    if (code || size == 0 || size > kMaxSessionFileBytes) {
        error = "the session file is empty or too large";
        log_error("session_store", error);
        return false;
    }
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return fail("cannot read the session file", std::make_error_code(std::errc::io_error), error);
    }
    std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (!parse_session_text(text, session, error)) {
        log_error("session_store", "session file refused: " + error);
        return false;
    }
    return true;
}

}  // namespace witty
