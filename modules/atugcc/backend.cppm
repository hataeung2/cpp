// Module atugcc.backend: the public backend API for `import atugcc.backend;` (spec 030-01).
//
// A wrapper module like atugcc.engine: the global module fragment includes the public backend
// headers and the module exports their public names with using-declarations. The headers stay
// the source of truth; a new public name in a backend header is added here in the same change.
module;

#include "atugcc/backend/database.hpp"
#include "atugcc/backend/database_script.hpp"
#include "atugcc/backend/error.hpp"

export module atugcc.backend;

export namespace atugcc::backend {
// error.hpp
using ::atugcc::backend::BackendError;
using ::atugcc::backend::Expected;
using ::atugcc::backend::toString;

// database.hpp
using ::atugcc::backend::Database;
using ::atugcc::backend::DatabaseBackend;
using ::atugcc::backend::DatabaseConfig;
using ::atugcc::backend::Param;
using ::atugcc::backend::QueryResult;
using ::atugcc::backend::Row;

// database_script.hpp
// toString is already exported above; the ReceivedStatement overload comes with it.
using ::atugcc::backend::DatabaseScript;
using ::atugcc::backend::ReceivedStatement;
using ::atugcc::backend::StatementKind;
} // namespace atugcc::backend
