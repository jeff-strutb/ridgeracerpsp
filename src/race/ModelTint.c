/* The model tint (retail 0x0cb358 to 0x0cb3f4, the object file after the car manager): a
   model's colour scaled by a tint level. */

#define INT(p, off) (*(unsigned int *)((char *)(p) + (off)))

/* @implements 0x0cb358 us SetModelTint
   WHAT IT DOES: Sets model m's tint (+1632) and its tinted colour (+1616): the model colour
   (+1612) itself for white (0xffffff), black for 0, else each of its three bytes scaled by the
   tint's low byte over 255. */
void SetModelTint(char *m, unsigned int tint)
{
    unsigned int c, k, r, g, b, out;

    INT(m, 1632) = tint;
    if (tint == 0xffffff) {
        out = INT(m, 1612);
    } else {
        if (tint != 0) {
            k = tint & 0xff;
            c = INT(m, 1612);
            r = c & 0xff;
            g = (c >> 8) & 0xff;
            b = c >> 16;
            r = r * k / 255;
            g = g * k / 255;
            b = b * k / 255;
            out = r | g << 8 | b << 16;
        } else {
            INT(m, 1616) = 0;
            return;
        }
    }
    INT(m, 1616) = out;
}
