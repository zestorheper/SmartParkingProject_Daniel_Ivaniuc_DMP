#include "AdminKeypad.h"

AdminKeypad::AdminKeypad()
    : keys{
        {'1', '2', '3', 'A'},
        {'4', '5', '6', 'B'},
        {'7', '8', '9', 'C'},
        {'*', '0', '#', 'D'}
      },

      rowPins{
        KEYPAD_ROW_PINS[0],
        KEYPAD_ROW_PINS[1],
        KEYPAD_ROW_PINS[2],
        KEYPAD_ROW_PINS[3]
      },

      columnPins{
        KEYPAD_COLUMN_PINS[0],
        KEYPAD_COLUMN_PINS[1],
        KEYPAD_COLUMN_PINS[2],
        KEYPAD_COLUMN_PINS[3]
      },

      keypad(
        makeKeymap(keys),
        rowPins,
        columnPins,
        KEYPAD_ROWS,
        KEYPAD_COLUMNS
      )
{
}

char AdminKeypad::getKey() {

    return keypad.getKey();
}