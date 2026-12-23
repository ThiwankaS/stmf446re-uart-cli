/**
 * @file    fault_handler.cpp
 * @brief   Standalone Cortex-M4 HardFault exception handler and diagnostic capture.
 *
 * @details Overrides the weak `HardFault_Handler` symbol provided by the startup
 *          file (`startup_stm32f446retx.s`). No header include is required in
 *          `main.cpp` or driver modules; simply compile and link this file.
 *
 *          On fault entry, the hardware pushes an exception stack frame (8 words
 *          standard, or 26 words when the FPU context is active) onto either MSP
 *          or PSP. The naked trampoline extracts the active stack pointer and
 *          `EXC_RETURN` value, then branches to `hard_fault_capture()`, which
 *          populates `g_fault` for inspection in GDB (`print /x g_fault`).
 *
 *          Reference Documentation:
 *          - [PM0214] STM32 Cortex-M4 MCUs and MPUs Programming Manual
 *            - Section 2.3.7: Exception entry and return (`EXC_RETURN`)
 *            - Section 2.4:   Fault handling
 *            - Section 4.4:   System Control Block (SCB) fault registers
 */

#include <cstdint>

namespace {
    // ============================================================================
    // 1. Cortex-M4 System Control Block (SCB) Fault Registers [PM0214, Section 4.4]
    // ============================================================================

    /// @brief Configurable Fault Status Register (UFSR[31:16] | BFSR[15:8] | MMFSR[7:0]) [PM0214, 4.4.7]
    constexpr std::uint32_t SCB_CFSR_ADDRESS    = 0xE000'ED28U;
    /// @brief HardFault Status Register (e.g., FORCED bit 30, VECTTBL bit 1) [PM0214, 4.4.8]
    constexpr std::uint32_t SCB_HFSR_ADDRESS    = 0xE000'ED2CU;
    /// @brief MemManage Fault Address Register (valid when MMFSR.MMARVALID == 1) [PM0214, 4.4.9]
    constexpr std::uint32_t SCB_MMFAR_ADDRESS   = 0xE000'ED34U;
    /// @brief BusFault Address Register (valid when BFSR.BFARVALID == 1) [PM0214, 4.4.10]
    constexpr std::uint32_t SCB_BFAR_ADDRESS    = 0xE000'ED38U;

    // ============================================================================
    // 2. EXC_RETURN Bit Masks [PM0214, Section 2.3.7, Table 18]
    // ============================================================================

    /// @brief Bit 4: 0 = Extended FPU frame (26 words), 1 = Standard frame (8 words).
    constexpr std::uint32_t EXC_RETURN_FPU_MASK   = (1U << 4U);

    // ============================================================================
    // 3. Fault Snapshot Structure
    // ============================================================================

    /**
     * @brief Captured CPU, FPU, and SCB register state at the moment of HardFault.
     *
     * @details Inspect in GDB once halted inside `hard_fault_capture`:
     *          `print /x g_fault`
     */
    struct FaultReport {
        // Standard hardware-stacked core registers (frame words 0–7)
        std::uint32_t r0;           ///< Stacked R0               
        std::uint32_t r1;           ///< Stacked R1
        std::uint32_t r2;           ///< Stacked R2
        std::uint32_t r3;           ///< Stacked R3
        std::uint32_t r12;          ///< Stacked R12
        std::uint32_t lr;           ///< Stacked Link Register (caller return address)
        std::uint32_t pc;           ///< Stacked Program Counter (instruction that faulted)
        std::uint32_t psr;          ///< Stacked xPSR (Program Status Register)

        // Exception context & SCB fault diagnostics
        std::uint32_t exc_return;   ///< LR value on handler entry (EXC_RETURN magic value)
        std::uint32_t cfsr;         ///< Configurable Fault Status Register
        std::uint32_t hfsr;         ///< HardFault Status Register
        std::uint32_t mmfar;        ///< MemManage offending address (check CFSR.MMARVALID)
        std::uint32_t bfar;         ///< BusFault offending address (check CFSR.BFARVALID)

        // Extended FPU context (frame words 8–24; word 25 is 8-byte alignment padding)
        bool has_fpu_frame;         ///< True if EXC_RETURN[4] == 0 (FPU frame present)
        std::uint32_t s[16];        ///< Stacked caller-saved FPU registers S0–S15
        std::uint32_t fpscr;        ///< Floating-Point Status and Control Register
    };

    /// @brief Global fault report preserved for post-mortem debugger inspection.
    volatile FaultReport g_fault{};

} // namespace

/**
 * @brief Captures stacked registers and SCB fault status into `g_fault`, then halts.
 *
 * @param stack      Pointer to the exception stack frame (MSP or PSP).
 * @param exc_return Link Register (`LR`) value passed from `HardFault_Handler`.
 */
extern "C" void hard_fault_capture(const std::uint32_t* stack, std::uint32_t exc_return) {
    // 1. Capture standard 8-word exception stack frame [PM0214, Section 2.3.7]
    g_fault.r0          = stack[0];
    g_fault.r1          = stack[1];
    g_fault.r2          = stack[2];
    g_fault.r3          = stack[3];
    g_fault.r12         = stack[4];
    g_fault.lr          = stack[5];
    g_fault.pc          = stack[6];
    g_fault.psr         = stack[7];
    g_fault.exc_return  = exc_return;

    // 2. Capture extended FPU frame if active (words 8–24; word 25 is padding)
    g_fault.has_fpu_frame = ((exc_return & EXC_RETURN_FPU_MASK) == 0U);
    if(g_fault.has_fpu_frame) {
        for(std::uint32_t i = 0; i < 16U; ++i) {
            g_fault.s[i] = stack[8U + i];
        }
        g_fault.fpscr    = stack[24];
    }

    // 3. Read SCB fault status and address registers [PM0214, Section 4.4]
    g_fault.cfsr    = *reinterpret_cast<volatile std::uint32_t*>(SCB_CFSR_ADDRESS);
    g_fault.hfsr    = *reinterpret_cast<volatile std::uint32_t*>(SCB_HFSR_ADDRESS);
    g_fault.mmfar   = *reinterpret_cast<volatile std::uint32_t*>(SCB_MMFAR_ADDRESS);
    g_fault.bfar    = *reinterpret_cast<volatile std::uint32_t*>(SCB_BFAR_ADDRESS);

    // 4. Park the CPU so a debugger can halt and inspect `g_fault`
    while (true) {
        asm volatile("nop");
    }
}

/**
 * @brief HardFault vector entry point (naked assembly trampoline).
 *
 * @details Uses `naked` so the compiler does not emit a prologue that alters
 *          `MSP`/`PSP` or `LR` before we read them. Selects the active stack
 *          pointer using bit 2 of `EXC_RETURN`, passes `(stack, exc_return)`
 *          in `(r0, r1)`, and tail-branches to `hard_fault_capture`.
 */
extern "C" __attribute__((naked)) void HardFault_Handler() {
    asm volatile(
        "tst lr, #4             \n" // Test EXC_RETURN bit 2 (SPSEL)
        "ite eq                 \n" // If-Then-Else on Z flag
        "mrseq r0, msp          \n" // Bit 2 == 0: frame is on Main Stack (MSP) | mrs + eq
        "mrsne r0, psp          \n" // Bit 2 == 1: frame is on Process Stack (PSP) | mrs + ne
        "mov r1, lr             \n" // Pass EXC_RETURN as 2nd argument
        "b hard_fault_capture   \n" // Tail-branch to C++ capture routine
    );
}