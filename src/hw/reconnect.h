#pragma once

// Bluepad32 4.1 ignores a paired controller that calls back without saying it
// is a gamepad. This recognizes it by its saved pairing instead.
// Call once, after BP32.setup().
void reconnectBegin();
