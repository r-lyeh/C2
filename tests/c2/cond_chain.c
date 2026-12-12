// a ? x : b ? y : ... ninety deep (redgpu's REDGPU_PRINT_PROCEDURE_ID): each ?: looked at once, not 2^90 times
#include <stdio.h>
#define NAME(x) ( \
  (unsigned)(x) == 0 ? "id0" : \
  (unsigned)(x) == 1 ? "id1" : \
  (unsigned)(x) == 2 ? "id2" : \
  (unsigned)(x) == 3 ? "id3" : \
  (unsigned)(x) == 4 ? "id4" : \
  (unsigned)(x) == 5 ? "id5" : \
  (unsigned)(x) == 6 ? "id6" : \
  (unsigned)(x) == 7 ? "id7" : \
  (unsigned)(x) == 8 ? "id8" : \
  (unsigned)(x) == 9 ? "id9" : \
  (unsigned)(x) == 10 ? "id10" : \
  (unsigned)(x) == 11 ? "id11" : \
  (unsigned)(x) == 12 ? "id12" : \
  (unsigned)(x) == 13 ? "id13" : \
  (unsigned)(x) == 14 ? "id14" : \
  (unsigned)(x) == 15 ? "id15" : \
  (unsigned)(x) == 16 ? "id16" : \
  (unsigned)(x) == 17 ? "id17" : \
  (unsigned)(x) == 18 ? "id18" : \
  (unsigned)(x) == 19 ? "id19" : \
  (unsigned)(x) == 20 ? "id20" : \
  (unsigned)(x) == 21 ? "id21" : \
  (unsigned)(x) == 22 ? "id22" : \
  (unsigned)(x) == 23 ? "id23" : \
  (unsigned)(x) == 24 ? "id24" : \
  (unsigned)(x) == 25 ? "id25" : \
  (unsigned)(x) == 26 ? "id26" : \
  (unsigned)(x) == 27 ? "id27" : \
  (unsigned)(x) == 28 ? "id28" : \
  (unsigned)(x) == 29 ? "id29" : \
  (unsigned)(x) == 30 ? "id30" : \
  (unsigned)(x) == 31 ? "id31" : \
  (unsigned)(x) == 32 ? "id32" : \
  (unsigned)(x) == 33 ? "id33" : \
  (unsigned)(x) == 34 ? "id34" : \
  (unsigned)(x) == 35 ? "id35" : \
  (unsigned)(x) == 36 ? "id36" : \
  (unsigned)(x) == 37 ? "id37" : \
  (unsigned)(x) == 38 ? "id38" : \
  (unsigned)(x) == 39 ? "id39" : \
  (unsigned)(x) == 40 ? "id40" : \
  (unsigned)(x) == 41 ? "id41" : \
  (unsigned)(x) == 42 ? "id42" : \
  (unsigned)(x) == 43 ? "id43" : \
  (unsigned)(x) == 44 ? "id44" : \
  (unsigned)(x) == 45 ? "id45" : \
  (unsigned)(x) == 46 ? "id46" : \
  (unsigned)(x) == 47 ? "id47" : \
  (unsigned)(x) == 48 ? "id48" : \
  (unsigned)(x) == 49 ? "id49" : \
  (unsigned)(x) == 50 ? "id50" : \
  (unsigned)(x) == 51 ? "id51" : \
  (unsigned)(x) == 52 ? "id52" : \
  (unsigned)(x) == 53 ? "id53" : \
  (unsigned)(x) == 54 ? "id54" : \
  (unsigned)(x) == 55 ? "id55" : \
  (unsigned)(x) == 56 ? "id56" : \
  (unsigned)(x) == 57 ? "id57" : \
  (unsigned)(x) == 58 ? "id58" : \
  (unsigned)(x) == 59 ? "id59" : \
  (unsigned)(x) == 60 ? "id60" : \
  (unsigned)(x) == 61 ? "id61" : \
  (unsigned)(x) == 62 ? "id62" : \
  (unsigned)(x) == 63 ? "id63" : \
  (unsigned)(x) == 64 ? "id64" : \
  (unsigned)(x) == 65 ? "id65" : \
  (unsigned)(x) == 66 ? "id66" : \
  (unsigned)(x) == 67 ? "id67" : \
  (unsigned)(x) == 68 ? "id68" : \
  (unsigned)(x) == 69 ? "id69" : \
  (unsigned)(x) == 70 ? "id70" : \
  (unsigned)(x) == 71 ? "id71" : \
  (unsigned)(x) == 72 ? "id72" : \
  (unsigned)(x) == 73 ? "id73" : \
  (unsigned)(x) == 74 ? "id74" : \
  (unsigned)(x) == 75 ? "id75" : \
  (unsigned)(x) == 76 ? "id76" : \
  (unsigned)(x) == 77 ? "id77" : \
  (unsigned)(x) == 78 ? "id78" : \
  (unsigned)(x) == 79 ? "id79" : \
  (unsigned)(x) == 80 ? "id80" : \
  (unsigned)(x) == 81 ? "id81" : \
  (unsigned)(x) == 82 ? "id82" : \
  (unsigned)(x) == 83 ? "id83" : \
  (unsigned)(x) == 84 ? "id84" : \
  (unsigned)(x) == 85 ? "id85" : \
  (unsigned)(x) == 86 ? "id86" : \
  (unsigned)(x) == 87 ? "id87" : \
  (unsigned)(x) == 88 ? "id88" : \
  (unsigned)(x) == 89 ? "id89" : \
  "(unknown)")
static double pick(int i) { return i == 0 ? 1 : i == 1 ? 2.5f : i == 2 ? 'c' : i == 3 ? 4u : -1L; }   // the common type: double
int main(void) {
    printf("%s %s %s %s\n", NAME(0), NAME(45), NAME(89), NAME(1000));
    printf("%g %g %g %g %g\n", pick(0), pick(1), pick(2), pick(3), pick(9));
    return 0;
}
