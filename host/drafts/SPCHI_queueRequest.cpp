extern int D_004A4848;              // busy: a request may not queue another
extern int SPCHI_lastPostTime;
extern short SPCHI_lastPostSeq;

// Queues a request: 1, or 0 if there is no such event, no room, or its chance (SPCHEVENT::mode, percent) did not come. An
// event of flag 0x20 goes on with the channel's latest request instead: the two are said together.
int SPCHI_queueRequest(SPCHARGS *args) {
    SPCHKEY key;
    SPCHEVENT *event;
    SPCHREQUEST *request;
    int channel;
    int continues;
    int latest = -1;
    int last = -1;
    int priority;
    int idx;
    int time;
    int i;
    int ret = 0;

    if (D_004A4848 != 0) {
        goto out;
    }
    D_004A4848 = 1;
    key = args->key;
    event = SPCHI_findBankEntry(&key);
    if (event == 0 || !SPCHI_getBankRegKey(&key, &channel)) {
        goto out;
    }
    continues = (event->flags >> 5) & 1;
    if (continues) {
        latest = SPCHI_requestState.latest[channel];
        last = SPCHI_requestState.head[channel];
        if ((unsigned int)latest >= kSPCH_MAXREQUESTS || (unsigned int)last >= kSPCH_MAXREQUESTS) {
            goto out;
        }
        priority = SPCHI_requestState.requests[latest].event->priority;
    } else {
        if (event->mode < SPCHI_random(100, -1)) {
            goto out;
        }
        priority = event->priority;
    }
    idx = SPCHI_allocRequest(priority, channel, continues);
    if (idx < 0) {
        if (continues) {
            SPCHI_freeRequest(latest);
        }
        goto out;
    }
    time = SPCHI_getClock();
    if (time == SPCHI_lastPostTime) {
        SPCHI_lastPostSeq++;
    } else {
        SPCHI_lastPostSeq = 0;
    }
    SPCHI_lastPostTime = time;
    request = &SPCHI_requestState.requests[idx];
    request->event = event;
    request->channel = channel;
    request->seq = SPCHI_lastPostSeq;
    request->time = time;
    request->next = -1;
    request->continuation = continues;
    if (continues) {
        SPCHI_requestState.requests[last].next = idx;
    }
    for (i = 0; i < kSPCH_MAXARGS; i++) {
        request->args.words[i] = args->words[i];
    }
    if (!continues) {
        SPCHI_requestState.queued[channel]++;
    }
    request->active = 1;
    SPCHI_requestState.head[channel] = idx;
    if (!continues) {
        SPCHI_requestState.latest[channel] = idx;
    }
    ret = 1;
out:
    D_004A4848 = 0;
    return ret;
}
