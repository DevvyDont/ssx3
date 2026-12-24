#ifndef MAIN_SSXAPPDTOR_H
#define MAIN_SSXAPPDTOR_H

// main/all_in_one_main.cpp: its functions and data outside a class.

extern int cPauseState_Flags;

inline bool isPaused(unsigned int flag)
{
    return (cPauseState_Flags & flag) != 0;
}

extern "C" void cPauseState_set(int id);

#endif // MAIN_SSXAPPDTOR_H
