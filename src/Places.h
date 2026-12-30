/* Where things are on the panel: written by tools/design/assets.py from the scene, do not edit */
#pragma once
namespace places {
struct At { float x, y; };
constexpr At KNOB[16] = { { 100.0f, 728.0f }, { 246.0f, 728.0f }, { 392.0f, 728.0f }, { 538.0f, 728.0f }, { 684.0f, 728.0f }, { 830.0f, 728.0f }, { 976.0f, 728.0f }, { 1122.0f, 728.0f }, { 100.0f, 878.0f }, { 246.0f, 878.0f }, { 392.0f, 878.0f }, { 538.0f, 878.0f }, { 684.0f, 878.0f }, { 830.0f, 878.0f }, { 976.0f, 878.0f }, { 1122.0f, 878.0f } };      /* the middle of the ring */
constexpr At SKIRT[16] = { { 97.3f, 725.8f }, { 243.9f, 725.8f }, { 390.5f, 725.8f }, { 537.1f, 725.8f }, { 683.7f, 725.8f }, { 830.3f, 725.8f }, { 976.9f, 725.8f }, { 1123.5f, 725.8f }, { 97.3f, 876.4f }, { 243.9f, 876.4f }, { 390.5f, 876.4f }, { 537.1f, 876.4f }, { 683.7f, 876.4f }, { 830.3f, 876.4f }, { 976.9f, 876.4f }, { 1123.6f, 876.4f } };      /* the middle of the skirt: around it the pointer turns */
constexpr At GKNOB[3] = { { 300.0f, 390.9f }, { 247.1f, 470.1f }, { 186.3f, 528.9f } }, GCAP[3] = { { 296.1f, 383.3f }, { 242.7f, 463.2f }, { 181.4f, 522.4f } };      /* on the guitar: the skirt, the cap */
constexpr At BLOCK[12] = { { 76.8f, 613.0f }, { 199.2f, 613.0f }, { 321.6f, 613.0f }, { 444.0f, 613.0f }, { 566.4f, 613.0f }, { 688.8f, 613.0f }, { 811.2f, 613.0f }, { 933.6f, 613.0f }, { 1056.0f, 613.0f }, { 1178.4f, 613.0f }, { 1300.8f, 613.0f }, { 1423.2f, 613.0f } }; constexpr At FRAME[5] = { { 791.0f, 499.0f }, { 910.0f, 499.0f }, { 1029.0f, 499.0f }, { 1148.0f, 499.0f }, { 1267.0f, 499.0f } }; constexpr At MINI[2] = { { 785.0f, 662.0f }, { 1167.0f, 662.0f } }; constexpr float STEP0 = 806.0f, STEPX = 21, STEPY = 449.0f;
constexpr float FADX = 30.0f, FADTOP = 833.0f, FADLOW = 911.0f, FCAPX = 14.50f, FCAPY = 862.00f, FCAPW = 27.00f, FCAPH = 17.50f;      /* the fader: where its coil stands; its cap in the middle of the way */
}
