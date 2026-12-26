// The beat of a node to start on, as the section it is in asks for: on the leader's next beat, behind its node, or at once.
unsigned int PATHI_pickStartBeat(PATHNODE *node, PATHVOICE *leader, PATHSEGMENT *timing) {
    PATHNODE *head = PATHI_NODE(PATHI_selectedPlayer, PATHNODE_HEAD(node));
    unsigned int sync = head->link & kPATHNODE_SYNCBITS;
    unsigned int beat;
    int leaderBeat;

    if (leader == 0 || leader->head == 0) {
        return sync == 0;
    }
    leaderBeat = PATHI_getVoiceSegment(leader, timing);
    if (sync == kPATHSYNC_NODE) {
        return PATHNODE_BEATS(node) - (unsigned int)timing->tonode / (unsigned int)timing->beatlength + 1;
    }
    if (sync == kPATHSYNC_BEAT) {
        beat = (unsigned int)(leaderBeat + 1) % timing->barbeats + 1;
        return beat == 0 ? timing->barbeats : beat;
    }
    return sync == kPATHSYNC_NOW;
}
