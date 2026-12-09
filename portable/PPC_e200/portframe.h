/*
 * Context frame shared by port.c and portasm.S.
 *
 * Clang's -mcpu list decides the frame. Generic e200z3, e200z4, e200z6, and
 * e200z7 all define __SPE__ (and __VLE__ when -mvle is on), so they share the
 * SPE frame. e200z4251n3 and e200z4204n3 do not define __SPE__. NXP GCC does
 * not define __SPE__ for any e200 CPU; it does define __PPCE200Z3__,
 * __PPCE200Z6__, and __PPCE200Z7__, and those three use the SPE frame too.
 * GCC -mcpu=e200z4 is the MPC5744P build and stays on the 32-bit frame.
 *
 * r2 and r13 are the small-data bases. Their lower halves are not saved.
 * The SPE upper halves of r2 and r13 are reserved by the EABI and are not
 * saved either.
 */
#ifndef PORTFRAME_H
#define PORTFRAME_H

#if defined( __SPE__ ) || defined( __PPCE200Z3__ ) || defined( __PPCE200Z6__ ) || defined( __PPCE200Z7__ )
    #define portE200_SAVE_SPE_UPPER    1
#else
    #define portE200_SAVE_SPE_UPPER    0
#endif

#if ( portE200_SAVE_SPE_UPPER == 1 )
    #define portE200_SAVE_SPEFSCR    1
#elif defined( configE200_SAVE_SPEFSCR )
    #define portE200_SAVE_SPEFSCR    configE200_SAVE_SPEFSCR
#else
    #define portE200_SAVE_SPEFSCR    0
#endif

/*
 * 32-bit frame, 0xA0 bytes. Word 9 is r3. Word 37 is SPEFSCR.
 *   0x00 back chain, 0x04 LR slot, 0x08 SRR0, SRR1
 *   0x10 CR, LR, CTR, XER
 *   0x20 r0, r3..r12
 *   0x4C r14..r31
 *   0x94 SPEFSCR
 *
 * SPE frame, 0x110 bytes. evstdd stores a big-endian doubleword, upper
 * half at the lower address. r3's doubleword is at 0x20, so its lower
 * half is still word 9. The other saved GPRs are doublewords at 0x28:
 * r0, r4..r12, r14..r31. SPEFSCR is the word at 0x108.
 */
#if ( portE200_SAVE_SPE_UPPER == 1 )
    #define portCTX_BYTES          0x110
    #define portCTX_SPEFSCR_BYTE   0x108
    /* evstdd address of r3. Big endian: upper half here, lower half at +4. */
    #define portCTX_R3_BYTE        0x20
    #define portCTX_SPE_BASE       0x28
    #define portCTX_R3             ( ( portCTX_R3_BYTE / 4 ) + 1 )
#else
    #define portCTX_BYTES          0xA0
    #define portCTX_SPEFSCR_BYTE   0x94
    #define portCTX_R3_BYTE        0x24
    #define portCTX_R3             ( portCTX_R3_BYTE / 4 )
#endif

#define portCTX_WORDS            ( portCTX_BYTES / 4 )
#define portCTX_BACKCHAIN        0
#define portCTX_SRR0             2
#define portCTX_SRR1             3
#define portCTX_LR               5
#define portCTX_SPEFSCR          ( portCTX_SPEFSCR_BYTE / 4 )

#endif /* PORTFRAME_H */
