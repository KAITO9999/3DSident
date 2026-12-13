#pragma once

enum class PrivacyNavigationAction {
    None,
    EnterEditMode,
    LeaveEditMode,
    ToggleSelectedField,
    ReturnToExit
};

inline PrivacyNavigationAction ResolvePrivacyNavigation(
    bool editing, bool pressedA, bool pressedB) {
    if (pressedB) {
        return editing ? PrivacyNavigationAction::LeaveEditMode
                       : PrivacyNavigationAction::ReturnToExit;
    }
    if (pressedA) {
        return editing ? PrivacyNavigationAction::ToggleSelectedField
                       : PrivacyNavigationAction::EnterEditMode;
    }
    return PrivacyNavigationAction::None;
}
