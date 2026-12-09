// File-system helper of finlib: checked_rename, a rename(2) that reports
// failure by an exception. Implemented in util.cc.

#pragma once
#include <string>

// Renames (moves) the file `src` to `dst`, replacing an existing `dst`.
// Throws std::runtime_error with the system error message if renaming fails.
void checked_rename(const std::string src, const std::string dst);
