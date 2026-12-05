#include <algorithm>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <format>
#include <iostream>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "atugcc/backend/database.hpp"
#include "atugcc/core/alog.h"
#include "atugcc/core/error.hpp"
#include "atugcc/core/memory_dump.hpp"

#include "atugcc/pattern/command.hpp"
#include "atugcc/pattern/decorator.hpp"
#include "atugcc/pattern/factory.hpp"
#include "atugcc/pattern/injection.hpp"
#include "atugcc/pattern/iterator_concept.hpp"

#include "sample/cond_var.hpp"
#include "sample/double_dispatch.hpp"
#include "sample/libs/shape.h"
#include "sample/libs/sound.h"

namespace {

using Args = std::span<const std::string_view>;

int demoLog(Args args) {
  int stressThreads = 0;
  int stressMsgs = 0;

  if (!args.empty()) {
    if (args.size() < 2) {
      std::cerr << "log: expected [threads msgs], missing second argument\n";
      return 2;
    }
    const auto end0 = args[0].data() + args[0].size();
    const auto res0 = std::from_chars(args[0].data(), end0, stressThreads);
    const auto end1 = args[1].data() + args[1].size();
    const auto res1 = std::from_chars(args[1].data(), end1, stressMsgs);

    if (res0.ec != std::errc{} || res0.ptr != end0 ||
        res1.ec != std::errc{} || res1.ptr != end1 ||
        stressThreads <= 0 || stressMsgs <= 0) {
      std::cerr << "log: invalid [threads msgs] values\n";
      return 2;
    }
  }

  if (stressThreads > 0 && stressMsgs > 0) {
    std::cout << "Starting stress test: " << stressThreads << " threads, " << stressMsgs << " messages each\n";
    std::vector<std::thread> thr;
    std::atomic<int> counter{0};
    for (int t = 0; t < stressThreads; ++t) {
      thr.emplace_back([t, stressMsgs, &counter] {
        for (int m = 0; m < stressMsgs; ++m) {
          std::string txt = "[T" + std::to_string(t) + "] msg " + std::to_string(m);
          atugcc::core::DbgBuf::log(txt, atugcc::core::Level::Info);
          ++counter;
          std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
      });
    }
    for (auto& th : thr) {
      th.join();
    }
    std::cout << "Stress test finished, total messages: " << counter.load() << std::endl;
  }

  for (const auto arg : args) {
    atugcc::core::DbgBuf::log("Argument: " + std::string(arg), atugcc::core::Level::Debug);
  }

  auto t1 = std::thread([] {
    for (auto i = 0; i < 125; ++i) {
      atugcc::core::DbgBuf::log("log from the thread 1", atugcc::core::Level::Debug);
    }
  });
  auto t2 = std::thread([] {
    for (auto i = 0; i < 125; ++i) {
      atugcc::core::DbgBuf::log("log from the thread 2", atugcc::core::Level::Debug);
    }
  });

  t1.join();
  t2.join();

  std::thread([] {
    atugcc::core::DbgBuf::log("log from the thread 3", atugcc::core::Level::Debug);
  }).join();

  return 0;
}

int demoDump(Args args) {
  std::filesystem::path preparedPath;
  bool doDumpNow = false;
  bool doTriggerSegfault = false;

  if (args.empty()) {
    doDumpNow = true;
  } else {
    for (std::size_t i = 0; i < args.size(); ++i) {
      if (args[i] == "--prepare-dump") {
        if (i + 1 >= args.size()) {
          std::cerr << "dump: --prepare-dump requires a path\n";
          return 2;
        }
        preparedPath = args[++i];
      } else if (args[i] == "--dump-now") {
        doDumpNow = true;
      } else if (args[i] == "--trigger-segfault") {
        doTriggerSegfault = true;
      } else {
        std::cerr << "dump: unknown flag: " << args[i] << "\n";
        return 2;
      }
    }
  }

  if (!preparedPath.empty()) {
#ifdef _WIN32
    std::wstring wp = preparedPath.wstring();
    auto res = alog::MemoryDump::prepareDumpFileWin(wp);
    if (!res.has_value()) {
      std::cerr << "prepareDumpFileWin failed\n";
    } else {
      std::cout << "Prepared dump HANDLE at: " << preparedPath << std::endl;
    }
#else
    auto res = alog::MemoryDump::prepareDumpFile(preparedPath);
    if (!res.has_value()) {
      std::cerr << "prepareDumpFile failed\n";
    } else {
      std::cout << "Prepared dump FD at: " << preparedPath << std::endl;
    }
#endif
  }

  if (doTriggerSegfault) {
    std::cout << "Triggering access violation to exercise crash handler (use --prepare-dump first)" << std::endl;
    volatile int* p = nullptr;
    *p = 0;
  }

  if (doDumpNow) {
    if (alog::MemoryDump::getDumpFd() >= 0 || alog::MemoryDump::getDumpHandle() != nullptr) {
      alog::MemoryDump::writeDumpNow("manual", 0);
      const auto autoPath = alog::MemoryDump::preparedPath();
      std::cout << "MemoryDump::writeDumpNow() wrote a DUMP-V2 dump to "
                << (autoPath.empty() ? preparedPath : autoPath) << std::endl;
    } else {
      const auto dump_res = alog::MemoryDump::dump();
      if (!dump_res.has_value()) {
        std::cerr << "MemoryDump failed: " << atugcc::core::to_string(dump_res.error()) << std::endl;
      } else {
        std::cout << "MemoryDump::dump() completed." << std::endl;
      }
    }
  }

  return 0;
}

int demoFactory(Args) {
  factory::factorySample();
  return 0;
}

int demoDecorator(Args) {
  decorator::decoratorSample();
  return 0;
}

int demoCommand(Args) {
  command::commandSample();
  return 0;
}

int demoInjection(Args) {
  injection::injectionSample();
  return 0;
}

int demoIterator(Args) {
  iterator_concept::iteratorSample();
  return 0;
}

int demoCondVar(Args) {
  conditionVariableUsage1();
  return 0;
}

int demoDoubleDispatch(Args) {
  SystemA<std::string> sa;
  SystemB<std::string> sb;
  sa.sendDataTo(sb, "hi B");
  sb.sendDataTo(sa, "hi A");
  return 0;
}

int demoLibs(Args) {
  sample::Rectangle r(1, 2);
  std::cout << "rectangle size: " << r.getSize() << std::endl;

  sample::Sound s(10);
  std::cout << "sound volume: " << s.makeNoise() << std::endl;
  return 0;
}

// Value of an environment variable; std::nullopt when unset or empty.
std::optional<std::string> environmentValue(const char* name) {
#ifdef _WIN32
  // MACRO: MSVC deprecates std::getenv (C4996, an error under /WX); _dupenv_s is its replacement.
  char* raw = nullptr;
  std::size_t length = 0;
  if (_dupenv_s(&raw, &length, name) != 0 || raw == nullptr) {
    return std::nullopt;
  }
  const std::unique_ptr<char, decltype(&std::free)> buffer(raw, &std::free);
  std::string value(buffer.get());
#else
  const char* raw = std::getenv(name);
  if (raw == nullptr) {
    return std::nullopt;
  }
  std::string value(raw);
#endif
  if (value.empty()) {
    return std::nullopt;
  }
  return value;
}

// PostgreSQL through atugcc::backend::Database (spec 030-02). The connection comes from the
// environment (ATUGCC_DB_CONNECTION, libpq conninfo or URI), never from the code (KI-064).
int demoPostgres(Args) {
  namespace backend = atugcc::backend;
  constexpr const char* kConnectionEnv = "ATUGCC_DB_CONNECTION";

  const auto available = backend::Database::availableBackends();
  if (std::ranges::find(available, backend::DatabaseBackend::Postgres) == available.end()) {
    std::cerr << "postgres: this build has no PostgreSQL backend; configure with "
                 "ATUGCC_BACKEND_DATABASE_BACKENDS=scripted;postgres (preset *-postgres)\n";
    return 1;
  }
  const auto connection = environmentValue(kConnectionEnv);
  if (!connection) {
    std::cerr << "postgres: set " << kConnectionEnv
              << ", e.g. \"host=127.0.0.1 port=5432 dbname=atug user=aadm\"; "
                 "put the password in PGPASSWORD or ~/.pgpass, not in the code\n";
    return 1;
  }

  auto database = backend::Database::create({.backend = backend::DatabaseBackend::Postgres,
                                             .connection = *connection});
  if (!database) {
    std::cerr << "postgres: connect failed: " << backend::toString(database.error()) << "\n";
    return 1;
  }
  const auto result = database->query("SELECT user_id, user_name FROM userinfo ORDER BY user_id");
  if (!result) {
    std::cerr << "postgres: query failed: " << backend::toString(result.error()) << "\n";
    return 1;
  }
  for (const auto& row : result->rows) {
    const auto id = row.get<int>(0);
    const auto name = row.get<std::string>(1);
    if (!id || !name) {
      std::cerr << "postgres: unexpected row\n";
      return 1;
    }
    std::cout << "User ID: " << *id << ", User Name: " << *name << "\n";
  }
  return 0;
}

struct Demo {
  std::string_view name;
  std::string_view summary;
  int (*run)(Args);
  bool safe;
};

constexpr Demo kDemos[] = {
  {"log", "DbgBuf logging from several threads; [threads msgs] adds a stress run", demoLog, true},
  {"dump", "Crash dump test: prepare target, dump immediately, or trigger crash", demoDump, true},
  {"factory", "Abstract factory and factory method design pattern sample", demoFactory, true},
  {"decorator", "Decorator design pattern sample wrapping products", demoDecorator, true},
  {"command", "Command design pattern sample with receiver and invoker", demoCommand, true},
  {"injection", "Dependency injection design pattern sample with loggers", demoInjection, true},
  {"iterator", "Iterator design pattern concept sample", demoIterator, true},
  {"cond-var", "Condition variable usage sample for thread synchronization", demoCondVar, true},
  {"double-dispatch", "Double dispatch communication between subsystem templates", demoDoubleDispatch, true},
  {"libs", "Static shape library and shared sound library sample", demoLibs, true},
  {"postgres", "PostgreSQL query through atugcc::backend::Database (needs ATUGCC_DB_CONNECTION)", demoPostgres, false},
};

void printDemoTable(std::ostream& os) {
  os << "Usage: atugcc_sample <name> [args...]\n"
     << "       atugcc_sample all\n\n"
     << "Available demos:\n";
  for (const auto& demo : kDemos) {
    os << std::format("  {:<17} {}\n", demo.name, demo.summary);
  }
}

}  // namespace

int main(int argc, char* argv[]) {
  // Register global crash/signal handler that writes a prepared crash dump.
  alog::MemoryDump md;

  std::vector<std::string_view> args(argv + 1, argv + argc);

  if (args.empty()) {
    printDemoTable(std::cout);
    return 0;
  }

  if (args[0] == "all") {
    for (const auto& demo : kDemos) {
      if (demo.safe) {
        std::cout << "---- " << demo.name << " ----\n";
        const int res = demo.run(Args{});
        if (res != 0) {
          return res;
        }
      }
    }
    return 0;
  }

  for (const auto& demo : kDemos) {
    if (demo.name == args[0]) {
      return demo.run(Args{args}.subspan(1));
    }
  }

  std::cerr << "unknown demo: " << args[0] << "\n\n";
  printDemoTable(std::cerr);
  return 2;
}
