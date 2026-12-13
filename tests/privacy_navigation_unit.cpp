#include <cassert>
#include "privacy_navigation.h"

int main() {
    using Action = PrivacyNavigationAction;

    assert(ResolvePrivacyNavigation(false, false, false) == Action::None);
    assert(ResolvePrivacyNavigation(false, true, false) == Action::EnterEditMode);
    assert(ResolvePrivacyNavigation(false, false, true) == Action::ReturnToExit);

    assert(ResolvePrivacyNavigation(true, false, false) == Action::None);
    assert(ResolvePrivacyNavigation(true, true, false) == Action::ToggleSelectedField);
    assert(ResolvePrivacyNavigation(true, false, true) == Action::LeaveEditMode);

    // B has priority when both buttons are reported in the same input scan.
    assert(ResolvePrivacyNavigation(false, true, true) == Action::ReturnToExit);
    assert(ResolvePrivacyNavigation(true, true, true) == Action::LeaveEditMode);
    return 0;
}
