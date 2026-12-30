// Offline tests share the exact rendering and hotspot code used by FrogSession.
// No WindowServer connection, cursor registration or mouse events are needed.
#define UNIT_TEST 1
#include "../Sources/Session.c"

static bool validImage(CGImageRef image, size_t side) {
    if (!image || CGImageGetWidth(image) != side || CGImageGetHeight(image) != side)
        return false;
    CFDataRef bitmap = pixels(image);
    if (!bitmap) return false;
    const UInt8 *bytes = CFDataGetBytePtr(bitmap);
    bool visible = false, transparent = false;
    for (size_t i = 3; i < side * side * 4; i += 4) {
        if (bytes[i] > 128) visible = true;
        if (bytes[i] == 0) transparent = true;
    }
    CFRelease(bitmap);
    return visible && transparent;
}

static bool check(const char *dir, const char *imports, int role, Assignment a) {
    Cursor out = {0};
    size_t side = a.points;
    bool ok = makeArtwork(dir, imports, role, a, &out)
        && out.frames == 1 && CFArrayGetCount(out.images) == 2
        && out.size.width == side && out.size.height == side
        && out.hot.x >= 0 && out.hot.x < side && out.hot.y >= 0 && out.hot.y < side;
    if (a.pose == Imported)
        ok = ok && out.hot.x == 22 && out.hot.y == 9;
    for (int scale = 1; ok && scale <= 2; scale++) {
        CGImageRef image = (CGImageRef)CFArrayGetValueAtIndex(out.images, scale - 1);
        ok = validImage(image, side * scale);
    }
    discard(&out);
    if (!ok) fprintf(stderr, "Invalid artwork %d in role %d at %zu pt\n", a.pose, role, side);
    return ok;
}

int main(int argc, char **argv) {
    if (argc != 3) return 2;
    if (readPose(-1) != -1 || readPose(Imported+1) != -1) return 3;
    for (int profile = 0; profile < ProfileCount; profile++) {
        CursorPlan plan = profilePlan(StandardPoints, profile);
        for (int r = 0; r < PoseCount; r++) {
            Assignment a = plan.role[r];
            if (a.pose >= ArtworkCount || a.bank != profile || a.points != (r == Text ? 20 : 25)) return 4;
            if (artProfile(a.pose) != profile) return 5;
            if (profile == PairProfile && (!isPartner(a.pose) || a.pose != partnerPose(r))) return 10;
        }
    }
    int lengths[] = {MinPoints, StandardPoints, MaxPoints};
    int count = 0;
    for (int p = 0; p <= Imported; p++) {
        if (readPose(diskPose(p)) != p) return 6;
        if (p >= ArtworkCount) continue;
        for (int r = 0; r < PoseCount; r++) {
            CGPoint tip = artworkTip(p, r);
            if (!(tip.x >= 0 && tip.x < 1 && tip.y >= 0 && tip.y < 1)) return 7;
            for (int i = 0; i < 3; i++) {
                Assignment a = {p, lengths[i], 100, 100, 0, artProfile(p)};
                if (!check(argv[1], argv[2], r, a)) return 8;
                count++;
            }
        }
    }
    Assignment imported = {Imported, 33, 133, 57, 1, 0};
    if (!check(argv[1], argv[2], Vertical, imported)) return 9;
    printf("PASS  %d profiles, %d designs, %d roles, %d cases at 1x and 2x plus imported hotspot\n",
           ProfileCount, ArtworkCount, PoseCount, count);
    return 0;
}
