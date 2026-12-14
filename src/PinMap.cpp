#include "PinMap.h"

namespace pinmap {

const ilumina::OutputPin kRelayPins[kRelayCount] = {
    {13, true},  // canal 1
    {14, true},  // canal 2
    {17, true},  // canal 3
    {18, true},  // canal 4
    {19, true},  // canal 5
    {21, true},  // canal 6
    {22, true},  // canal 7
    {23, true},  // canal 8
};

}  // namespace pinmap
