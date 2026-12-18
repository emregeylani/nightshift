#pragma once

// The last combo-box entry represents all enumerated displays.
static int selected_display(int selection, int index, int total) {
    return index >= 0 && index < total && (selection == total || selection == index);
}
