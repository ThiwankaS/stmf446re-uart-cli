#pragma once

#include "memory_map.hpp"
#include "core/concepts.hpp"
#include <cstdint>

namespace drivers {

    class GPIOLED {
        public:
            static constexpr std::uint32_t kPinMask   = 1U << 5U;           // PA5
            static constexpr std::uint32_t kModeClear = 0b11U << (5U * 2U); // MODER5[1:0]
            static constexpr std::uint32_t kModeOut   = 0b01U << (5U * 2U); // General purpose output

            void init() const noexcept {
                mcu::RCC_AHB1ENR::bit_set(mcu::RCC_GPIOAEN);
                static_cast<void>()mcu::RCC_AHB1ENR::read(); // Ensure clock is active before GPIO access
                mcu::GPIOA_MODER::bit_modify(kModeClear, kModeOut);
            }

            void toggle() const noexcept {
                mcu::GPIOA_ODR::bit_toggle(kPinMask);
            }
    };

    // Compile-time check: guarantees GpioLed satisfies core::DigitalOutput
    static_assert(core::DigitalOutput<GpioLed>);

} // namespace::drivers