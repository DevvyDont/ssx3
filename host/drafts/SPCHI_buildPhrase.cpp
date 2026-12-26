// Finds something to say for a request and puts it in the play list: an event's variants are tried in a drawn order until
// one has rows that fit. 1: found, -1: the event has no variants.
int SPCHI_buildPhrase(SPCHARGS *args) {
    unsigned char order[112];
    SPCHSELECTIONSET set;
    SPCHKEY key;
    unsigned char unknownTags = 0;
    int channel;
    SPCHEVENT *event;
    SPCHPHRASE *phrase;
    unsigned char *variantData;     // kSPCHEVENT_VARIANTDATA
    unsigned int tests;
    int hasVariantData;
    int mode;
    int maxPercent = 0;
    int heldTags;
    int counts = 0;                 // a bit for each argument that counts, by tests; bit 0: the first
    int fits;
    int variant;
    int n;
    int i;
    int result = 0;

    key = args->key;
    event = SPCHI_findBankEntry(&key);
    if (event == 0 || !SPCHI_getBankRegKey(&key, &channel)) {
        return 0;
    }
    if (event->id == SPCHI_channelLines[channel].line.entryId && event->maxRepeat > 0
        && SPCHI_channelLines[channel].repeatCount >= event->maxRepeat) {
        return 0;
    }
    mode = SPCHI_channelModes[channel];
    if (!(event->flags & kSPCHEVENT_HELD) && mode == 1) {
        mode = 0;
    }
    if (mode != 0) {
        maxPercent = SPCHI_getBankLengthLimit(&key);
    }
    heldTags = SPCHI_askTagConditions(&key, event, args->words, &unknownTags);
    SPCHI_orderOptionsByWeight(event, order);
    n = event->variantCount;
    if (n <= 0) {
        return -1;
    }
    hasVariantData = (event->flags & kSPCHEVENT_VARIANTDATA) != 0;
    variantData = (unsigned char *)event + (((n * 2 + 3) & 0x3FC) + 0xC)
                  + ((SPCH_TAG_COUNT(event->counts) * 3 + 3) & ~3)
                  + ((SPCH_CONSTRAINT_COUNT(event->counts) * 3 + 3) & ~3);
    if (hasVariantData) {
        tests = *(unsigned int *)variantData;
        for (i = 0; i < 16; i++) {
            int test = (tests >> (i * 2)) & 3;
            int arg = args->words[i + 1];
            if ((test == 1 && arg != 0) || (test == 2 && arg != -1)) {
                counts |= 1 << i;
            }
        }
    }
    for (i = 0; i < n && result == 0; i++) {
        variant = order[i];
        if (variant >= n) {
            break;
        }
        phrase = (SPCHPHRASE *)((unsigned char *)event + event->variantOffsets[variant] * 4);
        if (SPCHI_random(100, -1) >= phrase->chance || !SPCHI_checkConstraints(event, phrase, args->words)) {
            continue;
        }
        fits = !hasVariantData || ((unsigned short *)(variantData + 4))[variant] == counts;
        if (!fits) {
            continue;
        }
        set.numRows = 0;
        set.numSlots = 0;
        for (variant = 0; variant < kSPCH_MAXSLOTS; variant++) {
            set.slots[variant].done = 0;
        }
        variant = order[i];
        if (SPCHI_buildCandidates(&set, phrase, (SPCHARG *)args, heldTags, unknownTags, mode) > 0) {
            result = SPCHI_chooseRows(&key, &set, phrase, mode, maxPercent);
            if (result != 0) {
                SPCHI_appendPhrase(&set, channel, event, phrase, variant, args->words);
            }
        }
    }
    return result;
}
