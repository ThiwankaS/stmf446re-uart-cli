#include "app/cli_service.hpp"
#include "drivers/gpio_led.hpp"
#include "drivers/usart2.hpp"

namespace {
    drivers::USART2     g_usart {};
    drivers::GPIOLED    g_led{};
    app::CLIService     g_cli{g_usart, g_led};
} // namespace

// Overrides the weak alias in platform/startup_stm32f446retx.s
extern "C" void USART2_IRQHandler() {
    auto response = g_usart.read_byte();
    if(response.has_value()) {
        g_cli.on_rx_byte(response.value());
    }
}

int main() {
    
    // bring up hardware
    g_led.init();
    g_usart.init();

    // 2. Checkpoint 1: send one polling line to verify BRR & VCP
    (void)g_cli.write_str("L,0,0\r\n");

    // 3. Checkpoint 2: enable RXNE interrupt + NVIC IRQ 38
    g_uart.enable_rx_interrupt();

    // 4. Main loop: parse completed lines and handle "led"
    while (true) {
        g_cli.process();
    }
    
    return 0;
}