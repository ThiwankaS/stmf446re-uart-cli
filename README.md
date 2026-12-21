# stm32-usart2-cli

Bare-metal **C++20** USART2 driver, interrupt-driven line receiver, and host-side Python frame parser for the **STM32F446RE (NUCLEO-F446RE)**.

Designed with loosely coupled layers, C++20 concepts, CMake library boundaries, and explicit `Error<T, E>` handling so the core logic is fully unit-testable with mocks—no board required.

## Goals
- Configure `USART2` (`PA2`/`PA3`, AF7) on APB1 at **115200 8N1** from the 45 MHz `PCLK1` clock.
- Provide a minimal RX interrupt (`USART2_IRQHandler`) that only buffers bytes and clears `RXNE` via a `DR` read—no parsing in the ISR.
- Handle commands (`led` to toggle `LD2`) safely in the main loop.
- Log fixed-field frames (`L,<value>,<ms>\n`) validated offline by a unit-tested Python parser.

## Architecture
```text
├── cmake/              # Toolchain files (arm-none-eabi / host)
├── libs/
│   ├── core/           # Error<T, E>, ring/line buffer, concepts (header-only / host-testable)
│   ├── hal_stm32/      # Bare-metal USART2 & GPIO register layer (STM32F446RE only)
│   └── app/            # Command parser & LED service (depends only on core concepts)
├── tests/              # Host unit tests with mock UART/GPIO
├── tools/              # Python frame parser & unittest suite (no board needed)
└── src/                # Target entry point (main.cpp & IRQ wiring)