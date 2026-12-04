// Compile-fail check (spec 030-01 AC-4, plan D3): a pointer other than a C string does not become
// a database parameter. Param's bool constructor accepts exactly bool, so `int*` cannot convert to
// bool on the way in. The FORBIDDEN line is the only one that may fail; without it this file
// builds and links (atugcc_backend).
#include "atugcc/backend/database.hpp"

int main() {
    int value = 1;
    int* pointer = &value;
    const atugcc::backend::Param text("ok");
    const atugcc::backend::Param forbidden(pointer); // FORBIDDEN: no Param constructor takes int*
    return static_cast<int>(text.text().has_value()) + *pointer;
}
