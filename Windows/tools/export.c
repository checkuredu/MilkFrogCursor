// Reuse the Mac renderer, including its left/right flips, occlusion, and tip math.
// Run with Windows/ as the working directory on a little-endian Mac.
#define UNIT_TEST 1
#include "../../Sources/Session.c"
#include <stdlib.h>

typedef struct {
    uint32_t pos, size;
    uint16_t x, y;
} Tile;
_Static_assert(sizeof(Tile) == 12 && ArtworkCount == 52 && PoseCount == 8, "Update Windows tile format");
int main(void) {
    Tile table[ArtworkCount][PoseCount] = {0};
    FILE* out = fopen("art/tiles.tmp", "wb");
    if (!out || fwrite("PAW2", 1, 4, out) != 4 || fwrite(table, sizeof(table), 1, out) != 1) return 1;
    int count = 0;
    for (int p = 0; p < ArtworkCount; p++)
        for (int r = 0; r < PoseCount; r++) {
            if (p >= Pair && r) {
                table[p][r] = table[p][0];
                continue;
            }
            Cursor cursor = {0};
            if (!makeArtwork("../Assets", "", r, (Assignment){p, 100, 100, 100, 0, 0}, &cursor)) return 2;
            CGImageRef im = (CGImageRef)CFArrayGetValueAtIndex(cursor.images, 1);
            CFMutableDataRef data = CFDataCreateMutable(NULL, 0);
            CGImageDestinationRef dest = CGImageDestinationCreateWithData(data, CFSTR("public.png"), 1, NULL);
            if (!dest) return 3;
            CGImageDestinationAddImage(dest, im, NULL);
            if (!CGImageDestinationFinalize(dest)) return 4;
            uint32_t len = (uint32_t)CFDataGetLength(data);
            CGPoint tip = artworkTip(p, r);
            table[p][r] = (Tile){(uint32_t)ftell(out), len, lround(tip.x * 10000), lround(tip.y * 10000)};
            if (fwrite(CFDataGetBytePtr(data), len, 1, out) != 1) return 5;
            CFRelease(dest);
            CFRelease(data);
            discard(&cursor);
            count++;
        }
    if (fseek(out, 4, SEEK_SET) || fwrite(table, sizeof(table), 1, out) != 1 || fclose(out) ||
        rename("art/tiles.tmp", "art/tiles.paw"))
        return 6;
    printf("%d PNGs, %d mappings\n", count, ArtworkCount * PoseCount);
    return 0;
}
