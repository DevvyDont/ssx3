#ifndef EALIB_TIMER_H
#define EALIB_TIMER_H

// EA's library code around timer.

#ifdef __cplusplus
extern "C" {
#endif
extern int lastTick[];
extern int TIMER_deadline[];
extern int TIMER_lastElapsedTick[];
extern int TIMERhz[4];
extern unsigned short TIMER_comparePeriod;
extern void (*tmrsub[8])(void);

int TIMER_getfrequency(void);
int TIMER_gettick(void);
int TIMER_init(int hz);
int TIMER_testtimeout(void);
void TIMER_restore(void);
void TIMER_setHblankRate(int videoMode);
void TIMER_waitticks(int ticks);
#ifdef __cplusplus
}
#endif

#endif // EALIB_TIMER_H
