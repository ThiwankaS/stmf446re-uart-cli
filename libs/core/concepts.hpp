#pragma once

#include "core/error.hpp"
#include <concepts>
#include <cstdint>

namespace core {

    // Contract for anything that can send/receive raw bytes (e.g., USART2 driver or a mock).
    template<typename T>
    concept ByteStream = requires(T t, std::uint8_t b){
        { t.write_byte(b) } -> std::same_as<Error<void, UARTError>>;
        { t.read_byte() } -> std::same_as<Error<std::uint8_t, UARTError>>;
    };

    // Contract for a single digital output pin (e.g., LD2 on PA5 or a mock).
    template<typename T>
    concept DigitalOutput = requires (T t) {
        { t.toggle() } -> std::same_as<void>;
    };
} // namespace::core