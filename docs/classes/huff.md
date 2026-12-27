# HUFF (include/util/huff.h): where the names and the types come from

EA's Huffman packer with run lengths ("Huffman RLE" in its own words, HUFF_about), for the replays. SSX 3 asks for it by
name; EA's name for the version is 1.03.

**Sources.** The functions, their signatures and the members of HuffEncodeContext and HUFFMemStruct are On Tour's
(util/all_in_one_util.cpp, its debug data). HUFF_decompress and HUFF_analysis are adapted from Electronic Arts' own
release under the GPL, whose notices they carry. The constants kHuffPlain, kHuffDelta, kHuffDoubleDelta and kHuffTwoSizes
are named here, after what HUFF_decompress does with each type.

- *[R]* HUFF_encode asks for 0x20000000 as the class of memory, with the name "HuffEncodeContext".
- HUFF_is also knows the types with a second length; HUFF_encode writes them only where the length differs from the one
  before the difference passes, which can't happen in the game.
- HUFF_about, HUFF_is and HUFF_size have no callers in the game.
