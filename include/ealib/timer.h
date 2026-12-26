#ifndef EALIB_TIMER_H
#define EALIB_TIMER_H

// EA's library code around timer.

#ifdef __cplusplus
extern "C" {
#endif
extern int lastTick;
extern int TIMER_deadline;
extern int TIMER_lastElapsedTick;
extern int TIMERhz __attribute__((section(".bss")));  // library ticks a second (not in the game's small data)
extern volatile int TIMER_ticks;            // of tmrint; TIMER_reset clears it
extern volatile int libticks;               // the same, never cleared
extern int TIMER_hblankRate;                // a second
extern int hTimerId;
extern int bInTimerSubroutine;              // in the interrupt: only the kernel's i calls are allowed
extern unsigned short TIMER_comparePeriod;
extern void (*tmrsub[8])(void);             // called every tick, in the interrupt

int TIMER_getfrequency(void);
int TIMER_gettick(void);
int TIMER_init(int hz);
int tmrint(int cause);
int TIMER_testtimeout(void);
void TIMER_restore(void);
void TIMER_setHblankRate(int videoMode);
void TIMER_waitticks(int ticks);
#ifdef __cplusplus
}
#endif

#endif // EALIB_TIMER_H
