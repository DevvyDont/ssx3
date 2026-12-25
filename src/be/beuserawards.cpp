#include "common.h"
#include "be/beintnewrace.h"
#include "sound/ssxaudio.h"
#include "be/beuserawards.h"
#include "be/berewarddb.h"
#include "be/beintmission.h"
#include "be/beintscore.h"
#include "be/belibrary.h"
#include "fe/ovstatehud.h"

#ifdef SKIP_ASM
extern "C" void clear__13cBEUserAwards(cBEUserAwards* self);
extern "C" void setAward__13cBEUserAwardsiii(cBEUserAwards* self, int row, int col, int value);
#endif

//100%
INCLUDE_ASM("be/beuserawards", __13cBEUserAwards);
#ifdef SKIP_ASM
/**
 * Constructs the awards log: points its per-kind bit sets into its own storage, then clears it.
 *
 * The pointers at +0x174 for kinds 0, 2, 3, 4, 5, 7 and 8 get areas inside the object (+0x146 to +0x170);
 * kinds 1, 6 and 9 stay 0.
 */
cBEUserAwards::cBEUserAwards()
{
    for (int i = 0; i < 10; i++)
        mpAwardBits[i] = 0;
    mpAwardBits[0] = (unsigned char*)(&mAwards.bTrophies[0]);
    mpAwardBits[2] = (unsigned char*)(&mAwards.bPeakPasses[0]);
    mpAwardBits[3] = (unsigned char*)(&mAwards.bPosters[0]);
    mpAwardBits[4] = (unsigned char*)(&mAwards.bTradingCards[0]);
    mpAwardBits[5] = (unsigned char*)(&mAwards.bConceptArts[0]);
    mpAwardBits[7] = (unsigned char*)(&mAwards.bToys[0]);
    mpAwardBits[8] = (unsigned char*)(&mAwards.bCheatChars[0]);
    clear();
}
#endif

//100%
INCLUDE_ASM("be/beuserawards", clear__13cBEUserAwards);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int c, int n);

/**
 * Clears the awards log: zeroes its first 0x174 bytes and sets the short at +0x4 to -1.
 */
void cBEUserAwards::clear()
{
    MEM_fill(this, 0, 372);
    mAwards.iCharBoltID = -1;
}
#endif

//100%
INCLUDE_ASM("be/beuserawards", coutBits__13cBEUserAwardsiPUc);
#ifdef SKIP_ASM
/**
 * Counts the set bits among the first @p n bits of a bit array (least significant bit of each byte first).
 *
 * Nothing calls it.
 *
 * @param n  number of bits to look at (On Tour nMaxBits)
 * @param bits  the bit array (On Tour pBitsArray)
 * @return the number of set bits
 */
int cBEUserAwards::coutBits(int n, unsigned char* bits)
{
    int i = 0;
    int bi = 0;
    int count = 0;
    while (i < n) {
        unsigned char bitByte = bits[bi];
        int j;
        bi++;
        for (j = 0; j < 8 && i < n; j++) {
            count += (bitByte >> j) & 1;
            i++;
        }
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("be/beuserawards", setBit__C13cBEUserAwardsiPUc);
#ifdef SKIP_ASM
/**
 * Sets bit @p bit of a bit array (byte bit / 8, bit bit % 8).
 *
 * cBEUserAwards::setAward uses it on the awards log's per-type bits.
 *
 * @param bit  bit index (On Tour bitIndex)
 * @param bits  the bit array (On Tour pBitsArray)
 */
void cBEUserAwards::setBit(int bit, unsigned char* bits) const
{
    int shift = bit % 8;
    bits[(unsigned int)bit / 8] |= 1 << shift;
}
#endif

//100%
INCLUDE_ASM("be/beuserawards", isBitSet__C13cBEUserAwardsiPCUc);
#ifdef SKIP_ASM
/**
 * Returns bit @p bit of a bit array (byte bit / 8, bit bit % 8).
 *
 * Nothing calls it.
 *
 * @param bit  bit index (On Tour bitIndex)
 * @param bits  the bit array (On Tour pBitsArray)
 * @return 1 when set, else 0
 */
int cBEUserAwards::isBitSet(int bit, const unsigned char* bits) const
{
    int shift = bit % 8;
    return (bits[(unsigned int)bit / 8] >> shift) & 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("be/beuserawards", setAward__13cBEUserAwardsiii);
#ifdef SKIP_ASM
/**
 * Records one reward in the user-awards log under an award category.
 *
 * Columns 0-7 (reward types) set bit @p value in the type's bits (mpAwardBits[col], cBEUserAwards::setBit) and count it
 * in iNumAwards[row][col]. Column kRewardCheatChar (8) stores @p value as iNumAwards[row][8] (a cheat character's id);
 * column kRewardBolt (9) sets iNumAwards[row][9] to 1 and iCharBoltID to @p value (an item id).
 * cBERewardInterface_awardUser and cBERewardInterface::awardUserPeakPass call it on cBELibrary::userAwards.
 *
 * @param row  the award category (On Tour awardCategory)
 * @param col  the reward type (tRewardType; On Tour rewardType)
 * @param value  the reward index or id (On Tour index)
 */
void cBEUserAwards::setAward(int row, int col, int value)
{
    switch (col)
    {
    case kRewardTrophy:
    case kRewardMedal:
    case kRewardPeakPass:
    case kRewardPoster:
    case kRewardCard:
    case kRewardArt:
    case kRewardVideo:
    case kRewardToy:
        setBit(value, mpAwardBits[col]);
        mAwards.iNumAwards[row][col]++;
        break;
    case kRewardCheatChar:
        mAwards.iNumAwards[row][kRewardCheatChar] = value;
        break;
    case kRewardBolt:
        mAwards.iNumAwards[row][kRewardBolt] = 1;
        mAwards.iCharBoltID = value;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("be/beuserawards", getTotalNumAwards__C13cBEUserAwards);
#ifdef SKIP_ASM
/**
 * Counts all awards recorded in a user-awards table.
 *
 * Sums the 32 x 10 signed bytes of iNumAwards.
 *
 * @return the total award count
 */
int cBEUserAwards::getTotalNumAwards() const
{
    int sum = 0;
    for (int i = 0; i < 32; i++)
    {
        for (int j = 0; j < 10; j++)
        {
            sum += mAwards.iNumAwards[i][j];
        }
    }
    return sum;
}
#endif

//100%
INCLUDE_ASM("be/beuserawards", getNumAwards__C13cBEUserAwardsii);
#ifdef SKIP_ASM
/**
 * Returns one count of the user-awards log: iNumAwards[@p row][@p column], the signed byte for award category
 * @p row and reward type @p column.
 *
 * @param row  the award category (On Tour awardCategory)
 * @param column  the reward type (On Tour rewardType)
 * @return the count
 */
signed char cBEUserAwards::getNumAwards(int row, int column) const
{
    return mAwards.iNumAwards[row][column];
}
#endif

//100%
INCLUDE_ASM("be/beuserawards", getAwardBits__C13cBEUserAwardsi);
#ifdef SKIP_ASM
/**
 * Returns the user-awards log's bit array for one reward type: mBits[@p i] at +0x174 (On Tour mpAwardBits).
 *
 * @param i  the reward type (On Tour rewardType)
 * @return the bit array, or null for types without one
 */
const unsigned char* cBEUserAwards::getAwardBits(int i) const
{
    return mpAwardBits[i];
}
#endif
