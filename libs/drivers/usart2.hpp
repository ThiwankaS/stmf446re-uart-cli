#pragma once

#include "memory_map.hpp"
#include "core/concepts.hpp"
#include "core/error.hpp"
#include <cstdint>

namespace drivers {

    class USART2 {
        public:
            // PCLK1 = 45 MHz, oversampling by 16: 45,000,000 / 115,200 = 390.625 -> 391 (0x0187)
            static constexpr std::uint32_t kBrr115200 = 391U;

            // clock enabling and configuring hardware 
            void init() const noexcept {
                // 1. Enable GPIOA and USART2 clocks
                mcu::RCC_AHB1ENR::bit_set(mcu::RCC_GPIOAEN);
                static_cast<void>(mcu::RCC_AHB1ENR::read()); // Dummy read, clock synchronization

                mcu::RCC_APB1ENR::bit_set(mcu::RCC_USART2EN);
                static_cast<void>(mcu::RCC_APB1ENR::read()); // Dummy read, clock synchronization

                // 2. Configure PA2 (TX) and PA3 (RX) to Alternate Function mode (0b10)
                constexpr std::uint32_t kModeClear = (0b11U << (2U * 2U)) | (0b11U << (3U * 2U));
                constexpr std::uint32_t kModeAf    = (0b10U << (2U * 2U)) | (0b10U << (3U * 2U));
                mcu::GPIOA_MODER::bit_modify(kModeClear, kModeAf);

                // 3. Select AF7 (0b0111) for PA2 and PA3 in AFRL
                constexpr std::uint32_t kAfClear = (0xFU << (2U * 4U)) | (0xFU << (3U * 4U));
                constexpr std::uint32_t kAf7     = (7U   << (2U * 4U)) | (7U   << (3U * 4U));
                mcu::GPIOA_AFRL::bit_modify(kAfClear, kAf7);

                // 4. Set baud rate and enable UE, TE, RE
                mcu::USART2_BRR::write(kBrr115200);
                mcu::USART2_CR1::write(mcu::CR1_UE | mcu::CR1_TE | mcu::CR1_RE);
            }

            // enabling interrupt pipeline 
            void enable_rx_interrupt() const noexcept {
                /*  
                    Peripheral level (USART2_CR1): Sets the RXNEIE bit 
                    (Receive Data Register Not Empty Interrupt Enable) inside Control Register.
                    This tells the USART2 hardware: "raise an interrupt flag when new data arrives."
                */
                mcu::USART2_CR1::bit_set(mcu::CR1_RXNEIE);
                
                /*
                    CPU / NVIC level (NVIC_ISER1): Writes the USART2 interrupt bit 
                    into the Nested Vectored Interrupt Controller Interrupt Set-Enable Register.
                    This tells the CPU: "actually listen to interrupts coming from USART2."
                */
                mcu::NVIC_ISER1::write(mcu::IRQ_USART2_BIT);
            }

            // byte transmitting - blocking (polling)
            [[nodiscard]] core::Error<void, core::UartError> write_byte(std::uint8_t byte) const noexcept {
                /*
                    Waits in a tight loop until the TXE (Transmit Data Register Empty) bit 
                    in the Status Register (USART2_SR) becomes 1.
                    That indicates the hardware is ready to accept a new byte without overwriting the previous one
                */
                while (!mcu::USART2_SR::bit_is_set(mcu::SR_TXE)) {}
                /*
                    Writes the byte into the Data Register (USART2_DR)
                */
                mcu::USART2_DR::write(byte);
                /*
                    return on success, just an "OK" status
                */
                return core::Error<void, core::UartError>::ok();
            }

            // byte receiving - non-blocking
            [[nodiscard]] core::Error<std::uint8_t, core::UartError> read_byte() const noexcept {
                /*
                    Checks the RXNE (Read Data Register Not Empty) bit in the Status Register. 
                    If it is 0, no byte has arrived yet, so it immediately returns 
                    Error::fail(core::UartError::BufferEmpty)
                */
                if (!mcu::USART2_SR::bit_is_set(mcu::SR_RXNE)) {
                    return core::Error<std::uint8_t, core::UartError>::fail(core::UartError::BufferEmpty);
                }
                // Reading DR clears RXNE in hardware
                return core::Error<std::uint8_t, core::UartError>::ok(
                    /*
                        Reads the Data Register, reading DR on STM32 automatically clears the RXNE flag 
                        in hardware so you don't read the same byte twice. 
                        The & 0xFFU mask keeps only the lowest 8 bits 
                        (since hardware registers are typically 32-bit wide), 
                        and static_cast<std::uint8_t> converts it to the exact return type.
                    */
                    static_cast<std::uint8_t>(mcu::USART2_DR::read() & 0xFFU)
                );
            }
    };


} // namespace::drivers