// Force-included (-include) into every build of the library under mayhem/: turns r8b's own
// R8BASSERT precondition checks (compiled out by default) into aborts, so a violated
// internal invariant is a reported crash rather than silent UB.
#ifndef MAYHEM_R8B_ASSERT_H
#define MAYHEM_R8B_ASSERT_H
#include <cstdlib>
#define R8BASSERT( e ) ((e) ? (void) 0 : std :: abort())
#endif
