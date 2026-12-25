#ifndef MAIN_SSXAPPDTOR_H
#define MAIN_SSXAPPDTOR_H

// main/all_in_one_main.cpp: its functions and data outside a class.

extern int cPauseState_Flags;

inline bool isPaused(unsigned int flag)
{
    return (cPauseState_Flags & flag) != 0;
}

extern "C" void set__11cPauseState11tPauseState(int id);

#endif // MAIN_SSXAPPDTOR_H
