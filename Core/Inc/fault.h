/*
 * fault.h
 *
 * Project-wide policy for "this must never happen".
 *
 * ASSERT is for programmer errors: wrong constants, invalid arguments,
 * impossible hardware configurations. Such errors cannot be handled at
 * runtime in a meaningful way, so the firmware stops at the exact place
 * where it happened: the debugger halts on a breakpoint, and the failed
 * location is kept in variables you can inspect.
 *
 * ASSERT stays enabled in all build configurations. Never put an
 * expression with side effects inside it:
 *     uint32_t err = Init();  ASSERT(err == 0U);    // good
 *     ASSERT(Init() == 0U);                         // bad
 */

#ifndef FAULT_H_
#define FAULT_H_

#define ASSERT(condition)                           \
    do {                                            \
        if (!(condition)) {                         \
            Fault_AssertFailed(__FILE__, __LINE__); \
        }                                           \
    } while (0)

__attribute__((noreturn))
void Fault_AssertFailed(const char *file, int line);

#endif /* FAULT_H_ */
