#pragma once

#include <cstdint>
#include <utility>

namespace core {
    
    enum class UARTError : std::uint8_t {
        BufferFull,
        BufferEmpty,
        TimeOut,
        InvalidConfig
    };

    // Zero-overhead result type holding either a value T or an error E.
    // No heap allocation, no exceptions, works with -std=c++20 -fno-exceptions.
    template <typename T, typename E>
    struct Error {
        union {
            T value_;
            E error_;
        };
        bool ok_;           // discriminator
        struct ErrorTag {}; // Dummy parameter to disambiguate the two constructors

        constexpr Error(T value) : value_(std::move(value)), ok_(true) {}               // Success Constructor
        constexpr Error(ErrorTag, E error) : error_(std::move(error)), ok_(false) {}    // Error Constructor
        
        // Static Factory Methods
        static constexpr Error ok(T value) {
            return Error(std::move(value));
        }
        static constexpr Error fail(E error) {
            return Error(ErrorTag{}, std::move(error));
        }

        // State-Checking Methods
        constexpr explicit operator bool() const noexcept {
            return ok_;
        }
        constexpr bool has_value() const noexcept {
            return ok_;
        }

        // Accessor Methods
        constexpr const T& value() const noexcept {
            return value_;
        }
        constexpr T& value() noexcept {
            return value_;
        }
        constexpr const E& error() const noexcept {
            return error_;
        }
    };

    // Specialization for void functions that only return success or an error.
    template<typename E>
    struct Error <void, E>{
        E error_ {};
        bool ok_;           // discriminator

        constexpr Error() : ok_(true) {}                                            // Success Constructor
        constexpr explicit Error(E error) : error_(std::move(error)), ok_(false) {} // Error Constructor
        
        // Static Factory Methods
        static constexpr Error ok() {
            return Error();
        }
        static constexpr Error fail(E error) {
            return Error(std::move(error));
        }

        // State-Checking Methods
        constexpr explicit operator bool() const noexcept {
            return ok_;
        }
        constexpr bool has_value() const noexcept {
            return ok_;
        }

        // Accessor Methods
        constexpr const E& error() const noexcept {
            return error_;
        }
    };
} // namespace::core