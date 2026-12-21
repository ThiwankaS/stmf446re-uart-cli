/**
 * @file register.hpp
 * @brief Zero-overhead, type-safe Memory-Mapped I/O (MMIO) register wrapper.
 *
 * Provides compile-time bound, volatile 32-bit register access and common
 * bit-manipulation primitives without runtime storage or abstraction overhead.
 */

#pragma once

#include <cstdint>

/**
 * @brief Stateless wrapper for a 32-bit memory-mapped hardware register.
 *
 * @tparam Address Absolute 32-bit physical address of the peripheral register.
 *
 * @note Read-modify-write helpers (`bit_set`, `bit_clear`, `bit_modify`,
 *       `bit_toggle`) are non-atomic and should not be used on registers with
 *       special hardware clear semantics (e.g., `rc_w0` or `rc_w1` status flags)
 *       or registers shared with ISRs without synchronization. Use `write()`
 *       directly for those cases.
 */
template <std::uint32_t Address>
struct Register {
    /**
     * @brief Returns a volatile reference to the underlying hardware register.
     * @return Volatile reference to the 32-bit register at @p Address.
     */
    static volatile std::uint32_t& ref() noexcept {
        return *reinterpret_cast<volatile std::uint32_t*>(Address);
    }

    /**
     * @brief Reads the current 32-bit value of the register.
     * @return Current register contents.
     */
    [[nodiscard]] static std::uint32_t read() noexcept {
        return ref();
    }

    /**
     * @brief Writes a 32-bit value directly to the register.
     * @param value Value to store in the register.
     */
    static void write(std::uint32_t value) noexcept {
        ref() = value;
    }

    /**
     * @brief Sets the bits specified by @p mask (read-modify-write).
     * @param mask Bitmask of bits to set to 1.
     */
    static void bit_set(std::uint32_t mask) noexcept {
        ref() = ref() | mask;
    }

    /**
     * @brief Clears the bits specified by @p mask (read-modify-write).
     * @param mask Bitmask of bits to clear to 0.
     */
    static void bit_clear(std::uint32_t mask) noexcept {
        ref() = ref() & (~mask);
    }

    /**
     * @brief Toggles the bits specified by @p mask (read-modify-write).
     * @param mask Bitmask of bits to invert.
     */
    static void bit_toggle(std::uint32_t mask) noexcept {
        ref() = ref() ^ mask;
    }

    /**
     * @brief Checks whether any bit specified in @p mask is currently set.
     * @param mask Bitmask to test against the register value.
     * @return `true` if `(read() & mask) != 0`, `false` otherwise.
     */
    [[nodiscard]] static bool bit_is_set(std::uint32_t mask) noexcept {
        return (ref() & mask) != 0U;
    }

    /**
     * @brief Atomically updates a multi-bit field in a single write (read-modify-write).
     *
     * Clears all bits in @p clear_mask first, then applies @p set_mask before
     * writing back to the hardware register, avoiding intermediate states.
     *
     * @param clear_mask Bitmask of the field bits to clear before setting.
     * @param set_mask   Bitmask of the new field value to apply.
     */
    static void bit_modify(std::uint32_t clear_mask, std::uint32_t set_mask) noexcept {
        ref() = (ref() & (~clear_mask)) | set_mask;
    }
};