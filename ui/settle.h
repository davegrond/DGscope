#pragma once

// A verdict that changes too easily must not make a label flicker. The first
// one after enabling (shown == unknown) is taken at once, so a fresh link is
// never blank; after that a new verdict has to arrive twice in a row before it
// replaces the shown one.
//
// State is an enum with an "unknown" member. candidate and frames hold the
// settling state of one channel.
template <typename State>
State settle(const State &shown, const State &next, State &candidate, int &frames,
             State unknown)
{
    if (next == shown) {
        candidate = unknown;
        frames = 0;
    } else if (shown == unknown) {
        candidate = unknown;
        frames = 0;
        return next;
    } else if (next == candidate) {
        if (++frames >= 2) {
            candidate = unknown;
            frames = 0;
            return next;
        }
    } else {
        candidate = next;
        frames = 1;
    }
    return shown;
}
