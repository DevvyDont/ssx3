// pc/testctl.h: a running client's live test control (round K15; pc/testctl.cpp). Host build only.
#ifndef PC_TESTCTL_H
#define PC_TESTCTL_H

#ifdef __cplusplus
extern "C" {
#endif

/** Each frame's end (host/plat/cheats.cpp PlatCheatsFrame, the game thread): SSX3_TEST_CTL's commands, the presses. */
void PcTestCtlFrame(void);

/** pc/net/netgame.cpp: 1 while a test's press holds the pad, so the device pad is sampled, not a script or the
 *  autopilot. */
int PcTestCtlPadHeld(void);

/** pc/net/netgame.cpp: the pad a test holds ("pad K=V ...") into @p v (@p n values). @return 1 while it holds one */
int PcTestCtlPad(float* v, int n);

/** pc/net/netgame.cpp: 0 while the test control switched the development autopilot off ("auto 0"). */
int PcTestCtlAutopilot(void);

/** pc/hub/hub.cpp: @p steps (SSX3_HUB_TEST's, comma-separated) after the steps still waiting. */
void PcHubTestSteps(const char* steps);

/** pc/hub/hubctm.cpp: the front end's state stack, in the log. */
void PcHubTestStates(void);

#ifdef __cplusplus
}
#endif

#endif /* PC_TESTCTL_H */
