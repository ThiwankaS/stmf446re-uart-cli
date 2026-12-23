#include "app/cli_service.hpp"
#include "core/concepts.hpp"
#include "core/error.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>

namespace {

    struct MockUART {

        std::string tx_log;

        [[nodiscard]] core::Error<void, core::UARTError> write_byte(std::uint8_t byte) noexcept {
            tx_log.push_back(static_cast<char>(byte));
            return core::Error<void, core::UARTError>::ok();
        }

        [[nodiscard]] core::Error<std::uint8_t, core::UARTError> read_byte() noexcept {
            return core::Error<std::uint8_t, core::UARTError>::fail(core::UARTError::BufferEmpty);
        }
    };

    struct MockLed {
        int toggle_count = 0;

        void toggle() noexcept {
            ++toggle_count;
        }
    };

    static_assert(core::ByteStream<MockUART>);
    static_assert(core::DigitalOutput<MockLed>);

    void feed_line(auto& cli, std::string_view s) {
        for (char c : s) {
            cli.on_rx_bytes(static_cast<std::uint8_t>(c));
        }
    }

    void test_led_command_toggles() {
        MockUART uart;
        MockLed led;
        app::CLIService cli(uart, led);

        feed_line(cli, "led\n");
        assert(cli.has_pending_line());

        cli.process();
        assert(!cli.has_pending_line());
        assert(led.toggle_count == 1);
    }

    void test_unknown_command_ignored() {
        MockUART uart;
        MockLed led;
        app::CLIService cli(uart, led);

        feed_line(cli, "foo\r\n");
        cli.process();
        assert(led.toggle_count == 0);
    }

    void test_write_str() {
        MockUART uart;
        MockLed led;
        app::CLIService cli(uart, led);

        auto res = cli.write_str("L,0,1000\r\n");
        assert(res.has_value());
        assert(uart.tx_log == "L,0,1000\r\n");
    }
} // namespace

int main() {
    test_led_command_toggles();
    test_unknown_command_ignored();
    test_write_str();
    std::cout << "All CLI unit tests passed!\n";
    return 0;
}