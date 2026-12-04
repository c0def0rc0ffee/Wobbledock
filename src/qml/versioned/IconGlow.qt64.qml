/**
 * <summary>
 * The glow round an icon under the pointer, for Qt 6.4: the picture with a
 * soft halo in the dock's blue, drawn with Qt5Compat's Glow because
 * MultiEffect does not exist before Qt 6.5.
 * </summary>
 * <remarks>
 * PLAN.md section 25.11 items 1 and 11. Looks a little different from the
 * Qt 6.5 version: no brightening of the picture itself, and the halo's
 * softness is Glow's own. Needs the qml6-module-qt5compat-graphicaleffects
 * package. The caller sets source to the picture to glow round, as it does
 * for the other version.
 * </remarks>
 */
import QtQuick
import Qt5Compat.GraphicalEffects

Glow {
    color: "#3daee9"
    radius: 12
    samples: 25
    spread: 0.25
    transparentBorder: true
}
