#pragma once

#include "registers.hpp"
#include <cstdint>

namespace mcu {
    // --- RCC (Reset and Clock Control) ---
    constexpr std::uint32_t RCC_BASE_ADDRESS    = 0x4002'3800U;
    using RCC_AHB1ENR   = Register<RCC_BASE_ADDRESS + 0x30U>; // Bit 0: GPIOAEN
    using RCC_APB1ENR   = Register<RCC_BASE_ADDRESS + 0x40U>; // Bit 17: USART2EN

    constexpr std::uint32_t RCC_GPIOAEN  = 1U << 0;
    constexpr std::uint32_t RCC_USART2EN = 1U << 17;

    // --- GPIOA (PA2=TX AF7, PA3=RX AF7, PA5=LD2 Output) ---
    constexpr std::uint32_t GPIOA_BASE_ADDRESS   = 0x4002'0000U;
    using GPIOA_MODER   = Register<GPIOA_BASE_ADDRESS + 0x00U>;
    using GPIOA_ODR     = Register<GPIOA_BASE_ADDRESS + 0x14U>;
    using GPIOA_AFRL    = Register<GPIOA_BASE_ADDRESS + 0x20U>; // Pins 0..7 (4 bits each)

    // --- USART2 (APB1, PCLK1 = 45 MHz) ---
    constexpr std::uint32_t USART2_BASE_ADDRESS = 0x4000'4400U;
    using USART2_SR     = Register<USART2_BASE_ADDRESS + 0x00U>;
    using USART2_DR     = Register<USART2_BASE_ADDRESS + 0x04U>;
    using USART2_BRR    = Register<USART2_BASE_ADDRESS + 0x08U>;
    using USART2_CR1    = Register<USART2_BASE_ADDRESS + 0x0CU>;

    // USART2_SR bits (use read()/bit_is_set() only; RXNE clears on DR read)
    constexpr std::uint32_t SR_RXNE = 1U << 5;
    constexpr std::uint32_t SR_TXE  = 1U << 7;

    // USART2_CR1 bits
    constexpr std::uint32_t CR1_RE     = 1U << 2;  // Receiver enable
    constexpr std::uint32_t CR1_TE     = 1U << 3;  // Transmitter enable
    constexpr std::uint32_t CR1_RXNEIE = 1U << 5;  // RXNE interrupt enable
    constexpr std::uint32_t CR1_UE     = 1U << 13; // USART enable

    // --- NVIC (Cortex-M4 core peripheral) ---
    using NVIC_ISER1    = Register<0xE000'E104U>;               // IRQs 32..63
    constexpr std::uint32_t IRQ_USART2_BIT = 1U << (38U - 32U); // Bit 6
} // namespace::mcu