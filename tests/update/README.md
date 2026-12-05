# tests/update

**Responsibility:** Tests for `src/update`, one `<module>_test.cpp` per module. No network: downloads use a fake fetch function; the swap test works in the temp folder.

**Contents:** Test executables registered in the root `CMakeLists.txt`. `executable_swap_posix_test` covers the Linux swap in a temp folder. `update_worker` and `http_client` only wrap threads and the HTTPS library and are checked by running Witty against a real address.

**Allowed dependencies:** `src/update` and `tests/check.h`; `stored_zip.h` builds small zip files for the tests.
