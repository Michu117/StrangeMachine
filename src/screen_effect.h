// The effect over the whole screen: contrast, blur at the rim, sharpening.

#pragma once

namespace condemned {

// Tells whether the game smooths edges. Its last fight sharpens the picture so much that hard edges
// turn the rim of the screen white. Smooth ones do not, so without them the effect gets a lower gain.
void SetSmoothEdges(bool smooth);

}  // namespace condemned
