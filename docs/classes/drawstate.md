# sDrawState and its enums (include/render/graphicsman.h): where the names and the values come from

The draw state is four words of packed GS / VU1 state and two texture ids. cGraphicsMan keeps a current one, which its
inline accessors (SetDrawLayer, SetBlendMode, SetPixelTest, SetTexture and so on) change.

**Sources.** *[O]* SSX On Tour's debug data: the enums eGMDrawLayer, eGMBlendMode, eGMDepthTestMode, eGMAlphaTestMode,
eGMAlphaSort and eGMClampMode, and the accessors' names and parameters. On Tour is a later game, so the values were checked
against retail:

- **eGMBlendMode** is On Tour's as it is. gsPacket_addAlpha (called from src/render/bxps2deferman.cpp) turns each value into
  a GS ALPHA register, and the registers do what the names say.
- **eGMDrawLayer** is On Tour's less six layers that retail does not have: the five TRACK_* ones after TRACK, and
  SCREENTINT. What fixes it: the field has five bits, so 32 layers (On Tour: 38); the 2D pages add 9 to a widget's own
  layer, so OVERLAY0 is 9 (On Tour: 15). The names below 9 follow from that count, in On Tour's order.
- **the depth test's, the alpha test's, the sort's and the clamp's** values are On Tour's, taken as they are.

## The fields

| Word | Bits | Accessor |
|---|---|---|
| 0 | 2 a context, from 2 | `clampMode` |
| 1 | 0-1 | `alphaSort` |
| 1 | 5 a context, from 2 | `blendMode` |
| 1 | 12-19 | `alphaTestRef` |
| 1 | 20-21 | `alphaTestMode` |
| 1 | 23-24 | `depthTestMode` |
| 2 | 5-9 | `drawLayer` |
| 2 | 10-28 | `alphaSortKey` |

`setField` (our name) shifts its own copy of the mask. Retail's instructions show that order in every accessor, and
`mask << shift` written out twice does not give them.
