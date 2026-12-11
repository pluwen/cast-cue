// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

namespace castcue {

/** Commands the show keyboard shortcuts map to. Pure table lookup, no GUI
    types, so the mapping is testable headlessly. */
enum class ShowCommand {
    none,
    go,     // space: fire the armed cue
    stop,   // escape: fade the standby cue
    panic,  // P: fade everything immediately
    standby // 1-9: arm the cue at the given index
};

/** Result of resolving a key press against the shortcut table. */
struct ResolvedShortcut {
    ShowCommand command = ShowCommand::none;
    /** Zero-based cue index for ShowCommand::standby; -1 otherwise. */
    int standbyIndex = -1;
};

/** The show-mode keyboard shortcut table:

    | key     | action                          |
    |---------|---------------------------------|
    | Space   | GO                              |
    | Escape  | stop the armed cue              |
    | 1 - 9   | arm cue N                       |
    | P       | panic                           |

    Modifier keys disable every shortcut so the OS and app accelerations
    (Cmd+Q, Cmd+S, ...) keep working untouched. */
class ShortcutController {
public:
    static ResolvedShortcut resolve(int keyCode, bool modifierDown) {
        ResolvedShortcut result;
        if (modifierDown)
            return result;

        switch (keyCode) {
        case ' ': // space
            result.command = ShowCommand::go;
            return result;
        case 27: // escape
            result.command = ShowCommand::stop;
            return result;
        case 'P':
        case 'p':
            result.command = ShowCommand::panic;
            return result;
        default:
            break;
        }

        if (keyCode >= '1' && keyCode <= '9') {
            result.command = ShowCommand::standby;
            result.standbyIndex = keyCode - '1';
        }
        return result;
    }
};
} // namespace castcue
