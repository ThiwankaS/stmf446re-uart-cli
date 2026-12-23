#pragma once

#include "core/concepts.hpp"
#include "core/error.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace app {

    template<core::ByteStream UART, core::DigitalOutput LED, std::size_t BufferSize = 32U>
    class CLIService {
        public:
            explicit CLIService(UART& uart, LED& led) noexcept : uart_(uart), led_(led) {}

            // Safe to call from USART2_IRQHandler:
            // Only buffers the byte and flags a complete line. No parsing, No I/O.
            void on_rx_bytes(std::uint8_t byte) {
                /*
                    If line_ready_ is already true, the previous command hasn't been processed yet, 
                    so new bytes are dropped to avoid overwriting buf_
                */
                if(line_ready_) {
                    return; // Wait until main loop consumes the previous line
                }

                /*
                    End-of-line detection (\r or \n): 
                    If a byte is a carriage return or newline and at least one character was buffered (idx_ > 0U), 
                    Appends a null terminator '\0' so buf_.data() is a valid C-string.
                    Resets idx_ back to 0.
                    Sets line_ready_ = true to signal main()
                */
                const char ch = static_cast<char>(byte);
                if(ch == '\n' || ch == '\r') {
                    if(idx_ > 0U) {
                        buf_[idx_] = '\0';
                        idx_ = 0U;
                        line_ready_ = true;
                    }
                    return;
                }
                /*
                    Stores the character 
                    and reserves the last byte for the '\0' terminator so the buffer can never overflow.
                */
                if(idx_ < (BufferSize - 1U)) {
                    buf_[idx_++] = ch;
                }
            }

            // Call from main() loop: parses completed line and executes command.
            void process() noexcept {
                /*
                    Returns immediately if no full command is waiting.
                */
                if(!line_ready_) {
                    return;
                }
                
                /*
                    Wraps the null-terminated buffer in a std::string_view (zero-copy, no allocation)
                */
                std::string_view command(buf_.data());
                if(command == "led") {
                    led_.toggle();
                }

                // Clear flag so the ISR can accept the next line
                line_ready_ = false;
            }

            // Helper for polling TX
            core::Error<void, core::UARTError> write_str(std::string_view str) noexcept {
                for(char ch : str) {
                    auto response = uart_.write_byte(static_cast<std::uint8_t>(ch));
                    if(!response) {
                        return response; 
                    }
                }
                return core::Error<void, core::UARTError>::ok();
            }

            // Simple read-only getter returning line_ready_
            [[nodiscard]] bool has_pending_line() const noexcept {
                return line_ready_;
            }

        private:
            UART&   uart_;
            LED&    led_;
            std::array<char, BufferSize>    buf_ {};
            std::size_t     idx_ {0U};
            volatile bool   line_ready_ {false}; 
    };

} // namespace::app