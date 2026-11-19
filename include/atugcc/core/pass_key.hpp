#pragma once

namespace atugcc::core {

// PassKey gives a caller authorization based on its enclosing type.
// Only Owner can construct PassKey<Owner>, allowing functions that accept
// this key to restrict callers to member functions of Owner (spec 010-11).
//
// Receiver:
//     void add(PassKey<Backend>, Call call);
// Caller inside Backend:
//     recorder.add({}, call);
//
// A call from outside Owner fails to compile because the constructor is private.
// A forged key via std::bit_cast fails to compile because the class is not trivially
// copyable: its destructor is user-provided. Deleted copy and move alone are not enough,
// since Clang still treats such a class as trivially copyable (spec 010-11, testrecord R4).
// It prevents mistakes rather than malice; reinterpret_cast or explicit-instantiation
// access tricks still get through, so a trust boundary needs a process boundary.
template <class Owner>
class PassKey {
    friend Owner;
    PassKey() = default;

public:
    ~PassKey() {}  // user-provided on purpose: makes the key not trivially copyable

    PassKey(const PassKey&) = delete;
    PassKey& operator=(const PassKey&) = delete;
    PassKey(PassKey&&) = delete;
    PassKey& operator=(PassKey&&) = delete;
};

} // namespace atugcc::core
