#ifndef _COMMON_H
#define _COMMON_H

static const char waypoints[6] = { 'r', 'o', 'y', 'g', 'b', 'v' };
static int pos = 0;
char nextwp() {
    return waypoints[++pos % sizeof(waypoints)];
}

#endif // _COMMON_H
