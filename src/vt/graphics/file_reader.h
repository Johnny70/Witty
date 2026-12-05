// MODULE: vt/graphics/file_reader
// RESPONSIBILITY: The hook through which the host reads files named by the graphics protocol (t=f, t=t).
// DEPENDS ON: standard library
// EXPOSES: GraphicsFileReader
#pragma once

#include <functional>
#include <string>

namespace witty {

// Reads the file `path` (UTF-8, as sent by the program) into `bytes`. The host decides what is allowed:
// it must refuse paths outside its whitelist and files larger than the image limit, fill `error` with a
// protocol error text such as "EPERM:path not allowed", and return false. With `delete_after` (t=t)
// it deletes the file once read. Without a reader file media are refused.
using GraphicsFileReader =
    std::function<bool(const std::string& path, bool delete_after, std::string& bytes, std::string& error)>;

}  // namespace witty
